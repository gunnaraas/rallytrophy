/* Stage loader containers (map: analysis/range-409690.md, M4). Elements are VC6 std::vector<> with the 4-byte
 * allocator head: {alloc, first, last, end}. Include after rallytrophy.h. */
#ifndef STAGE_CELL_H
#define STAGE_CELL_H
#include <memory>
#include <vector>
#include <string.h>
#include "trail_queue.h"



// One cell of the stage grid (Stage::cells19c, 0xb0 bytes, ctor 0x40c520, dtor 0x40c5e0): the centre, the five timed
// lists (TimedLists), the track-block entries at 0x60 and the collision models at 0x80. It loads nothing.
class StageBase; class StageDerived; class SceneNode;   // include/stage_base.h
struct ColHolder;                      // include/col_model.h
struct ResetPoint; struct PaceNote;
// The centre is a base: as a member `Vec3 origin` Stage::Stage has too large an inline budget (8683 of 8656 bytes).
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

// Holder of one sound sample, released through DAT_0056b0b0 (0x40c6f0 ctor, 0x40c700 dtor).
// 8 bytes each (the original destroys members at +4, +0xc, +0x14, +0x1c, +0x24; StSample is 0x2c bytes).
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
