/* CarLight (0x46e880-0x46eebf): the glow sprite of a car's head, tail, brake and reverse
 * lights (12 per car, Car+0x1bd40 + 0x1c*i), 0x13c bytes, vtable 0x4e1f64. Map:
 * analysis/range-46d830.md section 5. Include after rallytrophy.h, race.h and
 * car_particles.h. */
#ifndef CAR_LIGHT_H
#define CAR_LIGHT_H

#include "scene_object.h"

class CarLight : public SceneNode {
public:
    CarLight();                        // 0x46e8e0
    virtual ~CarLight();               // 0x46e9f0 (scalar deleting dtor 0x46e9d0)
    void SetSize(float s);             // 0x46ea00
    virtual void Render(RenderDevice* device, Camera* camera); // 0x46ea20 (slot 5, SceneNode::Render)
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // slot 6 (0x477080, folded)

    Vec3& Right() { return world.Row(0); }      // the lamp's world axes (rows of its matrix)
    Vec3& Up() { return world.Row(1); }
    const Vec3& Forward() const { return world.Row(2); }    // the lamp's axis
    Vec3& Position() { return world.Row(3); }

    // fakematch: 2026-12-28: setters of ours for Car::Car; if any of them is a plain store, its length differs.
    void SetMirror(int value) { mirror = value; }
    void SetTexture(void* value) { texture = value; }
    void SetBias(float value) { bias = value; }
    void SetExponent(float value) { exponent = value; }
    void* texture;                     // 0x124: glow texture of the light kind
    float exponent;                    // 0x128: falloff exponent of the facing term
    float size;                        // 0x12c: billboard half size
    float scale;                       // 0x130: intensity scale
    float bias;                        // 0x134: intensity bias
    int mirror;                        // 0x138: 1 for the right-hand lights
};

#endif
