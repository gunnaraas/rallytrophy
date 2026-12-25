/* WindowRain (0x4766d0-0x47736f): rain drops on the windscreen, one per
 * viewport owner (owner+0x2004), 0x240 bytes, vtable 0x4e206c. Map:
 * analysis/range-4741a0.md section 2.6. Include after rallytrophy.h,
 * race.h, car_particles.h and tex_scroller.h. */
// Formerly include/unk_4766d0.h.
#ifndef WINDOW_RAIN_H
#define WINDOW_RAIN_H
#include "scene_object.h"
#include "model_object.h"
#include "model_triangle_cache.h"

// A vertex of the window mesh as Init records it (0x2c bytes, new[] with the empty ctor/dtor
// folded to 0x490ad0/0x402c90).
struct RainSpot {
    RainSpot() {}
    ~RainSpot() {}
    float angleA;                      // 0x00: azimuth of the vertex seen from view 0 (100.0 = out of range)
    float angleB;                      // 0x04: same for view 1
    Vec3 world;                        // 0x08: the window mesh vertex
    Vec3 right;                        // 0x14: (1, 0, 0), scaled by the drop size in Render
    Vec3 up;                           // 0x20: (0, 1, 0)
};

// One rain drop (8 bytes, a raw new[] array): its age (0..1) and the window vertex it runs from.
struct RainDrop {
    float age;                         // 0x00
    RainSpot* spot;                    // 0x04
};

// The first 44 bytes of a mesh data block: box and bookkeeping, copied as one block.

// The window mesh's data block (returned by Sprite-like object method 0x4a6800).

// The object that owns the window mesh (a Stage scene object).

// A Stage scene object: only what WindowRain::Init reads.
// 2026-12-24 (iteration 336): SceneObject and WindowSource were the ModelObject and its MeshList, WindowMeshData the MeshNode; WindowRain derives from SceneNode. Previous lines: commit f36ec135.

// The Stage's scene object list.
struct RainScene {
    BYTE unk0[0x48];
    std::vector<ModelObject*> objects; // 0x48 (first at 0x4c, last at 0x50)
};

class WindowRain : public SceneNode {
public:
    WindowRain(int dropCount);         // 0x4766d0 (scalar deleting dtor 0x476a70)
    ~WindowRain();                     // 0x476a90
    void AddView(int unused, const Vec3* position, float a, float b, float c, float d); // 0x476b70
    void Init(RainScene* scene);       // 0x476be0
    void Update(float dt, float xMin, float xMax, float yMin, float yMax); // 0x476fa0
    virtual void Draw(class RenderDevice* device, class Camera* camera, class DrawQueue* queue) { Render(device, camera); } // 0x477080 (in the class, 2026-12-24, iteration 343: folded with the other Draw bodies of this kind)
    virtual void Render(RenderDevice* device, Camera* camera); // 0x4770a0

    Sprite sprite;                     // 0x124
    int viewCount;                     // 0x1f8: 0..2 split-screen views
    Vec3 viewPos[2];                   // 0x1fc
    Vec2 viewRange[2];                 // 0x214
    Vec2 viewSize;                     // 0x224: half sizes of the view (its empty dtor gives the ctor/dtor an unwind entry)
    MeshChunk* mesh;                 // 0x22c
    int dropCount;                     // 0x230
    int spotCount;                     // 0x234: vertices of the window mesh
    RainDrop* drops;                   // 0x238
    RainSpot* spots;                   // 0x23c
};

#endif
