"""Textures and pictures, *.tga (docs/formats/tga.md): VidImage::LoadTga 0x4abf30, VidImage::Save 0x4ac730."""
import collections

from common import Cursor, FormatError, Report, run

Image = collections.namedtuple("Image", "type width height bits descriptor pixel_bytes")


def parse(data):
    """Returns (Image, bytes after the pixels). The pixels themselves are only measured."""
    c = Cursor(data)
    id_length, palette_type, kind = c.unpack("3B")
    first, length, entry_bits = c.unpack("HHB")
    x, y, width, height, bits, descriptor = c.unpack("4H2B")
    c.take(id_length)
    if kind not in (1, 2, 9, 10):
        raise FormatError("image type %d: the game reads 1, 2, 9 and 10 only" % kind)
    if palette_type:
        c.take(length * ((entry_bits + 7) // 8))
    size, total = (bits + 7) // 8, width * height
    if kind < 8:
        c.take(total * size)
    else:
        done = 0
        while done < total:                 # packets may run over the end of a row
            head = c.u8()
            run_length = (head & 0x7F) + 1
            c.take(size if head & 0x80 else size * run_length)
            done += run_length
        if done != total:
            raise FormatError("the last packet runs past the picture")
    return Image(kind, width, height, bits, descriptor, total * size), c.data[c.pos:]


def _check(asset, data, report):
    image, tail = parse(data)
    report.expect(image.bits in (16, 24, 32), "%d bits per pixel" % image.bits)
    if tail[-18:] == b"TRUEVISION-XFILE.\0" and len(tail) >= 26:
        report.footers += 1                 # TGA 2.0 footer (and areas before it); the game does not read it
    else:
        report.left_over(len(tail), "after the pixels")
    # texture sizes are powers of two only by the need of the renderer, not of this loader
    report.odd_size += (image.width & image.width - 1 or image.height & image.height - 1) != 0


def check(files):
    report = Report("tga")
    report.footers = report.odd_size = 0
    run(report, files.select(lambda a: a.leaf.endswith(".tga")), _check)
    report.note("%d files end with a TGA 2.0 footer, which the game never reads" % report.footers)
    report.note("%d pictures have a side that is not a power of two" % report.odd_size)
    return report
