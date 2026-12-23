// 2026-12-14 (TU split, iteration 172): second TU of the split (0x40a640..0x40a850, pair 0x40b090): SceneXform::SceneXform, the owner-sync helpers and the prop-vs-cars physics step.
// Small helpers 0x40a7b0-0x40b4e0 (owner sync, static float tables, slot release).
#include "stage.h"        // 2026-12-19 (iteration 274): the full Stage (StageSign::Step calls Stage::CollectNearPoint 0x4114c0)
#include <string>
#include <vector>
#include <windows.h>
#include "rallytrophy.h"
#include "unk_481390.h"
#include "unk_45e480.h"   // 2026-12-19 (iteration 273): Car (StageSign::Step reads car->body / stageRef)
#include "unk_409690.h"
#include "unk_40a7b0.h"
#include "unk_419f00.h"   // 2026-12-19 (iteration 274): ColHolder (the body box is its SceneBounds)
#include "scene_object.h"
#include "hud_layout.h"
#include "unk_40a850_query.h"
// Prop-vs-cars physics step (0x40a850).
#include "unk_40a850.h"

#if 0 // 2026-12-19 (iteration 274): Step's sphere is the SceneSphere (centre + radius; its ScenePoint keeps the EH state). Old line:
struct USph { float x, y, z, r; USph() {} ~USph() {} };
#endif
// 2026-12-23 (iteration 319): the UPod / UV3 / FUN_0040b0c0 stand-ins are retired (Step's vectors are Vec3, the call is Vec3::operator*).
// Previous lines: commit 73a3db46.

// Point times a 3x3 row-vector matrix (rows 0x10 apart) plus translation t, as hand-written x87 (inline assembler in the original).
inline void XformT(float* o, const float* p, const float* m, const float* t)
{
    __asm {
        mov ecx, p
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

// 2026-12-22 (iteration 309): moves one coordinate of the lower or upper corner by the edge component e, by e's sign bit (as Extend in
// src/unk_4581f0.cpp, but per field: the references give the original's order of the edge scaling).
static inline void ExtendAxis(const float& e, float& mn, float& mx)
{
    // 2026-12-23 (iteration 319): no bits / t copies (same bytes). Previous lines: commit 73a3db46.
    if (*(const unsigned int*)&e & 0x80000000) mn += e; else mx += e;
}

// Scales v by s (as in src/unk_4581f0.cpp).
inline void Scale(Vec3& v, float s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

// 2026-12-19 (iteration 272): SetFi is unused (U40A850Prop::Fn adds gravity with `c->force += g`). Old line:
#if 0
inline void SetFi(float* f, int x, float y, int z) { *(int*)&f[0] = x; f[1] = y; *(int*)&f[2] = z; }
#endif

// FUNCTION: RALLYTROPHY 0x40a640
// SYMBOL: _$E19
void Anchor40a640();

// FUNCTION: RALLYTROPHY 0x40a650
// SYMBOL: _$E22
void Anchor40a650();


// Shared free list (vector at +0), reserved to 0x200 entries on first use; ctor 0x40b0f0.
// Compiler-generated $E initialiser, atexit registration and guarded destructor.
#if 0 // 2026-12-19 (iteration 274): the shared query is the TriCollector (include/unk_40a850.h). Old line:
U40A850Query U40A850Pool::Shared;
#endif
TriCollector U40A850Pool::Shared;

// FUNCTION: RALLYTROPHY 0x40b0f0
// SYMBOL: ??0TriCollector@@QAE@XZ
// 2026-12-19 (iteration 274): TriCollector's inline constructor (include/unk_418570.h), emitted out of line for $E19 above (was
// U40A850Query::U40A850Query in src/unk_40b0c0.cpp).
void Anchor40b0f0();

// Inline free helpers pin their stores at source position (a flat store sinks below the EH-state store).
// 2026-12-15 (iteration 240): on U40A7B0Owner's ScenePoint / SceneTransform (were XformVec / XformMat of SceneXform). Old text:
#if 0
static inline void SetX0(XformVec& v) { v.v[0] = 0; }
static inline void SetZY(XformVec& v) { v.v[2] = 0; v.v[1] = 0; }
static inline void Diag(XformMat& m) { m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0f; }
static inline void Rest(XformMat& m)
{
    m.m[0][3] = 0; m.m[0][2] = 0; m.m[0][1] = 0;
    m.m[1][3] = 0; m.m[1][2] = 0; m.m[1][0] = 0;
    m.m[2][3] = 0; m.m[2][1] = 0; m.m[2][0] = 0;
    m.m[3][2] = 0; m.m[3][1] = 0; m.m[3][0] = 0;
}
#endif
static inline void SetX0(ScenePoint& v) { v.x = 0; }
static inline void SetZY(ScenePoint& v) { v.z = 0; v.y = 0; }
static inline void Diag(SceneTransform& m) { m.m[0] = m.m[5] = m.m[10] = m.m[15] = 1.0f; }
static inline void Rest(SceneTransform& m)
{
    m.m[3] = 0; m.m[2] = 0; m.m[1] = 0;
    m.m[7] = 0; m.m[6] = 0; m.m[4] = 0;
    m.m[11] = 0; m.m[9] = 0; m.m[8] = 0;
    m.m[14] = 0; m.m[13] = 0; m.m[12] = 0;
}

// FUNCTION: RALLYTROPHY 0x40a680
// 2026-12-15 (iteration 240): was SceneXform::SceneXform (a view of this class; unk50 = m_target, m = mat).
// 2026-12-19 (iteration 273): U40A7B0Owner is StageSign, m_target = body, unk4c = drag (previous lines `U40A7B0Owner::U40A7B0Owner()`,
// `m_target = 0;`, `unk4c = 0;`: commit bf7c959).
StageSign::StageSign()
{
    SetX0(pos);
    Diag(mat);
    SetZY(pos);
    body = 0;
    Rest(mat);
    drag = 0;
    // 2026-12-19 (iteration 274): the shared query is the TriCollector (previous line `U40A850Pool::Shared.v.reserve(0x200);`: commit 893319e).
    U40A850Pool::Shared.hits.reserve(0x200);
}


// FUNCTION: RALLYTROPHY 0x40a7b0
// 2026-12-19 (iteration 273): previous lines `U40A7B0Owner::~U40A7B0Owner()`, `if (m_target) delete m_target;`: commit bf7c959.
StageSign::~StageSign()
{
    if (body) delete body;
}

// FUNCTION: RALLYTROPHY 0x40a7f0
// Position copy is an inline Vec3 operator= (x, y, z stores) and the matrix copy is an element loop over m[16].
// History: analysis/history/unk_40a7b0.md
// 2026-12-19 (iteration 273): previous lines `void U40A7B0Owner::Sync()`, `m_target->position = pos;`, `... m_target->local.m[i] = mat.m[i];`,
// `m_target->Reset();`, `m_54 = 0;`, `m_64 = 0;`: commit bf7c959 (m_target = body, m_54 = active, m_64 = time).
void StageSign::Sync()
{
    // 2026-12-15 (iteration 240): the body is the CarBody (was U40A7B0Target: pos / mat / Refresh).
    body->position = pos;
    for (int i = 0; i < 16; i++) body->local.m[i] = mat.m[i];
    body->Reset();
    active = 0;
    m_60 = 0;
    time = 0;
}

// FUNCTION: RALLYTROPHY 0x40a830
// 2026-12-19 (iteration 273): Stage::SetRace 0x4112a0 passes its race and itself (previous lines `void U40A7B0Owner::Set58(int a, int b)`,
// `m_58 = a;`, `m_5c = b;`: commit bf7c959).
void StageSign::SetRace(RaceMode* race, Stage* stage)
{
    this->race = race;
    this->stage = stage;
}

// 2026-12-22 (iteration 310): the race's player by index (StageSign::Step).
inline Player* PlayerAt(RaceMode* mode, int i) { return mode->m_players[i]; }

// NONMATCHING: RALLYTROPHY 0x40a850
// reason: Xform+translation x87 block (mn corner) is now inline asm like the original and the ebp frame matches; remaining: original keeps this/list in stack locals (ebp-0x44/-0x54) with different register allocation and FPU scheduling (1970 vs 2098 bytes, 1692 differing).
// Tried 2026-10-31: ~25 variants; in-place Vec3 copy-then-modify (lo/hi/ax/ay/az as the original's int copies), volatile this/list spill slots, l->items[i]->state re-read, car-first decl order took 417->405 insns; still differs: original keeps i/hit in stack slots with this=esi/list=edi, and slot order of lo/hi/ax/ay/az/v0/w0 plus FPU scheduling.
// Tried 2026-11-01 re-pass: fixed four float-sum associations to the original's fadd order (distance x2+z2+y2, sphere radius x2+z2+y2, velocity and angular delta sums z+y+x; products already read the right fields); 12 more variants (volatile this/list, decl orders, per-axis deltas, it->state) best 405->400; still differs: original frame 0xc4 vs ours 0xbc, this/list/i/hit spilled to slots, and FPU scheduling.
// Pass 2026-11-13: 239 -> 222 insns differ (2040 -> 2088 vs 2098 bytes): ax group as hoisted sum (t = mn+ax, then pick mn/mx), m declared right after bx, m2 as z2+y2+x2 with m2 > 0.1f, SetFi int-copy store for force += g, b copied per component between vel reads; open: ay/az groups (original hoists fld ay before the sign test), list/this single spill store (ours has an extra), FUN_004ad1d0 arg-1 spill, ang load register order.
// Rung 10 2026-12-06: `float* propBox = (float*)a->box + 1;` before the FUN_004ad1d0 call (original computes the first box pointer ahead and
// spills it) 1475 -> 1472. Ruled out (all worse, 1630-1710): dropping the volatile hold (VC6 then re-reads this->list instead of spilling it, and
// CSEs &list->items into a temp), `self`/`this`, a forceinline Count()/HitCars(self, list) helper, a volatile-read init of the list local,
// declaring the list after hit/i, a Live(item) helper for the state tests, a separate item temp, a Neg(float) sign helper (+43 bytes by value).
// Open: the original keeps `this` and the list in two named homes (-0x44/-0x54) with no third volatile slot; ay/az sign tests hoist `fld ay`.
// 2026-12-08 steering cleanup: removed `self = this` and the volatile carListHold (plain this/carList): 2088/1472 differing -> 2064/1662 (loop bound on `list->` instead: 2068/1675). The volatile hold bought 190 bytes; restore only if the rest matches.
// 2026-12-08 natural-form pass (3 compiles): for-loop over carList->items.Size() instead of do/while, propBox local dropped: 2064/1662 -> 2084/1668 (size gap 34 -> 14); original keeps this/list/i/hits in frame slots, no natural form found.
// 2026-12-09 structural pass (~75 compiles, insdiff --norm 204 -> 248 lines but size 2084 -> 2098 = original, diff bytes 1668 -> 1399): do/while with `i` declared before the guard (Size calls now 2 like the original, was 3); drag product via ScenePoint operator* 0x40b0c0 (calls now match); ay/az corner updates as `{ float t = a + (neg ? mn : mx); if (neg) mn = t; else mx = t; }` (hoists fld like the original). No effect: decl/scope orders of a/b/car/it, list/this/time/st positions, v0/w0/bx/m/lo/hi permutations (all 120), car->body extra uses, sign temp. Open: original spills this/list/i/hits and keeps car in edi (ours keeps this in edi), sphere-pointer stores ordering, ax group form.
// 2026-12-09 iteration 119, rung 3b (~65 compiles, nothing kept; file unchanged, 2084/1668, 202 insdiff lines): do/while + `volatile int i` (i and hits spill like the original, 287 -> 214 lines, 2074 bytes) leaves list/it in ebx/edi swapped (decl order of it/car/list/i/hits, extra `it->car` refs, `it == ...` uses: no effect, refs are counted after CSE) ; ay/az corner updates: hoisted-fld shape (`fld ay; test; je; fadd mn / fadd mx`) not reproduced by float/double temp, bits temp, bool, pointer-select, forceinline Grow(v,lo,hi) by value/ref (ternary form gives +6 bytes, `and eax,ecx` double sign eval); speedSq as x*x+(y*y+z*z) / accumulated / double xx: -42 bytes, 209 lines, original loads x,y,z in that order (x*x kept on the x87 stack) which no spelling gave; g (gravity) as separate stores / int copies hoisted: 208 lines, original still stores g.y then reloads it; FUN_004ad1d0 first box pointer as a local (pa) before/after b: no gain.
// Behaviour: tumbling prop. Each step it collects the cars (carList items) whose body overlaps it (box test FUN_004ad1d0 + contact 0x41d7d0), counts hits and
// marks the prop active; while active it sweeps the oriented box's AABB into the shared query, applies gravity (mass * -14.715 = 1.5 g) and drag
// (speedSq * k along -dir), integrates/collides/responds, and goes inactive once velocity and its change are below 0.001 or after 30 s.
// original: FUN_0040a850
// Merge review 2026-12-09 (insdiff with autojunk off): base 202 lines; do-while Size fix alone 287, + ternary corner updates 246 at 2098 bytes: both worse by line count, NOT merged. Only the ScenePoint operator* retype is kept (byte-identical, 202, original call target).
// 2026-12-13 (iteration 135, rung 3b, ~150 compiles incl. reorder.py): kept natural: g as `Vec3 g(0,0,0)` after the dt store with `g.y = mass * -14.715f` assigned separately (original stores g.y and reloads it; 392 -> 391 insdiff lines, size 2084 -> 2090), plus reorder.py swaps (hits/time/carList decl order, Shared.minX store after sphere, dir.x/y scaling order): 377 lines, 1667 differing bytes, gap -8. Further reorder round gave 1650 bytes but 385 lines (saved scratch/r2.cpp, not kept). No effect: dropping the Size guard (498 lines, same as do/while), do/while + g (498), `else if` for the final active = 0 (409, -7 bytes), vel copy before the force add (375 lines but copies hoisted above the force stores, wrong order). Open: this/list/i slot ranking (original has them above lo/hi/ax/ay/az), original frame is 4 bytes larger, int-copy register rotation (edx,eax,ecx).
// Merge review 2026-12-13: kept; `Vec3 g(0,0,0); g.y = mass * -14.715f` read as the natural gravity-vector idiom (the dead g.y zero store is not emitted).
// 2026-12-14 (iteration 148, rung 3b, ~20 compiles): drag force added with `*(ScenePoint*)c->force += dir * -(speedSq * k)` (header operator+=, reads the 0x40b0c0 result through eax like the original instead of copying it to a local): 377 -> 372 insdiff lines, 2090 -> 2076 bytes (gap -8 -> -22), 1667 -> 1675 differing. Not kept (re-association of speedSq/sqrt argument, no evidence): SquaredLength() for both = 352 lines but 2066 bytes; original's sqrt argument is a separate non-CSE'd x*x kept on the x87 stack, no spelling reproduced it. do/while or `int i` before the guard: 484-488 lines. Original adds force as `fld temp; fadd force` (local struct with x = o.x + x gives 367 lines, steering, not kept).
// Merge review 2026-12-14 (iteration 148): NOT merged. The `*(ScenePoint*)c->force += ...` drag form adds two pun casts and moves away from the original (2090 -> 2076 bytes vs 2098, 1667 -> 1675 differing) for 5 fewer lines.
// 2026-12-14 (iteration 160, rung 3b, ~24 compiles): do/while with `int i = 0` before the guard (one guard Size call like the original) and the loop bound read as `list->items.Size()` (this->list re-read, carList kept for the guard/Accept/items): this=esi/list=edi now as in the original, 2090 -> 2073 bytes (gap -8 -> -25), 1667 -> 1582 differing, insdiff 377 -> 184 lines. Variants: state test via `it` twice = 167 lines but 2065/1712 and i spills like the original (not kept); items[i]->state twice (original's form) = 2074/1657/187 because `it` then spills and i takes ebx (original: it=ebx, i/hits in slots; ref-count ranking, no natural extra `it` reference found); ++i / comma forms identical; list-> everywhere 274 lines. Left: original loads the sign word into ecx (`mov ecx,[ay]; test eax,ecx`, 9 sites, ~4 bytes each) where we emit `test [ay],eax`; XformT operand-pointer spill placement; i/hits slot homes.
// 2026-12-14 merge review: kept the do/while loop under the existing size guard with the bound re-read through `list->` (the original has one guard Size call, re-reads this->list at the bound, and this=esi/list=edi now match), with the state test kept as `items[i]->state` twice (the `it->state` second test is a mixed spelling, not kept). 2090 -> 2074 (size further from 2098: the redundant for-guard was padding), 1667 -> 1657 differing, insdiff 193 -> 187 (merger count).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf(rq) kept (1657 -> 1656); sqrtf at the invLen site no change.
// 2026-12-19 (iteration 272, ~25 compiles): `c->force += g` replaces the SetFi int-pun store (the original's `mov edx,[force.x] ..
// mov [force.x],edx` self-copies are VC6 folding x + 0 / z + 0 of the operator+=; same instructions, schedule differs slightly): raw insdiff
// 501 -> 477 -/+ lines, 1656 -> 1659 differing (2074 B). Not kept: drag as `c->force += dir * -(speedSq * k)` (reads the 0x40b0c0
// result through eax like the original; 471 lines but 2060 B / 1694: the x term loads force.x first where the original loads the
// product first; y / z right; the named r copy costs the 6-byte [ebp-0xcc] loads instead); same through a const reference (identical to
// r) or an AddForce(CarBody*, const Vec3&) helper (= the += form); state tests: free / member inline accessors (identical, the state load
// stays CSE'd), items.first[i] (1653 / 491), mixed list-> / carList-> (1616 / 490, 2079 B: two memory compares like the original
// but no pointer copy; mixed spelling, not kept), it->state (2051 B / 1691), items[i] then it (1586 / 466: second compare via the
// spilled it, the original copies the reloaded items[i] instead; mixed, not kept); corner updates `mn.x += ay.x` / `mn.x = mn.x + ay.x`
// (canonicalised, identical); a, car, b declaration order (2054 B / 1709 / 597); plain for loop with `if (hits)` after it (630 lines).
// 2026-12-19 (iteration 273): U40A850Prop::Fn is StageSign::Step (include/unk_40a7b0.h): Stage::StepElements 0x4112e0 calls it on each of
// Stage::signs with the frame time. The views are the real classes: the list is the RaceMode (SetRace), Accept its vtable slot 14
// (RaceMode::Slot14), items its m_players (the out-of-line size() 0x414460 is PlayerVector::Size; the original compares it signed:
// jle / jl, so `(int)`), the item the Player (car, roundState 0x40: 3 = not racing, 2 = finished; flagged 0x48), the car the Car
// (body, stageRef.unk14f4 = hits / applied); k is drag. Previous body (U40A850Prop / U40A850List / U40A850Item / U40A850Car, `list`,
// `k`): commit bf7c959. Bytes 2074 / 1659 -> 2075 / 1616 differing (raw insdiff 477 -> 481 lines from re-alignment only: the
// built stream changes in the loop head alone): the round-state tests are now the original's `cmp [ecx+0x40],3; je; mov edx,ecx;
// cmp [edx+0x40],2` (player pointer copied, state not CSE'd: the shape iteration 272 could not get through the view); left there:
// the copy's register (edx, orig eax) and i in ebx (orig [ebp-0x70], with the item in ebx). The stage stays a view call (U40A850Stage,
// include/unk_40a850.h: Stage::CollectNearPoint needs the query as a TriCollector). The race local was `carList`.
// 2026-12-19 (iteration 274): the last cast is gone: the shared query is the TriCollector (U40A850Query retired), the sphere the
// SceneSphere (USph retired; S414Sphere is the SceneSphere), the call `st->CollectNearPoint(&U40A850Pool::Shared, &sp)` on `Stage* st =
// stage` (the original holds this->stage in edi for CollectNearPoint, ResolveContacts and Respond), the box the body holder's SceneBounds
// (`bx->box.a` / `.b`, `&a->attach->box.a.x` for 0x4ad1d0; U40A850Box retired), the hit count Car::stageRef.hits. Previous lines in the
// dated `#if 0` blocks / pointer lines in the body (commit 893319e). 2075 / 1616 -> 2075 / 1617: the byte moved with the header
// retirements (U40A850Query, measured on the old body), not with the body; EH same structure.
// 2026-12-20 (iteration 282, 2 compiles): box axes as matrix rows. `Vec3 ax = a->local.Row(0)` (with `float* m` kept for XformT):
// 2076 / 1600, raw insdiff 481 -> 559 lines (re-read through a). Kept: `SceneTransform& m = a->local;`, `m.Row(0..2)`, XformT on `m.m`:
// raw insdiff identical (2075 / 1617, 481 lines; --resolve now names the 0x40b0c0 call the same on both sides).
// 2026-12-22 (iteration 292, ~35 compiles here): FRAME: the original's 0xc4 frame has one more dword than ours (0xc0); slot
// census: the original's loop keeps six scalar homes (hits -0x28, this -0x44, race -0x54, i -0x70, a's box pointer -0x8c, the player
// -0x90; i's slot is used by nothing else), ours five (i shares XformT's out pointer slot): the extra dword is the spilled
// `&a->attach->box` (computed first, before the position pushes, like a local) plus i being memory-resident (never cached in a
// callee-saved register; ours caches i in ebx, the original the player). The 23-byte gap is slot layout, not missing code:
// --resolve --hidden shows no call or global the original has and we lack; the original's ay / az / scalar homes sit at disp32
// offsets (-0x80 .. -0x90) where ours sit at disp8, and its ay / az corner updates hoist `fld ay` (4 bytes, 6 sites). Tried:
// the exact sibling Car::CollideWithCar 0x458590's `ColHolder* boxA = a->attach; ColHolder* boxB = b->attach;` (identical bytes,
// both substituted), `SceneBounds* boxA` / `float* boxA` / `SceneBounds& boxA` alone (substituted, identical), both boxes as
// SceneBounds* / references in either order (real locals but the second takes edi and evicts car: 2062 / 1666, raw 518-520),
// boxA before the distance test (2064 / 1659-1665), inline accessors for the box / matrix arguments (transparent, identical),
// k = 1, 2, 4, 8, 16, 32 typedefs before the function (identical: not the mod-64 symbol tie), i declared inside the size guard (i = 0
// is then stored after the Size call; the original stores it before), ternary corner updates (2105 / 1598, raw 491: no hoist, an
// `and eax,ecx` sign re-test per site). Kept: the query's box stores in mn[0..2], mx[0], limit, mx[1..2] order (the original's
// store sequence): raw insdiff 481 -> 477, 1617 differing unchanged, --resolve --hidden 2 -> 0 lines (mn[0] / mx[0] order);
// all-mn-then-mx with limit last: 479 / 1614. Probe (not kept, steering): an inline `At(PlayerVector&, const int& i)` accessor gives
// the state test's pointer copy the original's eax (raw 473) but does not uncache i.
// 2026-12-22 (iteration 309): 2075 / 1617 differing -> 2073 / 1648 (instructions differing with registers and slots masked: 117 -> 33 of 620). Edges scaled by index and mn / mx declared together (as Car::CollectNearbyGeometry),
// corner updates through ExtendAxis, speedSq = dir.SquaredLength() and dir scaled by 1.0f / dir.Length(), drag added with operator+=.
// Left: in the loop `it` must get ebx and i stay in memory (traced: i has priority 68, it 56 in the first blocks), the first box pointer
// is not kept in a slot (the frame's missing dword), and the g.y store is scheduled late. Previous lines: commit ce65cf7e.
// 2026-12-22 (iteration 310): 2073 / 1648 differing -> 2080 / 1425. The loop is a `for` whose tests are all `continue`
// (traced: the item then gets ebx and i stays in memory), the clock is advanced first, the box holders are locals, mn / mx / s are declared together, the ax edge is scaled by member as in the exact
// Car::CollectNearbyGeometry, the player is read through PlayerAt at all three sites, the query corners are assigned as in CollectNearbyGeometry.
// LEAD, not merged (single-use locals, no exact function has them): `float* boxA = &holderA->box.a.x; float* boxB = &holderB->box.a.x;` passed to FUN_004ad1d0
// give 2098 (the original size) / 18 differing: the original keeps the first box pointer in a slot (frame 0xc4). `SceneBounds& boxA = holderA->box` gives 2098 / 24; an
// accessor on ColHolder used here and in CollideWithCar (which stays exact) changes nothing. To be added, tagged fakematch, only if the function then goes exact.
// Left with that form (8 instructions): `fstp [g.y]` and `mov edx,[force.x]` are swapped, and dir's y / z squares are loaded in the other order in
// SquaredLength and Length (the ay / az operand order flips with the number of symbols; no spelling found with both right). Previous lines: commit 5acfd786.
// 2026-12-22 (iteration 311, ~350 variants of the lead form, nothing kept): the two causes, traced on the lead form (2098 / 18).
// (1) y / z squares: the product's sort key is 3 * 32 * number (mod 65536), the larger first. dir.y / dir.z are symbols 697 / 699, so z is loaded first; y is first
// only if the wrap lies between them: y <= 682 and z >= 683, i.e. 15 or 16 local symbols fewer with the block still starting at 672 (about 14 expression temps
// fewer before `dir`, else the block starts at 704 / 736). ExtendAxis without `bits` and `t` (`mn += e`) removes 18 locals and changes no instruction in the lead form.
// (2) `fstp [g.y]` before `mov edx,[force.x]`: the 81-entry window ends right before the fstp and the load has the higher priority (83968 against 52225). One entry
// fewer puts the fstp in the window before, but then `fadd` moves ahead of `mov eax,[force.z]`. The original's order needs an edge from the store to the load:
// g's EH marker after the g.y store (the value computed in the constructor call) with g.y still read back, and one more entry before it.
// `Vec3 g(0.0f, c->mass * -14.715f, 0.0f)` puts the marker there, but g.y is then kept on the x87 stack (`fst`, no reload).
// 2026-12-23 (iteration 319, ~900 variants of the lead form, one trace; file content 2080 / 1425, unchanged): lead form plus
// `float rad = (float)sqrt(rq);` (not sqrtf), b / dv / dw as Vec3 with `mn += e` in ExtendAxis: 2098 / 16, x87check 48/48, 0 differ.
// Lead, not merged (single-use boxA / boxB and the function is not exact). Left there:
// (1) dir's y / z squares. Traced: dir.y / dir.z are symbols 714 / 716; y is loaded first at 682 / 684, one 32-symbol block lower (measured
// with `ay.x` / `az.x` instead of `ay[0]` / `az[0]`: 682 / 684 and the original order, but the ay / az sign tests lose the original's shape,
// 2110 / 786). Needed: the same block shift with operator[] kept. 1 to 96 dummies and removing up to three locals do not give it.
// (2) `g.y = (c->mass * -14.715f);` (parentheses) moves the g.y store before `mov edx,[force.x]` into the other order: now the load
// precedes the fstp (one window entry too many); without them fadd / fstp of force.y are early.
// 2026-12-23 (iteration 319, merge): 2080 / 1425 -> 2098 / 18 (the exact size), raw insdiff 244 -> 10 lines, x87check 0 of 48: boxA / boxB are merged (evidence: boxA has its own stack slot in the
// original). Not kept: `(float)sqrt(rq)` for sqrtf (16 bytes, 12 raw lines) and the parentheses around g.y's product (18), they only exchange the two ties described above.
// 2026-12-23 (iteration 323): no log call in the 1.00 counterpart (0x4098b0, unmapped by v100.py). No gain on the two ties: the Extend()
// helper of the exact Car::CollectNearbyGeometry 0x4581f0, Scale() for the edges and the half extent, s = mx; s -= mn, other g forms,
// removing st / bx / m / rq / rad / distSq steps / holder locals in combinations (157 compiled, y / z never flips). With dead dummy
// locals before `dir` (diagnosis only) the y square is first at +628 in 560..760; 0..96 none, 96..560 not tried.
// 2026-12-23 (iteration 329, ~65 variants, nothing kept, still 18), symbol numbers traced. Conditions: (A) dir.y numbered 681 or 682, i.e. at most
// 448 expression temporaries (21 fewer) when the 161st named symbol is made (in g's constructor), with the 170 / 171 named symbols before dir.y
// unchanged; (B) at most 512 temporaries at the end, else ay / az change shape; (C) for the operands of the drag's `force.x +=`: number of the
// operator* result mod 8 above that of the force pointer. A form that meets A and B (three member additions for `s += mn`, begin()[i] in
// PlayerAt, a whole copy of angVel, SquaredLength() in the final test, no holderB) puts dir's squares in the original's order but flips C: 20.
// (D) open: the original loads y before z in dir.Length(); the cause was not found. Also open: g.y's store against force.x's load.
// 2026-12-23 (iteration 331, about 780 forms, more than the 500 planned): body unchanged (18 bytes). Corrects the condition: dir.y has to be symbol
// 681 exactly, not 681 or 682. The product key wraps at 683 for SquaredLength's squares but at 682 for the squares under Length()'s sqrt (op 15d), so
// only 681 puts y first in both (computed, then confirmed: traced numbers 681 / 683, drag relation 579 mod 8 > 674 mod 8).
// LEAD, not merged: analysis/leads/step_331_one_swap.patch, 12 bytes, one swapped pair left (`fstp [g.y]` before the load of force.x). Its
// parts were chosen by score (a reference for b's reads only, no holderB but holderA kept, begin()[i], s added per member, `a` reused for body).
// Left: both instructions are ready in cycle 0 of the window; the original has the store first. No spelling of g.y or force += g gives that.
// 2026-12-23 (iteration 332, 147 forms, body unchanged, 18): what the last pair of the 331 lead needs, replayed with schedsim.py on its trace.
// (a) With the fstp of g.y first in the window (sqrtf), the original's order comes out if the fstp has alias edges to BOTH the load of force.x and
// the load of force.z (one of them is not enough), or a priority above 83968 (it has 52225). (b) With the fstp last in the window before
// ((float)sqrt), the load of force.z must come before the fadd of force.y: two more out-edges, or an edge from that load to the fadd.
// Ruled out by trace: g with its address passed on gives the edges of (a), but then `force.z += g.z` is no longer folded to the integer copy.
// Ruled out by compiling: g's EH marker after the g.y store with g.y read back (diagnostic class): the fld then precedes the load of force.x, or
// the fadd the load of force.z. So the marker is not the missing edge. Also no gain: g[1], g forms, += through helpers in other component orders.
// 2026-12-23 (iteration 334, about 185 single forms and one grid of 256, nothing kept, still 18). Confirmed by removing them one at a time: `g` is a real local
// built from zero with g.y set afterwards (without it the frame slot is lost), `dir` is a copy of the velocity, `force += g` is the operator, and the
// references bx and m, holderA, car and rad exist (each removal costs 87 lines or more). analysis/leads/step_334_plain_forms.patch replaces several of the
// chosen spellings (distSq in one expression, SquaredLength() in the final tests, `Vec3 b = angVel`): 2098 / 14, x87check 0 differ, but it reuses `a` for the
// second loop's body. Left in it: the y / z pair of Length() and the `fstp g.y` / load of force.x swap. Computed for the swap with a replay of the
// scheduler: if the window starts at the load of force.x, the only single edge that gives the original order is load force.x -> fld g.y with delay 1; no
// change of the window start by 0 to 6 entries gives it. What produces that edge in the source is not known.
void StageSign::Step(int dt)
{
    time += dt;
    int hits = 0;
    for (int i = 0; i < (int)race->m_players.Size(); i++) {
        Player* it = PlayerAt(race, i);
        if (!race->Slot14(it)) continue;
        if (PlayerAt(race, i)->roundState == 3) continue;
        if (PlayerAt(race, i)->roundState == 2) continue;
        Car* car = it->car;
        CarBody* a = body;
        CarBody* b = car->body;
        Vec3 d = a->position; d -= b->position;
        float distSq = d.x * d.x; distSq = d.z * d.z + distSq; distSq = d.y * d.y + distSq;
        if (distSq > 1000.0f) continue;
        // 2026-12-19 (iteration 274): the boxes are the holders' SceneBounds (previous line `if (FUN_004ad1d0((float*)a->attach + 1,
        // (float*)b->attach + 1, a->local.m, b->local.m, &a->position.x, &b->position.x)) {`: commit 893319e).
        // 2026-12-22 (iteration 310): the holders are locals as in Car::CollideWithCar 0x458590 (box pointer locals: see the note above Step).
        ColHolder* holderA = a->attach;
        ColHolder* holderB = b->attach;
        // 2026-12-23 (iteration 319, merge): the original keeps boxA in a stack slot of its own (frame 0xc4; 0xc0 with the two addresses written in the call).
        float* boxA = &holderA->box.a.x;
        float* boxB = &holderB->box.a.x;
        if (!FUN_004ad1d0(boxA, boxB, a->local.m, b->local.m, &a->position.x, &b->position.x)) continue;
        car->stageRef.applied = 1;
        // 2026-12-19 (iteration 272): FUN_0041d7d0 is CarBody::CollideWith (previous line `if (it->flag48 == 0 && a->FUN_0041d7d0(b, 1)) {`: commit 3ac94a9).
        if (it->flagged != 0 || !a->CollideWith(b, 1)) continue;
        hits++;
        // 2026-12-19 (iteration 274): Car::stageRef.hits (previous line `car->stageRef.unk14f4++;`: commit 893319e).
        car->stageRef.hits++;
    }
    if (hits) {
        active = 1;
        time = 0;
    }
    if (active) {
        CarBody* a = body;
        Vec3 v0 = a->vel;
        Vec3 w0 = a->angVel;
#if 0 // 2026-12-19 (iteration 274): the box is the holder's SceneBounds (U40A850Box retired, include/unk_40a850.h). Old lines:
        U40A850Box* bx = (U40A850Box*)a->attach;
        float* m = a->local.m;
        Vec3 lo = *(Vec3*)bx->lo;
        Vec3 hi = *(Vec3*)bx->hi;
#endif
#if 0 // 2026-12-20 (iteration 282): the body matrix as its SceneTransform (rows through SceneTransform::Row; bytes identical). Old line (f3876b9):
        float* m = a->local.m;
#endif
        ColHolder* bx = a->attach;
        SceneTransform& m = a->local;
        Vec3 lo = bx->box.a;
        Vec3 hi = bx->box.b;
        lo.x -= 0.1f; lo.y -= 0.1f; lo.z -= 0.1f;
        hi.x += 0.1f; hi.y += 0.1f; hi.z += 0.1f;
#if 0 // 2026-12-20 (iteration 282): the box axes are the matrix rows 0 / 1 / 2 (SceneTransform::Row). Old lines (f3876b9):
        Vec3 ax = *(Vec3*)m;
        Vec3 ay = *(Vec3*)(m + 4);
        Vec3 az = *(Vec3*)(m + 8);
#endif
        Vec3 ax = m.Row(0);
        Vec3 ay = m.Row(1);
        Vec3 az = m.Row(2);
        Vec3 mn, mx, s;
        ax.x *= hi.x - lo.x;
        ax.y *= hi.x - lo.x;
        ax.z *= hi.x - lo.x;
        ay[0] *= hi.y - lo.y;
        ay[1] *= hi.y - lo.y;
        ay[2] *= hi.y - lo.y;
        az[0] *= hi.z - lo.z;
        az[1] *= hi.z - lo.z;
        az[2] *= hi.z - lo.z;
#if 0 // 2026-12-20 (iteration 282): m is the SceneTransform. Old line (f3876b9):
        XformT(&mn.x, &lo.x, m, &a->position.x);
#endif
        XformT(&mn.x, &lo.x, m.m, &a->position.x);
        mx = mn;
        ExtendAxis(ax.x, mn.x, mx.x);
        ExtendAxis(ax.y, mn.y, mx.y);
        ExtendAxis(ax.z, mn.z, mx.z);
        ExtendAxis(ay.x, mn.x, mx.x);
        ExtendAxis(ay.y, mn.y, mx.y);
        ExtendAxis(ay.z, mn.z, mx.z);
        ExtendAxis(az.x, mn.x, mx.x);
        ExtendAxis(az.y, mn.y, mx.y);
        ExtendAxis(az.z, mn.z, mx.z);
        s.x = mx.x - mn.x;
        s.y = mx.y - mn.y;
        s.z = mx.z - mn.z;
        s.x *= 0.5f;
        s.y *= 0.5f;
        s.z *= 0.5f;
        float rq = s.x * s.x; rq = s.z * s.z + rq; rq = s.y * s.y + rq;
#if 0 // 2026-12-17 (iteration 256, math-level sweep): sqrtf (one inline level) 1657 -> 1656 differing. Old line:
        float rad = (float)sqrt(rq);
#endif
        float rad = sqrtf(rq);
        s += mn;
#if 0 // 2026-12-19 (iteration 274): the query is the TriCollector, the sphere the SceneSphere, the call Stage::CollectNearPoint. Old lines:
        USph sp; sp.x = s.x; sp.y = s.y; sp.z = s.z; sp.r = rad;
        U40A850Pool::Shared.v.Erase(U40A850Pool::Shared.v.begin(), U40A850Pool::Shared.v.end());
        U40A850Stage* st = (U40A850Stage*)stage; // the Stage through the 0x4114c0 view (U40A850Query / USph, include/unk_40a850.h)
        U40A850Pool::Shared.sphere = &sp;
        U40A850Pool::Shared.maxX = mx.x;
        U40A850Pool::Shared.minY = mn.y;
        U40A850Pool::Shared.minZ = mn.z;
        U40A850Pool::Shared.mode = 0x11;
        U40A850Pool::Shared.minX = mn.x;
        U40A850Pool::Shared.maxY = mx.y;
        U40A850Pool::Shared.maxZ = mx.z;
        st->Collect(&U40A850Pool::Shared, &sp.x);
#endif
        SceneSphere sp; sp.center = s; sp.radius = rad;
        // 2026-12-23 (iteration 324): TriCollector::Reset (was hits.Erase(begin, end) here and the limit store after SetSphere). Previous lines: commit 56a4a7e1.
        U40A850Pool::Shared.Reset();
        Stage* st = stage;
#if 0 // 2026-12-22 (iteration 292): the box corners stored mn[0..2] then mx[0..2] (the original's store order: --resolve --hidden
      // showed mn[0] / mx[0] swapped). Old lines (ed21027):
        U40A850Pool::Shared.sphere = &sp;
        U40A850Pool::Shared.mx[0] = mx.x;
        U40A850Pool::Shared.mn[1] = mn.y;
        U40A850Pool::Shared.mn[2] = mn.z;
        U40A850Pool::Shared.limit = 0x11;
        U40A850Pool::Shared.mn[0] = mn.x;
        U40A850Pool::Shared.mx[1] = mx.y;
        U40A850Pool::Shared.mx[2] = mx.z;
#endif
        // 2026-12-22 (iteration 308): the query's setters, limit first as in Car::CollectNearbyGeometry (same score). Previous lines: commit a913c86d.
        U40A850Pool::Shared.SetSphere(&sp);
        // 2026-12-22 (iteration 310): assigned here as in Car::CollectNearbyGeometry (through SetBox the second copy is an out-of-line call). Previous line: commit f0aa4e88.
        U40A850Pool::Shared.mn = mn;
        U40A850Pool::Shared.mx = mx;
        st->CollectNearPoint(&U40A850Pool::Shared, &sp);

        CarBody* c = body;
        c->dt = (float)dt * 0.001f;
        Vec3 g(0.0f, 0.0f, 0.0f);
        g.y = c->mass * -14.715f;
#if 0 // 2026-12-19 (iteration 272): the gravity add is the Vec3 operator+= (VC6 folds the zero x / z terms to the original's int self-copies). Old line:
        SetFi(&c->force.x, *(int*)&c->force.x, c->force.y + g.y, *(int*)&c->force.z);
#endif
        c->force += g;
        Vec3 dir = c->vel;
        float speedSq = dir.SquaredLength();
        if (speedSq > 0.1f) {
            Scale(dir, 1.0f / dir.Length());
#if 0 // 2026-12-19 (iteration 273): k is StageSign::drag. Old line:
            ScenePoint r = dir * -(speedSq * k); // ScenePoint operator* (0x40b0c0); Vec3 and ScenePoint are the original's one vector class
#endif
            c->force += dir * -(speedSq * drag); // ScenePoint operator* (0x40b0c0); Vec3 and ScenePoint are the original's one vector class
        }
        c->Integrate();
        // 2026-12-19 (iteration 272): FUN_0041fc60 is CarBody::ResolveContacts (previous line `c->FUN_0041fc60(0, st);`: commit 3ac94a9).
        c->ResolveContacts(0, st);
        c->Integrate();
        // 2026-12-19 (iteration 275): CarBody::Collide / Respond (previous lines `if (c->FUN_0041ca70(&U40A850Pool::Shared, 0)) {`,
        // `c->FUN_0041ef60(0, st, 1);`: commit 495f1c4).
        if (c->Collide(&U40A850Pool::Shared, 0)) {
            c->Respond(0, st, 1);
            c->Integrate();
        }
        c->FUN_0041c540();
        c->Damp(0.1f, 0.15f);
        float a1 = c->vel.x, a2 = c->vel.y;
        // 2026-12-23 (iteration 319): b / dv / dw are Vec3 (same bytes). Previous lines: commit 73a3db46.
        Vec3 b; b.x = c->angVel.x;
        float a3 = c->vel.z;
        b.y = c->angVel.y;
        b.z = c->angVel.z;
        Vec3 dv; dv.x = a1 - v0.x; dv.y = a2 - v0.y; dv.z = a3 - v0.z;
        Vec3 dw; dw.x = b.x - w0.x; dw.y = b.y - w0.y; dw.z = b.z - w0.z;
        if (a1 * a1 + a2 * a2 + a3 * a3 < 0.001f && b.z * b.z + b.y * b.y + b.x * b.x < 0.001f &&
            dv.z * dv.z + dv.y * dv.y + dv.x * dv.x < 0.001f &&
            dw.z * dw.z + dw.y * dw.y + dw.x * dw.x < 0.001f)
            active = 0;
        if (30000 < time)
            active = 0;
    }
}


