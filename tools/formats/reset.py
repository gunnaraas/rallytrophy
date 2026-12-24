"""data/tracks/track<T>/data/reset<N>.bin (docs/formats/stage-data.md): Stage::LoadReset 0x414b20."""
import collections
import math

from common import Cursor, Report, run

Checkpoint = collections.namedtuple("Checkpoint", "rows position w distance index")


def parse(data):
    c = Cursor(data)
    out = []
    for _ in range(c.i32()):
        m = c.unpack("16f")
        out.append(Checkpoint((m[0:4], m[4:8], m[8:12]), m[12:15], m[15], c.f32(), c.i32()))
    return out, c.left


def _check(asset, data, report):
    records, left = parse(data)
    report.left_over(left)
    last = 0.0
    for i, r in enumerate(records):
        report.expect(r.index == i, "record %d has index %d" % (i, r.index))
        report.expect(r.w == 1.0 and all(row[3] == 0.0 for row in r.rows), "record %d: fourth column" % i)
        for row in r.rows:
            report.expect(abs(math.hypot(*row[:3]) - 1.0) < 0.02, "record %d: row is not a unit vector" % i)
        report.expect(r.distance == 0.0 if i == 0 else r.distance > last, "record %d: distance does not grow" % i)
        if i:
            # The step is the straight distance to the record before.
            step = math.dist(r.position, records[i - 1].position)
            report.expect(abs(step - (r.distance - last)) < 0.05, "record %d: distance is not the sum of the steps" % i)
        last = r.distance


def check(files):
    return run(Report("reset"), files.select(lambda a: a.leaf.startswith("reset") and a.leaf.endswith(".bin")), _check)
