# Settings: device.cfg, options.cfg

Our reader: `saves.py`. Both files are a memory copy of one struct. A missing file, a wrong size or a wrong magic gives the default values, without a message.
Single values are **not checked**: a port must check each against the range below, since many are used as an index.

## data/device.cfg

`LoadSettingsFile` 0x4a4440, `SaveSettingsFile` 0x4a45c0; the struct is `Settings`, 0x98 bytes. Proven on files written by the original program and by our build. 1.00 uses the same layout and magic.

| Offset | Type | Name | Default | Meaning |
|---|---|---|---|---|
| 0x00 | u32 | magic | 0x20011015 | |
| 0x04 | GUID | adapter | 0 | graphics card; 0 = the first |
| 0x14 | char[80] | device | "" | name of the **sound** device; empty = the default one |
| 0x64 | i32 | speakers | 0 | 0 two speakers, 1 headphones, 2 surround, 3 four speakers |
| 0x68 | i32 x 4 | width, height, bpp, refresh | 640, 480, 16, 0 | pixels, 16, 24 or 32 bits, Hz (0 = any); a mode that the graphics card offers |
| 0x78 | i32 | antialias | 0 | 0 = off, else the number that Direct3D takes |
| 0x7c | u8 | tripleBuffered | 1 | 0 or 1 |
| 0x7d | u8 | removedCheckBox | 1 | control 0x3fa, which is not in the setup dialog: 0 after OK; nothing reads it |
| 0x7e | u8 | unk7e | 0 | 1 in every written file; nothing reads it |
| 0x7f | u8 | | 0 | padding |
| 0x80 | i32 | language | by Windows | index in language.ini, 0..19; the default is the entry whose `LanguageId` is that of Windows, else 0 |
| 0x84 | i32 | textureQuality | 0 | 0 = 16 bit, 1 = 32 bit, 2 = compressed |
| 0x88 | i32 | textureFilter | 1 | 0 nearest, 1 linear, 2 anisotropic |
| 0x8c | i32 | mipFilter | 1 | 0 none, 1 nearest, 2 linear |
| 0x90 | i32 | sampleRate | 1 | 0..2 = 11025, 22050, 44100 Hz |
| 0x94 | i32 | voices | 1 | 0..7 = 8, 16 .. 64 voices |

## data/options.cfg

`LoadProgressFile` 0x4a4660, `SaveProgressFile` 0x4a4870; the struct is `Progress`, 0x1c8 bytes. Proven on one file written by our build, which has the same machine code as the original.

| Offset | Type | Name | Meaning; default |
|---|---|---|---|
| 0x000 | u32 | magic | 0x20011217 |
| 0x004 | i32 x 5 | miles, ghost car, mirror, name tags, gauges | 0 or 1; 0, 0, 0, 1, 1 |
| 0x018 | i32 x 3 | ghostMode, damageEffects, wildlife | 0 or 1; 0, 1, 1 |
| 0x024 | i32 | availableCars | 0..3, index of a car mask; 0 |
| 0x028 | i32 | kickoutTime | 0 = off, 1..6 = 500, 1000, 1500, 2000, 2500, 3000 ms (`g_kickoutLimits`, 0x4e2424); 0 |
| 0x02c | i32 | camera | 0..5; 0 |
| 0x030 | i32 | difficulty | 0..2 novice, intermediate, expert; 1 |
| 0x034 | i32 | arcadeLaps | 0..2 = 3, 6, 9 laps; 0 |
| 0x038 | i32 | playerCount | 1..6; 1 |
| 0x03c | char[6][30] | names | "Player 1" .. "Player 6" |
| 0x0f0 | i32[6] | nationalities | number of the flag; 0 |
| 0x108 | i32 | forceFeedbackEnabled | 0 or 1; 0 |
| 0x10c | i32 x 3 | forceLevel, forceSensitivity, forceDeadZone | percent, 0..100 in steps of 5; 50, 50, 5 |
| 0x118 | i32[8] | detail | view distance in percent, steps of 10; track 0..3; opponents 0..4; player 0..4; effects 0..2; reflections 0..2; blending 0..1; fog 0..1. Default 30, 2, 0, 3, 1, 0, 0, 1, then changed to suit the graphics card (`AutoDetectDetail`) |
| 0x138 | i32[6] | soundVolumes | percent: engine, effects, speech, music in the race, music in the menu; nothing reads the sixth. 80, 80, 80, 40, 80, 1 |
| 0x150 | u8[20] | key | the product key in a disguised form (`StoreProductKey` 0x4a42e0). Not described; the reader skips it |
| 0x164 | i32[22] | unlockState | see [career.md](career.md) |
| 0x1bc | i32 x 3 | paceNotesEnabled, speechEnabled, qualifyRequired | 0 or 1; 1, 1, 1 |

The file of program 1.00 (magic 0x20010918, 0x1bc bytes) has the same offsets but ends before `paceNotesEnabled`. The game sets the first two to 1 and leaves `qualifyRequired` as it was.

For a port: read the fields one by one, leave the key out, and check every index. A new file gets zeros in the place of the key.
