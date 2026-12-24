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
    // 2026-12-24 (iteration 339): the vtable 0x4e2930 overrides slots 2..8; they were declared non-virtual (slot 5 as Draw) and slots 3, 4
    // and 6 were missing. Previous lines: commit 0d22901a
    virtual void UpdateBoundsFromMesh();             // 0x4a6dc0 (slot 2)
    virtual void UpdateBounds();                     // 0x4a6e50: boundsB = the own bounds and the children's [0xc]
    virtual void AppendToSphere(SceneSphere* sphere); // 0x4a70e0: the first mesh's vertices into the sphere's point list [0x10]
    virtual void Render(class RenderDevice* device, class Camera* camera); // 0x4a73d0 (slot 5)
    virtual void Draw(class RenderDevice* device, class Camera* camera, class DrawQueue* queue); // 0x4a7170 (slot 6)
    virtual void SetBaked(int baked);                // 0x4a75a0 (slot 7)
    virtual int CheckTriangles();                    // 0x4a7920 (slot 8)
    void CopyModel(const ModelObject* source);       // 0x4a7560
    int GetLightState();                             // 0x4b3050 (SceneNode)
    void TintVertices(const float* rgb);             // 0x4a7b80
    MeshNode* FirstMesh();                           // 0x4649b0: meshes.At(0), out of line (the car TU; was ModelFilePart::FirstMesh, 2026-12-15 iteration 245)
    MeshList meshes;                                 // 0x124
    MeshTriangleCache* triangleCache;                // 0x128
};
#endif
