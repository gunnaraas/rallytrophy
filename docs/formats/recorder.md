# Shared blocks: recorder and car state

Two blocks that appear inside replays, save slots and ghost files. Our reader: `carstate.py`, used by `saves.py`.
No real file with these blocks exists here. They are checked against the writing functions, the struct sizes and an example only.

## Recorder (`RecPool`)

Purpose: the drive of one car as samples. `Push` 0x4013c0, `Save` 0x401920, `WriteTo` 0x4019e0, `Load` 0x401a40, `ReadFrom` 0x401b00.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0 | i32 | magic | 0x42420008 |
| 4 | i32 | count | number of samples |
| 8 | i32 | lastTime | ms |
| 12 | sample[count] | | 0x5c bytes each |

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | i32 | time | ms since the start |
| 0x04 | u8 x 4 | throttle, brake, handbrake, clutch | 0..1 times 255 |
| 0x08 | u8 | steer | -1..1 times 127, plus 128 |
| 0x09 | u8 | gear | 0 reverse, 1 neutral, 2 first gear, ... |
| 0x0a | u16 | rpm | |
| 0x0c | s16 | steerRate | |
| 0x0e | float[4] | rotation | unit quaternion |
| 0x1e | float[3] | position | m |
| 0x2a | float[3] | linMom | linear momentum, kg m/s |
| 0x36 | float[3] | angMom | angular momentum |
| 0x42 | u8[4] | compression | springs, 0..1 times 255 |
| 0x46 | s16[4] | spin | wheels |
| 0x4e | s16[4] | load | wheels |
| 0x56 | u8 | shiftProgress | |
| 0x57 | u8 | remoteMask | bit (startSlot - 1) for each other driving player |
| 0x58 | i32 | ghostTime | ms, when the car became see-through |

The first 0x57 bytes are `CarStateData`, the same as in the network message 1/0 ([network.md](network.md)). The struct is packed.
Between two samples the game runs the physics and blends towards the next sample; a replay is therefore only as exact as the physics of the port.

Quirk: playback blends the handbrake from the *brake* values of the samples.

## Car state (`CarSnapshot`, include/unk_46bb90.h)

Purpose: setup and damage of a car between stages. 0x8c bytes, then three buffers.

| Offset | Type | Name | Meaning |
|---|---|---|---|
| 0x00 | u8[5] | setup | tyres, gearing, suspension, brake balance, steering; 0..4, normal 2 |
| 0x05 | u8[3] | unk5 | padding, rubbish |
| 0x08 | float[3] | damage | body, engine and drive shaft |
| 0x14 | float[4] | wheelDamage | |
| 0x24 | float[4] | steerDamage | |
| 0x34 | float[4] | brakeDamage | |
| 0x44 | float | gearboxDamage | |
| 0x48 | u8[0x1c] | unk48 | not used |
| 0x64 | u8[4] | lamps | |
| 0x68 | u8, u8 | trunkLoose, hoodLoose | |
| 0x6a | u8[3], u8[3], u8[2], u8[2] | lightsA, lightsB, lights2A, lights2B | broken lights |
| 0x74 | i32[3] | size | number of **floats** in each buffer (the comment in our header says bytes; every use multiplies by 4) |
| 0x80 | u32[3] | buffer | pointers of the running program; ignore them, write 0 |
| 0x8c | float[size[0] + size[1] + size[2]] | | the dents of the body, hood and trunk meshes |

The buffer sizes depend on the car's model file. The program does not compare them with the model; a port must.
