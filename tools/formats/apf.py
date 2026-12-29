"""data/tracks/track<T>/data/stage<N>.apf, animal paths (docs/formats/stage-data.md): Stage::LoadAnimal 0x416f30."""
import collections

from common import Cursor, FormatError, Report, run

MAGIC, VERSION = 0x2122, 100
AnimalPath = collections.namedtuple("AnimalPath", "a b")


def parse(data):
    c = Cursor(data)
    if (c.i32(), c.i32()) != (MAGIC, VERSION):
        raise FormatError("not an animal-path file")
    paths = [AnimalPath(c.vec3(), c.vec3()) for _ in range(c.i32())]
    return paths, c.left


def _check(asset, data, report):
    paths, left = parse(data)
    report.left_over(left)
    for i, p in enumerate(paths):
        report.finite(p.a + p.b, "path %d" % i)
        report.expect((p.a[0], p.a[2]) != (p.b[0], p.b[2]), "path %d has no length" % i)


def check(files):
    return run(Report("apf"), files.select(lambda a: a.leaf.endswith(".apf")), _check)
