# High scores: data/highscores/highscores.hs, sessionscores.hs

Purpose: the ten best results for every stage, rally and car. `sessionscores.hs` holds those of a network session.
Our reader: `saves.py`. No real file exists here: checked against the program and an example.

`RecordTable`: `LoadRecords` 0x490470, `Save` 0x490820, `SetDefaults` 0x48fe40, `GetRecord` 0x490010, `InsertStageRecord` 0x490050,
`InsertLapRecord` 0x4901b0, `InsertRallyRecord` 0x490310.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | u32 | version | 0x20020122 |
| 4 | u8[0x133440] | | ciphered ([savegame.md](savegame.md)): `ScoreRecord[57][23][10]` |

- 57 lists: rally 1 has 13, rallies 2 to 5 have 11 each. The first list of rally index g is 0 for g = 0, else g * 11 + 2.
  The first three lists of a rally are the whole rally at the three levels, the others are its stages.
- 23 cars: 0 = all cars, 1..22 = this model.
- 10 places, the best first.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | char[0x1e] | name | |
| 0x1e | u8 | nationality | |
| 0x1f | u8 | carModel | |
| 0x20 | SYSTEMTIME | date | UTC |
| 0x30 | i32[10] | splits | ms |
| 0x58 | i32 | time | ms |
| 0x5c | float | maxSpeed | m/s |

`InsertStageRecord` sorts by `splits[9]`, the other two by `time`. An empty table has splits in steps of 36 s, time 6 min, and 60 min for whole rallies.

## Older versions

| Version | Layout | What 1.01 does |
|---|---|---|
| 0x20020111 | not known | starts an empty table |
| 0x20011129 | not ciphered, `ScoreRecord[5][13][23][10]` | converts, with new nationality numbers (`g_nationalityRemap`, 0x4ff354) |
| 0x20010823 | not ciphered, `OldScoreRecord[5][10][10]`, 0x68 bytes each | converts |
