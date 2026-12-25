"""Files that the game writes itself. Every format has parse(data) -> (value, bytes left) and an example() that packs a small
file field by field the way the writing function does; `check` parses real files where there are any, and the example always."""
import collections
import struct

import carstate as cs
import cipher
from common import Cursor, FormatError, Report, fixed_string, run

DATE = "8H"                 # SYSTEMTIME: year, month, day of week, day, hour, minute, second, milliseconds (UTC)


def need(value, expected, what):
    if value != expected:
        raise FormatError("%s is %#x, not %#x" % (what, value & 0xFFFFFFFF, expected))


# ---- savegame/replay<n>.dat, savegame/champ<rally>_<stage>.dat: ReplayFiles 0x403ca0, 0x404590 (docs/formats/replay.md) ----
REPLAY_HEAD = struct.Struct("<32s6i" + DATE + "32si4B")       # ReplayRecord
REPLAY_PLAYER = struct.Struct("<i32s3if90i10i4i")
ANIMAL_LOG = struct.Struct("<ii128i")                         # Stage::Save 0x416e70: byte size 0x204, count, 64 x {animal path, time}
assert (REPLAY_HEAD.size, REPLAY_PLAYER.size, ANIMAL_LOG.size) == (0x70, 0x1D4, 0x208)

ReplayHead = collections.namedtuple("ReplayHead", "label carModel rally stage difficulty gameMode lapCount date driver "
                                    "otherPlayers damageEnabled networkGame arcadeMode empty")
ReplayPlayer = collections.namedtuple("ReplayPlayer", "name nationality automaticGears carModel maxSpeed splitTimes results "
                                      "resultCount stagePlace timeDifference startSlot snapshot lastTime samples")
Replay = collections.namedtuple("Replay", "head players animalLog")


def parse_replay(data):
    c = Cursor(data)
    need(c.u32(), 0x198BF3AE, "magic")
    need(c.u32(), 0x20020109, "version")
    v = REPLAY_HEAD.unpack(c.take(REPLAY_HEAD.size))
    head = ReplayHead(fixed_string(v[0]), *v[1:7], v[7:15], fixed_string(v[15]), *v[16:])
    players = []
    for _ in range(head.otherPlayers + 1):
        p = REPLAY_PLAYER.unpack(c.take(REPLAY_PLAYER.size))
        need(p[0], REPLAY_PLAYER.size, "size of the player record")
        snapshot = cs.read_snapshot(c)
        count = c.i32()                     # the game reads the recorder only when this is not 0 ...
        last, samples = cs.read_recorder(c)     # ... but writes its 12-byte head always (bug of the original)
        need(len(samples), count, "sample count")
        players.append(ReplayPlayer(fixed_string(p[1]), *p[2:6], p[6:96], p[96:106], *p[106:], snapshot, last, samples))
    size, count, *log = ANIMAL_LOG.unpack(c.take(ANIMAL_LOG.size))
    need(size, 0x204, "size of the animal log")
    if not 0 <= count <= 64:
        raise FormatError("%d entries in the animal log" % count)
    return Replay(head, players, list(zip(log[0:2 * count:2], log[1:2 * count:2]))), c.left


def rules_replay(r, report):
    h = r.head
    report.expect(1 <= h.rally <= 5 and 1 <= h.stage <= 10 and 1 <= h.carModel <= 22, "rally, stage or car")
    report.expect(0 <= h.difficulty <= 2 and h.lapCount >= 1 and h.empty == 0, "difficulty, laps or empty")
    for p in r.players:
        cs.check_snapshot(p.snapshot, report, p.name)
        cs.check_recorder(p.lastTime, p.samples, report, p.name)
    report.expect(all(path >= 0 and time >= 0 for path, time in r.animalLog), "animal log")


def example_replay():
    out = [struct.pack("<II", 0x198BF3AE, 0x20020109),
           REPLAY_HEAD.pack(b"test", 3, 1, 2, 1, 2, 1, 2001, 10, 4, 18, 12, 0, 0, 0, b"A", 1, 1, 0, 1, 0)]
    for name in (b"A", b"B"):
        out += [REPLAY_PLAYER.pack(0x1D4, name, 1, 0, 3, 40.0, *range(90), *[0] * 10, 0, 1, 60000, 1),
                cs.write_snapshot(cs.example_snapshot())]
        last, samples = cs.example_recorder()
        out += [struct.pack("<i", len(samples)), cs.write_recorder(last, samples)]
    return b"".join(out) + ANIMAL_LOG.pack(0x204, 2, 5, 30000, 9, 61000, *[0] * 124)


# ---- savegame/arcade<n>.SAV, savegame/rally<n>.SAV: SaveGame::SaveSlot 0x44d260, LoadSlot 0x44d6a0 (docs/formats/savegame.md) ----
SLOT_HEAD = struct.Struct("<32s4i" + DATE + "2i32si")         # SlotRecord
SLOT_PLAYER = struct.Struct("<i32s3i10i7i")                   # SlotPlayerRecord
assert (SLOT_HEAD.size, SLOT_PLAYER.size) == (0x6C, 0x74)

SlotHead = collections.namedtuple("SlotHead", "name kind rally stage difficulty when place rank text remaining")
SlotPlayer = collections.namedtuple("SlotPlayer", "name nationality automaticGears carModel results resultCount points place rank "
                                    "startSlot savedPoints savedRank snapshot")


def parse_slot(data, arcade):
    """The file does not say which kind it is: the name does (arcade files have no car state)."""
    c = Cursor(data)
    need(c.u32(), 0x8195, "magic")
    need(c.u32(), 0x20011010, "version")
    v = SLOT_HEAD.unpack(c.take(SLOT_HEAD.size))
    head = SlotHead(fixed_string(v[0]), *v[1:5], v[5:13], v[13], v[14], fixed_string(v[15]), v[16])
    players = []
    for i in range(head.kind + head.remaining):
        p = SLOT_PLAYER.unpack(c.take(SLOT_PLAYER.size))
        need(p[0], SLOT_PLAYER.size, "size of the player record")
        snapshot = cs.read_snapshot(c) if i < head.kind and not arcade else None
        players.append(SlotPlayer(fixed_string(p[1]), *p[2:5], p[5:15], *p[15:], snapshot))
    return (head, players), c.left


def rules_slot(value, report):
    head, players = value
    report.expect(1 <= head.kind <= 6 and 1 <= head.rally <= 5 and 0 <= head.difficulty <= 2, "header values")
    for p in players:
        report.expect(1 <= p.carModel <= 22 and 0 <= p.resultCount <= 10, "%s: car or results" % p.name)
        if p.snapshot:
            cs.check_snapshot(p.snapshot, report, p.name)


def example_slot(arcade):
    out = [struct.pack("<II", 0x8195, 0x20011010),
           SLOT_HEAD.pack(b"slot", 1, 2, 3, 1, 2001, 10, 4, 18, 12, 0, 0, 0, 4, 2, b"A", 1)]
    for i, name in enumerate((b"A", b"B")):
        out.append(SLOT_PLAYER.pack(0x74, name, 1, 0, 3, *[60000] * 10, 2, 16, 4, 2, 1, 10, 1))
        if not arcade and i == 0:
            out.append(cs.write_snapshot(cs.example_snapshot()))
    return b"".join(out)


# ---- savegame/relay.sav: SaveGame::SaveRelay 0x44e3e0, LoadRelay 0x44deb0 (docs/formats/savegame.md) ----
RELAY_BODY = struct.Struct("<30s7B320i32f")                   # SaveBody
assert RELAY_BODY.size == 0x5A5
RelayBody = collections.namedtuple("RelayBody", "name nationality carModel automaticGears rally stage done level splitTimes topSpeed")
AI_PLAYERS = 0x13


def parse_relay(data, key):
    c = Cursor(data)
    need(c.u32(), 0x63777472, "magic")
    need(c.u32(), 0x20020109, "version")
    if c.left % 4:
        raise FormatError("the ciphered part is not whole dwords")
    c = Cursor(cipher.decrypt(c.take(c.left), key))
    v = RELAY_BODY.unpack(c.take(RELAY_BODY.size))
    body = RelayBody(fixed_string(v[0]), *v[1:8], [v[8 + 10 * i:18 + 10 * i] for i in range(32)], v[328:])
    snapshot = cs.read_snapshot(c)
    results = [c.unpack("10i") for _ in range(c.left // 40)]
    left = c.left if c.left > 3 else 0      # up to 3 bytes fill the last dword
    return (body, snapshot, results), left


def rules_relay(value, report):
    body, snapshot, results = value
    report.expect(1 <= body.rally <= 5 and 1 <= body.stage <= 11 and body.level <= 2 and 1 <= body.carModel <= 22, "header values")
    report.expect(len(results) == 1 + AI_PLAYERS, "%d players" % len(results))
    cs.check_snapshot(snapshot, report, body.name)


def example_relay(key):
    plain = RELAY_BODY.pack(b"A", 1, 3, 0, 1, 2, 0, 1, *[0] * 320, *[0.0] * 32) + cs.write_snapshot(cs.example_snapshot())
    plain += struct.pack("<10i", *[0] * 10) * (1 + AI_PLAYERS)
    plain += b"\0" * (-len(plain) % 4)
    return struct.pack("<II", 0x63777472, 0x20020109) + cipher.encrypt(plain, key)


# ---- data/replay/replay<rally>_<stage>.ini + .rep: RaceMode::SaveReplay 0x48e1f0, LoadReplay 0x48de10 (docs/formats/replay.md) ----
def parse_ghost_head(data):
    c = Cursor(data)
    need(len(data), 0x1C, "file size")
    need(c.u32(), 0x20010730, "magic")
    return c.unpack("6i"), c.left           # carModel, setup[5]


def rules_ghost_head(v, report):
    report.expect(1 <= v[0] <= 22 and all(0 <= s < 5 for s in v[1:]), "car or setup")


def example_ghost_head():
    return struct.pack("<7i", 0x20010730, 3, 2, 2, 2, 2, 2)


def parse_ghost(data):
    c = Cursor(data)
    return cs.read_recorder(c), c.left      # RecPool::Load 0x401a40, Save 0x401920


def rules_ghost(value, report):
    cs.check_recorder(*value, report, "ghost")


def example_ghost():
    return cs.write_recorder(*cs.example_recorder())


# ---- data/highscores/highscores.hs, sessionscores.hs: RecordTable 0x490470, 0x490820 (docs/formats/highscores.md) ----
SCORE = struct.Struct("<30s2B" + DATE + "10iif")              # ScoreRecord
OLD_SCORE = struct.Struct("<30s2xib3x" + DATE + "10iii")      # OldScoreRecord, version 0x20010823
LISTS, CARS, RANKS = 57, 23, 10
assert (SCORE.size, OLD_SCORE.size, SCORE.size * LISTS * CARS * RANKS) == (0x60, 0x68, 0x133440)
Score = collections.namedtuple("Score", "name nationality carModel date splits time maxSpeed")


def _score(raw):
    v = SCORE.unpack(raw)
    return Score(fixed_string(v[0]), v[1], v[2], v[3:11], v[11:21], *v[21:])


def _old_score(raw):
    v = OLD_SCORE.unpack(raw)               # the last i32 is not used
    return Score(fixed_string(v[0]), v[1], v[2], v[3:11], v[11:21], v[21], 0.0)


def parse_scores(data, key):
    c = Cursor(data)
    version = c.u32()
    if version == 0x20020122:
        plain = cipher.decrypt(c.take(0x133440), key)
        return (version, [_score(plain[i:i + 0x60]) for i in range(0, len(plain), 0x60)]), c.left
    if version == 0x20011129:               # 5 groups x 13 lists x 23 cars x 10, not ciphered
        return (version, [_score(c.take(0x60)) for _ in range(5 * 13 * CARS * RANKS)]), c.left
    if version == 0x20010823:               # 5 groups x 10 stages x 10
        return (version, [_old_score(c.take(0x68)) for _ in range(5 * 10 * RANKS)]), c.left
    if version == 0x20020111:               # the game starts new lists and reads nothing
        return (version, []), 0
    raise FormatError("unknown version %#x" % version)


def rules_scores(value, report):
    version, records = value
    if version == 0x20020122:
        for i in range(0, len(records), RANKS):
            block = records[i:i + RANKS]
            car = i // RANKS % CARS
            report.expect(all(1 <= r.carModel <= 22 for r in block), "list %d: car model" % (i // RANKS))
            report.expect(car == 0 or all(r.carModel == car for r in block), "list %d: another car" % (i // RANKS))
            report.expect(all(r.nationality < 64 for r in block), "list %d: nationality" % (i // RANKS))


def example_scores(key):
    """RecordTable::SetDefaults 0x48fe40."""
    out, splits = [], [0x8CA0 * (i + 1) for i in range(10)]
    for i in range(LISTS):
        first = i if i < 13 else (i - 13) % 11
        time = 0x36EE80 if first < 3 else 0x57E40
        for car in range(CARS):
            out.append(SCORE.pack(b"", 0, car or 1, 2001, 10, 4, 18, 12, 0, 0, 0, *splits, time, 0.0) * RANKS)
    return struct.pack("<I", 0x20020122) + cipher.encrypt(b"".join(out), key)


# ---- data/device.cfg: LoadSettingsFile 0x4a4440, SaveSettingsFile 0x4a45c0 (docs/formats/settings.md) ----
SETTINGS = struct.Struct("<I16s80s6i4B6i")
assert SETTINGS.size == 0x98
Settings = collections.namedtuple("Settings", "magic adapter device speakers width height bpp refresh antialias tripleBuffered "
                                  "removedCheckBox unk7e pad language textureQuality textureFilter mipFilter sampleRate voices")


def parse_settings(data):
    need(len(data), 0x98, "file size")
    v = Settings(*SETTINGS.unpack(data))
    need(v.magic, 0x20011015, "magic")
    return v, 0


def rules_settings(v, report):
    ranges = {"speakers": (0, 3), "width": (640, 4096), "height": (480, 4096), "refresh": (0, 1000), "antialias": (0, 16),
              "language": (0, 20), "textureQuality": (0, 2), "textureFilter": (0, 2), "mipFilter": (0, 2), "sampleRate": (0, 2),
              "voices": (0, 7), "tripleBuffered": (0, 1), "removedCheckBox": (0, 1), "unk7e": (0, 1), "pad": (0, 0)}
    for name, (low, high) in ranges.items():
        report.expect(low <= getattr(v, name) <= high, "%s = %d" % (name, getattr(v, name)))
    report.expect(v.bpp in (16, 24, 32), "bpp = %d" % v.bpp)


def example_settings():
    return SETTINGS.pack(0x20011015, b"", b"", 0, 640, 480, 16, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1)


# ---- data/options.cfg: LoadProgressFile 0x4a4660, SaveProgressFile 0x4a4870 (docs/formats/settings.md) ----
PROGRESS = struct.Struct("<I14i180s6i4i8i6i20x22i")           # the 20 skipped bytes are the product key: never read here
Progress = collections.namedtuple("Progress", "miles ghostCar mirror nameTags gauges ghostMode damageEffects wildlife availableCars "
                                  "kickoutTime camera difficulty arcadeLaps playerCount names nationalities forceFeedback detail "
                                  "soundVolumes unlockState paceNotesEnabled speechEnabled qualifyRequired")


def parse_progress(data):
    old = len(data) == 0x1BC
    if not old:
        need(len(data), 0x1C8, "file size")
    v = PROGRESS.unpack_from(data)
    need(v[0], 0x20010918 if old else 0x20011217, "magic")
    names = [fixed_string(v[15][i:i + 30]) for i in range(0, 180, 30)]
    tail = (1, 1, None) if old else struct.unpack_from("<3i", data, 0x1BC)     # an old file leaves qualifyRequired as it was
    return Progress(*v[1:15], names, v[16:22], v[22:26], v[26:34], v[34:40], v[40:62], *tail), 0


def rules_progress(v, report):
    for name in ("miles", "ghostCar", "mirror", "nameTags", "gauges", "ghostMode", "damageEffects", "wildlife",
                 "paceNotesEnabled", "speechEnabled"):
        report.expect(getattr(v, name) in (0, 1), "%s = %d" % (name, getattr(v, name)))
    report.expect(0 <= v.difficulty <= 2 and 0 <= v.arcadeLaps <= 2 and 1 <= v.playerCount <= 6 and 0 <= v.availableCars <= 3,
                  "difficulty, laps, players or cars")
    report.expect(all(0 <= n < 64 for n in v.nationalities), "nationalities")
    report.expect(all(0 <= n <= 100 for n in v.soundVolumes[:5]), "volumes")
    limits = (100, 3, 4, 4, 2, 2, 1, 1)
    report.expect(all(0 <= n <= top for n, top in zip(v.detail, limits)), "detail %r" % (v.detail,))


def example_progress():
    names = b"".join(name.ljust(30, b"\0") for name in (b"Player 1", b"", b"", b"", b"", b""))
    head = PROGRESS.pack(0x20011217, *[0] * 13, 1, names, *[0] * 6, 1, 50, 50, 10, 30, 2, 0, 4, 2, 1, 1, 1, *[100] * 5, 0, *[0] * 22)
    return head + struct.pack("<3i", 1, 1, 1)


# ---- ScreenShots/rally_<n>.tga is written by VidImage::Save: see tga.py ----
def formats(key):
    """name -> (does the file name match?, parse, rules, example file)"""
    def match(prefix, suffix):
        return lambda leaf: leaf.startswith(prefix) and leaf.endswith(suffix)
    return {
        "replay": (lambda n: n.endswith(".dat") and n.startswith(("replay", "champ")), parse_replay, rules_replay, example_replay()),
        "arcade slot": (match("arcade", ".sav"), lambda d: parse_slot(d, True), rules_slot, example_slot(True)),
        "rally slot": (match("rally", ".sav"), lambda d: parse_slot(d, False), rules_slot, example_slot(False)),
        "relay": (match("relay", ".sav"), lambda d: parse_relay(d, key), rules_relay, example_relay(key)),
        "ghost ini": (match("replay", ".ini"), parse_ghost_head, rules_ghost_head, example_ghost_head()),
        "ghost rep": (match("", ".rep"), parse_ghost, rules_ghost, example_ghost()),
        "scores": (match("", ".hs"), lambda d: parse_scores(d, key), rules_scores, example_scores(key)),
        "device.cfg": (match("device", ".cfg"), parse_settings, rules_settings, example_settings()),
        "options.cfg": (match("options", ".cfg"), parse_progress, rules_progress, example_progress()),
    }


def check(files):
    """files.saves: real files given on the command line [(name, path)]; files.cipher_key: from the program."""
    report = Report("saves")
    real = collections.Counter()
    for kind, (matches, parse, rules, example) in formats(files.cipher_key).items():
        items = [(p, open(p, "rb").read()) for p in files.saves if matches(p.replace("\\", "/").rsplit("/", 1)[-1].lower())]
        real[kind] = len(items)
        for name, data in items:
            report.begin(name, len(data))
            try:
                value, left = parse(data)
                rules(value, report)
                report.left_over(left)
            except (FormatError, struct.error, ValueError) as error:
                report.fail(name, error)
        report._file = "example of " + kind
        try:
            value, left = parse(example)
            rules(value, report)
            if left:
                report.fail("example of " + kind, FormatError("%d bytes left" % left))
        except (FormatError, struct.error, ValueError) as error:
            report.fail("example of " + kind, error)
    report.note("real files: " + ", ".join("%s %d" % (k, n) for k, n in real.items()))
    report.note("a format with 0 real files is proven only against an example packed by this module after the writing function")
    return report
