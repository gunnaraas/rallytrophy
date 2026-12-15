// 2026-12-14 (iteration 173): split from the former unk_4bc680.cpp (three TUs, pairs 0x4bc880 and 0x4bc940 and the instance 0x4bc680
// in mesh_triangle_cache.cpp's segment): this file keeps the name for DrawQueue (0x4bc970..0x4bcf30); CStr is unk_4bc8b0.cpp.
// End of game code: vector<void*> instantiations, char* holder, draw queue.
#include <string.h>
#include <stdlib.h>
#include "unk_4bc680.h"

extern int __cdecl DrawCompare(const void* a, const void* b); // 0x4bcd50 (qsort comparator)

// FUNCTION: RALLYTROPHY 0x4bc970
// Reserves 0x4000 entries in each of the three lists.
DrawQueue::DrawQueue()
{
    one = 1;
    zero = 0;
    a.reserve(0x4000);
    b.reserve(0x4000);
    c.reserve(0x4000);
}

// FUNCTION: RALLYTROPHY 0x4bcb50
// Draws the sorted opaque list (a) and the transparent list (b) in lockstep, switching texture/matrix on change, then clears both.
void DrawQueue::Flush(DrawDevice* device, int flag)
{
    if (a.size() > 0)
        qsort(&a[0], a.size(), 4, DrawCompare);
    QMatrixOwner* curMat = 0;
    int curKey = 0;
    int na = a.size();
    int nb = b.size();
    int n = na;
    if (na <= nb)
        n = nb;
    for (int i = 0; i < n; i++) {
        if (i < na) {
            QItem* it = (QItem*)a[i];
            if (it->key != curKey) {
                curKey = it->key;
                device->SetTexture(curKey);
            }
            if (it->matrix != curMat) {
                curMat = it->matrix;
                if (curMat)
                    device->SetMatrix2(curMat->world, 1);
                else
                    device->SetMatrix(1);
            }
            if (it->tex && it->tex->frame != device->frame)
                it->tex->Upload();
            device->DrawItem(it);
        }
        if (i < nb) {
            QItem* it = (QItem*)b[i];
            if (it->tex && it->tex->frame != device->frame)
                it->tex->Upload();
            device->DrawItem2(it, 1);
        }
    }
    a.resize(0);
    b.resize(0);
}

// FUNCTION: RALLYTROPHY 0x4bce80
// Draws and clears the overlay list (c), recording how many items it held.
void DrawQueue::Begin(DrawDevice* device)
{
    unsigned n = c.size();
    count = n;
    for (unsigned i = 0; i < n; i++) {
        QItem* it = (QItem*)c[i];
        QTexture* t = it->tex;
        if (t && t->frame != device->frame)
            t->Upload();
        device->DrawItem2(it, 1);
    }
    c.resize(0);
}

// FUNCTION: RALLYTROPHY 0x4bcf30
// SYMBOL: ?reserve@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXI@Z
// std::vector<void*>::reserve
typedef void Generated_4bcf30();

