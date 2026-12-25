/* CityLight (0x46eec0-0x46fa7f): the street-lamp glow and lens flare of the city stages, one per
 * lamp object of the Stage (0x16c bytes, vtable 0x4e1f88). Map: analysis/range-46d830.md section 6.
 * Include after rallytrophy.h, race.h, car_particles.h, car_debris.h and snow_fall.h. */
// Formerly include/unk_46eec0.h.
#ifndef CITY_LIGHT_H
#define CITY_LIGHT_H
#include "scene_object.h"
#include "car_light.h"             // CullSphere
#include "effect_base.h"            // 2026-12-15 (iteration 237): EffectBase moved out of unk_47c460.h

// 2026-12-15 (iteration 233): LightView is SceneTransform; Concat is SceneTransform::Multiply(const SceneTransform*) 0x4b55e0. Old text:
#if 0
// A ViewMat with the composition 0x4b55e0 (thiscall, ret 4): this = this * m, the translation row
// of m added to this's own translation.
class LightView : public ViewMat {
public:
    void Concat(const ViewMat& m);     // 0x4b55e0
};
#endif

// 2026-12-19 (iteration 276): Point3 / LightMatrix were the old view's member types (position14, the matrix and its translation);
// with CityLight on the SceneNode they are SceneNode::position (Vec3) and local (SceneTransform). Old text:
#if 0
// A plain float triple (no ctor/dtor, so that it adds no unwind state to the owner). Copies and clears go
// through the inline members: with them VC6 keeps the original's store schedule in the CityLight ctor.
struct Point3 {
    float x, y, z;
    void Set(const Point3& s) { x = s.x; y = s.y; z = s.z; }
    void Clear() { x = y = z = 0; }
};

// A 4x4 float matrix copied as one block (rep movsd); the translation row is also addressed as a Point3.
struct LightMatrix {
    float m[12];
    Point3 translation;                // 0x30: row 3
    float w;
};
#endif

// 2026-12-19 (iteration 276): LightSource is the SceneNode and CityLight derives from SceneNode (EffectBase was its stand-in): the
// Stage constructor 0x40c9b0 passes a type-2 / kind-2 scene node that has a parent (`node->parent != 0`); the constructor reads the
// node's position (0x14), local matrix (0x20), parent (0x10c) and name (0x114). In the CityLight: kind / unk8 = type / id, position14 =
// position, matrix = local (copied from the node, composed with the parent's), axis (0x80) / position (0x90) = world row 2 and the
// world translation (Forward() / Position(), as CarLight's), bounds (0xb8..0xcc) = boundsA's c / d / e / flags, nameStorage = name.
// The old declarations follow, disabled, with their member lines verbatim:
#if 0
// A scene object record of the Stage's object loader: only what the CityLight constructor reads.
struct LightSource {
    BYTE unk0[0x14];
    Point3 position;                   // 0x14
    LightMatrix matrix;                // 0x20
    BYTE unk60[0x10c - 0x60];
    LightSource* child;                // 0x10c: the object this one hangs on (null = none)
    BYTE unk110[4];
    BYTE nameStorage[0x10];            // 0x114: std::string name
    std::string& Name() { return *(std::string*)nameStorage; }
};

class CityLight : public EffectBase {
public:
    CityLight(LightSource* source, TextureCacheState* loader, Sprite* glowSprite, Sprite* flareSprite); // 0x46eec0
    ~CityLight();                      // 0x46f300 (scalar deleting dtor 0x46f2e0)
    virtual void Render(RenderDevice* device, Camera* camera); // 0x46f360

    int kind;                          // 0x04: 5
    int unk8;                          // 0x08: zeroed by the ctor
    BYTE unkc[0x14 - 0xc];
    Point3 position14;                 // 0x14: copy of the matrix translation (m[12..14]) before the ctor clears it
    LightMatrix matrix;                // 0x20: the source's transform, composed with its child's
    BYTE unk60[0x80 - 0x60];
    Point3 axis;                       // 0x80: facing of the lamp (the quad normal and the flare direction)
    BYTE unk8c[4];
    Point3 position;                   // 0x90: world position of the lamp
    BYTE unk9c[0xb8 - 0x9c];
    CullSphere bounds;                 // 0xb8: centre 0, radii 3.0
    BYTE unkd0[0x114 - 0xd0];
    BYTE nameStorage[0x10];            // 0x114: std::string name (constructed by the base)
    std::string& Name() { return *(std::string*)nameStorage; }
    Sprite* glow;                      // 0x124: the glow material (Stage+0x6b4), shared by all lamps
    Sprite* flare;                     // 0x128: the flare material (Stage+0x788)
    float exponent;                    // 0x12c: power on the facing for the flare brightness
    float size;                        // 0x130: half size of the glow and offset of the depth
    float scale;                       // 0x134
    float bias;                        // 0x138
    ScenePoint corner[4];                    // 0x13c: offsets of the four glow quad corners
};

#endif

class CityLight : public SceneNode {
public:
    CityLight(SceneNode* source, TextureCacheState* loader, Sprite* glowSprite, Sprite* flareSprite); // 0x46eec0
    ~CityLight();                      // 0x46f300 (scalar deleting dtor 0x46f2e0)
    virtual void Render(RenderDevice* device, Camera* camera); // 0x46f360 (slot 5, SceneNode::Render)
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // slot 6 (0x477080, folded)

#if 0 // 2026-12-20 (iteration 281): the rows through SceneTransform::Row (include/scene_object.h). Old lines:
    const Vec3& Forward() const { return *(const Vec3*)&world.m[8]; }   // 0x80: facing of the lamp (the quad normal and the flare direction)
#endif
    const Vec3& Forward() const { return world.Row(2); }   // 0x80: facing of the lamp (the quad normal and the flare direction)
    const Vec3& Position() const { return world.translation(); }        // 0x90: world position of the lamp

    Sprite* glow;                      // 0x124: the glow material (Stage+0x6b4), shared by all lamps
    Sprite* flare;                     // 0x128: the flare material (Stage+0x788)
    float exponent;                    // 0x12c: power on the facing for the flare brightness
    float size;                        // 0x130: half size of the glow and offset of the depth
    float scale;                       // 0x134
    float bias;                        // 0x138
    Vec3 corner[4];                    // 0x13c: offsets of the four glow quad corners
};

#endif
