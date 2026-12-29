// ReflectionUpdater::Update (0x4b9d30): the reflection texture coordinates of a body's meshes (Car::UpdateReflection).
#ifndef REFLECTION_UPDATER_H
#define REFLECTION_UPDATER_H
#include <vector>
#include "vec3.h"
#include "scene_object.h"

struct ReflectionVertex {          // 0x2c bytes
    // Position and normal as in SceneVertex (include/scene_object.h), which this vertex is a view of.
    Vec3 position;                 // 0x00
    Vec3 normal;                   // 0x0c
    float unk18[3];                    // 0x18: color, u, v of SceneVertex
    float u2, v2;                  // 0x24, 0x28: the second texture, as in SceneVertex
};
struct ReflectionMesh {
    unsigned char unk0[4];
    ReflectionVertex* verts;       // 0x04
    unsigned char unk8[4];
    unsigned short count;                    // 0x0c
};
struct ReflectionUpdater {
    std::vector<ReflectionMesh*> meshes; // 0x00 (allocator), begin 0x04, end 0x08
    void Update(SceneNode* body, SceneNode* cam, const float* centre, float radius); // 0x4b9d30
};
#endif
