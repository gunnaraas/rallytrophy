// Mesh container / deformation model (0x4b8b10-0x4b9b50). Layout notes from the pseudocode; see analysis/range-4b7a40.md.
#ifndef MESH_MODEL_H
#define MESH_MODEL_H
#include <vector>
#include "scene_object.h"

#include "sprite.h"
#include "mesh_chunk.h"
struct DeformVertex {                  // 0x3c bytes
    int dirty;                         // 0x00
    float weight;                      // 0x04
    SceneVertex* vertex;               // 0x08
    Vec3 position, deformedPosition; // 0x0c, 0x18
    Vec3 normal, deformedNormal; // 0x24, 0x30
};
struct DeformList {
    DeformVertex* verts;               // 0x00
    int count;                         // 0x04
    int dirty;                         // 0x08
};

class ChunkList {                      // vector<MeshChunk**> at +0 (first at +4)
public:
    // The Car's mesh list (Car+0x20f0) is constructed by the shared vector constructor 0x405580.
    ChunkList();                       // 0x405580 (folded with Config::Config)
    ~ChunkList();                      // 0x4b9b20
    void AddFlagged(struct MeshModel* model); // 0x4b9b50
    std::vector<MeshChunk*> items;     // the chunks
};

struct ColSrcTri {                     // a collision triangle: its material and the numbers of its points in `extra`
    Sprite* obj;
    int a, b, c;
};
struct MeshModel {
    SceneBounds bounds;                // 0x00 (min, max, center, radius, radius2, flags)
    std::vector<MeshChunk*> chunks;        // 0x30 (first at 0x34)
    int vertexCount;                   // 0x40
    int triangleCount;                 // 0x44
    Vec3* vertices;              // 0x48: vertexCount points
    ColSrcTri* triangles;              // 0x4c: polyCount triangles
    int dirtyCount;                    // 0x50
    std::vector<DeformList*> deform;   // 0x54 (first at 0x58)

    MeshModel();                       // 0x4b8640
    void operator=(const MeshModel& o); // 0x4b8680
    ~MeshModel();                      // 0x4b89f0
    void ComputeBounds();              // 0x4b8b10
    void ComputeBoundsAndSphere();     // 0x4b8c30
    void Translate(const Vec3& d);     // 0x4b8e50
    void Scale(const Vec3& s);         // 0x4b8ee0
    void Transform(const SceneTransform& m); // 0x4b8f70
    void TransformNormals(const SceneTransform& m); // 0x4b90b0
    void LinkDeformVertices();         // 0x4b9170
    void SetDeformSource(MeshModel* other); // 0x4b91c0
    void Repair();                     // 0x4b9530
    void Refresh();                    // 0x4b95b0
    float* Find(const Vec3& p);        // 0x4b9790
    void Push(const Vec3& p, float a, float b, float c); // 0x4b9830
    void Save(float** out, int* count);// 0x4b99c0
    void Load(const float* src, int count); // 0x4b9a60
};
#endif
