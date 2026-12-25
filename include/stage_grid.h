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
#include "stage_cell.h"           // StageLoader
struct ColHolder;                  // include/col_model.h

#if 0 // 2026-12-23 (iteration 318): views and phantom vectors retired (StageBase, std::vector). Previous lines: commit 66df2da8.
struct GridNodeRef { int pad; SceneNode* node; };  // element of the list at +0x134 and of the cell list at +0x64
// 2026-12-15 (iteration 240): GridRef is StageBase (include/unk_414750.h: ctor 0x416df0, vptr + node). Old line:
#if 0
struct GridRef { GridRef(SceneNode* node); int pad[2]; };      // 0x416df0 (8-byte reference object)
#endif

// vector<T*> layout {alloc, first, last, end}; the size is the out-of-line helper 0x414460.
struct GridPtrVec {
    std::allocator<int> allocator;
    int* first;
    int* last;
    int* end;
    unsigned int Size();                           // 0x414460
    int* Ucopy(int* f, int* l, int* d);            // 0x424320
    void Ufill(int* d, unsigned int n, const int* x); // 0x424350
    void Destroy(int* f, int* l);                  // 0x403130
#if 0 // 2026-12-15 (iteration 240): StageBase (GridRef retired)
    void Ins(GridRef** pos, int n, GridRef** x);   // 0x4bc680 (vector<GridRef*>::_Insert_n)
#endif
    void Ins(StageBase** pos, int n, StageBase** x); // 0x4bc680 (vector<StageBase*>::_Insert_n)
};
// 2026-12-24 (iteration 343): GridFree (operator delete, 0x4bd000) and the alias GridCell had no user left. Previous lines: commit 5d5c5b83.

// vector<GridRef*> with the out-of-line _Insert_n (0x4bc680) as a member.
#if 0 // 2026-12-15 (iteration 240): StageBase (GridRef retired)
class GridRefVec : public std::vector<GridRef*> {
public:
    void Ins(iterator pos, int n, GridRef* const& x);  // 0x4bc680
};
#endif
class GridRefVec : public std::vector<StageBase*> {
public:
    void Ins(iterator pos, int n, StageBase* const& x);  // 0x4bc680
};
#endif
// 2026-12-23 (iteration 318): the whole cell (a StageLoader, include/unk_40c280.h) with the element type of each list; FillCells read
// it through CellLists / StageLoader casts before. Previous lines: commit 66df2da8.
// 2026-12-23 (iteration 319): one cell type (was a struct of its own with the same 0xb0 bytes). Previous lines: commit 73a3db46.

// 2026-12-24 (iteration 343): StageGrid was the Stage (Build and FillCells are its members). Previous lines: commit 8124cf5a.
#endif
