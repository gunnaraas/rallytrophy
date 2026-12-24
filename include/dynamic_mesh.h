#ifndef DYNAMIC_MESH_H
#define DYNAMIC_MESH_H
// DynamicMesh: a mesh of 0x2c-byte vertices drawn by the device (ctor 0x4baf40, copy ctor 0x4baf70, dtor 0x4baf90,
// Copy 0x4bafe0; 0x38 bytes). 2026-12-14 (iteration 175): the one definition. It was DynamicMesh in unk_4ba440.h (the
// constructor view: SceneVertex*/f0/f18/obj) and in unk_476490.h (the user view: EffectVertex*/material/owner/unk24);
// this keeps the user view's names, the constructor view's trailing fields, and the EffectVertex type for the vertex
// pointer (0x4baf40's own code allocates and frees it as SceneVertex, so those four sites cast).
class Sprite;
class EffectVertex;

// 2026-12-22 (iteration 310): the owned object is a StageAnimator (Stage::LoadEffect stores TexScroller / WaterAnimator there).
#if 0 // Old line:
struct DynMeshObj { virtual ~DynMeshObj(); };
#endif
#include "stage_animator.h"
class DynamicMesh {
public:
    DynamicMesh();                                  // 0x4baf40
    DynamicMesh(const DynamicMesh& o);              // 0x4baf70
    DynamicMesh* Copy(const DynamicMesh* o);        // 0x4bafe0
    ~DynamicMesh();                                 // 0x4baf90
    Sprite* material;                  // 0x00
    EffectVertex* vertices;            // 0x04: new[] array of vertexCount vertices
    unsigned short* indices;           // 0x08
    unsigned short vertexCount;        // 0x0c
    unsigned short triangleCount;      // 0x0e
    int f10;
    StageAnimator* obj;                // 0x14
    union {
        float f18;                     // zeroed by the constructor
        void* owner;                   // the animator that drives the mesh (TexScroller, rain)
    };
    float f1c;
    int f20;
    union {
        float f24;                     // zeroed by the constructor as a float
        int lightMask;                 // cleared as an int by the rain constructors [0x24]
    };
    int f28, f2c, f30, f34;
};
#endif
