// CarLight, the glow sprite of a head, tail, brake or reverse light of a car (12 per car, one
// for each LightRec from Car+0x1bd40; 0x13c bytes, vtable 0x4e1f64). Include after rallytrophy.h, race.h and
// car_particles.h.
#ifndef CAR_LIGHT_H
#define CAR_LIGHT_H

#include "scene_object.h"

class CarLight : public SceneNode {
public:
    CarLight();                        // 0x46e8e0
    virtual ~CarLight();               // 0x46e9f0 (scalar deleting dtor 0x46e9d0)
    void SetSize(float s);             // 0x46ea00
    virtual void Render(RenderDevice* device, Camera* camera); // 0x46ea20 (slot 5, SceneNode::Render)
    // Slot 6 (0x477080, folded)
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); }

    Vec3& Right() { return world.Row(0); }      // the lamp's world axes (rows of its matrix)
    Vec3& Up() { return world.Row(1); }
    const Vec3& Forward() const { return world.Row(2); }    // the lamp's axis
    Vec3& Position() { return world.Row(3); }

    // fakematch: 2026-12-28: setters for Car::Car; with any of them as a plain store its length differs.
    // The arguments of SetBias and SetExponent are loaded with fld/fstp there, which a plain store does not give.
    void SetMirror(int value) { mirror = value; }
    void SetTexture(void* value) { texture = value; }
    void SetBias(float value) { bias = value; }
    void SetExponent(float value) { exponent = value; }
    void* texture;                     // 0x124: glow material (a Sprite) of the light kind
    float exponent;                    // 0x128: falloff exponent of the facing term
    float size;                        // 0x12c: half size of the glow quad
    float scale;                       // 0x130: intensity scale
    float bias;                        // 0x134: intensity bias
    int mirror;                        // 0x138: 1 for the right-hand lights
};

#endif
