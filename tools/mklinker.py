#!/usr/bin/env python3
"""Make build/linker/link.exe: LINK 6 with the qsort of its own time.

usage: mklinker.py        (link.py calls it when the file is missing)

LINK.EXE imports qsort from MSVCRT.dll, and qsort is not stable: where elements of a list are equal, the C runtime decides their order. LINK
sorts the functions before it merges equal ones (/OPT:ICF), so the runtime decides which of them stays in the image. Under Wine (and on
a newer Windows) MSVCRT.dll has another qsort than in 2001. The one of Visual C++ 6 is in the toolchain: qsort.obj of LIBC.LIB. This script
writes a copy of link.exe in which every call of qsort goes to that object's code, in a section added at the end; nothing else changes.

The result holds Microsoft's code: like the toolchain itself it stays untracked, under build/."""
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VC98 = os.path.join(ROOT, "toolchain", "vc98")
OUT = os.path.join(ROOT, "build", "linker", "link.exe")


def member(library, wanted):
    """The object file whose name ends with `wanted` in a .lib file."""
    b, p, long_names = open(library, "rb").read(), 8, b""
    while p < len(b):
        name, size = b[p:p + 16].rstrip(), int(b[p + 48:p + 58])
        body = b[p + 60:p + 60 + size]
        if name == b"//":
            long_names = body
        elif re.match(rb"/\d+$", name):
            name = long_names[int(name[1:]):].split(b"\0")[0]
        if name.lower().endswith(wanted):
            return body
        p += 60 + size + (size & 1)
    sys.exit(f"{library}: no {wanted.decode()}")


def code_of(obj, entry):
    """(code of all .text sections with the calls between them filled in, offset of the function `entry`)"""
    count, _, symptr, nsyms = struct.unpack_from("<HIII", obj, 2)
    code, start, relocs = bytearray(), {}, []
    for i in range(count):
        h = 20 + 40 * i
        size, raw, rel = struct.unpack_from("<III", obj, h + 16)
        if obj[h:h + 5] == b".text":
            code += bytes(-len(code) % 16)
            start[i + 1] = len(code)
            relocs += [(len(code), struct.unpack_from("<IIH", obj, rel + 10 * n)) for n in range(struct.unpack_from("<H", obj, h + 32)[0])]
            code += obj[raw:raw + size]

    def symbol(k):
        return struct.unpack_from("<Ih", obj, symptr + 18 * k + 8)

    for base, (at, k, kind) in relocs:
        value, section = symbol(k)
        assert kind == 20 and section in start, "only calls inside the object are expected"
        struct.pack_into("<i", code, base + at, start[section] + value - (base + at + 4))
    k = next(k for k in range(nsyms) if obj[symptr + 18 * k:symptr + 18 * k + 8].rstrip(b"\0") == entry)
    return bytes(code), start[symbol(k)[1]] + symbol(k)[0]


def import_slot(b, pe, wanted):
    """Address of the import table entry of a function. The file offsets of link.exe are its RVAs."""
    base, table = struct.unpack_from("<I", b, pe + 52)[0], struct.unpack_from("<I", b, pe + 128)[0]
    while True:
        names, _, _, dll, slots = struct.unpack_from("<5I", b, table)
        if not dll:
            sys.exit("link.exe does not import " + wanted.decode())
        k = 0
        while (e := struct.unpack_from("<I", b, names + 4 * k)[0]):
            if not e >> 31 and b[e + 2:b.index(b"\0", e + 2)] == wanted:
                return base + slots + 4 * k
            k += 1
        table += 20


def main():
    b = bytearray(open(os.path.join(VC98, "bin", "link.exe"), "rb").read())
    code, entry = code_of(member(os.path.join(VC98, "lib", "libc.lib"), b"qsort.obj"), b"_qsort")
    pe = struct.unpack_from("<I", b, 0x3C)[0]
    count, = struct.unpack_from("<H", b, pe + 6)
    base, = struct.unpack_from("<I", b, pe + 52)
    slot = struct.pack("<I", import_slot(b, pe, b"qsort"))
    rva, raw = struct.unpack_from("<I", b, pe + 80)[0], (len(b) + 0xFFF) & ~0xFFF
    first = pe + 24 + struct.unpack_from("<H", b, pe + 20)[0]
    # FF 15 = call [slot], 8B 35 = mov esi, [slot]: let them read a pointer at the start of the new section instead
    uses = [m.start() + 2 for m in re.finditer(rb"(?:\xff\x15|\x8b\x35)" + re.escape(slot), bytes(b))]
    assert len(uses) == b.count(slot) == 16
    for at in uses:
        struct.pack_into("<I", b, at, base + rva)
    section = struct.pack("<I", base + rva + 16 + entry) + bytes(12) + code
    size = (len(section) + 0xFFF) & ~0xFFF
    struct.pack_into("<8s6IHHI", b, first + 40 * count, b".qsort", len(section), rva, size, raw, 0, 0, 0, 0, 0x60000020)
    struct.pack_into("<H", b, pe + 6, count + 1)
    struct.pack_into("<I", b, pe + 80, rva + size)
    b += bytes(raw - len(b)) + section + bytes(size - len(section))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "wb") as f:
        f.write(b)


if __name__ == "__main__":
    main()
