#!/usr/bin/env python3
"""Relocation-set audit: does a function reference the same SET of objects as the original, in any order?

reloccheck.py pairs relocations by position, so NONMATCHING functions (shifted code) leave most fields unpaired.
This compares order-insensitive multisets instead. Built side: every relocated field of the function in build/obj
(run match.py first), resolved to an original address the way reloccheck.py does (name, marker, learned
symbol->address, imports by API name); string literals and __real@ float constants by content: the literal's bytes
against the bytes at an unclaimed original target. Original side: every base-relocated absolute field and every
call/jmp rel32 leaving the function (objdump over the compared size). Targets inside the function (jump tables,
labels) are dropped on both sides. Differences print one block per function:
  ours only      built reference nothing in the original matches (symbol, content); a symbol with no learned
                 address (code thunks, unpaired statics) absorbs one original-only leftover instead
  original only  original references nothing in the build matches (address; string text / float value when it is one)
Expected noise: an inlined helper or a duplicated load present on one side only; scheduling that reloads a global.
A wrong string, constant, global or callee shows up as a pair (one ours-only line, one original-only line).

usage: relocset.py [--quiet] [--all] [FILE...]   (default: NONMATCHING functions of every file)
  --quiet  summary line only      --all  MATCH functions too (sanity check: should be silent)
"""
import os
import re
import struct
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import ROOT  # noqa: E402
from objcmp import IMAGE_BASE, disasm  # noqa: E402
from reloccheck import DIR32, REL32, bare, embedded_address, literal, survey  # noqa: E402
from triage import original_size  # noqa: E402


def peek(pe, va):
    """Short description of the bytes at original address `va`: string text or float, else ''."""
    try:
        d = pe.b[pe.rva_to_off(va - IMAGE_BASE):][:48]
    except ValueError:
        return ""
    s = d.split(b"\0")[0]
    out = []
    if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
        out.append(repr(s.decode()))
    if len(d) >= 4:
        f = struct.unpack("<f", d[:4])[0]
        if f == f and (f == 0 or 1e-6 < abs(f) < 1e7):
            out.append("float %g" % f)
    return " ".join(out)


def main(argv):
    quiet, every = "--quiet" in argv, "--all" in argv
    chosen = {os.path.relpath(os.path.abspath(a), ROOT) for a in argv if not a.startswith("--")}
    S = survey()
    pe, markers, expected, import_name = S["pe"], S["markers"], S["expected"], S["import_name"]
    redirected = S["redirected"]

    def u32(va):
        return struct.unpack_from("<I", pe.b, pe.rva_to_off(va - IMAGE_BASE))[0]

    slots = {}  # original IAT slot address -> API name, learned from the paired import sites
    for s in S["sites"]:
        if s[8] == "import" and s[9]:
            slots[s[7]] = bare(s[9])
    exe_relocs = S["exe_relocs"]
    shared = {u32(va + 2) for va in redirected}  # the SecuROM slot behind every redirected import call

    reloc_set = set(exe_relocs)
    total = diffs = nfun = 0
    for file, address, name, nonmatching, obj, code, info in S["funcs"]:
        if (chosen and file not in chosen) or not (nonmatching or every):
            continue
        nfun += 1
        size = original_size(obj, name, address, pe, exe_relocs)
        later = [e for e in S["entries"] if e > address]
        if nonmatching:  # the inventory size can be short of the real function: read as far as the build is long
            size = max(size, min(len(code), later[0] - address if later else len(code)))
        else:
            size = min(size, len(code))  # a MATCH may be a prefix of a longer original (folded tail)
        image = pe.b[pe.rva_to_off(address - IMAGE_BASE):][:size]
        inside = lambda va: address <= va < address + size
        # original side: [(address-or-api, site va)]
        orig = Counter()
        for r in exe_relocs:
            if address <= r < address + len(image) - 3:
                v = u32(r)
                if r - 2 in redirected:
                    orig[("api", bare(redirected[r - 2]))] += 1
                elif v in slots:
                    orig[("api", slots[v])] += 1
                elif not (address <= v < address + max(size, len(code)) + 15 and (v in reloc_set or v < address + size)):  # labels, jump tables (relocated slots)
                    orig[("addr", v)] += 1
        for a, text in disasm(image, address):
            m = re.match(r"(?:call|jmp)\s+0x([0-9a-f]+)$", text)
            if m and 0x401000 <= int(m.group(1), 16) < 0x4e0000 and not inside(int(m.group(1), 16)):  # .text only
                orig[("addr", int(m.group(1), 16))] += 1
        # built side
        ours, pending = [], []  # resolved (key, label); content literals still to place
        for off, (rtype, value, secnum, sclass, symtype, data) in sorted(info.get("relocs", {}).items()):
            if rtype not in (DIR32, REL32):
                continue
            symbol, addend = info["targets"][off], struct.unpack_from("<i", code, off)[0]
            static = sclass in (3, 6) or symbol.startswith((".", "$", "??_C@", "__real@"))
            key = (obj, symbol) if static else symbol
            if symbol == "__except_list" or secnum == -1 or (secnum == info["secnum"] and 0 <= value + addend - info["start"] < len(code)):
                continue  # fs:[0] offset, or inside the function
            if embedded_address(symbol) in shared:  # DAT_ named import slot: which API is unknown here
                ours.append((("slot", symbol), symbol))
            elif embedded_address(symbol) is not None:
                ours.append((("addr", embedded_address(symbol) + addend), symbol))
            elif symbol.startswith("__imp_"):
                ours.append((("api", bare(symbol[6:])), symbol))
            elif key in markers:
                ours.append((("addr", markers[key] + addend), symbol))
            elif literal(symbol, data):
                pending.append((literal(symbol, data), addend, symbol))
            elif key in expected:
                ours.append((("addr", (expected[key] + addend) & 0xFFFFFFFF), symbol))
            else:
                ours.append((("unknown", symbol), symbol))
        left = orig.copy()
        only_ours = []
        for k, label in ours:
            if k[0] == "addr":
                label = f"{label} -> 0x{k[1]:x}"
            if left[k] > 0:
                left[k] -= 1
            else:
                only_ours.append(label)
        for want, addend, symbol in pending:  # place literals on unclaimed original addresses with the same bytes
            hit = None
            for k, n in left.items():
                if n > 0 and k[0] == "addr":
                    try:
                        have = pe.b[pe.rva_to_off(k[1] - addend - IMAGE_BASE):][:len(want)]
                    except ValueError:
                        continue
                    if have == want:
                        hit = k
                        break
            if hit:
                left[hit] -= 1
            else:
                shown = (repr(want.rstrip(b"\0").decode("latin-1")) if want.endswith(b"\0") else
                         "float %g" % struct.unpack("<f" if len(want) == 4 else "<d", want)[0])
                only_ours.append(f"{symbol} = {shown}")
        only_orig = sorted((k for k in left.elements()), key=str)
        unknown = [l for k, l in ours if k[0] == "unknown" and l in only_ours]
        for l in unknown[:len(only_orig)]:  # symbols with no learned address may be any original leftover
            only_ours.remove(l)
            only_orig.pop()
        for k, l in ours:  # an import slot named by address stands for any import the original calls
            apis = [o for o in only_orig if o[0] == "api"]
            if k[0] == "slot" and l in only_ours and apis:
                only_ours.remove(l)
                only_orig.remove(apis[0])
        unknown += [l for k, l in ours if k[0] == "slot"]
        only_ours = [l for l in only_ours if l not in unknown]  # the rest has no original address to compare
        total += 1
        if not only_ours and not only_orig:
            continue
        diffs += 1
        if quiet:
            continue
        print(f"{file} {name} 0x{address:x}{' NONMATCHING' if nonmatching else ''}: "
              f"{len(only_ours)} ours only, {len(only_orig)} original only")
        for l in only_ours:
            print(f"  ours only      {l}")
        for k in only_orig:
            print(f"  original only  " + (f"0x{k[1]:x} {peek(pe, k[1])}".rstrip() if k[0] == "addr" else f"import {k[1]}"))
    print(f"relocset: {nfun} functions, {diffs} differ")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
