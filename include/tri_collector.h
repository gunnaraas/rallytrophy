// Collision triangle tree and sphere-query collector (0x418570-0x419be0). Layouts inferred from pseudocode.
// Formerly include/unk_418570.h.
#ifndef TRI_COLLECTOR_H
#define TRI_COLLECTOR_H
#include <vector>
#include "scene_object.h"

struct TVert { int pad; Vec3 position; }; // 2026-12-24 (iteration 340): was three floats
// 2026-12-15 (iteration 233): Tri and CTri (include/unk_41ca70.h) are one triangle record; Tri now has CTri's fields (c / n / d / e).
// Old text:
#if 0
struct Tri {                     // 0x40 bytes
    float cx, cy, cz, r;         // bounding sphere
    short id;                    // 0x10
    unsigned short sel;          // 0x12: packed min/max vertex index per axis
    Tri* next;                   // 0x14
    float nx, ny, nz;            // 0x18 plane normal
    char pad[0x28 - 0x24];
    TVert* v[3];                 // 0x28
    char pad2[0x40 - 0x34];
};
#endif
struct Tri {                     // collision triangle, 0x40 bytes
    SceneSphere circle;          // 0x00: circumcircle of the corners as a sphere (2026-12-25, iteration 355: was float c[3], r; commit 97095b5e)
    // 2026-12-24 (iteration 342): was id; the surface of the triangle's material (Sprite::surfaceId).
    short surfaceId;             // 0x10
    unsigned short sel;          // 0x12: packed min/max vertex index per axis
    Tri* next;                   // 0x14
    Vec3 n;                      // 0x18 plane normal
    float d;                     // 0x24 plane distance
    TVert* v[3];                 // 0x28
    int* e[3];                   // 0x34 shared edge cells (generation marks)
    // 2026-12-23 (iteration 324): the triangle's lowest / highest coordinate on an axis (0 x, 1 y, 2 z), through the vertex numbers packed in sel.
    float Low(int axis) const { return v[(sel >> (axis * 4)) & 3]->position[axis]; }
    float High(int axis) const { return v[(sel >> (axis * 4 + 2)) & 3]->position[axis]; }
};
struct ColModel;                 // the collision model (include/col_model.h): vertices, triangles and the tree
// 2026-12-24 (iteration 340): TriNode was a second view of BoundsNode (child = left, sibling = right, Init / Free / Fit2 = constructor / destructor / Split) and of the tree
// class derived from it (Ctor, Dtor, Build). Previous lines: commit a8c87605.
// 2026-12-15 (iteration 219, EH findings B): BoundsNode has no tag base: the original's unwind state 0 destroys the object at this+0 and state 1
// the one at this+0xc, i.e. the box corners min / max (ScenePoint, empty destructor; the dtor's own cast `*(const ScenePoint*)max` shows the type).
// The old class head and corner declarations:
#if 0
class BoundsNode : NodeTag {                         // 0x28 bytes: min/max box, two children, triangle index list
#endif
class BoundsNode {                         // 0x28 bytes: min/max box, two children, triangle index list
public:
    BoundsNode();                          // 0x4182e0 (zeroes 0x18..0x27)
    ~BoundsNode();                         // 0x418300 (frees both children)
    int PartitionAxis(int axis, const ColModel* mesh); // 0x418370
    bool Split(const ColModel* mesh);               // 0x418430
#if 0
    float min[3];
    float max[3];
#endif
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
// 2026-12-25 (iteration 350): TriMesh was the ColModel. Previous line: commit 136fa465.

// 2026-12-15 (iteration 233): the one 0x34-byte sweep / collision query class: SweepQuery (include/unk_418b90.h, Cast 0x418b90),
// CarTrace (Car::vec1430 / vec1464), ViewTrace (ViewManager::buffer) and the file-local W6_Query / G2_Trace were views of it.
// Old member lines:
#if 0
struct TriCollector {
    std::vector<Tri*> hits;      // 0x00 (pad,first,last,end)
    Tri* head;                   // 0x10
    float mn[3], mx[3];          // 0x14, 0x20
    int pad2c;
    int limit;                   // 0x30
#endif
// std::vector<Tri*> with the members the original calls out of line (the shared instances: erase 0x484380, reserve 0x4bcf30; as
// IntVector in include/race.h). Defined at the end of src/tri_collector.cpp.
// 2026-12-23 (iteration 324): TriVector (Erase, Reserve, Insert) is retired: hits is a plain std::vector<Tri*>, and the original's calls to the shared
// erase and fill insert come out of clear() in Reset() and push_back() in Gather by the inline budget. Previous lines: commit 56a4a7e1.
struct TriCollector {
    TriCollector() { limit = 0x11; }
    std::vector<Tri*> hits;      // 0x00 (pad,first,last,end); reserve(0x400) by the Car and ViewManager constructors
    Tri* head;                   // 0x10
    // 2026-12-22 (iteration 309): the box corners are Vec3 (was `float mn[3], mx[3];`: commit ce65cf7e); PlaceAt and CollectNearbyGeometry are exact with it.
    Vec3 mn, mx;                 // 0x14, 0x20
    SceneSphere* sphere;         // 0x2c: the swept sphere (Stage::Collect fills the triangle list)
    int limit;                   // 0x30
    // 2026-12-22 (iteration 308): the setters of a query, used by every function that fills one (UpdatePose, PlaceAt,
    // CollectNearbyGeometry, UpdateAnimal, StageSign::Step): the stores go through `this`, which gives the alias edges that place the `limit = 0x11` store as in the original (NOTES iterations 307 and 308).
    // 2026-12-23 (iteration 324): room for n triangles (the Car constructor); one inline level down, reserve stays a call (0x4bcf30) as in the original.
    void Reserve(unsigned int n) { hits.reserve(n); }
    void SetSphere(SceneSphere* s) { sphere = s; }
    // 2026-12-23 (iteration 324): empties the query for the usual surface limit. The setter is a second inline site, which leaves clear() half of the
    // caller's share: too little for erase, which the original calls (0x484380) in Car::PlaceAt and ViewManager::UpdatePose.
    void SetLimit(int n) { limit = n; }
    void Reset() { hits.clear(); SetLimit(0x11); }
    void Reset(int n) { hits.clear(); SetLimit(n); }   // 2026-12-25 (iteration 355): RainEffect asks for 0xf; its TrackQuery was a second view of this class
    // 2026-12-25 (iteration 355): number by number (whole vectors make RainEffect::Update 3330 of 3324 bytes). Previous line: commit 97095b5e.
    void SetBox(const Vec3& lo, const Vec3& hi)
    {
        mn.x = lo.x;
        mn.y = lo.y;
        mn.z = lo.z;
        mx.x = hi.x;
        mx.y = hi.y;
        mx.z = hi.z;
    }
    // 2026-12-25 (iteration 355): the vectors are Vec3* (were float*). Contact / ContactList: direction = the sum of (pos - closest point) over the triangles,
    // normalised; point and normal = closest point and plane normal of the first one; surf its surface. Previous lines: commit 97095b5e.
    float Cast(float r, Vec3* org, Vec3* dir, Vec3* outPt, Vec3* outN); // 0x418b90 (was SweepQuery::Cast)
    // 2026-12-23 (iteration 324): one axis of the box test of Gather.
    bool Overlaps(const Tri* t, int axis) { return !(t->High(axis) < mn[axis]) && t->Low(axis) <= mx[axis]; }
    void Walk(BoundsNode* n);      // 0x418760
#if 0 // 2026-12-19 (iteration 275): the insert is TriVector::Insert (called on hits, at offset 0 of the collector). Old line:
    void InsN(Tri** pos, int n, Tri** x); // 0x4bc680: vector<Tri*>::_Insert_n (thiscall, out-of-line instantiation)
#endif
    void Gather(ColModel* m);     // 0x418a70
    float Closest(float r, Vec3* pos, Vec3* out, Vec3* nrm);                              // 0x4193a0
    int Contact(float r, Vec3* pos, Vec3* direction, Vec3* point, Vec3* normal, int* surf);     // 0x419770
    int ContactList(float r, Vec3* pos, Vec3* direction, Vec3* point, Vec3* normal, int* surf); // 0x419be0
};
#endif
