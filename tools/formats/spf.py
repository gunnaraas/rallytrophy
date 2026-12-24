"""data/tracks/track<T>/data/stage<N>.spf, sound points (docs/formats/stage-data.md): Stage::LoadSoundFiles 0x416260."""
import collections

from common import Cursor, FormatError, Report, run

MAGIC, VERSION = 0x3100, 100
SOUND_COUNT = 32    # Sfx00..Sfx31 of data/soundfx/3dsounds.ini
SoundPoint = collections.namedtuple("SoundPoint", "position sound")


def parse(data):
    c = Cursor(data)
    if (c.i32(), c.i32()) != (MAGIC, VERSION):
        raise FormatError("not a sound-point file")
    points = [SoundPoint(c.vec3(), c.i32()) for _ in range(c.i32())]
    return points, c.left


def _check(asset, data, report):
    points, left = parse(data)
    report.left_over(left)
    for i, p in enumerate(points):
        report.finite(p.position, "point %d" % i)
        report.expect(0 <= p.sound < SOUND_COUNT, "point %d: sound %d" % (i, p.sound))


def check(files):
    return run(Report("spf"), files.select(lambda a: a.leaf.endswith(".spf")), _check)
