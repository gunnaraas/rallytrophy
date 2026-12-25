// Model-part object (vtable 0x4e2930, 0x12c bytes) and the mesh list it owns at +0x124.
// Behaviour notes: analysis/mesh-triangle-cache.md.
#ifndef MODEL_TRIANGLE_CACHE_H
#define MODEL_TRIANGLE_CACHE_H

#include "mesh_list.h"
#include "unk_481390.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "scene_object.h"
#include "unk_4b8b10.h"

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// ScenePoint and Vec3 are the same 12-byte vector; vertex math uses Vec3's out-of-line operators.
// 2026-12-24 (iteration 345): AsVec3 is gone (no user; it was kept for the symbol count only). Previous lines: commit 21096e23.
// 2026-12-15 (iteration 224): fakematch: an identity since ScenePoint is a typedef of Vec3, and unused (CheckTriangles
// names the positions directly). Kept as residue: removing it moves the symbol count of every TU that includes this
// header by ~4 (via unk_45e480.h: winmain.cpp, unk_44d260.cpp, unk_45dac0.cpp); measured in iteration 224's intermediate
// state it flipped FUN_004a2440. Holds FUN_004a2440 and SaveGame::LoadSlot 0x44d6a0 with the vec3.h choice.

// A mesh in a MeshList: the 0x64-byte mesh container plus the list link (0x70 bytes).
struct MeshNode : public MeshModel {
    MeshNode() {}
    float radius;                      // 0x64: sort key (distance at which the mesh applies)
    float radiusSquared;               // 0x68
    MeshNode* next;                    // 0x6c
};

// MeshList (sorted list of MeshNodes): include/mesh_list.h.

// Per-triangle plane/circumcircle records built from a mesh (see src/mesh_triangle_cache.cpp).
// 2026-12-15 (iteration 226): TriangleRecord is the per-triangle record (also declared TU-locally in src/mesh_triangle_cache.cpp, which builds it); records
// was `std::vector<float*>` (same layout); ParallelShadow::ProjectMeshes (src/unk_46fdf0.cpp) reads the records.
struct TriangleRecord {
    Vec3 normal;                       // 0x00: unit face normal
    float offset;                      // 0x0c: plane offset
#if 0 // 2026-12-19 (iteration 274): the SceneSphere (TriangleCircumcircle retired, include/scene_object.h). Old line:
    TriangleCircumcircle circle;       // 0x10: centre and radius of the circumcircle
#endif
    SceneSphere circle;                // 0x10: centre and radius of the circumcircle (SceneSphere::SetTriple)
    TriangleRecord() {}
    ~TriangleRecord() {}
};
struct MeshTriangleCache {
    MeshTriangleCache(const MeshModel* source);      // 0x4bc390
    ~MeshTriangleCache();                            // 0x4bc5d0
    std::vector<TriangleRecord*> records;
};

// 2026-12-15 (iteration 217): ModelObject moved to include/model_object.h (CarBody, include/unk_41b9e0.h, derives from it). Old text:
#if 0
class ModelObject : public SceneNode {
public:
    ModelObject();                                   // 0x4a6890
    ModelObject(const ModelObject* source);          // 0x4a6910: copy of a model-file part
    ModelObject(ModelObject* source, const MeshMaterial* material, float size); // 0x4a6ac0: glow copy
    virtual ~ModelObject();                          // 0x4a6cb0 (scalar deleting dtor 0x4a68f0)
    void RebuildTriangleCache();                     // 0x4a6d30
    void UpdateBoundsFromMesh();                     // 0x4a6dc0
    void CopyModel(const ModelObject* source);       // 0x4a7560
    int GetLightState();                             // 0x4b3050 (SceneNode)
    void Draw(RenderDevice* device, Camera* camera); // 0x4a73d0
    void SetBaked(int baked);                        // 0x4a75a0
    int CheckTriangles();                            // 0x4a7920
    void TintVertices(const float* rgb);             // 0x4a7b80
    MeshList meshes;                                 // 0x124
    MeshTriangleCache* triangleCache;                // 0x128
};
#endif
#include "model_object.h"

#endif
