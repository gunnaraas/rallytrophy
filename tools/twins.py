#!/usr/bin/env python3
"""Whole-function twins: for every NONMATCHING function, the most similar functions in the original exe.

Similarity is difflib's ratio over the original's instruction shapes (registers and numbers masked), so a
matched twin (M) is a worked example of the source form, and a NONMATCHING twin (N) is a sibling that the
same fix should carry. Complements idiom.py, which looks up single differing hunks.

usage: twins.py [-k N] [--min R] [ADDRESS ...]    (default: all NONMATCHING, best matched twin first)
       twins.py --diff A B                        shape diff of two originals (what the twin does differently)
"""
import difflib
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import MARKER, TARGET_EXE  # noqa: E402
from objcmp import PE, disasm  # noqa: E402
from sizegap import shape  # noqa: E402
from triage import sizes_table  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LO, HI, BASE = 0x401000, 0x4bcfc6, 0x400000


def status():
    """address -> (nonmatching, file) from the source markers."""
    out = {}
    for f in sorted(glob.glob(os.path.join(ROOT, "src", "*.c*"))):
        for m in MARKER.finditer(open(f, errors="replace").read()):
            out[int(m.group(2), 16)] = (m.group(1) == "NONMATCHING", os.path.relpath(f, ROOT))
    return out


def shapes():
    """address -> [instruction shape] for every inventory function (each disassembled from its own entry)."""
    pe = PE(TARGET_EXE)
    sizes = {a: s for a, s in sizes_table().items() if LO <= a < HI and s > 0}
    # one objdump run: functions laid end to end, split again by running offset
    blob, starts = b"", []
    for a in sorted(sizes):
        o = pe.rva_to_off(a - BASE)
        starts.append((len(blob), a))
        blob += pe.b[o:o + sizes[a]] + b"\x90" * 16  # nop pad resynchronises the disassembler
    res, i = {a: [] for a in sizes}, 0
    for off, text in disasm(blob):
        while i + 1 < len(starts) and starts[i + 1][0] <= off:
            i += 1
        base, a = starts[i]
        if off - base < sizes[a]:
            res[a].append(shape(re.sub(r"\b(call|j\w+)\s+0x[0-9a-f]+", r"\1 T", text)))
    return res


def ratio(a, b, floor):
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    if sm.real_quick_ratio() < floor or sm.quick_ratio() < floor:
        return 0.0
    return sm.ratio()


def main(argv):
    k, floor = 3, 0.6
    if "-k" in argv:
        k = int(argv.pop(argv.index("-k") + 1)); argv.remove("-k")
    if "--min" in argv:
        floor = float(argv.pop(argv.index("--min") + 1)); argv.remove("--min")
    sh, st = shapes(), status()
    if argv[:1] == ["--diff"]:
        a, b = (int(x, 16) for x in argv[1:3])
        print("\n".join(difflib.unified_diff(sh[a], sh[b], hex(a), hex(b), n=1, lineterm="")))
        return
    targets = [int(x, 16) for x in argv] or [a for a, (nm, _) in st.items() if nm and a in sh]
    rows = []
    for t in targets:
        if len(sh[t]) < 8:
            continue
        hits = sorted(((ratio(sh[t], sh[o], floor), o) for o in sh if o != t and len(sh[o]) >= 8), reverse=True)[:k]
        hits = [(r, o) for r, o in hits if r >= floor]
        best_m = max((r for r, o in hits if not st.get(o, (True,))[0]), default=0.0)
        rows.append((best_m, t, hits))
    for best_m, t, hits in sorted(rows, reverse=True):
        if not hits:
            continue
        print(f"0x{t:x} {st[t][1] if t in st else '?'} ({len(sh[t])} insns)")
        for r, o in hits:
            nm, f = st.get(o, (True, "?"))
            print(f"    {r:.3f} {'N' if nm else 'M'} 0x{o:x} {f} ({len(sh[o])} insns)")


if __name__ == "__main__":
    main(sys.argv[1:])
