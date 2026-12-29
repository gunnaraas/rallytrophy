#include "animal_path.h"
#include <string>
#include <stdlib.h>
#include <math.h>
#include "rallytrophy.h"
#include "race.h"
#include "tri_collector.h"
#include "scene_object.h"
#include "col_model.h"
#include "animal_trace.h"
#include "x87_cross.h"
// Collision triangle tree (BoundsNode, 0x4182e0..0x418430, and BoundsTree, 0x418570..0x4186e0).
int g_minSplitTriangles = 5;  // 0x4f6048: a node with fewer triangles is not split

extern Tri* g_walkTriangles;  // 0x508500

// FUNCTION: RALLYTROPHY 0x4182e0
BoundsNode::BoundsNode()
{
    left = 0;
    right = 0;
    count = 0;
    indices = 0;
}

// FUNCTION: RALLYTROPHY 0x418300
// The unwind states 0/1 of the child deletes are the min / max members.
BoundsNode::~BoundsNode()
{
    if (left)
        delete left;
    if (right)
        delete right;
}

// Moves the triangles whose selected vertex lies above the box midpoint on `axis` to the front and returns their number.
// FUNCTION: RALLYTROPHY 0x418370
// No hand-walked pointers: one `short* idxs = indices;` and a plain swap of idxs[j] with idxs[n].
// History: analysis/history/stage_animals.md
int BoundsNode::PartitionAxis(int axis, const ColModel* mesh)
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
// Splits the node along its longest axis, or along the next one if that leaves fewer than two triangles on a side; false if none works.
// Early `return false` first, `while (1)` with plain ++/compares, Vec3 ext declared then assigned (`ext = max; ext -= min;`),
// and `axis = 1` before `ext.x = ext.y`.
// History: analysis/history/stage_animals.md
bool BoundsNode::Split(const ColModel* mesh)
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
void BoundsNode::FitAll(const ColModel* m)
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
void BoundsNode::FitBox(const ColModel* m)
{
    Tri* tris = m->tris;
    TVert* first = tris[indices[0]].v[0];
    min = first->position;
    max = first->position;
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

// The original wrote a constructor and a destructor (their users are new and delete expressions, 0x41b730 and 0x41b190).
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
bool BoundsTree::Build(const ColModel* m)
{
    int n = m->nTris;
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

