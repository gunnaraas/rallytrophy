/* CarLight (0x46e880-0x46eebf): the glow sprite of a car's head, tail, brake and reverse
 * lights (12 per car, Car+0x1bd40 + 0x1c*i), 0x13c bytes, vtable 0x4e1f64. Map:
 * analysis/range-46d830.md section 5. Include after rallytrophy.h, unk_481390.h and
 * unk_47c460.h. */
#ifndef UNK_46E880_H
#define UNK_46E880_H

#include "scene_object.h"

// The culling sphere of an effect (0xb8..0xcf of the EffectBase layout; the engine reads the centre
// as a float vector at 0xb8 and tests flags & 3, 0x4a7621). The setters are inline members of the
// sub-object: through them VC6 keeps both flags byte stores and the z store ahead of the vptr store.
struct CullSphere {
    float x, y, z;                     // 0xb8: centre
    float radiusA;                     // 0xc4: culling radius (SetSize)
    float radiusB;                     // 0xc8
    BYTE flags;                        // 0xcc: bit 0 = sphere in use, bit 1 cleared with it

    void SetSphere(float r)
    {
        flags &= ~2;
        x = 0;
        y = 0;
        z = 0;
        radiusA = r;
        radiusB = r;
    }
    void Enable() { flags |= 1; }
};

// 2026-12-15 (iteration 215): CarLight derives from SceneNode (the base ctor 0x4b2830 of EffectBase is SceneNode::SceneNode, scene_object.cpp):
// unk4/unk8 are SceneNode::type/id, right..position are rows of SceneNode::world (0x60), `bounds` (0xb8..0xcc) is SceneNode::boundsA's
// c / d / e / flags. The old declaration follows, disabled, with its member lines verbatim:
#if 0
class CarLight : public EffectBase {
public:
    CarLight();                        // 0x46e8e0
    virtual ~CarLight();               // 0x46e9f0 (scalar deleting dtor 0x46e9d0)
    void SetSize(float s);             // 0x46ea00
    virtual void Render(RenderDevice* device, Camera* camera); // 0x46ea20 (slot 5)

    Vec3& Right() { return *(Vec3*)right; }
    Vec3& Up() { return *(Vec3*)up; }
    Vec3& Forward() { return *(Vec3*)forward; }
    Vec3& Position() { return *(Vec3*)position; }

    BYTE unk4[4];
    int unk8;                          // 0x08
    BYTE unkc[0x60 - 0xc];
    float right[3];                    // 0x60: the lamp's world axes (rows of its matrix)
    BYTE unk6c[4];
    float up[3];                       // 0x70
    BYTE unk7c[4];
    float forward[3];                  // 0x80: the lamp's axis
    BYTE unk8c[4];
    float position[3];                 // 0x90
    BYTE unk9c[0xb8 - 0x9c];
    CullSphere bounds;                 // 0xb8
    BYTE unkd0[0x124 - 0xd0];
    void* texture;                     // 0x124: glow texture of the light kind
    float exponent;                    // 0x128: falloff exponent of the facing term
    float size;                        // 0x12c: billboard half size
    float scale;                       // 0x130: intensity scale
    float bias;                        // 0x134: intensity bias
    int mirror;                        // 0x138: 1 for the right-hand lights
};
#endif

class CarLight : public SceneNode {
public:
    CarLight();                        // 0x46e8e0
    virtual ~CarLight();               // 0x46e9f0 (scalar deleting dtor 0x46e9d0)
    void SetSize(float s);             // 0x46ea00
    virtual void Render(RenderDevice* device, Camera* camera); // 0x46ea20 (slot 5, SceneNode::Render)

#if 0 // 2026-12-20 (iteration 281): the rows through SceneTransform::Row (include/scene_object.h). Old lines:
    Vec3& Right() { return *(Vec3*)&world.m[0]; }      // the lamp's world axes (rows of its matrix)
    Vec3& Up() { return *(Vec3*)&world.m[4]; }
    const Vec3& Forward() const { return *(const Vec3*)&world.m[8]; }    // the lamp's axis
    Vec3& Position() { return *(Vec3*)&world.m[12]; }
#endif
    Vec3& Right() { return world.Row(0); }      // the lamp's world axes (rows of its matrix)
    Vec3& Up() { return world.Row(1); }
    const Vec3& Forward() const { return world.Row(2); }    // the lamp's axis
    Vec3& Position() { return world.Row(3); }

    void* texture;                     // 0x124: glow texture of the light kind
    float exponent;                    // 0x128: falloff exponent of the facing term
    float size;                        // 0x12c: billboard half size
    float scale;                       // 0x130: intensity scale
    float bias;                        // 0x134: intensity bias
    int mirror;                        // 0x138: 1 for the right-hand lights
};

#endif
