"""Tests of the pure Python tools on data made here: no game file, no compiler."""
import binascii
import contextlib
import io
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

TOOLS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [TOOLS, os.path.join(TOOLS, "formats")]
import aipath  # noqa: E402
import apf  # noqa: E402
import audio  # noqa: E402
import bmf  # noqa: E402
import bzf  # noqa: E402
import carstate  # noqa: E402
import cipher  # noqa: E402
import font  # noqa: E402
import ini  # noqa: E402
import initorder  # noqa: E402
import keys_doc  # noqa: E402
import language  # noqa: E402
import match  # noqa: E402
import npf  # noqa: E402
import objcmp  # noqa: E402
import progress  # noqa: E402
import reset  # noqa: E402
import saves  # noqa: E402
import spf  # noqa: E402
import tga  # noqa: E402
import x87check  # noqa: E402
from common import Cursor, FormatError, Report  # noqa: E402

KEY = (0x01234567, 0x89ABCDEF, 0x02468ACE, 0x13579BDF)     # made up


class Folder(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.dir)

    def file(self, name, data):
        path = os.path.join(self.dir, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "wb") as f:
            f.write(data if isinstance(data, bytes) else data.encode())
        return path


class Formats(Folder):
    def test_archive(self):
        key = bytes(i * 7 + 3 & 0xFF for i in range(256))
        texts = {"a.txt": b"hello" * 100, "b.txt": bytes(range(256)) * 3}
        payloads = [(0, bzf.SIGNATURE + texts["a.txt"]), (1, zlib.compress(bzf.SIGNATURE + texts["b.txt"]))]
        at, directory = 12 + 2 * bzf.ENTRY.size, b""
        for (packed, stored), (name, text) in zip(payloads, texts.items()):
            directory += bzf.ENTRY.pack(packed, at, len(text), len(stored), name.encode())
            at += len(stored)
        path = self.file("x.bzf", struct.pack("<III", bzf.MAGIC, bzf.VERSION, 2) + bzf.decode(directory, key)
                         + b"".join(bzf.decode(stored, key) for _, stored in payloads))
        archive = bzf.Archive(path, key)
        self.assertEqual({e.name: archive.read(e) for e in archive.entries}, texts)
        with self.assertRaises(FormatError):
            archive.read(archive.entries[0]._replace(size=1))

    def test_cipher(self):
        data = bytes(range(256))
        self.assertNotEqual(cipher.encrypt(data, KEY), data)
        self.assertEqual(cipher.decrypt(cipher.encrypt(data, KEY), KEY), data)

    def test_saves(self):
        for name, (_, parse, rules, example) in saves.formats(KEY).items():
            with self.subTest(name):
                report = Report(name)
                value, left = parse(example)
                rules(value, report)
                self.assertFalse(left)
                self.assertTrue(report.clean, report.range_errors)

    def test_recorder_and_snapshot(self):
        last, samples = carstate.example_recorder()
        self.assertEqual(carstate.read_recorder(Cursor(carstate.write_recorder(last, samples))), (last, samples))
        snapshot = carstate.example_snapshot()
        self.assertEqual(carstate.read_snapshot(Cursor(carstate.write_snapshot(snapshot))), snapshot)

    def test_animal_log(self):
        example = saves.example_replay()
        self.assertEqual(saves.parse_replay(example)[0].animalLog, [(5, 30000), (9, 61000)])
        too_many = example[:-512] + b""
        too_many = too_many[:-4] + struct.pack("<i", 65) + example[-512:]
        with self.assertRaises(FormatError):
            saves.parse_replay(too_many)

    def test_old_scores(self):
        record = struct.pack("<30s2xiB3x8H10iii", b"A", 14, 3, 2001, 10, 4, 18, 12, 0, 0, 0, *range(1, 11), 70, 0)
        (_, records), left = saves.parse_scores(struct.pack("<I", 0x20010823) + record * 500, KEY)
        self.assertEqual((left, len(record), len(records)), (0, 0x68, 500))
        self.assertEqual((records[0].nationality, records[0].carModel, records[0].splits[9], records[0].time), (14, 3, 10, 70))

    def test_model_parents(self):
        def problems(*nodes):
            report = Report("bmf")
            part = bmf.Part("p", 0, (0.0,) * 16, (0.0,) * 3, (0.0,) * 3, 0, (0.0,) * 3, 0.0, (0.0,) * 3, (0.0,) * 3)
            bmf.check_parents([bmf.Node(kind, part._replace(parent=value), None, None) for kind, value in nodes], report)
            return not report.clean
        self.assertFalse(problems(("SCENE", 0), ("MESH", 0), ("MESH", 1), ("LIGHT", 2)))    # the SCENE is not counted
        self.assertTrue(problems(("SCENE", 0), ("MESH", 1)))        # its own parent
        self.assertTrue(problems(("MESH", -1)))

    def test_key_document(self):
        self.assertEqual(keys_doc.expand("Sfx<08-10>"), ["Sfx08", "Sfx09", "Sfx10"])
        self.assertEqual(keys_doc.expand("Stage<9-10>(A/B)"), ["Stage9A", "Stage9B", "Stage10A", "Stage10B"])
        self.assertEqual(len(keys_doc.expand("Grip<S>")), 20)
        self.assertEqual(keys_doc.main(), 0)

    def test_picture(self):
        def head(kind, width, height):
            return struct.pack("<3BHHB4H2B", 0, 0, kind, 0, 0, 0, 0, 0, width, height, 24, 0)
        image, tail = tga.parse(head(2, 2, 2) + b"\1" * 12 + b"tail")
        self.assertEqual((image.width, image.height, image.pixel_bytes, tail), (2, 2, 12, b"tail"))
        image, tail = tga.parse(head(10, 4, 1) + b"\x82rgb" + b"\0rgb")      # a run of three pixels and a single one
        self.assertEqual((image.pixel_bytes, tail), (12, b""))
        with self.assertRaises(FormatError):
            tga.parse(head(2, 2, 2) + b"\1" * 11)

    def test_model(self):
        def chunk(tag, body):
            tag = tag.encode() + b"\0"
            return struct.pack("<I", 4 + len(tag) + len(body)) + tag + body
        material = struct.pack("<5i", 0, 0, 5, 6, 0) + struct.pack("<12f", *[1.0] * 12) + struct.pack("<f2if2i", 1, 0, 0, 1, 0, 0)
        material += b"paint\0body.tga\0\0\0"
        batch = struct.pack("<3i", 0, 3, 1) + bytes(3 * 4 * 11) + struct.pack("<4H", 0, 1, 2, 0)
        mesh = struct.pack("<i10f", 0, *[0.0] * 10) + chunk("BATCH", batch)
        part = b"body\0" + struct.pack("<i16f3f3fi3ff3f3f", 0, *[0.0] * 22, 0, *[0.0] * 10)
        node = chunk("MESH", part + struct.pack("<i", 0) + chunk("MODEL", mesh))
        data = chunk("MAIN", chunk("MATERIALLIST", struct.pack("<i", 1) + chunk("MATERIAL", material))
                     + chunk("HIERARCHY", struct.pack("<i", 1) + node))
        model, left = bmf.parse(data)
        self.assertEqual((left, model.materials[0].name, model.nodes[0].part.name), (0, "paint", "body"))
        self.assertEqual(list(bmf.meshes(model)[0].batches[0].triangles), [0, 1, 2, 0])
        with self.assertRaises(FormatError):       # vertex 3 of 3
            bmf.parse(data.replace(struct.pack("<4H", 0, 1, 2, 0), struct.pack("<4H", 0, 1, 3, 0)))

    def test_font(self):
        data = struct.pack("<2i2f4i", 4, 1, 1.0, 1.0, 16, 65, 2, 2) + struct.pack("<2H", 65, 66)
        data += struct.pack("<3i4f", 0, 8, 0, 0, 0, 0.5, 0.5) * 2 + struct.pack("<2H", 0, 1)
        value, version, left = font.parse(data)
        self.assertEqual((version, left, value.ids, value.map), (101, 0, (65, 66), (0, 1)))
        with self.assertRaises(FormatError):
            font.parse(data + b"\0")

    def test_stage_files(self):
        notes = struct.pack("<3i", npf.MAGIC, npf.VERSION, 1) + struct.pack("<4i6f", 1, 2, -1, -1, 1, 2, 3, 0, 0, 1)
        self.assertEqual(npf.parse(notes), ([((1, 2, -1, -1), (1, 2, 3), (0, 0, 1))], 0))
        paths = struct.pack("<3i6f", apf.MAGIC, apf.VERSION, 1, 1, 2, 3, 4, 5, 6)
        self.assertEqual(apf.parse(paths), ([((1, 2, 3), (4, 5, 6))], 0))
        points = struct.pack("<3i3fi", spf.MAGIC, spf.VERSION, 1, 1, 2, 3, 7)
        self.assertEqual(spf.parse(points), ([((1, 2, 3), 7)], 0))
        line = struct.pack("<i6f", 1, 1, 2, 3, 4, 0, 0) + struct.pack("<iif3f3f2f", 1, 1, 0.5, *range(8))
        nodes, segments, left = aipath.parse(line)
        self.assertEqual((nodes[0].halfWidth, segments[0].curve, left), (4.0, 0.5, 0))
        record = struct.pack("<i16ffi", 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 5, 6, 7, 1, 0.0, 0)
        records, left = reset.parse(record)
        self.assertEqual((records[0].position, left), ((5, 6, 7), 0))
        for module, data in ((npf, notes), (apf, paths), (spf, points), (aipath, line), (reset, record)):
            with self.subTest(module.__name__), self.assertRaises(FormatError):
                module.parse(data[:-1])

    def test_texts(self):
        lines = [b"text %d" % i for i in range(language.TEXT_COUNT)]
        self.assertEqual(language.parse_texts(b"\r\n\r\n".join(lines) + b"\r\nmore"), (lines, [b"more"]))
        self.assertEqual(language.parse_credits(b"\\hName\r\nrest"), ([(b"Name", b"h")], 4))

    def test_ini(self):
        found = list(ini.statements("a = 1; # note; no\n b = {2, 3};\nc = 4"))
        self.assertEqual([(s.text.strip(), s.closed) for s in found], [("a = 1", True), ("b = {2, 3}", True), ("c = 4", False)])
        self.assertEqual(ini.words("b = {2, 3}"), ["b", "=", "2", "3"])
        self.assertEqual((ini.number("1.5x"), ini.number("x")), ((1.5, False), (0.0, False)))
        self.assertEqual(ini.crc16(b"123456789"), binascii.crc_hqx(b"123456789", 0xDEAD))

    def test_wave(self):
        body = b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, 22050, 44100, 2, 16) + b"data" + struct.pack("<I", 4) + b"\0" * 4
        fmt, samples, others, left = audio.parse_wav(b"RIFF" + struct.pack("<I", len(body)) + body)
        self.assertEqual((fmt[2], samples, others, left), (22050, 4, [], 0))


def coff(code, relocation, name, target):
    """A COFF object: one .text section with a function and one absolute relocation."""
    strings = b""

    def field(text):
        nonlocal strings
        if len(text) <= 8:
            return text.encode().ljust(8, b"\0")
        at = 4 + len(strings)
        strings += text.encode() + b"\0"
        return struct.pack("<II", 0, at)
    symbols = field(name) + struct.pack("<IhHBB", 0, 1, 0x20, 2, 0) + field(target) + struct.pack("<IhHBB", 0, 0, 0, 2, 0)
    raw = 20 + 40
    relocations = struct.pack("<IIH", relocation, 1, 6)
    head = struct.pack("<HHIIIHH", 0x14C, 1, 0, raw + len(code) + len(relocations), 2, 0, 0)
    section = struct.pack("<8sIIIIIIHHI", b".text", 0, 0, len(code), raw, raw + len(code), 0, 1, 0, 0x60000020)
    return head + section + code + relocations + symbols + struct.pack("<I", 4 + len(strings)) + strings


def pe(code, relocation):
    """A PE image: the code at 0x401000 and a base relocation for one field in it."""
    data = bytearray(0x600)
    struct.pack_into("<2s58xI", data, 0, b"MZ", 0x40)
    struct.pack_into("<4sHHIIIHH", data, 0x40, b"PE\0\0", 0x14C, 2, 0, 0, 0, 224, 0)
    struct.pack_into("<II", data, 0x40 + 24 + 96 + 5 * 8, 0x2000, 12)
    for i, (name, rva, raw) in enumerate(((b".text", 0x1000, 0x200), (b".reloc", 0x2000, 0x400))):
        struct.pack_into("<8sIIII16x", data, 0x40 + 24 + 224 + 40 * i, name, 0x200, rva, 0x200, raw)
    data[0x200:0x400] = code.ljust(0x200, b"\xcc")
    struct.pack_into("<IIHH", data, 0x400, 0x1000, 12, 3 << 12 | relocation, 0)
    return bytes(data)


class Objects(Folder):
    CODE = b"\xa1\0\0\0\0\x83\xc0\x01\xc3"        # mov eax, [g_counter]; add eax, 1; ret
    NAME = "?NextNumber@@YAHXZ"

    def compare(self, original):
        obj = self.file("a.obj", coff(self.CODE + b"\x90" * 7, 1, self.NAME, "_g_counter"))
        exe = self.file("a.exe", pe(original, 1))
        with contextlib.redirect_stdout(io.StringIO()) as out:
            status = objcmp.main(obj, "NextNumber", exe, "0x401000", str(len(self.CODE)))
        return status, out.getvalue()

    def test_reader(self):
        path = self.file("a.obj", coff(self.CODE, 1, self.NAME, "_g_counter"))
        code, masked, targets = objcmp.coff_function(path, "NextNumber")
        self.assertEqual((code, masked, targets), (self.CODE, {1, 2, 3, 4}, {1: "_g_counter"}))
        with self.assertRaises(SystemExit):
            objcmp.coff_function(path, "Other")

    def test_match_ignores_the_linker_field(self):
        status, text = self.compare(b"\xa1\x34\x12\x50\0" + self.CODE[5:])
        self.assertEqual(status, 0, text)
        self.assertIn("MATCH NextNumber 0x401000 (9 bytes, 1 relocations)", text)

    @unittest.skipUnless(shutil.which("objdump"), "objdump (binutils) prints the difference")
    def test_difference(self):
        status, text = self.compare(self.CODE[:7] + b"\x02\xc3")
        self.assertEqual(status, 1)
        self.assertIn("1 differing bytes", text)
        self.assertIn("-add    eax,0x2", text)


@unittest.skipUnless(shutil.which("objdump"), "x87check.py reads code with objdump (binutils)")
class Sums(unittest.TestCase):
    @staticmethod
    def function(*fields):
        """A local 0x40-byte matrix: m[12] = the sum of three float fields of *this, added in the order given, then
        Use(&m). Only the call reads the sum."""
        total = b"\xd9\x41" + bytes(fields[:1]) + b"".join(b"\xd8\x41" + bytes([f]) for f in fields[1:])
        return (b"\x83\xec\x40\x8d\x04\x24" + total + b"\xd9\x5c\x24\x30"  # sub esp; lea eax; ...; fstp [esp+0x30]
                b"\x50\xe8\0\0\0\0\x83\xc4\x44\xc3")                   # push eax; call; add esp; ret

    def regrouped(self, original, built):
        (so, eo), (sb, eb) = (x87check.walk(c, None, True, True) for c in (original, built))
        o, b, stores_o, stores_b = x87check.stable_events(so, eo, sb, eb, 0x401000)
        self.assertEqual([e for _, e in o], [e for _, e in b])
        return x87check.regrouped(o + stores_o, b + stores_b)

    def test_sum_in_a_local_matrix(self):
        found = self.regrouped(self.function(4, 8, 0), self.function(0, 4, 8))
        self.assertEqual([(kind, a, b) for kind, a, b, _, _ in found], [("regrouped", 0x40100F, 0xF)])

    def test_commuted_sum_is_the_same(self):
        self.assertEqual(self.regrouped(self.function(4, 8, 0), self.function(8, 4, 0)), [])


class Tables(unittest.TestCase):
    def test_initializer_tables(self):
        def against(ours, theirs):
            return initorder.compare(len(ours), len(theirs), lambda i, j: ours[i] == theirs[j])[1:]

        self.assertEqual(against("abc", "abc"), ([], [], []))
        self.assertEqual(against("acb", "abc"), ([(1, 2)], [], []))          # moved
        self.assertEqual(against("abx", "abc"), ([], [2], [2]))              # one extra, one missing
        self.assertEqual(against("aac", "aabc"), ([], [], [2]))


class Source(Folder):
    def test_marked_functions(self):
        path = self.file("a.cpp", "// FUNCTION: RALLYTROPHY 0x401000\n// SYMBOL: ?A@@YAHXZ\nint A()\n{\n}\n"
                                  "// NONMATCHING: RALLYTROPHY 0x401010\nvoid Game::B(int x)\n{\n}\n"
                                  "// FUNCTION: RALLYTROPHY 0x401020\n")
        self.assertEqual(list(match.marked_functions(path)), [(0x401000, "?A@@YAHXZ", False), (0x401010, "Game::B", True)])

    def test_progress_of_assembly(self):
        self.file("src/a.cpp",
                  "// FUNCTION: RALLYTROPHY 0x401000\n// SYMBOL: _$E1\nvoid Anchor();\n\n"      # assembly of the next item
                  "inline void Load(float v)\n{\n    __asm { fld v }\n}\n"
                  "// FUNCTION: RALLYTROPHY 0x401010\nvoid A()\n{\n    __asm { rdtsc }\n}\n"
                  "// asm-kept: rdtsc\n// FUNCTION: RALLYTROPHY 0x401020\nvoid B()\n{\n    __asm { rdtsc }\n}\n"
                  "// NONMATCHING: RALLYTROPHY 0x401030\nvoid C()\n{\n}\n")
        old, progress.ROOT = progress.ROOT, self.dir
        try:
            self.assertEqual(progress.marked(), ({0x401000, 0x401010, 0x401020}, {0x401030}, {0x401010}, {0x401020}))
        finally:
            progress.ROOT = old

    def test_unused(self):
        shutil.copy(os.path.join(TOOLS, "unused.py"), self.file("tools/unused.py", b""))
        self.file("include/a.h", "extern int g_used;\nextern int g_idle;\nstruct Idle {\n    int x;\n};\n")
        self.file("src/a.cpp", '#include "a.h"\nint A() { return g_used; }\n')
        r = subprocess.run([sys.executable, "-I", os.path.join(self.dir, "tools", "unused.py")], capture_output=True, text=True)
        self.assertEqual((r.returncode, r.stdout.splitlines()), (0, ["include/a.h: class Idle (1 members)", "include/a.h: g_idle"]))

    def test_reorder(self):
        r = subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "reorder.py"), "--selftest"], capture_output=True, text=True)
        self.assertEqual((r.returncode, r.stdout), (0, "selftest OK\n"), r.stderr)


if __name__ == "__main__":
    unittest.main()
