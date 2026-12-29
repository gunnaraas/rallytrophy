/* Car setup (0x465e90-0x46669f, stub 0x466670). Map: analysis/range-4649f0.md section 3.
 * Include after race.h, rallytrophy.h and drivetrain.h (Drivetrain). */
#ifndef CAR_SETUP_H
#define CAR_SETUP_H

#include <string.h>
#include "car_sounds.h"

struct TyreF2 {
    TyreF2& operator=(const Vec2& o)
    {
        v[0] = o.x;
        v[1] = o.y;
        return *this;
    }
    TyreF2& operator*=(const TyreF2& scale)
    {
        v[0] *= scale.v[0];
        v[1] *= scale.v[1];
        return *this;
    }
    float v[2];
};
struct TyreF3 {
    TyreF3& operator=(const Vec3& o)
    {
        v[0] = o.x;
        v[1] = o.y;
        v[2] = o.z;
        return *this;
    }
    TyreF3& operator*=(const TyreF3& scale)
    {
        v[0] *= scale.v[0];
        v[1] *= scale.v[1];
        v[2] *= scale.v[2];
        return *this;
    }
    float v[3];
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
#ifdef RT_LAYOUT_CHECKS
typedef char TyreSurface_size_check[sizeof(TyreSurface) == 0x40 ? 1 : -1];
#endif

#endif
