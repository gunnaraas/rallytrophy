# Shared blocks: recorder and car state

Two blocks that appear inside replays, save slots and ghost files. Our reader: `carstate.py`, used by `saves.py`.
No real file with these blocks was at hand. They are checked against the writing functions, the struct sizes and an example only.

## Recorder (`RecPool`)

Purpose: the drive of one car as samples. `Push` 0x4013c0, `Save` 0x401920, `WriteTo` 0x4019e0, `Load` 0x401a40, `ReadFrom` 0x401b00.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | i32 | magic | 0x42420008 |
| 4 | i32 | count | number of samples |
| 8 | i32 | lastTime | ms, time of the last sample; 0 without samples |
| 12 | sample[count] | | 0x5c bytes each |

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | i32 | time | ms since the start; at least 40 ms after the sample before |
| 0x04 | u8 x 4 | throttle, brake, handbrake, clutch | 0..1 times 255 |
| 0x08 | u8 | steer | -1..1 times 127, plus 128 (1..255; 128 = straight) |
| 0x09 | u8 | gear | signed: -1 reverse, 0 neutral, 1 first gear, ... |
| 0x0a | u16 | rpm | engine speed |
| 0x0c | s16 | steerRate | change of the steering: (mean of the last 4 steps - mean of the 4 before) times 16383. Playback ignores it; the network play predicts with it |
| 0x0e | float[4] | rotation | unit quaternion x, y, z, w |
| 0x1e | float[3] | position | m |
| 0x2a | float[3] | linMom | linear momentum, kg m/s |
| 0x36 | float[3] | angMom | angular momentum, kg m²/s |
| 0x42 | u8[4] | compression | length of the spring, that is the way of the wheel from the top of its travel, as a share of the longest length (`suspMax`), times 255: 0 = pressed together, 255 = hanging free. Wheels: front left, front right, rear right, rear left (so in all tables of 4) |
| 0x46 | s16[4] | spin | turning speed of the wheel, rad/s times 255, -32767..32767 |
| 0x4e | s16[4] | springVelocity | speed of the spring (`spring[i].vel`), m/s times 255, -32767..32767 |
| 0x56 | u8 | shiftProgress | movement of the driver's arm while shifting, 0..1 times 255; otherwise 0 |
| 0x57 | u8 | remoteMask | network play: bit (startSlot - 1) for each other player whose data came too late at this moment; else 0 |
| 0x58 | i32 | ghostTime | ms, when the car became see-through; it stays so for 5000 ms |

Numbers are rounded to the nearest and limited to the range given. The first 0x57 bytes are `CarStateData`, the same as in the network message 1/0 ([network.md](network.md)). The struct is packed.
Between two samples the game runs the physics and blends towards the next sample.

A wrong magic or `count` 0 makes the loader return without samples. It does not check `count`, or that the times grow.

Quirk: playback blends the handbrake from the *brake* values of the samples.

## Car state (`CarSnapshot`, include/car_snapshot.h)

Purpose: setup and damage of a car between stages. 0x8c bytes, then three buffers.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | u8[5] | setup | tyres, gearing, suspension, brake balance, steering; 0..4, normal 2 |
| 0x05 | u8[3] | unk5 | padding, rubbish |
| 0x08 | float[3] | damage | body, engine, drive shaft; this and the next four 0 = whole .. 1 = broken |
| 0x14 | float[4] | wheelDamage | |
| 0x24 | float[4] | steerDamage | |
| 0x34 | float[4] | brakeDamage | |
| 0x44 | float | gearboxDamage | |
| 0x48 | u8[0x1c] | unk48 | not used |
| 0x64 | u8[4] | windowBroken | windows, 1 = broken: front, back, left, right |
| 0x68 | u8, u8 | trunkLoose, hoodLoose | 0 or 1 |
| 0x6a | u8[3], u8[3] | frontLeftBroken, frontRightBroken | 1 = broken: headlights left, right |
| 0x70 | u8[2], u8[2] | brakeBroken, reverseBroken | 1 = broken: brake lights, reversing lights |
| 0x74 | i32[3] | floatCount | number of floats in each buffer: body, trunk, hood; 0 = not dented |
| 0x80 | u32[3] | buffer | pointers of the running program; ignore them, write 0 |
| 0x8c | float[floatCount[0] + [1] + [2]] | | the dents of the body, trunk and hood meshes, in this order |

The buffer sizes depend on the car's model file. The program does not compare them with the model.
