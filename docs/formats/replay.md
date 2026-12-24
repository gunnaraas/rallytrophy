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
| i32 | | 0x204: byte size of the rest |
| i32 | animalLogCount | used entries |
| i32[0x80] | animalLog | reset records at which an animal appeared |

`ReplayRecord`:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | char[0x20] | label | text of the player |
| 0x20 | i32 | carModel | 1..22 |
| 0x24 | i32 | rally | 1..5 |
| 0x28 | i32 | stage | 1..10 |
| 0x2c | i32 | difficulty | 0 novice, 1 intermediate, 2 expert |
| 0x30 | i32 | gameMode | |
| 0x34 | i32 | lapCount | |
| 0x38 | SYSTEMTIME | date | eight u16, UTC |
| 0x48 | char[0x20] | driver | |
| 0x68 | i32 | otherPlayers | |
| 0x6c | u8 x 4 | damageEnabled, networkGame, arcadeMode, empty | flags; empty = 0 |

Player block: the record below, a car state, i32 number of samples, a recorder.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x000 | i32 | size | 0x1d4 |
| 0x004 | char[0x20] | name | |
| 0x024 | i32 x 3 | nationality, automaticGears, carModel | |
| 0x030 | float | maxSpeed | m/s |
| 0x034 | i32[90] | splitTimes | ms |
| 0x19c | i32[10] | results | ms per stage |
| 0x1c4 | i32 x 4 | resultCount, stagePlace, bestLapTime, startSlot | |

Quirks:

- When a player has no samples the writer still writes the 12-byte head of the recorder, but the loader skips it. Such a file goes out of step.
  Our reader follows the writer.
- The slot number is written into two characters: only 0..9 work.

## data/replay/replay<rally>_<stage>.ini and .rep: the ghost car

`RaceMode::LoadReplay` 0x48de10, `SaveReplay` 0x48e1f0. The `.ini` is **binary**, not a text file:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | u32 | magic | 0x20010730 |
| 4 | i32 | carModel | |
| 8 | i32[5] | setup | as in the car state |

It must have exactly 0x1c bytes. The `.rep` is one recorder and nothing else. If one of the two is missing, there is no ghost.
There is one ghost per stage, for all cars. `data/replay/demomode<n>.rep` would be the same format, but is not shipped.
