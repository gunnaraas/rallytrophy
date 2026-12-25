// The transparent-pass draw queue global (0x57bda0): compiler-generated static initialiser, atexit registration and
// destructor thunk. The queue's constructor is DrawQueue::DrawQueue (src/draw_queue.cpp).
// Formerly src/unk_4b7a40.cpp.
// DrawContext (0x4b7a40-0x4b8340): per-frame scene draw lists.
#include <string.h>
#include <stdlib.h>
#include "draw_globals.h"
#include "view_frustum.h"           // 2026-12-20 (iteration 283): the culling frustum

// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
DrawContext* g_drawContext;  // 0x581de4
DrawQueue g_drawQueue;  // 0x57bda0
int g_drawStamp = 1;  // 0x502470: number of the current draw pass

// 2026-12-24 (iteration 341): DrawItem (unused) is retired. Previous lines: commit 14e29c31.

#if 0 // 2026-12-20 (iteration 283): the destructor thunk is compiler-generated (s_cullFrustum below). Old line (6fad110):
extern "C" void __cdecl Thunk_004b7c70();
#endif

// FUNCTION: RALLYTROPHY 0x4b7a10
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x4b7a20
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x4b7a30
// SYMBOL: _$E19


// FUNCTION: RALLYTROPHY 0x4b7a40
DrawContext::DrawContext()
    : roots(0x40, 0x40), solids(0x40, 0x40), normals(0x40, 0x40), lights(0x40, 0x40)
{
    type = 4;
    name = "Scene";
    ambient = Vec3(0, 0, 0);
    fogColor.value = 0;
    fogMode = 0;
    fog.x = 0;
    fog.z = 0;
    fog.y = 1.0f;
}

// FUNCTION: RALLYTROPHY 0x4b7bd0
// SYMBOL: ??_GDrawContext@@UAEPAXI@Z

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
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4b7c60
// SYMBOL: _$E25

// FUNCTION: RALLYTROPHY 0x4b7c80
// The three lists are reset through the inline Array::Clear() (hand-written stores mis-schedule the Init push).
// `SceneNode** sp = 0; if (node) sp = stack;` gives the loop-top lea/store order.
// History: analysis/history/draw_context.md
// 2026-12-20 (iteration 283): RenderDevice (previous line `void DrawContext::CullViews(DrawDevice* device, int)`: commit 6fad110).
void DrawContext::CullViews(RenderDevice* device, Camera*)
{
    solids.Clear();
    normals.Clear();
    lights.Clear();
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
                    if (node->firstChild == 0 || s_cullFrustum.TestTreeBounds(&node->treeBounds)) {
                        // 2026-12-20 (iteration 283): ViewFrustum (previous line `if (DAT_0057bc88.TestBoundsA(&node->boundsA)) {`: commit 6fad110).
                        if (s_cullFrustum.TestBounds(&node->ownBounds)) {
                            solids.Add(node);
                            node->stamp = g_drawStamp;
                        }
                    } else {
                        skip = 1;
                    }
                } else if (node->flags & 2) {
                    skip = 1;
                // 2026-12-20 (iteration 283): ViewFrustum (previous line `} else if ((node->flags & 3) == 0 && DAT_0057bc88.TestSphere(&node->boundsA, &node->world)) {`: commit 6fad110).
                } else if ((node->flags & 3) == 0 && s_cullFrustum.TestSphere(&node->ownBounds, node->world.m)) {
                    normals.Add(node);
                    node->stamp = g_drawStamp;
                }
                break;
            case 2:
                // 2026-12-20 (iteration 283): ViewFrustum (previous line `if ((node->flags & 3) == 0 && DAT_0057bc88.TestSized(&node->boundsA, &node->world, 25.0f)) {`: commit 6fad110).
                if ((node->flags & 3) == 0 && s_cullFrustum.TestSphereMargin(&node->ownBounds, node->world.m, 25.0f)) {
                    lights.Add(node);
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
                        if (s_cullFrustum.TestBounds(&node->ownBounds)) {
                            normals.Add(node);
                            node->stamp = g_drawStamp;
                        }
                    // 2026-12-20 (iteration 283): ViewFrustum (previous line `} else if (DAT_0057bc88.TestSphere(&node->boundsA, &node->world)) {`: commit 6fad110).
                    } else if (s_cullFrustum.TestSphere(&node->ownBounds, node->world.m)) {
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
void DrawContext::DrawViews(RenderDevice* device, Camera* view)
{
    // 2026-12-24 (iteration 340): the queue's own three lists (previous lines, through stand-ins at 0x581db4 / dc4 / dd4: commit aa0cbe30).
    g_drawQueue.Clear();
    g_drawQueue.noBlending = device->GetRenderState(RS_NO_BLENDING);
    device->SetAmbient(&ambient);
    if (fogMode) {
        device->SetRenderState(RS_FOG, 1);
        device->SetFog(fogMode, &fogColor, fog.x, fog.y, fog.z);
    } else {
        device->SetRenderState(RS_FOG, 0);
    }
    device->DisableLights();
    for (int i = 0; i < lights.Count(); i++)
        device->SetLight(lights[i], i);
    device->ResetWorldMatrix(1);
    for (SceneNode** it = solids.Begin(); it != solids.End(); ++it) {
        if (*it)
            (*it)->Draw(device, view, &g_drawQueue);
    }
    for (SceneNode** nit = normals.Begin(); nit != normals.End(); ++nit) {
        if (*nit)
            (*nit)->Draw(device, view, &g_drawQueue);
    }
    g_drawQueue.Flush(device, 1);
}

// FUNCTION: RALLYTROPHY 0x4b82f0
void DrawContext::FlushDrawLast(RenderDevice* device, Camera*)
{
    g_drawQueue.FlushDrawLast(device);
}

// FUNCTION: RALLYTROPHY 0x4b8310
void DrawContext::UpdateWorldTransforms(Camera* view)  // 0x4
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
    for (p = lights.m_data; p != lights.m_end; p++)
        (*p)->stamp = stamp;
}

// 2026-12-24 (iteration 343): the destructor of the four node lists, called only by the constructor's unwind funclets 0x4df7b1..0x4df7db;
// tools/link.py found it missing from our lists.
// FUNCTION: RALLYTROPHY 0x4b8580
// SYMBOL: ??1?$Array@PAVSceneNode@@@@QAE@XZ
