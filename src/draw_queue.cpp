// 2026-12-14 (iteration 173): split from the former unk_4bc680.cpp (three TUs, pairs 0x4bc880 and 0x4bc940 and the instance 0x4bc680
// in mesh_triangle_cache.cpp's segment): this file keeps the name for DrawQueue (0x4bc970..0x4bcf30); CStr is unk_4bc8b0.cpp.
// Formerly src/unk_4bc680.cpp.
// End of game code: vector<void*> instantiations, char* holder, draw queue.
#include <string.h>
#include <stdlib.h>
#include "draw_queue_includes.h"

extern int __cdecl DrawCompare(const void* a, const void* b); // 0x4bcd50 (qsort comparator)

// FUNCTION: RALLYTROPHY 0x4bc970
// Reserves 0x4000 entries in each of the three lists.
DrawQueue::DrawQueue()
{
    one = 1;
    noBlending = 0;
    opaque.reserve(0x4000);
    transparent.reserve(0x4000);
    drawLast.reserve(0x4000);
}

// FUNCTION: RALLYTROPHY 0x4bcb50
// Draws the sorted opaque list (a) and the transparent list (b) in lockstep, switching texture/matrix on change, then clears both.
void DrawQueue::Flush(RenderDevice* device, int flag)
{
    if (opaque.size() > 0)
        qsort(&opaque[0], opaque.size(), 4, DrawCompare);
    SceneNode* curOwner = 0;
    Sprite* curMaterial = 0;
    int na = opaque.size();
    int nb = transparent.size();
    int n = na;
    if (na <= nb)
        n = nb;
    for (int i = 0; i < n; i++) {
        if (i < na) {
            MeshChunk* it = opaque[i];
            if (it->material != curMaterial) {
                curMaterial = it->material;
                device->SetMaterial(curMaterial);
            }
            if (it->transformOwner != curOwner) {
                curOwner = it->transformOwner;
                if (curOwner)
                    device->SetWorldMatrix(curOwner->world.m, 1);
                else
                    device->ResetWorldMatrix(1);
            }
            if (it->animator && it->animator->stamp != device->frame)
                it->animator->Update();
            device->DrawBufferedMesh(it);
        }
        if (i < nb) {
            MeshChunk* it = transparent[i];
            if (it->animator && it->animator->stamp != device->frame)
                it->animator->Update();
            device->DrawMesh(it, 1);
        }
    }
    opaque.resize(0);
    transparent.resize(0);
}

// FUNCTION: RALLYTROPHY 0x4bcd50
// Sort order of the opaque list: texture stages, render state, material, matrix, then depth.
int __cdecl DrawCompare(const void* pa, const void* pb)
{
    const MeshChunk* a = *(const MeshChunk* const*)pa;
    const MeshChunk* b = *(const MeshChunk* const*)pb;
    const Sprite* ma = a->material;
    const Sprite* mb = b->material;
    int result = 0;
    unsigned ia = 0, ib = 0;
    const Texture* sa = ma->texture;
    const Texture* sb = mb->texture;
    if (sa != sb) {
        if (sa)
            ia = sa->id;
        if (sb)
            ib = sb->id;
        if (ia < ib)
            result = -1;
        else if (ia > ib)
            result = 1;
    } else if ((sa = ma->texture2) != (sb = mb->texture2)) {
        if (sa)
            ia = sa->id;
        if (sb)
            ib = sb->id;
        if (ia < ib)
            result = -1;
        else if (ia > ib)
            result = 1;
    } else if ((sa = ma->texture3) != (sb = mb->texture3)) {
        if (sa)
            ia = sa->id;
        if (sb)
            ib = sb->id;
        if (ia < ib)
            result = -1;
        else if (ia > ib)
            result = 1;
    } else if (a->vertexBuffer != b->vertexBuffer) {
        if (a->vertexBuffer < b->vertexBuffer)
            result = -1;
        else if (a->vertexBuffer > b->vertexBuffer)
            result = 1;
    } else if (a->indexBuffer != b->indexBuffer) {
        if (a->indexBuffer < b->indexBuffer)
            result = -1;
        else if (a->indexBuffer > b->indexBuffer)
            result = 1;
    } else if (ma != mb) {
        if (ma < mb)
            result = -1;
        else if (ma > mb)
            result = 1;
    } else if (a->transformOwner != b->transformOwner) {
        if (a->transformOwner < b->transformOwner)
            result = -1;
        else if (a->transformOwner > b->transformOwner)
            result = 1;
    } else {
        if (a->depth < b->depth)
            result = -1;
        else if (a->depth > b->depth)
            result = 1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4bce80
// Draws and clears the overlay list (c), recording how many items it held.
void DrawQueue::FlushDrawLast(RenderDevice* device)
{
    unsigned n = drawLast.size();
    count = n;
    for (unsigned i = 0; i < n; i++) {
        MeshChunk* it = drawLast[i];
        StageAnimator* animator = it->animator;
        if (animator && animator->stamp != device->frame)
            animator->Update();
        device->DrawMesh(it, 1);
    }
    drawLast.resize(0);
}

// FUNCTION: RALLYTROPHY 0x4bcf30
// SYMBOL: ?reserve@?$vector@PAUMeshChunk@@V?$allocator@PAUMeshChunk@@@std@@@std@@QAEXI@Z
// std::vector<MeshChunk*>::reserve

