// RenderBody::Update (0x4b9d30): projects the shadow texture coordinates of a body's meshes.
// Formerly include/unk_4b9d30.h.
#ifndef SHADOW_UPDATER_H
#define SHADOW_UPDATER_H
#include <vector>
#include "vec3.h"
#include "scene_object.h"

struct ShadowVertex {              // 0x2c bytes
    // 2026-12-24 (iteration 342): Vec3s, as SceneVertex (include/scene_object.h), which this vertex is a view of (was float pos[3] / normal[3]).
    Vec3 position;                 // 0x00
    Vec3 normal;                   // 0x0c
    float unk18[3];
    float u, v;                    // 0x24, 0x28
};
struct ShadowMesh {
    unsigned char unk0[4];
    ShadowVertex* verts;           // 0x04
    unsigned char unk8[4];
    unsigned short count;                    // 0x0c
};
// 2026-12-17 (iteration 260): Mat4Local is SceneTransform (include/scene_object.h): the same empty ctor/dtor and 16 floats, and its
// SetInverseOf 0x472c90 and Multiply 0x4b5540 are SceneTransform's SetInverseOf(const SceneTransform&) / Multiply(a, b).
// 2026-12-17 (iteration 261): ShadowBody is SceneNode (include/scene_object.h): pos = position 0x14, matA = local 0x20, matB = world
// 0x60; the body is the car's CarBody (CarShadowTarget::Update, include/unk_469630.h). ShadowUpdater::Update takes SceneNodes.
struct ShadowUpdater {
    std::vector<ShadowMesh*> meshes;   // 0x00 (allocator), begin 0x04, end 0x08
    void Update(SceneNode* body, SceneNode* cam, const float* centre, float radius); // 0x4b9d30
};
#endif
