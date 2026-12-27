// Collision model (0x419f30 ctor family) and its helpers 0x41b190-0x41b990. Layout inferred from pseudocode.
#ifndef COL_MODEL_H
#define COL_MODEL_H
#include <math.h>
#include "scene_object.h"
#include "model_object.h"
#include "tri_collector.h"

// The element types are TVert and Tri (include/tri_collector.h): their implicit constructor and destructor are the ones the array
// new / delete of the original call (0x490ad0, 0x402c90).

struct MeshModel;                 // include/mesh_model.h
struct ColModel {
    int nVerts;                  // 0x00
    int nTris;                   // 0x04
    int nInts;                   // 0x08
    int* ints;                   // 0x0c
    TVert* verts;                // 0x10 local
    TVert* wverts;               // 0x14 world
    Tri* tris;                   // 0x18
    // The centres are Vec3: both constructors allocate them with the eh vector constructor iterator (element size 0xc, ctor 0x490ad0 /
    // dtor 0x402c90, the folded empty Vec3() / ~Vec3()), ~ColModel 0x41b190 / FreeVerts 0x41b530 free them the same way, the box
    // constructor 0x41a890 copies a centre with Vec3's user operator= (x and y loaded ahead) and Transform 0x41b270 reads each as a
    // 3-float point.
    Vec3* centers;               // 0x1c local tri centres
    BoundsTree* root;            // 0x20
    int valid;
    ColModel(MeshModel* mesh, int x);                    // 0x419f30
    ColModel(MeshModel* mesh, int a, int b);              // 0x41a890
    ~ColModel();                 // 0x41b190
    void ClearInts();            // 0x41b250
    void Transform(const SceneTransform& m, const Vec3& t); // 0x41b270
    void FreeVerts();            // 0x41b530
    void ComputeSel();           // 0x41b590
    void BuildTree(int minTris); // 0x41b730
};
// Owns a collision model. 0x04 is a member with an empty destructor (EH state 0 of the constructors and of the destructor 0x41b990):
// the constructors copy the collision mesh's bounds (MeshModel::bounds, the first 0x30 bytes of the mesh node) into it.
// StageSign::Step 0x40a850 and Car::CollectNearbyGeometry / CollideWithCar read its corners a / b as the body's local box.
struct ColHolder {      // 0x34 bytes
    ColModel* model;
    SceneBounds box;             // 0x04: the collision mesh's bounds (a / b = local box corners)
    ~ColHolder();                // 0x41b990
    ColHolder(ModelObject* o, int);                          // 0x41b7f0
    ColHolder(ModelObject* o, int a, int b);                 // 0x41b8c0
    // Called by the Stage constructor on its collision holders.
    void Update();                                           // 0x41b9e0: frees the model's local vertex / centre arrays
};
#endif
