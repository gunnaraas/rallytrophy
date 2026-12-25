# File formats of Rally Trophy 1.01

Every format that the game reads or writes, described from our source in `src/` and `include/`. The readers in `tools/formats/` parse all real files
and check the descriptions. Names are our field names; `unk..` means that the source does not show the meaning. Addresses are those of program 1.01.

For 1.00 against 1.01 see the end of each page; the disc has version 1.00, the patch makes it 1.01.

Common to all binary formats: little-endian, 32-bit int and IEEE float, no alignment gaps unless listed, text in Windows code page 1252 with NUL.
Lengths are metres, y is up, angles in files are degrees and in memory radians, times are ms unless noted.

| Format | Files | Page | Reader |
|---|---|---|---|
| Archive | `Data/**/*.bzf` | [bzf.md](bzf.md) | `bzf.py` |
| Text configuration: grammar, checksum | `.ini`, `.txt`, `.snd` | [config-files.md](config-files.md) | `ini.py` |
| Text configuration: all keys | the same | [config-keys.md](config-keys.md) | `ini_keys.py` |
| Texts of the game, credits | `language_*.txt`, `credits.txt` | [language.md](language.md) | `language.py` |
| Models | `*.bmf` | [bmf.md](bmf.md) | `bmf.py` |
| Pictures | `*.tga` | [tga.md](tga.md) | `tga.py` |
| Sounds, music, films, shaders | `*.wav`, `*.mp3`, `*.bik`, `*.sha`, `*.sfk` | [media.md](media.md) | `audio.py`, `shader.py` |
| Fonts | `data/global/fonts/*` | [font.md](font.md) | `font.py` |
| Road line, pace notes, sound points, animals, racing line | `reset*.bin`, `.npf`, `.spf`, `.apf`, `.ai` | [stage-data.md](stage-data.md) | one each |
| Recorder and car state | inside other files | [recorder.md](recorder.md) | `carstate.py` |
| Replays, ghosts | `replay*.dat`, `champ*.dat`, `replay*_*.ini` + `.rep` | [replay.md](replay.md) | `saves.py` |
| Save games | `arcade*.SAV`, `rally*.SAV`, `relay.sav` | [savegame.md](savegame.md) | `saves.py`, `cipher.py` |
| High scores | `*.hs` | [highscores.md](highscores.md) | `saves.py` |
| Settings | `device.cfg`, `options.cfg` | [settings.md](settings.md) | `saves.py` |
| Points, unlocking | in the program | [career.md](career.md) | none |
| Network messages | no files | [network.md](network.md) | none |

## The check

    python3 -I tools/formats/check.py check [--exe FILE] [--game DIR] [--patch DIR] [--saves DIR] [-v] [NAME...]

Standard library only, about 30 s. The program file gives the archive key, the cipher key and the checksums; none of them is stored in the readers.
Results of 2026-12-24 for the disc version and the unpacked patch 1.01 together (so both versions of the replaced files count):

| Reader | Files | Bytes | Unexplained | Out of range |
|---|---|---|---|---|
| bzf | 55 (2975 entries) | 461,010,287 | 0 | 0 |
| ini | 358 | 868,200 | 0 | 0 |
| language | 6 | 39,487 | 0 | 0 |
| bmf | 236 | 702,368,786 | 0 | 0 |
| tga | 1804 | 563,304,264 | 0 | 0 |
| audio | 425 | 167,038,041 | 0 | 0 |
| shader | 24 | 51,390 | 0 | 0 |
| font | 10 | 447,703 | 0 | 0 |
| reset, npf, spf, apf, ai | 42, 32, 42, 28, 10 | 1,347,552 | 0 | 0 |
| saves (`device.cfg` twice, `options.cfg` once) | 3 | 760 | 0 | 0 |

3017 of 3062 files have a reader; the other 45 are programs, libraries and the manual. An installed 1.01 game alone has 53 archives with 2961 entries, and gives 0 in both columns too.

`python3 -I tools/formats/keys_doc.py` compares [config-keys.md](config-keys.md) with the `ConfigKey` arrays in `src/`: 36 tables, 1639 keys, no difference.

"Explained" has these limits:

- The contents of `.bik` frames, `.mp3` frames, `.sfk` files and shader texts belong to other formats. Only their containers are checked.
- Some BMF fields are parsed but have no known use: `unk0c`, `unk10`, `unk14`, `unkb4`. 
- Replays, ghosts, save games, `relay.sav`, and high scores: **no real file was at hand**. They are checked only against files that
  `saves.py` builds after the writing functions. A mistake in our reading of the source would be in both. Save files of the original would settle this.

## What a port should know first

1. A file that is too short makes the original hang, whatever the format ([bzf.md](bzf.md)). Return an error instead.
2. The archive wins over the loose file when reading, but `Exists` looks at the loose file first ([bzf.md](bzf.md)).
3. No configuration key has a default. A missing key is an error, also for keys that nothing reads.
4. The language files, fonts and three menu files of the disc do not fit program 1.01. The patch is needed.
5. The number of a surface (`surfaceId` of a material, 0..19) links models, `stage<N>.txt`, tyre dynamics, sounds and effects.
6. Many numbers are expanded at load: setups with 3 values become 5 steps, the tyre table is multiplied with the car's factors.
7. Save files are memory copies with sizes, indexes and lengths that the original never checks. Check all of them, and those of the network.
8. Replays and ghosts are played through the physics. They stay in step only if the physics are the same.
