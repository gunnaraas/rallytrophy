# Archives: *.bzf

Purpose: a folder packed into one file. The path `data/menu/x.tga` is looked for in `data/menu.bzf`, entry `x.tga`.
This page adds to [data-formats.md](../analysis/data-formats.md) (section 2) and [file-archive-cache.md](../analysis/file-archive-cache.md).
Reader: `tools/formats/bzf.py`. Proven on 55 archives, 2975 entries, every byte used.

| Address | Function | Part |
|---|---|---|
| 0x4a4f50 | `File::Open(name, mode)` | mode 0x81 read, 0x82 write, 0xa1 read for pictures; 0x100 = text flag. Checks the signature |
| 0x4a5430 | `File::OpenArchiveEntry` | loads the directory once, finds the entry |
| 0x4a5920, 0x4a6050 | `ArchiveHasEntry`, `File::Exists` | |
| 0x4a5e00, 0x4a6090 | `File::Read`, `Refill` | 8 KiB window, XOR and inflate |
| 0x4a5ee0 | `File::ReadLine` | text lines |
| 0x4a4cb0 | `FreeArchiveCaches` | frees the cached directories |

No function of the game writes an archive.

## Layout

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | u32 | magic | 0x667a6262 ("bbzf"); the program does not check it |
| 4 | u32 | version | 0x06062001; not checked either |
| 8 | u32 | count | number of entries |
| 12 | `ArchiveEntry[count]` | | 0x35 bytes each, packed, XORed |
| behind | bytes | | the payloads, one after the other, without gaps, each XORed |

`ArchiveEntry`:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | u8 | compressed | nonzero: the payload is a zlib stream |
| 0x01 | u32 | offset | from the start of the file |
| 0x05 | u32 | size | size of the content, without the 43 bytes of the signature |
| 0x09 | u32 | storedSize | bytes in the archive |
| 0x0d | char[0x28] | name | ends with NUL; compared without case |

XOR key: the low bytes of `g_archiveXorTable[256]` (0x501d10, one dword per byte). The key index starts at 0 at the first byte of the
directory (file offset 12) and again at 0 at the first byte of each payload. The older page says "restarts at 12": its table is the same one,
turned by 12 places. That was open question 4 there; there is nothing odd in the packer.

Every unpacked payload begins with the signature `(c) 2001 by JoWooD Productions Software AG` and a NUL (43 bytes). `Open` compares it and
throws "Invalid file" when it differs. `GetSize`, `Tell` and the entry size do not count it. zlib is version 1.1.3.

## Search order

- `Open` for reading tries the archive first and the loose file second.
- `Exists` looks for the loose file first. A loose file therefore cannot replace an archived one, although `Exists` is true for both.
- The patch replaces whole archives (`extras.bzf`, `language.bzf`, `Global/fonts.bzf`).

## Quirks

- Reading past the end of an archive entry does not fail: the loop in `Read` gets no new bytes. A port must return an error or stop.
- `ReadLine` skips CR and LF before a line, so empty lines do not exist for the caller. A last line without a line end works.
