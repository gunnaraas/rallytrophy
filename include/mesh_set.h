// MeshSet (0x20 bytes): the interpolated mesh set of the car's animated parts (wipers, driver arms, gear lever) and the Stage's roaming animal.
// 2026-12-15 (iteration 239): moved here from include/unk_4018f0.h (which includes this header at the old place) so the Car
// (include/unk_45e480.h, its OwnedSet members) can use the class.
#ifndef MESH_SET_H
#define MESH_SET_H
#include "model_object.h"
// Interpolated mesh set (0x20 bytes): ctor 0x401c10, dtor 0x401c30, loader 0x401cf0, SetAngle 0x4021b0.
// 2026-12-15 (iteration 228): was named MeshVec, which unk_4b83a0.h (include/unk_4af950.h) uses for a std::vector<EntryMesh*>; renamed. Old lines:
#if 0
struct MeshVec { float f[3]; ~MeshVec() {} };      // empty dtor 0x402c90
struct MeshElem { float* dst; MeshVec* a; MeshVec* b; }; // dst: 6 floats (position, normal) written by the spline
#endif
// 2026-12-17 (iteration 254): MeshPoint is Vec3 (12 bytes x / y / z with the empty destructor 0x402c90; MeshSet::Load allocates the keys
// with `new Vec3[frames]` and copies vertex positions / normals with Vec3::operator=). Old lines:
#if 0
struct MeshPoint { float f[3]; ~MeshPoint() {} };  // empty dtor 0x402c90
struct MeshElem { float* dst; MeshPoint* a; MeshPoint* b; }; // dst: 6 floats (position, normal) written by the spline
#endif
struct MeshElem { float* dst; Vec3* positions; Vec3* normals; }; // dst: 6 floats (position, normal) written by the spline; a / b: per-frame keys
class MeshSet {
public:
    MeshSet();                         // 0x401c10
    ~MeshSet();                        // 0x401c30 (out-of-line, non-virtual)
    void Interp(float t);              // 0x4021b0
    void Load(class ModelFile* file);  // 0x401cf0: the frameNN parts of a loaded model (include/model_file.h)
    ModelObject* GetOwner() const { return owner; } // 2026-12-24 (iteration 340): an inline site of the originals' string budgets
    int loop;                          // 0x00
    int frames;                        // 0x04
    int count;                         // 0x08
    // 2026-12-15 (iteration 228): owner is the animation's model-part object (MeshSetLoader::Load copies the first frame part; PropStage::Load sets its id and
    // flags its materials; Interp writes its position at +0x14); was `struct Owner { virtual ~Owner(); }* owner;`.
#if 0
    struct Owner { virtual ~Owner(); }* owner; // 0x0c
#endif
    ModelObject* owner;                // 0x0c
    MeshElem* elems;                   // 0x10
#if 0
    MeshVec tint;                      // 0x14
#endif
#if 0 // 2026-12-17 (iteration 254): MeshPoint is Vec3
    MeshPoint tint;                      // 0x14
#endif
    Vec3 position;                     // 0x14
};
#endif
