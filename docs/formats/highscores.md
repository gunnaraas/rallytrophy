# High scores: data/highscores/highscores.hs, sessionscores.hs

Purpose: the ten best results for every stage, rally and car. `sessionscores.hs` holds those of one run of the program and is kept only with `/s` on the command line.
Our reader: `saves.py`. No real file was at hand: checked against the program and an example.

`RecordTable`: `LoadRecords` 0x490470, `Save` 0x490820, `SetDefaults` 0x48fe40, `GetRecord` 0x490010, `InsertStageRecord` 0x490050,
`InsertLapRecord` 0x4901b0, `InsertRallyRecord` 0x490310.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | u32 | version | 0x20020122 |
| 4 | u8[0x133440] | | ciphered ([savegame.md](savegame.md)): `ScoreRecord[57][23][10]` |

- 57 lists: rally 1 has 13, rallies 2 to 5 have 11 each. The first list of rally index g is 0 for g = 0, else g * 11 + 2.
  Lists 0..2 of a rally are the whole rally as novice, intermediate and expert (network games count as expert); list 2 + s is stage s, first the rally stages, then the two arcade stages
  (by lap time).
- 23 cars: 0 = all cars, 1..22 = this model. A result is put into both.
- 10 places, the best first; with equal times the older one stays in front.
- The file has 0x133444 bytes. The number of a record is (list * 23 + car) * 10 + place, each counted from 0.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | char[0x1e] | name | empty in the default table |
| 0x1e | u8 | nationality | number of the flag |
| 0x1f | u8 | carModel | 1..22 |
| 0x20 | SYSTEMTIME | date | eight u16, as in a save game; UTC |
| 0x30 | i32[10] | splits | ms since the start; 0 for whole rallies |
| 0x58 | i32 | time | ms: whole rally, or best lap; 0 for rally stages, whose time is `splits[9]` |
| 0x5c | float | maxSpeed | m/s |

`InsertStageRecord` sorts by `splits[9]`, the other two by `time`. An empty table has splits 36000, 72000 .. 360000, time 360000 (3600000 for whole rallies),
speed 0, no name, the present date and the car of its list (1 in list 0).

Missing file: an empty table, which is saved later. Unknown version: an empty table too, but the file is written only after a new record. Values inside the table are not checked.
`sessionscores.hs` is deleted at every start of the program and written after a race when the program was started with `/s`.

## Older versions

None of them is ciphered. After reading one the game writes the new version.

| Version | Content behind the version word | What 1.01 does |
|---|---|---|
| 0x20020111 | not known | starts an empty table and reads nothing |
| 0x20011129 | `ScoreRecord[5][13][23][10]` | takes over rally g, list h, car, place; for rallies 2 to 5 (g > 0) the lists 11 and 12 are read and dropped. Changes the nationality |
| 0x20010823 | `OldScoreRecord[5][10][10]`, 0xcb20 bytes | takes over rally g, stage h (0-based), place as list h + 3 of all cars and also, in the same order, into the list of its car; maxSpeed becomes 0; for g > 0 only h < 8. The version that program 1.00 writes |

`OldScoreRecord`, 0x68 bytes:

| Offset | Type | Name |
|---|---|---|
| 0x00 | char[0x1e] | name; 2 bytes padding |
| 0x20 | i32 | nationality, old number |
| 0x24 | u8 | carModel; 3 bytes padding |
| 0x28 | SYSTEMTIME | date |
| 0x38 | i32[10] | splits |
| 0x60 | i32 | time |
| 0x64 | i32 | not used |

New number of the old nationalities 0..31 (`g_nationalityRemap`, 0x4ff354):
0, 1, 2, 3, 4, 5, 7, 13, 9, 14, 17, 19, 20, 21, 61, 22, 28, 26, 30, 37, 39, 41, 42, 45, 49, 51, 52, 53, 54, 55, 58, 62. A larger old number is not checked.
