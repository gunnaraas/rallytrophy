/* SnowFall weather effect (0x474c50-0x4758af, vtable 0x4e2038, 0x202c bytes),
 * owned by the Stage at +0x6b0. Map: analysis/range-4741a0.md section 2.2.
 * Include after rallytrophy.h, race.h and car_particles.h. */
// Formerly include/unk_474c50.h.
#ifndef SNOW_FALL_H
#define SNOW_FALL_H

// The texture loader the Stage hands to weather effects: include/texture_loader.h (unified with sky.h, iteration 175).
class TextureCacheState; // include/texture_cache.h (2026-12-24, iteration 341: the alias TextureLoader and its header texture_loader.h are retired)

// A renderable batch of quads (0x38 bytes; ctor 0x4baf40, dtor 0x4baf90).
// 2026-12-24 (iteration 336): Mesh was the DynamicMesh (include/dynamic_mesh.h). Previous lines: commit f36ec135.
#include "mesh_chunk.h"

// Abstract base of the Stage's weather effects (vtable 0x4e2000: slot 0 the scalar deleting
// destructor 0x4732b0, slot 1 _purecall). The rain class lives in the previous file.
class WeatherEffect {
public:
    virtual ~WeatherEffect() {}
    virtual void Update(RenderDevice* device, Camera* camera, int a, int b, float dt) = 0;
    Sprite* material;                  // 0x04 (2026-12-24, iteration 340: of both effects, Stage::WeatherMaterial reads it here)
};

// One snowflake (0x20 bytes). Positions are 16-bit fixed point in the weather box.
struct SnowFlake {
    int x;                             // 0x00: 0..65535
    int y;                             // 0x04
    int z;                             // 0x08
    float fall;                        // 0x0c: fall speed
    float u;                           // 0x10: texture offset, 0 or 0.5
    float v;                           // 0x14
    int phase;                         // 0x18: sway phase, 16.16 index into the sway tables
    int speed;                         // 0x1c: phase change per second
};

// A 4x4 world matrix: the identity (the translation m[12..14] is assigned by the user) (inline ctor, empty dtor: gives the EH frame a state).
// 2026-12-24 (iteration 336): WorldMatrix (no user left) is retired. Previous lines: commit f36ec135.

class SnowFall : public WeatherEffect {
public:
    SnowFall(TextureCacheState* loader, int count); // 0x474c50 (scalar deleting dtor 0x474f90)
    virtual ~SnowFall();               // 0x474fb0
    virtual void Update(RenderDevice* device, Camera* camera, int a, int b, float dt); // 0x4751b0
    void InitParticles();              // 0x475030

    int drawCount;                     // 0x08: flakes processed per update (equal to count)
    int count;                         // 0x0c
    MeshChunk* mesh;                        // 0x10
    float threshold;                   // 0x14: minimum view depth of a drawn flake (1.0)
    Vec3 box;                          // 0x18: size of the weather box (its empty dtor gives the EH frame state 1)
    SnowFlake* flakes;                 // 0x24
    float size;                        // 0x28: half-size factor of a flake quad (0.05)
    int sway[2][1024];                 // 0x2c: x and z sway tables (65535 * 0.2 / box * cos/sin)
};

#endif
