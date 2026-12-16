// Model-part object ModelObject (vtable 0x4e2930, 0x12c bytes): a SceneNode with the mesh list at +0x124 and the triangle cache at +0x128.
// 2026-12-15 (iteration 217): moved here from include/model_triangle_cache.h so CarBody (include/unk_41b9e0.h) can derive from it.
#ifndef MODEL_OBJECT_H
#define MODEL_OBJECT_H
#include "scene_object.h"
#include "mesh_list.h"
struct MeshTriangleCache;
struct MeshMaterial;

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
    void Draw(class RenderDevice* device, class Camera* camera); // 0x4a73d0
    void SetBaked(int baked);                        // 0x4a75a0
    int CheckTriangles();                            // 0x4a7920
    void TintVertices(const float* rgb);             // 0x4a7b80
    MeshNode* FirstMesh();                           // 0x4649b0: meshes.At(0), out of line (the car TU; was ModelFilePart::FirstMesh, 2026-12-15 iteration 245)
    MeshList meshes;                                 // 0x124
    MeshTriangleCache* triangleCache;                // 0x128
};
#endif
