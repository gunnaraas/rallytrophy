# Stage data: reset, npf, spf, apf, ai

All files lie in `data/tracks/track<1-5>/data/`; `<N>` is the stage number. All are read-only for the player's version of the game.
The text files next to them (`stage<N>.txt`, `.snd`, `stagetimes<N>.ini`, `info.ini`) are in [config-keys.md](config-keys.md).

Common: little-endian, metres, y is up. The files are open at the end: nothing follows the last record.

## reset<N>.bin

Purpose: the middle line of the road, a frame about every 10 m. Used for the distance driven, for putting a car back, and for wrong-way tests.
Reader of the game: `Stage::LoadReset` 0x414b20. Written by the developers' recorder `Stage::AddPoint` 0x4149d0 (a new point after more than 10 m).
Our reader: `reset.py`, 42 files.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | i32 | checkpointCount | 150 .. 666 |
| 4 | `Checkpoint[count]` | | 0x48 bytes each |

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | float[16] | right, up, forward, position | rows of a matrix. The position is at 0x30; 0x3c (`positionW`) is 1.0 |
| 0x40 | float | distance | m from the start: sum of the straight steps |
| 0x44 | i32 | index | its own number |

Derived: `Stage::trackLength` = distance of the last record (1542 .. 7009 m). `NearestCheckpoint` 0x414dc0 finds the record for a position.

## stage<N>.npf: pace notes

Reader: `Stage::LoadSoundFiles` 0x416260; use: `FindPaceNote` 0x416980, the nearest note in the x-z plane within 1000 m. Our reader: `npf.py`, 32 files
(championship stages only; arcade stages have none).

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | i32 | magic | 0x1234 |
| 4 | i32 | version | 100 |
| 8 | i32 | paceNoteCount | 22 .. 49 |
| 12 | record[count] | | 0x28 bytes: i32 sound[4], vec3 position, vec3 direction (unit length) |

`sound` is an index into `g_speechFiles` (0x500328, 68 names), spoken one after the other; -1 = none. The game keeps each as a signed char.
The record in memory is `PaceNote` (include/surface_zone.h; called `SurfaceZone` before 2026-12-24).

## stage<N>.spf: sound points

Reader: the same function. Our reader: `spf.py`, 42 files.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | i32 | magic | 0x3100 |
| 4 | i32 | version | 100 |
| 8 | i32 | pointCount | |
| 12 | record[count] | | 16 bytes: vec3 position, i32 sound = number `Sfx<NN>` in 3dsounds.ini, 0..31 |

Derived: y is raised by the sound's Height, the volume is Volume times the effects volume.

## stage<N>.apf: animal paths

Reader: `Stage::Load` 0x416f30, only in single-player rallies with "wildlife" on (not arcade, not network). Our reader: `apf.py`, 28 files.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | i32 | magic | 0x2122 |
| 4 | i32 | version | 100 |
| 8 | i32 | count | |
| 12 | record[count] | | 24 bytes: vec3 from, vec3 to |

Derived: the direction and the horizontal length; the nearest reset record of the middle point. An animal appears when the player comes near this
record (AnimalActivateDistance, AnimalPropability) and walks from one end to the other. The model is `models/animal_run.bmf`.

## stage<N>.ai: racing line of the opponents

Reader: `AiPath::Load` 0x49faf0. Our reader: `aipath.py`, 10 files (the arcade circuits; only there do opponents drive on the road).

| Type | Name | Meaning |
|---|---|---|
| i32 | nodeCount | |
| 24 bytes each | nodes | vec3 position, float width (half road, 2.03 .. 7.06, mostly 4.25), float unk28 (an angle 0 .. 2 pi, not used), float offset |
| i32 | segmentCount | equal to nodeCount |
| 40 bytes each | segments | i32 brakingAllowed, float curve, vec3 control[2], float offsetControl0, offsetControl1 |

The line is closed (`LinkSegments` 0x49fd50): segment i goes from node i to node i + 1 as a Bezier curve with the two control points; the offset of
the racing line from the middle runs the same way with its own two controls. `brakingAllowed` holds for the whole segment. `curve` is
0 .. 97.6; values above 70 count as sharp.

Quirk: 20 of the `brakingAllowed` values are rubbish of the exporter instead of 1. Test for "not 0", never for "1".
