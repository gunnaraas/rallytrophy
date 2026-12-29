/* Rain weather effect (0x472c90-0x47419f, vtable 0x4e1ff8, 0x7c bytes), owned by the Stage
 * (Stage::InitEnvironment creates it for weather 1). Map: analysis/range-46fdf0.md section 3.
 * Include after rallytrophy.h, race.h, car_particles.h and snow_fall.h. */
#ifndef RAIN_EFFECT_H
#define RAIN_EFFECT_H

#include <vector>
#include "tri_collector.h"

// One rain splash on the ground (0x34 bytes; ctor 0x490ad0 is empty).
struct RainSplash {
    RainSplash() {}                    // empty ctor/dtor: the array goes through the EH vector iterators
    ~RainSplash() {}
    int delay;                         // 0x00: ms until the next respawn; the low byte doubles as the alpha
    Vec3 pos;                          // 0x04
    Vec3 axisA;                        // 0x10: normal x tangent
    Vec3 axisB;                        // 0x1c: unit tangent
    Vec3 normal;                       // 0x28
};

class RainEffect : public WeatherEffect {
public:
    RainEffect(TextureCacheState* loader, int drops, int splashes); // 0x472d00
    virtual ~RainEffect();             // 0x4732f0 (scalar deleting dtor 0x4732d0)
    virtual void Update(RenderDevice* device, Camera* camera, int a, int b, float dt); // 0x473470
    void InitDrops();                  // 0x4733d0

    MeshChunk* dropMesh;                    // 0x08
    MeshChunk* splashMesh;                  // 0x0c
    int dropCount;                     // 0x10
    int dropDrawCount;                 // 0x14: drops processed per update
    int splashCount;                   // 0x18
    int splashDrawCount;               // 0x1c: splashes processed per update
    int* drops;                        // 0x20: 3 ints (16-bit fixed point x, y, z) per drop
    RainSplash* splashes;              // 0x24
    float threshold;                   // 0x28: minimum view depth of a drawn drop (1.0)
    Vec3 velocity;                     // 0x2c: rain velocity (0, 30, 0)
    float boxSize;                     // 0x38: edge of the weather box (40.0)
    float streakWidth;                 // 0x3c: width of a drop streak (0.03)
    float splashSizeOld;               // 0x40: splash half-size at age 255 (0.025)
    float splashSizeNew;               // 0x44: splash half-size at age 0 (0.085)
    TriCollector query;                  // 0x48
};

#endif
