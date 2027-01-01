#!/usr/bin/env python3
"""Link the whole program with the VC6 linker and measure how far the result is from the original executable.

usage: link.py [--list GROUP[,GROUP...]|all] [--no-data]      (run match.py first; about 25 s)
  --list     print the members of a part of the report, not only its counts: settings, stubs, imports, rich, crt, units,
             folds, order, data, initializers
  --no-data  keep build/gamedata.obj as it is instead of running mkdata.py (12 s)

Everything is written under build/link/ (untracked, and it must stay so: the images hold the game's own data):
  RallyTrophy.exe, .map  the objects in the order of the original's units. Start a copy only with playtest.py: see analysis/linking.md
  ordered.image, .map    the same objects, but every function put at its original place in the order (/ORDER). Only this one
                         tells whether the code would fit, because one early difference moves everything behind it
  stubs.txt              every symbol without a definition of its own and what stands in for it in this link:
                           alias    another name of a function of ours (linkcheck.py knows the original address)
                           folded   the same, but the original's linker had merged several functions there
                           break    nothing to call: the stub is an int 3 instruction, the program would stop there
  link.log, *.rsp, *.txt the linker's messages, command files and the function order
  rsrc.res               the resources, taken from your own orig/RallyTrophy.exe as mkdata.py does with the data
  obj/                   copies of the objects in which static functions (_$E12 ...) have a unique name, because the map cannot tell them
                         apart; nothing else is changed
  ordered/               the same for the ordered link, where these functions are public, because /ORDER finds public names only

The linker is build/linker/link.exe, made by mklinker.py: LINK 6 with the qsort of its own C runtime, because the order of equal
elements decides which of several equal functions stays and how the import tables are sorted.
The settings come from the original's PE header and its first import table (the linker's own, at the start of .rdata; the live one
is SecuROM's). Library order: binkw32, mss32 and dinput8 (their call thunks are at 0x4a4b00), then engine.lib with the units behind
0x4a4c00, then the system libraries in the order of the import descriptors, the C++ and C runtime, wsock32 and zlib, which is the
order of the code behind 0x4bd000.
"""
import difflib
import os
import re
import struct
import subprocess
import sys
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkcheck  # noqa: E402
import mklinker  # noqa: E402
from linkcheck import (BASE, BSS, DATA, DIR32, END, GAMEDATA, LIBRARY, RDATA, REL32, Program,  # noqa: E402
                       classify_undefined, coff_object, generated)
from match import ROOT, TARGET_EXE  # noqa: E402

OUT = os.path.join(ROOT, "build", "link")
TOOLS = os.path.join(ROOT, "tools")
LINKER = os.path.relpath(mklinker.OUT, OUT)  # link.exe with the qsort of VC6: see mklinker.py
SYSTEM = ["dxguid", "winmm", "kernel32", "user32", "gdi32", "advapi32", "shell32", "ole32", "uuid"]
RUNTIME = ["libcpmt", "libcimt", "libcmt", "oldnames"]
# Library functions the original's objects referred to only in functions the linker then dropped. clock.obj is in the original for its
# initialiser alone (__inittime 0x4c21ec, C initialiser table 0x4f2490, import GetSystemTimeAsFileTime): clock() itself was dropped, so nothing
# that was kept calls it. Its place, between strchr (first used by gcdkeys.c) and qsort (net_race.cpp), says that the reference came from one of
# these files or one between them; which one is not known. libref.obj holds the bare reference: no code and no data.
LIBRARY_REFERENCES = ["_clock"]
LIBRARY_REFERENCES_BEHIND = "nonport"
ZLIB = 0x4CF7B0                # inflate 1.1.3, compiled by zlibcheck.py
FUNCLETS = 0x4D3DB0            # .text$x (exception funclets), behind the last import thunk of the original
PRODUCTS = {(0xB, 8966): "C++ units, cl 8966", (0xA, 8966): "C units, cl 8966", (0xA, 8047): "library C", (0xB, 8047): "library C++",
            (0xE, 7299): "assembler", (0x19, 9210): "import libraries (new SDK)", (0x4, 8447): "import libraries (VC6)",
            (0x1, 0): "imported functions", (0x6, 1735): "resources", (0, 0): "objects without a tool id"}


def wine_path(path):
    return "Z:" + path.replace("/", "\\")


class Image:
    """A PE file laid out in memory, with the tables this report needs."""

    def __init__(self, path):
        self.b = b = open(path, "rb").read()
        pe = struct.unpack_from("<I", b, 0x3C)[0]
        count, self.time = struct.unpack_from("<HI", b, pe + 6)
        optsz, self.flags = struct.unpack_from("<HH", b, pe + 20)
        o = pe + 24
        self.linker = "%d.%d" % (b[o + 2], b[o + 3])
        self.entry, _, _, self.base, self.section_align, self.file_align = struct.unpack_from("<6I", b, o + 16)
        self.versions = struct.unpack_from("<6H", b, o + 40)
        self.size, self.headers, self.checksum = struct.unpack_from("<3I", b, o + 56)
        self.subsystem, self.dll_flags, *self.memory = struct.unpack_from("<HH4I", b, o + 68)
        self.dirs = [struct.unpack_from("<II", b, o + 96 + 8 * i) for i in range(16)]
        self.sections, self.m = {}, bytearray(self.size)
        for i in range(count):
            s = o + optsz + 40 * i
            vsize, va, rsize, raw = struct.unpack_from("<4I", b, s + 8)
            self.sections[b[s:s + 8].rstrip(b"\0").decode()] = (va + self.base, vsize, rsize)
            data = b[raw:raw + min(rsize, self.size - va)]
            self.m[va:va + len(data)] = data

    def u32(self, a):
        return struct.unpack_from("<I", self.m, a - self.base)[0]

    def text(self, a):
        return bytes(self.m[a - self.base:self.m.index(b"\0", a - self.base)]).decode("latin1")

    def used(self, start, end):
        """Address behind the last byte that is not zero."""
        return start + len(bytes(self.m[start - self.base:end - self.base]).rstrip(b"\0"))

    def relocations(self):
        a, size = self.dirs[5]
        out, at = [], a
        while at < a + size:
            page, block = struct.unpack_from("<II", self.m, at)
            if not block:
                break
            out += [self.base + page + (e & 0xFFF) for e in struct.unpack_from("<%dH" % ((block - 8) // 2), self.m, at + 8) if e >> 12]
            at += block
        return out

    def imports(self):
        """[(DLL, [function])] of the first import table inside .rdata, in the order of its descriptors."""
        start, _, size = self.sections[".rdata"]
        inside = lambda rva: start <= rva + self.base < start + size
        for a in range(start, start + size - 40, 4):
            out = []
            while True:
                names, stamp, chain, name, table = struct.unpack_from("<5I", self.m, a - self.base + 20 * len(out))
                if stamp or chain or not (inside(names) and inside(name) and inside(table)):
                    break
                dll, functions, k = self.text(self.base + name), [], self.base + names
                if not dll.lower().endswith(".dll"):
                    break
                while self.u32(k):
                    e = self.u32(k)
                    functions.append("#%d" % (e & 0xFFFF) if e >> 31 else self.text(self.base + e + 2))
                    k += 4
                out.append((dll, functions))
            if out:
                return out
        return []

    def rich(self):
        """{(tool, build): objects} of the linker's Rich header."""
        i = self.b.find(b"Rich")
        key, words, j = struct.unpack_from("<I", self.b, i + 4)[0], [], i - 4
        while struct.unpack_from("<I", self.b, j)[0] ^ key != 0x536E6144:
            words.append(struct.unpack_from("<I", self.b, j)[0] ^ key)
            j -= 4
        words = words[::-1][3:]
        return {(words[n] >> 16, words[n] & 0xFFFF): words[n + 1] for n in range(0, len(words), 2)}

    def resources(self):
        """[(type, name, language, code page, data)]; type and name are numbers or strings."""
        root, out = self.base + self.dirs[2][0], []

        def label(v):
            if not v >> 31:
                return v
            a = root + (v & 0x7FFFFFFF) - self.base
            n = struct.unpack_from("<H", self.m, a)[0]
            return bytes(self.m[a + 2:a + 2 + 2 * n]).decode("utf-16-le")

        def walk(at, path):
            named, ids = struct.unpack_from("<HH", self.m, at - self.base + 12)
            for i in range(named + ids):
                name, to = struct.unpack_from("<II", self.m, at - self.base + 16 + 8 * i)
                if to >> 31:
                    walk(root + (to & 0x7FFFFFFF), path + [label(name)])
                else:
                    rva, size, page = struct.unpack_from("<III", self.m, root + to - self.base)
                    out.append((*path, name, page, bytes(self.m[rva:rva + size])))
        if self.dirs[2][0]:
            walk(root, [])
        return out


def resource_file(entries):
    """A .res file (32-bit format) for LINK, which hands it to CVTRES."""
    def label(v):
        return struct.pack("<HH", 0xFFFF, v) if isinstance(v, int) else v.encode("utf-16-le") + b"\0\0"

    out = struct.pack("<IIHHHHIHHII", 0, 32, 0xFFFF, 0, 0xFFFF, 0, 0, 0, 0, 0, 0)
    for kind, name, language, _, data in entries:
        head = label(kind) + label(name)
        head += bytes(-len(head) % 4) + struct.pack("<IHHII", 0, 0x30, language, 0, 0)
        out += struct.pack("<II", len(data), len(head) + 8) + head + data + bytes(-len(data) % 4)
    return out


def unique_statics(o, path, ordered):
    """Write a copy of object `o` whose static functions are called <name>$$<unit>.

    /OPT:ICF merges static functions only with static ones (found in iteration 355: the static, empty 0x495640 is not merged with 0x48e660), so
    they stay static. /ORDER finds public names only: with `ordered` they are public, and their COMDATs get another selection type
    (EXACT_MATCH instead of NODUPLICATES), which keeps them apart from the public functions in the same way."""
    b = bytearray(o.b)
    symptr, count = struct.unpack_from("<II", b, 8)
    strtab = symptr + 18 * count
    size, extra, sections = struct.unpack_from("<I", b, strtab)[0], bytearray(), set()
    for k, (n, value, sec, _, cls) in o.syms.items():
        if cls == 3 and sec > 0 and value == 0 and o.secs[sec][0] == ".text" and n[0] not in ".$":
            struct.pack_into("<II", b, symptr + 18 * k, 0, size + len(extra))
            extra += public(o, n).encode("latin1") + b"\0"
            if ordered:
                b[symptr + 18 * k + 16] = 2
                sections.add(sec)
    for k, (n, value, sec, _, cls) in o.syms.items():
        if sec in sections and cls == 3 and n == ".text" and b[symptr + 18 * k + 17] and b[symptr + 18 * k + 32] == 1:
            b[symptr + 18 * k + 32] = 4      # the selection type in the section symbol's auxiliary record
    struct.pack_into("<I", b, strtab, size + len(extra))
    with open(path, "wb") as f:
        f.write(b[:strtab + size] + extra)


def public(o, n):
    return f"{n}$${o.name}"


def code_symbols(P):
    """[(name in the link, key, object, symbol index)] of every function in .text of our objects."""
    out = []
    for key, (o, k) in P.everything.items():
        n, value, sec, _, _ = o.syms[k]
        if o.secs[sec][0] == ".text" and value == 0 and n[0] not in ".$":
            out.append((key if isinstance(key, str) else public(o, n), key, o, k))
    return out


def stand_ins(P, groups):
    """[(kind, name, target or None, original address, users)] for what the generated data and libraries leave undefined."""
    out = []
    for group, members in linkcheck.left_with(P, groups).items():
        for n, a, note, users in members:
            real = sorted(d for d in P.at.get(a, ()) if d in P.defs)
            target = real[0] if real else note.split()[0] if group == "lib-alias" else None
            out.append((("folded" if group == "folded" else "alias") if target else "break", n, target, a, sorted({o.name for o in users})))
    return sorted(out, key=lambda s: (s[0], s[1]))


def prepare(P, groups):
    """Write all input files of the link; returns (stand-ins, {tag: lines of the command file})."""
    for folder in ("obj", "ordered"):
        os.makedirs(os.path.join(OUT, folder), exist_ok=True)
        for o in P.objs:
            unique_statics(o, os.path.join(OUT, folder, o.name + ".obj"), folder == "ordered")
    with open(os.path.join(OUT, "libref.obj"), "wb") as f:
        f.write(coff_object([], [(n, 0, 0, 0x20, 2) for n in LIBRARY_REFERENCES], {}))
    stubs = stand_ins(P, groups)
    breaks = [s[1] for s in stubs if s[0] == "break"]
    with open(os.path.join(OUT, "stubs.obj"), "wb") as f:
        f.write(coff_object([(".text", 0x60500020, b"\xcc" * 16 * len(breaks), [])],
                            [(n, 16 * i, 1, 0x20, 2) for i, n in enumerate(breaks)], {s[1]: s[2] for s in stubs if s[2]}))
    with open(os.path.join(OUT, "stubs.txt"), "w") as f:
        f.write("kind\toriginal address\tsymbol\tstand-in for this link\tused by\n")
        for kind, n, target, a, users in stubs:
            f.write(f"{kind}\t{hex(a) if a else '?'}\t{n}\t{target or 'STUB: int 3'}\t{' '.join(users)}\n")
    original = Image(TARGET_EXE)
    with open(os.path.join(OUT, "rsrc.res"), "wb") as f:
        f.write(resource_file(original.resources()))
    libs = {}
    dll_names = {n.lower(): n for n, _ in original.imports()}
    for path in generated()[2]:
        stem = os.path.splitext(os.path.basename(path))[0]
        b = open(path, "rb").read()
        real = dll_names.get(stem + ".dll", stem + ".dll")  # the linker sorts the import tables by this spelling
        with open(os.path.join(OUT, stem + ".lib"), "wb") as f:
            f.write(re.sub(rb"(DESCRIPTOR_|\x7f)?" + stem.encode() + rb"(\.dll|_NULL_THUNK|\0)",
                           lambda m: m[0].replace(stem.encode(), os.path.splitext(real)[0].encode()), b))
        libs[stem] = stem + ".lib"
    middle = [libs.pop(n) for n in ("binkw32", "mss32", "dinput8")] + list(libs.values())
    objects, engine = [], []
    for o in P.order:
        if o.name == "import_thunks":  # 0x4a4b00: no unit, LINK makes these thunks from the import libraries
            continue
        # The units behind the thunks were a static library: LINK puts everything from libraries behind the last .obj, in the order of the
        # libraries on its command line, and here the thunks of mss32.dll and dinput8.dll and the GUIDs of dxguid.lib stand in the middle.
        (engine if P.middle[o.path] > 0x4a4c00 else objects).append(f"obj\\{o.name}.obj")
        if o.name == LIBRARY_REFERENCES_BEHIND:
            objects.append("libref.obj")
    for folder, library in (("obj", "engine"), ("ordered", "ordered")):
        with open(os.path.join(OUT, library + "_lib.rsp"), "w") as f:
            f.write("\n".join(["/nologo", f"/out:{library}.lib"] + [n.replace("obj", folder, 1) for n in engine]))
        r = subprocess.run([os.path.join(TOOLS, "vc6.sh"), "lib", f"@{library}_lib.rsp"], cwd=OUT, capture_output=True, text=True)
        if r.returncode:
            sys.exit("lib failed: " + r.stdout + r.stderr)
    # /NODEFAULTLIB: match.py compiles without /MT, so the objects ask for LIBC
    lines = (["/nologo", "/MACHINE:IX86", f"/BASE:0x{original.base:x}", "/SUBSYSTEM:WINDOWS", "/INCREMENTAL:NO",
                    "/FIXED:NO", "/OPT:REF", "/OPT:ICF", "/STACK:0x%x,0x%x" % tuple(original.memory[:2]),
                    "/HEAP:0x%x,0x%x" % tuple(original.memory[2:]),
                    "/NODEFAULTLIB:LIBC", "/NODEFAULTLIB:LIBCP", "/NODEFAULTLIB:LIBCI"] + objects +
                   [wine_path(GAMEDATA), "stubs.obj", "rsrc.res"] + middle + ["engine.lib"] + [n + ".lib" for n in SYSTEM + RUNTIME] +
                   ["wsock32.lib", wine_path(os.path.join(linkcheck.ZLIB_OBJECTS, "zlib.lib"))])
    return stubs, {"RallyTrophy": lines,
                   "ordered": ["/ORDER:@order.txt"] + ["ordered" + n[3:] if n.startswith("obj\\") else "ordered.lib" if n == "engine.lib" else n
                                                       for n in lines]}


def run(tag, output, lines):
    """Run LINK; returns the counts of its messages. Stops the script if there is no image."""
    if not os.path.exists(mklinker.OUT):
        mklinker.main()
    path = os.path.join(OUT, output)
    if os.path.exists(path):
        os.remove(path)
    with open(os.path.join(OUT, tag + ".rsp"), "w") as f:
        f.write("\n".join([f"/OUT:{output}", f"/MAP:{tag}.map"] + lines))
    r = subprocess.run([os.path.join(TOOLS, "vc6.sh"), LINKER, f"@{tag}.rsp"], cwd=OUT, capture_output=True, text=True)
    log = (r.stdout + r.stderr).replace("\r", "")
    with open(os.path.join(OUT, "link.log"), "a") as f:
        f.write(f"== {tag}\n{log}")
    codes = Counter(re.findall(r"\b(LNK\d+)", log))
    errors = [line for line in log.splitlines() if re.search(r"error LNK|LNK4037|LNK4006|LNK4088", line)]
    print(f"link {tag}: exit {r.returncode}, messages {dict(sorted(codes.items()))} "
          "(LNK4044: /alternatename lines in our sources, ignored)")
    for line in errors[:20]:
        print("      " + line)
    if r.returncode or not os.path.exists(path):
        sys.exit("no image: see build/link/link.log")
    os.chmod(path, 0o444)  # not executable
    return Image(path)


def read_map(tag):
    """({public symbol: address}, {(unit, static symbol): address}, [(address, library:member)])"""
    publics, statics, library, static = {}, {}, [], False
    for line in open(os.path.join(OUT, tag + ".map"), encoding="latin1"):
        static |= line.startswith(" Static symbols")
        m = re.match(r" [0-9a-f]{4}:[0-9a-f]{8}  +(\S+) +([0-9a-f]{8}) .{3} ?(\S*)$", line.rstrip("\n"))
        if not m:
            continue
        name, a, home = m[1], int(m[2], 16), re.sub("^(engine|ordered):", "", m[3])  # our own library: units like the others
        if static and "$$" in name:
            publics.setdefault(name, a)      # one of unique_statics(): the unit is in the name
        elif static:
            statics[(home[:-4] if home.endswith(".obj") else home, name)] = a
        else:
            publics.setdefault(name, a)
            if ":" in home:
                library.append((a, home))
    return publics, statics, sorted(library)


class Layout:
    """Where one linked image has the functions and variables whose original address is known."""

    def __init__(self, P, tag, image, home):
        self.P, self.image = P, image
        self.publics, self.statics, self.library = read_map(tag)
        self.bodies = {}                 # our address -> [original addresses, size, names]
        self.at = {}                     # symbol key -> our address
        for n, key, o, k in code_symbols(P):
            a = self.publics.get(n)
            if a is None:
                continue                 # /OPT:REF dropped it
            lo, hi = o.extent(k)
            body = self.bodies.setdefault(a, [set(), hi - lo, []])
            body[2].append(n)
            self.at[key] = a
            if key in home:
                body[0].add(home[key])
        for key, (o, k) in P.everything.items():
            if key not in self.at and not o.code(k):
                a = self.publics.get(key) if isinstance(key, str) else self.statics.get((o.name, key[1]))
                if a is not None:
                    self.at[key] = a
        self.functions = {}              # original address -> our address, for the functions match.py checks
        for key, a in P.S["markers"].items():
            if key in self.at and a < LIBRARY:
                self.functions.setdefault(a, self.at[key])

    def breaks(self):
        """[(original address, our address, step)]: where the distance to the original changes."""
        out, last = [], 0
        for a, v in sorted(self.functions.items()):
            if v - a != last:
                out.append((a, v, v - a - last))
                last = v - a
        return out

    def references(self, home):
        """Follow every address in our code that sits in a function equal to the original."""
        P, forward, backward, count, dead, functions = self.P, defaultdict(set), defaultdict(set), 0, Counter(), 0
        breaks = {self.publics[s] for s in self.breakers}
        for n, key, o, k in code_symbols(P):
            if key not in self.at or key not in home or not P.overlay(o, k, home[key])[0]:
                continue
            functions += 1
            code, relocs = o.content(k)
            here, there = self.at[key], home[key]
            for r, s, t in relocs:
                name, _, sec, _, _ = o.syms[s]
                if t not in (DIR32, REL32) or sec < 0 or name.startswith(("__imp_", ".", "$L")):
                    continue
                if t == DIR32 and there + r not in P.S["exe_relocs"]:
                    continue
                add = struct.unpack_from("<i", code, r)[0]
                target = (P.u32(there + r) - add + (there + r + 4) * (t == REL32)) & 0xFFFFFFFF
                ours = (self.image.u32(here + r) - add + (here + r + 4) * (t == REL32)) & 0xFFFFFFFF
                if not BASE <= target < END:
                    continue
                count += 1
                forward[target].add(ours)
                backward[ours].add((target, name))
                if ours in breaks:
                    dead[name] += 1
        split = {t: v for t, v in forward.items() if len(v) > 1 and t >= DATA}
        merged = {v: sorted({t for t, _ in ts}) for v, ts in backward.items() if v >= self.image.sections[".data"][0] and
                  len({t for t, _ in ts}) > 1 and not all(n.startswith(("??_C@", "??_R0", "$SG", "__real@")) for _, n in ts)}
        return functions, count, split, merged, dead


def homes(P):
    """({symbol key: original address}, rows of the initializer table): P.where and what the initializer table adds to it."""
    rows, address, guards = linkcheck.align_initializers(P)
    home, unit = dict(P.where), {o.name: o for o in P.objs}
    for name, symbol, i in rows:
        if name and i is not None:
            o = unit[name]
            k = next(k for k, s in o.syms.items() if s[0] == symbol and s[2] > 0)
            home[P.key(o, k)] = address[i]
            for s, a in P.overlay(o, k, address[i])[1]:
                if o.syms[s][2] > 0 and o.syms[s][0].startswith("_$E"):
                    home[P.key(o, s)] = a
    return home, rows, address


def selections(P):
    """{name in the link: True for an inline or template function (COMDAT "any"), False for an out-of-line one}"""
    out = {}
    for n, _, o, k in code_symbols(P):
        out[n] = o.selection.get(o.syms[k][2]) == 2
    return out


def fold_report(P, layout, inline):
    """Bodies the original has once and our image several times. LINK 6 merges an inline or template function only with others of
    that sort, and an out-of-line function only with out-of-line ones, so such an address says which sort a function was."""
    copies, mixed, alike = defaultdict(list), [], []
    for v, (origs, size, names) in sorted(layout.bodies.items()):
        for a in origs:
            copies[a].append((v, size, names))
    for a, bodies in sorted(copies.items()):
        if len(bodies) < 2:
            continue
        sorts = [{inline[n] for n in names} for _, _, names in bodies]
        text = "; ".join(f"{'inline' if True in s else 'out of line'}: {len(names)} ({' '.join(n[:50] for n in names[:3])})"
                         for s, (_, _, names) in zip(sorts, bodies))
        (mixed if {True} in sorts and {False} in sorts else alike).append((f"0x{a:x} {text}", sum(b[1] for b in bodies[1:])))
    assert all(len({inline[n] for n in names}) == 1 for _, _, names in layout.bodies.values()), "a body holds both sorts"
    return mixed, alike


def order_file(P, layout, home):
    """Every function of our objects that has an original address, in that order. A body the linker merged brings all its names."""
    order = set()
    for n, key, _, _ in code_symbols(P):
        a = home.get(key)
        if a is None and key in layout.at:
            a = min(layout.bodies[layout.at[key]][0], default=None)
        if a is not None and BASE <= a < LIBRARY:
            order.add((a, n[1:] if n[0] == "_" else n))  # LINK puts the underscore of a C name back
    with open(os.path.join(OUT, "order.txt"), "w") as f:
        f.write("\n".join(n for _, n in sorted(order)))
    return order


def explain(P, layout, initializers):
    """[(line, bytes)]: what stands at each place where the ordered image leaves the original's layout."""
    out, places = [], sorted(layout.bodies)
    known = sorted(layout.functions)
    entries = sorted(e for e in set(P.S["entries"]) | set(initializers) if BASE + 0x1000 <= e < LIBRARY)
    in_sequence = increasing([layout.functions[a] for a in known])
    copies = defaultdict(list)
    for v, (origs, _, _) in layout.bodies.items():
        for a in origs:
            copies[a].append(v)
    previous, delta, moved = 0, 0, []
    for n, a in enumerate(known):
        v = layout.functions[a]
        if n not in in_sequence:        # the linker kept another name of a merged body
            other = " ".join(layout.bodies.get(v, (0, 0, ["?"]))[2][:2])[:90]
            out.append((f"0x{a:x} is at 0x{v:x}: merged there with the same body ({other}); the original keeps two", 0))
            moved.append(a)
            continue
        step = v - a - delta
        if step and previous:
            lo, hi = layout.functions[previous], v
            extra = []
            for p in places[bisect_right(places, lo):bisect_left(places, hi)]:
                origs, size, names = layout.bodies[p]
                if not origs:
                    extra.append(f"+{size} {names[0][:60]} (not in the original)")
                elif not any(previous < x < a for x in origs) or any(len(copies[x]) > 1 for x in origs):
                    extra.append(f"+{size} {names[0][:60]} (second copy of 0x{min(origs):x})")
            missing = [e for e in entries if previous < e < a and e not in copies]
            extra += [f"-{min([x for x in entries if x > e], default=LIBRARY) - e} 0x{e:x} (missing here)" for e in missing]
            extra += [f"0x{m:x} is not here (above)" for m in moved]
            out.append((f"0x{a:x} {step:+}: " + ("; ".join(extra) or f"code behind 0x{previous:x} that no list and no object of ours has, or another size"), step))
        previous, delta, moved = a, v - a, []
    return out


def library_order(P, layout):
    """[(library:member, our address, original address or None)] in our order, one per member."""
    signatures = defaultdict(list)
    for n, code, mask in linkcheck.library_functions(RUNTIME[:3]):
        signatures[n].append((code, mask))
    text = bytes(P.image[LIBRARY - BASE:FUNCLETS - BASE])
    members = {}
    names = defaultdict(list)
    for n, a in layout.publics.items():
        names[a].append(n)
    for a, member in layout.library:
        if member.split(":")[0] not in RUNTIME or not layout.image.sections[".text"][0] <= a < layout.image.sections[".rdata"][0]:
            continue
        entry = members.setdefault(member, [a, None])
        for n in names[a] if entry[1] is None else ():
            if LIBRARY <= P.where.get(n, 0) < FUNCLETS:  # our code calls it
                entry[1] = P.where[n] - (a - entry[0])
                break
            for code, mask in signatures.get(n, ()):
                if len(code) - len(mask) < 12:
                    continue
                pattern = b"".join(b"." if i in mask else re.escape(code[i:i + 1]) for i in range(len(code)))
                found = [m.start() + LIBRARY for m in re.finditer(pattern, text, re.S)]
                if len(found) == 1:
                    entry[1] = found[0] - (a - entry[0])
                    break
    return [(m, a, b) for m, (a, b) in sorted(members.items(), key=lambda x: x[1][0])]


def increasing(values):
    """Positions of the longest strictly increasing subsequence."""
    tails, ends, before = [], [], []
    for n, v in enumerate(values):
        i = bisect_left(tails, v)
        tails[i:i + 1], ends[i:i + 1] = [v], [n]
        before.append(ends[i - 1] if i else None)
    n, out = ends[-1] if ends else None, set()
    while n is not None:
        out.add(n)
        n = before[n]
    return out


def longest_run(values):
    return len(increasing(values))


ENCRYPTED = (0x4C0000, 0x4C5000)  # this part of .text is stored encrypted in the protected file: nothing to compare


def our_place(P, layout, original, members):
    """{address in our image: address in the original} at the points where the distance is known; it holds up to the next point."""
    place = {}
    for v, (origs, _, _) in layout.bodies.items():          # a merged body: the nearest of its original addresses
        if origs:
            place[v] = min(origs, key=lambda a: abs(a - v))
    for _, v, a in members:                                  # library members; the ones that were not found follow the one in front
        if a:
            place[v] = a
    zlib = [v for n, v in layout.publics.items() if n == "_inflateReset"]
    place.update({zlib[0]: ZLIB} if zlib else {})
    # .rdata, .data and the exception funclets: alike runs of words (16 bytes for the funclets), in order; addresses count as alike here
    ours = layout.image
    theirs_reloc, ours_reloc = set(original.relocations()), set(ours.relocations())

    def words(image, relocated, start, end, step):
        out = []
        for a in range(start, end, step):
            b = bytearray(image.m[a - image.base:a - image.base + step])
            for r in range(a - 3, a + step):
                if r in relocated:
                    for i in range(max(r, a), min(r + 4, a + step)):
                        b[i - a] = 0xEE
            if step == 16:                                   # the distance of a jump
                b = bytearray(re.sub(rb"\xe9....", b"\xe9\xee\xee\xee\xee", bytes(b), flags=re.S))
            out.append(bytes(b))
        return out
    text, rdata, data = (ours.sections[n][0] for n in (".text", ".rdata", ".data"))
    funclets = text + int(re.search(r"0001:([0-9a-f]+) [0-9a-f]+H \.text\$x", open(
        os.path.join(OUT, layout.tag + ".map"), encoding="latin1").read())[1], 16)
    for step, a, a_end, v, v_end in ((16, FUNCLETS, RDATA, funclets, rdata), (4, RDATA, original.used(RDATA, DATA), rdata, ours.used(rdata, data)),
                                     (4, DATA, BSS, data, data + BSS - DATA)):
        x, y = words(original, theirs_reloc, a, a_end, step), words(ours, ours_reloc, v, v_end, step)
        for i, j, n in difflib.SequenceMatcher(None, x, y, autojunk=False).get_matching_blocks():
            if n:
                place.setdefault(v + step * j, a + step * i)
    for key, v in layout.at.items():                         # variables without an initial value
        a = P.where.get(key)
        if a is not None and BSS <= a < END:
            place[v] = a
    return sorted(place.items())


def byte_report(P, layout, original, members):
    """[(section, bytes, equal at the same address, equal at another address, not comparable, Counter of the rest)] of the linked image.

    An address field (4 bytes) is equal if it leads to the same thing as the original's, wherever that stands in our image.
    Everything else is compared as it is. A byte of the original counts as "at another address" when the piece of ours that belongs to
    it has the same byte."""
    ours, places = layout.image, our_place(P, layout, original, members)
    starts = [v for v, _ in places]

    def original_of(v):
        i = bisect_right(starts, v) - 1
        return None if i < 0 else places[i][1] + v - starts[i]

    def fields(image):
        """{address of a field: what it refers to}, from the base relocations"""
        return {r: image.u32(r) for r in image.relocations() if r < image.base + image.size - 4}

    theirs, mine = fields(original), fields(ours)
    calls = {}                                               # our field -> target, from the objects' own relocations
    for _, key, o, k in code_symbols(P):
        if key in layout.at:
            for r, _, t in o.content(k)[1]:
                if t == REL32:
                    f = layout.at[key] + r
                    calls[f] = (f + 4 + ours.u32(f)) & 0xFFFFFFFF
    mine.update(calls)

    def same(v, a, at_field):
        """Bytes equal: 1 for a plain byte; for the bytes of an address field the comparison of what it refers to."""
        if at_field is None:
            return ours.m[v - ours.base] == original.m[a - original.base]
        d = v - at_field
        target = (a - d + 4 + original.u32(a - d)) & 0xFFFFFFFF if at_field in calls else theirs.get(a - d)
        body = layout.bodies.get(mine[at_field], ((),))[0]    # a merged body of ours has several original addresses
        return target is not None and (target == mine[at_field] or original_of(mine[at_field]) == target or target in body)

    covering = {f + i: f for f in mine for i in range(4)}
    out = []
    for name, start, end in (("game's code", BASE + 0x1000, LIBRARY), ("runtime library", LIBRARY, ZLIB), ("zlib", ZLIB, FUNCLETS),
                             ("exception funclets", FUNCLETS, original.used(FUNCLETS, RDATA)), (".rdata", RDATA, original.used(RDATA, DATA)),
                             (".data", DATA, original.used(DATA, BSS))):
        size = ours.base + ours.size
        here, moved, matched = set(), set(), {}
        for a in range(start, end):
            if a < size and same(a, a, covering.get(a)):
                here.add(a)
        hi = len(starts)
        for i in range(hi):
            v, a = places[i]
            stop = starts[i + 1] if i + 1 < hi else v + 0x1000
            if a >= end or a + stop - v <= start:
                continue
            for n in range(max(0, start - a), min(stop - v, end - a)):
                matched.setdefault(a + n, []).append(v + n)
        for a, vs in matched.items():
            if a not in here and any(v < size and same(v, a, covering.get(v)) for v in vs):
                moved.add(a)
        hidden = {a for a in range(max(start, ENCRYPTED[0]), min(end, ENCRYPTED[1])) if a not in here and a not in moved} \
            if start < ENCRYPTED[1] and end > ENCRYPTED[0] else set()
        rest = Counter()
        runs = defaultdict(list)
        for a in range(start, end):
            if a in here or a in moved or a in hidden:
                continue
            kind = ("bytes of an address field" if any(a - i in theirs for i in range(4)) or any(v in covering for v in matched.get(a, ())) else
                    "padding or zero" if original.m[a - BASE] in (0, 0x90, 0xCC) else
                    "different bytes" if a in matched else "nothing of ours belongs there")
            rest[kind] += 1
            if runs[kind] and runs[kind][-1][1] == a:
                runs[kind][-1][1] = a + 1
            else:
                runs[kind].append([a, a + 1])
        out.append((name, end - start, len(here), len(moved), len(hidden), rest, runs))
    return out


def settings(original, ours):
    names = (("linker", "linker"), ("base", "base"), ("subsystem", "subsystem"), ("versions", "OS, image, subsystem version"),
             ("section_align", "section alignment"), ("file_align", "file alignment"), ("headers", "size of headers"),
             ("memory", "stack and heap (reserve, commit)"), ("flags", "characteristics"), ("dll_flags", "DLL characteristics"),
             ("checksum", "checksum"))
    show = lambda v: hex(v) if isinstance(v, int) else " ".join(map(hex, v)) if isinstance(v, (tuple, list)) else v
    return [(label, show(getattr(original, n)), show(getattr(ours, n))) for n, label in names]


def print_bytes(report, show):
    """The honest number: how much of the original's file image our link reproduces, byte for byte, as the linker placed it."""
    total = [sum(r[i] for r in report) for i in (1, 2, 3, 4)]
    print(f"\nbytes of the linked image against the original's (an address field is equal if it leads to the same thing):\n"
          f"{'':20}{'bytes':>9}{'equal, same address':>21}{'equal, moved':>14}{'encrypted':>11}{'rest':>8}  the rest is")
    for name, size, here, moved, hidden, rest, _ in report:
        print(f"{name:20}{size:9}{here:21}{moved:14}{hidden:11}{sum(rest.values()):8}  " + ", ".join(f"{n} {k}" for k, n in rest.most_common()))
    print(f"{'total':20}{total[0]:9}{total[1]:21}{total[2]:14}{total[3]:11}{total[0] - sum(total[1:]):8}")
    known = total[0] - total[3]
    print(f"equal at the original's address: {total[1]} of {total[0]} bytes = {100 * total[1] / total[0]:.2f} %; equal wherever our linker put them: "
          f"{total[1] + total[2]} of the {known} that can be read = {100 * (total[1] + total[2]) / known:.2f} %")
    show("bytes", [f"{name}: {kind} 0x{a:x}..0x{b - 1:x} ({b - a})" for name, *_, runs in report for kind, rs in runs.items() for a, b in rs])


def main(argv):
    wanted = set(argv[argv.index("--list") + 1].split(",")) if "--list" in argv else set()
    show = lambda group, lines: [print("      " + line) for line in lines] if wanted & {"all", group} else None
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, "link.log"), "w").close()
    steps = ["mkimplib.py", "zlibcheck.py"] + ([] if "--no-data" in argv else ["mkdata.py"])
    for r, step in [(subprocess.Popen([sys.executable, "-I", os.path.join(TOOLS, s)], stdout=subprocess.PIPE, text=True), s) for s in steps]:
        text = r.communicate()[0]
        if r.returncode:
            sys.exit(f"{step} failed:\n{text}")
    P = Program()
    groups = classify_undefined(P)
    home, rows, address = homes(P)
    stubs, lines = prepare(P, groups)
    kinds = Counter(s[0] for s in stubs)
    print(f"stand-ins: {dict(kinds)}, listed in build/link/stubs.txt")
    show("stubs", [f"{s[0]:7} {hex(s[3]) if s[3] else '?':9} {s[1]} -> {s[2] or 'STUB: int 3'}" for s in stubs])

    images = {"RallyTrophy": run("RallyTrophy", "RallyTrophy.exe", lines["RallyTrophy"])}
    units = Layout(P, "RallyTrophy", images["RallyTrophy"], home)
    order_file(P, units, home)
    images["ordered"] = run("ordered", "ordered.image", lines["ordered"])
    ordered = Layout(P, "ordered", images["ordered"], home)
    original = Image(TARGET_EXE)

    table = settings(original, images["RallyTrophy"])
    print(f"settings: {sum(a == b for _, a, b in table)} of {len(table)} header fields equal")
    show("settings", [f"{n:36} {a:32} {'=' if a == b else b}" for n, a, b in table])
    theirs, mine = original.imports(), images["RallyTrophy"].imports()
    print(f"imports: DLL order {'equal' if [d for d, _ in theirs] == [d for d, _ in mine] else 'DIFFERS'} "
          f"({' '.join(d for d, _ in theirs)}); functions {sum(len(f) for _, f in theirs)} / {sum(len(f) for _, f in mine)}, "
          f"DLLs with the same functions {sum(set(f) == set(g) for (_, f), (_, g) in zip(theirs, mine))}, "
          f"in the same order {sum(f == g for (_, f), (_, g) in zip(theirs, mine))} of {len(theirs)}")
    show("imports", [f"{d}: only original {sorted(set(f) - set(g))}, only ours {sorted(set(g) - set(f))}"
                     for (d, f), (_, g) in zip(theirs, mine) if set(f) != set(g)])
    same = [r[:3] + r[4:] for r in original.resources()] == [r[:3] + r[4:] for r in images["RallyTrophy"].resources()]
    print(f"resources: {len(original.resources())} entries, {'equal' if same else 'NOT equal'} after the link")
    a, b = original.rich(), images["RallyTrophy"].rich()
    show("rich", [f"{'tool %#x' % k[0]} build {k[1]:5} {PRODUCTS.get(k, ''):28} original {a.get(k, 0):4}  ours {b.get(k, 0):4}"
                  for k in sorted(set(a) | set(b))])

    print(f"\n{'':46}{'original':>10}{'units':>10}{'ordered':>10}")
    row = lambda label, *v: print(f"{label:46}" + "".join(f"{x:>10}" for x in v))

    def sizes(image, layout):
        s, m = image.sections, {}
        text, rdata, data = s[".text"][0], s[".rdata"][0], s[".data"][0]
        if layout is None:
            library, funclets, bss = LIBRARY, FUNCLETS, None
            zlib = FUNCLETS - ZLIB
        else:
            library = min(a for a, m_ in layout.library if m_.startswith("libcpmt"))
            funclets = text + int(re.search(r"0001:([0-9a-f]+) [0-9a-f]+H \.text\$x", open(
                os.path.join(OUT, layout.tag + ".map"), encoding="latin1").read())[1], 16)
            zlib = funclets - layout.publics.get("_inflateReset", funclets)
        relocs = [r for r in image.relocations() if r < (END if layout is None else 1 << 31)]
        return [library - text, funclets - library - zlib, zlib, image.used(text, rdata) - funclets,
                image.used(rdata, data) - rdata, image.used(data, data + s[".data"][2]) - data,
                (END if layout is None else data + s[".data"][1]) - data, s[".rsrc"][1], len(relocs),
                (text, rdata, data)]

    units.tag, ordered.tag = "RallyTrophy", "ordered"
    for layout in (units, ordered):
        layout.breakers = [s[1] for s in stubs if s[0] == "break"]
    columns = [sizes(original, None), sizes(images["RallyTrophy"], units), sizes(images["ordered"], ordered)]
    for i, label in enumerate((".text: the game's own code", ".text: runtime libraries and thunks", ".text: zlib 1.1.3 (third_party)",
                               ".text: exception funclets", ".rdata", ".data, initialized part", ".data with .bss (original: page-rounded)",
                               ".rsrc", "address fields the linker filled in")):
        row(label, *(c[i] for c in columns))
    total = len({a for a in P.S["markers"].values() if a < LIBRARY})
    row("functions placed", total, len(units.functions), len(ordered.functions))
    row("  at their original address", total, *(sum(a == v for a, v in x.functions.items()) for x in (units, ordered)))
    row("  in the original's order", total, *(longest_run([v for _, v in sorted(x.functions.items())]) for x in (units, ordered)))
    row("  places where the distance changes", 0, *(len(x.breaks()) for x in (units, ordered)))
    row("  first address that differs", "-", *(hex(x.breaks()[0][0]) for x in (units, ordered)))
    # An include that looks unused can carry data or a static initializer that only the original's size shows.
    lost = [label for label, i in ((".text of the game", 0), (".data", 5)) if columns[1][i] != columns[0][i]]
    data = {key: a for key, a in home.items() if RDATA <= a < END and key in units.at and
            not (key if isinstance(key, str) else key[1]).startswith(("$", "??_C@", "__real@"))}
    for lo, hi, label in ((RDATA, DATA, ".rdata"), (DATA, BSS, ".data"), (BSS, END, ".bss")):
        part = [(a, key) for key, a in data.items() if lo <= a < hi]
        row(f"our public {label} items: in the original's order", len(part), *(longest_run([x.at[key] for _, key in sorted(part, key=str)])
                                                                for x in (units, ordered)))
    members = library_order(P, units)
    placed = [b for _, _, b in members if b]
    row("runtime members (found in the original)", len(placed), len(members), "")
    row("  in the original's order", len(placed), longest_run(placed), "")
    show("crt", [f"0x{a:x} {hex(b) if b else 'not found':9} {m}" for m, a, b in members])
    table_at = units.publics["___xc_a"]
    slots = (units.publics["___xc_z"] - table_at) // 4
    aligned = sum(1 for n, s, i in rows if s and i is not None)
    row("static initializers", len(address), sum(1 for r in rows if r[1]), "")
    row("  aligned with the original, in its order", len(address), aligned, "")
    linked = [units.image.u32(table_at + 4 * i) for i in range(slots)]
    unit = {o.name: o for o in P.objs}
    expected = [units.publics.get(public(unit[n], s), units.publics.get(s)) for n, s, _ in rows if s]
    row("  table in the image as expected", "", "yes" if [x for x in linked if x in set(expected)] == expected else "NO", "")

    steps = explain(P, ordered, address.values())
    first, inline = units.breaks()[0], selections(P)
    run_of = sorted(units.functions.items())
    stay = increasing([v for _, v in run_of])
    leave = Counter(all(inline[n] for n in units.bodies[v][2]) for i, (_, v) in enumerate(run_of) if i not in stay)
    print(f"\nunits: first departure at 0x{first[0]:x} (ours 0x{first[1]:x}); functions out of the original's order: "
          f"{leave[True]} inline or template, {leave[False]} out of line (--list units)")
    show("units", [f"0x{a:x} at 0x{v:x} {'inline' if inline[units.bodies[v][2][0]] else 'out of line'} {units.bodies[v][2][0]}"
                   for i, (a, v) in enumerate(run_of) if i not in stay])
    mixed, alike = fold_report(P, ordered, inline)
    print(f"bodies the original merges and we do not: {len(mixed)} because we have some of the names inline and some out of line, "
          f"{len(alike)} because they refer to different symbols (--list folds)")
    show("folds", [t for t, _ in mixed] + ["-- different symbols"] + [t for t, _ in alike])
    print(f"ordered: {len(steps)} places differ, {sum(b for _, b in steps if b > 0):+} and {sum(b for _, b in steps if b < 0):+} bytes (--list order)")
    show("order", [t for t, _ in steps])
    functions, count, split, merged, dead = units.references(home)
    print(f"references: {count} addresses in {functions} functions equal to the original followed through the image; variables of the original that are "
          f"two in ours: {len(split)}; two variables of the original that are one in ours: {len(merged)}; calls that end in an int 3: {dict(dead)}")
    back = defaultdict(list)
    for key, a in home.items():
        back[a].append(key if isinstance(key, str) else key[1])
    show("data", [f"split 0x{t:x}: {' '.join(hex(x) for x in sorted(v))} {' '.join(back[t][:4])}" for t, v in sorted(split.items())] +
         [f"merged {hex(v)}: {' '.join(f'0x{t:x} {back[t][:1]}' for t in ts)}" for v, ts in sorted(merged.items())])
    show("initializers", [f"{n or '-'} {s or 'missing'} {'extra' if i is None else hex(address[i])}" for n, s, i in rows if i is None or not s])
    print_bytes(byte_report(P, units, original, members), show)
    forced = byte_report(P, ordered, original, library_order(P, ordered))
    here, size = sum(r[2] for r in forced), sum(r[1] for r in forced)
    shifted = [f"{n} 0x{v[0]:x} (original 0x{original.sections[n][0]:x})" for n, v in units.image.sections.items()
               if n in (".rdata", ".data") and v[0] != original.sections[n][0]]
    if shifted:
        print("no byte of these sections can stand at its address, they start on another page: " + ", ".join(shifted))
    print(f"the same with the order of the functions forced (/ORDER): {here} of {size} bytes at the original's address = {100 * here / size:.2f} %")
    print("size check: " + (f"FAILED, {' and '.join(lost)} no longer has the original's size" if lost else "game code and .data have the original's size"))
    return 1 if lost else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
