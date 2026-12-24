"""The .bzf archive (docs/formats/bzf.md): File::OpenArchiveEntry 0x4a5430, File::Refill 0x4a6090."""
import collections
import struct
import zlib

from common import FormatError, Report

MAGIC = 0x667A6262          # "bbzf"
VERSION = 0x06062001
SIGNATURE = b"(c) 2001 by JoWooD Productions Software AG\0"
ENTRY = struct.Struct("<BIII40s")   # ArchiveEntry, 0x35 bytes

Entry = collections.namedtuple("Entry", "compressed offset size stored_size name raw_name")


def decode(data, key):
    """XOR with the key; the key starts at its first byte for every block (directory or payload)."""
    n = len(data)
    pad = (key * (n // 256 + 1))[:n]
    return (int.from_bytes(data, "little") ^ int.from_bytes(pad, "little")).to_bytes(n, "little")


class Archive:
    def __init__(self, path, key):
        self.path, self.key = path, key
        with open(path, "rb") as f:
            f.seek(0, 2)
            self.file_size = f.tell()
            f.seek(0)
            self.magic, self.version, count = struct.unpack("<III", f.read(12))
            raw = f.read(count * ENTRY.size)
        if len(raw) != count * ENTRY.size:
            raise FormatError("%s: the directory is cut short" % path)
        self.entries = []
        for fields in ENTRY.iter_unpack(decode(raw, key)):
            name = fields[4].split(b"\0", 1)[0].decode("latin-1")
            self.entries.append(Entry(*fields[:4], name, fields[4]))
        self.data_start = 12 + len(raw)

    def read(self, entry):
        """The content of one entry, without the 43-byte signature."""
        with open(self.path, "rb") as f:
            f.seek(entry.offset)
            data = decode(f.read(entry.stored_size), self.key)
        if entry.compressed:
            stream = zlib.decompressobj()
            data = stream.decompress(data) + stream.flush()
            if not stream.eof or stream.unused_data:
                raise FormatError("%s: zlib stream does not end with the entry" % entry.name)
        if not data.startswith(SIGNATURE):
            raise FormatError("%s: signature missing" % entry.name)
        if len(data) != len(SIGNATURE) + entry.size:
            raise FormatError("%s: size %d, directory says %d" % (entry.name, len(data) - len(SIGNATURE), entry.size))
        return data[len(SIGNATURE):]


def check(files):
    report = Report("bzf")
    entries = 0
    for layer, rel, archive in files.archives:
        report.begin(layer + ":" + rel, archive.file_size)
        report.expect(archive.magic == MAGIC and archive.version == VERSION, "magic or version")
        # The entries must cover the file after the directory exactly once.
        at = archive.data_start
        for entry in sorted(archive.entries, key=lambda e: e.offset):
            if entry.offset != at:
                report.left_over(abs(entry.offset - at), "before " + entry.name)
            at = entry.offset + entry.stored_size
            report.expect(entry.compressed in (0, 1), "compressed flag of " + entry.name)
            tail = entry.raw_name[len(entry.name):]
            report.expect(b"\0" in entry.raw_name, "name without NUL: " + entry.name)
            if tail.strip(b"\0"):
                report.left_over(len(tail.strip(b"\0")), "after the name of " + entry.name)
            try:
                archive.read(entry)
            except (FormatError, zlib.error) as error:
                report.fail(rel + "/" + entry.name, error)
            entries += 1
        report.left_over(archive.file_size - at, "at the end")
        names = [e.name.lower() for e in archive.entries]
        report.expect(len(set(names)) == len(names), "two entries with one name")
    report.note("%d entries" % entries)
    return report
