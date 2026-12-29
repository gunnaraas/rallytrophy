// MeshSet (0x20 bytes): the interpolated mesh set of the car's animated parts (wipers, driver arms, gear lever) and the Stage's roaming animal.
#ifndef MESH_SET_H
#define MESH_SET_H
#include "model_object.h"
// Interpolated mesh set (0x20 bytes): ctor 0x401c10, dtor 0x401c30, loader 0x401cf0, Interp 0x4021b0.
// Its key points are Vec3 (12 bytes, empty destructor 0x402c90): MeshSet::Load allocates them with `new Vec3[frames]` and copies
// vertex positions / normals with Vec3::operator=.
struct MeshElem; // defined in its only user, src/mesh_set.cpp
class MeshSet {
public:
    MeshSet();                         // 0x401c10
    ~MeshSet();                        // 0x401c30 (out-of-line, non-virtual)
    void Interp(float t);              // 0x4021b0
    void Load(class ModelFile* file);  // 0x401cf0: the frameNN parts of a loaded model (include/model_file.h)
    ModelObject* GetOwner() const { return owner; } // an inline site of the originals' string budgets
    int loop;                          // 0x00
    int frames;                        // 0x04
    int count;                         // 0x08
    // owner is the animation's model-part object (MeshSet::Load copies the first frame part; Stage::LoadAnimal sets its lightMask and
    // flags its materials; Interp copies `position` to its position).
    ModelObject* owner;                // 0x0c
    MeshElem* elems;                   // 0x10
    Vec3 position;                     // 0x14
};
#endif
