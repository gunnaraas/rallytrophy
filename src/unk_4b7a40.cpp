// The transparent-pass draw queue global (0x57bda0): compiler-generated static initialiser, atexit registration and
// destructor thunk. The queue's constructor is DrawQueue::DrawQueue (src/unk_4bc680.cpp).
// DrawContext (0x4b7a40-0x4b8340): per-frame scene draw lists.
#include <string.h>
#include <stdlib.h>
#include "unk_4b7a40.h"
#include "view_frustum.h"           // 2026-12-20 (iteration 283): the culling frustum

DrawQueue g_drawQueue;  // 0x57bda0

// Item draw call: slot 6 of the scene node vtable.
class DrawItem {
public:
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4(); virtual void S5();
    virtual void Draw(DrawDevice* device, int flag, DrawQueue* queue);
};

#if 0 // 2026-12-20 (iteration 283): the destructor thunk is compiler-generated (s_cullFrustum below). Old line (6fad110):
extern "C" void __cdecl Thunk_004b7c70();
#endif

// FUNCTION: RALLYTROPHY 0x4b7a10
// SYMBOL: _$E14
void Anchor4b7a10();

// FUNCTION: RALLYTROPHY 0x4b7a20
// SYMBOL: _$E16
void Anchor4b7a20();

// FUNCTION: RALLYTROPHY 0x4b7a30
// SYMBOL: _$E15
void Anchor4b7a30();


// FUNCTION: RALLYTROPHY 0x4b7a40
DrawContext::DrawContext()
    : roots(0x40, 0x40), solids(0x40, 0x40), normals(0x40, 0x40), specials(0x40, 0x40)
{
    DrawNameString* str = (DrawNameString*)&name;
    unsigned int n = strlen("Scene");
    type = 4;
    if (str->Grow(n, true)) {
        char* p = str->ptr;
        memcpy(p, "Scene", n);
        p[str->len = n] = 0;
    }
    ambient.x = 0;
    ambient.y = 0;
    ambient.z = 0;
    fogColor.value = 0;
    fog.mode = 0;
    fog.a = 0;
    fog.c = 0;
    fog.b = 1.0f;
}

// FUNCTION: RALLYTROPHY 0x4b7bd0
// SYMBOL: ??_GDrawContext@@UAEPAXI@Z
typedef void Generated_4b7bd0();

// FUNCTION: RALLYTROPHY 0x4b7bf0
DrawContext::~DrawContext()
{
}

// 2026-12-20 (iteration 283): the frustum at 0x57bc88 is a file-scope ViewFrustum: 0x4b7c40 (init-table entry), 0x4b7c50 (constructor
// call), 0x4b7c60 (atexit registration) and 0x4b7c70 (destructor thunk) are its compiler-generated pieces, as for the queue above. The
// hand-written stand-ins called the DrawFrustum view's Construct (the implicit constructor 0x4653f0). Old lines (6fad110):
#if 0
void __stdcall InitDrawFrustum()
{
    DAT_0057bc88.Construct();
}

void __stdcall RegisterDrawFrustumExit()
{
    atexit((void(__cdecl*)())Thunk_004b7c70);
}
#endif
static ViewFrustum s_cullFrustum;   // 0x57bc88

// FUNCTION: RALLYTROPHY 0x4b7c50
// SYMBOL: _$E19
typedef void Generated_4b7c50();

// FUNCTION: RALLYTROPHY 0x4b7c60
// SYMBOL: _$E21
typedef void Generated_4b7c60();

// FUNCTION: RALLYTROPHY 0x4b7c80
// The three lists are reset through the inline DrawArray::Clear() (hand-written stores mis-schedule the Init push).
// `SceneNode** sp = 0; if (node) sp = stack;` gives the loop-top lea/store order.
// History: analysis/history/unk_4b7a40.md
// 2026-12-20 (iteration 283): RenderDevice (previous line `void DrawContext::CullViews(DrawDevice* device, int)`: commit 6fad110).
void DrawContext::CullViews(RenderDevice* device, int)
{
    solids.Clear();
    normals.Clear();
    specials.Clear();
    // 2026-12-20 (iteration 283): ViewFrustum (previous line `DAT_0057bc88.Init(device);`: commit 6fad110).
    s_cullFrustum.Init(device);
    g_drawStamp++;
    for (int i = 0; i < roots.m_count; i++) {
        SceneNode* node = roots.m_data[i];
        SceneNode* stack[128];
        int depth = 0;
        SceneNode** sp = 0;
        if (node) sp = stack;
        while (node) {
            int skip = 0;
            switch (node->type) {
            case 1:
                if (node->flags & 4) {
                    // 2026-12-20 (iteration 283): ViewFrustum (previous line `if (node->firstChild == 0 || DAT_0057bc88.TestBoundsB(&node->boundsB)) {`: commit 6fad110).
                    if (node->firstChild == 0 || s_cullFrustum.TestBoundsB(&node->boundsB)) {
                        // 2026-12-20 (iteration 283): ViewFrustum (previous line `if (DAT_0057bc88.TestBoundsA(&node->boundsA)) {`: commit 6fad110).
                        if (s_cullFrustum.TestBounds(&node->boundsA)) {
                            solids.Add(node);
                            node->stamp = g_drawStamp;
                        }
                    } else {
                        skip = 1;
                    }
                } else if (node->flags & 2) {
                    skip = 1;
                // 2026-12-20 (iteration 283): ViewFrustum (previous line `} else if ((node->flags & 3) == 0 && DAT_0057bc88.TestSphere(&node->boundsA, &node->world)) {`: commit 6fad110).
                } else if ((node->flags & 3) == 0 && s_cullFrustum.TestSphere(&node->boundsA, node->world.m)) {
                    normals.Add(node);
                    node->stamp = g_drawStamp;
                }
                break;
            case 2:
                // 2026-12-20 (iteration 283): ViewFrustum (previous line `if ((node->flags & 3) == 0 && DAT_0057bc88.TestSized(&node->boundsA, &node->world, 25.0f)) {`: commit 6fad110).
                if ((node->flags & 3) == 0 && s_cullFrustum.TestSphereMargin(&node->boundsA, node->world.m, 25.0f)) {
                    specials.Add(node);
                    node->stamp = g_drawStamp;
                }
                break;
            case 3:
            case 4:
                break;
            default:
                if ((node->flags & 3) == 0) {
                    if (node->flags & 4) {
                        // 2026-12-20 (iteration 283): ViewFrustum (previous line `if (DAT_0057bc88.TestBoundsA(&node->boundsA)) {`: commit 6fad110).
                        if (s_cullFrustum.TestBounds(&node->boundsA)) {
                            normals.Add(node);
                            node->stamp = g_drawStamp;
                        }
                    // 2026-12-20 (iteration 283): ViewFrustum (previous line `} else if (DAT_0057bc88.TestSphere(&node->boundsA, &node->world)) {`: commit 6fad110).
                    } else if (s_cullFrustum.TestSphere(&node->boundsA, node->world.m)) {
                        normals.Add(node);
                        node->stamp = g_drawStamp;
                    }
                }
            }
            SceneNode* next = node->firstChild;
            if (next == 0 || skip) {
                node = node->next;
                if (node == 0) {
                    if (depth <= 0)
                        break;
                    depth--;
                    sp--;
                    node = (*sp)->next;
                }
            } else {
                SceneNode** q = sp;
                int d = depth;
                *q = node;
                d++;
                q++;
                depth = d;
                sp = q;
                node = next;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4b8160
void DrawContext::DrawViews(DrawDevice* device, void* view)
{
    // 2026-12-24 (iteration 340): the queue's own three lists (previous lines, through stand-ins at 0x581db4 / dc4 / dd4: commit aa0cbe30).
    g_drawQueue.Clear();
    g_drawQueue.zero = device->GetRenderState(0xb);
    device->SetAmbient(&ambient);
    if (fog.mode) {
        device->SetRenderState(0xd, 1);
        device->SetFog(fog.mode, &fogColor, fog.a, fog.b, fog.c);
    } else {
        device->SetRenderState(0xd, 0);
    }
    device->DisableLights();
    for (int i = 0; i < specials.Count(); i++)
        device->SetLight(specials[i], i);
    device->SetMatrix(1);
    for (SceneNode** it = solids.Begin(); it != solids.End(); ++it) {
        if (*it)
            (*it)->Draw((RenderDevice*)device, (Camera*)view, &g_drawQueue);
    }
    for (SceneNode** nit = normals.Begin(); nit != normals.End(); ++nit) {
        if (*nit)
            (*nit)->Draw((RenderDevice*)device, (Camera*)view, &g_drawQueue);
    }
    g_drawQueue.Flush(device, 1);
}

// FUNCTION: RALLYTROPHY 0x4b82f0
void DrawContext::BeginQueue(DrawDevice* device, int unused)
{
    g_drawQueue.Begin(device);
}

// FUNCTION: RALLYTROPHY 0x4b8310
void DrawContext::UpdateWorldTransforms(void* view)  // 0x4
{
    for (int n = roots.m_count, i = 0; n > 0; n--, i++)
        roots.m_data[i]->UpdateWorldTransforms(view);
}

// FUNCTION: RALLYTROPHY 0x4b8340
void DrawContext::StampVisible()
{
    int stamp = g_drawStamp;
    SceneNode** p;
    for (p = solids.m_data; p != solids.m_end; p++)
        (*p)->stamp = stamp;
    for (p = normals.m_data; p != normals.m_end; p++)
        (*p)->stamp = stamp;
    for (p = specials.m_data; p != specials.m_end; p++)
        (*p)->stamp = stamp;
}

