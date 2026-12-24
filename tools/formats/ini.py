"""The text configuration files (docs/formats/config-files.md): Config::Load 0x406ce0 and its statement reader 0x4053e0..0x405580."""
import collections
import re

from common import FormatError, Report, run
import ini_keys

SEPARATORS = " \t\n\r,{}"
STATEMENT_LIMIT, WORD_LIMIT = 1024, 256     # sizes of g_statement and of the word buffers; the game does not check them
COUNT = {"i": 1, "f": 1, "2": 2, "3": 3, "4": 4}
NUMBER = re.compile(r"[ \t\n\r]*([+-]?(?:\d+\.?\d*(?:[eEdD][+-]?\d+)?|\.\d+(?:[eEdD][+-]?\d+)?))")

# path pattern -> (key table, does program 1.01 read the file?)
FILES = [
    (r"data/cars/car_\d+/car\.ini", "car", True),
    (r"data/cars/car_\d+/engine\.ini", "engine", True),
    (r"data/cars/car_\d+/tires\.ini", "tires", True),
    (r"data/cars/car_\d+/sounds\.ini", "carsounds", True),
    (r"data/cars/car_\d+/info\.ini", "carinfo", True),
    (r"data/cars/car_\d+/ai\.ini", "ai", False),
    (r"data/extras/ai_\d+\.ini", "ai", True),
    (r"data/global/dynamics/tire\ddynamics\.ini", "tyredynamics", True),
    (r"data/global/effects/waterfall\.ini", "waterfall", True),
    (r"data/global/effects/river[12]\.ini", "river", True),
    (r"data/global/effects/lake\.ini", "lake", True),
    (r"data/global/flares/\w+\.txt", "flare", True),
    (r"data/global/surfacesounds/\w+\.ini", "surfacesound", True),
    (r"data/tracks/track\d/data/stage\d+\.txt", "stage", True),
    (r"data/tracks/track\d/data/stage\d+\.snd", "ambient", True),
    (r"data/tracks/track[2-5]/data/stagetimes(9|10)\.ini", "stagetimes", False),     # these rallies have 8 stages
    (r"data/tracks/track\d/data/stagetimes\d+\.ini", "stagetimes", True),
    (r"data/tracks/track\d/data/info\.ini", "trackinfo", True),
    (r"data/soundfx/3dsounds\.ini", "sounds3d", True),
    (r"data/language/language\.ini", "language", True),
    (r"data/settings/cpu\d\d\.ini", "cpu", True),
    (r"data/settings/camera\.txt", "camera", True),
    (r"data/settings/(game|video|input)\.ini", None, True),
    (r"data/menu/(mainmenu|racemenu|soundmenu)\.ini", None, False),
    (r"data/extras/(mainmenu|racemenu|soundmenu)\.ini", None, True),
    (r"data/menu/(carmenu|controlmenu|gamemodemenu|gamesettingsmenu|graphicsmenu|optionsmenu|rallymenu|repairtimes)\.ini",
     None, True),
    # read by no function of version 1.01: only the grammar is checked
    (r"data/menu/trackmenu\.ini|data/tracks/track1/data/soundset1\.ini|data/cars/car_\d+/settings\.txt", "", False),
]
FILES = [(re.compile(p), t, used) for p, t, used in FILES]

Statement = collections.namedtuple("Statement", "text closed")


def statements(text):
    """ReadStatement 0x405440. Yields the statements; the last one is `closed=False` when the file ends inside it."""
    pos, out, started = 0, [], False
    while pos < len(text):
        ch = text[pos]
        pos += 1
        if ch == ";":
            if started:
                yield Statement("".join(out), True)
                out, started = [], False
        elif ch == "#":                     # a comment also ends a statement
            stop = text.find("\n", pos)
            pos = len(text) if stop < 0 else stop + 1
            if started:
                yield Statement("".join(out), True)
                out, started = [], False
        elif started or ch not in SEPARATORS:
            started = True
            out.append(ch)
    if started:
        yield Statement("".join(out), False)


def words(text):
    return [w for w in re.split("[ \t\n\r,{}]+", text) if w]


def number(word):
    """atof / atoi: the longest number at the start, 0 when there is none. Returns (value, the whole word was used)."""
    m = NUMBER.match(word)
    if not m:
        return 0.0, False
    return float(m.group(1).replace("d", "e").replace("D", "e")), m.end() == len(word)


def parse(data, table, strict=True):
    """Returns ({key: value}, remarks). Raises FormatError where the game throws file_error; strict=False lets keys that are
    unknown or missing pass (files of another version)."""
    types = ini_keys.keys(table) if table else {}
    values, remarks = {}, []
    for statement in statements(data.decode("latin-1")):
        if not statement.closed:
            remarks.append(("unclosed", statement.text.strip()))
            continue
        if len(statement.text) >= STATEMENT_LIMIT:
            remarks.append(("long", statement.text))
        parts = words(statement.text)
        key = parts[0]
        if key not in types and not strict:
            remarks.append(("unknown", key))
            continue
        if key not in types:
            raise FormatError("unknown variable '%s'" % key)
        if len(parts) < 2 or parts[1] != "=":
            raise FormatError("missing '=' after %s" % key)
        if key in values:
            remarks.append(("twice", key))
        kind = types[key]
        if kind == "s":
            quoted = statement.text.split('"')
            if len(quoted) < 3:
                raise FormatError("missing string for %s" % key)
            values[key] = quoted[1]
            extra = " ".join(quoted[2:]).strip(SEPARATORS)
        else:
            need = COUNT[kind]
            if len(parts) < 2 + need and not strict:
                remarks.append(("unknown", key))
                continue
            if len(parts) < 2 + need:
                raise FormatError("missing value for %s" % key)
            numbers = []
            for word in parts[2:2 + need]:
                value, whole = number(word)
                if not whole:
                    remarks.append(("number", "%s = %s" % (key, word)))
                elif kind == "i" and value != int(value):
                    remarks.append(("fraction", "%s = %s" % (key, word)))
                numbers.append(int(value) if kind == "i" else value)
            values[key] = numbers[0] if need == 1 else tuple(numbers)
            extra = " ".join(parts[2 + need:])
        if extra:
            remarks.append(("extra", "%s: %s" % (key, extra)))
    missing = [k for k in types if k not in values]
    if missing and strict:
        raise FormatError("missing variable '%s' (%d in all)" % (missing[0], len(missing)))
    return values, remarks


def crc16(data):
    """The checksum of Config::Load: CRC-16, polynomial 0x1021, start value 0xdead, no final xor."""
    crc = 0xDEAD
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = (crc << 1 ^ 0x1021 if crc & 0x8000 else crc << 1) & 0xFFFF
    return crc


def table_of(path):
    for pattern, table, used in FILES:
        m = pattern.fullmatch(path)
        if m:
            return m.group(1) if table is None else table, used
    return None, False


WORDS = {"unclosed": "text at the end without ';' is ignored", "extra": "text after the value is ignored",
         "number": "atof / atoi stops before the end of the word"}


def check(files):
    report = Report("ini")
    unused = [0]
    dropped = collections.Counter()

    def one(asset, data, report):
        table, used = table_of(asset.path)
        used = used and not asset.superseded
        try:
            values, remarks = parse(data, table)
        except FormatError as error:
            if used:
                raise
            if table:
                report.note("%s: not for program 1.01 (%s)" % (asset.label, error))
            values, remarks = parse(data, table, strict=False)
        unused[0] += not used
        for kind, text in remarks:
            if kind in WORDS:               # explained by the source: the reader of the game drops it too
                dropped[kind] += 1
            elif kind != "unknown":
                report.expect(False, "%s: %s" % (kind, text[:60]))
        if files.checksums:
            expected = files.checksums(asset.path)
            if expected is not None:
                report.expect(crc16(data) == expected, "checksum %#06x, the program wants %#06x" % (crc16(data), expected))

    run(report, files.select(lambda a: table_of(a.path)[0] is not None), one)
    for kind, count in sorted(dropped.items()):
        report.note("%d times: %s" % (count, WORDS[kind]))
    report.note("%d files are not read by program 1.01 (old or unused; checked for grammar)" % unused[0])
    return report
