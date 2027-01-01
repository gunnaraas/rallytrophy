// The collision triangles, the tree of their boxes and the collector for sphere queries.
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
    int* e[3];                   // 0x34 marks shared by neighbours: Cast sweeps each edge once
    // The triangle's lowest / highest coordinate on an axis (0 x, 1 y, 2 z), through the vertex numbers packed in sel.
    float Low(int axis) const { return v[(sel >> (axis * 4)) & 3]->position[axis]; }
    float High(int axis) const { return v[(sel >> (axis * 4 + 2)) & 3]->position[axis]; }
};
struct ColModel;                 // the collision model (include/col_model.h): vertices, triangles and the tree
// A node of the box tree.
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
// The collision triangles that a query has collected.
struct TriCollector {
    TriCollector() { limit = 0x11; }
    std::vector<Tri*> hits;      // 0x00 (pad,first,last,end); reserve(0x400) by the Car and ViewManager ctors
    Tri* head;                   // 0x10
    Vec3 mn, mx;                 // 0x14, 0x20
    SceneSphere* sphere;         // 0x2c: the query sphere (Stage::CollectNearSphere / CollectInSphere fill the triangle list)
    int limit;                   // 0x30: only triangles with a surface number below this are collected
    // The setters of a query. Some callers write the members directly.
    // Makes room for n triangles.
    void Reserve(unsigned int n) { hits.reserve(n); }
    void SetSphere(SceneSphere* s) { sphere = s; }
    void SetLimit(int n) { limit = n; }
    // Empties the query for the usual surface limit.
    void Reset() { hits.clear(); SetLimit(0x11); }
    void Reset(int n) { hits.clear(); SetLimit(n); }   // RainEffect asks for 0xf
    // Must copy number by number for the match.
    void SetBox(const Vec3& lo, const Vec3& hi)
    {
        mn.x = lo.x;
        mn.y = lo.y;
        mn.z = lo.z;
        mx.x = hi.x;
        mx.y = hi.y;
        mx.z = hi.z;
    }
    // Casts a sphere of radius r from org along dir against the triangles; returns the fraction of dir at the first hit
    // (1.0: none), the contact in outPt and the normal in outN.
    float Cast(float r, Vec3* org, Vec3* dir, Vec3* outPt, Vec3* outN); // 0x418b90
    // One axis of the box test of Gather.
    bool Overlaps(const Tri* t, int axis) { return !(t->High(axis) < mn[axis]) && t->Low(axis) <= mx[axis]; }
    void Walk(BoundsNode* n);      // 0x418760
    void Gather(ColModel* m);     // 0x418a70
    float Closest(float r, Vec3* pos, Vec3* out, Vec3* nrm);                              // 0x4193a0
    // Counts the triangles that face pos within r; direction gets the unit sum toward pos; point, normal and surf
    // describe the first one.
    int Contact(float r, Vec3* pos, Vec3* direction, Vec3* point, Vec3* normal, int* surf);     // 0x419770
    // As Contact, over the list that the last Cast or Closest left.
    int ContactList(float r, Vec3* pos, Vec3* direction, Vec3* point, Vec3* normal, int* surf); // 0x419be0
};
#endif
