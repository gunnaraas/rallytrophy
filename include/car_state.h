/* Replay and network state glue of the Car (0x4654f0-0x465e5f, stub 0x465e60).
 * Map: analysis/range-4649f0.md section 2. Include after race.h and rallytrophy.h.
 * The Car members SetReplayMode 0x4654f0, LoadReplay 0x465530, SaveReplay 0x465550, GetState, SetState 0x4658a0, GetState2 and
 * SetState2 0x465d80 are declared in car.h. */
#ifndef CAR_STATE_H
#define CAR_STATE_H

#pragma pack(push, 1)
// One network/replay sample of a car (0x57 bytes, unaligned dwords inside). Layout from the stores of
// Car::GetState; PlayerSample (race.h) is the same packet seen from the player side.
struct CarStateData {
    int time;                          // 0x00: written by the caller
    BYTE throttle;                     // 0x04: Car::throttle * 255
    BYTE brake;                        // 0x05: Car::brake * 255
    BYTE handbrake;                    // 0x06: Car::handbrake * 255
    BYTE clutch;                       // 0x07: Car::drivetrain.clutch * 255
    BYTE steer;                        // 0x08: Car::steerAnalog * 127 + 128
    BYTE gear;                         // 0x09: Car::drivetrain.gear
    unsigned short rpm;                // 0x0a: Car::drivetrain.engineSpeed
    short steerRate;                   // 0x0c: (mean of the newest 4 entries of steerHist - mean of the oldest 4) * 16383
    Quat rotation;                     // 0x0e: CarBody::orientation
    Vec3 position;                     // 0x1e: CarBody::position
    Vec3 linMom;                       // 0x2a: CarBody::linMom
    Vec3 angMom;                       // 0x36: CarBody::angMom
    BYTE compression[4];               // 0x42: (Wheel::suspensionTop.y - Wheel::position.y) / CarSpring::suspMax * 255
    short spin[4];                     // 0x46: Wheel::spin * 255
    // The speed of the spring, not its load.
    short springVelocity[4];           // 0x4e: CarSpring::vel * 255
    BYTE shiftProgress;                // 0x56: Car::armLevel * 255 while Car::shifting, else 0; SetState puts it into Car::shiftProgress
};
// The wear packet (0x14 bytes).
struct CarWearData {
    int time;                          // 0x00
    BYTE brakeDamage[4];               // 0x04: Wheel::brakeDamage * 255
    BYTE wheelDamage[4];               // 0x08: Car::wheelDamage * 255
    BYTE steerDamage[4];               // 0x0c: Wheel::steerDamage * 255
    BYTE damage[4];                    // 0x10: engine, body, driveshaft and gearbox damage * 255
};
#pragma pack(pop)

#endif
