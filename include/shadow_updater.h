// ShadowUpdater::Update (0x4b9d30): the reflection texture coordinates of a body's meshes (Car::UpdateShadowTarget).
#ifndef SHADOW_UPDATER_H
#define SHADOW_UPDATER_H
#include <vector>
#include "vec3.h"
#include "scene_object.h"

struct ShadowVertex {              // 0x2c bytes
    // Position and normal as in SceneVertex (include/scene_object.h), which this vertex is a view of.
    Vec3 position;                 // 0x00
    Vec3 normal;                   // 0x0c
    float unk18[3];                    // 0x18: color, u, v of SceneVertex
    float u, v;                    // 0x24, 0x28: u2, v2 of SceneVertex, the second texture
};
struct ShadowMesh {
    unsigned char unk0[4];
    ShadowVertex* verts;           // 0x04
    unsigned char unk8[4];
    unsigned short count;                    // 0x0c
};
struct ShadowUpdater {
    std::vector<ShadowMesh*> meshes;   // 0x00 (allocator), begin 0x04, end 0x08
    void Update(SceneNode* body, SceneNode* cam, const float* centre, float radius); // 0x4b9d30
};
#endif
