// The containers of the stage loader: the cells of the stage grid and the sample holder. Include after rallytrophy.h.
#ifndef STAGE_CELL_H
#define STAGE_CELL_H
#include <memory>
#include <vector>
#include <string.h>
#include "pace_note_queue.h"



// One cell of the stage grid (Stage::gridCells, 0xb0 bytes): the center, the five lists (NearbyLists), the track-block
// entries at 0x60 and the collision models at 0x80. It loads nothing.
class StageBase; class StageDerived; class SceneNode;   // include/stage_base.h
struct ColHolder;                      // include/col_model.h
struct ResetPoint; struct PaceNote;
// The center must stay a base class for the match of Stage::Stage.
class StageCell : public Vec3 {             // the cell centre
public:
    NearbyLists lists;                      // 0x0c
    BYTE unk5c[4];
    std::vector<StageDerived*> nodes;      // 0x60: the track-block entries
    std::vector<StageBase*> refs;          // 0x70: loose objects
    std::vector<ColHolder*> colModels;     // 0x80: collision models
    std::vector<ResetPoint*> resetPoints;  // 0x90
    std::vector<PaceNote*> paceNotes;        // 0xa0
    StageCell();                         // 0x40c520
    ~StageCell();                        // 0x40c5e0
};

// Holds one sound sample, which is released through g_soundSystem.
class SampleHolder {
public:
    Sample* sample;                // 0x00
    Vec2 pitchRange;          // 0x04: speeds between which the rate goes from pitchMinMax.x to .y
    Vec2 pitchMinMax;         // 0x0c
    Vec2 volRange;            // 0x14
    Vec2 volMinMax;           // 0x1c
    Vec2 atten;               // 0x24: near and far distance
    SampleHolder();                // 0x40c6f0
    ~SampleHolder();               // 0x40c700
};
#endif
