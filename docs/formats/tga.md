# Pictures: *.tga

Purpose: all textures and menu pictures, and the screenshots. Reader of the game: `VidImage::LoadTga` 0x4abf30; writer: `VidImage::Save` 0x4ac730.
Our reader: `tga.py`, 1804 files, 563 MB.

## What the game accepts

Truevision TGA, types 1 and 9 (palette of 16, 24 or 32 bits), 2 and 10 (true colour); 9 and 10 are run-length coded. Type 3 and 11 (grey) are not read.

| Offset | Type | Name | Used as |
|---|---|---|---|
| 0 | u8 | id length | skipped bytes after the header |
| 1 | u8 | palette type | |
| 2 | u8 | type | see above |
| 3 | u16, u16, u8 | palette first, length, bits | |
| 8 | u16, u16 | x, y | ignored |
| 12 | u16, u16 | width, height | |
| 16 | u8 | bits per pixel | 16 -> image format 1, 24 -> 3, 32 -> 7 |
| 17 | u8 | descriptor | 0x20 = first row is the top one; otherwise the picture is turned upside down |

Shipped: 24 bits (1051 files), 32 bits (748), 16 bits (5); only three are run-length coded. 1773 end with a TGA 2.0 footer, which is never read.
22 have a side that is not a power of two.

Screenshots: `ScreenShots/rally_<i>.tga`, key F12, type 2, 24 or 32 bits, 28 bytes of id text, descriptor 32. The number starts at the first free one of
this run; the folder must exist.

Quirk: more than 40 bits per pixel would overrun a buffer. A port should refuse any other depth.
