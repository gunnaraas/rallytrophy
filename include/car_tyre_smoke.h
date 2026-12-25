/* Car wheel/slide emitter CarEmitterB (0x479170-0x47b48f): the tyre smoke and
 * dust effect embedded in a Car at +0x222c (vtable 0x4e2204, 0x12c bytes: no
 * members beyond Effect). Map: analysis/range-478870.md section 2.3.
 * Include after rallytrophy.h, race.h and car_particles.h. */
// Formerly include/unk_479170.h.
#ifndef CAR_TYRE_SMOKE_H
#define CAR_TYRE_SMOKE_H

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// A float compared as an integer (the original orders non-negative floats by their bit patterns).
inline bool FloatBelow(const float& a, const float& b)
{
    return *(const int*)&a < *(const int*)&b;
}

// 2026-12-24 (iteration 348): was CarEmitterB.
class TyreSmoke : public Effect {
public:
    TyreSmoke();                     // 0x479170 (scalar deleting dtor 0x479220)
    ~TyreSmoke();                    // 0x479240
    void Update(float dt);             // 0x479250
#if 0 // 2026-12-20 (iteration 280): the fourth argument is the wheel (Car::EmitEffects passes the Car's wheel; read as the Wheel). Old line:
    float Spawn(int type, float scale, float age, Car* car, CarBody* body); // 0x479490
#endif
    float Spawn(int type, float scale, float age, Wheel* wheel, CarBody* body); // 0x479490
    virtual void Render(RenderDevice* device, Camera* camera); // 0x479530
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // slot 6 (0x477080, folded)

    // The five spawn cores; each returns the emission ratio (0..1) it computed.
    float SpawnCore1(float scale, float age); // 0x4799f0
    float SpawnCore2(float scale, float age); // 0x479f60
    float SpawnCore3(float scale, float age); // 0x47a4c0
    float SpawnCore4(float scale, float age); // 0x47aa00
    float SpawnCore5(float scale, float age); // 0x47af50
};

#endif
