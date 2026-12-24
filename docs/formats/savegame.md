# Save games

Our reader: `saves.py`. No real file exists here: checked against the writing functions and an example. Car state: [recorder.md](recorder.md).

## savegame/arcade<n>.SAV, savegame/rally<n>.SAV

`SaveGame::SaveSlot` 0x44d260, `LoadSlot` 0x44d6a0, `GetSlotInfo` 0x44e6a0, `FillHeader` 0x44e960.

| Type | Name | Meaning |
|---|---|---|
| u32 | magic | 0x8195 |
| u32 | version | 0x20011010 |
| `SlotRecord` | | 0x6c bytes |
| players | | first the local players, then the computer's |

`SlotRecord`:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | char[0x20] | name | |
| 0x20 | i32 | kind | number of local players |
| 0x24 | i32 x 3 | rally, stage, difficulty | |
| 0x30 | SYSTEMTIME | when | UTC |
| 0x40 | i32 x 2 | place, rank | |
| 0x48 | char[0x20] | text | |
| 0x68 | i32 | remaining | number of the other players |

`SlotPlayerRecord`, 0x74 bytes. In a rally file a car state follows after each **local** player; arcade files have none. The file itself does not say
which kind it is, only its name does.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | i32 | size | 0x74 |
| 0x04 | char[0x20] | name | |
| 0x24 | i32 x 3 | nationality, automaticGears, carModel | |
| 0x30 | i32[10] | results | ms per stage |
| 0x58 | i32 | resultCount | |
| 0x5c | i32 x 6 | points, place, rank, startSlot, savedPoints, savedRank | |

Quirks: `GetSlotInfo` does not check the magic. `LoadSlot` leaves the file open when the magic is wrong.

## savegame/relay.sav

Purpose: carries a rally from one stage to the next. `SaveRelay` 0x44e3e0, `LoadRelay` 0x44deb0, `SaveStats` 0x44e650.

u32 0x63777472, u32 0x20020109, then a ciphered part: `SaveBody`, a car state, `i32 results[10]` for 1 + 19 players, filled up to whole dwords.

`SaveBody`, 0x5a5 bytes, packed:

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | char[0x1e] | name | |
| 0x1e | u8 | kind | the nationality |
| 0x1f | u8 | carModel | |
| 0x20 | u8 | unk8c | automaticGears |
| 0x21 | u8 x 4 | rally, stage, done, level | |
| 0x25 | i32[32][10] | splitTimes | ms, by stage and split |
| 0x525 | float[32] | topSpeed | m/s |

Stage index of the two tables: rally * 6 - 6, plus 2 for rally > 1, plus stage - 1.

Quirk: `LoadRelay` sets `g_ftcRace` for an even car model and clears it again at its end.

## The cipher

Class `Cipher`: `Encrypt` 0x4010f0, `Decrypt` 0x401180; our version is `cipher.py`. It is XXTEA with one change: a word is mixed with its left neighbour
only. Rounds: 0x34 / words + 6. The key is four dwords at 0x4fa2e4, with the same values again at 0x4ff3d4 for the high scores. The readers take it from
the program file; it is not written down here.
