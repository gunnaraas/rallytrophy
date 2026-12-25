"""Blocks that several save files share (docs/formats/recorder.md): CarSnapshot and the recorder RecPool."""
import collections
import struct

from common import Cursor, FormatError

SNAPSHOT_SIZE, SAMPLE_SIZE, RECORDER_MAGIC = 0x8C, 0x5C, 0x42420008
SNAPSHOT = struct.Struct("<5s3x3f4f4f4ff28x4sBB3s3s2s2s3i12x")
SAMPLE = struct.Struct("<i6BHh4f3f3f3f4B4h4hBBi")
assert SNAPSHOT.size == SNAPSHOT_SIZE and SAMPLE.size == SAMPLE_SIZE

Snapshot = collections.namedtuple("Snapshot", "setup damage wheelDamage steerDamage brakeDamage gearboxDamage windowBroken "
                                  "trunkLoose hoodLoose frontLeftBroken frontRightBroken brakeBroken reverseBroken buffers")
Sample = collections.namedtuple("Sample", "time throttle brake handbrake clutch steer gear rpm steerRate rotation position "
                                "linMom angMom compression spin springVelocity shiftProgress remoteMask ghostTime")


def read_snapshot(c):
    """CarSnapshot (0x8c bytes) and its three float buffers; floatCount[] is their length."""
    v = SNAPSHOT.unpack(c.take(SNAPSHOT_SIZE))
    buffers = [c.unpack("%df" % n) for n in v[-3:]]
    return Snapshot(v[0], v[1:4], v[4:8], v[8:12], v[12:16], *v[16:24], buffers)


def write_snapshot(s):
    head = SNAPSHOT.pack(s.setup, *s.damage, *s.wheelDamage, *s.steerDamage, *s.brakeDamage, *s[5:13],
                         *[len(b) for b in s.buffers])
    return head + b"".join(struct.pack("<%df" % len(b), *b) for b in s.buffers)


def read_recorder(c):
    """RecPool::ReadFrom: returns (lastTime, samples)."""
    magic, count, last = c.unpack("3i")
    if magic != RECORDER_MAGIC:
        raise FormatError("recorder magic %#x" % magic)
    samples = []
    for _ in range(count):
        v = SAMPLE.unpack(c.take(SAMPLE_SIZE))
        samples.append(Sample(*v[:9], v[9:13], v[13:16], v[16:19], v[19:22], v[22:26], v[26:30], v[30:34], *v[34:]))
    return last, samples


def write_recorder(last, samples):
    out = [struct.pack("<3i", RECORDER_MAGIC, len(samples), last)]
    for s in samples:
        out.append(SAMPLE.pack(*s[:9], *s.rotation, *s.position, *s.linMom, *s.angMom, *s.compression, *s.spin, *s.springVelocity, *s[16:]))
    return b"".join(out)


def check_snapshot(s, report, who):
    report.expect(all(v < 5 for v in s.setup), "%s: setup %r" % (who, tuple(s.setup)))
    for name in ("damage", "wheelDamage", "steerDamage", "brakeDamage"):
        report.finite(getattr(s, name), "%s %s" % (who, name))


def check_recorder(last, samples, report, who):
    times = [s.time for s in samples]
    report.expect(times == sorted(times), "%s: samples are not in time order" % who)
    report.expect(not times or last >= times[-1], "%s: lastTime %d" % (who, last))
    for s in samples:
        report.expect(abs(sum(q * q for q in s.rotation) - 1) < 0.05, "%s: rotation at %d ms is no unit quaternion" % (who, s.time))


def example_snapshot():
    return Snapshot(b"\2\2\2\2\2", (0.0, 0.5, 0.0), (0.0,) * 4, (0.0,) * 4, (0.0,) * 4, 0.25, b"\0" * 4, 0, 0, b"\0" * 3,
                    b"\0" * 3, b"\0" * 2, b"\0" * 2, [(1.0, 2.0, 3.0), (), (4.0,)])


def example_recorder():
    rest = ((1.0, 0.0, 0.0, 0.0), (10.0, 0.0, 5.0), (0.0,) * 3, (0.0,) * 3, (0,) * 4, (0,) * 4, (0,) * 4, 0, 0, -60000)
    return 80, [Sample(t, 255, 0, 0, 0, 128, 2, 3000, 0, *rest) for t in (0, 40, 80)]
