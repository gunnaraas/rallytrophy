#!/usr/bin/env python3
"""Compile the inflate part of zlib 1.1.3 (third_party/zlib-1.1.3, unmodified files) and compare it with the original.

The game links it statically at 0x4cf7b0..0x4d3daf, behind the runtime libraries. It was compiled WITHOUT optimisation
(/Od; found 2026-12-24 by comparing the settings), and then every function is byte-exact outside relocations. The
relocations are checked too: each symbol must have one address in the original, and the data there our bytes.

usage: zlibcheck.py     writes build/zlib/*.obj and zlib.lib, which linkcheck.py and link.py use; exit 1 if anything differs
"""
import os
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from linkcheck import Obj, ZLIB_OBJECTS, ZLIB_UNITS  # noqa: E402
from match import ROOT, TARGET_EXE  # noqa: E402
from objcmp import IMAGE_BASE, PE  # noqa: E402

SOURCE = os.path.join(ROOT, "third_party", "zlib-1.1.3")
START, END = 0x4CF7B0, 0x4D3DB0


def main():
    shutil.rmtree(ZLIB_OBJECTS, ignore_errors=True)
    os.makedirs(ZLIB_OBJECTS)
    include = os.path.relpath(SOURCE, ZLIB_OBJECTS).replace("/", "\\")
    r = subprocess.run([os.path.join(ROOT, "tools", "vc6.sh"), "cl", "/nologo", "/c", "/Od", "/MT"] +
                       [f"{include}\\{u}.c" for u in ZLIB_UNITS], cwd=ZLIB_OBJECTS, capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    r = subprocess.run([os.path.join(ROOT, "tools", "vc6.sh"), "lib", "/nologo", "/out:zlib.lib"] + [u + ".obj" for u in ZLIB_UNITS],
                       cwd=ZLIB_OBJECTS, capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    pe = PE(TARGET_EXE)
    original = lambda a, n: pe.b[pe.rva_to_off(a - IMAGE_BASE):][:n]
    at, exact, size, bad, end = {}, 0, 0, [], START
    objs = []
    for u in ZLIB_UNITS:
        path = os.path.join(ZLIB_OBJECTS, u + ".obj")
        o = Obj(open(path, "rb").read(), path)
        objs.append(o)
        sec = next(i for i, s in enumerate(o.secs) if s and s[0] == ".text")
        raw, total = o.secs[sec][2], o.secs[sec][1]
        base = (end + 15) & ~15          # the linker aligns each object's code to 16
        end = base + total
        code, target = o.b[raw:raw + total], original(base, total)
        masked = set()
        for off, k, kind in o.rel[sec]:
            masked.update(range(off, off + 4))
            name, value, s, _, _ = o.syms[k]
            addend, = struct.unpack_from("<i", code, off)
            there, = struct.unpack_from("<i", target, off)
            a = there - addend + (base + off + 4 if kind == 0x14 else 0)      # REL32 / DIR32
            if s == sec:                 # a place in this code (jump tables' labels: their names may repeat)
                if a != base + value:
                    bad.append(f"{u}: {name} at {a:#x}, expected {base + value:#x}")
                continue
            if a & 0xFFFFFFFF == 0 or at.setdefault((u if s > 0 and o.syms[k][4] == 3 else "", name), a) != a:
                bad.append(f"{u}: {name} has two addresses, {a:#x}")
        for k, (name, value, s, typ, cls) in o.syms.items():
            if s == sec and typ == 0x20:
                b, e = o.extent(k)
                differ = sum(code[i] != target[i] for i in range(b, e) if i not in masked)
                exact, size = exact + (not differ), size + e - b
                if differ:
                    bad.append(f"{name} {base + b:#x}: {differ} bytes")
                if at.setdefault(("", name) if cls == 2 else (u, name), base + b) != base + b:
                    bad.append(f"{name}: called at another address")
    data = 0
    for o in objs:                       # the data every reference leads to
        for k, (name, value, s, typ, cls) in o.syms.items():
            a = at.get((o.name if cls == 3 else "", name))
            if a is None or s <= 0 or o.secs[s][0] == ".text":
                continue
            b, e = o.extent(k)
            raw = o.secs[s][2]
            if not raw:
                continue
            skip = {off + i for off, _, _ in o.rel[s] for i in range(4)}
            mine, theirs = o.b[raw + b:raw + e], original(a, e - b)
            n = sum(x != y for i, (x, y) in enumerate(zip(mine, theirs)) if b + i not in skip)
            data += e - b
            if n:
                bad.append(f"data {name} {a:#x}: {n} of {e - b} bytes")
    print(f"zlib 1.1.3: {exact} functions exact, {size} bytes, {START:#x}..{end:#x} (original to {END:#x}); {data} bytes of data compared; {len(bad)} findings")
    print("".join(f"      {line}\n" for line in bad), end="")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
