/* Replay and network state glue of the Car (0x4654f0-0x465e5f, stub 0x465e60).
 * Map: analysis/range-4649f0.md section 2. Include after race.h and rallytrophy.h.
 * The Car members of this module (FUN_004654f0 SetReplayMode, FUN_00465530 LoadReplay, FUN_00465550 SaveReplay,
 * GetState, FUN_004658a0 SetState, GetState2, FUN_00465d80 SetState2) are declared in race.h; the fields are
 * read through CarStateView, a raw view of the Car (Car itself is not restructured). */
// Formerly include/unk_4654f0.h.
#ifndef CAR_STATE_H
#define CAR_STATE_H

#pragma pack(push, 1)
// One network/replay sample of a car (0x57 bytes, unaligned dwords inside). Layout from the stores of
// Car::GetState; PlayerSample (race.h) is the same packet seen from the player side.
struct CarStateData {
    int time;                          // 0x00: written by the caller
    BYTE throttle;                     // 0x04: Car+0x1338 * 255
    BYTE brake;                        // 0x05: Car+0x133c * 255
    // 2026-12-24 (iteration 342): 0x06 is the hand brake and 0x07 the clutch (Car+0xf80 = Drivetrain::clutch); the two names were swapped.
    BYTE handbrake;                    // 0x06: Car+0x1340 * 255
    BYTE clutch;                       // 0x07: Car+0xf80 * 255
    BYTE steer;                        // 0x08: Car+0x134c * 127 + 128
    BYTE gear;                         // 0x09: Car+0xf8c
    unsigned short rpm;                // 0x0a: Car+0xf88
    short steerRate;                   // 0x0c: change of the 8-entry steering ring
    // 2026-12-24 (iteration 341): was int body[13]
    Quat rotation;                     // 0x0e: CarBody +0x14c
    Vec3 position;                     // 0x1e: +0x14
    Vec3 linMom;                       // 0x2a: +0x19c
    Vec3 angMom;                       // 0x36: +0x1a8
    BYTE compression[4];               // 0x42: wheel travel * 255
    short spin[4];                     // 0x46: wheel +0x284 * 255
    // 2026-12-24 (iteration 348): was load; it is the speed of the spring.
    short springVelocity[4];           // 0x4e: Spring::vel (Car+0xd10 + n*0x34) * 255
    BYTE shiftProgress;                // 0x56: Car+0x209c * 255 when Car+0x20a4
};
// The wear packet (0x14 bytes).
struct CarWearData {
    int time;                          // 0x00
    BYTE brakeDamage[4];               // 0x04: Car+0x2c8 + n*0x330
    BYTE wheelDamage[4];               // 0x08: Car+0x1c73c + n*4
    BYTE steerDamage[4];               // 0x0c: Car+0x2cc + n*0x330
    BYTE damage[4];                    // 0x10: Car+0x1c750, 0x1c74c, 0x1c754, 0x1c758
};
#pragma pack(pop)

// The replay/ghost recorder embedded in the Car at +0x1bed0 (methods are in the 0x4013xx range).
// 2026-12-24 (iteration 336): ReplayRecorder was the RecPool (Car::recorder, include/unk_401000.h). Previous lines: commit f36ec135.

// The part of the car body (Car+0x24) the state packet copies.
// 2026-12-24 (iteration 336): StateBody was the CarBody (include/unk_41b9e0.h). Previous lines: commit f36ec135.

// A wheel (Car+0x28 + n*0x330) as the state code sees it (the Wheel class is in wheel.h).
// 2026-12-24 (iteration 343): StateWheel was the Wheel. Previous lines: commit 8124cf5a.

// 2026-12-15 (iteration 233): StateQuery is TriCollector (include/unk_418570.h; FUN_00419770 is TriCollector::Contact). Old text:
#if 0
// Terrain query object at Car+0x1464.
class StateQuery {
public:
    int FUN_00419770(float height, float* pos, float* normal, float* depth, float* point, int* surface); // 0x419770
};
#endif

// The terrain surface arrays of the stage (Car+0x14fc).
// 2026-12-24 (iteration 343): StateStage was the Stage (scene.dynamics, forceRange, roughness). Previous lines: commit 8124cf5a.

// One suspension record (Car+0xd00 + n*0x34).
// 2026-12-24 (iteration 343): StateSpring was the car's suspension record. Previous lines: commit 8124cf5a.

// The Car as the state code sees it (view; the real class is Car in race.h).
// 2026-12-15 (iteration 202): the packet fields are crossed: packet clutch is Car+0x1340 (handbrake pedal), packet handbrake is Car+0xf80 (Drivetrain::clutch, Car+0xdb8+0x1c8).
// 2026-12-24 (iteration 343): CarStateView was the Car. Previous lines: commit 8124cf5a.

// The Car as the replay glue sees it.
// 2026-12-24 (iteration 343): CarReplayView is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.

#endif
