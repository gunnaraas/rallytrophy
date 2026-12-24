#include "rallytrophy.h"
#include "scene_object.h"
#include "fpu_control.h"

typedef char SceneNameSizeCheck[sizeof(SceneName) == sizeof(std::string) ? 1 : -1];
typedef char SceneNodeSizeCheck[sizeof(SceneNode) == 0x124 ? 1 : -1];

extern int g_drawStamp;  // 0x502470

// Original string::assign instance at 0x4024f0; keep this call out of line.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class SceneStringView {
public:
    SceneStringView& Assign(const SceneStringView&, unsigned int, unsigned int);
};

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

// FUNCTION: RALLYTROPHY 0x4b29a0
// SYMBOL: ??_GSceneNode@@UAEPAXI@Z
typedef void Generated_4b29a0();

// FUNCTION: RALLYTROPHY 0x4b2b20
// original: FUN_004b2b20
void SceneNode::Assign(const SceneNode* source)
{
    CopyFrom(*source);
}

// FUNCTION: RALLYTROPHY 0x4b2a10
// original: FUN_004b2a10
SceneNode& SceneNode::CopyFrom(const SceneNode& source)
{
    ((SceneStringView*)&name)->Assign(
        *(const SceneStringView*)&source.name, 0, std::string::npos);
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

void __cdecl UpdateSceneWorldTransforms(SceneNode* root, void* view);

// FUNCTION: RALLYTROPHY 0x4b2c10
// original: FUN_004b2c10
void SceneNode::UpdateWorldTransforms(void* view)  // 0x4
{
    UpdateSceneWorldTransforms(this, view);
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

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
void SceneNode::UpdateBoundsFromMesh() {}
int SceneNode::CheckTriangles() { return 1; }
