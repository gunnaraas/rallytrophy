// SceneNode, a node of the scene tree: linking, world matrices, bounds and the lights that reach it.
#include "rallytrophy.h"
#include "scene_object.h"
#include "fpu_control.h"
#include "race.h"
#include "draw_globals.h"
#include "light.h"
#include <math.h>
#include "float_bits.h"

#ifdef RT_LAYOUT_CHECKS
typedef char SceneNodeSizeCheck[sizeof(SceneNode) == 0x124 ? 1 : -1];
#endif


// Clears bits 0 and 1 of the flags: the sphere and the box are known.
static inline void ClearValid(SceneBounds& bounds)
{
    bounds.flags &= ~3;
}

// FUNCTION: RALLYTROPHY 0x4b2830
// History: analysis/history/scene_object.md
SceneNode::SceneNode()
{
    type = 0;
    lightMask = -1;
    flags = 0;
    stamp = 0;
    next = previous = 0;
    firstChild = parent = 0;
    lastChild = 0;
    position.Clear();
    local.SetIdentity();
    world.SetIdentity();
    ownBounds.center.Clear();
    ownBounds.radius = 0;
    ownBounds.originRadius = 0;
    ClearValid(ownBounds);
    ownBounds.min.Clear();
    ownBounds.max.Clear();
}

// FUNCTION: RALLYTROPHY 0x4b29c0
SceneNode::~SceneNode()
{
}

// FUNCTION: RALLYTROPHY 0x4b2a10
SceneNode& SceneNode::CopyFrom(const SceneNode& source)
{
    name = source.name;
    type = source.type;
    flags = source.flags;
    stamp = source.stamp;
    position = source.position;
    lightMask = source.lightMask;
    local = source.local;
    world = source.world;
    ownBounds.min = source.ownBounds.min;
    ownBounds.max = source.ownBounds.max;
    ownBounds.center = source.ownBounds.center;
    ownBounds.radius = source.ownBounds.radius;
    ownBounds.originRadius = source.ownBounds.originRadius;
    ownBounds.flags = source.ownBounds.flags;
    return *this;
}

// FUNCTION: RALLYTROPHY 0x4b29a0
// SYMBOL: ??_GSceneNode@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x4b2b20
void SceneNode::Assign(const SceneNode* source)
{
    CopyFrom(*source);
}

// FUNCTION: RALLYTROPHY 0x4b2b30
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

void __cdecl UpdateSceneWorldTransforms(SceneNode* root, Camera* view);

// FUNCTION: RALLYTROPHY 0x4b2c10
void SceneNode::UpdateWorldTransforms(Camera* view)  // 0x4
{
    UpdateSceneWorldTransforms(this, view);
}

// Computes the world matrices of the tree below root: a baked node (flag 4) keeps its own, a node with flag 0x10 takes
// the camera's rotation, every other one is local * parent's world.
// FUNCTION: RALLYTROPHY 0x4b2c30
void __cdecl UpdateSceneWorldTransforms(SceneNode* root, Camera* view)
{
    SceneNode* ancestors[128];
    int depth = 0;
    SceneNode* current = root;
    if (current) {
        SceneNode** top = ancestors;
        do {
            if (!(current->flags & 4)) {
                if ((current->flags & 0x10) && view) {
                    current->local = view->basis;
                    current->world = view->basis;
                    *(Vec3*)&current->world.m[12] = current->position;
                } else {
                    current->world = current->local;
                    *(Vec3*)&current->world.m[12] = current->position;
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
                // Bug of the original: only one ancestor is popped, so the walk ends if that one has no next sibling.
                --depth;
                --top;
                current = (*top)->next;
            }
        } while (current);
    }
}

// Updates the bounds of the node and its children: the box grows by every child with a valid box, the sphere is built
// from the vertices that AppendToSphere collects. Only children that have children themselves are updated and give
// vertices.
// FUNCTION: RALLYTROPHY 0x4b2d50
void SceneNode::UpdateBounds()  // 0xc
{
    treeBounds = ownBounds;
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
            if (child->treeBounds.flags & 2) {
                if (child->treeBounds.min.x < treeBounds.min.x) treeBounds.min.x = child->treeBounds.min.x;
                if (child->treeBounds.min.y < treeBounds.min.y) treeBounds.min.y = child->treeBounds.min.y;
                if (child->treeBounds.min.z < treeBounds.min.z) treeBounds.min.z = child->treeBounds.min.z;
                if (child->treeBounds.max.x > treeBounds.max.x) treeBounds.max.x = child->treeBounds.max.x;
                if (child->treeBounds.max.y > treeBounds.max.y) treeBounds.max.y = child->treeBounds.max.y;
                if (child->treeBounds.max.z > treeBounds.max.z) treeBounds.max.z = child->treeBounds.max.z;
            }
        }
        sphere.Build();
        treeBounds.SetSphere(sphere.center, sphere.radius);
        SetFpuControlWord(savedWord);
    }
}

// FUNCTION: RALLYTROPHY 0x4b2fc0
void SceneNode::AppendToSphere(SceneSphere* sphere)  // 0x10
{
    for (SceneNode* child = firstChild; child; child = child->next) {
        if (child->firstChild) child->AppendToSphere(sphere);
    }
}

// FUNCTION: RALLYTROPHY 0x4b3000
void SceneNode::Render(RenderDevice* device, Camera* camera)
{
}

// The linker folded this with DebugOverlay::DrawDebugText (0x4031e0, which holds the marker; vtable slot 6). It must
// stay out of line.
void SceneNode::Draw(RenderDevice* device, Camera* camera, DrawQueue* queue)
{
}

// FUNCTION: RALLYTROPHY 0x4b3010
void SceneNode::SetBaked(int baked)
{
    if (baked) flags |= 4;
    else flags &= ~4;
}

// FUNCTION: RALLYTROPHY 0x4b3030
int SceneNode::IsCurrent()
{
    return stamp == g_drawStamp;
}

// Empty or one-line members the linker folded with an identical function of another class.
void SceneNode::UpdateBoundsFromMesh() {}
int SceneNode::CheckTriangles() { return 1; }


static inline float Row(const Vec3& d, const float* m) { return d.x * m[0] + d.y * m[1] + d.z * m[2]; }
// Returns one bit per light of the draw context that reaches the node, and 0 outside of a draw. A light counts when the
// light masks meet. A directional light (kind 1) always reaches the node. Another light must be in range and have the
// node in a cone of 30 degrees half angle around its axis (1/3 is the squared tangent), unless the light is inside the
// node's sphere. A baked node (flag 4) is tested with its bounding sphere and only for kinds 1 and 2; any other node
// with its origin and originRadius.
// FUNCTION: RALLYTROPHY 0x4b3050
// History: analysis/history/unk_4b3050.md
unsigned int SceneNode::LightMask()
{
    DrawContext* ctx = g_drawContext;
    if (ctx == 0)
        return 0;
    SceneNode** it = ctx->lights.m_data;
    unsigned int mask = 0;
    unsigned int bit = 1;    // fakematch: no `end` local; the loop conditions read m_end, as in draw_context.cpp
    if (flags & 4) {
        for (; it != ctx->lights.m_end; ++it, bit <<= 1) {
            Light* s = (Light*)*it;
            if (!(s->lightMask & lightMask))
                continue;
            Vec3 d;          // fakematch: declared above so `goto hit` skips no initializer
            float distSq, reach;
            int k = s->kind - 1;   // fakematch: kind 1 -> hit, kind 2 -> case 1 below (gives dec/je/dec/jne)
            if (k == 0) goto hit;
            switch (k) {
            case 1: {
                d = *(Vec3*)&s->world.m[12];
                d -= ownBounds.center;
                distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                reach = s->range + ownBounds.radius;
                if (distSq < reach * reach) {
                    if (distSq < ownBounds.radius * ownBounds.radius) {
                    hit:    // fakematch: shared by kind 1 (five mask |= statements instead of six)
                        mask |= bit;
                    } else {
                        if (FloatBits(Row(d, &s->world.m[8])) & 0x80000000) {
                            float u = (float)fabs(Row(d, &s->world.m[0])) - ownBounds.radius;
                            float v = (float)fabs(Row(d, &s->world.m[4])) - ownBounds.radius;
                            float w = (float)fabs(Row(d, &s->world.m[8])) + ownBounds.radius;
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
            if (!(s->lightMask & lightMask))
                continue;
            if (s->kind == 1) {
                mask |= bit;
            } else {
                Vec3 d = *(Vec3*)&s->world.m[12];
                d -= *(Vec3*)&world.m[12];
                float distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                float reach = s->range + ownBounds.originRadius;
                if (distSq < reach * reach) {
                    if (distSq < ownBounds.originRadius * ownBounds.originRadius) {
                        mask |= bit;
                    } else {
                        if (FloatBits(Row(d, &s->world.m[8])) & 0x80000000) {
                            float u = (float)fabs(Row(d, &s->world.m[0])) - ownBounds.originRadius;
                            float v = (float)fabs(Row(d, &s->world.m[4])) - ownBounds.originRadius;
                            float w = (float)fabs(Row(d, &s->world.m[8])) + ownBounds.originRadius;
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
