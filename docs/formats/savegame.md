# Save games

Our reader: `saves.py`. No real file was at hand: checked against the writing functions and an example. Car state: [recorder.md](recorder.md).

## savegame/arcade<n>.SAV, savegame/rally<n>.SAV

`SaveGame::SaveSlot` 0x44d260, `LoadSlot` 0x44d6a0, `GetSlotInfo` 0x44e6a0, `FillHeader` 0x44e960.

| Type | Name | Meaning |
|---|---|---|
| u32 | magic | 0x8195 |
| u32 | version | 0x20011010 |
| `SlotRecord` | | 0x6c bytes |
| `playerCount + remaining` players | | first the local players, then the computer's |

`SlotRecord`:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | char[0x20] | name | name of the save game, typed by the player |
| 0x20 | i32 | playerCount | number of local players, 1..6; 0 in memory means a free place |
| 0x24 | i32 x 3 | rally, stage, difficulty | 1..5; the stage to drive next, from 1; 0 novice, 1 intermediate, 2 expert |
| 0x30 | SYSTEMTIME | when | eight u16: year, month, day of the week (0 = Sunday), day, hour, minute, second, millisecond; UTC |
| 0x40 | i32 x 2 | place, rank | of the player named in `playerName`, for the list in the menu |
| 0x48 | char[0x20] | playerName | name of a local player, for the list in the menu |
| 0x68 | i32 | remaining | number of the other players |

`SlotPlayerRecord`, 0x74 bytes. In a rally file a car state follows after each **local** player; arcade files have none. The file itself does not say
which kind it is, only its name does.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | i32 | size | 0x74 |
| 0x04 | char[0x20] | name | |
| 0x24 | i32 x 3 | nationality, automaticGears, carModel | number of the flag, 0 or 1, 1..22 |
| 0x30 | i32[10] | results | ms per stage |
| 0x58 | i32 | resultCount | used entries of `results`, 0..10 |
| 0x5c | i32 x 3 | points, place, rank | of the championship; place in this rally and in the championship, 1 = first |
| 0x68 | i32 | startSlot | start place of the next stage |
| 0x6c | i32 x 2 | savedPoints, savedRank | points and rank before this rally |

`<n>` is 0..7. Fixed text fields are copied whole; the bytes behind the NUL can be anything.
Program 1.00 writes the same layout with the same version.

Invalid data:

- `LoadSlot` refuses a wrong magic or version (and leaves the file open). It checks no other field.
- `GetSlotInfo`, for the list in the menu, checks neither of the two. A missing file is a free place.
- `LoadSlot` also sets the options `difficulty`, `playerCount` and the players' names. In a rally file, when the only local player has a car with an even number, the race is an FTC race.

## savegame/relay.sav

Purpose: carries a rally from one stage to the next. `SaveRelay` 0x44e3e0, `LoadRelay` 0x44deb0, `SaveStats` 0x44e650.

u32 0x63777472, u32 0x20020109, then a ciphered part: `SaveBody`, a car state, `i32 results[10]` for 1 + 19 players, filled up to whole dwords.

`SaveBody`, 0x5a5 bytes, packed:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | char[0x1e] | name | |
| 0x1e | u8 | nationality | number of the flag |
| 0x1f | u8 | carModel | 1..22 |
| 0x20 | u8 | automaticGears | 0 or 1 |
| 0x21 | u8 | rally | 1..5 |
| 0x22 | u8 | stage | the stage to drive next, from 1 |
| 0x23 | u8 | done | 0: may be loaded; not 0: the stage was started already |
| 0x24 | u8 | difficulty | 0..2 |
| 0x25 | i32[32][10] | splitTimes | ms since the start, by stage and split |
| 0x525 | float[32] | topSpeed | km/h, by stage |

Stage index of the two tables: rally * 6 - 6, plus 2 for rally > 1, plus stage - 1 (0..31: rally 1 has 8 stages, the others 6).
The results are those of the local player first, then of the 19 computer players; ms per stage, 0 for stages not driven.

The size of the ciphered part is (0x5a5 + 0x8c + 4 * floats of the car state + 800), rounded up to a multiple of 4; the added bytes are rubbish. Decipher all of it at once.

- The game saves twice for every two stages: after the service, just before the first of them, with `done` one higher than it was (so not 0); and after the second one,
  if the player finished it, with `stage` one higher and `done` = 0.
- `LoadRelay` refuses a wrong magic or version, `done` other than 0, and a stage behind the last one of the rally. At stage 1 it takes only `SaveBody` and starts the rally anew.

Quirk: `LoadRelay` sets `g_race.ftcRace` for an even car model and clears it again at its end.

Version 1.00 has no `relay.sav`.

## The cipher

Class `Cipher`: `Encrypt` 0x4010f0, `Decrypt` 0x401180; our version is `cipher.py`. It is Block TEA, the predecessor of XXTEA: a word is mixed with its left neighbor
only. It works in place on `n` = size / 4 u32 words `v[0..n-1]`; one to three bytes behind them stay as they are. With n = 0 nothing happens; with n = 1 it cannot be undone, but no file is that short. All sums are modulo 2^32.

    rounds = 0x34 / n + 6                       (integer division)
    mix(i, sum) = (((z >> 5) ^ (z << 4)) + z) ^ (key[(i & 3) ^ ((sum >> 2) & 3)] + sum)
                  with z = v[i - 1], or v[n - 1] for i = 0

    encrypt: sum = 0; repeat rounds times:  sum += 0x9e3779b9;  for i = 0 .. n-1:  v[i] += mix(i, sum)
    decrypt: sum = rounds * 0x9e3779b9; repeat rounds times:  for i = n-1 .. 0:  v[i] -= mix(i, sum);  then sum -= 0x9e3779b9

The key is four u32 at 0x4fa2e4 of the program, with the same values again at 0x4ff3d4 for the high scores. The readers take it from
the program file; it is not written down here. There is no checksum: a changed file gives rubbish, not an error.
