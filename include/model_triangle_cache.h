// Model-part object (vtable 0x4e2930, 0x12c bytes) and the mesh list it owns at +0x124.
// Behaviour notes: analysis/mesh-triangle-cache.md.
#ifndef MODEL_TRIANGLE_CACHE_H
#define MODEL_TRIANGLE_CACHE_H

#include "unk_481390.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "scene_object.h"
#include "unk_4b8b10.h"

// Float to int with the x87 default rounding (inline assembler, as in the original).
inline int FloatToInt(float f)
{
    int i;
    __asm {
        fld f
        fistp i
    }
    return i;
}

// ScenePoint and Vec3 are the same 12-byte vector; vertex math uses Vec3's out-of-line operators.
inline const Vec3& AsVec3(const ScenePoint& p) { return (const Vec3&)p; }

// A mesh in a MeshList: the 0x64-byte mesh container plus the list link (0x70 bytes).
struct MeshNode : public MeshModel {
    MeshNode() {}
    float radius;                      // 0x64: sort key (distance at which the mesh applies)
    float radiusSquared;               // 0x68
    MeshNode* next;                    // 0x6c
};

// Singly linked list of MeshNodes, sorted by ascending radius.
class MeshList {
public:
    MeshList();                                      // 0x40c6f0 (shared with other pointer-only ctors)
    ~MeshList();                                     // 0x4a66b0
    MeshList* Copy(const MeshList* source);          // 0x4a65c0
    void Insert(const MeshModel* mesh, float radius); // 0x4a66e0
    MeshNode* FindByRadius(float radius);            // 0x4a6790
    MeshNode* FindByRadiusSquared(float radiusSquared); // 0x4a67d0
    MeshNode* At(int index);                         // 0x4a6800
    int Count();                                     // 0x4a6840
    MeshNode* head;
};

// Per-triangle plane/circumcircle records built from a mesh (see src/mesh_triangle_cache.cpp).
struct MeshTriangleCache {
    MeshTriangleCache(const MeshModel* source);      // 0x4bc390
    ~MeshTriangleCache();                            // 0x4bc5d0
    std::vector<float*> records;
};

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
