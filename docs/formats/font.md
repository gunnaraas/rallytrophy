# Fonts: data/global/fonts/<name>

Purpose: size and place of the letters in the picture `<name>.tga`. The file has no extension.
Reader of the game: `WrappedGlyphFont::Load` 0x4aa9c0. Our reader: `font.py`, 10 files (5 of the disc, 5 of the patch).

## Layout, version 1.01 (patch)

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | i32 | spaceWidth | pixels |
| 0x04 | i32 | spacing | pixels between letters |
| 0x08 | float, float | scaleX, scaleY | 1.0; replaced by the values of the constructor |
| 0x10 | i32 | lineHeight | pixels |
| 0x14 | i32 | firstChar | code of map[0] |
| 0x18 | i32 | mapCount | |
| 0x1c | i32 | glyphCount | |
| 0x20 | u16[glyphCount] | ids | character code of each glyph |
| behind | `FontGlyph[glyphCount]` | | 28 bytes: i32 a, w, b (space before, width, space after), float u0, v0, u1, v1 |
| behind | u16[mapCount] | map | character code - firstChar -> glyph number |

Version 1.00 (disc): `ids` is u8 and `map` is i32. Program 1.01 cannot read it; that is why the patch brings its own `fonts.bzf`.
There is no version number in the file: the size tells the two apart.

## Quirks

- `Load` builds a name with `.inf`, then opens the name without extension.
- Some glyphs for missing characters have u1 < u0 (nine in all). They draw nothing useful; do not treat this as an error.
