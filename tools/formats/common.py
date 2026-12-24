"""Shared parts of the Rally Trophy format readers: a bounds-checked cursor, the report, and the file set."""
import math
import os
import struct


class FormatError(Exception):
    pass


class Cursor:
    """Little-endian reader over bytes. Every read is bounds-checked, so 'left' at the end is the unexplained part."""

    def __init__(self, data, pos=0, end=None):
        self.data = data
        self.pos = pos
        self.end = len(data) if end is None else end

    def take(self, n):
        if n < 0 or self.pos + n > self.end:
            raise FormatError("read of %d bytes at %#x runs past the end %#x" % (n, self.pos, self.end))
        self.pos += n
        return self.data[self.pos - n:self.pos]

    def unpack(self, fmt):
        fmt = "<" + fmt
        return struct.unpack(fmt, self.take(struct.calcsize(fmt)))

    def u8(self):
        return self.take(1)[0]

    def u16(self):
        return self.unpack("H")[0]

    def i32(self):
        return self.unpack("i")[0]

    def u32(self):
        return self.unpack("I")[0]

    def f32(self):
        return self.unpack("f")[0]

    def vec3(self):
        return self.unpack("3f")

    def cstr(self):
        """A NUL-terminated string (latin-1)."""
        stop = self.data.find(b"\0", self.pos, self.end)
        if stop < 0:
            raise FormatError("string at %#x has no terminator" % self.pos)
        text = self.data[self.pos:stop].decode("latin-1")
        self.pos = stop + 1
        return text

    @property
    def left(self):
        return self.end - self.pos


def fixed_string(raw):
    """Text of a fixed-size char array: up to the first NUL."""
    return raw.split(b"\0", 1)[0].decode("latin-1")


class Report:
    """What `check` counts for one format."""

    def __init__(self, name):
        self.name = name
        self.files = 0
        self.bytes = 0
        self.unexplained = 0
        self.range_errors = []
        self.failures = []
        self.notes = []
        self._file = None

    def begin(self, name, size):
        self._file = name
        self.files += 1
        self.bytes += size

    def left_over(self, n, where=""):
        if n:
            self.unexplained += n
            self.notes.append("%s: %d bytes not explained %s" % (self._file, n, where))

    def expect(self, ok, text):
        """A documented range or rule. The value is never a reason to stop reading."""
        if not ok:
            self.range_errors.append("%s: %s" % (self._file, text))

    def finite(self, values, what):
        for v in values:
            if not math.isfinite(v) or abs(v) > 1e7:
                self.expect(False, "%s is not a sane float (%r)" % (what, v))
                return

    def note(self, text):
        if text not in self.notes:
            self.notes.append(text)

    def fail(self, name, error):
        self.failures.append("%s: %s: %s" % (name, type(error).__name__, error))

    @property
    def clean(self):
        return not (self.unexplained or self.range_errors or self.failures)


class Asset:
    """One game file, on disk or inside an archive. `path` is the game's own path in lower case."""

    def __init__(self, layer, path, archive, load, size):
        self.layer = layer
        self.path = path.lower()
        self.archive = archive
        self._load = load
        self.size = size
        self.superseded = False     # a later layer (the patch) has the same file

    @property
    def leaf(self):
        return self.path.rsplit("/", 1)[-1]

    @property
    def folder(self):
        return self.path.rsplit("/", 1)[0]

    @property
    def label(self):
        return "%s:%s" % (self.layer, self.path)

    def read(self):
        return self._load()


class GameFiles:
    """All files of one or more installation folders; archives are opened as the folder they stand for."""

    def __init__(self, roots, key):
        import bzf
        self.checksums = None       # path -> CRC that the program expects (check.py sets it)
        self.seen = set()           # labels of the files that some reader selected
        self.assets = []
        self.archives = []
        for layer, root in roots:
            for folder, dirs, names in os.walk(root):
                dirs.sort()
                for name in sorted(names):
                    full = os.path.join(folder, name)
                    rel = os.path.relpath(full, root).replace(os.sep, "/").lower()
                    if rel.endswith(".bzf"):
                        archive = bzf.Archive(full, key)
                        self.archives.append((layer, rel, archive))
                        for entry in archive.entries:
                            self.assets.append(Asset(layer, rel[:-4] + "/" + entry.name, rel,
                                                     lambda a=archive, e=entry: a.read(e), entry.size))
                    else:
                        self.assets.append(Asset(layer, rel, None, lambda p=full: open(p, "rb").read(),
                                                 os.path.getsize(full)))

        last = {a.path: a for a in self.assets}
        for a in self.assets:
            a.superseded = last[a.path] is not a

    def select(self, test):
        chosen = [a for a in self.assets if test(a)]
        self.seen.update(a.label for a in chosen)
        return chosen


def run(report, assets, parse):
    """Parse every asset; a parse error is a failure of that file only."""
    for asset in assets:
        try:
            data = asset.read()
            report.begin(asset.label, len(data))
            parse(asset, data, report)
        except (FormatError, struct.error, ValueError, IndexError, KeyError) as error:
            report.fail(asset.label, error)
    return report
