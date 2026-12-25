"""data/tracks/track<T>/data/stage<N>.ai, the AI racing line (docs/formats/stage-data.md): AiPath::Load 0x49faf0."""
import collections

from common import Cursor, Report, run

Node = collections.namedtuple("Node", "position halfWidth heading offset")
Segment = collections.namedtuple("Segment", "brakingAllowed curve control0 control1 offsetControl0 offsetControl1")


def parse(data):
    c = Cursor(data)
    nodes = [Node(c.vec3(), *c.unpack("3f")) for _ in range(c.i32())]
    segments = [Segment(*c.unpack("if"), c.vec3(), c.vec3(), *c.unpack("2f")) for _ in range(c.i32())]
    return nodes, segments, c.left


def _check(asset, data, report):
    nodes, segments, left = parse(data)
    report.left_over(left)
    report.expect(len(nodes) == len(segments), "%d nodes, %d segments" % (len(nodes), len(segments)))
    for i, n in enumerate(nodes):
        report.finite(n.position + n[1:], "node %d" % i)
        report.expect(2.0 <= n.halfWidth <= 7.1, "node %d: halfWidth %r" % (i, n.halfWidth))
    for i, s in enumerate(segments):
        report.finite(s.control0 + s.control1 + (s.curve, s.offsetControl0, s.offsetControl1), "segment %d" % i)
        report.odd_flags += s.brakingAllowed not in (0, 1)


def check(files):
    report = Report("aipath")
    report.odd_flags = 0
    run(report, files.select(lambda a: a.leaf.endswith(".ai")), _check)
    report.note("%d segments hold another nonzero value than 1 in brakingAllowed (the game tests only for nonzero)" % report.odd_flags)
    return report
