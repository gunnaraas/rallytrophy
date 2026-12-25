// 2026-12-14 (iteration 174): merged unk_418570.cpp (TriNode 0x418570..0x4186e0) back in. Evidence: BoundsNode (0x4182e0 ctor, 0x418300 dtor, 0x418430) and TriNode are one class: unk_418570.h declares TriNode::Init/Free/Fit2 at exactly these addresses, TriNode::Ctor 0x4186b0/Dtor 0x4186c0 call them (call sites 0x4186b3/0x4186d1) and FitAll 0x418570 calls Fit2; one segment 0x4182d1..0x418750.
// Formerly src/unk_4182e0.cpp.
// 2026-12-14 (iteration 173): segment 0x4182d1..0x418750 (same TU as TriNode in unk_418570.cpp, pair 0x418750 area); kept apart.
#include "animal_path.h"
#include <string>
#include <stdlib.h>
#include <math.h>
#include "rallytrophy.h"
#include "race.h"
#include "tri_collector.h"
#include "scene_object.h"
// 0x417540: per-player update of the roaming animal (picks a path record near the player, walks it, drops a hit sphere).
#include "animal_trace.h"
#include "x87_cross.h"
// Collision triangle tree and sphere-query collector (0x418570-0x419be0).
// 2026-12-14 (iteration 173): segment 0x4182d1..0x418750 only (TriNode); TriCollector/SweepQuery moved to unk_418760.cpp.
// BoundsNode (0x4182e0..0x418430), split off stage_animals.cpp.
int g_minSplitTriangles = 5;  // 0x4f6048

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
// History: analysis/history/stage_animals.md
int BoundsNode::PartitionAxis(int axis, const TriMesh* mesh)
{
    int sh = axis * 4;
    float mid = (max[axis] + min[axis]) * 0.5f;
    int n = 0;
    int i = count;
    Tri* tris = mesh->tris;
    if (i > 0) {
        short* idxs = indices;
        int left = i;
        for (int j = 0; left; left--, j++) {
            int idx = idxs[j];
            const Tri& t = tris[idx];
            TVert* v = t.v[(t.sel >> sh) & 3];
            if (v->position[axis] > mid) {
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
// History: analysis/history/stage_animals.md
bool BoundsNode::Split(const TriMesh* mesh)
{
    if (count < g_minSplitTriangles)
        return false;
    Vec3 ext;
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
void BoundsNode::FitAll(const TriMesh* m)
{
    BoundsNode* n = this;
    do {
        n->FitBox(m);
        n->Split(m);
        if (n->left != 0) {
            n->left->FitAll(m);
        }
        n = n->right;
    } while (n != 0);
}

// Fits the node box around the vertices of the triangles in its index list.
// FUNCTION: RALLYTROPHY 0x4185b0
void BoundsNode::FitBox(const TriMesh* m)
{
    Tri* tris = m->tris;
    TVert* first = tris[indices[0]].v[0];
    min.x = first->position.x;
    min.y = first->position.y;
    min.z = first->position.z;
    max.x = first->position.x;
    max.y = first->position.y;
    max.z = first->position.z;
    for (int i = 0; i < count; i++) {
        Tri* t = &tris[indices[i]];
        for (int k = 0; k < 3; k++) {
            TVert* v = t->v[k];
            if (v->position.x < min.x) {
                min.x = v->position.x;
            } else if (v->position.x > max.x) {
                max.x = v->position.x;
            }
            if (v->position.y < min.y) {
                min.y = v->position.y;
            } else if (v->position.y > max.y) {
                max.y = v->position.y;
            }
            if (v->position.z < min.z) {
                min.z = v->position.z;
            } else if (v->position.z > max.z) {
                max.z = v->position.z;
            }
        }
    }
}

// 2026-12-24 (iteration 340): the original wrote a constructor and a destructor (their users are new and delete expressions, 0x41b730 and 0x41b190).
// FUNCTION: RALLYTROPHY 0x4186b0
BoundsTree::BoundsTree()
{
}

// FUNCTION: RALLYTROPHY 0x4186c0
BoundsTree::~BoundsTree()
{
    delete[] indices;
}

// FUNCTION: RALLYTROPHY 0x4186e0
bool BoundsTree::Build(const TriMesh* m)
{
    int n = m->count;
    count = n;
    short* p = (short*)operator new(n * 2);
    indices = p;
    int i = 0;
    if (0 < n) {
        do {
            *p = (short)i;
            i++;
            p++;
        } while (i < n);
    }
    FitAll(m);
    return left != 0;
}

