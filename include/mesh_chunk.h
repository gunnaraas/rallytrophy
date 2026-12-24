#ifndef MESH_CHUNK_H
#define MESH_CHUNK_H
// MeshChunk: the vertices and triangles of a mesh that share one material (0x38 bytes); the element of MeshModel::chunks, of the draw
// queue and of the model cache, and the mesh of the effects (rain, snow, shadow). The render device's slots 0x100 / 0x104 draw it.
// 2026-12-24 (iteration 343): the one definition. DynamicMesh (include/dynamic_mesh.h), CacheMesh (include/unk_4ade80.h) and MeshBufferSlots
// (include/unk_4ae4b0.h) were this class. Previous lines: commit 8124cf5a.
class Sprite;
class SceneNode;
class ModelUploadBuffer;
struct SceneVertex;
#include "stage_animator.h"
struct MeshChunk {
    MeshChunk();                       // 0x4baf40
    MeshChunk(const MeshChunk& o);     // 0x4baf70
    MeshChunk* Copy(const MeshChunk* o); // 0x4bafe0
    ~MeshChunk();                      // 0x4baf90
    Sprite* material;                  // 0x00
    SceneVertex* vertices;             // 0x04: new[] array of vertexCount vertices
    unsigned short* indices;           // 0x08: three indices per triangle
    unsigned short vertexCount;        // 0x0c
    unsigned short triangleCount;      // 0x0e
    float depth;                       // 0x10: along the camera axis, the draw queue's sort key
    StageAnimator* animator;           // 0x14: owned; moves the vertices or changes the texture, once per frame
    SceneNode* transformOwner;         // 0x18: object whose matrix draws this chunk (0 = untransformed)
    unsigned bufferGroup;              // 0x1c: the model cache's group: bit 0 = special material flags, bit 1 = second texture
    int unk20;                         // 0x20: not even set by the constructor
    int lightState;                    // 0x24: light mask of the object (0 = unlit)
    int vertexStart;                   // 0x28: first vertex in vertexBuffer
    int indexStart;                    // 0x2c: first index in indexBuffer
    ModelUploadBuffer* vertexBuffer;   // 0x30
    ModelUploadBuffer* indexBuffer;    // 0x34
};
#endif
