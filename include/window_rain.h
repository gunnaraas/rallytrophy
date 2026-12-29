/* WindowRain (0x4766d0-0x47736f): rain drops on the windscreen, one per
 * Car (Car+0x2004), 0x240 bytes, vtable 0x4e206c. Map:
 * analysis/range-4741a0.md section 2.6. Include after rallytrophy.h,
 * race.h, car_particles.h and tex_scroller.h. */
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
    float angleA;                      // 0x00: angle of the vertex seen from the pivot of wiper 0 (100.0 = outside the wiped area)
    float angleB;                      // 0x04: the same for wiper 1
    Vec3 world;                        // 0x08: the window mesh vertex
    Vec3 right;                        // 0x14: (1, 0, 0), scaled by the drop size in Render
    Vec3 up;                           // 0x20: (0, 1, 0)
};

// One rain drop (8 bytes, a raw new[] array): its age (0..1) and the window vertex it runs from.
struct RainDrop {
    float age;                         // 0x00
    RainSpot* spot;                    // 0x04
};

// A view of the ModelFile that Init gets (rain_drop.bmf).
struct RainModelFile {
    BYTE unk0[0x48];
    std::vector<ModelObject*> objects; // 0x48 (first at 0x4c, last at 0x50)
};

class WindowRain : public SceneNode {
public:
    WindowRain(int dropCount);         // 0x4766d0 (scalar deleting dtor 0x476a70)
    ~WindowRain();                     // 0x476a90
    void AddWiper(int unused, const Vec3* pivot, float inner, float outer, float angle1, float angle2); // 0x476b70
    void Init(RainModelFile* scene);   // 0x476be0
    void Update(float dt, float minA, float maxA, float minB, float maxB); // 0x476fa0: the angle ranges the two wipers swept in this step
    virtual void Draw(class RenderDevice* device, class Camera* camera, class DrawQueue* queue) { Render(device, camera); } // 0x477080 (in the class: folded with the other Draw bodies of this kind)
    virtual void Render(RenderDevice* device, Camera* camera); // 0x4770a0

    Sprite sprite;                     // 0x124
    int wiperCount;                    // 0x1f8: number of wipers, 0..2
    Vec3 wiperPivot[2];                // 0x1fc: pivots of the wipers
    Vec2 wiperRange[2];                // 0x214: angle range of each wiper
    Vec2 wiperRadii;                   // 0x224: inner (x) and outer (y) radius of the wiped area (its empty dtor gives an unwind entry)
    MeshChunk* mesh;                 // 0x22c
    int dropCount;                     // 0x230
    int spotCount;                     // 0x234: vertices of the window mesh
    RainDrop* drops;                   // 0x238
    RainSpot* spots;                   // 0x23c
};

#endif
