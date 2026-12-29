/* CarSnapshot (0x46bb90-0x46c28f): the 0x8c-byte car state saved/restored by Car::SaveSnapshot /
 * Car::RestoreSnapshot (3 slots at Car+0x1c75c). Map: analysis/range-46a8a0.md section 3.
 * Include after rallytrophy.h and race.h.
 */
#ifndef CAR_SNAPSHOT_H
#define CAR_SNAPSHOT_H
#include "mesh_list.h"

struct CarSnapshot {
    CarSnapshot();                     // 0x46bb90
    ~CarSnapshot();                    // 0x46bbb0
    void Clear();                      // 0x46bbc0
    BYTE setup[5];                     // 0x00: Car::setup, the five presets (default 2)
    BYTE unk5[3];
    float damage[3];                   // 0x08: body, engine and driveshaft damage
    float wheelDamage[4];              // 0x14: Car::wheelDamage
    float steerDamage[4];              // 0x24: Wheel::steerDamage
    float brakeDamage[4];              // 0x34: Wheel::brakeDamage
    float gearboxDamage;               // 0x44: Car::damageGearbox
    BYTE unk48[0x64 - 0x48];
    BYTE windowBroken[4];              // 0x64: CarWindow::broken of the front, back, left and right window
    BYTE trunkLoose;                   // 0x68
    BYTE hoodLoose;                    // 0x69
    BYTE frontLeftBroken[3];           // 0x6a
    BYTE frontRightBroken[3];          // 0x6d
    BYTE brakeBroken[2];               // 0x70
    BYTE reverseBroken[2];             // 0x72
    int floatCount[3];                 // 0x74: number of floats in each of the three deformation buffers
    float* buffer[3];                  // 0x80
    float BrakeDamage(int i) const { return brakeDamage[i]; }
    float SteerDamage(int i) const { return steerDamage[i]; }
};

#endif
