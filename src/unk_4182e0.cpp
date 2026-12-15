// BoundsNode (0x4182e0..0x418430), split off unk_416f30.cpp.
extern int DAT_004f6048;
extern float DAT_004e138c;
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
BoundsNode::~BoundsNode()
{
    NodeTag0 g;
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
    if (count < DAT_004f6048)
        return false;
    ScenePoint ext;
    ext = *(const ScenePoint*)max;
    ext -= *(const ScenePoint*)min;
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
