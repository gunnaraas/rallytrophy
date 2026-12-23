// Collision triangle tree and sphere-query collector (0x418570-0x419be0). Layouts inferred from pseudocode.
#ifndef UNK_418570_H
#define UNK_418570_H
#include <vector>
#include "scene_object.h"

struct TVert { int pad; float x, y, z; };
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
    float c[3];                  // 0x00 bounding sphere centre
    float r;                     // 0x0c
    short id;                    // 0x10
    unsigned short sel;          // 0x12: packed min/max vertex index per axis
    Tri* next;                   // 0x14
    Vec3 n;                      // 0x18 plane normal
    float d;                     // 0x24 plane distance
    TVert* v[3];                 // 0x28
    int* e[3];                   // 0x34 shared edge cells (generation marks)
};
struct TriMesh;
struct TriNode {                 // BVH node
    float mn[3], mx[3];
    TriNode* child;              // 0x18
    TriNode* sibling;            // 0x1c
    int count;                   // 0x20
    short* idx;                  // 0x24
    void Init();                 // 0x4182e0
    void Free();                 // 0x418300
    void FitAll(TriMesh* m);     // 0x418570 (calls Fit2 0x418430 per node)
    void Fit2(TriMesh* m);       // 0x418430
    void FitBox(TriMesh* m);     // 0x4185b0
    TriNode* Ctor();             // 0x4186b0
    void Dtor();                 // 0x4186c0
    bool Build(TriMesh* m); // 0x4186e0
};
struct TriMesh { int pad0; int count; char pad[0x10]; Tri* tris; char pad2[4]; TriNode* root; };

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
// IntVector in include/unk_481390.h). Defined at the end of src/unk_418760.cpp.
class TriVector : public std::vector<Tri*> {
public:
    iterator Erase(iterator first, iterator last);
    void Reserve(unsigned int n);
    // 2026-12-19 (iteration 275): was TriCollector::InsN (below); the vector's own member, as PlayerVector::Insert.
    void Insert(iterator pos, unsigned int n, Tri* const& x); // the shared fill-insert instance (0x4bc680), out of line
};
struct TriCollector {
    TriCollector() { limit = 0x11; }
    TriVector hits;              // 0x00 (pad,first,last,end); reserve(0x400) by the Car and ViewManager constructors
    Tri* head;                   // 0x10
    // 2026-12-22 (iteration 309): the box corners are Vec3 (was `float mn[3], mx[3];`: commit ce65cf7e); PlaceAt and CollectNearbyGeometry are exact with it.
    Vec3 mn, mx;                 // 0x14, 0x20
    SceneSphere* sphere;         // 0x2c: the swept sphere (Stage::Collect fills the triangle list)
    int limit;                   // 0x30
    // 2026-12-22 (iteration 308): the setters of a query, used by every function that fills one (UpdatePose, PlaceAt,
    // CollectNearbyGeometry, UpdateAnimal, StageSign::Step): the stores go through `this`, which gives the alias edges that place the `limit = 0x11` store as in the original (NOTES iterations 307 and 308).
    void SetSphere(SceneSphere* s) { sphere = s; }
    void SetBox(const Vec3& lo, const Vec3& hi) { mn = lo; mx = hi; }
    float Cast(float r, float* org, float* dir, float* outPt, float* outN); // 0x418b90 (was SweepQuery::Cast)
    void Walk(TriNode* n);       // 0x418760
#if 0 // 2026-12-19 (iteration 275): the insert is TriVector::Insert (called on hits, at offset 0 of the collector). Old line:
    void InsN(Tri** pos, int n, Tri** x); // 0x4bc680: vector<Tri*>::_Insert_n (thiscall, out-of-line instantiation)
#endif
    void Gather(TriMesh* m);     // 0x418a70
    float Closest(float r, float* pos, float* out, float* nrm);                          // 0x4193a0
    int Contact(float r, Vec3* pos, float* a, float* b, float* c, int* surf);            // 0x419770
    int ContactList(float r, Vec3* pos, float* a, float* b, float* c, int* surf);        // 0x419be0
};
#endif
