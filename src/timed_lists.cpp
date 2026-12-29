// NearbyLists (an original TU, 0x40b8d0..0x40c4a0, initialiser pair 0x40c4c0) and the helpers of its std::vector<NearbyEntry>
// (0x40c430 _Ucopy, 0x40c470 _Ufill, 0x40c4a0 _Construct).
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


// FUNCTION: RALLYTROPHY 0x40b8d0
NearbyLists::NearbyLists()
{
}

// FUNCTION: RALLYTROPHY 0x40b930
NearbyLists::~NearbyLists()
{
}

// The entries are the cell's StageBase objects (Stage::FillCells); their nodes go to the draw context's roots.
static inline void AddHandles(std::vector<NearbyEntry>& v, DrawContext* out)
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
// Inserts by distance, the nearest first.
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
// SYMBOL: ?_Ucopy@?$vector@UNearbyEntry@@V?$allocator@UNearbyEntry@@@std@@@std@@IAEPAUNearbyEntry@@PBU3@0PAU3@@Z

// FUNCTION: RALLYTROPHY 0x40c470
// SYMBOL: ?_Ufill@?$vector@UNearbyEntry@@V?$allocator@UNearbyEntry@@@std@@@std@@IAEXPAUNearbyEntry@@IABU3@@Z

// FUNCTION: RALLYTROPHY 0x40c4a0
// SYMBOL: ?_Construct@std@@YAXPAUNearbyEntry@@ABU2@@Z

