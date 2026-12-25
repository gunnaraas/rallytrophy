/* Stage loader containers (map: analysis/range-409690.md, M4). Elements are VC6 std::vector<> with the 4-byte
 * allocator head: {alloc, first, last, end}. Include after rallytrophy.h. */
// Formerly include/unk_40c280.h.
#ifndef STAGE_CELL_H
#define STAGE_CELL_H
#include <memory>
#include <vector>
#include <string.h>
#include "trail_queue.h"



// Five vectors at 0x00..0x4f (ctor 0x40b8d0, dtor 0x40b930; both out of line). 0x40c280 is vector::insert(end(), 1, x)
// of the 5th (the vector at 0x40).
// 2026-12-24 (iteration 336): StageVecs5 was the TimedLists (include/unk_40b560.h). Previous lines: commit f36ec135.

// The stage loader object: base vectors at 0x0c, own vectors at 0x60..0xa0 (ctor 0x40c520, dtor 0x40c5e0).
// The head at 0x00 has an empty dtor (EH state 0); the own vectors are real std::vector<int> (no unwind states).
#if 0
struct StageHead { BYTE b[0xc]; ~StageHead() {} };
class StageLoader {
public:
    StageHead unk0;
    StageVecs5 base;                       // 0x0c
    BYTE unk5c[4];
    std::vector<int> w0, w1, w2, w3, w4;     // 0x60, 0x70, 0x80, 0x90, 0xa0
    StageLoader();                         // 0x40c520
    ~StageLoader();                        // 0x40c5e0
};
#endif
// 2026-12-15 (iteration 229): StageLoader is the grid cell (Stage::cells19c, was the StCell view of stage.h): origin x / y / z, the five timed lists (TimedLists, the base of
// the cell's checkpoint / handle lists), the track-block entries at 0x60 and the collision models at 0x80. Old text above.
#if 0 // 2026-12-15 (iteration 240): the track-block entries are StageDerived (include/unk_414750.h; StGridEntry retired)
struct StGridEntry;
#endif
// 2026-12-23 (iteration 319): StPtrVecIns / StEntryVec retired, StageLoader's five lists are typed vectors (GridCell of include/unk_40fcc0.h is this
// struct now). Previous lines: commit 73a3db46.
class StageBase; class StageDerived; class SceneNode;   // include/stage_base.h
struct ColHolder;                      // include/col_model.h
struct ResetPoint; struct PaceNote;
// 2026-12-24 (iteration 348): was StageHead (x, y, z of the cell centre). Previous lines: commit 136fa465.
// 2026-12-25 (iteration 355): CellOrigin, its base, was the Vec3. As a member `Vec3 origin` Stage::Stage has too large an inline budget (8683 of 8656 bytes). Previous lines: commit 97095b5e.
// 2026-12-24 (iteration 348): was StageLoader (one cell of the stage grid (0xb0 bytes); it loads nothing). Previous lines: commit 136fa465.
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
// 2026-12-15 (iteration 219): 8 bytes each (the original destroys members at +4, +0xc, +0x14, +0x1c, +0x24; StSample is 0x2c bytes). Old line:
#if 0
struct SampleDt { ~SampleDt() {} };   // empty-destructor members only reproduce the original unwind state 4
#endif
// 2026-12-24 (iteration 336): the five members are the pairs of the surface sound (SurfaceSound of include/unk_4666a0.h, SurfSlot of
// src/unk_414fe0.cpp). Previous lines: commit f36ec135.
// 2026-12-25 (iteration 355): SoundPair was the Vec2. Previous lines: commit 97095b5e.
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
