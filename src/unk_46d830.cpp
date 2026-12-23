// CarRain (0x46d830-0x46e84f, vtable 0x4e1f3c). Map: analysis/range-46d830.md section 3.
#include "nullstr.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_476490.h"
#include "unk_4766d0.h"
#include "unk_46d830.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

static const float kDropSizeStep = 5.3710937e-5f; // 0x4e1f60 (0x386147ae): 0.055 / 1024
static const float kDropPeriod = 0.25f;       // 0x4e1f38: seconds a drop takes to run its course

// dst += o with the operands added in the original's order (o first).
inline void AddRev(Vec3* dst, const Vec3& o)
{
    dst->x = o.x + dst->x;
    dst->y = o.y + dst->y;
    dst->z = o.z + dst->z;
}

// AddRev with the x add built from two separate float temps (flips VC6's fadd operand order for x).
static __forceinline void AddRevX(Vec3* d, const Vec3& o)
{
    float a = o.x;
    float b = d->x;
    d->x = b + a;
    d->y = o.y + d->y;
    d->z = o.z + d->z;
}

// Copies a Vec3 through integer registers.
inline void CopyBits(Vec3* dst, const Vec3& src)
{
    int* d = (int*)dst;
    d[0] = *(const int*)&src.x;
    d[1] = *(const int*)&src.y;
    d[2] = *(const int*)&src.z;
}

// Resets one rain mesh's saved transform to identity and its translation to zero (hood and trunk in the constructor).
// 2026-12-17 (iteration 258): through this reference helper VC6 schedules the identity stores as in the original (m[0]
// first among the 1.0 stores, then m[2], m[1], m[3], m[7], m[6], m[4], ...) and keeps the vptr store first; the direct
// member call `savedTrunk.SetIdentity()` emits the chain order instead (406 differing bytes).
static __forceinline void ResetPart(SceneTransform& t, Vec3& p)
{
    t.SetIdentity();
    p.x = p.y = p.z = 0.0f;
}
// 2026-12-22 (iteration 308): one vertex of a drop's quad. The loop writes through `v`, one vertex pointer; the field
// references are what give the original's six per-field induction pointers (member stores through `v` or an
// EffectVertex& parameter keep one pointer: 1201 bytes).
static __forceinline void SetDropVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
                                        float tv)
{
    color = 0xffffffff;
    float* n = &normal.x;
    n[0] = 0; n[1] = 0; n[2] = 0;
    u = tu;
    v = tv;
    u2 = 0;
    v2 = 0;
}

// NONMATCHING: RALLYTROPHY 0x46d830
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
CarRain::CarRain(int count)
{
#if 0 // 2026-12-17 (iteration 258): the identity / zero stores are ResetPart (SceneTransform::SetIdentity) below. Old text:
    savedTrunk.m[5] = savedTrunk.m[10] = savedTrunk.m[15] = savedTrunk.m[0] = 1.0f;
    savedTrunk.m[1] = savedTrunk.m[2] = 0.0f;
    savedHood.m[5] = savedHood.m[10] = savedHood.m[15] = savedHood.m[0] = 1.0f;
    savedHood.m[1] = savedHood.m[2] = 0.0f;
    savedTrunk.m[4] = savedTrunk.m[6] = savedTrunk.m[7] = savedTrunk.m[3] = 0.0f;
    savedTrunk.m[8] = savedTrunk.m[9] = savedTrunk.m[11] = 0.0f;
    savedTrunk.m[12] = savedTrunk.m[13] = savedTrunk.m[14] = 0.0f;
    trunkPos.x = trunkPos.y = trunkPos.z = 0.0f;
#endif
    ResetPart(savedTrunk, trunkPos);
    texture = 0;
    mesh = 0;
    drops = 0;
    bodyVerts = 0;
    hoodVerts = 0;
    trunkVerts = 0;
    bodyObject = 0;
    trunkObject = 0;
    hoodObject = 0;
    bodyCount = 0;
    hoodCount = 0;
    trunkCount = 0;
    dropCount = count;
#if 0 // 2026-12-17 (iteration 258): ResetPart below. Old text:
    savedHood.m[4] = savedHood.m[6] = savedHood.m[7] = savedHood.m[3] = 0.0f;
    savedHood.m[8] = savedHood.m[9] = savedHood.m[11] = 0.0f;
    savedHood.m[12] = savedHood.m[13] = savedHood.m[14] = 0.0f;
    hoodPos.x = hoodPos.y = hoodPos.z = 0.0f;
#endif
    ResetPart(savedHood, hoodPos);
    drops = new CarDrop[count];
    DynamicMesh* m = new DynamicMesh;
    mesh = m;
    m->material = 0;
    m->vertices = new EffectVertex[count * 4];
    m->indices = new WORD[count * 6];
    mesh->unk24 = 0;
    mesh->triangleCount = (WORD)(dropCount * 2);
    mesh->vertexCount = (WORD)(dropCount * 4);
    mesh->owner = 0;
    WORD* ix = mesh->indices;
    int i;
    for (i = 0; i < count; i++) {
        int v = i << 2;
        *ix++ = v;
        *ix++ = v + 1;
        *ix++ = v + 2;
        *ix++ = v;
        *ix++ = v + 2;
        *ix++ = v + 3;
    }
    EffectVertex* v = mesh->vertices;
    for (i = 0; i < count; i++) {
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .25f, .5f);
        v++;
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .5f, .5f);
        v++;
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .5f, 1.0f);
        v++;
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .25f, 1.0f);
        v++;
    }
    id = 0; // 2026-12-15 (iteration 237): SceneNode::id (was unk8)
}

// FUNCTION: RALLYTROPHY 0x46dc50
// SYMBOL: ??_GCarRain@@UAEPAXI@Z
typedef void Generated_46dc50();

// FUNCTION: RALLYTROPHY 0x46dc70
CarRain::~CarRain()
{
    if (mesh != 0) {
        delete mesh;
    }
    delete[] drops;
    delete[] bodyVerts;
    delete[] hoodVerts;
    delete[] trunkVerts;
}


// Picks a new size and a random rain mesh vertex for a drop (inlined into Init and Update).
inline void CarRain::Respawn(CarDrop* drop)
{
    drop->size = (float)(rand() & 0x3ff) * kDropSizeStep + 0.015f;
    int r = rand() % totalCount;
    if (r < bodyCount) {
        CopyBits(&drop->pos, bodyVerts[r]);
        drop->matrix = &liveBody;
    } else if (r < hoodCount + bodyCount) {
        CopyBits(&drop->pos, hoodVerts[r - bodyCount]);
        drop->matrix = &liveHood;
    } else {
        CopyBits(&drop->pos, trunkVerts[r - hoodCount - bodyCount]);
        drop->matrix = &liveTrunk;
    }
}

// FUNCTION: RALLYTROPHY 0x46dd80
// totalCount is accumulated in the member itself (three += statements); a single sum expression
// loads and adds the counts in a different order.
void CarRain::Init(RainScene* scene)
{
    int z = 0;
    WindowMeshData* body = (WindowMeshData*)z;
    WindowMeshData* trunk = (WindowMeshData*)z;
    WindowMeshData* hood = (WindowMeshData*)z;
    int i = z;
    for (;;) {
        if (i >= (int)scene->objects.size()) {
            break;
        }
        SceneObject* obj = scene->objects[i];
        if (obj->type == 1) {
            const char* name = NullStr::Get();
            if (obj->name != 0) {
                name = obj->name;
            }
            if (_stricmp(name, "rain_body") == 0) {
                body = obj->source.GetMeshData(0);
                memcpy(&savedBody, obj->matrix, sizeof(savedBody));
                {
                    int* dst = (int*)&bodyPos;
                    dst[0] = obj->posX;
                    dst[1] = obj->posY;
                    dst[2] = obj->posZ;
                }
            }
            if (_stricmp(name, "rain_hood") == 0) {
                hood = obj->source.GetMeshData(0);
                memcpy(&savedHood, obj->matrix, sizeof(savedHood));
                {
                    int* dst = (int*)&hoodPos;
                    dst[0] = obj->posX;
                    dst[1] = obj->posY;
                    dst[2] = obj->posZ;
                }
            }
            if (_stricmp(name, "rain_trunk") == 0) {
                trunk = obj->source.GetMeshData(0);
                memcpy(&savedTrunk, obj->matrix, sizeof(savedTrunk));
                {
                    int* dst = (int*)&trunkPos;
                    dst[0] = obj->posX;
                    dst[1] = obj->posY;
                    dst[2] = obj->posZ;
                }
            }
        }
        i++;
    }
    int n = body->vertexCount;
    bodyCount = n;
    bodyVerts = new Vec3[n];
    memcpy(bodyVerts, body->vertices, body->vertexCount * sizeof(Vec3));
    if (trunk != 0) {
        n = trunk->vertexCount;
        trunkCount = n;
        trunkVerts = new Vec3[n];
        memcpy(trunkVerts, trunk->vertices, trunk->vertexCount * sizeof(Vec3));
    }
    if (hood != 0) {
        n = hood->vertexCount;
        hoodCount = n;
        hoodVerts = new Vec3[n];
        memcpy(hoodVerts, hood->vertices, hood->vertexCount * sizeof(Vec3));
    }
    totalCount = bodyCount;
    totalCount += trunkCount;
    totalCount += hoodCount;
    int count;
    i = 0;
    count = dropCount;
    if (count > 0) {
        for (; i < count; i++) {
            CarDrop* d = drops + i;
            d->phase = (float)i / (float)count;
            Respawn(d);
        }
    }
}


// 2026-12-15 (iteration 237): SceneNode::boundsA (was CarRain::bounds, CarBounds: min / max / radius are a / b / d); the box is scaled by
// ScaleBox (CarPoint::operator*= of the old view).
static __forceinline void ScaleBox(ScenePoint& p, float k)
{
    p.x *= k;
    p.y *= k;
    p.z *= k;
}

// original: FUN_0046e1a0
// FUNCTION: RALLYTROPHY 0x46e1a0
// Bounds struct copied by an inline member-wise operator= (SceneBounds style), then scaled by an inline
// CarPoint::operator*=(float).
// Copy first, then scale the radius: VC6 treats the stores as unaliased and schedules the radius scale ahead of
// the copy.
// History: analysis/history/unk_46d830.md
void CarRain::SetBounds(CarBodyObject* body, CarBodyObject* trunk, CarBodyObject* hood)
{
    boundsA = body->bounds;
    boundsA.d *= 1.1f;
    bodyObject = body;
    trunkObject = trunk;
    hoodObject = hood;
    ScaleBox(boundsA.a, 1.1f);
    ScaleBox(boundsA.b, 1.1f);
}

extern float DAT_004e1f38;
extern float DAT_004e1348;

// original: FUN_0046e2d0
// FUNCTION: RALLYTROPHY 0x46e2d0
// Use the counted `for (int left = n; left; left--, d++)` loop, not do/while: it fixes the count spill order.
// History: analysis/history/unk_46d830.md
void CarRain::Update(float dt)
{
    float step = dt / DAT_004e1f38;
    int n = dropCount;
    if (n > 0) {
        CarDrop* d = drops;
        for (int left = n; left; left--, d++) {
            float phase;
            d->phase = (phase = step + d->phase);
            if (!(phase < DAT_004e1348)) {
                d->phase = phase - (float)floor(phase);
                Respawn(d);
            }
        }
    }
}

// Transforms *point by *matrix (row vectors, translation in row 3) into *result: the original's
// hand-written x87 block (also used by the sound module); pointer locals are reloaded into registers.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define CAR_TRANSFORM_POINT() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, result \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+48] \
    __asm fxch st(1) \
    __asm fadd dword ptr [edx+52] \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+56] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

// FUNCTION: RALLYTROPHY 0x46e430
// 2026-12-20 (iteration 282, 6 compiles): the hood matrix's translation row is named once (`Vec3& hoodTranslation = liveHood.Row(3)`,
// SceneTransform::Row) and written in both fallback arms (exact). `CopyBits(&liveHood.Row(3), ...)` or `liveHood.Row(3) = ...` at both
// sites flips the x add of the first and third vertex's AddRev (`fld [esi]; fadd [eax]`, 4 bytes; one Row expansion per site, iteration 281).
// The count of Row expansions decides it (not parity alone): casts + CameraAxes exact; Row at both sites off; casts + camera->Right() /
// Up() off; hoodTranslation + camera->Right() / Up() exact (kept: no casts left in the function).
void CarRain::Render(RenderDevice* device, Camera* camera)
{
    if (texture == 0) {
        return;
    }
    const SceneTransform& bodyWorld = bodyObject->world; // 2026-12-17 (iteration 258): CarMatrix is SceneTransform
    SceneTransform* body = &liveBody;
    memcpy(body, &bodyWorld, sizeof(liveBody));
    Vec3& hoodTranslation = liveHood.Row(3);
    CarBodyObject* hood = *(CarBodyObject* volatile*)&hoodObject;
    if (hood != 0) {
        memcpy(&liveHood, &hood->world, sizeof(liveHood));
    } else {
        memcpy(&liveHood, &savedHood, sizeof(liveHood));
#if 0 // 2026-12-20 (iteration 282): the translation row through SceneTransform::Row. Old line (f3876b9):
        CopyBits((Vec3*)&liveHood.m[12], hoodPos);
#endif
        CopyBits(&hoodTranslation, hoodPos);
        liveHood.Multiply(body);
    }
    if (trunkObject != 0) {
        memcpy(&liveTrunk, &trunkObject->world, sizeof(liveTrunk));
    } else {
        // The original builds the trunk matrix in the hood's matrix here (copy and paste slip).
        memcpy(&liveHood, &savedTrunk, sizeof(liveHood));
#if 0 // 2026-12-20 (iteration 282): as above. Old line (f3876b9):
        CopyBits((Vec3*)&liveHood.m[12], trunkPos);
#endif
        CopyBits(&hoodTranslation, trunkPos);
        liveHood.Multiply(&liveBody);
    }
    mesh->material = texture;
    // 2026-12-15 (iteration 236): interim view: the axes as direct Vec3 members of the camera (CameraAxes, include/view_object.h: with
    // camera->Right() / Up() 4 bytes differ); was `camera->right` / `camera->up` of the retired Camera field view.
#if 0 // 2026-12-20 (iteration 282): the camera's own row accessors (Camera::Right / Up through SceneTransform::Row): exact together with
// hoodTranslation (with the two `(Vec3*)&liveHood.m[12]` casts they flip the same AddRev x adds, 4 bytes). Old lines (f3876b9):
    Vec3 right = ((CameraAxes*)camera)->right;
    Vec3 up = ((CameraAxes*)camera)->up;
#endif
    Vec3 right = camera->Right();
    Vec3 up = camera->Up();
    EffectVertex* v = mesh->vertices;
    Color color;
    color.value = 0xffffffff;
    int i;
    for (i = 0; i < dropCount; i++) {
        CarDrop* d = &drops[i];
        float s = (d->phase * 0.8f + 0.2f) * d->size;
        float h = s * 0.5f;
        color.a = (BYTE)FloatToInt((1.0f - d->phase) * 255.0f);
        Vec3 pos;
        const SceneTransform* matrix = d->matrix;
        const Vec3* point = &d->pos;
        Vec3* result = &pos;
        CAR_TRANSFORM_POINT();
        CopyBits(&v->position, pos);
        AddRev(&v->position, up * s);
        v->position -= right * h;
        v->color = color.value;
        v++;
        CopyBits(&v->position, pos);
        AddRevX(&v->position, up * s);
        AddRev(&v->position, right * h);
        v->color = color.value;
        v++;
        CopyBits(&v->position, pos);
        AddRev(&v->position, right * h);
        v->color = color.value;
        v++;
        CopyBits(&v->position, pos);
        v->position -= right * h;
        v->color = color.value;
        v++;
    }
    device->vf44(1);
    device->DrawMesh(mesh, 1);
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x46e820
// SYMBOL: _$E28
typedef void Generated_46e820();

// FUNCTION: RALLYTROPHY 0x46e840
// SYMBOL: _$E27
typedef void Generated_46e840();
