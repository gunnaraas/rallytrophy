# Fonts: data/global/fonts/<name>

Size and place of the letters in the picture `<name>.tga` of the same folder. The file has no extension.
Reader of the game: `WrappedGlyphFont::Load` 0x4aa9c0 (src/glyph_font.cpp). Our reader: `tools/formats/font.py`.
Five fonts: CounterFont, mpFont16, mpfont20, mpFont32, mpfont32ariel.

## Layout

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | i32 | spaceW | width of the space, pixels |
| 0x04 | i32 | spacing | pixels between letters |
| 0x08 | float, float | scaleX, scaleY | 1.0; the game puts its own values here after loading (screen size / 1024, / 768) |
| 0x10 | i32 | lineHeight | pixels |
| 0x14 | i32 | firstChar | character code that belongs to map[0] |
| 0x18 | i32 | mapCount | entries of `map` |
| 0x1c | i32 | glyphCount | entries of `ids` and `glyphs` |
| 0x20 | idType[glyphCount] | ids | character code of each glyph |
| behind | `FontGlyph[glyphCount]` | glyphs | 28 bytes each |
| behind | mapType[mapCount] | map | glyph number of the character `firstChar + index`, 0-based |

| Version | idType | mapType | Size of the file |
|---|---|---|---|
| 1.01 (patch) | u16 | u16 | 32 + glyphCount * 30 + mapCount * 2 |
| 1.00 (disc) | u8 | i32 | 32 + glyphCount * 29 + mapCount * 4 |

There is no version number in the file: only the size tells the two apart. Program 1.01 reads the first kind only.

`FontGlyph`:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | i32 | spaceBefore | pixels before the letter; may be negative |
| 0x04 | i32 | width | width of the letter, pixels; 0 = the letter is skipped, with its spaceBefore, spaceAfter and spacing |
| 0x08 | i32 | spaceAfter | pixels after the letter; may be negative |
| 0x0c | float x 4 | u0, v0, u1, v1 | corners in the picture, 0..1, v = 0 at the top |

`ids` and `map` say the same in both directions: `map[ids[i] - firstChar] == i`. Characters without a glyph are mapped to a glyph of the font as well.

## Quirks

- `Load` builds a name with `.inf`, then opens the name without extension.
- A character outside of the map is drawn as `map[5]`, the sixth character of the font; the text wrapping (0x4aa690) takes glyph 0 for its width. Glyph numbers in
  `map` are not checked: one past the end reads past the table. Space is `spaceW` pixels, line feed a new line of `lineHeight`; neither uses the map.
- A few glyphs for missing characters have u1 < u0, and some corners are a little below 0. They draw nothing useful; do not treat this as an error.
