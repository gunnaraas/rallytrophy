#!/usr/bin/env python3
"""Aligned instruction diff of one NONMATCHING function: original vs build/obj (run match.py on SOURCE first).

usage: insdiff.py [--norm] [--resolve [--hidden]] [SOURCE] ADDRESS   (SOURCE defaults to the triage table entry)
  --norm     mask stack offsets, jump targets and immediates first, so a frame-size
             shift does not count every [esp+X] operand as a difference
  --resolve  show every relocated operand as its target instead of 0 (2026-12-20): the original's address as
             @<hex> (globals, functions, labels; calls leaving the function too), imp:<API> for imports; the
             build's relocations are resolved to original addresses the way reloccheck.py / relocset.py do
             (reloccheck.resolver: DAT_ names, markers, learned symbols; literals by content on one of the
             original's targets, else lit:<value>; ?<symbol> when unknown). Two listings then differ where the
             referenced global differs, e.g. a float sum of globals in another association (VC6 re-associates
             `a + b + c`), which the default masked listing hides. Survey of build/obj first: ~15 s.
             --norm still masks numbers but keeps the @ / imp: labels.
  --hidden   with --resolve: align on the masked listing and print only instruction pairs that are equal
             there but differ resolved (hidden wrong-target / operand-order differences), one per line:
             `orig_va | built_off | original | built`; unknown ?<symbol> targets and equal float constants
             at two addresses are not counted. In shifted NONMATCHING code a pair can be an alignment artefact:
             read it with the full --resolve listing (and x87check.py --sym --resolve for float trees).
"""
import re
import difflib
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import TARGET_EXE, marked_functions  # noqa: E402
from objcmp import IMAGE_BASE, PE, coff_function, disasm, relocations  # noqa: E402
from triage import compare, original_size  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


LABEL = re.compile(r"@[0-9a-f]+|(?:imp|lit):[^\s,\]]+|\?[^\s,\]]+")


def hidden(ro, rb, normalise=False, pe=None):
    """[(orig va, built off, original, built)]: resolved pairs that align equal with the labels masked but differ.
    A built ?<symbol> (no known address) matches any label; with `pe`, two @ labels of one width-sized memory
    operand whose original bytes are equal (the same float constant in two places) match too."""
    mask = lambda ls: [LABEL.sub("R", t) for _, t in ls]
    a, b = mask(ro), mask(rb)
    if normalise:
        a, b = norm(a), norm(b)

    def same(x, y, t):
        if x == y or y.startswith("?"):
            return True
        width = 8 if "QWORD" in t else 4 if "DWORD" in t else 0
        if pe is None or not width or x[0] != "@" or y[0] != "@":
            return False
        try:
            return len({pe.b[pe.rva_to_off(int(z[1:], 16) - IMAGE_BASE):][:width] for z in (x, y)}) == 1
        except ValueError:
            return False

    out = []
    for i, j, n in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks():
        for k in range(n):
            (oa, ot), (ba, bt) = ro[i + k], rb[j + k]
            if (norm([ot]) if normalise else [ot]) == (norm([bt]) if normalise else [bt]):
                continue
            if all(same(x, y, ot) for x, y in zip(LABEL.findall(ot), LABEL.findall(bt))):
                continue
            out.append((oa, ba, ot, bt))
    return out


def norm(lines):
    return [re.sub(r"0x[0-9a-f]+", "N", l) for l in lines]


def labelled(blob, vma, fields):
    """[(address, text)] of `blob` with each field's value (in `fields`: offset -> (value, label)) shown as its label."""
    out = []
    dis = disasm(blob, vma)
    for i, (a, t) in enumerate(dis):
        end = dis[i + 1][0] if i + 1 < len(dis) else vma + len(blob)
        for o in range(a - vma, end - vma):
            if o in fields:
                v, lab = fields[o]
                t = re.sub(r"(?<![0-9a-fx])0x%x(?![0-9a-f])" % v, lab, t)
        out.append((a, t))
    return out


def fill(obj, symbol, pe, address, size, S):
    """Both functions' bytes with every relocated field holding its resolved target (see --resolve).

    Returns (original bytes, {offset: (value, label)}, built bytes, {offset: (value, label)}); targets with no
    original address (imports, unplaced literals, unknown symbols) get a placeholder value 0x7fxxx000."""
    from reloccheck import DIR32, REL32, resolver
    built_key, original_key, place = resolver(S)
    info = {}
    code, _, info["targets"] = coff_function(obj, symbol, info)
    code = code.rstrip(b"\x90\xcc")
    image = bytearray(pe.b[pe.rva_to_off(address - IMAGE_BASE):][:size])
    spare = iter(range(0x7f000000, 0x7fff0000, 0x1000))  # placeholder values for labels with no address
    ofields, okeys = {}, []
    for r in S["exe_relocs"]:
        if address <= r <= address + size - 4:
            k = original_key(r)
            if k[0] == "api":
                v = next(spare)
                struct.pack_into("<I", image, r - address, v)
                ofields[r - address] = (v, "imp:" + k[1])
            else:
                ofields[r - address] = (k[1], "@%x" % k[1])
                okeys.append(k)
    b = bytearray(code)
    bfields = {}
    for off, (rtype, *_) in sorted(info.get("relocs", {}).items()):
        if rtype not in (DIR32, REL32):
            continue
        k = built_key(obj, info, b, off)
        if k[0] == "literal":
            want, addend, sym = k[1:]
            k = place(want, addend, okeys) or ("lit", re.sub(r"[\s,\]]", "_", repr(want.rstrip(b"\0").decode("latin-1"))
                                                      if want.endswith(b"\0") else
                                                      "%g" % struct.unpack("<f" if len(want) == 4 else "<d", want)[0]))
        if k[0] in ("addr", "inside"):
            v = k[1] + (address if k[0] == "inside" else 0)
            lab = "@%x" % v
        elif k[0] == "abs":
            v, lab = k[1] & 0xFFFFFFFF, "0x%x" % (k[1] & 0xFFFFFFFF)
        else:
            v = next(spare)
            lab = {"api": "imp:", "slot": "imp:", "lit": "lit:", "unknown": "?"}[k[0]] + str(k[1])
        struct.pack_into("<I", b, off, (v - (address + off + 4)) & 0xFFFFFFFF if rtype == REL32 else v)
        bfields[off] = (v, lab)
    return bytes(image), ofields, bytes(b), bfields


def resolved(obj, symbol, pe, address, size, S=None):
    """(original [(va, text)], built [(off, text)]) with relocated operands resolved (see --resolve)."""
    from reloccheck import survey
    image, ofields, code, bfields = fill(obj, symbol, pe, address, size, S or survey())
    orig = labelled(image, address, ofields)
    for i, (a, t) in enumerate(orig):  # calls / jumps leaving the function are rel32, not base-relocated
        m = re.match(r"(call|jmp)\s+0x([0-9a-f]+)$", t)
        if m and not address <= int(m.group(2), 16) < address + size:
            orig[i] = (a, t[:m.start(2) - 2] + "@" + m.group(2))
    built = [(a - address, t) for a, t in labelled(code, address, bfields)]
    return orig, built


def main(source, address, normalise=False, resolve=False, only_hidden=False):
    address = int(address, 16)
    pe = PE(TARGET_EXE)
    symbol = next(n for a, n, _ in marked_functions(source) if a == address)

    obj = os.path.join(ROOT, "build", "obj", os.path.splitext(os.path.basename(source))[0] + ".obj")
    orig, built, _, _, size = compare(obj, symbol, pe, relocations(pe), address, original_size(obj, symbol, address, pe), None)
    if resolve:
        ro, rb = resolved(obj, symbol, pe, address, size)
        if only_hidden:  # pairs equal in the masked listing, different resolved
            for oa, ba, ot, bt in hidden(ro, rb, normalise, pe):
                print(f"0x{oa:x} | +0x{ba:x} | {ot} | {bt}")
            return
        orig, built = [t for _, t in ro], [t for _, t in rb]
    if normalise:
        orig, built = norm(orig), norm(built)
    # autojunk off: with it, difflib drops frequent lines in long listings and misaligns near-identical blocks
    print("--- original\n+++ built")
    sm = difflib.SequenceMatcher(None, orig, built, autojunk=False)
    for group in sm.get_grouped_opcodes(2):
        (_, i1, _, j1, _), (_, _, i2, _, j2) = group[0], group[-1]
        print(f"@@ -{i1 + 1},{i2 - i1} +{j1 + 1},{j2 - j1} @@")
        for tag, a1, a2, b1, b2 in group:
            if tag == "equal":
                print("\n".join(" " + l for l in orig[a1:a2]))
                continue
            for l in orig[a1:a2]:
                print("-" + l)
            for l in built[b1:b2]:
                print("+" + l)


if __name__ == "__main__":
    flags = ("--norm", "--resolve", "--hidden")
    args = [a for a in sys.argv[1:] if a not in flags]
    if len(args) == 1:  # address only: find the source file by its marker
        import glob
        a = int(args[0], 16)
        args = [next(f for f in sorted(glob.glob(os.path.join(ROOT, "src", "*.c*")))
                     if any(x == a for x, _, _ in marked_functions(f))), args[0]]
    main(*args[:2], normalise="--norm" in sys.argv, resolve="--resolve" in sys.argv,
         only_hidden="--hidden" in sys.argv)
