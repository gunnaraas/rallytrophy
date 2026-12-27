#!/usr/bin/env python3
"""Debug-log sites of the 1.00 build, per 1.01 function.
1.00 calls a printf-style logger (0x470cf0) that the 1.01 build compiles out. The dead log statements still change
VC6's inlining decisions in 1.01 (analysis/NOTES-log.md, iteration 38), so restoring them can fix STL inline/call
differences and replace "inline budget" pads.
usage: v100log.py              every 1.01 function where 1.01 dropped some of the 1.00 log calls: status, dropped/total,
                               format strings (calls that survive in 1.01, e.g. file_error's, are not restorable)
       v100log.py 0xADDR...    the same for the given 1.01 functions
Needs build/v100.json (tools/v100.py --build).
"""
import glob
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
V100 = os.path.join(ROOT, "extracted", "Program Files", "JoWooD", "Rally Trophy", "RallyTrophy.exe")
CACHE = os.path.join(ROOT, "build", "v100.json")
LOGGER = 0x470CF0  # 1.00 address
LOGGER101 = 0x402C90  # 1.01: the empty logger some calls still reach (file_error's constructor keeps its call)
V101 = os.path.join(ROOT, "orig", "RallyTrophy.exe")
BASE = 0x400000


class Image:
    def __init__(self, path):
        self.d = open(path, "rb").read()
        pe = struct.unpack_from("<I", self.d, 0x3C)[0]
        first = pe + 24 + struct.unpack_from("<H", self.d, pe + 20)[0]
        n = struct.unpack_from("<H", self.d, pe + 6)[0]
        self.secs = [struct.unpack_from("<IIII", self.d, first + 40 * i + 8) for i in range(n)]

    def off(self, va):
        rva = va - BASE
        for vs, sva, rs, rp in self.secs:
            if sva <= rva < sva + min(max(vs, rs), rs):
                return rp + rva - sva
        return None

    def bytes(self, va, size):
        o = self.off(va)
        return self.d[o:o + size] if o is not None else b""

    def cstr(self, va):
        o = self.off(va)
        if o is None:
            return None
        e = self.d.find(b"\0", o, o + 200)
        s = self.d[o:e if e >= 0 else o + 200]
        return s.decode("latin-1") if s and all(32 <= c < 127 or c in (9, 10, 13) for c in s) else None


def statuses():
    st, files = {}, {}
    for f in glob.glob(os.path.join(ROOT, "src", "*.c*")):
        text = open(f, encoding="latin-1").read()
        for m in re.finditer(r"^// (FUNCTION|NONMATCHING|STUB): RALLYTROPHY (0x[0-9a-f]+)", text, re.M):
            st[int(m.group(2), 16)] = m.group(1)
            files[int(m.group(2), 16)] = os.path.relpath(f, ROOT)
    return st, files


def calls(img, a, size, target):
    code = img.bytes(a, size)
    return sum(1 for i in range(len(code) - 4)
               if code[i] == 0xE8 and a + i + 5 + struct.unpack_from("<i", code, i + 1)[0] == target)


def sites(img, b, bsize):
    code, out = img.bytes(b, bsize), []
    for i in range(len(code) - 4):
        if code[i] == 0xE8 and b + i + 5 + struct.unpack_from("<i", code, i + 1)[0] == LOGGER:
            fmt = None
            for j in range(i - 5, max(i - 48, -1), -1):  # nearest push imm32 before the call = the format
                if code[j] == 0x68:
                    fmt = img.cstr(struct.unpack_from("<I", code, j + 1)[0])
                    if fmt is not None:
                        break
            out.append(fmt)
    return out


def main(argv):
    if not os.path.exists(CACHE):
        sys.exit("build/v100.json missing: run tools/v100.py --build")
    v = json.load(open(CACHE))
    img, img101 = Image(V100), Image(V101)
    st, files = statuses()
    want = [int(a, 16) for a in argv] or sorted(int(k, 16) for k in v)
    for a in want:
        e = v.get(hex(a))
        if not e or not e.get("b"):
            continue
        s = sites(img, e["b"], e.get("bsize") or e["size"])
        if s:
            kept = calls(img101, a, e["size"], LOGGER101)
            if kept >= len(s) and len(argv) == 0:
                continue  # every 1.00 log call still exists in 1.01: nothing was compiled out
            print(f"{a:#x} {st.get(a, '-'):11} {files.get(a, '-'):28} dropped {len(s) - kept}/{len(s)}  "
                  + " | ".join(repr(x) for x in s))


if __name__ == "__main__":
    main(sys.argv[1:])
