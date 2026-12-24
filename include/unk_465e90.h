/* Car setup (0x465e90-0x46669f, stub 0x466670). Map: analysis/range-4649f0.md section 3.
 * Include after unk_481390.h, rallytrophy.h and unk_46a8a0.h (Drivetrain). The Car members of
 * this module are written against CarSetupView, a raw view of the Car fields they touch (Car
 * itself is not restructured). */
#ifndef UNK_465E90_H
#define UNK_465E90_H

#include "nullstr.h"
#include <string.h>
#include "unk_4666a0.h"

struct TyreF2 {
    TyreF2& operator=(const ConfigVector2& o)
    {
        v[0] = o.values[0];
        v[1] = o.values[1];
        return *this;
    }
    union {
        float v[2];
        int i[2];
    };
};
struct TyreF3 {
    TyreF3& operator=(const ConfigVector3& o)
    {
        v[0] = o.values[0];
        v[1] = o.values[1];
        v[2] = o.values[2];
        return *this;
    }
    union {
        float v[3];
        int i[3];
    };
};

// Tyre force constants of one surface (0x40 bytes). The 30 records at Car+0x1680 are the
// Dyn<NN>... values of tire<set>dynamics.ini, each multiplied by the tyre set's scale record at
// Car+0x1500+set*0x40 (same layout).
struct TyreSurface {
    float rollingResistance;           // 0x00
    float inducedDrag;                 // 0x04
    float pneumaticTrail;              // 0x08
    float pneumaticOffset;             // 0x0c
    TyreF3 zStiffness;               // 0x10
    TyreF3 xStiffness;               // 0x1c
    TyreF2 cStiffness;               // 0x28
    TyreF2 zFriction;                // 0x30
    TyreF2 xFriction;                // 0x38
};
typedef char TyreSurface_size_check[sizeof(TyreSurface) == 0x40 ? 1 : -1];

// 2026-12-24 (iteration 340): the tyre and camera loaders use std::string (the stand-ins PathString, AsString and MissingText: commit 14e29c31).

// Per-wheel setup block of the Car (0x34 bytes; the four end where the drivetrain starts).
// 2026-12-24 (iteration 343): CarWheelSetup is retired (nothing uses it; it was a partial copy of the Wheel). Previous lines: commit 8124cf5a.

// The Car fields of the setup module.
// 2026-12-24 (iteration 343): CarSetupView is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.

// 2026-12-15 (iteration 211): Car::SetGearingPreset, SetBalancePreset and SetSteeringPreset use Car members (setup[], drivetrain,
// brakeFrontShare, brakeBalance, lockLeft/lockRight, tireTurnAngleIn/Out). CarSetupView stays (it is also used by unk_45e480.cpp) for
// LoadTyreDynamics and SetSuspensionPreset: Car+0x1500/0x1680 are RawMatrix[] where the view has TyreSurface records (0x40 bytes), the rate
// at spring[n]+0x18 (Car+0xd00 + n*0x34) sits in the opaque CarSpring (EmptyBlock<0x34>), and springTable/damperTable (0x1138/0x11fc, 16
// floats) overlay frontRest[5]/rearRest[5] and what follows.
#endif
