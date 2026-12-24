// 2026-12-14 (iteration 174): merged unk_418570.cpp (TriNode 0x418570..0x4186e0) back in. Evidence: BoundsNode (0x4182e0 ctor, 0x418300 dtor, 0x418430) and TriNode are one class: unk_418570.h declares TriNode::Init/Free/Fit2 at exactly these addresses, TriNode::Ctor 0x4186b0/Dtor 0x4186c0 call them (call sites 0x4186b3/0x4186d1) and FitAll 0x418570 calls Fit2; one segment 0x4182d1..0x418750.
// 2026-12-14 (iteration 173): segment 0x4182d1..0x418750 (same TU as TriNode in unk_418570.cpp, pair 0x418750 area); kept apart.
#include "unk_416f30.h"
#include <string>
#include <stdlib.h>
#include <math.h>
#include "rallytrophy.h"
#include "unk_481390.h"
#include "unk_418570.h"
#include "scene_object.h"
// 0x417540: per-player update of the roaming animal (picks a path record near the player, walks it, drops a hit sphere).
#include "unk_417540.h"
#include "x87_cross.h"
// Collision triangle tree and sphere-query collector (0x418570-0x419be0).
// 2026-12-14 (iteration 173): segment 0x4182d1..0x418750 only (TriNode); TriCollector/SweepQuery moved to unk_418760.cpp.
// BoundsNode (0x4182e0..0x418430), split off unk_416f30.cpp.
extern int g_minSplitTriangles;  // 0x4f6048
extern float DAT_004e138c;

extern "C" void* fun_004c1276(int bytes);
extern "C" void fun_004bd000(void* p);
extern "C" float fun_004b3800(float* p, float* org, float* e1, float* e2, float* out); // closest point on triangle, returns dist^2
float TriClosest4b(float* p, float* org, float* e1, float* e2, float* out); // C++ linkage: may throw, unlike the extern "C" original name
#pragma comment(linker, "/alternatename:?TriClosest4b@@YAMPAM0000@Z=_fun_004b3800")
#pragma comment(linker, "/alternatename:?SweepSphereEdge@@YADPAM0M0000@Z=_fun_004b4090")
extern float DAT_004e134c, DAT_004e1348;
extern Tri* g_walkTriangles;  // 0x508500
struct V3p { float x, y, z; };
// 2026-12-15 (iteration 230): V3Diff was declared and never used here (its Sub is Vec3::operator- 0x414330); retired:
#if 0
struct V3Diff { float x, y, z; float* Sub(float* out, const float* o) const; }; // 0x414330
#endif

// FUNCTION: RALLYTROPHY 0x4182e0
BoundsNode::BoundsNode()
{
    left = 0;
    right = 0;
    count = 0;
    indices = 0;
}

// FUNCTION: RALLYTROPHY 0x418300
// The empty-destructor local shifts the unwind state of the child deletes to 1, as in the original.
// 2026-12-15 (iteration 219): no local any more: the unwind states 0/1 are the min / max members (ScenePoint), see include/unk_416f30.h.
BoundsNode::~BoundsNode()
{
    if (left)
        delete left;
    if (right)
        delete right;
}

// Moves the triangles whose selected vertex lies above the box midpoint on `axis` to the front.
// FUNCTION: RALLYTROPHY 0x418370
// No hand-walked pointers: one `short* idxs = indices;` and a plain swap of idxs[j] with idxs[n].
// History: analysis/history/unk_416f30.md
int BoundsNode::PartitionAxis(int axis, const TriMesh* mesh)
{
    int sh = axis * 4;
    float mid = (max[axis] + min[axis]) * DAT_004e138c;
    int n = 0;
    int i = count;
    Tri* tris = mesh->tris;
    if (i > 0) {
        short* idxs = indices;
        int left = i;
        for (int j = 0; left; left--, j++) {
            int idx = idxs[j];
            const Tri& t = tris[idx];
            const TVert* v = t.v[(t.sel >> sh) & 3];
            if ((&v->x)[axis] > mid) {
                idxs[j] = idxs[n];
                idxs[n] = idx;
                n++;
            }
        }
    }
    return n;
}


// FUNCTION: RALLYTROPHY 0x418430
// Early `return false` first, `while (1)` with plain ++/compares, ScenePoint ext declared then assigned (`ext =
// max; ext -= min;`),
// and `axis = 1` before `ext.x = ext.y`.
// History: analysis/history/unk_416f30.md
bool BoundsNode::Split(const TriMesh* mesh)
{
    if (count < g_minSplitTriangles)
        return false;
    ScenePoint ext;
    ext = max;
    ext -= min;
    int axis = 0;
    if (ext.y > ext.x) {
        axis = 1;
        ext.x = ext.y;
    }
    if (ext.z > ext.x)
        axis = 2;
    int tries = 0;
    int n;
    while (1) {
        n = PartitionAxis(axis, mesh);
        if (n > 1 && n < count - 1)
            break;
        axis++;
        if (axis > 2)
            axis = 0;
        tries++;
        if (tries >= 3)
            return false;
    }
    left = new BoundsNode;
    right = new BoundsNode;
    left->indices = indices;
    left->count = n;
    right->indices = indices + n;
    right->count = count - n;
    return true;
}


// FUNCTION: RALLYTROPHY 0x418570
void TriNode::FitAll(TriMesh* m)
{
    TriNode* n = this;
    do {
        n->FitBox(m);
        n->Fit2(m);
        if (n->child != 0) {
            n->child->FitAll(m);
        }
        n = n->sibling;
    } while (n != 0);
}

// Fits the node box around the vertices of the triangles in its index list.
// FUNCTION: RALLYTROPHY 0x4185b0
void TriNode::FitBox(TriMesh* m)
{
    Tri* tris = m->tris;
    TVert* first = tris[idx[0]].v[0];
    mn[0] = first->x;
    mn[1] = first->y;
    mn[2] = first->z;
    mx[0] = first->x;
    mx[1] = first->y;
    mx[2] = first->z;
    for (int i = 0; i < count; i++) {
        Tri* t = &tris[idx[i]];
        for (int k = 0; k < 3; k++) {
            TVert* v = t->v[k];
            if (v->x < mn[0]) {
                mn[0] = v->x;
            } else if (v->x > mx[0]) {
                mx[0] = v->x;
            }
            if (v->y < mn[1]) {
                mn[1] = v->y;
            } else if (v->y > mx[1]) {
                mx[1] = v->y;
            }
            if (v->z < mn[2]) {
                mn[2] = v->z;
            } else if (v->z > mx[2]) {
                mx[2] = v->z;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4186b0
TriNode* TriNode::Ctor()
{
    Init();
    return this;
}

// FUNCTION: RALLYTROPHY 0x4186c0
void TriNode::Dtor()
{
    fun_004bd000(idx);
    Free();
}

// FUNCTION: RALLYTROPHY 0x4186e0
bool TriNode::Build(TriMesh* m)
{
    int n = m->count;
    count = n;
    short* p = (short*)fun_004c1276(n * 2);
    idx = p;
    int i = 0;
    if (0 < n) {
        do {
            *p = (short)i;
            i++;
            p++;
        } while (i < n);
    }
    FitAll(m);
    return child != 0;
}

