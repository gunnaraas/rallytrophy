# Settings: device.cfg, options.cfg

Our reader: `saves.py`. Both files are a memory copy of one struct. A wrong size or magic gives the default values, without a message.

## data/device.cfg

`LoadSettingsFile` 0x4a4440, `SaveSettingsFile` 0x4a45c0; the struct is `Settings`, 0x98 bytes. Proven on one file written by the original program.

| Offset | Type | Name | Default | Meaning |
|---|---|---|---|---|
| 0x00 | u32 | magic | 0x20011015 | |
| 0x04 | GUID | adapter | 0 | graphics card |
| 0x14 | char[80] | device | "" | name of the card |
| 0x64 | i32 | speakers | 0 | 0..3 |
| 0x68 | i32 x 4 | width, height, bpp, refresh | 640, 480, 16, 0 | pixels, bits, Hz (0 = any) |
| 0x78 | i32 | antialias | 0 | |
| 0x7c | u8 | tripleBuffered | 1 | |
| 0x7d | u8 | removedCheckBox | 1 | control 0x3fa, which is not in the setup dialog: 0 after OK; nothing reads it |
| 0x7e | u8 | unk7e | 0 | the second argument of the save function, always 1; nothing reads it |
| 0x7f | u8 | | 0 | padding |
| 0x80 | i32 | language | by Windows | index in language.ini |
| 0x84 | i32 | textureQuality | 0 | 0 = 16 bit, 1 = 32 bit, 2 = compressed |
| 0x88 | i32 x 2 | textureFilter, mipFilter | 1, 1 | |
| 0x90 | i32 | sampleRate | 1 | 0..2 = 11025, 22050, 44100 Hz |
| 0x94 | i32 | voices | 1 | index, 8 to 64 voices |

## data/options.cfg

`LoadProgressFile` 0x4a4660, `SaveProgressFile` 0x4a4870; the struct is `Progress`, 0x1c8 bytes. No file that is surely from the original exists here.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x000 | u32 | magic | 0x20011217 |
| 0x004 | i32 x 5 | miles, ghost car, mirror, name tags, gauges | 0 or 1 |
| 0x018 | i32 x 3 | ghostMode, damageEffects, wildlife | |
| 0x024 | i32 | availableCars | 0..3, index of a car mask |
| 0x028 | i32 | kickoutTime | 0 = off, else index in `g_kickoutLimits` (0x4e2424), ms |
| 0x02c | i32 x 2 | camera, difficulty | |
| 0x034 | i32 | arcadeLaps | 0..2 = 3, 6, 9 laps |
| 0x038 | i32 | playerCount | 1..6 |
| 0x03c | char[6][30] | names | |
| 0x0f0 | i32[6] | nationalities | |
| 0x108 | i32 x 4 | forceFeedbackEnabled, forceLevel, forceSensitivity, forceDeadZone | |
| 0x118 | i32[8] | detail | view distance in percent; track 0..3; opponents 0..4; player 0..4; effects 0..2; reflections 0..2; blending; fog |
| 0x138 | i32[6] | soundVolumes | percent: engine, effects, speech, music in the race, music in the menu; the sixth is not known |
| 0x150 | u8[20] | key | the product key in a disguised form (`StoreProductKey` 0x4a42e0). The reader skips it |
| 0x164 | i32[22] | unlockState | see [career.md](career.md) |
| 0x1bc | i32 x 3 | paceNotesEnabled, speechEnabled, qualifyRequired | |

The older file (magic 0x20010918, 0x1bc bytes) ends before `paceNotesEnabled`. The game sets the first two to 1 and leaves `qualifyRequired` as it was.

For a port: read the fields one by one, leave the key out, and check every index: the original uses them unchecked.
