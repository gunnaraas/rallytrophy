// Mesh container / deformation model (0x4b8b10-0x4b9b50). Layout notes from the pseudocode; see analysis/range-4b7a40.md.
// Formerly include/unk_4b8b10.h.
#ifndef MESH_MODEL_H
#define MESH_MODEL_H
#include <vector>
#include "scene_object.h"

#include "sprite.h"
// 2026-12-24 (iteration 343): MeshMaterial was the Sprite (kind18 / kind1c = srcBlend / destBlend, transparency = emissive[0], flags98 = materialSources,
// overlay = unkc0). MeshChunk is the one class of include/mesh_chunk.h. Previous lines: commit 8124cf5a.
#include "mesh_chunk.h"
struct DeformVertex {                  // 0x3c bytes
    int dirty;                         // 0x00
    float weight;                      // 0x04
    SceneVertex* vertex;               // 0x08
    Vec3 posA, posB;             // 0x0c, 0x18
    Vec3 nrmA, nrmB;             // 0x24, 0x30
};
struct DeformList {
    DeformVertex* verts;               // 0x00
    int count;                         // 0x04
    int dirty;                         // 0x08
};

class ChunkList {                      // vector<MeshChunk**> at +0 (first at +4)
public:
    // 2026-12-15 (iteration 239): the Car's mesh list (Car+0x20f0, was MeshHandleList) is constructed by the shared vector constructor 0x405580.
    ChunkList();                       // 0x405580 (folded with Config::Config)
    ~ChunkList();                      // 0x4b9b20
    void AddFlagged(struct MeshModel* model); // 0x4b9b50
    std::vector<MeshChunk*> items;     // 2026-12-24 (iteration 336): the elements are the chunks (was MeshChunk**)
};

// Out-of-line vector<MeshChunk*>::insert(pos, n, x) (0x4bc680), same layout as the plain vector.
// 2026-12-24 (iteration 343): with a plain std::vector<MeshChunk*> here SetDeformSource 0x4b91c0 is exact without its BudgetId call, MeshModel::operator=
// 0x4b8680 with `if (extra) { delete[] extra; }` and ModelObject 0x4a6ac0 with push_back; only ParallelShadow::ProjectMeshes 0x471ab0 is not
// (43 of 1788 bytes, 6 at best: the count of its shared expressions), so the class stays until that function is settled.
// 2026-12-24 (iteration 344): with a plain std::vector<MeshChunk*> only ParallelShadow::ProjectMeshes 0x471ab0 is not exact: 43 bytes, and 3 (one operand
// pair) with neutral forms of its plane test. The change is in analysis/leads/mesh_chunk_vector_344/vector.diff.
class MeshChunkVec : public std::vector<MeshChunk*> {
public:
    void Ins(iterator pos, int n, MeshChunk* const& x); // 0x4bc680
};

struct MeshModel {
    SceneBounds bounds;                // 0x00 (min, max, center, radius, radius2, flags)
    MeshChunkVec chunks;                   // 0x30 (first at 0x34)
    int extraCount;                    // 0x40
    int polyCount;                     // 0x44
    Vec3* extra;                 // 0x48: extraCount points
    unsigned int* polys;               // 0x4c: polyCount records of 16 bytes (material, then three words)
    int dirtyCount;                    // 0x50
    std::vector<DeformList*> deform;   // 0x54 (first at 0x58)

    MeshModel();                       // 0x4b8640
    void operator=(const MeshModel& o); // 0x4b8680
    ~MeshModel();                      // 0x4b89f0
    void ComputeBounds();              // 0x4b8b10
    void ComputeBoundsAndSphere();     // 0x4b8c30
    void Translate(const float* d);    // 0x4b8e50
    void Scale(const float* s);        // 0x4b8ee0
    void Transform(const float* m);    // 0x4b8f70
    void TransformNormals(const float* m); // 0x4b90b0
    void LinkDeformVertices();         // 0x4b9170
    void SetDeformSource(MeshModel* other); // 0x4b91c0
    void Repair();                     // 0x4b9530
    void Refresh();                    // 0x4b95b0
    float* Find(const float* p);       // 0x4b9790
    void Push(const float* p, float a, float b, float c); // 0x4b9830
    void Save(float** out, int* count);// 0x4b99c0
    void Load(const float* src, int count); // 0x4b9a60
};
#endif
