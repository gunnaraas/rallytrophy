// Collision triangle tree and sphere-query collector (0x418570-0x419be0). Layouts inferred from pseudocode.
#ifndef TRI_COLLECTOR_H
#define TRI_COLLECTOR_H
#include <vector>
#include "scene_object.h"

struct TVert { int pad; Vec3 position; };
struct Tri {                     // collision triangle, 0x40 bytes
    SceneSphere circle;          // 0x00: circumcircle of the corners as a sphere
    // The surface of the triangle's material (Sprite::surfaceId).
    short surfaceId;             // 0x10
    unsigned short sel;          // 0x12: packed min/max vertex index per axis
    Tri* next;                   // 0x14
    Vec3 n;                      // 0x18 plane normal
    float d;                     // 0x24 plane distance
    TVert* v[3];                 // 0x28
    int* e[3];                   // 0x34 shared edge cells (generation marks)
    // The triangle's lowest / highest coordinate on an axis (0 x, 1 y, 2 z), through the vertex numbers packed in sel.
    float Low(int axis) const { return v[(sel >> (axis * 4)) & 3]->position[axis]; }
    float High(int axis) const { return v[(sel >> (axis * 4 + 2)) & 3]->position[axis]; }
};
struct ColModel;                 // the collision model (include/col_model.h): vertices, triangles and the tree
// BoundsNode has no tag base: the original's unwind state 0 destroys the object at this+0 and state 1 the one at this+0xc,
// i.e. the box corners min / max (empty destructor).
class BoundsNode {                         // 0x28 bytes: min/max box, two children, triangle index list
public:
    BoundsNode();                          // 0x4182e0 (zeroes 0x18..0x27)
    ~BoundsNode();                         // 0x418300 (frees both children)
    int PartitionAxis(int axis, const ColModel* mesh); // 0x418370
    bool Split(const ColModel* mesh);               // 0x418430
    Vec3 min;
    Vec3 max;
    void FitAll(const ColModel* mesh);      // 0x418570 (boxes and splits the whole subtree)
    void FitBox(const ColModel* mesh);      // 0x4185b0
    BoundsNode* left;                      // 0x18
    BoundsNode* right;                     // 0x1c
    int count;                             // 0x20
    short* indices;                        // 0x24
};
// The tree of one mesh: the root owns the index list, the nodes below point into it.
class BoundsTree : public BoundsNode {
public:
    BoundsTree();                          // 0x4186b0
    ~BoundsTree();                         // 0x4186c0
    bool Build(const ColModel* mesh);       // 0x4186e0: false when the mesh has too few triangles to split
};
// hits is a plain std::vector<Tri*>: the original's calls to the shared erase 0x484380 and fill insert come out of clear() in Reset()
// and push_back() in Gather by the inline budget.
struct TriCollector {
    TriCollector() { limit = 0x11; }
    std::vector<Tri*> hits;      // 0x00 (pad,first,last,end); reserve(0x400) by the Car and ViewManager constructors
    Tri* head;                   // 0x10
    // Vec3: PlaceAt and CollectNearbyGeometry are exact with it.
    Vec3 mn, mx;                 // 0x14, 0x20
    SceneSphere* sphere;         // 0x2c: the swept sphere (Stage::Collect fills the triangle list)
    int limit;                   // 0x30
    // The setters of a query, used by every function that fills one (UpdatePose, PlaceAt,
    // CollectNearbyGeometry, UpdateAnimal, StageSign::Step): the stores go through `this`, which gives the alias edges that place the `limit = 0x11` store as in the original.
    // Room for n triangles (the Car constructor); one inline level down, reserve stays a call (0x4bcf30) as in the original.
    void Reserve(unsigned int n) { hits.reserve(n); }
    void SetSphere(SceneSphere* s) { sphere = s; }
    // Empties the query for the usual surface limit. The setter is a second inline site, which leaves clear() half of the
    // caller's share: too little for erase, which the original calls (0x484380) in Car::PlaceAt and ViewManager::UpdatePose.
    void SetLimit(int n) { limit = n; }
    void Reset() { hits.clear(); SetLimit(0x11); }
    void Reset(int n) { hits.clear(); SetLimit(n); }   // RainEffect asks for 0xf
    // Number by number (whole vectors make RainEffect::Update 3330 of 3324 bytes).
    void SetBox(const Vec3& lo, const Vec3& hi)
    {
        mn.x = lo.x;
        mn.y = lo.y;
        mn.z = lo.z;
        mx.x = hi.x;
        mx.y = hi.y;
        mx.z = hi.z;
    }
    // Contact / ContactList: direction = the sum of (pos - closest point) over the triangles,
    // normalised; point and normal = closest point and plane normal of the first one; surf its surface.
    float Cast(float r, Vec3* org, Vec3* dir, Vec3* outPt, Vec3* outN); // 0x418b90
    // One axis of the box test of Gather.
    bool Overlaps(const Tri* t, int axis) { return !(t->High(axis) < mn[axis]) && t->Low(axis) <= mx[axis]; }
    void Walk(BoundsNode* n);      // 0x418760
    void Gather(ColModel* m);     // 0x418a70
    float Closest(float r, Vec3* pos, Vec3* out, Vec3* nrm);                              // 0x4193a0
    int Contact(float r, Vec3* pos, Vec3* direction, Vec3* point, Vec3* normal, int* surf);     // 0x419770
    int ContactList(float r, Vec3* pos, Vec3* direction, Vec3* point, Vec3* normal, int* surf); // 0x419be0
};
#endif
