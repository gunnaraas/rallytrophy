/* Sky (0x4758b0-0x47648f): the cloud/sky layers of a Stage (Stage+0x6ac, 0xf70 bytes, not polymorphic).
 * Map: analysis/range-4741a0.md. Include after rallytrophy.h, race.h and car_particles.h. */
// Formerly include/unk_4758b0.h.
#ifndef SKY_H
#define SKY_H

// A projected point (x, y, z, w) with an (empty) destructor, which gives its users an EH state.
class Vec4 {
public:
    Vec4() {}
    ~Vec4() {}
    float x, y, z, w;
};

// 2026-12-24 (iteration 341): SkyDevice was the RenderDevice (include/rallytrophy.h). Previous lines: commit 14e29c31.

// The texture loader behind Stage+0xd4 (another module): include/texture_loader.h (unified with snow_fall.h, iteration 175).
class TextureCacheState; // include/texture_cache.h (2026-12-24, iteration 341: the alias TextureLoader and its header texture_loader.h are retired)

// 2026-12-15 (iteration 224): operator*(float, const Vec3&) 0x420430 is declared once, in include/vec3.h. Old line:
#if 0
Vec3 operator*(float k, const Vec3& v); // 0x420430 (cdecl, hidden return pointer)
#endif

// The world object the sky traces against (another module).
// 2026-12-24 (iteration 341): SkyWorld was the DrawContext, and TraceRay was declared twice. Previous lines: commit 14e29c31.
#include "trace_ray.h"

// The five layer parameters from the stage ini (sprite scale, alpha exponent, view offset gain, screen parallax,
// rotation gain), indexable like the material colours (SpriteColor): AddLayer's stores through operator float*
// keep their source order and the layerCount reload after them.
struct SkyParams {
    enum { Scale, AlphaExponent, OffsetGain, Parallax, RotationGain };
    operator float*() { return v; }
    float v[5];
};

// One cloud layer: a Material plus its parameters.
class SkyLayer : public Sprite {
public:
    SkyParams params;                  // 0xd4
};

class Sky {
public:
    Sky();                             // 0x4758f0
    ~Sky();                            // 0x475a10
    void SetBase(const char* path, TextureCacheState* loader, float scale); // 0x475a70
    void AddLayer(const char* path, TextureCacheState* loader, float p0, float p1, float p2, float p3, float p4); // 0x475b20
    void Render(RenderDevice* device, Camera* camera); // 0x475c00
    void Update(RenderDevice* device, Camera* camera, DrawContext* world, float dt); // 0x475eb0

    SkyLayer layers[16];               // 0x000
    int layerCount;                    // 0xe80
    int hasBase;                       // 0xe84
    Sprite base;                       // 0xe88
    float scale;                       // 0xf5c
    Vec3 direction;                    // 0xf60: set by the stage loader
    float visibility;                  // 0xf6c
};

#endif
