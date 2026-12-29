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

// One lens flare sprite: a Material plus the five parameters from the stage ini (size, exponent on the sun's brightness, growth with the brightness,
// place on the line from the sun to the middle of the screen, rotation gain).
class SkyLayer : public Sprite {
public:
    enum { Scale, AlphaExponent, OffsetGain, Parallax, RotationGain };
    // fakematch: 2026-12-28: the setter is ours, for Sky::AddLayer; plain `layer.params[Scale] = p0` and so on give 213 bytes there instead of 219.
    void SetParam(int i, float value) { params[i] = value; }
    float params[5];                   // 0xd4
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
    Vec3 direction;                    // 0xf60: from the camera to the sun (InitEnvironment stores Stage::sunPosition)
    float visibility;                  // 0xf6c: 0..1, how much of the sun is seen
};

#endif
