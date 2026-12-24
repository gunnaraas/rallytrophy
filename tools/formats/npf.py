"""data/tracks/track<T>/data/stage<N>.npf, pace notes (docs/formats/stage-data.md): Stage::LoadSoundFiles 0x416260."""
import collections
import math

from common import Cursor, FormatError, Report, run

MAGIC, VERSION = 0x1234, 100
SPEECH_COUNT = 68   # entries of g_speechFiles (0x500328)
PaceNote = collections.namedtuple("PaceNote", "sound position direction")


def parse(data):
    c = Cursor(data)
    if (c.i32(), c.i32()) != (MAGIC, VERSION):
        raise FormatError("not a pace-note file")
    notes = [PaceNote(c.unpack("4i"), c.vec3(), c.vec3()) for _ in range(c.i32())]
    return notes, c.left


def _check(asset, data, report):
    notes, left = parse(data)
    report.left_over(left)
    for i, n in enumerate(notes):
        report.expect(all(-1 <= s < SPEECH_COUNT for s in n.sound), "note %d: speech id %r" % (i, n.sound))
        report.finite(n.position, "note %d position" % i)
        report.expect(abs(math.hypot(*n.direction) - 1.0) < 0.02, "note %d: direction is not a unit vector" % i)


def check(files):
    return run(Report("npf"), files.select(lambda a: a.leaf.endswith(".npf")), _check)
