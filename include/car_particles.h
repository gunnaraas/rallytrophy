/* Car particle emitter (0x47c460-0x47ef4f): wheel dust, smoke, gravel and
 * spark effects owned by a Car (embedded at Car+0x2358). Map:
 * analysis/range-47c460.md. Include after rallytrophy.h and race.h. */
// Formerly include/unk_47c460.h.
#ifndef CAR_PARTICLES_H
#define CAR_PARTICLES_H

class Camera;
class Wheel;                           // 2026-12-20 (iteration 280): include/unk_46c2c0.h (the Spawn functions' wheel)

// One live particle (0x44 bytes), threaded through `next` either in an
// emitter's live list or in the ParticlePool free list.
struct Particle {
    Particle() {}                      // empty ctor/dtor: arrays go through the EH vector iterators (0x490ad0/0x402c90)
    ~Particle() {}
    // 2026-12-25 (iteration 355): cleared when a particle is made, never read.
    int unk0;                          // 0x00
    int frame;                         // 0x04: sprite frame (low nibble = column, >> 4 = row)
    float age;                         // 0x08
    float lifetime;                    // 0x0c: the particle dies when age >= lifetime
    Vec3 position;                     // 0x10
    Vec3 velocity;                     // 0x1c
    float rotation;                    // 0x28: index 0..1023 into the sin/cos table
    float spin;                        // 0x2c: rotation change per second
    float size;                        // 0x30
    // 2026-12-24 (iteration 342): one member, two uses: added to velocity.y in src/unk_47c460.cpp and src/unk_47b4c0.cpp, growth of size per second in src/unk_477370.cpp, src/unk_478020.cpp and src/unk_479170.cpp (smoke).
    float gravity;                     // 0x34: added to velocity.y per second (TyreSmoke: size growth per second)
    DWORD color;                       // 0x38: ARGB copied from the emitter
    float alphaScale;                  // 0x3c: factor on the fade alpha (TyreSmoke, CarSparks)
    Particle* next;                    // 0x40
};

// The free list of particles (global at 0x56ae90, ctor 0x478870, dtor 0x4788c0).
class ParticlePool {
public:
    ParticlePool();                    // 0x478870
    ~ParticlePool();                   // 0x4788c0
    void Grow();                       // 0x478960: allocate 4096 more particles
    void ThreadBlock(Particle* block); // 0x478b80: link a new block onto the free list
    Particle* head;                    // 0x00
    std::vector<Particle*> blocks;     // 0x04 (allocator byte), first 0x08, last 0x0c, end 0x10
};
extern ParticlePool g_particlePool;  // 0x56ae90

// 2026-12-24 (iteration 343): EffectVertex was the SceneVertex (include/scene_object.h). Previous lines: commit 8124cf5a.
#include "scene_object.h"

// 2026-12-15 (iteration 236): this Camera was a field view of the camera class (include/view_object.h, included by unk_481390.h):
// position = SceneNode::position, right / up / forward = Right() / Up() / Forward() (SceneNode::world rows), eyePosition =
// world.translation(), boxMin / boxMax / radius = boundsA.a / b / d, nearBits / farBits = nearPlane / farPlane (float; the integer
// compares read their bits), hasLens = hasPrevious, lensPos = previousPosition, lensRot / lensW = previous.m, lensScale = frameTime.

// 2026-12-20 (iteration 280): ParticleWheel and ParticleCar are the Wheel (include/unk_46c2c0.h: position 0x14, tireRadius 0x264, slipA / slipB
// 0x288 / 0x28c, side 0x2a8 = the wheel's index on the car, Car::Car sets wheel[i].side = i; the spawners test index 1 / 2), ParticleBody is
// the CarBody (include/unk_41b9e0.h: position 0x14, local 0x20, vel 0x1cc, PointVel 0x4204f0); Car::EmitEffects passes the Car's wheel and
// body.

// 2026-12-15 (iteration 237): Effect, Wheel, SkidMarks, CarRain and ParallelShadow derive SceneNode; EffectBase (the stand-in for SceneNode,
// ctor 0x4b2830 / dtor 0x4b29c0) is left only under WindowRain and CityLight and moved to include/effect_base.h.

// Base of the particle effects (vtable 0x4e2124, size 0x12c, ctor 0x478e80, dtor 0x478f00).
// 2026-12-15 (iteration 237): the base is SceneNode (EffectBase's ctor 0x4b2830 / dtor 0x4b29c0 are SceneNode's): unk8 is SceneNode::id,
// boxMin / boxMax are boundsA.a / .b (the particles' box), unkb8 / unkc4 are boundsA.c / .d (centre, radius), flags 0xcc is boundsA.flags.
class Effect : public SceneNode {
public:
    Effect();                          // 0x478e80
    virtual ~Effect();                 // 0x478f00 (scalar deleting dtor 0x478ee0)
    virtual void Clear();              // 0x4790e0 (slot 9): return the live particles to the pool
    void InitTables();                 // 0x478f50: fill the shared sin/cos and sprite uv tables once
    void* texture;                     // 0x124
    Particle* particles;               // 0x128: live list
};

// The emitter embedded in a Car (vtable 0x4e237c, 0x130 bytes).
class CarParticles : public Effect {
public:
    CarParticles();                    // 0x47c460
    ~CarParticles();                   // 0x47c4e0 (scalar deleting dtor 0x47c4c0)
    void SetColor(const Vec3* rgb);    // 0x47c4f0
    void Update(float dt);             // 0x47c5a0
    void Spawn(int type, float a, float b, Wheel* wheel, CarBody* body); // 0x47c790
    virtual void Render(RenderDevice* device, Camera* camera); // 0x47c8a0
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // slot 6 (0x477080, folded)

    Particle* SpawnCoreA(float rate);  // 0x47cd60
    Particle* SpawnCoreB(float rate);  // 0x47d500
    Particle* SpawnCoreC(float rate);  // 0x47dc10
    Particle* SpawnCoreD(float rate);  // 0x47e240
    Particle* SpawnCoreE(float rate);  // 0x47e8f0
    void Kind0(float scale, float age); // 0x47d240
    void Kind1(float scale, float age); // 0x47d2f0
    void Kind2(float scale, float age); // 0x47d3a0
    void Kind3(float scale, float age); // 0x47d450
    void Kind6(float scale, float age); // 0x47d970
    void Kind7(float scale, float age); // 0x47da50
    void Kind8(float scale, float age); // 0x47db30
    void Kind9(float scale, float age); // 0x47e190
    void Kind10(float scale, float age); // 0x47e820
    void Kind11(float scale, float age); // 0x47ee80

    Color color;                       // 0x12c: particle ARGB (empty dtor: gives the ctor a second EH state)
};

#endif
