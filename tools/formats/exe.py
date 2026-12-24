"""Reads constants out of RallyTrophy.exe 1.01 at run time, so that no key has to be stored in this repository."""
import struct

from common import FormatError


class Exe:
    def __init__(self, path):
        with open(path, "rb") as f:
            self.image = f.read()
        image = self.image
        pe = struct.unpack_from("<I", image, 0x3C)[0]
        count, optional = struct.unpack_from("<H", image, pe + 6)[0], struct.unpack_from("<H", image, pe + 20)[0]
        self.base = struct.unpack_from("<I", image, pe + 24 + 28)[0]
        self.sections = [struct.unpack_from("<4I", image, pe + 24 + optional + 40 * i + 8) for i in range(count)]

    def dwords(self, address, count):
        """`count` dwords of initialised data at a virtual address."""
        for _, rva, raw_size, raw in self.sections:
            at = address - self.base - rva
            if 0 <= at and at + 4 * count <= raw_size:
                return struct.unpack_from("<%dI" % count, self.image, raw + at)
        raise FormatError("address %#x is not in the initialised data" % address)

    def archive_key(self):
        table = self.dwords(0x501D10, 256)          # g_archiveXorTable
        if max(table) > 0xFF:
            raise FormatError("no archive key at 0x501d10: not RallyTrophy.exe 1.01")
        return bytes(table)

    def cipher_key(self):
        key = self.dwords(0x4FA2E4, 4)              # g_relayCipherKey
        if key != self.dwords(0x4FF3D4, 4):         # g_recordCipherKey: the same four dwords
            raise FormatError("the two cipher keys differ")
        return key

    def checksums(self):
        """{file name: 22 CRC values}, car models 1..22 (g_carIniChecksums and its two neighbours)."""
        return {"car.ini": self.dwords(0x4FB134, 22), "engine.ini": self.dwords(0x4FB18C, 22),
                "tires.ini": self.dwords(0x4FB1E4, 22)}
