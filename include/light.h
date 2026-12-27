#pragma once
// Formerly include/unk_4ba440.h.
// Range 0x4ba440-0x4bb240: shadow caster hierarchy, view frustum, dynamic mesh, stage animator base.
#include <string>
#include "scene_object.h"
#include "mesh_chunk.h"

// ShadowCaster hierarchy (SceneNode + 0x54 bytes, vtables 0x4e2a28 / 0x4e2a4c / 0x4e2a70).
// Three members with empty destructors (unwind states 1-3 of the ctor: this+0x128, +0x138, +0x148).
// 2026-12-24 (iteration 342): these are the lights, no shadow casters: from 0x124 on the kind and the fields of a D3DLIGHT8.
// 2026-12-25 (iteration 361): one class with the SceneColor of include/stage_scene.h (the same four floats and empty destructor); was LightColor4. Previous lines: commit a957b479.
struct SceneColor { float v[4]; float& operator[](int i) { return v[i]; } ~SceneColor() {} }; // r, g, b, a
class Light : public SceneNode {
public:
    Light();                    // original: FUN_004ba440
    void Reset();                      // original: FUN_004ba4a0
    // 2026-12-24 (iteration 348): inline: 0x4ba5f0 stands behind the guard of light.cpp, and the three vtables share one deleting destructor (0x4ba600).
    virtual ~Light() {}                // 0x4ba5f0
    void SetColor(float r, float g, float b) { color.x = r; color.y = g; color.z = b; }
    int kind;                          // 0x124
    // 2026-12-23 (iteration 323): was `ShadowVec4 q128;` (commit 1a3dffb7); the Stage copies its light colour here as one Vec3.
    Vec3 color;                        // 0x128
    float colorAlpha;                  // 0x134
    SceneColor specular;               // 0x138
    SceneColor ambient;                // 0x148
    float range, falloff, attenuation0, attenuation1, attenuation2, theta, phi, intensity;
};
class DirectionalLight : public Light {
public:
    DirectionalLight();                   // original: FUN_004ba580
};
class SpotLight : public Light {
public:
    SpotLight();                    // original: FUN_004ba5a0
};

// 2026-12-20 (iteration 283): ViewFrustum::Init takes the RenderDevice (include/rallytrophy.h: SetupFrustum 0xd0, GetMatrixB 0xe8);
// FrustumDevice was its view.

// 2026-12-20 (iteration 283): the class is in include/view_frustum.h (FrustumPlane planes, RenderDevice parameter); SkidFrustum
// (include/unk_4741a0.h), DrawFrustum (include/unk_4b7a40.h) and MirrorFrustum (include/unk_464ab0.h) were per-file views of it.

// DynamicMesh: include/dynamic_mesh.h (2026-12-14, iteration 175).

// 2026-12-14 (iteration 189): this was StageAnimatorBase (ctor FUN_004bb130, id = -1 at +4); it is StageAnimator, see stage_animator.h.
#include "stage_animator.h"

