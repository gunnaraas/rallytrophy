#!/usr/bin/env python3
"""Whole-program link audit: what stands between the objects in build/obj and one linked executable?

match.py compares one function at a time and masks every address, so nothing there says whether the objects fit
together. This reads the object of every source under src/ (run match.py first) and reports, without the linker:

  undefined      external symbols no object defines, grouped:
                   import       functions of a DLL (with / without an import library in toolchain/vc98/lib)
                   library      in a VC6 .lib of the toolchain under exactly this name
                   lib-alias    library code we call by an invented name (needs the real declaration)
                   lib-missing  statically linked library code without a .lib here (zlib, until zlibcheck.py has built it)
                   alias        a function of ours that is defined under another name, class or signature
                   folded       the same, but the address holds a linker-folded body: the real name is not known from it
                   no-body      the original address is known, nothing in src/ defines it
                   unknown      no original address known (mostly virtual functions of stand-in classes)
                   data         globals without a definition, with section and address
  duplicates     symbols defined in more than one object where one is not an inline / template COMDAT (LNK4006)
  comdat         COMDATs (inline functions, vtables ...) whose copies differ between objects: the linker keeps one
                   copy, so callers built against another one break silently
  types          one global declared with several types (decorated names), one address with several data names
  contents       defined data whose initial bytes differ from the original's at its address
  vtables        slots of our vtables that hold another function than the original's vtable at that address (an override
                   the class lacks), and slots beyond its end
  untracked      code the original points to (vtables, callbacks) that is in no functions*.csv and that no
                   symbol of ours covers: match.py's total does not count these
  initializers   the original's table of C++ initializers (__xc_a.., in link order) aligned with the .CRT$XCU
                   entries of our objects: missing and extra entries, units that share a segment

Addresses come from reloccheck.survey() (markers, names that embed an address, majority over all call sites) and are
then spread: a symbol whose address is known is laid over the original, and each of its relocations gives the address
of the symbol it refers to (vtables, EH tables, initializer stubs, inline functions without a marker).
phantoms.py stays the tool for the declaring class of an `alias`; `[phantom]` marks symbols it reports as well.

usage: linkcheck.py [--list GROUP[,GROUP...]|all] [--with-data | --link DIR]
  --list     print the members of these groups (the names above), not only the counts
  --with-data  also count what is left with the game data of build/gamedata.obj (mkdata.py) and the import libraries of
             build/implib (mkimplib.py) in place; both must be newer than the objects
  --link     the same, and also run the VC6 linker (/FORCE, map file) in DIR: `raw` on the objects as they are, `data` with the two
             of --with-data, `helped` with a generated object as well (weak aliases, stubs for missing libraries), to see
             what is left. The output is DIR/*.image, never an .exe: it holds the game's data, must not be run, and
             should be deleted afterwards.
exit status: 0 (a report, not a gate)
"""
import csv
import glob
import os
import re
import struct
import subprocess
import sys
from collections import Counter, defaultdict, deque

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import ROOT  # noqa: E402
from reloccheck import embedded_address, survey  # noqa: E402  (embedded_address knows analysis/globals.csv)

BASE = 0x400000
XC_A, XC_Z = 0x4F2000, 0x4F2484  # __xc_a (start of .data), __xc_z; the C initializers __xi_a follow at 0x4f2488
LIBRARY = 0x4BD000         # .text from here on is library code (libcpmt, libcimt, libcmt, zlib, import thunks)
RDATA, DATA, BSS, END = 0x4E1000, 0x4F2000, 0x508000, 0x584000
LIBDIR = os.path.join(ROOT, "toolchain", "vc98", "lib")
# LIBCMT, not LIBC (cl's default): the original's CRT bodies are the multithreaded ones.
CRT_LIBS = ["libcpmt", "libcimt", "libcmt", "oldnames"]  # in the order of the original's .text
SYSTEM_LIBS = ["kernel32", "user32", "gdi32", "advapi32", "shell32", "ole32", "winmm", "wsock32", "uuid", "dxguid"]
ZLIB_OBJECTS = os.path.join(ROOT, "build", "zlib")  # from zlibcheck.py; their order in the original:
ZLIB_UNITS = ["inflate", "infblock", "adler32", "zutil", "infcodes", "inftrees", "infutil", "inffast"]
GAMEDATA = os.path.join(ROOT, "build", "gamedata.obj")  # made by mkdata.py
OUT_LIBS = os.path.join(ROOT, "build", "implib")        # made by mkimplib.py
EMBEDDED = re.compile(r"(?i)(?:fun|func|dat|ptr|lab|noop|float|double)_?(?:\w*?_)?(?:00)?([45][0-9a-f]{5})(?![0-9a-f])")
DIR32, REL32 = 6, 0x14
WEAK = 105


class Obj:
    """One COFF object: sections, symbols, and the extent of every defined symbol."""

    def __init__(self, data, path=""):
        self.b, self.path = data, path
        self.name = os.path.splitext(os.path.basename(path))[0]
        b = data
        _, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", b, 0)
        strtab = symptr + 18 * nsym

        def name_at(off):
            raw = b[off:off + 8]
            if raw[:4] == b"\0\0\0\0":
                s = strtab + struct.unpack_from("<I", raw, 4)[0]
                return b[s:b.index(b"\0", s)].decode("latin1")
            return raw.rstrip(b"\0").decode("latin1")

        self.secs = [None]  # (name, size, rawptr, relptr, nrel, flags), 1-based as in the symbol table
        for i in range(nsec):
            o = 20 + optsz + 40 * i
            _, _, size, raw, rel, _, nrel, _, flags = struct.unpack_from("<IIIIIIHHI", b, o + 8)
            self.secs.append((name_at(o), size, raw, rel, nrel, flags))
        self.selection = {}
        self.syms, self.starts, i = {}, defaultdict(set), 0  # index -> (name, value, section, type, class)
        while i < nsym:
            o = symptr + 18 * i
            value, sec, typ, cls, naux = struct.unpack_from("<IhHBB", b, o + 8)
            name = name_at(o)
            self.syms[i] = (name, value, sec, typ, cls)
            if sec > 0 and not name.startswith((".", "$L")):
                self.starts[sec].add(value)
            if cls == 3 and naux and sec > 0 and name == self.secs[sec][0]:  # section definition: COMDAT selection
                self.selection[sec] = b[o + 18 + 14]
            i += 1 + naux
        self.rel = [[struct.unpack_from("<IIH", b, s[3] + 10 * r) for r in range(s[4])] if s else [] for s in self.secs]

    def once(self, sec):
        """May this section exist in only one object? (/O2 makes every function a COMDAT; 1 = NODUPLICATES)"""
        return not self.secs[sec][5] & 0x1000 or self.selection.get(sec) == 1

    def code(self, k):
        return bool(self.secs[self.syms[k][2]][5] & 0x20)

    def extent(self, k):
        _, value, sec, _, _ = self.syms[k]
        return value, min([v for v in self.starts[sec] if v > value] + [self.secs[sec][1]])

    def content(self, k):
        """(bytes or None for .bss, [(offset, symbol index, type)]) of a defined symbol."""
        sec = self.syms[k][2]
        lo, hi = self.extent(k)
        relocs = [(o - lo, s, t) for o, s, t in self.rel[sec] if lo <= o < hi]
        _, _, raw, _, _, flags = self.secs[sec]
        return (None if flags & 0x80 else self.b[raw + lo:raw + hi]), relocs


def library_symbols(name):
    """Public symbols of a .lib (its first linker member)."""
    path = os.path.join(LIBDIR, name if name.endswith(".lib") else name + ".lib")  # join() keeps an absolute path
    if not os.path.exists(path):
        return set()
    b = open(path, "rb").read()
    count = struct.unpack_from(">I", b, 68)[0]
    return set(b[72 + 4 * count:68 + int(b[56:66])].decode("latin1").split("\0"))


def library_functions(names):
    """[(symbol, code, masked offsets)] of every function in the given libs, to put names on library addresses."""
    out = []
    for lib in names:
        b, i = open(os.path.join(LIBDIR, lib + ".lib"), "rb").read(), 8
        while i < len(b):
            size = int(b[i + 48:i + 58])
            body = b[i + 60:i + 60 + size]
            if body[:2] == b"\x4c\x01":
                o = Obj(body)
                for k, (n, _, sec, _, cls) in o.syms.items():
                    if sec > 0 and cls == 2 and o.code(k):
                        code, rel = o.content(k)
                        out.append((n, code or b"", {r + j for r, _, _ in rel for j in range(4)}))
            i += 60 + size + (size & 1)
    return out


def object_files():
    """([object of every source under src/], [sources without one])"""
    objects, missing = [], []
    for src in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.c*"), recursive=True)):
        path = os.path.join(ROOT, "build", "obj", os.path.splitext(os.path.basename(src))[0] + ".obj")
        (objects if os.path.exists(path) else missing).append(path if os.path.exists(path) else os.path.basename(src))
    return objects, missing


class Program:
    """All objects of src/ laid over the original executable."""

    def __init__(self):
        self.S = survey()
        pe = self.S["pe"]
        paths, missing = object_files()
        self.objs = [Obj(open(path, "rb").read(), path) for path in paths]
        if missing:
            print("no object for (run match.py first):", " ".join(missing))
        self.image = bytearray(END - BASE)  # the original in memory, .bss as zeros
        for name in (".text", ".rdata", ".data"):
            va, _, rsize, raw = pe.sections[name]
            self.image[va:va + rsize] = pe.b[raw:raw + rsize]
        self.defs = defaultdict(list)       # external name -> [(obj, symbol index)]
        undef = defaultdict(list)           # external name -> [obj]
        self.functype = {}
        for o in self.objs:
            for k, (n, value, sec, typ, cls) in o.syms.items():
                if cls != 2 or sec < 0:
                    continue
                if sec or value:
                    self.defs[n].append((o, k))
                else:
                    undef[n].append(o)
                    self.functype[n] = typ & 0x30 == 0x20
        self.undef = {n: objs for n, objs in undef.items() if n not in self.defs}
        self.spread()

    @staticmethod
    def key(o, k):
        n, _, _, _, cls = o.syms[k]
        return n if cls == 2 else (o.path, n)

    def u32(self, va):
        return struct.unpack_from("<I", self.image, va - BASE)[0]

    def overlay(self, o, k, address):
        """(equal bytes?, [(symbol index, original address)]) of symbol k laid over the original at `address`."""
        code, relocs = o.content(k)
        lo, hi = o.extent(k)
        if not BASE + 0x1000 <= address or address + hi - lo > END:
            return False, []
        orig = self.image[address - BASE:address - BASE + hi - lo]
        if code is None:
            return not any(orig), []
        masked = {r + j for r, _, _ in relocs for j in range(4)}
        end = len(code.rstrip(b"\x90\xcc")) if o.code(k) else len(code)  # padding is not part of a function
        same = all(code[i] == orig[i] for i in range(end) if i not in masked)
        found = []
        for r, s, t in relocs:
            if r + 4 > len(code):
                continue
            add = struct.unpack_from("<i", code, r)[0]
            if t == DIR32 and address + r in self.S["exe_relocs"]:
                found.append((s, (self.u32(address + r) - add) & 0xFFFFFFFF))
            elif t == REL32:
                found.append((s, (address + r + 4 + self.u32(address + r) - add) & 0xFFFFFFFF))
            elif t == DIR32 and o.syms[s][2] != -1 and o.syms[s][0] != "__except_list":  # fs:[0], an absolute symbol of the library
                same = False  # an address in ours, a plain value in the original
        return same, found

    def spread(self):
        """self.where: symbol key -> original address."""
        votes, seeds = defaultdict(Counter), dict(self.S["markers"])
        for key, a in self.S["expected"].items():
            seeds.setdefault(key, a)
        self.everything = everything = {self.key(o, k): (o, k) for o in self.objs for k, s in o.syms.items()
                                        if s[2] > 0 and s[4] in (2, 3) and not s[0].startswith(".")}
        for key in list(everything) + list(self.undef):
            n = key if isinstance(key, str) else key[1]
            m = None if n.startswith(("$", "??_C@", "__real@")) else EMBEDDED.search(n.lstrip("@_?").split("@")[0])
            if m:
                seeds.setdefault(key, int(m.group(1), 16))
            elif not n.startswith(("$", "??_C@", "__real@")) and embedded_address(n):  # a name of analysis/globals.csv
                seeds.setdefault(key, embedded_address(n))
        queue, done = deque((k, a) for k, a in seeds.items() if k in everything), set()
        while queue:
            key, a = queue.popleft()
            if (key, a) in done:
                continue
            done.add((key, a))
            o, k = everything[key]
            same, found = self.overlay(o, k, a)
            if not same and o.code(k):
                continue  # a body that differs proves nothing about its operands
            for s, target in found:
                n, _, sec, _, _ = o.syms[s]
                if n.startswith((".", "$L")) or sec < 0 or not BASE + 0x1000 <= target < END:
                    continue
                tk = self.key(o, s)
                votes[tk][target] += 1
                if tk not in seeds and votes[tk][target] == 1 and tk in everything:
                    queue.append((tk, target))
        self.votes = votes
        self.where = {k: c.most_common(1)[0][0] for k, c in votes.items()}
        self.where.update(seeds)
        self.at = defaultdict(set)  # original address -> names defined there
        for key in everything:
            n = key if isinstance(key, str) else key[1]
            if key in self.where and not n.startswith(("$", "__ehhandler", "__unwind", "__catch")):
                self.at[self.where[key]].add(n)


def is_data(name, functype):
    m = re.match(r"\?[^?].*?@@([0-9A-Z])", name)
    return m.group(1) in "012345" if m else not functype


def data_section(a):
    return "address?" if a is None else ".rdata" if a < DATA else ".data" if a < BSS else ".bss"


def classify_undefined(P):
    """group -> [(name, address, note, objects)]"""
    from phantoms import marker_map, object_findings, text_findings
    crt = {n: lib for lib in reversed(CRT_LIBS) for n in library_symbols(lib)}
    system = {n: lib for lib in reversed(SYSTEM_LIBS) for n in library_symbols(lib)}
    system.update({s[0]: "zlib" for o in zlib_objects() for s in o.syms.values() if s[4] == 2 and s[2] > 0})
    markers = marker_map()
    phantom = {re.search(r"undefined (\S+?),? ", f[7]).group(1)
               for f in object_findings(markers, text_findings(markers)[1])[0]}
    entries = sorted(P.S["entries"])
    groups, signatures = defaultdict(list), None
    known = defaultdict(set)  # library address -> its real name, where another object calls it correctly
    for n in P.undef:
        if n in crt and n in P.where:
            known[P.where[n]].add(n)
    for n, objs in sorted(P.undef.items()):
        a, note = P.where.get(n), ""
        thunk = a is not None and a < RDATA and P.image[a - BASE:a - BASE + 2] == b"\xff\x25"
        here = sorted(d for d in P.at.get(a, ()) if d != n)
        if n.startswith("__imp_") or thunk or re.match(r"_\w+@\d+$", n) and n in system:
            group, note = "import", system[n] + ".lib" if n in system else "no import library"
        elif n in crt or n in system:
            group, note = "library", (crt.get(n) or system[n]) + ".lib"
        elif is_data(n, P.functype[n]):
            group, note = "data", data_section(a) + (" defined as " + " ".join(here[:3]) if here else "")
        elif a is not None and LIBRARY <= a < RDATA:
            if signatures is None:
                signatures = library_functions(CRT_LIBS[:3])
            names = known.get(a) or {s for s, code, mask in signatures if len(code) - len(mask) >= 6 and
                     all(code[i] == P.image[a - BASE + i] for i in range(len(code)) if i not in mask)}
            group, note = "lib-alias" if names else "lib-missing", " ".join(sorted(names)[:3])
        elif here:
            size = min([e for e in entries if e > a], default=a + 99) - a
            group = "folded" if size <= 16 or len({c for _, c, _, _ in markers.get(a, ()) if c}) > 1 else "alias"
            note = "= " + " ".join(here[:3]) + (" [phantom]" if n in phantom else "")
        else:
            group = "unknown" if a is None else "no-body"
        groups[group].append((n, a, note, objs))
    return groups


def comdat_findings(P):
    """(duplicates, COMDATs whose copies differ): [(name, [[(obj, size)...] per distinct body])]"""
    duplicates, differ = [], []
    for n, places in sorted(P.defs.items()):
        shape, hard = defaultdict(list), 0
        for o, k in places if len(places) > 1 else ():
            sec = o.syms[k][2]
            if sec == 0:  # C tentative definition (common block)
                shape["common"].append((o.name, o.syms[k][1]))
                continue
            hard += o.once(sec)
            code, relocs = o.content(k)
            lo, hi = o.extent(k)
            if code is not None and o.code(k):
                code = code.rstrip(b"\x90\xcc")
            # relocation targets by name; the numbers in compiler-made local names ($L12, $SG34, $T56, _$E7) are arbitrary
            targets = tuple((r, re.sub(r"\d+", "", t) if t.startswith(("$", "_$", "__eh", "__un")) else t)
                            for r, t in ((r, o.syms[s][0]) for r, s, _ in relocs))
            shape[(bytes(code) if code is not None else hi - lo, targets)].append((o.name, hi - lo))
        if hard and len(places) > 1:
            duplicates.append((n, list(shape.values())))
        elif len(shape) > 1:
            differ.append((n, list(shape.values())))
    return duplicates, differ


def type_findings(P):
    """([global declared with several types], [address with several data names])"""
    kinds, names = defaultdict(set), defaultdict(set)
    for n in list(P.defs) + list(P.undef):
        m = re.match(r"\?([^?]\w*(?:@\w+)*)@@([0-5].*)$", n)
        if m:
            kinds[m.group(1)].add(m.group(2))
            if n in P.where:
                names[P.where[n]].add(m.group(1))
    return (sorted((n, sorted(k)) for n, k in kinds.items() if len(k) > 1),
            sorted((a, sorted(v)) for a, v in names.items() if len(v) > 1))


def content_findings(P):
    """Defined, non-literal data that is not what the original holds at its address: (findings, compared, no address)."""
    out, checked, nowhere = [], 0, 0
    for key, (o, k) in P.everything.items():
        n, _, sec, _, _ = o.syms[k]
        if o.code(k) or o.secs[sec][0].startswith((".xdata", ".debug", ".CRT", ".drectve")) or \
                n.startswith(("$", "??_C@", "__real@", "__TI", "__CT")):
            continue
        a = P.where.get(key)
        if a is None or a < RDATA:
            nowhere += 1
            continue
        checked += 1
        if n.startswith("??_R0"):  # a type descriptor: every place that throws or catches the type counts
            for a, count in P.votes[key].items():
                if not P.overlay(o, k, a)[0]:
                    name = bytes(P.image[a + 8 - BASE:a + 72 - BASE]).split(b"\0")[0].decode("latin1")
                    out.append((a, n, o.name, 0, f"thrown / caught as {name} in the original ({count} references)"))
            continue
        lo, hi = o.extent(k)
        code, _ = o.content(k)
        # Zeros up to the next multiple of 8 (or the end of the section) can be the alignment of the next item, which another item of the original may
        # fill: up to 4 of them are not compared.
        padding = False
        if code and len(code) >= 8 and len(code) % 4 == 0 and code[-4:] == bytes(4) and (hi % 8 == 0 or hi == o.secs[sec][1]):
            masked = {r - lo + j for r, _, _ in o.rel[sec] if lo <= r < hi for j in range(4)}
            padding = all(code[i] == P.image[a - BASE + i] for i in range(len(code) - 4) if i not in masked)
        if not padding and not P.overlay(o, k, a)[0]:
            why = "zero here, initialized in the original" if o.secs[sec][5] & 0x80 else "bytes differ"
            out.append((a, n, o.name, hi - lo, why))
    return sorted(out), checked, nowhere


def vtable_findings(P):
    """[(vtable, object, slot, our symbol, its address, original address or None)]"""
    out = []
    for key, (o, k) in sorted(P.everything.items(), key=lambda x: str(x[0])):
        a = P.where.get(key)
        if o.syms[k][0].startswith("??_7") and a and a >= RDATA:
            for r, s, _ in o.content(k)[1]:
                n, home = o.syms[s][0], P.where.get(P.key(o, s))
                real = P.u32(a + r) if a + r in P.S["exe_relocs"] else None
                if real is None or home != real and not n.startswith("??_"):  # deleting destructors have no marker
                    out.append((o.syms[k][0], o.name, r // 4, n, home, real))
    return out


def untracked_findings(P):
    """[(address, bytes up to the next known function, where the first pointer to it is)]"""
    entries = sorted(e for e in P.S["entries"] if e < LIBRARY)
    known = set(entries) | set(P.at)  # P.at: only what our objects define
    pointers = {}  # the initializer table has its own report
    for r in sorted(P.S["exe_relocs"]):
        if BASE + 0x1000 <= r < BSS and not XC_A <= r < XC_Z and BASE + 0x1000 <= P.u32(r) < LIBRARY:
            pointers.setdefault(P.u32(r), r)
    ends = csv_sizes()
    out = []
    for a, r in sorted(pointers.items()):
        before = max((e for e in entries if e <= a), default=0)
        if a % 16 or a in known or a < before + ends.get(before, 0) or P.image[a - 1 - BASE] not in b"\x90\xcc\xc3":
            continue
        out.append((a, min([e for e in known if e > a] + [LIBRARY]) - a, r))
    return out


def csv_sizes():
    sizes = {}
    for name in ("functions.csv", "functions_extra.csv"):
        with open(os.path.join(ROOT, "analysis", name)) as f:
            for row in csv.DictReader(f):
                sizes[int(row["entry"], 16)] = int(row["size"])
    return sizes


def align_initializers(P):
    """Align our .CRT$XCU entries (objects in address order) with the original's table of game initializers.

    Returns (rows, {table index: address}); rows = [(obj name or None, our symbol or None, table index or None)]."""
    table = [(i, P.u32(XC_A + 4 * i)) for i in range(3, (XC_Z - XC_A) // 4)]  # 0..2: null and the CRT's $XCA..$XCT
    table = [t for t in table if BASE + 0x1000 <= t[1] < LIBRARY]
    spans = defaultdict(list)
    for f in P.S["funcs"]:
        spans[f[4]].append(f[1])
    for o in P.objs:  # a unit without functions: the place its name gives
        if not spans[o.path] and re.fullmatch(r"unk_[0-9a-f]{6}", o.name):
            spans[o.path].append(int(o.name[4:], 16))
    # dxguid holds only data, of a library: in front of the import thunks, where the other libraries stand
    P.middle = {o.path: sorted(spans[o.path] or [0x4a4b01 if o.name == "dxguid" else 0])[len(spans[o.path]) // 2] for o in P.objs}
    P.order = sorted(P.objs, key=lambda o: P.middle[o.path])
    ours = [(o, s) for o in P.order for sec, info in enumerate(o.secs) if info and info[0] == ".CRT$XCU"
            for _, s, _ in sorted(o.rel[sec])]
    memo = {}
    guards = {a for _, a in table if P.image[a - BASE:a - BASE + 2] == b"\x8a\x0d"}  # mov cl, [guard byte]

    def fits(o, k, a, depth=0):
        """The stub k equals the original at a, including the $E functions it calls."""
        if (o.path, k, a) not in memo:
            same, found = P.overlay(o, k, a)
            memo[o.path, k, a] = same and (depth > 3 or all(
                fits(o, s, t, depth + 1) for s, t in found if o.syms[s][2] > 0 and o.syms[s][0].startswith("_$E")))
        return memo[o.path, k, a]

    def score(item, a):
        o, k = item
        marked = P.S["markers"].get(o.syms[k][0], P.S["markers"].get((o.path, o.syms[k][0])))
        if marked is not None:
            return 20 if marked == a else 0
        if not spans[o.path] or not fits(o, k, a):
            return 0
        lo, hi = min(spans[o.path]), max(spans[o.path])
        if a in guards:  # the guard is emitted after the unit's own functions
            first = min((g for g in guards if g + 0x20 >= P.middle[o.path]), default=0)
            return 8 if a == first else 5 if lo <= a <= hi + 0x3000 else 0
        return 6 if lo <= a <= hi else 4 if lo - 0x1000 <= a <= hi + 0x3000 else 0

    n, m = len(ours), len(table)
    best = [[0] * (m + 1) for _ in range(n + 1)]
    step = [["ours"] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            options = [(best[i + 1][j], "ours"), (best[i][j + 1], "orig")]
            s = score(ours[i], table[j][1]) if abs(i - j) < 40 else 0
            if s:
                options.append((best[i + 1][j + 1] + s, "both"))
            best[i][j], step[i][j] = max(options, key=lambda x: (x[0], x[1] == "both"))
    rows, i, j = [], 0, 0
    while i < n or j < m:
        s = step[i][j] if i < n and j < m else "ours" if i < n else "orig"
        rows.append((ours[i][0].name if s != "orig" else None, ours[i][0].syms[ours[i][1]][0] if s != "orig" else None,
                     table[j][0] if s != "ours" else None))
        i += s != "orig"
        j += s != "ours"
    return rows, dict(table), guards


def initializer_report(P):
    """Lines describing the initializer comparison; the first one is the summary."""
    rows, address, guards = align_initializers(P)
    missing = [r for r in rows if not r[1]]
    extra = [r for r in rows if r[2] is None]
    ascending = sorted(address.values()) == list(address.values())
    lines = [f"initializers: original {len(address)} ({len(guards)} ctype<wchar_t>::id guards, one ends every unit that "
             f"includes <string>/<fstream>), ours {len(rows) - len(missing)}, aligned {len(rows) - len(missing) - len(extra)}, "
             f"missing {len(missing)}, extra {len(extra)}; table {'in' if ascending else 'NOT in'} address order"]
    last, per, surplus = None, Counter(), []
    for name, symbol, i in rows:
        last = name or last
        if i is None:
            o, k = next((o, k) for o in P.order if o.name == name for k, s in o.syms.items() if s[0] == symbol)
            guard = o.content(k)[0][:2] == b"\x8a\x0d"
            lines.append(f"      extra   {name} {symbol} {'ctype guard' if guard else 'object'}")
            surplus += [name] * guard
        elif not symbol:
            lines.append(f"      missing [{i}] 0x{address[i]:x} {'ctype guard' if address[i] in guards else 'object'} (after {last})")
        else:
            per[name] += address[i] in guards
    # an original segment ends with its guard; two of our guard-bearing units in one segment were one unit, or one of
    # them does not include the stream headers in the original
    lo = 0
    for hi in sorted(guards) + [LIBRARY]:
        units = [o.name for o in P.order if lo < P.middle[o.path] <= hi + 0x20]  # +0x20: the guard and its atexit stub
        if len(units) > 1:
            mine = [u for u in units if per[u] or u in surplus]
            lines.append(f"      segment 0x{lo:x}-0x{hi:x}: {len(mine)} of its units emit a guard "
                         f"({', '.join(mine)}); without: {', '.join(u for u in units if u not in mine) or '-'}")
        elif not units:
            lines.append(f"      segment 0x{lo:x}-0x{hi:x}: no unit of ours")
        lo = hi + 0x20
    return lines


def coff_object(sections, symbols, weak):
    """COFF bytes. sections: [(name, flags, bytes or the size of a .bss, [(offset, symbol, type)])];
    symbols: [(name, value, section number or -1 for absolute, type, class)]; weak: {alias: target}.
    Symbols that relocations or aliases name and `symbols` lacks become undefined externals."""
    strings, table, index = bytearray(4), [], {}

    def add(n, value, sec, typ, cls, aux=b""):
        index[n] = sum(len(t) for t in table) // 18
        raw = n.encode("latin1")
        if len(raw) > 8:
            strings.extend(raw + b"\0")
            raw = struct.pack("<II", 0, len(strings) - len(raw) - 1)
        table.append(raw.ljust(8, b"\0") + struct.pack("<IhHBB", value, sec, typ, cls, len(aux) // 18) + aux)

    for symbol in symbols:
        add(*symbol)
    for n in sorted(set(weak.values()) | {s for _, _, _, relocs in sections for _, s, _ in relocs}):
        if n not in index:
            add(n, 0, 0, 0, 2)
    for alias, target in sorted(weak.items()):
        add(alias, 0, 0, 0, WEAK, struct.pack("<II10x", index[target], 3))  # IMAGE_WEAK_EXTERN_SEARCH_ALIAS
    struct.pack_into("<I", strings, 0, len(strings))
    headers, body, at = b"", b"", 20 + 40 * len(sections)
    for name, flags, data, relocs in sections:
        assert len(relocs) < 0xFFFF
        size, data = (data, b"") if isinstance(data, int) else (len(data), bytes(data))
        table_at = at + len(body) + len(data)
        headers += name.encode().ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0, size, at + len(body) if data else 0,
                                                               table_at if relocs else 0, 0, len(relocs), 0, flags)
        body += data + b"".join(struct.pack("<IIH", o, index[s], t) for o, s, t in relocs)
    count = sum(len(t) for t in table) // 18
    return (struct.pack("<HHIIIHH", 0x14C, len(sections), 0, at + len(body), count, 0, 0) + headers + body +
            b"".join(table) + bytes(strings))


def helper_object(aliases, stubs):
    """COFF bytes: weak external aliases {name: target}, `ret` stubs [name]."""
    return coff_object([(".text", 0x60000020, b"\xc3", [])], [(n, 0, 1, 0x20, 2) for n in stubs], aliases)


def zlib_objects():
    """zlibcheck.py's objects, if they have been built"""
    paths = [os.path.join(ZLIB_OBJECTS, u + ".obj") for u in ZLIB_UNITS]
    return [Obj(open(p, "rb").read(), p) for p in paths if os.path.exists(p)]


def run_link(P, where, tag, extra):
    """Run LINK.EXE with a map file; the image is DIR/<tag>.image and must never be run. Returns the unresolved symbols."""
    lines = ["/nologo", "/FORCE", f"/MAP:{tag}.map", f"/OUT:{tag}.image", "/SUBSYSTEM:WINDOWS", "/OPT:REF", "/OPT:ICF",
             "/INCREMENTAL:NO", "/NODEFAULTLIB:LIBC", "/NODEFAULTLIB:LIBCP", "/NODEFAULTLIB:LIBCI"]
    lines += ["Z:" + o.path.replace("/", "\\") for o in P.order + zlib_objects()] + extra
    lines += [n + ".lib" for n in CRT_LIBS + SYSTEM_LIBS if os.path.exists(os.path.join(LIBDIR, n + ".lib"))]
    with open(os.path.join(where, tag + ".rsp"), "w") as f:
        f.write("\n".join(lines))
    r = subprocess.run([os.path.join(ROOT, "tools", "vc6.sh"), "link", f"@{tag}.rsp"], cwd=where, capture_output=True, text=True)
    log = (r.stdout + r.stderr).replace("\r", "")
    with open(os.path.join(where, tag + ".log"), "w") as f:
        f.write(log)
    codes = Counter(re.findall(r"\b(LNK\d+)", log))
    unresolved = set(re.findall(r"LNK2001: unresolved external symbol (.*)", log))
    print(f"link {tag}: exit {r.returncode}, {len(unresolved)} unresolved symbols ({codes['LNK2001']} references), "
          f"{codes['LNK4006'] + codes['LNK2005']} duplicates, {codes['LNK4044']} ignored directives (/alternatename); "
          f"all codes: {dict(sorted(codes.items()))}")
    return unresolved


def generated():
    """(symbols of mkdata.py's object, symbols of mkimplib.py's libraries, [the libraries])"""
    libs = sorted(glob.glob(os.path.join(OUT_LIBS, "*.lib")))
    if not os.path.exists(GAMEDATA) or not libs:
        sys.exit("build/gamedata.obj or build/implib/ is missing: run tools/mkdata.py and tools/mkimplib.py first")
    data = {s[0] for s in Obj(open(GAMEDATA, "rb").read()).syms.values() if s[2] and s[4] == 2 or s[4] == WEAK}
    return data, {n for lib in libs for n in library_symbols(lib)}, libs


def left_with(P, groups):
    """The groups without what the generated data and import libraries (and the toolchain's libraries) resolve."""
    data, imports, _ = generated()
    left = {}
    for group, members in groups.items():
        rest = [m for m in members if m[0] not in data and m[0] not in imports and
                not (group == "library" or group == "import" and not m[2].startswith("no "))]
        if rest:
            left[group] = rest
    print(f"with build/gamedata.obj and build/implib: {sum(map(len, left.values()))} of {len(P.undef)} left: "
          + ", ".join(f"{g} {len(m)}" for g, m in left.items()))
    both = sorted(data & set(P.defs))
    print(f"      defined by gamedata.obj and by an object of src/: {len(both)} {' '.join(both[:5])}")
    return left


def link(P, groups, where):
    where = os.path.abspath(where)
    os.makedirs(where, exist_ok=True)
    group_of = {m[0]: g for g, members in groups.items() for m in members}
    extra = ["Z:" + p.replace("/", "\\") for p in [GAMEDATA] + generated()[2]]
    left = left_with(P, groups)
    for tag, files in (("raw", []), ("data", extra)):
        unresolved = Counter(group_of.get(re.sub(r"^.*\((\S+)\)$", r"\1", n), "other")
                             for n in run_link(P, where, tag, files))
        print(f"      {tag} by group:", ", ".join(f"{g} {c}" for g, c in unresolved.most_common()))
    aliases, stubs = {}, []
    for group, members in left.items():
        for n, a, note, _ in members:
            real = sorted(d for d in P.at.get(a, ()) if d in P.defs)
            if group in ("alias", "folded") and real:
                aliases[n] = real[0]
            elif group == "lib-alias":
                aliases[n] = note.split()[0]
            elif group == "lib-missing" or group == "import" and note.startswith("no "):
                stubs.append(n)
    with open(os.path.join(where, "helpers.obj"), "wb") as f:
        f.write(helper_object(aliases, stubs))
    print(f"helpers.obj: {len(aliases)} weak aliases, {len(stubs)} stubs for missing libraries")
    for u in sorted(run_link(P, where, "helped", ["helpers.obj"] + extra)):
        print("      left:", u)


def main(argv):
    wanted = set(argv[argv.index("--list") + 1].split(",")) if "--list" in argv else set()

    def show(group, lines):
        if "all" in wanted or group in wanted:
            print("\n".join("      " + line for line in lines))

    P = Program()
    groups = classify_undefined(P)
    print(f"{len(P.objs)} objects, {len(P.defs)} external symbols defined, {len(P.undef)} undefined:")
    for group in ("import", "library", "lib-alias", "lib-missing", "alias", "folded", "no-body", "unknown", "data"):
        members = groups[group]
        if group in ("alias", "folded"):
            detail = Counter("phantoms.py reports it" for m in members if "[phantom]" in m[2])
        else:
            detail = Counter(m[2] if group == "import" else m[2].split(" ")[0] for m in members
                             if group in ("import", "library", "data"))
        print(f"  {group:12}{len(members):5}  " + ", ".join(f"{k} {v}" for k, v in detail.most_common()))
        show(group, [f"{'0x%x' % a if a else '-':9} {n}  {note}  ({len(objs)}: {objs[0].name})" for n, a, note, objs in members])
    duplicates, differ = comdat_findings(P)
    print(f"duplicates (LNK4006): {len(duplicates)}")
    bodies = lambda shapes: " | ".join(f"{v[0][1]} bytes in {', '.join(o for o, _ in v[:3])}{' ...' * (len(v) > 3)}" for v in shapes)
    show("duplicates", [f"{n}: {bodies(shapes)}" for n, shapes in duplicates])
    sizes = sum(len({s for v in shapes for _, s in v}) > 1 for _, shapes in differ)
    print(f"comdat: {len(differ)} symbols whose copies differ between objects ({sizes} in size)")
    show("comdat", [f"{n}: {bodies(shapes)}" for n, shapes in differ])
    several, names = type_findings(P)
    print(f"types: {len(several)} globals declared with several types, {len(names)} addresses with several data names")
    show("types", [f"{n}: {' '.join(kinds)}" for n, kinds in several] + [f"0x{a:x}: {' '.join(ns)}" for a, ns in names])
    content, checked, nowhere = content_findings(P)
    print(f"contents: {checked} data definitions compared, {len(content)} differ, {nowhere} without a known address")
    show("contents", [f"0x{a:x} {n} ({o}, {size} bytes): {why}" for a, n, o, size, why in content])
    slots = vtable_findings(P)
    print(f"vtables: {len(slots)} slots differ from the original's, in {len({s[0] for s in slots})} vtables")
    show("vtables", [f"{t} ({o}) slot {i}: ours {n} {hex(home) if home else '?'}, original "
                     f"{hex(real) + ' ' + ' '.join(sorted(P.at.get(real, ()))[:2]) if real else 'has no such slot'}"
                     for t, o, i, n, home, real in slots])
    lost = untracked_findings(P)
    print(f"untracked: {len(lost)} pieces of original code outside functions*.csv and our symbols")
    show("untracked", [f"0x{a:x} up to {size} bytes, pointer at 0x{r:x}" for a, size, r in lost])
    lines = initializer_report(P)
    print("\n".join(lines if wanted & {"all", "initializers"} else lines[:1]))
    if "--link" in argv:
        link(P, groups, argv[argv.index("--link") + 1])
    elif "--with-data" in argv:
        for group, members in left_with(P, groups).items():
            show(group, [f"left: {n}  {note}" for n, _, note, _ in members])
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
