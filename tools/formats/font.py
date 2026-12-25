"""data/global/fonts/<name>, glyph metrics (docs/formats/font.md): WrappedGlyphFont::Load 0x4aa9c0."""
import collections

from common import Cursor, FormatError, Report, run

Font = collections.namedtuple("Font", "spaceW spacing scaleX scaleY lineHeight firstChar mapCount glyphCount ids glyphs map")
Glyph = collections.namedtuple("Glyph", "spaceBefore width spaceAfter u0 v0 u1 v1")
HEADER, GLYPH = 32, 28


def parse(data):
    """Returns (font, version, bytes left). Version 101 is what the 1.01 program reads, 100 the file on the disc."""
    c = Cursor(data)
    head = c.unpack("2i2f4i")
    maps, glyphs = head[6:]
    if len(data) == HEADER + glyphs * (2 + GLYPH) + maps * 2:
        version, id_type, map_type = 101, "H", "H"
    elif len(data) == HEADER + glyphs * (1 + GLYPH) + maps * 4:
        version, id_type, map_type = 100, "B", "i"
    else:
        raise FormatError("size %d fits no font version" % len(data))
    ids = c.unpack("%d%s" % (glyphs, id_type))
    table = [Glyph(*c.unpack("3i4f")) for _ in range(glyphs)]
    return Font(*head, ids, table, c.unpack("%d%s" % (maps, map_type))), version, c.left


def _check(asset, data, report):
    font, version, left = parse(data)
    report.left_over(left)
    report.note("%s is version %d" % (asset.layer, version))
    report.expect(font.scaleX == font.scaleY == 1.0, "scale")
    report.expect(all(0 <= m < font.glyphCount for m in font.map), "map entry past the glyphs")
    for i, g in enumerate(font.glyphs):
        report.expect(0 <= g.width <= 64 and -64 <= g.spaceBefore <= 64 and -64 <= g.spaceAfter <= 64, "glyph %d: widths %r" % (i, g[:3]))
        report.expect(all(-0.02 <= v <= 1.0 for v in g[3:]) and g.v0 <= g.v1,
                      "glyph %d: rectangle %r" % (i, g[3:]))
    # ids[i] is the character of glyph i; the map must lead back to the glyph.
    for i, code in enumerate(font.ids):
        k = code - font.firstChar
        report.expect(0 <= k < font.mapCount and font.map[k] == i, "glyph %d: character %d maps elsewhere" % (i, code))


def check(files):
    return run(Report("font"), files.select(lambda a: "/fonts/" in a.path and not a.leaf.endswith(".tga")), _check)
