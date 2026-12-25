// 2026-12-14 (TU split, iteration 172): fourth TU of the split (0x40b8d0..0x40c4a0, pair 0x40c4c0): TimedLists and the std::vector instances it needs (0x40c280 vector<int>::insert, 0x40c430
// 2026-12-14 (TU split, iteration 172): _Ucopy/_Ufill/_Construct for the 8-byte TimedEntry), template COMDATs that sit with their user.
// Formerly src/unk_40b8d0.cpp.
// Stage loader containers and small helpers (0x40c280-0x40c7e0).
#include <windows.h>
#include <string>
#include <vector>
#include "race.h"
#include "rallytrophy.h"
#include "hud_layout.h"
#include "trail_queue.h"
#include "stage_cell.h"
#include "draw_context.h"
#include "stage_base.h"

struct StagePair { int a, b; };            // 8-byte element copied by 0x40c430 / 0x40c470 / 0x40c4a0  // 2026-12-24 (iteration 342): from include/unk_40c280.h, only this file uses it

// 2026-12-24 (iteration 336): StageInsert was the std::vector<int>::push_back. Previous lines: commit f36ec135.


// FUNCTION: RALLYTROPHY 0x40b8d0
NearbyLists::NearbyLists()
{
}

// FUNCTION: RALLYTROPHY 0x40b930
NearbyLists::~NearbyLists()
{
}

// 2026-12-24 (iteration 341): the entries are the cell's StageBase objects (Stage::FillCells) and their nodes go to the draw context's roots; TimedItem and
// GrowArray were views of the two. Previous lines: commit 14e29c31.
static __forceinline void AddHandles(std::vector<NearbyEntry>& v, DrawContext* out)
{
    for (std::vector<NearbyEntry>::iterator it = v.begin(); it != v.end(); ++it) {
        SceneNode* node = ((StageBase*)it->entry)->node;
        out->roots.Add(node);
    }
}

// FUNCTION: RALLYTROPHY 0x40b9b0
void NearbyLists::Collect(DrawContext* out)
{
    AddHandles(blocks, out);
    AddHandles(objects, out);
}

// FUNCTION: RALLYTROPHY 0x40bb40
void NearbyLists::InsertObject(int ptr, float key)
{
    std::vector<NearbyEntry>::iterator it = objects.begin();
    while (it != objects.end() && it->distance <= key) ++it;
    NearbyEntry e = { ptr, key };
    objects.insert(it, e);
}

// FUNCTION: RALLYTROPHY 0x40bd30
void NearbyLists::InsertBlock(int ptr, float key)
{
    std::vector<NearbyEntry>::iterator it = blocks.begin();
    while (it != blocks.end() && it->distance <= key) ++it;
    NearbyEntry e = { ptr, key };
    blocks.insert(it, e);
}

// FUNCTION: RALLYTROPHY 0x40bf20
void NearbyLists::AddColModel(int v)
{
    colModels.push_back(v);
}

// FUNCTION: RALLYTROPHY 0x40c0d0
void NearbyLists::AddResetPoint(int v)
{
    resetPoints.push_back(v);
}


// FUNCTION: RALLYTROPHY 0x40c280
void NearbyLists::AddPaceNote(int v)
{
    paceNotes.push_back(v);
}

// FUNCTION: RALLYTROPHY 0x40c430
StagePair* __stdcall StageUcopy(StagePair* f, StagePair* l, StagePair* d)
{
    for (; f != l; ++f, ++d)
        new (d) StagePair(*f);
    return d;
}

// FUNCTION: RALLYTROPHY 0x40c470
void __stdcall StageUfill(StagePair* d, unsigned int n, StagePair* x)
{
    for (; n > 0; --n, ++d)
        new (d) StagePair(*x);
}

// FUNCTION: RALLYTROPHY 0x40c4a0
void __cdecl StageConstructPair(StagePair* p, const StagePair& v)
{
    new (p) StagePair(v);
}

