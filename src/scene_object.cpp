#include "rallytrophy.h"
#include "scene_object.h"
#include "fpu_control.h"
#include "unk_4b3050.h"
#include "unk_4b7a40.h"
#include "unk_4ba440.h"
#include <math.h>
#include "unk_414330.h"

typedef char SceneNodeSizeCheck[sizeof(SceneNode) == 0x124 ? 1 : -1];

extern int g_drawStamp;  // 0x502470

// 2026-12-24 (iteration 343): SceneStringView was the name itself (plain assignment is exact). Previous lines: commit 8124cf5a.

// Both work on a sub-object through its address, as the constructor's stores show (offsets of `position`, the matrices and the bounds alias).
static inline void SetZero(Vec3& v)
{
    v.x = v.y = v.z = 0;
}

static inline void ClearValid(SceneBounds& bounds) // bits 0 and 1: sphere and box are known
{
    bounds.flags &= ~3;
}

// FUNCTION: RALLYTROPHY 0x4b2830
// original: FUN_004b2830
// Evidence: ev_10517f3127cb2180a7660aaf933f4be1b46ec86260f54c5ed748a4e00f32acbc
// Member layout follows the five EH unwind states. Volatile stores preserve
// the observed initialization order; ordinary stores retain VC6 scheduling
// of the identity constant and bounds-flag mask. 0x3f800000 is float 1.0.
// 2026-12-24 (iteration 341): written with the members (was raw offsets through volatile pointers). Previous lines: commit a8c87605.
SceneNode::SceneNode()
{
    type = 0;
    id = -1;
    flags = 0;
    stamp = 0;
    next = previous = 0;
    firstChild = parent = 0;
    lastChild = 0;
    SetZero(position);
    local.SetIdentity();
    world.SetIdentity();
    SetZero(boundsA.c);
    boundsA.d = 0;
    boundsA.e = 0;
    ClearValid(boundsA);
    SetZero(boundsA.a);
    SetZero(boundsA.b);
}

// FUNCTION: RALLYTROPHY 0x4b29c0
// original: FUN_004b29c0
SceneNode::~SceneNode()
{
}

// FUNCTION: RALLYTROPHY 0x4b2a10
// original: FUN_004b2a10
SceneNode& SceneNode::CopyFrom(const SceneNode& source)
{
    name = source.name;
    type = source.type;
    flags = source.flags;
    stamp = source.stamp;
    position = source.position;
    id = source.id;
    local = source.local;
    world = source.world;
    boundsA.a = source.boundsA.a;
    boundsA.b = source.boundsA.b;
    boundsA.c = source.boundsA.c;
    boundsA.d = source.boundsA.d;
    boundsA.e = source.boundsA.e;
    boundsA.flags = source.boundsA.flags;
    return *this;
}

// FUNCTION: RALLYTROPHY 0x4b29a0
// SYMBOL: ??_GSceneNode@@UAEPAXI@Z
typedef void Generated_4b29a0();

// FUNCTION: RALLYTROPHY 0x4b2b20
// original: FUN_004b2b20
void SceneNode::Assign(const SceneNode* source)
{
    CopyFrom(*source);
}

// FUNCTION: RALLYTROPHY 0x4b2b30
// original: FUN_004b2b30
void SceneNode::AttachTo(SceneNode* target)
{
    if (target) {
        Detach();
        SceneNode* tail = target->lastChild;
        parent = target;
        next = 0;
        previous = tail;
        if (tail) {
            target->lastChild = this;
            tail->next = this;
        } else {
            target->firstChild = this;
            target->lastChild = this;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4b2b90
// original: FUN_004b2b90
void SceneNode::Detach()
{
    if (parent) {
        if (this == parent->firstChild) parent->firstChild = next;
        if (this == parent->lastChild) parent->lastChild = previous;
        if (next) next->previous = previous;
        if (previous) previous->next = next;
        next = 0;
        previous = 0;
        parent = 0;
    }
}

void __cdecl UpdateSceneWorldTransforms(SceneNode* root, void* view);

// FUNCTION: RALLYTROPHY 0x4b2c10
// original: FUN_004b2c10
void SceneNode::UpdateWorldTransforms(void* view)  // 0x4
{
    UpdateSceneWorldTransforms(this, view);
}

struct SceneViewBasis {
    unsigned char opaque[0x184];
    SceneTransform basis;
};

// FUNCTION: RALLYTROPHY 0x4b2c30
// original: FUN_004b2c30
void __cdecl UpdateSceneWorldTransforms(SceneNode* root, void* view)
{
    SceneNode* ancestors[128];
    int depth = 0;
    SceneNode* current = root;
    if (current) {
        SceneNode** top = ancestors;
        do {
            if (!(current->flags & 4)) {
                if ((current->flags & 0x10) && view) {
                    current->local = ((SceneViewBasis*)view)->basis;
                    current->world = ((SceneViewBasis*)view)->basis;
                    *(ScenePoint*)&current->world.m[12] = current->position;
                } else {
                    current->world = current->local;
                    *(ScenePoint*)&current->world.m[12] = current->position;
                    if (current->parent) {
                        current->world.Multiply(&current->parent->world);
                    }
                }
            }
            SceneNode* child = current->firstChild;
            if (child) {
                ++depth;
                *top++ = current;
                current = child;
            } else {
                current = current->next;
                if (current) continue;
                if (depth <= 0) return;
                // Original only pops one ancestor here. Preserve that exit
                // behavior when the ancestor has no following sibling.
                --depth;
                --top;
                current = (*top)->next;
            }
        } while (current);
    }
}

// FUNCTION: RALLYTROPHY 0x4b2d50
// original: FUN_004b2d50
void SceneNode::UpdateBounds()  // 0xc
{
    boundsB = boundsA;
    if (firstChild) {
        unsigned short savedWord = GetFpuControlWord();
        for (SceneNode* node = firstChild; node; node = node->next) {
            if (node->firstChild) node->UpdateBounds();
        }
        SceneSphere sphere;
        sphere.ResetPoints();
        sphere.center.x = sphere.center.y = sphere.center.z = 0;
        sphere.radius = 0;
        for (SceneNode* child = firstChild; child; child = child->next) {
            if (child->firstChild) child->AppendToSphere(&sphere);
            if (child->boundsB.flags & 2) {
                if (child->boundsB.a.x < boundsB.a.x) boundsB.a.x = child->boundsB.a.x;
                if (child->boundsB.a.y < boundsB.a.y) boundsB.a.y = child->boundsB.a.y;
                if (child->boundsB.a.z < boundsB.a.z) boundsB.a.z = child->boundsB.a.z;
                if (child->boundsB.b.x > boundsB.b.x) boundsB.b.x = child->boundsB.b.x;
                if (child->boundsB.b.y > boundsB.b.y) boundsB.b.y = child->boundsB.b.y;
                if (child->boundsB.b.z > boundsB.b.z) boundsB.b.z = child->boundsB.b.z;
            }
        }
        sphere.Build();
        boundsB.SetSphere(sphere.center, sphere.radius);
        SetFpuControlWord(savedWord);
    }
}

// FUNCTION: RALLYTROPHY 0x4b2fc0
// original: FUN_004b2fc0
void SceneNode::AppendToSphere(SceneSphere* sphere)  // 0x10
{
    for (SceneNode* child = firstChild; child; child = child->next) {
        if (child->firstChild) child->AppendToSphere(sphere);
    }
}

// FUNCTION: RALLYTROPHY 0x4b3000
// original: FUN_004b3000
// 2026-12-15 (iteration 215): was `void SceneNode::Slot5(void* renderer, void* view)`; now the typed render hook.
void SceneNode::Render(RenderDevice* device, Camera* camera)
{
}

// 2026-12-24 (iteration 344): out of line, because the linker folded it with the out-of-line DebugOverlay::DrawDebugText (0x4031e0, which holds the
// marker): LINK 6 never merges an inline body with an out-of-line one. The vtables name 0x4031e0 in slot 6.
void SceneNode::Draw(RenderDevice* device, Camera* camera, DrawQueue* queue)
{
}

// FUNCTION: RALLYTROPHY 0x4b3010
// original: FUN_004b3010
void SceneNode::SetBaked(int baked)
{
    if (baked) flags |= 4;
    else flags &= ~4;
}

// FUNCTION: RALLYTROPHY 0x4b3030
// original: FUN_004b3030
int SceneNode::IsCurrent()
{
    return stamp == g_drawStamp;
}

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
void SceneNode::UpdateBoundsFromMesh() {}
int SceneNode::CheckTriangles() { return 1; }


// 2026-12-24 (units): from here on the former src/unk_4b3050.cpp, the same object of the original (no ctype guard between them).
// 2026-12-14 (iteration 173): SpecialsMask is in the segment 0x4b2821..0x4b3460 (pair 0x4b3440) of scene_object.cpp, i.e. probably that TU; kept apart because merging
// clashes with scene_object.h's DrawContext view (class redefinition via unk_4b7a40.h). The sweep code 0x4b3470.. (pair 0x4b44a0) is unk_4b3470.cpp.

static inline int FloatBits(const float& f) { return *(const int*)&f; } // same helper as unk_4b3470.cpp
static __forceinline float Row(const ScenePoint& d, const float* m) { return d.x * m[0] + d.y * m[1] + d.z * m[2]; }
// FUNCTION: RALLYTROPHY 0x4b3050
// Why it matches (2026-12-09, iteration 118, rung 3b): VC6 ranks register candidates by their reference counts before it merges
// identical tails. The original's mask is the one that loses (stack slot, `or [esp+0x10],edi`), `end` takes ebx and node->id is hoisted
// into ebp; the old source had six `mask |= bit` statements (the flag-4 loop's case 1 is merged into the inner-sphere one only later), so mask won
// ebx. Five statements flip the choice. Three fakematch pieces get there with the original's code layout: (1) `end` is not a local, the loop
// condition reads ctx->specials.m_end (a CSE'd temp that outranks mask); (2) in the flag-4 loop kind 1 jumps into the inner-sphere
// `mask |= bit` (goto hit; d/distSq/reach declared above so the jump skips no initialiser); (3) the dispatch is `k = kind - 1; if (k == 0)
// goto hit; switch (k) { case 1: }`, which gives the original's dec/je/dec/jne (a switch on kind with `case 1: goto hit` instead makes VC6 merge the
// inner-sphere and cone `or` blocks, one `or` short).
// History: analysis/history/unk_4b3050.md
unsigned int __fastcall LightMask(SceneNode* node)
{
    DrawContext* ctx = g_drawContext;
    if (ctx == 0)
        return 0;
    SceneNode** it = ctx->lights.m_data;
    unsigned int mask = 0;
    unsigned int bit = 1;    // fakematch: no `end` local; the loop conditions read ctx->specials.m_end
    if (node->flags & 4) {
        for (; it != ctx->lights.m_end; ++it, bit <<= 1) {
            Light* s = (Light*)*it;
            if (!(s->id & node->id))
                continue;
            ScenePoint d;          // fakematch: declared above so `goto hit` skips no initialiser
            float distSq, reach;
            int k = s->kind - 1;   // fakematch: kind 1 -> hit, kind 2 -> case 1 below (gives dec/je/dec/jne)
            if (k == 0) goto hit;
            switch (k) {
            case 1: {
                d = *(ScenePoint*)&s->world.m[12];
                d -= node->boundsA.c;
                distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                reach = s->range + node->boundsA.d;
                if (distSq < reach * reach) {
                    if (distSq < node->boundsA.d * node->boundsA.d) {
                    hit:    // fakematch: shared by kind 1 (five mask |= statements instead of six)
                        mask |= bit;
                    } else {
                        if (FloatBits(Row(d, &s->world.m[8])) & 0x80000000) {
                            float u = (float)fabs(Row(d, &s->world.m[0])) - node->boundsA.d;
                            float v = (float)fabs(Row(d, &s->world.m[4])) - node->boundsA.d;
                            float w = (float)fabs(Row(d, &s->world.m[8])) + node->boundsA.d;
                            if (FloatBits(u) & 0x80000000)
                                u = 0.0f;
                            if (FloatBits(v) & 0x80000000)
                                v = 0.0f;
                            if (u * u + v * v <= w * w * 0.33333334f)
                                mask |= bit;
                        }
                    }
                }
            } break;
            }
        }
    } else {
        for (; it != ctx->lights.m_end; ++it, bit <<= 1) {
            Light* s = (Light*)*it;
            if (!(s->id & node->id))
                continue;
            if (s->kind == 1) {
                mask |= bit;
            } else {
                ScenePoint d = *(ScenePoint*)&s->world.m[12];
                d -= *(ScenePoint*)&node->world.m[12];
                float distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                float reach = s->range + node->boundsA.e;
                if (distSq < reach * reach) {
                    if (distSq < node->boundsA.e * node->boundsA.e) {
                        mask |= bit;
                    } else {
                        if (FloatBits(Row(d, &s->world.m[8])) & 0x80000000) {
                            float u = (float)fabs(Row(d, &s->world.m[0])) - node->boundsA.e;
                            float v = (float)fabs(Row(d, &s->world.m[4])) - node->boundsA.e;
                            float w = (float)fabs(Row(d, &s->world.m[8])) + node->boundsA.e;
                            if (FloatBits(u) & 0x80000000)
                                u = 0.0f;
                            if (FloatBits(v) & 0x80000000)
                                v = 0.0f;
                            if (u * u + v * v <= w * w * 0.33333334f)
                                mask |= bit;
                        }
                    }
                }
            }
        }
    }
    return mask;
}
