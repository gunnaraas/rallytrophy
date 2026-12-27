#ifndef STAGE_GRID_H
#define STAGE_GRID_H
// Formerly include/unk_40fcc0.h.
// Stage object-grid build (0x40fcc0): refreshes every scene object, then registers each object, trigger and
// zone in the grid cell that contains it. Offsets from the pseudocode (analysis/range-409690.md, M5).
#include <memory>
#include <vector>
#include "scene_object.h"
#include <windows.h>
#include "race.h"
#include "stage_base.h"           // 2026-12-15 (iteration 240): StageBase (was GridRef)
#include "stage_cell.h"           // StageCell
struct ColHolder;                  // include/col_model.h

// 2026-12-23 (iteration 318): the whole cell (a StageLoader, include/unk_40c280.h) with the element type of each list; FillCells read
// it through CellLists / StageLoader casts before. Previous lines: commit 66df2da8.
// 2026-12-23 (iteration 319): one cell type (was a struct of its own with the same 0xb0 bytes). Previous lines: commit 73a3db46.

// 2026-12-24 (iteration 343): StageGrid was the Stage (Build and FillCells are its members). Previous lines: commit 8124cf5a.
#endif
