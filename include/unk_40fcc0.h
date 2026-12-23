#ifndef UNK_40FCC0_H
#define UNK_40FCC0_H
// Stage object-grid build (0x40fcc0): refreshes every scene object, then registers each object, trigger and
// zone in the grid cell that contains it. Offsets from the pseudocode (analysis/range-409690.md, M5).
#include <memory>
#include <vector>
#include "scene_object.h"
#include <windows.h>
#include "unk_481390.h"
#include "unk_414750.h"           // 2026-12-15 (iteration 240): StageBase (was GridRef)
#include "unk_40b560.h"           // TimedLists
struct ColHolder;                  // include/unk_419f00.h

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
void __cdecl GridFree(void* p);                    // 0x4bd000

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
struct GridCell {
    float x, y, z;                                 // 0x00: cell origin
    TimedLists lists;                              // 0x0c: filled by FillCells
    BYTE pad5c[4];
    std::vector<StageDerived*> nodes;              // 0x60: the track-block entries
    std::vector<StageBase*> refs;                  // 0x70: loose objects
    std::vector<ColHolder*> colModels;             // 0x80: collision models
    std::vector<struct Checkpoint*> records48;     // 0x90
    std::vector<struct NpfRec*> records2c;         // 0xa0
};

class StageGrid {
public:
    void Build();                                  // 0x40fcc0
    void FillCells();                              // 0x40f390
    BYTE pad0[0x68];
    std::vector<SceneNode*> objs;                  // 0x68: first at 0x6c, last at 0x70
    BYTE pad78[0x130 - 0x78];
    float radius;                                  // 0x130
    std::vector<StageBase*> nodes;                 // 0x134: first at 0x138, last at 0x13c
    std::vector<StageBase*> allRefs;               // 0x144
    BYTE pad154[0x188 - 0x154];
    float cellW;                                   // 0x188
    BYTE unk18c[4];
    float cellH;                                   // 0x190
    int cols;                                      // 0x194
    int rows;                                      // 0x198
    GridCell* cells;                               // 0x19c
    BYTE pad1a0[0xa04 - 0x1a0];
    int count48;                                   // 0xa04
    struct Checkpoint* records48;                  // 0xa08
    BYTE pad_a0c[0x1364 - 0xa0c];
#if 0 // 2026-12-15 (iteration 238): LoadingLabel is LoadScreen (include/load_screen.h)
    LoadingLabel* label;                           // 0x1364
#endif
    LoadScreen* label;                             // 0x1364
    BYTE pad1368[0x24c8 - 0x1368];
    struct NpfRec* records2c;                      // 0x24c8
    int count2c;                                   // 0x24cc
    // 2026-12-23 (iteration 317): the loading bar inside one phase, written out in Build before.
    void Progress(float done, float total, const LoadSpan& phase) { label->Draw((done / total) * phase.span + phase.start); }
    GridCell* Cell(float* pos);                    // 0x411080
};
#endif
