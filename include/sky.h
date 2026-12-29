/* Sky (0x4758b0-0x47648f): the sun picture and the lens flare of a Stage (Stage+0x6ac, 0xf70 bytes, not polymorphic).
 * Map: analysis/range-4741a0.md. Include after rallytrophy.h, race.h and car_particles.h. */
#ifndef SKY_H
#define SKY_H

// A projected point (x, y, z, w) with an (empty) destructor, which gives its users an EH state.
class Vec4 {
public:
    Vec4() {}
    ~Vec4() {}
    float x, y, z, w;
};

// The texture loader behind Stage+0xd4 (another module).
class TextureCacheState; // include/texture_cache.h

// One ring of the lens flare: a Sprite plus five parameters from the flare file (data/global/flares, RingNNSizeSharpness and
// RingNNScaleLocRot): size, exponent on the cosine of the angle between the view and the sun, growth with 1 - that cosine, place on
// the line through the middle of the screen (0) and the sun (1), rotation gain. See Sky::Update.
class FlareRing : public Sprite {
public:
    enum { Size, Sharpness, Scale, Location, Rotation };
    // fakematch: 2026-12-28: the accessor is ours; Update is exact without it. In AddRing a store through its address makes the compiler read ringCount again,
    // as the original does; `layer.params[Size] = size` and so on, or a Vec2 and a Vec3, give 213 bytes instead of 219.
    float& Param(int i) { return params[i]; }
    float params[5];                   // 0xd4
};

class Sky {
public:
    Sky();                             // 0x4758f0
    ~Sky();                            // 0x475a10
    void SetGlow(const char* path, TextureCacheState* loader, float glowSize); // 0x475a70
    void AddRing(const char* path, TextureCacheState* loader, float size, float sharpness, float scale, float location, float rotation); // 0x475b20
    void Render(RenderDevice* device, Camera* camera); // 0x475c00
    void Update(RenderDevice* device, Camera* camera, DrawContext* world, float dt); // 0x475eb0

    FlareRing rings[16];               // 0x000
    int ringCount;                     // 0xe80
    int hasGlow;                       // 0xe84
    Sprite glow;                       // 0xe88
    float glowSize;                    // 0xf5c
    Vec3 direction;                    // 0xf60: from the camera to the sun (InitEnvironment stores Stage::sunPosition)
    float visibility;                  // 0xf6c: 0..1, how much of the sun is seen
};

#endif
