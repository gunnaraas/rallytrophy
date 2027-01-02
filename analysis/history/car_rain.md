# Attempt history: src/car_rain.cpp (formerly src/unk_46d830.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x46e1a0 `void CarRain::SetBounds(CarBodyObject* body, CarBodyObject* trunk, CarBodyObject* hood)`

Was: 303 vs 303 bytes, 70 differing (earlier ~122): the scale chains scheduled earlier than the original's; int-word
copies, struct copy, K as global, statement interleavings and all 720 scale orders of f[0..5] failed.
2026-12-04: matched. The block is a bounds struct copied by an inline member-wise operator= (house SceneBounds style,
points with their own operator=) and scaled with an inline CarPoint::operator*=(float). The source copies first and
then scales the radius: VC6 /Oa takes the operator='s store through its `this` and `bounds.radius` as unaliased and
schedules the radius scale ahead of the copy, so the original (and this build) lose the scaled radius.

## 0x46e2d0 `void CarRain::Update(float dt)`

2026-12-03: `d->phase = (phase = step + d->phase)` + separate `left` counter -> 341 bytes, 7 differing bytes (only the spill order of the count vs `lea esi` is left; tried decl order, for(;;), --left>0, n as counter).
2026-12-03 later: also tried bool recycle/`>=` form, left declared before d, n as counter (26 diff), phase hoisted out of loop, dropCount re-read for left, hoisted limit local: all 7 or worse.
Was 345 vs 341, ~250 differing. Earlier: same float-temp issue as WindowRain::Update (original: fst tmp; fstp [ebx]; fld tmp,
ours: fstp tmp + int-copy store), and the inlined Respawn vertex copies use different address-arithmetic order than the original.
2026-12-04: matched (was 7 bytes): counted `for (int left = n; left; left--, d++)` instead of do/while (--left); the count spill now follows `lea esi`.

## 0x46d830 (exact 2026-12-22, iteration 309)

```
// 1117 vs 1048 bytes. The identity/zero store order of the ten-odd member matrices and vectors now equals the
// original's (the hood's tail is deliberately written late), but VC6 hoists the operator new size arithmetic and
// sinks the vptr store, keeps the count in ebx and the mesh pointer in ebp (original: ebp and ebx), and the vertex
// fill loop spills differently (six per-field induction pointers as in the original, other register choice).
// Tried 2026-10-31: volatile reload of m->vertices before the fill loop (114->96 insns, kept); volatile indices reload, dropCount for count, volatile stores around the lea/push hoist and vptr, explicit normal stores and per-field pointer loops (bytes closer, insns worse); still differs: vptr/size-arithmetic placement and the fill loop's pointer/spill allocation (original keeps zero in edi, two pointers spilled).
// Tried 2026-11-01 re-pass: 96->63 insns differ (1065 vs 1048 bytes, 482 differ) with SnowFall-style strided per-field cursors (declared v2,u2,v,u,normal,color), vertex loop wrapped in if (count > 0), triangle/vertexCount stores swapped, volatile indices reload; ~40 variants (v++ field form, u2/v2-first store orders, volatile u2/v2 cursors, int w, drops count via member/volatile, owner position) none better; still differs: vptr store and new-size lea/push hoisted to the top, original stores all u2/v2 pairs first through spilled [esp+28]/[esp+10] cursors with add [mem],0x2c, and the index-loop guard jumps into the second loop's cmp.
// 2026-11-11: counts and array pointers read back through this->mesh (no volatile), vertex pointer loaded before the
// guard, `while (j--)` vertex loop (the SnowFall/RainEffect form): 482 -> 435 bytes differ, 1065 vs 1048.
// 2026-11-13: triangleCount stored before vertexCount (original order): 59 -> 55 insns differ, 435 -> 423 bytes. Tried ~35 more: u2/v2 hoisted first (3 pairs, split 4th), EffectVertex* u2/v2 cursors, cursor order permutations (all worse); still differs: frame 8 bytes larger than the original (stack slots), vptr/new-size/state=9 hoisted to the top, spilled u2/v2 cursor stores.
// 2026-11-16: one full initial-member inline helper and four contiguous store-group helpers are byte-neutral (423 bytes / 55 insns, 1065 vs 1048); no source change adopted.
// Rung 2 2026-12-09 (~85 compiles): vertex loop rewritten as one store group per vertex (pair of u2/v2 zeros, colour, normal, u, v) with all six cursor increments in one trailing statement per vertex (no per-store increments): insdiff --norm 108 -> 68 lines, 1065 -> 1073 bytes vs 1048, 423 -> 431 bytes differ (insdiff is the better measure); dec [mem] loop tail and the memory-add u2/v2 cursors now appear. Tried and worse: three head pairs + trailing 4th pair (138-154), loop counter forms (for/do/--j), helper-free orders of the add group (68-150), pair position per vertex (hill climb plateau 68). Not the WindowRain pattern: zero already lives in edi (66 edi stores, one imm store, same counts as the original). Remaining: vptr/new-size lea+push hoisted above the zero stores, original keeps a third head pair of u2/v2.
// Rung 10 2026-12-06 (analysis only, no source change): original loop head stores u2/v2 zeros for vertices 0-2 as three consecutive pairs (cursors kept in [esp+0x28]/[esp+0x10] with add [mem],0x2c), then colour/normal/u/v per vertex with the 4th u2/v2 stores trailing vertices 0 and 1, adds grouped after each vertex; ours merges cursor advances into +0x2c displacements. Prologue: original stores the vptr first and interleaves the two lea of the new size between zero stores (we hoist both ahead of the zeros and sink the vptr).
// Rung 3 2026-12-09 (~90 compiles, no source change): file-local At(m, i) accessor on the savedTrunk/savedHood stores (T, H, both: 74/72/76 lines vs 68; it moves the vptr store earlier but breaks the zero-store order), indexed `q[k].field` form (901 bytes, 168 lines: no per-field cursors), 32 pair-position x increment-placement combos (base stays best at 68), head-3-pairs + interleaved 4th pair (b form: 142; u2/v2 land in registers and u/v spill, 25 cursor-declaration permutations 128+). calls.py and ehmap.py show no call or EH-state difference (only the SceneNode/EffectBase name of the base ctor): the gap is the loop's spill/increment code, not the inline budget.
// 2026-12-13 (iteration 133, rung 3b, ~250 compiles): sizegap shows the +25 is the vertex loop (spill-code hunks +72/-70/+37/-22/+20 bytes) plus the prologue: ours hoists the operator new call (size lea, push, state 9, vptr) above all member stores; the original keeps push/state 9 early but the call and vptr store after the stores. Tried: new count read from dropCount/a local, drops new moved before/after hood, trunkPos, mesh, indices (all worse: 122-231 lines vs 123), unk8 first, dropCount last, drops = 0 removed; 228 of the 720 declaration orders of the six vertex cursors (none under 123 lines, 1073 bytes). Left: why VC6 hoists the new call above the this-> stores here.
// 2026-12-13 (iteration 143, rung 3b, ~130 compiles): drops/dropCount/unk8 moved first, new via local or dropCount, mesh via this, per-vertex pointer forms (p++, p[k], 155-170 lines), one-statement-per-line reorder.py (37 aligned but 70 insdiff lines, 1064 bytes) and a 250-step adjacent-swap hill climb on the loop (plateau 68 lines, 429 bytes at best): no natural gain, source unchanged.
// 2026-12-14 (iteration 151, rung 3b, ~42 compiles): layout-order member init (6 orders), index loop forms (ix[k]/ix+=6, w counter, i*4, WORD v), u2/v2 increments placed right after their stores (A-D: 68-71 lines), new moved mid-way through the zero stores, dead initialised locals (no effect), dropCount for count, for(;j>0;j--), vertices read via m or inside the guard: none beat 68 insdiff lines / 431 bytes (layout-order L1 gives 450 bytes, index loop ix[k] gives 1063 bytes but 513 differ); source unchanged.
// 2026-12-14 (iteration 159, rung 3b, ~12 compiles): vertices via a local pointer (1077 bytes, 199 lines), mesh stores via m / count (1062-1073 bytes, 142-147 lines), unk24/owner/material order, drops-new after mesh (1081, 178), unk8 moved early (874 differ), index loop on dropCount (same): none beat 1073 bytes / 431 differ / 123 insdiff lines; source unchanged.
// 2026-12-17 (iteration 258, Opus, ~75 compiles): CarMatrix retired for the real SceneTransform (Multiply 0x4b55e0 is its member;
// phantom row gone) and the hood/trunk resets written as ResetPart(matrix, position) = SceneTransform::SetIdentity + zero position
// through references: 431 -> 341 differing bytes (1073 vs 1048), raw insdiff 131 -> 127 lines; the vptr store is first again and the
// 1.0 / zero store order inside each matrix is now the scheduler's, not hand-chained. Left in the prologue: trunkPos.x is hoisted
// after the trunk 1.0 stores and trunkPos z/y take the slot between the two new-size leas that the original gives hood m[2]/m[1]
// (hood m[2]/m[1] land before the push). Tried (no better): direct member SetIdentity calls (406), Ident(t) helper + direct position
// chains in 4 block orders (397-410), helper with position first / Vec3(0,0,0) assignment / z=y=x / separate stores (343-399),
// hood-first or both-helpers-first orders (358-393), member-initialiser Vec3(0,0,0) positions (904), mixed direct/assign forms
// (368-376), D3DX-style single zero chain (479), helper and members in either order (same bytes: helper stores rank before the
// direct member stores whatever the source order). Loop (unchanged): FillRainVerts helper (neutral), U2/V2-first vertices (1079 /
// 333 / 131 lines), SnowFall's per-store increments in a helper (1065 / 333 / 156 lines), u2/v2 zeroed in their own pass after the
// four vertices (1059 / 329 / 135 lines: u2/v2 stay spilled but are not hoisted) or before them (u/v spill instead: 355 / 172).
// 2026-12-18 (iteration 269, ~85 compiles): the +25 bytes were all in the vertex loop: 6 extra ebp reload/store instructions of the
// spilled u2/v2 cursors (ours: 13 loads, 5 stores, 3 `add [mem],0x2c`; original: 10 / 2 / 6) plus +0x2c store displacements; the
// prologue only differs in store order. Finding (register ranking, measured on 12 orders): the six cursors tie on counts except the
// normal, and VC6 gives registers in the order of each cursor's FIRST increment inside the loop (the last two spill); the
// initialisation order inside the guard block does not count (4 declaration orders: same), but a cursor initialised in an
// EARLIER block ranks below the others. The original stores the u2/v2 pairs of vertices 0-2 first (with `add [mem],0x2c`) yet
// spills u2/v2, which no in-guard source order gives (pairs first: u/v spill, 355; vertex 0 first: the vertex stores are issued
// first, 319-341). Kept: pU2 / pV2 set up before `if (count > 0)`, the loop as three u2/v2 pairs, the fourth pair's stores, the
// four vertices, the fourth pair's step: 341 -> 274 differing, 1073 -> 1053 bytes, raw insdiff 127 -> 103 lines (72 -> 48 -/+);
// the loop's first 20 instructions and its tail are now the original's. NOT the original's placement: its four u2/v2 init
// instructions follow the jle (ours precede it). Left: that, the vertex stores (VC6 issues vertex k+1's first stores before vertex
// k's normal y/z and steps, giving [reg+0x2c] displacements where the original steps first), the fourth pair's store position,
// and the prologue's trunkPos/hood m[1]/m[2] order. Tried (with the early u2/v2 init, all 271-351): the fourth pair's stores /
// steps after vertex 0, 1 or 2 (8 placements), per-store steps (SnowFall form, 273-351), normal-first or normal-step-first
// vertices, normal as a chain in either direction, step order N,C,U,V, a ZeroPair(float&, float&) helper (identical to direct);
// without it: dead `= 0` inits / top-of-function declarations (no effect), a for-increment clause holding the steps (no effect),
// the loop without the guard (379), a nested `if (j > 0)` block (798), `#pragma optimize("a", off)` (870-902: the original is /Oa).
// 2026-12-18 (iteration 269, merge review): the form above (pU2 / pV2 set up before `if (count > 0)`, three u2/v2 pairs first,
// fourth pair's steps last) measured 274 differing / 1053 B / raw insdiff 103 lines but was NOT kept: the original's u2/v2 init
// instructions follow the jle, so the hoist is steering in a NONMATCHING function. Code restored to commit 403cd46 (341 / 1073 B).
// 2026-12-18 (iteration 270, ~60 compiles, no source change): looked for a form with the u2/v2 inits inside the guard (after the
// jle, as the original) that still spills u2/v2 with the pairs first in the loop. Every in-guard form ranks the cursors by first
// in-loop increment (pairs first -> u/v spill, 355-365 differing, loop insdiff 122-136 -/+ lines vs 62 now). Tried: do-while,
// `for (int j = count; j > 0; j--)`, `for (i = 0; i < count; i++)` (adds a second cmp/jle), steps in the for-increment clause
// (both orders; no ranking effect, so the clause is not the IL-first def), a redundant nested `if (count > 0)` and a label
// between the u2/v2 inits and the rest (both folded away early, no effect), u2/v2 in a local struct (enregistered, identical),
// DWORD* u2/v2, pV2 = pU2 + 1 / pU2 = pU + 2 derived inits (770 differing), `&mesh->vertices[0].u2` re-read, u2/v2 used after
// the loop (no effect: the ranking is not the end of the live range), a ZeroUV2(float*&, float*&) helper, a forceinline
// FillRainVerts with u2/v2 as parameters (inside the guard: same as in-guard; guard inside the helper: the hoisted form again,
// leas before the jle), EffectVertex* qa/qb u2/v2 cursors (rebased to +0x24/+0x28 IVs, rank as cursors), the indexed
// `v[k].field` form (one IV per normal component; with `normal = Vec3(0, 0, 0)` six IVs, ranked by first use: CNUVP keeps the
// original allocation but loop 90, PCNUV spills u/v), indexed C/N/U/V + u2/v2 cursors and the reverse (both: u/v spill).
// In-guard forms with the original's allocation: per-vertex P-first (66), split step groups (62, = now), SnowFall per-store
// steps (sf: 1064 B / 333 differing but raw insdiff 86 -/+ vs 72; pairs 0-1 do move up, after vertex 0), grouped-pair
// SnowFall (68-94). Hoisting only pU2 spills u2 and v (x1): the earlier-block effect is per cursor. Left as before (341 / 1073 B).
// 2026-12-22 (iteration 308): 341 -> 39 differing bytes, 1073 -> 1048 (the original's size). The vertex loop writes through
// one EffectVertex pointer (`v++` per vertex) and SetDropVertex takes each field by reference, as in the exact WindowRain
// constructor (0x4766d0); the whole loop is now the original's. Left: the prologue only, the scheduler's order of the
// trunkPos stores against savedHood.m[1] / m[2]. The loop history above is for the cursor form. Previous lines: commit a913c86d.
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    float b = d->x;
    d->x = b + a;
// ----
    totalCount = bodyCount;
    totalCount += trunkCount;
```

Moved from the source on 2026-12-25 (iteration 361); a comment that no longer describes the code:

```cpp
// AddRev with the x add built from two separate float temps (flips VC6's fadd operand order for x).
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void AddRevX(Vec3* d, const Vec3& o)
static __forceinline void SetZero(Vec3& p)
static __forceinline void SetDropVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    SceneTransform* body = &liveBody;
    memcpy(body, &bodyWorld, sizeof(liveBody));
// ----
liveHood.Multiply(body);
// ----
    Vec3& hoodTranslation = liveHood.Row(3);
// ----
hoodTranslation = hoodPos;
// ----
hoodTranslation = trunkPos;
// ----
memcpy(&liveHood, &hood->world, sizeof(liveHood));
// ----
memcpy(&liveHood, &savedHood, sizeof(liveHood));
// ----
memcpy(&liveTrunk, &trunkObject->world, sizeof(liveTrunk));
// ----
memcpy(&liveHood, &savedTrunk, sizeof(liveHood));
```

2026-12-28 (iteration 364): `normal.Set(...)` in the constructor; SetBounds and Render: Vec3::operator+= replaces AddRev / AddRevX and SceneNode the view struct CarBodyObject. The tag of the copied body matrix stays (plain: 43 bytes). The replaced lines:

```cpp
// dst += o with the operands added in the original's order (o first).
// fakematch: 2026-12-25 (iteration 361, untagged until now): AddRev and AddRevX are Vec3::operator+= with other operand orders; with += in place of either 2 bytes of Render differ.
inline void AddRev(Vec3* dst, const Vec3& o)
    dst->x = o.x + dst->x;
    dst->y = o.y + dst->y;
    dst->z = o.z + dst->z;
}
// AddRev with the operands of the x add the other way round, dst first.
static inline void AddRevX(Vec3* d, const Vec3& o)
{
    float a = o.x;
    d->x = d->x + a;
    d->y = o.y + d->y;
    d->z = o.z + d->z;
}
// Resets a rain mesh's saved transform and position (hood and trunk, in the constructor). Both matrices are reset
// before both positions: the stores go through references, so those at equal offsets get alias edges
// (savedTrunk -> savedHood -> trunkPos -> hoodPos), which gives the original's scheduler order.
static inline void SetZero(Vec3& p)
{
    p.x = p.y = p.z = 0.0f;
}
// One vertex of a drop's quad. The loop writes through `v`, one vertex pointer; the field references are what give
// the original's six per-field induction pointers (member stores through `v` or an EffectVertex& parameter keep one
// pointer: 1201 bytes).
static inline void SetDropVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
                                        float tv)
{
    color = 0xffffffff;
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the pointer; normal.x = 0 and so on give 12 differing bytes in the constructor.
    float* n = &normal.x;
    n[0] = 0; n[1] = 0; n[2] = 0;
    u = tu;
    v = tv;
    u2 = 0;
    v2 = 0;
// Exact: see SetZero above; the vertex loop is described at SetDropVertex.
    SetZero(trunkPos);
    SetZero(hoodPos);
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .25f, .5f);
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .5f, .5f);
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .5f, 1.0f);
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .25f, 1.0f);
void CarRain::SetBounds(CarBodyObject* body, CarBodyObject* trunk, CarBodyObject* hood)
    ownBounds = body->bounds;
    CarBodyObject* hood = hoodObject;
        AddRev(&v->position, up * s);
        AddRevX(&v->position, up * s);
        AddRev(&v->position, right * h);
        AddRev(&v->position, right * h);
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x46dd80: "obj name: %s"

## Notes moved from the source (2027-01-01)

### CarRain::CarRain, 0x46d830

Both saved matrices are reset before both positions: the stores at equal offsets keep their order (savedTrunk, savedHood, trunkPos,
hoodPos), which gives the original's schedule.

### CarRain::Init, 0x46dd80

totalCount is accumulated in the member itself (three += statements); a single sum expression
loads and adds the counts in a different order.

### CarRain::SetBounds, 0x46e1a0

Bounds struct copied by an inline member-wise operator= (SceneBounds style), then scaled by the inline
Vec3::operator*=(float).
Copy first, then scale the radius: VC6 treats the stores as unaliased and schedules the radius scale ahead of
the copy.

### CarRain::Update, 0x46e2d0

Use the counted `for (int left = n; left; left--, d++)` loop, not do/while: it fixes the count spill order.

## 2027-01-01: fakematch tags looked at again

0x46e430: 5240 searched forms, none exact. Whole matrix copies give 43 differing bytes, also through accessors of SceneNode (45 and 47).

## 0x46e430 `CarRain::Render`: compared with the 1.00 build

2027-01-02: The 1.00 source is ours with DrawMesh of one argument; same code. Without the reference 14 lines differ in both builds.
## 2027-01-02: CarRain::Render 0x46e430

Plain 43 bytes; with the node in a local 15. Exact with all five matrix copies through one inline `memcpy(d.m, s, sizeof(d.m))` helper and no `hood` local, but only this function
needs the helper. As SceneTransform::operator= the memcpy makes 12 functions differ. The tag stays.

## 2027-01-02: CarRain::Render 0x46e430, tag gone

`liveBody = bodyObject->world;`, `if (hoodObject != 0) { liveHood = hoodObject->world; ..`. Before, one-use `const SceneTransform&` locals. SceneTransform::operator= (history/headers.md) has the
reference as its parameter.
