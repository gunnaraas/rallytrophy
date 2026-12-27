/* Replay and network state glue of the Car (0x4654f0-0x465e5f, stub 0x465e60).
 * Map: analysis/range-4649f0.md section 2. Include after race.h and rallytrophy.h.
 * The Car members of this module (FUN_004654f0 SetReplayMode, FUN_00465530 LoadReplay, FUN_00465550 SaveReplay,
 * GetState, FUN_004658a0 SetState, GetState2, FUN_00465d80 SetState2) are declared in race.h. */
#ifndef CAR_STATE_H
#define CAR_STATE_H

#pragma pack(push, 1)
// One network/replay sample of a car (0x57 bytes, unaligned dwords inside). Layout from the stores of
// Car::GetState; PlayerSample (race.h) is the same packet seen from the player side.
struct CarStateData {
    int time;                          // 0x00: written by the caller
    BYTE throttle;                     // 0x04: Car+0x1338 * 255
    BYTE brake;                        // 0x05: Car+0x133c * 255
    // 0x07 is the clutch (Car+0xf80 = Drivetrain::clutch), 0x06 the hand brake.
    BYTE handbrake;                    // 0x06: Car+0x1340 * 255
    BYTE clutch;                       // 0x07: Car+0xf80 * 255
    BYTE steer;                        // 0x08: Car+0x134c * 127 + 128
    BYTE gear;                         // 0x09: Car+0xf8c
    unsigned short rpm;                // 0x0a: Car+0xf88
    short steerRate;                   // 0x0c: change of the 8-entry steering ring
    Quat rotation;                     // 0x0e: CarBody +0x14c
    Vec3 position;                     // 0x1e: +0x14
    Vec3 linMom;                       // 0x2a: +0x19c
    Vec3 angMom;                       // 0x36: +0x1a8
    BYTE compression[4];               // 0x42: wheel travel * 255
    short spin[4];                     // 0x46: wheel +0x284 * 255
    // The speed of the spring, not its load.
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

#endif
