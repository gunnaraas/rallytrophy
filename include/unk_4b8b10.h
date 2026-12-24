// Mesh container / deformation model (0x4b8b10-0x4b9b50). Layout notes from the pseudocode; see analysis/range-4b7a40.md.
#ifndef UNK_4B8B10_H
#define UNK_4B8B10_H
#include <vector>
#include "scene_object.h"

struct MeshMaterial {
    // 2026-12-20 (iteration 280): 0x00 is the material Sprite's texture (include/sprite.h: MeshMaterial is that Sprite); its alphaImage
    // is the 1-bit map SkySampleBit / SkySampleBilinear (src/unk_4bb170.cpp) sample. Old line:
#if 0
    unsigned char pad[0x18];
#endif
    class Texture* texture;            // 0x00
    unsigned char pad04[0x18 - 0x04];
    int kind18;                        // 0x18
    int kind1c;                        // 0x1c
    unsigned char pad20[0x60 - 0x20];
    float transparency;                // 0x60
    // 2026-12-15 (iteration 228): the word at 0x98 is a flag word (Stage::Load sets bit 4 on the animal's materials); the old pad:
#if 0
    unsigned char pad64[0x9c - 0x64];
#endif
    unsigned char pad64[0x98 - 0x64];
    unsigned flags98;                  // 0x98 (bit 4 set by Stage::Load on the animal model)
    unsigned flags;                    // 0x9c (bit 0x100 selected by 0x4b9b50; bits 0x4000 and 0x2000: DrawQueue::Add)
    unsigned char padA0[0xc0 - 0xa0];
    int overlay;                       // 0xc0 (Sprite::unkc0): nonzero = DrawQueue's overlay list (2026-12-24, iteration 339)
};
// 2026-12-24 (iteration 341): ChunkResource was the StageAnimator (its stamp against RenderDevice::frame). Previous lines: commit 14e29c31.
#include "stage_animator.h"
struct MeshChunk {                     // element of MeshModel::chunks (0x38 bytes)
    MeshChunk(const MeshChunk& o);     // 0x4baf70
    ~MeshChunk();                      // 0x4baf90
    MeshMaterial* material;            // 0x00
    SceneVertex* vertices;             // 0x04
    unsigned short* indices;           // 0x08: three indices per triangle
    unsigned short count;              // 0x0c: vertex count
    unsigned short triangleCount;      // 0x0e
    float depth;                       // 0x10: along the camera axis, the draw queue's sort key (2026-12-24, iteration 339)
    StageAnimator* animator;           // 0x14: moves the vertices or changes the texture, once per frame
    SceneNode* transformOwner;         // 0x18: object whose matrix draws this chunk (0 = untransformed)
    int pad1c, pad20;
    int lightState;                    // 0x24
    int vertexStart;                   // 0x28: first vertex in vertexBuffer
    int indexStart;                    // 0x2c: first index in indexBuffer
    class ModelUploadBuffer* vertexBuffer; // 0x30
    ModelUploadBuffer* indexBuffer;    // 0x34
};
struct DeformVertex {                  // 0x3c bytes
    int dirty;                         // 0x00
    float weight;                      // 0x04
    SceneVertex* vertex;               // 0x08
    ScenePoint posA, posB;             // 0x0c, 0x18
    ScenePoint nrmA, nrmB;             // 0x24, 0x30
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
class MeshChunkVec : public std::vector<MeshChunk*> {
public:
    void Ins(iterator pos, int n, MeshChunk* const& x); // 0x4bc680
};

struct MeshModel {
    SceneBounds bounds;                // 0x00 (min, max, center, radius, radius2, flags)
    MeshChunkVec chunks;                   // 0x30 (first at 0x34)
    int extraCount;                    // 0x40
    int polyCount;                     // 0x44
    ScenePoint* extra;                 // 0x48: extraCount points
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
