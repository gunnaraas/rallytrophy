/* Car render transforms, lighting, shadow hook, surface mix and gauges (0x469630-0x46a89f).
 * Map: analysis/range-4666a0.md section 5. Include after race.h, rallytrophy.h and drivetrain.h.
 */
#ifndef CAR_RENDER_H
#define CAR_RENDER_H

// The ParallelShadow object at Car+0x20ec (vtable slot 5 renders it).
#include "parallel_shadow.h"

// The ReflectionUpdater of the reflection coordinates works on the chunk list Car::meshes at Car+0x20f0 (both are a vector of pointers).
// The camera is the view that RaceMode::UpdateCarLighting and UpdateCarLightingExcept pass down through Car::UpdateLighting.
#include "reflection_updater.h"

#include "raw_vec3.h"
struct RawVec4 {
    RawVec4() {}
    RawVec4(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
    float x, y, z, w;
};

#include "mesh_set.h"

class Car;

void RotateQuad(float* out, float base, float fraction, float a, float b, float c); // 0x46a790

// ---- particle emission / tyre tracks (0x469a20, 0x46a000) ----
// Include after rallytrophy.h, race.h, car_particles.h and the emitter headers wheel_spray.h, exhaust_smoke.h,
// car_tyre_smoke.h, car_debris.h, skid_marks.h, drivetrain.h.

#ifdef RT_LAYOUT_CHECKS
typedef char SZ_WheelSpray[sizeof(WheelSpray) == 0x12c ? 1 : -1];
typedef char SZ_CarEmitterB[sizeof(TyreSmoke) == 0x12c ? 1 : -1];
typedef char SZ_CarParticles[sizeof(CarParticles) == 0x130 ? 1 : -1];
typedef char SZ_CarEmitterC[sizeof(CarSparks) == 0x160 ? 1 : -1];
typedef char SZ_SkidMarks[sizeof(SkidMarks) == 0x6558 ? 1 : -1];
#endif

#endif
