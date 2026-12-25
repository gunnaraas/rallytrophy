# Replays and ghosts

Our reader: `saves.py`. No real file exists here: checked against the writing functions and an example. Blocks: [recorder.md](recorder.md).
See also [replay-header-load.md](../analysis/replay-header-load.md).

## savegame/replay<0-9>.dat, savegame/champ<rally>_<stage>.dat

| Address | Function | Part |
|---|---|---|
| 0x404100, 0x4042c0 | `ReplayFiles::SaveReplay`, `SaveChamp` | choose the name |
| 0x404590, 0x4047c0 | `Write`, `WriteState` | head; one player |
| 0x403ca0, 0x404930 | `Load(index)`, `Load(index, record)` | whole file; head only, for the menu |
| 0x416e70, 0x48f600 | `Stage::Save`, `ReplayRace::Load` | animals |

| Type | Name | Meaning |
|---|---|---|
| u32 | magic | 0x198bf3ae |
| u32 | version | 0x20020109 |
| `ReplayRecord` | | 0x70 bytes, below |
| player block | | the driver of the replay, then `otherPlayers` more |
| i32 | | 0x204: byte size of the rest. The loader takes any size, but then uses 0x204 bytes |
| i32 | animalLogCount | used entries, 0..64; the game does not check this when it writes or reads |
| {i32, i32}[64] | animalLog | animals that ran: number of the path in `stage<N>.apf` (from 0), time of the race in ms. Unused entries are 0 or rubbish |

`ReplayRecord`:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | char[0x20] | label | text of the player |
| 0x20 | i32 | carModel | 1..22 |
| 0x24 | i32 | rally | 1..5 |
| 0x28 | i32 | stage | 1..10 |
| 0x2c | i32 | difficulty | 0 novice, 1 intermediate, 2 expert |
| 0x30 | i32 | gameMode | 0 championship, 1 single rally, 2 single stage, 3 time trial |
| 0x34 | i32 | lapCount | 1 outside of the arcade; there 3, 6 or 9 |
| 0x38 | SYSTEMTIME | date | eight u16: year, month, day of the week (0 = Sunday), day, hour, minute, second, millisecond; UTC |
| 0x48 | char[0x20] | driver | name of the local player |
| 0x68 | i32 | otherPlayers | 0 in a rally; in arcade and network games all players but the local one |
| 0x6c | u8 x 4 | damageEnabled, networkGame, arcadeMode, empty | 0 or 1; empty is 0 in a file (the menu sets it to 1 for a free place) |

Player block: the record below, a car state (as it was at the start of the stage), i32 number of samples, a recorder (its `count` is the same number).

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x000 | i32 | size | 0x1d4 |
| 0x004 | char[0x20] | name | |
| 0x024 | i32 x 3 | nationality, automaticGears, carModel | number of the flag, 0 or 1, 1..22 |
| 0x030 | float | maxSpeed | m/s |
| 0x034 | i32[90] | splitTimes | ms since the start, 10 splits for each of up to 9 laps |
| 0x19c | i32[10] | results | ms per stage |
| 0x1c4 | i32 x 4 | resultCount, stagePlace, timeDifference, startSlot | used entries of `results`; 1 = first; ms; number of the start place |

Quirks:

- When a player has no samples the writer still writes the 12-byte head of the recorder, but the loader skips it. Such a file goes out of step.
  Our reader follows the writer.
- The slot number is written into two characters: only 0..9 work. The menus use 0..7. The texts are copied without a check of their length: write at most 31 characters and a NUL.
- With a wrong magic or version nothing is loaded. No other field is checked; car, rally, stage and level are used as indexes.

## data/replay/replay<rally>_<stage>.ini and .rep: the ghost car

`RaceMode::LoadReplay` 0x48de10, `SaveReplay` 0x48e1f0. The `.ini` is **binary**, not a text file:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | u32 | magic | 0x20010730 |
| 4 | i32 | carModel | 1..22 |
| 8 | i32[5] | setup | the same five values as in the car state, here i32 |

It must have exactly 0x1c bytes. The `.rep` is one recorder and nothing else. If one of the two is missing, or size or magic are wrong, there is no ghost.
When a recorder is empty no `.rep` is written, but the `.ini` is. The folder must exist: writing without it stops the game with "Cannot open file".
There is one ghost per stage, for all cars. `data/replay/demomode<n>.rep` would be the same format, but is not shipped.

## Differences between the versions

Version 1.00 has no `replay<n>.dat` and `champ*.dat`. The ghost files and the recorder have the same magic numbers and record sizes in both.
