// ColModel, the collision model of a mesh, and ColHolder, which owns one.
#ifndef COL_MODEL_H
#define COL_MODEL_H
#include <math.h>
#include "scene_object.h"
#include "model_object.h"
#include "tri_collector.h"


struct MeshModel;                 // include/mesh_model.h
struct ColModel {
    int nVerts;                  // 0x00
    int nTris;                   // 0x04
    int nInts;                   // 0x08
    int* ints;                   // 0x0c
    TVert* verts;                // 0x10 local
    TVert* wverts;               // 0x14 world
    Tri* tris;                   // 0x18
    // `centers` must stay an array of Vec3 for the match.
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
// Owns a collision model. The constructors copy the bounds of the collision mesh (MeshModel::bounds, the first 0x30
// bytes of the mesh node) into `box`. StageSign::Step 0x40a850 and Car::CollectNearbyGeometry / CollideWithCar read its
// corners min and max as the body's local box.

struct ColHolder {      // 0x34 bytes
    ColModel* model;
    SceneBounds box;             // 0x04: the collision mesh's bounds (min / max = local box corners)
    ~ColHolder();                // 0x41b990
    ColHolder(ModelObject* o, int);                          // 0x41b7f0
    ColHolder(ModelObject* o, int a, int b);                 // 0x41b8c0
    // Called by the Stage constructor on its collision holders.
    void Update();                                           // 0x41b9e0: frees the model's local vertex / centre arrays
};
#endif
