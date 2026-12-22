// Stage checkpoint / zone helpers 0x414750-0x414fb0.
// 2026-12-14 (iteration 173): split off unk_414750.cpp: zone/checkpoint helpers 0x414870..0x414fb0 (segment 0x414861..0x416de0).
// 2026-12-15 (iteration 234): the full Stage first (Stage::AddPoint, the TrackOwner view is retired).
#include "stage.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "rallytrophy.h"
#include "unk_414750.h"

struct F3 { float x, y, z; };
extern float DAT_004e13e0;

// FUNCTION: RALLYTROPHY 0x414870
// Nearest-zone scan. Use `continue` exits with the `always` case in an else arm (gives the original's edi/ebx
// registers). Sum each dot product in three statements like d2 (one expression makes VC6 emit the z term first);
// `double best` seeded from DAT_004e13e0.
// History: analysis/history/unk_414750.md
// 2026-12-15 (iteration 234): Stage member (was ZoneStage::FindZone; first / last = Stage::cameraZones).
// 2026-12-15 (iteration 236): the zones are Cameras (ZoneInfo retired): position, local rows, farPlane (the range), flag.
Camera* Stage::FindCameraZone(const float* p)
{
    Camera* found = 0;
    double best = DAT_004e13e0;
    float d2;
    for (Camera** it = cameraZones.first; it != cameraZones.last; ++it) {
        Camera* z = *it;
        F3 d;
        d.x = p[0];
        d.y = p[1];
        d.z = p[2];
        d.x -= z->position.x;
        d.y -= z->position.y;
        d.z -= z->position.z;
        d2 = d.y * d.y;
        d2 += d.z * d.z;
        d2 += d.x * d.x;
        if (d2 < best && d2 < z->farPlane * z->farPlane) {
            if (!z->flag) {
                float t = d.y * z->local.m[9];
                t += d.z * z->local.m[10];
                t += d.x * z->local.m[8];
                if (!(*(unsigned*)&t & 0x80000000)) {
                    float a = d.y * z->local.m[1];
                    a += d.z * z->local.m[2];
                    a += d.x * z->local.m[0];
                    if (fabsf(a) - 3.0f < t) {
                        float b = d.y * z->local.m[5];
                        b += d.z * z->local.m[6];
                        b += d.x * z->local.m[4];
                        if (fabsf(b) - 3.0f < t) {
                            best = d2;
                            found = z;
                        }
                    }
                }
            } else {
                best = d2;
                found = z;
            }
        }
    }
    return found;
}

// Vector with an empty destructor and the out-of-line operator- (0x414330); the live copies give the original its EH frame.
// 2026-12-15 (iteration 230): TrkVec retired; AddPoint uses Vec3 (operator- 0x414330; `Vec3 pos(*(Vec3*)&body->m[12])` copies as ints like the original, the three-float constructor gives fld/fstp: 32 bytes differ). Exact:
#if 0
struct TrkVec { float x, y, z; ~TrkVec() {} TrkVec operator-(const TrkVec& o) const; };
#endif

// fakematch: y*y is computed into its own statement first so VC6 squares the deeper x87 value (y) before z.
static __forceinline double SumSq(double z, double y) { double yy = y * y; return yy + z * z; }

// Appends a track point at the body's current position once it is more than 10 units from the last one.
// FUNCTION: RALLYTROPHY 0x4149d0
// Exact through three fakematch shapes: x*x as a shared double, the float-cast compare (fcomp dword), and SumSq
// computing y*y in its own statement (VC6 otherwise squares the top-of-stack z first). Keeps push_back for the insert.
// 2026-12-09 (iteration 114): ~35 compiles of fakematch-free forms (plain sum compared and sqrt'd, float/double locals, LenSq/Len forceinline helpers, every x/y/z association): all 296-318 bytes vs 324, 116-154 differing; VC6 CSEs the squares, only the xx double temp + SumSq keep the original's partial reuse.
// History: analysis/history/unk_414750.md
// 2026-12-15 (iteration 234): Stage member (was TrackOwner::AddPoint: obj = trackObj, pts = trackPoints).
void Stage::AddPoint()
{
    int n = trackPoints.Size();
    int i = n - 1;
    TrackObj* o = trackObj;
    TrackBody* body = o->body;
    Vec3 pos(body->m.translation());
    TrackPoint* p = trackPoints.first;
    Vec3 d = pos - *(Vec3*)p[i].pos;
    double xx = d.x * d.x;  // fakematch: double temp keeps x*x live on the x87 stack across the sqrt
    if ((float)(d.z * d.z + d.y * d.y + xx) > 100.0f) {  // fakematch: float cast gives the fcomp dword compare
        TrackPoint tp;
        tp.index = n;
        memcpy(&tp, &o->body->m, 0x40);
        tp.distance = (float)sqrt(xx + SumSq(d.z, d.y)) + trackPoints.first[i].distance;
        trackPoints.push_back(tp);
    }
}

struct CpCell {
    BYTE unk0[0x30];
    std::vector<Checkpoint*> cps;         // 0x30 (cell+0x3c)
};
struct CpSection {                        // a stage cell: the checkpoints that pass through it
    BYTE unk0[0xc];
    CpCell cell;                          // 0xc
};
struct CpTable {                          // the stage's checkpoint array (filled by LoadReset)
    int count;                            // 0 (stage+0xa04)
    Checkpoint* items;                    // 4 (stage+0xa08)
    int Clamp(int idx)                    // idx limited to [0, count - 1]
    {
        if (idx < 0) return 0;
        if (idx >= count) return count - 1;
        return idx;
    }
};
struct CpStage {
    CpSection* Find(Vec3* p);             // 0x411080
    BYTE unk0[0xa04];
    CpTable table;                        // 0xa04
};

// Nearest checkpoint to position among those of its cell, then moved back by flag steps (clamped to the stage).
// NONMATCHING: RALLYTROPHY 0x414dc0 (built 471 vs orig 478 bytes; orig keeps this in edi and re-reads the cell vector each iteration with an index loop, built strength-reduces to a pointer walk and reallocates registers; tried At/Size helpers, F3 copy, best=*it; 12-03: py/pz float locals, ScenePoint/F3m declare-then-assign + operator-= (folded to identical code, ScenePoint adds EH: 485), by-value F3 copy (515): orig dword-copies p[1]/p[2] to stack per iteration, not reproduced; 12-04: ~40 more variants, none better at the size: ref-to-first (`T**& first`), SceneVec-style Size()/operator[] member (458, 273 differing), cached f0 for the size test + v.first[i] (453), CpCell* cell local, per-iteration Vec3 copy of *position (484, 274: reproduces the y/z dword copies but pays +6), hoisted px/py/pz (468, 250: floats stay on the x87 stack); strength reduction of the index loop never went away, and orig's cached first for the size test with re-read for the index is unexplained)
// 12-06 rung 10: 297 -> 8 differing bytes, size exact (478). Levers: the cell list is a real std::vector<Checkpoint*> (size()/operator[] stop the hoisting/strength reduction and give the cached-first loop test); position copied into a local float[3] per iteration (x forwarded, y/z dword-copied); the fallback is a static TrackPoint (int index = 0 makes VC6 keep a zero register, so best gets ebp); count/items as a CpTable sub-object with an inline Clamp (the clamp's count is not CSE'd with the guard's, as in the original). Left: the guard's count load goes to eax after `mov ecx,eax` instead of edi before it (3 instructions); ~60 variants of decl order, cell ptr/ref/accessor, count local/reuse of i, nested ifs, Count()/Empty() helpers, clamp helper shapes did not move it.
// 12-06 (rung 10, fresh eyes): still 478/8. orig loads the count into edi (this is spilled at [esp+0xc]) BEFORE `mov ecx,eax`, we load it into eax after; no effect: count local before/after cell/best, count via CpTable&/int* alias, count reused as the loop index `i` (same 8), sec->cell.cps at each use instead of a cell pointer (475/268), count local before cell (475/268).
// 12-08 (rung 1, iterations 65-69 levers): still 478/8; ~30 compiles: has-bool/count local before or after cell, Find inside the cell expression, CpTable&/ptr alias, best before Find, cps.empty()/>0/bare truthiness, swapped condition order (274), early-return and goto fallback shapes, Usable() member on CpStage; SumSq/squaring-order does not apply (loop body already matches), count load stays in eax after `mov ecx,eax`.
// 12-08 (rung 2, iteration 71 rotation lever): still 478/8; ~70 compiles: named locals in the def branch/before the static (zero/back/pos copies), count as `i` shared with the loop index (before/after cell/before Find), unka04 member read, const/unsigned/register count locals, CpTable ref/ptr at several points, tail return/clamp reshaping, best declared late, cell and count orderings; all 8 differing (count in eax after `mov ecx,eax`), cell/count reordering costs 268+.
// 12-08 (rung 7, types and layout): still 478/8; ~10 compiles: unsigned count (adds jae in FUN_00414fb0 too, 9), Stage::unka04 member for guard/clamp (8, same), count as `i` assigned in the guard (8), count local before cell (268), !(count==0 || empty()) (8), inline clamp on unka04 (273); the guard count still lands in eax after `mov ecx,eax`. Follow-up (~25 more compiles): every reader of 0xa04/0xa08 (stage.h unka04/arra08, unk_481390.h unka04, unk_40fcc0.h count48/records48, unk_4807d0/unk_4856e0/unk_481390 loops) is a plain int count + pointer, so no container layout to derive; Empty()/Count()/size() members on CpTable (8/8/9), CpStage::HasCps(cell) (8), forceinline NonEmpty(table) (8), unka00 sibling field (8), empty ctor (8), best before Find (12), cell inside guard/ cps ref (268-306), count local before Find (497): no change.
// 12-08 (rung 9, 1.00 witness): 1.00 (0x413430, bsize cut at 288 by tools) has the SAME shape: `mov edi,[edi+0xa08]` before `mov ecx,eax`, cell add 0xc, same loop and clamp; only the count/items offsets differ (0xa08/0xa0c vs 0xa04/0xa08), so no source edit between builds and the compiler produced this order twice from one source. Still 478/8; ~45 compiles + 5 permute rounds (seed 7, no gain): count local/i between Find and cell (cell add folds into offsets, 475/268), cell via forceinline CpSection::Cell(), no st local / `this` casts at Find, guard, or tail (8), `&` / `>0` / `0!=` / ternary guard forms (8-312), i assigned in guard or before Find (8/497). Orig loads the count while Find's eax is still live, so it is not a plain statement order of our shape.
// 12-08 (iteration 90, register ranking): still 478/8; ~185 compiles: 174 scripted combos of decl order over {st, sec, cell, best, cnt-copy, st2 = copy of this used only for the tail clamp/items} x guard `cnt != 0` / `cnt` (best 8, none exact; best-first orders 12), plus count copy reused in an inline clamp (476/110), cnt before Find (497/186), this copy declared after Find, tail re-cast of this, st declared after Find, count via const int* (all 8). Ranking copies of this or the count did not move the guard load into edi.
// 12-09 (rung 5, brute force): still 478/8; permute.py 40 rounds x ~10 (seed 11, best 8, no gain) + 11 hand variants (guard order, cell/best order, 0<count, unsigned i, this cast after Find, n assigned in guard, fused clamp/return, bestD2 hoisted, CpCell&, !(a||b), count && !empty()): all 8 (or worse), count load stays in eax after `mov ecx,eax`.
// 12-09 (rung 6, context): NOT a symbol-table reactor, still 478/8: 0..30 unused typedefs at file top, after the includes, 0..30 dummy functions right before it, 0..30 dummy structs (124 compiles) never changed a byte; Find declared const / float* / Vec3& / int-returning / via forceinline wrapper or FindCell wrapper: 8 (CpCell*-returning Find 475/268, __fastcall 479/275, static 480/279); function moved after LoadReset (address order) or to file end: 8.
// 2026-12-13 (iteration 129, rung 3b, ~85 compiles): still 478/8. Exe-wide search: `call; mov R,[R+N]; mov ecx,eax` occurs nowhere else (no corpus twin). Tried lever (j)/(e) 2-ref count locals (`n != 0 && n != 0`, `n ? n : n`, `if (n == 0) n = 0`, `(n|n)`, `n == n`), also as the loop index `i` (all 495/278: n stays in eax, this moves to ebp, best to memory; single-ref forms fold back to 8); `i -= i` / `i ^= i` loop init (8); lever (l) extra int temps (position/flag/zero copies, `nz` flag: 8); forceinline Usable(int, cell)/NonZero(int)/vector& helpers (8, non-inline 483); CellOf()/raw-offset/`sec[sec?0:0]` cell after an n read (cell folds into sec, 475/268: n still takes eax, sec moves to edx); volatile count reads (cmp [edi+0xa04] mem operand, 476+); Find through a grid sub-object; bool `ok` guard, nested ifs, comma `best = 0`. The count temp always prefers eax, even when sec is live there; the original's edi needs count to be a register web, not seen yet.
// 2026-12-13 (iteration 142, rung 3b, ~42 compiles): still 478/8 (2 insns). Orig reuses edi (`this`, dead after the load) for the count (`mov edi,[edi+a04]` straight after Find) and the loop index reuses edi; ours puts the count temp in eax. New tries, all 8 or worse: forceinline HasCps/NearImpl(st,...)/CellIfAny helpers (8/278/268), count local before/after best/const/`i` declared outside, single-exit result var (278), Find without sec local / cell reference / st declared after Find / best first (8-12), `& ` and ternary guards (312/253), `>0`/`>0u`/unsigned index (246/245/221), `first` pointer for cps (299), while loop, `++i`/`i += 1`, `-flag + index`, 1e9f. Lever (s)/(o)/(q)/(t) do not apply (no x87 order or slot hunk).
// 2026-12-15 (iteration 228, rung 1, ~4 compiles): still 478/8. Type finding: the cell's checkpoint list is TimedLists::d (include/unk_40b560.h): Find is Stage::Cell 0x411080 (StCell*), `add ecx,0xc` is &cell->lists, d sits at lists+0x30 (filled as ints by TimedLists::PushD 0x40c0d0). CpCell -> TimedLists with `(Checkpoint*)d[i]`: same 8; the whole function on the real Stage (stage.h first, `&Cell(&position->x)->lists`, checkpointCount, the clamp through a CpTable view of &checkpointCount): same 8; plain clamp on checkpointCount/arra08: 480/273; a std::vector<int>* straight to d: 466/303. The guard count still loads into eax after `mov ecx,eax`.
// 2026-12-17 (iteration 250, ~2 compiles): still 478/8. Orig disassembly: count goes into edi (`this`, spilled at [esp+0xc] before Find; the clamp re-reads this and the count from memory), then `mov ecx,eax`; tried the count as loop index declared before the guard (`int i = count; if (i != 0 ...) for (i = 0; ...)`): same 8.
// 2026-12-18 (iteration 268, ~6 compiles, levers of iterations 264-267): still 478/8. Lever (c): sec in its own block
// (`CpCell* cell; { CpSection* sec = st->Find(position); cell = &sec->cell; }`): identical. Jump-threading lever (`unsigned n = 0;
// if (st->table.count != 0) n = cell->cps.size(); if (n != 0)`): VC6 threads the exits but stores n and keeps the count in eax
// (479 / 250). `(cell = &sec->cell)->cps.size()` after the count test in the guard: 475 / 268 (with best first 473 / 267);
// `CpCell* cell = &st->Find(position)->cell;`: 8. /FAs: st is copy-propagated into `this` (home -16, edi in the first region),
// and the guard's count is a one-use temp web that takes eax once `mov ecx,eax` frees it. Levers (a) / (b) / (d): no slot hunk,
// no commutative operand pair, and count / i as one variable was tried (the count def stays its own web).
// 2026-12-22 (iteration 302, c2 register rule, NOTES): a web takes the cheapest allowed register, first of eax ecx edx esi edi ebx ebp on a
// tie. The count in edi needs either the four before it taken, or a copy preference for edi. 9 more variants did not produce it.
Checkpoint* Stage::NearestCheckpoint(Vec3* position, int flag)
{
    static TrackPoint def;
    CpStage* st = (CpStage*)this;
    CpSection* sec = st->Find(position);
    CpCell* cell = &sec->cell;
    Checkpoint* best = 0;
    if (st->table.count != 0 && cell->cps.size() != 0) {
        float bestD2 = 1000000000.0f;
        for (int i = 0; i < (int)cell->cps.size(); i++) {
            float q[3] = {position->x, position->y, position->z};
            const float* c = (const float*)&cell->cps[i]->position;
            F3 d = {q[0] - c[0], q[1] - c[1], q[2] - c[2]};
            float d2 = d.y * d.y + d.z * d.z + d.x * d.x;
            if (d2 < bestD2) {
                bestD2 = d2;
                best = cell->cps[i];
            }
        }
        int idx = st->table.Clamp(best->index - flag);
        return &st->table.items[idx];
    }
    def.index = 0; def.distance = 0;
    def.m[3] = 0; def.m[2] = 0; def.m[1] = 0;
    def.m[7] = 0; def.m[6] = 0; def.m[4] = 0;
    def.m[11] = 0; def.m[9] = 0; def.m[8] = 0;
    def.m3c = 1; def.m[10] = 1; def.m[5] = 1; def.m[0] = 1;
    def.pos[0] = 0; def.pos[1] = 5; def.pos[2] = 3;

    return (Checkpoint*)&def;
}

// FUNCTION: RALLYTROPHY 0x414fb0
Checkpoint* Stage::GetCheckpoint(int index)
{
    CpStage* st = (CpStage*)this;
    Checkpoint* r = 0;
    if (index >= 0 && index < st->table.count) r = &st->table.items[index];
    return r;
}

extern char DAT_005084e4[];               // _itoa scratch buffer
// 2026-12-15 (iteration 234): ResetRec is Stage's StE48 (same empty ctor / dtor, 0x48 bytes); old line:
#if 0
struct ResetRec { char b[0x48]; ResetRec() {} ~ResetRec() {} };   // ctor/dtor are the folded empty 0x402c90
#endif

// FUNCTION: RALLYTROPHY 0x414b20
// 2026-12-15 (iteration 234): Stage member (was StageResetLoader::LoadReset on raw offsets: 8 = name, 4 = stageCount, 0xa08 = arra08,
// 0xa04 = checkpointCount, 0xa00 = unka00, the last record's word at 0x40). The track directory is the StString stand-in of a std::string.
// 2026-12-17 (iteration 262): the `*(std::string*)&name` view stays: Stage::name as a real std::string (include/stage.h) breaks
// Stage::~Stage 0x40ebc0 (2001 B / 237 differing, orig 1975: the member's destructor expands differently) in src/unk_40c790.cpp.
void Stage::LoadReset()
{
    std::string path = *(std::string*)&name + "data/reset";
    char* num = DAT_005084e4;
    _itoa(stageCount, num, 10);
    path += num;
    path += ".bin";
    if (!File::Exists(path.c_str())) return;
    File f;
    f.Open(path.c_str(), 0x81);
    int count;
    f.Read(&count, 4);
    PlaceRec* recs = new PlaceRec[count]; // 2026-12-15 (iteration 237): was StE48
    arra08 = recs;
    for (int i = 0; i < count; i++) f.Read(&recs[i], 0x48);
    f.Close();
    checkpointCount = count;
    if (0 < count) unka00 = ((int*)&recs[count - 1])[16];
}
