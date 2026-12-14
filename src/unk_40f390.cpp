// Stage grid cell population (0x40f390).
#include <string>
#include <vector>
#include <math.h>
#include "unk_481390.h"
#include "load_progress.h"
#include "unk_40b560.h"
#include "unk_40c280.h"
#include "unk_40fcc0.h"
#include "x87_xform.h"

extern float DAT_004e13b4;

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

#define FV(p, o) (*(float*)((BYTE*)(p) + (o)))
#define IV(p, o) (*(int*)((BYTE*)(p) + (o)))

// A grid cell (a StageLoader, 0xb0 bytes) seen through its five own lists at 0x60..0xa0 (StageLoader::w0..w4). The
// original reads them with StageIntVec's inline Size(); std::vector's size() there stops the x/y strength reduction.
struct CellLists { BYTE pad[0x60]; StageIntVec list[5]; };

// NONMATCHING: RALLYTROPHY 0x40f390
// reason: built 2370 vs 2340 bytes, frame 0x80 vs 0x78, 411 insns differ (844 insdiff lines); regalloc: orig keeps gx/gy in eax/edx and cell in ebx, ours gx in edi.
// 2026-12-08: removed the five `*(volatile float*)&diag` reads (plain diag): 2370 bytes / 2150 differing, identical to the volatile version (steering bought nothing).
// Tried 2026-10/11: decl order, this-> direct, pointer-walk/count-down loops, volatile g, cols/rows locals, rd at function scope, cell at function scope, diag sqrt operand orders (no effect).
// Residual: gx/cell slots swapped (orig gx -0x1c, cell -0x2c), diag prologue fld order, loop-2 obj spilled to its own slot (frame +8).
// 2026-11-17: `Vec3Slot p` declared at the top of the type-list loop body (before obj), not inside the != 2 arm: 521 -> 411 insns, invW/invH slots match.
// 2026-12-05 (math.h f-wrapper sweep): no gain: sqrtf at all three sites gives 674 -> 670 insdiff lines but 2148 -> 2149 bytes (size gap +30 unchanged); not kept.
// 2026-12-06 (vector sweep, not kept): the cell is a StageLoader (0xb0 bytes, std::vector<int> w0..w4 at 0x60..0xa0; the raw size/index forms match the original's size() shape). Any std::vector inline in this function (w0.size() in the loop heads only, or operator[] only) stops VC6 strength-reducing the inner x/y loops that the original strength-reduces: 2370 -> 2110..2145 bytes (orig 2340), 411 -> 606..624 insns. So the original did not call vector inlines here.
// 2026-12-06 (rung 10, Sonnet, ~60 compiles): 674 -> 628 insdiff --norm lines (bytes still 2370 vs 2340). Levers kept: `x1 > g->cols` / `y1 > g->rows` operand order (-30 lines) and `float dx = FV(c, 0); dx -= FV(obj, ..);` split subtraction in all five loops (-16; gives the original's fld c / fsub obj). Findings: the header-vector conversion does not apply here (FillCells touches no records48/records2c; GridPtrVec is Build-only); typed StageLoader/GridCell vectors (all five lists or loop 1 only) again lose the inner-loop strength reduction (2109..2142 bytes, 960-1050 lines) because VC6 then enregisters cell/obj/this instead of the original's cell(ebx)/x0(edi)/cell-ptr(esi): the real gap is register priority (orig keeps cell in ebx and gx in eax/[ebp-0x1c]; ours gx in edi, cell spilled). No effect: register/const BYTE* cell, address-taken gx, hoisted/reordered gx/gy/i decls, int i, alias cell copies, CellAt forceinline helper, obj/lim as function-scope variables, operand-swapped radius+obj sums, ch/cw diag forms. A `#define obj <elem->node expr>` in loop 2 (no named obj) gives 619 lines/2367 bytes but is a re-read hack, not kept.
// 2026-12-09 (rung 2, ~200 compiles): loop 2 d2 as `dx = FV(c,0)-p.x; dy = FV(c,8)-p.z; dx*dx+dy*dy` (the original's fld c/fsub p order) and loop-2 bounds order x0,y1,x1,y0 (24 orders tried per loop): 518 -> 504 insdiff --norm lines, 2150 -> 2091 differing, size 2370 -> 2367. No effect: cw/ch/diag operand forms, gx/cell/gy declaration forms and positions, struct {y,x} for gx/gy, volatile/address-taken gx, extra cell reads, p position (arm/function/cell scope: 627-666 lines). Cause left: the original keeps cell in ebx and gx in memory/eax, ours puts gx in edi (frame 0x80 vs 0x78; loop-2 obj in ebx then spilled).
// 2026-12-09 (iteration 120, rung 3b, ~75 compiles): diag as `float s = ch * ch; s += cw * cw; sqrt(s)` (accumulated form) fixes the diag prologue hunk: 504 -> 502 insdiff --norm lines, 2091 -> 2090 differing, size unchanged 2367 (kept, natural). Also with `lim = diag; lim *= K; lim += r;` in all five loops: 484 lines (diag-first fld order) but not kept (steering, no byte gain). Found: `x1 = x0 + nx * 2` (fewer gx refs) flips cell into ebx and g into edi/ecx (all x: 651 lines, subsets 482-733, best mask loops {2,3,5} 482 at 2371), so the cell/gx priority is count-sensitive, but g then leaves esi and the prologue differs; same for y1 = y0 + ny*2 (742-792). No effect: (void)cell refs, duplicated head tests (folded), gx/gy decl forms (in-loop, for-init), cell index operand order, volatile gx/gy/cell (610-750 worse), i++ once after if/else (616), lim operand order/double/after-loop square/volatile square, double ch/cw. Left: cell(ebx)/gx register choice with g kept in esi at entry; loop-2 lim fp block scheduled around the XformT arg setup (orig contiguous); else-arm i++ tail.
// 2026-12-14 (iteration 147, rung 3b, ~100 compiles): 771 -> 644 insdiff --norm lines, 2090 -> 1694 differing, size 2367 -> 2349 (gap +27 -> +9). Kept (natural): ch declared before cw (diag prologue fld order); 0.5f/1.0f/100.0f/25.0f literals for DAT_004e138c/1348/13d4/13d0 (exe values; lim's fld diag; fmul const); loop 1/2 obj typed SceneNode* (boundsA.c/.d, type, local.m, position: g->radius now loaded first); the five lists read as StageIntVec Size()/first[i] through the CellLists view (gx/cell slots -0x1c/-0x2c and esi=g at entry now as original); loop-2 `Vec3Slot p` declared right before X87XformT inside the != 2 arm (frame and the else arm's missing EH store as original, state-0 store placement). No gain: separate loop counters, one i++ after the if/else, int i, x0/x1/y0/y1 orders in loops 1/3, else-arm c forms (c + 0xc in loop, k index, CellLists step), RoundF as one __asm block/inline, margin as a plain float copy (+1 byte), this vs g, cell index forms, diag from g-> directly; real std::vector size() (StageLoader w0..w4) still loses the strength reduction (2142 bytes); retyping StageLoader::w0..w4 as StageIntVec breaks a matched ctor/dtor in unk_40c280.cpp. Left: register names in the list loops (orig cell ebx, i ecx, list begin esi, x0 edi; ours cell edi, i esi, begin ecx, x0 ebx), frame 0x7c vs 0x78, else-arm c init before the n test and n in a register.
// Merge review 2026-12-14 (iteration 147): merged as reported. CellLists is a second view of the StageLoader cell layout (pad[0x60] + StageIntVec list[5]); it replaces ten raw IV(cell, 0x64..0xa8) offsets. The clean fix (StageLoader::w0..w4 as StageIntVec) breaks a matched ctor/dtor in unk_40c280.cpp.
// 2026-12-14 (iteration 156, rung 3b, ~16 compiles): loop-2 arms written `if (obj->type == 2) { all-cells arm } else { transform arm }` (arm order swapped, same behaviour): size 2349 -> 2342 (gap +9 -> +2), differing 1694 -> 1682, insdiff --norm 644 -> 661 (arm layout now differs from the original, which has the != 2 arm first). Kept (natural). No gain: for-header i++ with no per-arm i++ (+20..+30 bytes), else loop as if(n>0)+do/while (+21), else loop with c in the for header (identical), named dist temp before InsertA (+12), `int ent = list[1].first[i]` local (626 lines but 2128 differing, not kept), cols*rows operand order. Left: i/cell/n register assignment in the list-2 loop (orig i edi, cell ebx, n spilled), InsertA arg evaluation order (orig loads obj then entry before the fsub).
// 2026-12-14 merge review: NOT kept: the swapped arms invert the original's block layout (the original lays out the != 2 arm first) and insdiff rose 644 -> 661; size alone does not justify it.
void StageGrid::FillCells()
{
    StageGrid* g = this;
    float invW = 1.0f / g->cellW;
    int mbits = *(int*)&DAT_004e13b4;
    float margin = *(float*)&mbits;
    int gy = 0, gx;
    float invH = 1.0f / g->cellH;
    float ch = g->cellH;
    float cw = g->cellW;
    float s = ch * ch;
    s += cw * cw;
    float diag = (float)sqrt(s);
    for (; gy < g->rows; gy++) {
        for (gx = 0; gx < g->cols; gx++) {
            CellLists* cell = (CellLists*)g->cells + (g->cols * gy + gx);
            unsigned int i;
            for (i = 0; i < cell->list[0].Size(); i++) {
                SceneNode* obj = ((GridNodeRef*)cell->list[0].first[i])->node;
                float r = g->radius + obj->boundsA.d;
                int nx = RoundF((r + diag) * invW) + 1;
                int ny = RoundF((r + diag) * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > g->cols) x1 = g->cols;
                if (y0 < 0) y0 = 0;
                if (y1 > g->rows) y1 = g->rows;
                float lim = diag * 0.5f + r;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++) {
                    for (x = x0; x < x1; x++) {
                        BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                        float dx = FV(c, 0); dx -= obj->boundsA.c.x;
                        float dy = FV(c, 8); dy -= obj->boundsA.c.z;
                        float d2 = dx * dx + dy * dy;
                        if (d2 < lim)
                            ((TimedLists*)(c + 0xc))->InsertB(cell->list[0].first[i], (float)sqrt(d2) - obj->boundsA.d);
                    }
                }
            }
            for (i = 0; i < cell->list[1].Size(); ) {
                SceneNode* obj = ((GridNodeRef*)cell->list[1].first[i])->node;
                if (obj->type != 2) {
                    float r = g->radius + obj->boundsA.d;
                    float rd = r + diag;
                    int nx = RoundF(rd * invW) + 1;
                    int ny = RoundF(rd * invH) + 1;
                    int x0 = gx - nx;
                    int y1 = gy + ny;
                    int x1 = nx + gx;
                    int y0 = gy - ny;
                    if (x0 < 0) x0 = 0;
                    if (x1 > g->cols) x1 = g->cols;
                    if (y0 < 0) y0 = 0;
                    if (y1 > g->rows) y1 = g->rows;
                    float lim = diag * 0.5f + r;
                    lim = lim * lim;
                    Vec3Slot p;
                    X87XformT(&p.x, &obj->boundsA.c.x, obj->local.m, &obj->position.x);
                    int y, x;
                    for (y = y0; y < y1; y++) {
                        for (x = x0; x < x1; x++) {
                            BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                            float dx = FV(c, 0) - p.x;
                            float dy = FV(c, 8) - p.z;
                            float d2 = dx * dx + dy * dy;
                            if (d2 < lim)
                                ((TimedLists*)(c + 0xc))->InsertA(cell->list[1].first[i], (float)sqrt(d2) - obj->boundsA.d);
                        }
                    }
                    i++;
                } else {
                    int n = g->rows * g->cols;
                    BYTE* c = g->cells + 0xc;
                    for (; n > 0; n--) {
                        ((TimedLists*)c)->InsertA(cell->list[1].first[i], 0.0f);
                        c += 0xb0;
                    }
                    i++;
                }
            }
            for (i = 0; i < cell->list[2].Size(); i++) {
                int obj = cell->list[2].first[i];
                float r = margin + FV(obj, 0x28);
                int nx = RoundF((r + diag) * invW) + 1;
                int ny = RoundF((r + diag) * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > g->cols) x1 = g->cols;
                if (y0 < 0) y0 = 0;
                if (y1 > g->rows) y1 = g->rows;
                float lim = diag * 0.5f + r;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                        float dx = FV(c, 0); dx -= FV(obj, 0x1c);
                        float dy = FV(c, 8); dy -= FV(obj, 0x24);
                        if (dx * dx + dy * dy < lim)
                            ((TimedLists*)(c + 0xc))->PushC(obj);
                    }
            }
            for (i = 0; i < cell->list[3].Size(); i++) {
                float rd = diag;
                int obj = cell->list[3].first[i];
                rd += 100.0f;
                int nx = RoundF(rd * invW) + 1;
                int ny = RoundF(rd * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > g->cols) x1 = g->cols;
                if (y0 < 0) y0 = 0;
                if (y1 > g->rows) y1 = g->rows;
                float lim = diag * 0.5f + 100.0f;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                        float dx = FV(c, 0); dx -= FV(obj, 0x30);
                        float dy = FV(c, 8); dy -= FV(obj, 0x38);
                        if (dx * dx + dy * dy < lim)
                            ((TimedLists*)(c + 0xc))->PushD(obj);
                    }
            }
            for (i = 0; i < cell->list[4].Size(); i++) {
                float rd = diag;
                int obj = cell->list[4].first[i];
                rd += 25.0f;
                int nx = RoundF(rd * invW) + 1;
                int ny = RoundF(rd * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > g->cols) x1 = g->cols;
                if (y0 < 0) y0 = 0;
                if (y1 > g->rows) y1 = g->rows;
                float lim = diag * 0.5f + 25.0f;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                        float dx = FV(c, 0); dx -= FV(obj, 0x14);
                        float dy = FV(c, 8); dy -= FV(obj, 0x1c);
                        if (dx * dx + dy * dy < lim)
                            ((StageVecs5*)(c + 0xc))->InsertBack5(obj);
                    }
            }
        }
    }
}

// Stage object-grid build (0x40fcc0).


struct GridRefPad;
struct ModelObj { void Refresh(); };               // original: FUN_004a6d30

// Hand-written x87 block (inline assembler in the original): c * 3x3 rows of m + t -> o.
inline void XformT(float* o, const float* c, const float* m, const float* t)
{
    __asm {
        mov ecx, c
        mov edx, m
        mov eax, o
        mov ebx, t
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [ebx]
        fxch st(1)
        fadd dword ptr [ebx+4]
        fxch st(2)
        fadd dword ptr [ebx+8]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

// VC6 std::vector<int>::insert(end(), 1, x) with the unreachable arms folded away (see StageInsert in unk_40c280.cpp).
static __forceinline void GridInsert(GridPtrVec* v, int* P, const int& X)
{
    if ((unsigned int)(v->end - v->last) < 1) {
        unsigned int s = v->Size();
        int n = v->Size() + (1 < s ? v->Size() : 1);
        int* b = v->allocator.allocate(n, (void*)0);
        int* q = v->Ucopy(v->first, P, b);
        v->Ufill(q, 1, &X);
        v->Ucopy(P, v->last, q + 1);
        v->Destroy(v->first, v->last);
        GridFree(v->first);
        v->end = b + n;
        v->last = b + v->Size() + 1;
        v->first = b;
    } else if ((unsigned int)(v->last - P) < 1) {
        v->Ucopy(P, P, P + 1);
        v->Ufill(v->last, 1 - (v->last - P), &X);
        int* e = v->last;
        for (int* p = P; p != e; ++p)
            *p = X;
        v->last = e + 1;
    } else {
        v->Ucopy(v->last - 1, v->last, v->last);
        int* f = v->last;
        int* d = f;
        f = f - 1;
        for (; P != f; )
            *--d = *--f;
        for (int* p = P; p != P + 1; ++p)
            *p = X;
        v->last += 1;
    }
}

#pragma optimize("a", off)
// NONMATCHING: RALLYTROPHY 0x40fcc0
// 1720 vs 1716 bytes: logic, calls and x87 blocks match; inline-asm helper argument stack slots and the loop-invariant ebx=0 register differ.
// Tried 2026-10-30 night: 292->187 via `float r2 = rr*rr; if (len < r2)` and local GridPtrVec* r/a for the two Ins calls; loop forms/goto/declaration order/pragma flags (a,g,w,t,y,s) no effect; still differs: original loops are unrotated (head test once, i/ebx=0 in regs) and GridInsert block layout/slots.
// Tried 2026-11-01 re-pass: ~25 variants (while/for-header/goto loop heads, volatile zero local for the ebx=0 compare, i/made/attached/ScenePoint/r,a declaration order, self pointer, ++i in progress expr, volatile flags, len-after-r2); none below 187 insns differ; still differs: loop-head layout (original unrotated, i in ecx, ebx=0 live) and GridInsert block layout.
// 2026-11-13 pass: 187 -> 87 insns differ (1722 -> 1709 bytes): loops as `while (1)` + break (unrotated), `++k` in progress expr, GridInsert std::max(1,s) order, e/P!=f/last=e+1 forms, per-loop v=&c->records..; left: ecx/eax regs for nodeFirst[k]->node, branch-3 `mov ecx,eax; add eax,-4` vs lea.
// 2026-11-17: 92 -> 84 insns (1709 -> 1710 bytes): k shares i (one loop var), allRefs.Ins direct, GridInsert f=last;--f. Left: i/made slot swap (made outranks i), orig `mov ebx,eax` nodeFirst copy, `add eax,-4` vs lea/sub (VC6 normalizes += -1 forms), j*0x48 operand order.
// 2026-11-18: 21 -> 19 insdiff --norm lines: first-loop body wrapped in { } with `i++` after the closing brace (store lands after the ScenePoint dtor state reset, fixes H3). Failed: add -4 vs sub -4 (f-1, f+=-1, char/unsigned casts, M param, helper Adv, lea forms: VC6 always emits sub/lea), nodeFirst copy ebx (local nf, helper Front, g/n locals), Slot3 element reg (n/g locals), allRefs.Ins via local a/e (worse), made declared inside block (no change norm, raw worse).
// 2026-11-18 round 2: real std::vector<int>::insert(end(),1,x) / push_back / std::copy_backward(P, last-M, last) / CB() helper / M param / static const 1: all keep `lea eax,[ecx-4]` or `sub eax,4` (real insert: 501 lines, push_back 316). `add eax,-4` appears in matched RecPool::Grow only for the Ucopy(last-M,..) call argument.
// 2026-12-06 (rung 10, Sonnet): 19 -> 2 insdiff --norm hunks (1714 -> 1716 bytes = original size, 1200 -> 29 differing bytes). Levers: the three hand twin pairs (objFirst/objLast, cell and grid nodeFirst/nodeLast) are real std::vector members (header), so `i >= objs.size()`, `!cell->nodes.empty()`, `nodes.front()->node` give the original's size()/empty() shapes and the `mov ebx,eax` copy; refs/allRefs are a GridRefVec (std::vector<GridRef*> + out-of-line Ins 0x4bc680) used as `GridRefVec* r = &cell->refs; r->Ins(r->end(), 1, made)` and the same through a local `a` for allRefs (local this pointers give the original's lea-ecx-before-push-1 order); second loop `unsigned int n = nodes.size();` before `++i` in the progress expression. Only left: both GridInsert `last - 1` sites emit `sub eax,4` where the original has `add eax,-4` (re-tried f--, f -= 1, &f[-1], f + (-1), char/int casts, d - 1, real std::copy_backward: no change).
// 2026-12-06 rung 10 corpus pass (~45 compiles, still 29 bytes): every in-place form of `f = last - 1` (f += -1, f + -1, unsigned/int M variables, GridInsert taking `unsigned M` like the real insert(P, M, X), char* arithmetic, own copy_backward template, forceinline Minus/Back helpers) compiles to `sub eax,4`; forms that name the source separately (d - 1, last - 1 into a new variable) give `lea eax,[ecx-4]` (478 differing bytes). The corpus shows `add reg,-4` only as the pushed ARGUMENT `last - 1` of the _Ucopy call (RecSlot/HashPool/TimedLists vectors), never for a loop-entry pointer; real vector<int> copy_backward (TimedLists::PushC 0x40b560) emits lea. VC6 insert reads _Last directly: `_Ucopy(_Last - _M, _Last, _Last); copy_backward(_P, _Last - _M, _Last); fill(_P, _P + _M, _X); _Last += _M;`.
// 2026-12-08 (z1, ~55 compiles, 29 -> 12 differing bytes at 1716): loop 1 var i, loop 2 reuses i (store to home), loops 3/4 share ONE other var `k` (i/k split fixes loops 3-4 register style and i/made/rec slot sharing); made declared in its block; GridFrac inline helper (no effect). Left: fild temp slot (orig [ebp-0x14], ours -0x34 / i home -0x10), `push ecx` vs fidiv order in loop 2, two `add eax,-4` vs `sub eax,4`. Failed: loop-2 own var q/k (loops 3-4 register style flips, 360+), int done locals, j/m ints (39). (Merge 2026-12-08: the no-effect GridFrac helper was dropped, still 12.)
// 2026-12-08 (a2, ~12 compiles, still 12 at 1716): function-scope int temp t/u for the fild value (t = i + 1 / t = ++i, one or two vars), function-scope n, `++i;` before the division (34), (float)(int)n / int n / inline nodes.size() / (i + 1) in loop 2 (773-826, size drops): no change in the fild slot or push ecx order.
// 2026-12-08 (q5, rung 7, ~5 compiles, still 12 at 1716): LoadSpan-typed forceinline Frac(int done, int total, const LoadSpan&) for both progress expressions (size 1704, 1168 differing: inlined param slots reshuffle registers); named int d1/d2 for the fild value (no change). fild temp [ebp-0x14] vs ours and `push ecx` order and two `add eax,-4` remain.
// 2026-12-08 (q5 pass 2, ~60 more compiles, still 12 at 1716): findings: original fild temp [ebp-0x14] shares the slot of the XformT/Slot3 argument temps and loop-3 x; ours is a late compiler temp (-0x34; loop 2 uses the i home). Progress expression forms (start-first, span-first, reciprocal, parenthesised, (int)n, implicit n, const n, int n, i+1 then i++): same 12 or 350-900 worse. Scopes: made at body/function scope (35/51), temp/done int locals at function/block scope (folded away by VC6), blocks around loop 1/2/both, k inside loops, i/k declaration order: no change. `add eax,-4`: negative int variable, static const -1, unsigned M, (int)f - 4, f--, &last[-1], last-1 first (467): no change; GridPtrVec/GridInsert retyped to BYTE** elements (records are BYTE* addresses): still 12.
// 2026-12-09 (slot pass, ~14 compiles, still 12 at 1716): the original's loop 2 var is a pure register (esi, no home store) so its fild temp is [ebp-0x14]; a separate `q` for loop 2 fixes both loop-2 hunks (fild slot and push ecx order) but loop 4 then loads the records2c base straight into eax (orig: via esi), 362+ bytes and size 1714, for any k/i/q/m mix in loops 3-4. SetProgress after the block's closing brace: EH-state store moves (worse).
// 2026-12-09 (rung 5, brute force, ~330 compiles, still 12 at 1716): permute.py 2 seeds x 40 rounds, declorder.py (nothing to permute), reorder.py (source order already best), 11 hand variants (Slot3 temp, loop-4 while form, unsigned/int loop compares, 0x2c*k operand order, len term order, bool attached, record decl order, nodes.size() inline): none below 12.
// 2026-12-09 (rung 6, context, ~105 compiles, still 12 at 1716, FillCells unchanged 2091): not a symbol-table reactor: 0..30 unused typedefs at file top, after the last include, and 0..30 external dummy functions before Build change no byte. Also no effect: pragma optimize a/w/on/removed, GridInsert inline/extern forceinline/template, naked function before Build or before FillCells, extra function after Build; only `static` (non-inline) GridInsert changes it (1562 bytes, size 1015).
// 2026-12-13 (iteration 126, rung 3b, ~80 compiles, still 12 at 1716, FillCells unchanged 2090): `add eax,-4` occurs in the whole exe only at these two sites plus 22 `push eax; push eax; add eax,-4; push eax` Ucopy(last - M) arguments; every other insert's loop entry is `mov edx,[esi+8]; lea eax,[edx-4]; mov ecx,edx` (temp in edx, d copied after). With unsigned M: `d = last; f = last - M` / for-init / std::copy_backward / own CopyBack(F,X,L) arg orders / retyped d / register / (void) refs / split --d;--f all give `mov ecx,[esi+8]; lea eax,[ecx-4]` (load lands in d, 467); `f = last - M; d = f + M` and CopyBack(P, last - M, M) put the load in f but emit `sub eax,4; lea ecx,[eax+4]` (368); in-place f -= M / f += -M / f = f + (0 - M) / (unsigned)-1: sub. Fild slot: loop-2 q (block or function scope, any i/q/k decl order) puts q's home with cell at -0x34 and loop 1's temp follows it (orig: both at -0x14 with x); q + i for loops 3-4 fixes all slots except the fild temps but moves the register base from loop 4 to loop 3 (371); records2c base spellings (i lever) do not move it; a function-scope address-taken int x shared by the fild and loops 3-4 grows the frame (789+).
// original: FUN_0040fcc0
// 2026-12-13 (iteration 131, rung 3b, ~50 compiles + probes, 12 -> 8 at 1716, insdiff --norm 6 -> 4, FillCells unchanged 2090): kept (natural): a function-scope `done` count used as the loop-1 progress value (`done = i + 1;` before SetProgress) and as the loop-2 counter, with i back for loops 3-4 (drops k). This fixes loop 2's push ecx order and keeps loop 4's register records base (the lead's q-only form moved it to loop 3, 371; `done + 1` then `done++` in loop 2 brings that back, 371). Left: both filds at -0x34 (done's home and loop 1's codegen temp share the cell/new-temp slot; orig -0x14 with f/x), two `sub eax,4`. Probes (scratch/probe): a fild home or int->float codegen temp (count 2) joins the LAST-created compatible slot in simple functions, but in an EH loop it gets a new slot; here only the cell slot is compatible, so the loop-1 memory locals in -0x30..-0x14 block it. No effect on the slot: done int/unsigned, declared before/after i or in one declarator, statement vs in-expression `done = i + 1`, SetProgress outside the block (EH store moves, 62), for-form loop 2, `++done;` statement, cell function-scope and reused in loops 3-4, new via inline helper; done shared with loop-3 x grows the frame (1745). add -4: probes show `add eax,-4` is VC6's `lea eax,[eax-4]` peephole (pushed Ucopy argument: CSE temp dies into the new value); the original needs the reloaded last in an anonymous temp copied to d BEFORE f = temp - 1; every form tried (named t, char*/unsigned t, const ref, VecEnd() inline returns, (d = last) - 1, f = d - 1, d = last; f = last - 1) puts the load in d (lea, 463-467) or keeps f in place (sub).
// original: FUN_0040fcc0
// Merge review 2026-12-13: the shared `unsigned int done` (progress value in loop 1 via `done = i + 1`, loop-2 counter)
// is a reuse chosen for the slot (the loop-1 assignment is a one-use temp): steering in a non-exact function, NOT
// merged; saved as a lead (8 bytes). Source unchanged (12 bytes).
// 2026-12-14 (iteration 148, rung 3b, ~60 compiles, still 12 at 1716, FillCells unchanged 2349): FillCells-style typing does not apply: records48/2c as StageIntVec (CellLists list[3]/[4] or cast) changes Size() semantics, 1782 bytes. add -4: original loads last into eax, copies to ecx, then `add eax,-4` (anonymous temp as f base); tried GridInsert with unsigned M (f -= M, f - M, f + (0 - M), char* M*4, (int)M), integer-add form (unsigned)f + 0xfffffffc (VC6 canonicalises to sub), inline copy_backward helper GCB(F,L,X) in all 6 parameter orders / by-pointer getters GLast()/GLastM() / std::copy_backward / const ref to last (all load into ecx + lea, 465-467). Left: two `add eax,-4`, fild/push ecx order (done lead, 8 bytes, unchanged).
void StageGrid::Build()
{
    unsigned int i = 0;
    while (1) {
        if (i >= objs.size())
            break;
        {
        SceneNode* o = objs[i];
        unsigned int fl = o->flags;
        if ((fl & 0x10) == 0) {
            if (o->type != 2 && o->type != 5)
                o->SetFlag04(1);
            if (o->type == 1)
                ((ModelObj*)o)->Refresh();
        }
        ScenePoint p;
        XformT(&p.x, &o->boundsA.c.x, o->local.m, &o->position.x);
        GridCell* cell = Cell(&p.x);
        int attached = 0;
        if ((fl & 0x20) == 0 && o->type != 2 && !cell->nodes.empty()) {
            SceneNode* f = cell->nodes.front()->node;
            ScenePoint d;
            XformT(&d.x, &f->boundsA.c.x, f->local.m, &f->position.x);
            d.x -= p.x;
            d.y -= p.y;
            d.z -= p.z;
            float len = d.z * d.z + d.y * d.y + d.x * d.x;
            float rr = f->boundsA.d + o->boundsA.d;
            float r2 = rr * rr;
            if (len < r2) {
                o->AttachTo(f);
                attached = 1;
            }
        }
        if (!attached) {
            GridRef* made = new GridRef(o);
            GridRefVec* r = &cell->refs;
            r->Ins(r->end(), 1, made);
            GridRefVec* a = &allRefs;
            a->Ins(a->end(), 1, made);
        }
        label->SetProgress((float)(int)(i + 1) / (float)objs.size() * DAT_00508468.span + DAT_00508468.start);
        }
        i++;
    }
    unsigned int k;
    i = 0;
    while (1) {
        if (i >= nodes.size())
            break;
        nodes[i]->node->Slot3();
        unsigned int n = nodes.size();
        label->SetProgress((float)(int)++i / (float)n * DAT_00508460.span + DAT_00508460.start);
    }
    for (k = 0; (int)k < count48; k++) {
        BYTE* rec = records48 + k * 0x48;
        int x = (int)rec;
        GridCell* c = Cell((float*)(rec + 0x30));
        GridPtrVec* v = &c->records48;
        GridInsert(v, v->last, x);
    }
    for (k = 0; (int)k < count2c; k++) {
        BYTE* rec = records2c + k * 0x2c;
        int x = (int)rec;
        GridCell* c = Cell((float*)(rec + 0x14));
        GridPtrVec* v = &c->records2c;
        GridInsert(v, v->last, x);
    }
}
