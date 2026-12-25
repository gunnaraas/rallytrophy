// Collision model (0x419f30 ctor family) and its helpers 0x41b190-0x41b990. Layout inferred from pseudocode.
// Formerly include/unk_419f00.h.
#ifndef COL_MODEL_H
#define COL_MODEL_H
#include <math.h>
#include "scene_object.h"
#include "model_object.h"
#include "tri_collector.h"

// Array element types (each has the empty dtor that the vector-deleting calls reference, 0x402c90).
struct ColVert { int pad; float x, y, z; ~ColVert() {} };            // 0x10
struct ColVec {
    float x, y, z;
    void operator-=(const ColVec& v)
    {
        x -= v.x;
        y -= v.y;
        z -= v.z;
    }
    void operator*=(float k)
    {
        x = k * x;
        y = k * y;
        z = k * z;
    }
    float Length() const
    {
        float a = x, b = y, c = z;
        return (float)sqrt(a * a + b * b + c * c);
    }
    float Dot(const ColVec& v) const { return x * v.x + y * v.y + z * v.z; }
};
struct ColTri {                                                      // 0x40
    float c[3], radius;          // 0x00 centre, bounding radius
    // 2026-12-24 (iteration 342): was id; the surface of the triangle's material (Sprite::surfaceId).
    short surfaceId;             // 0x10
    unsigned short sel;          // 0x12: per-axis min/max vertex selector (ComputeSel)
    int pad14;
    ColVec n;                    // 0x18 normal
    float d;                     // 0x24 plane distance
    ColVert* v[3];               // 0x28
    int e[3];                    // 0x34
    ~ColTri() {}
};
// 2026-12-22 (iteration 290): ColLocal retired: ColModel::centers is a Vec3 array (see the member). Old line (commit a82c2e9):
#if 0
struct ColLocal { float x, y, z; ~ColLocal() {} };                   // 0xc
#endif

struct ColModel {
    int nVerts;                  // 0x00
    int nTris;                   // 0x04
    int nInts;                   // 0x08
    int* ints;                   // 0x0c
    ColVert* verts;              // 0x10 local
    ColVert* wverts;             // 0x14 world
    ColTri* tris;                // 0x18
    // 2026-12-22 (iteration 290): the centres are Vec3 (ScenePoint), from every user: both constructors allocate them with the
    // eh vector constructor iterator, element size 0xc, ctor 0x490ad0 / dtor 0x402c90 (the folded empty Vec3() / ~Vec3()), and
    // ~ColModel 0x41b190 / FreeVerts 0x41b530 free them with dtor 0x402c90, size 0xc; the box constructor 0x41a890 copies a
    // centre with Vec3's user operator= (x and y loaded ahead) and Transform 0x41b270 reads each as a 3-float point. The
    // ColLocal / LL stand-ins had the same layout. All seven ColModel functions keep their bytes. Old line (commit a82c2e9):
#if 0
    ColLocal* centers;           // 0x1c local tri centres
#endif
    Vec3* centers;               // 0x1c local tri centres
    BoundsTree* root;            // 0x20
    int pad24;
    ColModel(void* mesh, int x);                      // 0x419f30
    ColModel(void* mesh, int a, int b);               // 0x41a890
    ~ColModel();                 // 0x41b190
    void ClearInts();            // 0x41b250
    void Transform(float* m, float* t); // 0x41b270
    void FreeVerts();            // 0x41b530
    void ComputeSel();           // 0x41b590
    void BuildTree(int minTris); // 0x41b730
};
// 2026-12-24 (iteration 340): ColNode was the BoundsTree. Previous lines: commit a8c87605.


// 2026-12-15 (iteration 218): ColOwner (pad[0x124] + ColMeshList meshes at 0x124, At 0x4a6800) is the ModelObject (include/model_object.h): the collision part. Old text:
#if 0
struct ColMeshList { void* At(int i); };            // 0x4a6800
struct ColOwner { char pad[0x124]; ColMeshList meshes; };
#endif
// Base of ColHolder: owns the model; its constructor clears the flag, and once it has run the derived
// constructor is in EH state 0 (unwind calls ~ColPtr 0x41b990).
// 2026-12-15 (iteration 219, EH findings B): the original's ColHolder ctors and ~ColPtr 0x41b990 unwind state 0 destroys an empty-destructor object at
// this+4 (not a base at this+0): the 0x30 bytes after `p` (f[11], flag) are one member, ColBox, whose inline constructor clears the flag. The old text:
#if 0
struct ColPtrBase { ~ColPtrBase() {} };
struct ColPtr : ColPtrBase {
    ColModel* p;
    int f[11];
    char flag;
    ColPtr() : flag(0) {}
    ~ColPtr();                   // 0x41b990
};
#endif
// 2026-12-19 (iteration 274): ColBox is the SceneBounds (include/scene_object.h): the ColHolder constructors copy the collision mesh's
// bounds (MeshModel::bounds, the first 0x30 bytes of the mesh node) into it, the inline constructor clears its flags byte and the empty
// destructor is the state-0 unwind at this+4; StageSign::Step 0x40a850 and Car::CollectNearbyGeometry / CollideWithCar read its corners
// a / b (holder + 4 / + 0x10) as the body's local box (the U40A850Box / M2_Box views). Old text:
#if 0
struct ColBox {
    int f[11];
    char flag;
    ColBox() : flag(0) {}
    ~ColBox() {}
};
#endif
// ColPtr is gone as a base: the original's ctors and the destructor 0x41b990 are one class (state 0 = the member at +4), named ColHolder.
#if 0
struct ColPtr {
    ColModel* p;
    ColBox box;                  // 0x04
    ~ColPtr();                   // 0x41b990
};
struct ColHolder : ColPtr {      // 0x34 bytes
#endif
struct ColHolder {      // 0x34 bytes
    ColModel* p;
#if 0 // 2026-12-19 (iteration 274): the SceneBounds (see above). Old line:
    ColBox box;                  // 0x04
#endif
    SceneBounds box;             // 0x04: the collision mesh's bounds (a / b = local box corners)
    ~ColHolder();                // 0x41b990
#if 0 // 2026-12-15 (iteration 218): ColOwner is ModelObject
    ColHolder(ColOwner* o, int);                          // 0x41b7f0
    ColHolder(ColOwner* o, int a, int b);                 // 0x41b8c0
#endif
    ColHolder(ModelObject* o, int);                          // 0x41b7f0
    ColHolder(ModelObject* o, int a, int b);                 // 0x41b8c0
    // 2026-12-15 (iteration 239): was BodyAttachRef::Update (include/unk_41b9e0.h); the Stage constructor calls it on its collision holders.
    void Update();                                           // 0x41b9e0: frees the model's local vertex / centre arrays
};
#endif
