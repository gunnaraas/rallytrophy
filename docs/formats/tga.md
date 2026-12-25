# Pictures: *.tga

All textures, menu pictures, letters of the fonts, and the screenshots. A subset of Truevision TGA.
Reader of the game: `VidImage::LoadTga` 0x4abf30; writer: `VidImage::Save` 0x4ac730 (src/vid_image.cpp). Our reader: `tools/formats/tga.py`.

## Header, 18 bytes

| Offset | Type | Name | What the game does with it |
|---|---|---|---|
| 0 | u8 | idLength | skips so many bytes after the header |
| 1 | u8 | paletteType | **ignored**: only `type` decides whether a palette is read |
| 2 | u8 | type | 1 palette, 2 true colour, 9 and 10 the same run-length coded; anything else is refused |
| 3 | u16 | paletteFirst | number of the first palette entry in the file |
| 5 | u16 | paletteCount | |
| 7 | u8 | paletteBits | 16, 24 or 32 |
| 8 | u16, u16 | x, y | ignored |
| 12 | u16, u16 | width, height | pixels |
| 16 | u8 | bits | per pixel: 16, 24, 32; 8 for pictures with a palette |
| 17 | u8 | descriptor | bit 0x20: the first row of the file is the top one; otherwise the bottom one. All other bits are ignored |

Then: the id text, the palette (types 1 and 9 only), the pixels. The game stops there; what follows is not read.

## Pixels

| bits | Order of the bytes | Image format in memory |
|---|---|---|
| 8 | index into the palette | 0 |
| 16 | u16: bits 0-4 blue, 5-9 green, 10-14 red; bit 15 is not used | 1 |
| 24 | blue, green, red | 3 |
| 32 | blue, green, red, alpha (255 = solid) | 7 |

- 5-bit colours become 8 bits as `(v << 3) | (v >> 2)`.
- Palette entries are stored as blue, green, red. Of 16-bit entries only `v << 3` is taken, without the low bits; the fourth byte of 32-bit entries is thrown away.
- Rows have no padding.
- Run-length coding (9, 10): a byte `p`; count = `(p & 127) + 1`; bit 128 set: one pixel follows and is repeated count times; not set: count pixels follow.
  Packets may run over the end of a row.
- For type 9 the game reads one byte per pixel whatever `bits` says.

## Invalid data

- Another `type` (3 and 11, grey): `LoadTga` returns 0 with size and memory set but no pixels in it. No caller looks at the result; the picture shows rubbish.
- `bits` over 40 in type 10, more than 256 palette entries, and a last packet that runs past the picture overwrite memory. A palette of another depth is not skipped.
  A port should refuse all of them.
- A missing file throws "Bitmap not loaded"; a file that is too short hangs ([bzf.md](bzf.md)).

## What the files contain

Type 2 with 24 bits (1048 files of the patched game), 32 bits (743) and 16 bits (5); type 10 with 24 bits (3). No palettes, no id text, x and y are 0. One file has the first row on top.
1768 end with a TGA 2.0 footer (26 bytes, ending in `TRUEVISION-XFILE.` and NUL); one of them has a 495-byte extension area before it. 22 have a side that is not a power of two.

## Screenshots

`ScreenShots/rally_<i>.tga`, key F12. Type 2; 28 bytes of id text (`Bugbear Entertainment Ltd. ` and a NUL); descriptor 0x20; 24 bits, or 32 when the source picture has alpha.
`<i>` starts at 1 in every run of the game, so older pictures are overwritten. The folder must exist; the installer makes it.

## Differences between the versions

None.
