"""Sounds, music and films (docs/formats/media.md). The game gives these files to Miles (mss32.dll) and Bink (binkw32.dll);
here only the containers are walked: RIFF chunks, MPEG audio frames, the Bink header."""
import struct

from common import Cursor, FormatError, Report, run

READ_BY_MILES = (b"fmt ", b"data")
BITRATES = (0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320)     # MPEG 1 layer III, kbit/s
RATES = (44100, 48000, 32000)


def parse_wav(data):
    """Returns (fmt tuple, bytes of samples, other chunk names, bytes left)."""
    c = Cursor(data)
    riff, size, wave = c.unpack("4sI4s")
    if riff != b"RIFF" or wave != b"WAVE" or size + 8 != len(data):
        raise FormatError("not a RIFF WAVE file")
    fmt, samples, others = None, 0, []
    while c.left >= 8:
        name, size = c.unpack("4sI")
        body = c.take(size)
        c.take(min(size & 1, c.left))
        if name == b"fmt ":
            fmt = struct.unpack_from("<HHIIHH", body)
        elif name == b"data":
            samples = size
        else:
            others.append(name.decode("latin-1"))
    return fmt, samples, others, c.left


def parse_mp3(data):
    """Returns (frames, kbit/s set, rate set, bytes after the last frame)."""
    pos, frames, kbits, rates = 0, 0, set(), set()
    while pos + 4 <= len(data):
        head = int.from_bytes(data[pos:pos + 4], "big")
        if head >> 17 != 0x7FFD or head >> 12 & 15 in (0, 15) or head >> 10 & 3 == 3:     # MPEG 1, layer III
            break
        kbit, rate = BITRATES[head >> 12 & 15], RATES[head >> 10 & 3]
        size = 144000 * kbit // rate + (head >> 9 & 1)
        frames += 1
        kbits.add(kbit)
        rates.add(rate)
        pos = min(pos + size, len(data))
    return frames, kbits, rates, len(data) - pos


def parse_bik(data):
    """Returns (frames, width, height, frames per second) of the Bink header."""
    magic, size, frames, _, _, width, height, rate, div = struct.unpack_from("<4s8I", data)
    if magic != b"BIKi" or size + 8 != len(data):
        raise FormatError("not a Bink file")
    return frames, width, height, rate / div


def _check(asset, data, report):
    kind = asset.leaf.rsplit(".", 1)[-1]
    if kind == "wav":
        fmt, samples, others, left = parse_wav(data)
        report.left_over(left)
        report.expect(fmt is not None and fmt[0] == 1 and fmt[5] in (8, 16), "not plain PCM: %r" % (fmt,))
        report.expect(samples > 0 and samples % fmt[4] == 0, "sample bytes %d" % samples)
        report.others.update(others)
    elif kind == "mp3":
        frames, kbits, rates, left = parse_mp3(data)
        report.expect(frames > 0 and rates == {44100}, "frames %d, rates %r" % (frames, rates))
        report.left_over(left, "after the last frame")
        report.kbits |= kbits
    elif kind == "bik":
        report.films.append(parse_bik(data)[1:3])
    else:
        report.expect(data[:4] == b"SFPK", "not a peak file")


def check(files):
    report = Report("audio")
    report.others, report.kbits, report.films = set(), set(), []
    run(report, files.select(lambda a: a.leaf.rsplit(".", 1)[-1] in ("wav", "mp3", "bik", "sfk")), _check)
    report.note("RIFF chunks that nothing reads: " + ", ".join(sorted(report.others)))
    report.note("mp3 bit rates: %s kbit/s" % sorted(report.kbits))
    report.note("film sizes: %s; the frames inside a .bik are Bink's own format and are not decoded" % sorted(set(report.films)))
    report.note(".sfk is the peak cache of the sound editor; the game never opens it")
    return report
