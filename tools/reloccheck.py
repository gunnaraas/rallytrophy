#!/usr/bin/env python3
"""Relocation-target audit: does every relocated field of a marked function point where the original's does?

objcmp.py masks linker-filled fields, so a MATCH can still reference the wrong global (two globals stored in
swapped order give identical bytes). This pairs each relocation of the built function (build/obj: run match.py
first) with the original's field at the same place and compares targets: the original's absolute value (DIR32)
or call/jump destination (REL32) against the built symbol + stored addend, resolved
  local        absolute symbols, labels/jump tables inside the function itself
  name         names embedding an address (DAT_/PTR_/FUN_/LAB_/s_/u_/FLOAT_/DOUBLE_..._xxxxxxxx)
               and the renamed ones listed in analysis/globals.csv (name -> address)
  import       __imp_ operands vs the original's API (SecuROM sites through analysis/api_callsites.csv)
  marker       functions marked // FUNCTION|NONMATCHING: RALLYTROPHY 0x... (exact COFF name from build/obj)
  content      string literals and __real@ float constants: their bytes vs the original's bytes at the target
  consistency  anything else: symbol -> address learned over all functions, the majority address is expected
               (string literals, floats and statics per object)
Fields the original relocates where the build has a plain constant are reported as `<none>` [unrelocated].
MATCH functions pair by offset; NONMATCHING ones through runs of equal bytes (difflib, linker fields zeroed),
fields outside such runs are skipped. `+off` is the offset in the original function.
[consistency] and [alias] (several data symbols on one original address) are suspects; the rest are definite.

usage: reloccheck.py [--quiet] [FILE...]   (default: every .c/.cpp under src/)
  --quiet  print only findings for MATCH functions and the summary
exit status: 1 if a MATCH function has a definite (non-consistency) mismatch
"""
import csv
import difflib
import glob
import os
import re
import struct
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import ROOT, TARGET_EXE, marked_functions  # noqa: E402
from objcmp import IMAGE_BASE, PE, coff_function, relocations  # noqa: E402
from triage import sizes_table  # noqa: E402

DIR32, REL32 = 6, 0x14
EMBEDDED = re.compile(r"^(?:DAT|PTR|FUN|LAB|FLOAT|DOUBLE|UNK|s|u|thunk_FUN|switchD|caseD)_(?:\w*_)?([0-9a-fA-F]{8})$")


def embedded_address(symbol):
    """Address in a Ghidra-style name: _DAT_0057ba20, ?DAT_0057ba20@@3HA (not a scope: _?axis@?BE@??FUN_x@...)."""
    m = EMBEDDED.match(re.match(r"[_?]*([^@?]*)", symbol).group(1))
    return int(m.group(1), 16) if m else NAMED.get(qualified(symbol))


def qualified(symbol):
    """Source name of a COFF symbol: ?g_game@@3PAVGame@@A -> g_game, ?DrawFlag@Game@@QAE... -> Game::DrawFlag, _g_x -> g_x."""
    m = re.match(r"\?(\w+)@((?:\w+@)*)@", symbol)
    if m:
        return "::".join([s for s in m.group(2).split("@") if s][::-1] + [m.group(1)])
    m = re.fullmatch(r"[_@](\w+?)(?:\$S\d+|@\d+)?", symbol)
    return m.group(1) if m else None


def named_addresses():
    """{source name: address} of analysis/globals.csv: placeholders (DAT_/FUN_) that have a real name now."""
    out = {}
    with open(os.path.join(ROOT, "analysis", "globals.csv"), newline="") as f:
        for row in csv.DictReader(f):
            assert out.setdefault(row["name"], int(row["address"], 16)) == int(row["address"], 16), row["name"]
    return out


NAMED = named_addresses()


assert embedded_address("?DAT_0057ba20@@3HA") == 0x57ba20 and embedded_address("_PTR_LAB_00401000_004e5000") == 0x4e5000
assert embedded_address("_?axis@?BE@??FUN_00454d10@Car@@QAEXXZ@4VVec3@@A") is None


def bare(api):
    """Import name without C underscore or stdcall decoration: _BinkOpen@8 -> BinkOpen."""
    return re.sub(r"@\d+$", "", api).lstrip("_")


def literal(symbol, data):
    """Bytes of a string literal (through its NUL) or float constant the object defines, else None."""
    if symbol.startswith("??_C@") and b"\0" in data:
        return data[:data.index(b"\0") + 1]
    size = {"__real@4@": 4, "__real@8@": 8}.get(symbol[:9])
    return data[:size] if size and len(data) >= size else None


def zeroed(code, fields):
    """`code` with the 4-byte fields at `fields` and after every call/jmp rel32 opcode zeroed."""
    b = bytearray(code)
    for o in fields:
        b[o:o + 4] = bytes(len(b[o:o + 4]))
    for i in range(len(b)):
        if b[i] in (0xE8, 0xE9):
            b[i + 1:i + 5] = bytes(len(b[i + 1:i + 5]))
    return bytes(b)


def load(sources):
    """[(file, address, name, nonmatching, obj, code, info)] for every marked function with a built object."""
    out = []
    for src in sources:
        obj = os.path.join(ROOT, "build", "obj", os.path.splitext(os.path.basename(src))[0] + ".obj")
        if not os.path.exists(obj):
            continue
        for address, name, nonmatching in marked_functions(src):
            info = {}
            try:
                code, _, info["targets"] = coff_function(obj, name, info)
            except SystemExit:  # symbol missing or ambiguous: match.py reports it
                continue
            out.append((os.path.relpath(src, ROOT), address, name, nonmatching, obj, code, info))
    return out


def survey():
    """Pair and resolve every relocation. Returns a dict: pe, exe_relocs, funcs, markers, import_name, redirected,
    sites, unchecked, code_keys, expected (consistency key -> learned original base address). Also used by relocset.py."""
    pe = PE(TARGET_EXE)
    exe_relocs = relocations(pe)
    funcs = load(sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.c*"), recursive=True)))
    entries = sorted(sizes_table())
    markers = {}  # exact COFF name (or (obj, name) for statics) -> address
    for _, address, _, _, obj, _, info in funcs:
        markers[(obj, info["name"]) if info["static"] else info["name"]] = address
    redirected = {}  # SecuROM sends every import call through one slot; api_callsites.csv names each site
    with open(os.path.join(ROOT, "analysis", "api_callsites.csv")) as f:
        for row in csv.DictReader(f):
            redirected[int(row["site"], 16)] = row["api"].split("!", 1)[1]

    def u32(va):
        return struct.unpack_from("<I", pe.b, pe.rva_to_off(va - IMAGE_BASE))[0]

    def import_name(va, slot):
        """API behind the original's import operand at `va` (holding `slot`), None if unknown."""
        if va - 2 in redirected:
            return redirected[va - 2]
        try:
            return pe.cstr(u32(slot) + 2)  # unbound IAT slot still points at its hint/name entry
        except (ValueError, UnicodeDecodeError, struct.error):
            return None

    sites = []  # (file, func, address, off, symbol, addend, built, orig, kind, key, nonmatching)
    unchecked = 0
    code_keys = set()
    for file, address, name, nonmatching, obj, code, info in funcs:
        relocs = info.get("relocs", {})
        code = code.rstrip(b"\x90\xcc")
        later = [e for e in entries if e > address]
        image = pe.b[pe.rva_to_off(address - IMAGE_BASE):][:max(len(code), later[0] - address if later else 0)]
        ofields = {r - address for r in exe_relocs if address <= r < address + len(image)}
        masked = {i for o in set(relocs) | ofields for i in range(o, o + 4)}
        if len(image) >= len(code) and all(code[i] == image[i] for i in range(len(code)) if i not in masked):
            blocks = [(0, 0, len(code))]  # MATCH (or a matching prefix past the original's end)
        else:  # NONMATCHING: pair offsets through runs of equal bytes, linker fields and call targets zeroed
            blocks = difflib.SequenceMatcher(None, zeroed(code, relocs), zeroed(image, ofields),
                                             autojunk=False).get_matching_blocks()

        def paired(off, lead=2, width=4, inverse=False):
            """Offset on the other side, if `off` sits in an equal run with `lead` equal bytes before it."""
            for a, b, n in blocks:
                a, b = (b, a) if inverse else (a, b)
                if a + lead <= off and off + width <= a + n:
                    return b + off - a
            return None

        for off, (rtype, value, secnum, sclass, symtype, data) in sorted(relocs.items()):
            ooff = paired(off)
            if len(blocks) > 1 and ooff is not None and rtype == DIR32 and ooff not in ofields:
                ooff = None  # zeroed fields pair up anywhere: an absolute field must land on one of the original's
            if ooff is None or rtype not in (DIR32, REL32):
                unchecked += rtype in (DIR32, REL32)
                continue
            symbol = info["targets"][off]
            addend = struct.unpack_from("<i", code, off)[0]
            va = address + ooff
            if rtype == REL32:
                orig = (va + 4 + struct.unpack_from("<i", pe.b, pe.rva_to_off(va - IMAGE_BASE))[0]) & 0xFFFFFFFF
            else:
                orig = u32(va)
            # the original keeps its own copy of string literals and float constants per object: no pooling
            static = sclass in (3, 6) or symbol.startswith((".", "$", "??_C@", "__real@"))
            key, built = (obj, symbol) if static else symbol, None
            local = value + addend - info["start"]
            if secnum == -1:
                kind, built = "local", value + addend
            elif secnum == info["secnum"] and 0 <= local < len(code):
                if len(blocks) > 1:  # a label in shifted code has no reliable counterpart
                    unchecked += 1
                    continue
                kind, built = "local", address + local
            elif embedded_address(symbol) is not None:
                kind, built = "name", embedded_address(symbol) + addend
            elif symbol.startswith("__imp_"):
                kind, api = "import", import_name(va, orig)
                key = api  # shown as the expected value
                built = orig if api is not None and bare(api) == bare(symbol[6:]) else None
            elif key in markers:
                kind, built = "marker", markers[key] + addend
            elif literal(symbol, data):
                kind = "content"  # compare the literal itself with the original's bytes at the target
                want = literal(symbol, data)
                try:
                    have = pe.b[pe.rva_to_off(orig - addend - IMAGE_BASE):][:len(want)]
                except ValueError:
                    have = b""
                built = orig if have == want else None
                key = (repr(have.split(b"\0")[0].decode("latin-1")) if want.endswith(b"\0") else
                       "%r" % struct.unpack("<f" if len(want) == 4 else "<d", have)[0] if len(have) == len(want) else "?")
            else:
                kind = "consistency"
                if symtype & 0x30 == 0x20:
                    code_keys.add(key)  # identical-code folding merges functions: no alias check
            sites.append((file, name, address, ooff, symbol, addend, built, orig, kind, key, nonmatching))
        for ooff in sorted(ofields):  # original holds an address where the build has a plain constant
            off = paired(ooff, inverse=True)
            if off is not None and ooff + 4 <= len(image) and not any(o - 3 <= off <= o + 3 for o in relocs):
                sites.append((file, name, address, ooff, "<none>", 0, struct.unpack_from("<I", code, off)[0],
                              u32(address + ooff), "unrelocated", None, nonmatching))

    bases = defaultdict(Counter)
    for s in sites:
        if s[8] == "consistency":
            bases[s[9]][(s[7] - s[5]) & 0xFFFFFFFF] += 1
    expected = {}
    for key, counter in bases.items():
        (top, n), *rest = counter.most_common()
        if not rest or rest[0][1] < n:
            expected[key] = top
    return dict(pe=pe, exe_relocs=exe_relocs, funcs=funcs, markers=markers, import_name=import_name,
                redirected=redirected, entries=entries, sites=sites, unchecked=unchecked, code_keys=code_keys, expected=expected)


def resolver(S):
    """Shared target resolution for a survey() result (relocset.py, insdiff.py --resolve, x87check.py --resolve).

    Returns (built, original, place):
      built(obj, info, code, off) -> key of the built relocated field at `off`:
          ('addr', original va)  DAT_/marker/learned symbol + addend     ('api', name)  __imp_ operand
          ('slot', symbol)       DAT_ named SecuROM import slot           ('literal', bytes, addend, symbol)
          ('unknown', symbol)    no original address known                ('abs', value)  absolute (fs:0 ...)
          ('inside', offset)     a label / jump table of the function itself (offset from its start)
      original(r) -> key of the original's base-relocated field at va `r`: ('api', name) or ('addr', value)
      place(want, addend, keys) -> the first ('addr', va) of `keys` whose original bytes at va - addend are `want`"""
    pe, redirected, markers, expected = S["pe"], S["redirected"], S["markers"], S["expected"]

    def u32(va):
        return struct.unpack_from("<I", pe.b, pe.rva_to_off(va - IMAGE_BASE))[0]

    slots = {}  # original IAT slot address -> API name, learned from the paired import sites
    for s in S["sites"]:
        if s[8] == "import" and s[9]:
            slots[s[7]] = bare(s[9])
    shared = {u32(va + 2) for va in redirected}  # the SecuROM slot behind every redirected import call

    def built(obj, info, code, off):
        rtype, value, secnum, sclass, symtype, data = info["relocs"][off]
        symbol, addend = info["targets"][off], struct.unpack_from("<i", code, off)[0]
        static = sclass in (3, 6) or symbol.startswith((".", "$", "??_C@", "__real@"))
        key = (obj, symbol) if static else symbol
        if symbol == "__except_list" or secnum == -1:
            return ("abs", value + addend)
        if secnum == info["secnum"] and 0 <= value + addend - info["start"] < len(code):
            return ("inside", value + addend - info["start"])
        if embedded_address(symbol) in shared:
            return ("slot", symbol)
        if embedded_address(symbol) is not None:
            return ("addr", embedded_address(symbol) + addend)
        if symbol.startswith("__imp_"):
            return ("api", bare(symbol[6:]))
        if key in markers:
            return ("addr", markers[key] + addend)
        if literal(symbol, data):
            return ("literal", literal(symbol, data), addend, symbol)
        if key in expected:
            return ("addr", (expected[key] + addend) & 0xFFFFFFFF)
        return ("unknown", symbol)

    def original(r):
        v = u32(r)
        if r - 2 in redirected:
            return ("api", bare(redirected[r - 2]))
        if v in slots:
            return ("api", slots[v])
        return ("addr", v)

    def place(want, addend, keys):
        for k in keys:
            if k[0] == "addr":
                try:
                    have = pe.b[pe.rva_to_off(k[1] - addend - IMAGE_BASE):][:len(want)]
                except ValueError:
                    continue
                if have == want:
                    return k
        return None

    return built, original, place


def main(argv):
    quiet = "--quiet" in argv
    chosen = {os.path.relpath(os.path.abspath(a), ROOT) for a in argv if a != "--quiet"}
    S = survey()
    funcs, sites, unchecked, code_keys, expected = S["funcs"], S["sites"], S["unchecked"], S["code_keys"], S["expected"]
    owners = defaultdict(set)  # address -> data symbols whose majority lands there
    for key, top in expected.items():
        if key not in code_keys:
            owners[top].add(key if isinstance(key, str) else key[1])

    # a literal swapped with a DAT_ operand (`fld c; fmul g` vs `fld g; fmul c`) is reported on the DAT_ side
    named = {(s[0], s[2], (s[6] - s[5]) & 0xFFFFFFFF) for s in sites if s[8] == "name"}
    findings = definite = 0
    counts = Counter()
    aliased = {}  # address -> first site that uses one of several data symbols there
    for file, name, address, off, symbol, addend, built, orig, kind, key, nonmatching in sites:
        if chosen and file not in chosen:
            continue
        counts[kind] += 1
        tag, want = kind, f"0x{orig:x}"
        if kind in ("import", "content"):
            want = f"0x{orig:x} ({key or 'unknown import'})"
            if key is None:
                counts["unverifiable"] += 1
                continue
        if kind == "consistency":
            top = expected.get(key)
            if top is None:
                tag = "consistency: no majority"
            else:
                built = (top + addend) & 0xFFFFFFFF
                if len(owners[top]) > 1:
                    aliased.setdefault(top, (file, name, address, off))
        if built == orig or kind == "content" and (file, address, (orig - addend) & 0xFFFFFFFF) in named:
            continue
        findings += 1
        if kind != "consistency" and not nonmatching:
            definite += 1
        if quiet and nonmatching:
            continue
        shown = f"{symbol}({addend:+#x})" if addend else symbol
        status = "NONMATCHING " if nonmatching else ""
        print(f"{file} {name} 0x{address:x} +0x{off:x}: built {shown} -> "
              f"{'?' if built is None else '0x%x' % built} expected {want} [{status}{tag}]")
    for top, (file, name, address, off) in sorted(aliased.items()):
        findings += 1
        print(f"{file} {name} 0x{address:x} +0x{off:x}: alias 0x{top:x} = {' '.join(sorted(owners[top]))} [alias]")
    functions = sum(1 for f in funcs if not chosen or f[0] in chosen)
    print(f"\n{functions} functions, {sum(counts.values())} relocations checked "
          f"({unchecked} unpaired in NONMATCHING code skipped repo-wide); resolved by "
          f"local {counts['local']}, name {counts['name']}, content {counts['content']}, import {counts['import']} "
          f"({counts['unverifiable']} unverifiable), marker {counts['marker']}, consistency {counts['consistency']}, "
          f"unrelocated {counts['unrelocated']}; {findings} findings, {definite} definite in MATCH functions")
    return 1 if definite else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
