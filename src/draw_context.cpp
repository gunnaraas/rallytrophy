// The transparent-pass draw queue global (0x57bda0): compiler-generated static initialiser, atexit registration and
// destructor thunk. The queue's constructor is DrawQueue::DrawQueue (src/draw_queue.cpp).
// DrawContext (0x4b7a40-0x4b8340): per-frame scene draw lists.
#include <string.h>
#include <stdlib.h>
#include "draw_globals.h"
#include "view_frustum.h"           // the culling frustum

// The definitions without initialiser are in the original's order: with a precompiled header the compiler lays them out
// from the last to the first.
DrawContext* g_drawContext;  // 0x581de4
DrawQueue g_drawQueue;  // 0x57bda0
int g_drawStamp = 1;  // 0x502470: number of the current draw pass

// FUNCTION: RALLYTROPHY 0x4b7a10
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x4b7a20
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x4b7a30
// SYMBOL: _$E19


// FUNCTION: RALLYTROPHY 0x4b7a40
DrawContext::DrawContext()
    : roots(0x40, 0x40), bakedNodes(0x40, 0x40), otherNodes(0x40, 0x40), lights(0x40, 0x40)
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

// The frustum at 0x57bc88 is a file-scope ViewFrustum: 0x4b7c40 (init-table entry), 0x4b7c50 (constructor call), 0x4b7c60
// (atexit registration) and 0x4b7c70 (destructor thunk) are its compiler-generated pieces, as for the queue above.
static ViewFrustum s_cullFrustum;   // 0x57bc88

// FUNCTION: RALLYTROPHY 0x4b7c50
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4b7c60
// SYMBOL: _$E25

// FUNCTION: RALLYTROPHY 0x4b7c80
// Walks the trees below `roots` and sorts the visible nodes into bakedNodes (baked meshes, tested with their boxes), otherNodes (all others, tested with
// their spheres) and lights (up to 25 m outside the frustum). A visible node gets the stamp of this pass.
// The three lists are reset through the inline Array::Clear() (hand-written stores mis-schedule the Init push).
// `SceneNode** sp = 0; if (node) sp = stack;` gives the loop-top lea/store order.
// History: analysis/history/draw_context.md
void DrawContext::CullViews(RenderDevice* device, Camera*)
{
    bakedNodes.Clear();
    otherNodes.Clear();
    lights.Clear();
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
                    if (node->firstChild == 0 || s_cullFrustum.TestTreeBounds(&node->treeBounds)) {
                        if (s_cullFrustum.TestBounds(&node->ownBounds)) {
                            bakedNodes.Add(node);
                            node->stamp = g_drawStamp;
                        }
                    } else {
                        skip = 1;
                    }
                } else if (node->flags & 2) {
                    skip = 1;
                } else if ((node->flags & 3) == 0 && s_cullFrustum.TestSphere(&node->ownBounds, node->world.m)) {
                    otherNodes.Add(node);
                    node->stamp = g_drawStamp;
                }
                break;
            case 2:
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
                        if (s_cullFrustum.TestBounds(&node->ownBounds)) {
                            otherNodes.Add(node);
                            node->stamp = g_drawStamp;
                        }
                    } else if (s_cullFrustum.TestSphere(&node->ownBounds, node->world.m)) {
                        otherNodes.Add(node);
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
// Sets fog, ambient light and lamps, lets all nodes in the lists draw or queue their meshes, then draws the queue (its drawLast list waits
// for FlushDrawLast).
void DrawContext::DrawViews(RenderDevice* device, Camera* view)
{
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
    for (SceneNode** it = bakedNodes.Begin(); it != bakedNodes.End(); ++it) {
        if (*it)
            (*it)->Draw(device, view, &g_drawQueue);
    }
    for (SceneNode** nit = otherNodes.Begin(); nit != otherNodes.End(); ++nit) {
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
// Marks the nodes in the lists as visible in the current pass once more.
void DrawContext::StampVisible()
{
    int stamp = g_drawStamp;
    SceneNode** p;
    for (p = bakedNodes.m_data; p != bakedNodes.m_end; p++)
        (*p)->stamp = stamp;
    for (p = otherNodes.m_data; p != otherNodes.m_end; p++)
        (*p)->stamp = stamp;
    for (p = lights.m_data; p != lights.m_end; p++)
        (*p)->stamp = stamp;
}

// The destructor of the four node lists, called only by the constructor's unwind funclets 0x4df7b1..0x4df7db.
// FUNCTION: RALLYTROPHY 0x4b8580
// SYMBOL: ??1?$Array@PAVSceneNode@@@@QAE@XZ
