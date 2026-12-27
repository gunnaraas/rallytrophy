// Model-part object (vtable 0x4e2930, 0x12c bytes) and the mesh list it owns at +0x124.
// Behaviour notes: analysis/mesh-triangle-cache.md.
#ifndef MODEL_TRIANGLE_CACHE_H
#define MODEL_TRIANGLE_CACHE_H

#include "mesh_list.h"
#include "race.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "scene_object.h"
#include "mesh_model.h"

// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// A mesh in a MeshList: the 0x64-byte mesh container plus the list link (0x70 bytes).
struct MeshNode : public MeshModel {
    MeshNode() {}
    float radius;                      // 0x64: sort key (distance at which the mesh applies)
    float radiusSquared;               // 0x68
    MeshNode* next;                    // 0x6c
};

// MeshList (sorted list of MeshNodes): include/mesh_list.h.

// Per-triangle plane/circumcircle records built from a mesh (see src/mesh_triangle_cache.cpp).
// ParallelShadow::ProjectMeshes (src/parallel_shadow.cpp) reads the records.
struct TriangleRecord {
    Vec3 normal;                       // 0x00: unit face normal
    float offset;                      // 0x0c: plane offset
    SceneSphere circle;                // 0x10: centre and radius of the circumcircle (SceneSphere::SetTriple)
    TriangleRecord() {}
    ~TriangleRecord() {}
};
struct MeshTriangleCache {
    MeshTriangleCache(const MeshModel* source);      // 0x4bc390
    ~MeshTriangleCache();                            // 0x4bc5d0
    std::vector<TriangleRecord*> records;
};

#include "model_object.h"

#endif
