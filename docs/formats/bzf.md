# Archives: *.bzf

A folder packed into one file. The path `data/menu/x.tga` is looked for in `data/menu.bzf`, entry `x.tga`. Archives do not contain folders or other
archives. No function of the game writes one. Reader: `tools/formats/bzf.py`.

| Address | Function (src/file.cpp) | Part |
|---|---|---|
| 0x4a4f50 | `File::Open(name, mode)` | archive first, then the loose file; checks the signature |
| 0x4a5430 | `File::OpenArchiveEntry` | loads the directory once, finds the entry |
| 0x4a5920, 0x4a6050 | `ArchiveHasEntry`, `File::Exists` | |
| 0x4a5e00, 0x4a6090 | `File::Read`, `Refill` | 8 KiB window, XOR and inflate |
| 0x4a5ee0 | `File::ReadLine` | text lines |
| 0x4a4cb0 | `FreeArchiveCaches` | frees the cached directories |

## Layout

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | u32 | magic | 0x667a6262, the characters `bbzf`; the game does not check it |
| 4 | u32 | version | 0x06062001; not checked either |
| 8 | u32 | count | number of entries, 1 or more |
| 12 | `ArchiveEntry[count]` | | 0x35 bytes each, packed, XORed as one block |
| 12 + 0x35 * count | bytes | | the payloads, in the order of the directory, without gaps, each XORed as its own block |

`ArchiveEntry`:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | u8 | compressed | 0: the payload is stored; not 0 (always 1 in the files): it is a zlib stream |
| 0x01 | u32 | offset | of the payload, from the start of the archive |
| 0x05 | u32 | size | size of the content, **without** the signature |
| 0x09 | u32 | storedSize | size of the payload in the archive, **with** the signature |
| 0x0d | char[0x28] | name | ends with NUL, the rest is NUL; at most 39 characters; compared without case |

## Shipped archives

Below `Data/`, version 1.00. Case as in the file names.

| Archives | Contents |
|---|---|
| `language`, `menu`, `settings`, `shaders`, `soundfx`, `speech` | texts; menu pictures and layouts; settings; effect files; sounds; co-driver |
| `Cars/car_1` to `car_22` | models, textures, sounds and settings of one car |
| `Drivers/driver1`, `driver2` | models and textures of the driver and co-driver |
| `Global/dynamics`, `effects`, `flares`, `fonts`, `overlay`, `surfacesounds`, `weather` | tyre dynamics; the rest as the names say |
| `Tracks/track1` to `track5`, each with `data`, `models`, `textures` | the stages of one country |

Music and films are loose files ([media.md](media.md)).

## XOR

`plain[i] = stored[i] ^ key[i % 256]`, where `i` counts from the first byte of the **block** (the directory, or one payload), not of the file. The key
is the table `g_archiveXorTable` in src/file.cpp, 256 bytes, at 0x501d10 of the program. It is the same in the programs 1.00 and 1.01. For a compressed entry undo the XOR first, then inflate.

## Signature

Each payload (after inflating) begins with the 43 bytes `(c) 2001 by JoWooD Productions Software AG` and NUL. `Open` compares them and throws
"Invalid file" when they differ. Then comes the content: `size` bytes. For a stored entry `storedSize = size + 43`.
The streams are ordinary zlib (RFC 1950, with header and Adler-32). The game does not look at the result of `inflate`, so a damaged stream is not reported.

## Search order

- `Open` for reading tries the archive first and the loose file second. `Exists` looks for the loose file first. A loose file therefore cannot replace
  an archived one, although `Exists` is true for both.
- The archive name is the path up to the last `/` or `\` with `.bzf` put behind it. A path without a folder is never looked for in an archive.
- An archive is read once; the directory stays in memory until `FreeArchiveCaches`. If a name occurs twice, the first entry counts.
- Files for writing (`Open` with mode 2) are always loose files.
- Neither the archives nor the paths in the program agree in upper and lower case (`Data/Global/fonts.bzf`, `data/global/fonts/`).

## Invalid data and quirks

- **Reading past the end never returns.** `Read` waits for bytes that do not come: the game hangs. This holds for archives and loose files. It is the
  answer of the original to every file that is too short, in all formats below, unless their page says otherwise.
- `ReadLine` skips all CR and LF before a line, so empty lines do not exist for the caller. It has no test for the end of the file: a
  last line without CR or LF hangs too. A line that fills the buffer gets no NUL.
- Opening a missing loose file for reading creates an empty one: the old stream library of Visual C++ does this unless told not to. Nearly all callers
  ask `Exists` first. `LoadTga` opens with "do not create" and throws "Bitmap not loaded".

## Differences between the versions

None in the format. The patch 1.01 brings `Data/extras.bzf` (new), `Data/language.bzf` and `Data/Global/fonts.bzf` (replaced) and the loose file `Data/Settings/input.ini`.
