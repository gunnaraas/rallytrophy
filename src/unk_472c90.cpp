// ViewMat::SetInverseOf and the Rain weather effect (0x472c90-0x47419f). Map:
// analysis/range-46fdf0.md section 3.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_47b4c0.h"
#include "unk_474c50.h"
#include "unk_472c90.h"
#include "unk_479170.h"
#include "scene_object.h"
#include <math.h>
#include <stdlib.h>

// 2026-12-23 (iteration 331): SceneTransform::SetInverseOf 0x472c90 is an inline function of src/unk_46fdf0.cpp (previous lines: commit
// 76852f8d).

// Writing the normal through a Vec3 pointer gives the original single induction pointer per vertex field.
static inline void ClearVec(Vec3* p)
{
    p->x = 0;
    p->y = 0;
    p->z = 0;
}

// original: FUN_00472d00
// FUNCTION: RALLYTROPHY 0x472d00
// Codegen notes: int w = (WORD)count and `i << 2` in the splash index loop. The mesh counts and both array pointers
// are read back through dropMesh/splashMesh (the local from new Mesh is used only for the material and array
// stores); that gives the original reload placement without volatile. queryKind is set by the TrackQuery member
// constructor, which puts its store between the vector init and the member's EH state.
RainEffect::RainEffect(TextureLoader* loader, int dropCount_, int splashCount_)
{
    dropCount = dropCount_;
    dropDrawCount = dropCount_;
    splashCount = splashCount_;
    splashDrawCount = splashCount_;
    material = new Sprite;
    material->texture = loader->Load("data/global/weather/raindrops.tga", 0x40);
    material->unk98 = 0xd;
    material->unk9c = 2;
    material->unk18 = 5;
    material->unk1c = 6;
    material->unk60[0] = 1.0f;
    material->unk60[1] = 1.0f;
    material->unk60[2] = 1.0f;
    material->unk60[3] = 1.0f;
    material->unk70[0] = 0.0f;
    material->unk70[1] = 0.0f;
    material->unk70[2] = 0.0f;
    material->unk70[3] = 0.0f;
    material->unk24 = 4;
    material->unk84 = 0xf;
    int i;
    Mesh* m = new Mesh;
    dropMesh = m;
    m->material = material;
    m->vertices = new EffectVertex[dropCount_ * 4];
    m->indices = new WORD[dropCount_ * 6];
    dropMesh->unk24 = 0;
    int w = (WORD)dropCount;
    dropMesh->primitiveCount = w * 2;
    dropMesh->vertexCount = w * 4;
    WORD* idx = dropMesh->indices;
    for (i = 0; i < dropCount_; i++) {
        int b = i << 2;
        *idx++ = b;
        *idx++ = b + 1;
        *idx++ = b + 2;
        *idx++ = b;
        *idx++ = b + 2;
        *idx++ = b + 3;
    }
    EffectVertex* v = dropMesh->vertices;
    for (i = 0; i < dropCount_; i++) {
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 0;
        v->v = 0.5f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 1.0f;
        v->v = 0.5f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 1.0f;
        v->v = 0;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 0;
        v->v = 0;
        v++;
    }
    m = new Mesh;
    m->material = material;
    splashMesh = m;
    m->vertices = new EffectVertex[splashCount_ * 4];
    m->indices = new WORD[splashCount_ * 6];
    splashMesh->unk24 = 0;
    w = (WORD)splashCount;
    splashMesh->primitiveCount = w * 2;
    splashMesh->vertexCount = w * 4;
    idx = splashMesh->indices;
    for (i = 0; i < splashCount_; i++) {
        int b = i << 2;
        *idx++ = b;
        *idx++ = b + 1;
        *idx++ = b + 2;
        *idx++ = b;
        *idx++ = b + 2;
        *idx++ = b + 3;
    }
    v = splashMesh->vertices;
    for (i = 0; i < splashCount_; i++) {
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 0;
        v->v = 1.0f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 0.25f;
        v->v = 1.0f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 0.25f;
        v->v = 0.5f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 0;
        v->v = 0.5f;
        v++;
    }
    drops = new int[dropCount_ * 3];
    splashes = new RainSplash[splashCount_];
    velocity.x = 0.0f;
    velocity.y = 30.0f;
    velocity.z = 0.0f;
    threshold = 1.0f;
    boxSize = 40.0f;
    streakWidth = 0.03f;
    splashSizeOld = 0.025f;
    splashSizeNew = 0.085f;
    InitDrops();
    query.tris.reserve(0x200);
}

// The abstract base's out-of-line destructor (no callers; derived constructors keep it inline).
// fakematch: a call with inlining off keeps the destructor out of line.
#pragma inline_depth(0)
void ReleaseWeatherEffect(WeatherEffect* p) { p->WeatherEffect::~WeatherEffect(); }
#pragma inline_depth()

// FUNCTION: RALLYTROPHY 0x4732a0
// SYMBOL: ??1WeatherEffect@@UAE@XZ
typedef void Generated_4732a0();

// FUNCTION: RALLYTROPHY 0x4732b0
// SYMBOL: ??_GWeatherEffect@@UAEPAXI@Z
typedef void Generated_4732b0();

// FUNCTION: RALLYTROPHY 0x4732d0
// SYMBOL: ??_GRainEffect@@UAEPAXI@Z
typedef void Generated_4732d0();

// original: FUN_004732f0
// FUNCTION: RALLYTROPHY 0x4732f0
RainEffect::~RainEffect()
{
    delete material;
    operator delete(drops);
    delete[] splashes;
    delete dropMesh;
    delete splashMesh;
}

static const float kFixedScale = 3.9999390f; // 0x4e2008: 16383 * this = 65535

// original: FUN_004733d0
// FUNCTION: RALLYTROPHY 0x4733d0
void RainEffect::InitDrops()
{
    for (int i = 0; i < dropCount; i++) {
        int* p = &drops[i * 3];
        p[0] = (int)((float)(rand() & 0x3fff) * kFixedScale);
        p[1] = (int)((float)(rand() & 0x3fff) * kFixedScale);
        p[2] = (int)((float)(rand() & 0x3fff) * kFixedScale);
    }
    for (int j = 0; j < splashCount; j++) {
        splashes[j].delay = -(rand() & 0xff);
    }
}

extern int DAT_00501428; // graphics quality: 0 = effects off

// Component-wise copy (the original's three load/store pairs).
inline void Set(Vec3& a, const Vec3& b)
{
    a.x = b.x;
    a.y = b.y;
    a.z = b.z;
}

// The original has one vector class (ScenePoint); the decomp's Vec3 members are viewed as it here.
// 2026-12-15 (iteration 224): ScenePoint is a typedef of Vec3, so SP is an identity and is gone:
#if 0
inline const ScenePoint& SP(const Vec3& v) { return (const ScenePoint&)v; }
#endif
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3, so the three ScenePoint overloads below are Set(Vec3&, const Vec3&) above.
#if 0
inline void Set(ScenePoint& a, const ScenePoint& b)
{
    a.x = b.x;
    a.y = b.y;
    a.z = b.z;
}
inline void Set(Vec3& a, const ScenePoint& b) { Set((ScenePoint&)a, b); }
inline void Set(ScenePoint& a, const Vec3& b) { Set(a, SP(b)); }
#endif

#pragma auto_inline(off)
CollTriVector::iterator CollTriVector::Erase(iterator first, iterator last) { return erase(first, last); }
#pragma auto_inline(on)

#include "x87_cross.h"

// File-scope matrix with an empty destructor and no constructor: the identity stores are written inline after the EH state store.
struct RainMatrix {
    ~RainMatrix() {}
    float m[16];
};

// Scales v to unit length.
// 2026-12-17 (iteration 258): RainEffect::Update's tangent; through the reference the y and z products are the
// original's `fld e.y; fmul st,st(1)` / `fxch st(1); fmul st,st(1)` (inline: `fld st(0); fmul e.y`).
// 2026-12-22 (iteration 309): the length through Vec3::Length(). Previous lines: commit ce65cf7e.
static __forceinline void Normalize(Vec3& v)
{
    float inv = 1.0f / v.Length();
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}

// Programs the projection (field of view, aspect 1, near, far). The same inline as unk_464ab0.cpp's SetProjection: the
// original stores the three float parameters to homes ([ebp-0x28], dead dt and camera parameter slots) and pushes them
// from registers, which a direct vf51 call does not do (2026-12-17, iteration 258).
// 2026-12-17 (iteration 259): now the shared inline of include/rallytrophy.h. Old text:
#if 0
static inline void SetProjection(RenderDevice* device, float fov, float nearPlane, float farPlane)
{
    device->vf51(fov, 1.0f, nearPlane, farPlane, 1);
}
#endif

// 2026-12-22 (iteration 309): sum in the order z, y, x, as the original adds it.
static inline float Dot(const Vec3& a, const Vec3& b) { return a.z * b.z + a.y * b.y + a.x * b.x; }

// 2026-12-22 (iteration 310): the file-local SetSphere / SetBox are members of TrackQuery now (include/unk_472c90.h). Previous lines: commit 5acfd786.

// Scales v by k.
static inline void Scale(Vec3& v, float k)
{
    v.x *= k;
    v.y *= k;
    v.z *= k;
}

// original: FUN_00473470
// NONMATCHING: RALLYTROPHY 0x473470
// 3318 vs 3324 bytes; same calls, EH states and FPU code. Open: register assignment (original this=ebx saved to
// [ebp-0x124], vertex/device=edi; here this=edi) and the lo/hi/sphere setup and tri-pick temporaries of the splash part.
// Tried 2026-10-30 night: local `r=&query.tris` pointer (449->443), step/right/world declaration orders, late step, size/begin locals in the tri pick; whole-function reg allocation still differs (orig spills this, size in ebx; wind slot 0x14 higher).
// Re-pass 2026-11-01: float sums checked against the original (same fadd association, only fld/fmul operand order differs in the splash facing test); `RainEffect* volatile self = this;` read for threshold and splashSizeOld/New brought 443->348 insns differ (3323 vs 3324 bytes); tried self for other fields, px/py/pz or int-copied camera position before WorldMatrix, decl order of step/world, no r pointer; still differs: this in ebx with automatic spill vs ours volatile self push, WorldMatrix init order after camera loads, slot offsets.
// Pass 2026-11-13: 344 -> 342 insns differ, 2773 -> 2629 differing bytes (3321 vs 3324). File-scope ctor-less RainMatrix + inline identity stores (EH state 0 before the stores), camera position copied as ints before the matrix, self declared after wind. Open: this=ebx w/o volatile self (439 insns), vertex=edi/camera=esi roles, lo/hi copy+Clear scheduling.
// Reorder pass 2026-11-17: 339 -> 317 insns differ (3321 vs 3324): reorder.py swaps of lo/hi query stores, world.m zero stores, qc/cb order, rel.z -= half. Lead (lo/hi after Clear, shadowed ca/cb/cresult in splash) tested: worse.
// Pass 2026-11-15 (r16): 342 -> 339 insns differ (3321 vs 3324 bytes): volatile self declared before RainMatrix world, lens scale written out per use (`wind.x *= 0.05f / scale` x3, no k local). Tried: r pointer forms (Tris()/query.tris direct -> 473 insns), non-volatile this (439), t2 copy for splash sizes (417-439), lo/hi adjust after Clear (379), Sub via S414Vec3 for e (425; calls.py Sub diffs on pos-A are alias names only), fused wind exprs, self at function top (343).
// 2026-12-05 (asm->inline-helper sweep): both CROSS() sites as X87Cross with direct arguments: 2376 -> 2393 bytes, insdiff 315 -> 366; plus dropping `volatile self`: 2752 bytes / 3313 size. Not kept.
// 2026-12-06 rung 10 (Sonnet, ~85 compiles, no gain, 3324 bytes / 2376 differing unchanged): found that the original's y/z lens scale is `fld y; fmul k` (k in the dead camera slot [ebp+0xc]) where ours is `fld k; fmul y`; named k, volatile k, double k, `y = y * k`, `y = k * y`, a forceinline ScaleVec(wind, 0.05f / scale) helper all emit ours (VC6 canonicalises). qa/qb/qc/qd declaration order (24 perms) does not move the frame slots (orig layout qc,qa,qb,qd; ours qb,qa,qc,qd). World-matrix store order is canonicalised by the compiler (row-order source gives identical bytes). Both CROSS sites as direct-argument X87Cross: 364 insns vs 313 (worse again; orig stores fwd to its own slot AND to the b arg temp, so fwd is a real local). Without `volatile self` ours has this=ebx but camera=edi/v=esi (orig camera=esi, v=edi; w shares edi with v): 475 insns differ even after swapping esi/edi, 3316 bytes.
// 2026-12-08 steering cleanup: removed `RainEffect* volatile self = this;` (plain member reads): 3324/2376 differing with it -> 3316/2749 without (this=ebx, camera/vertex roles swapped as noted above). Restore it only if the rest ever matches.
// 2026-12-08 natural-form pass (4 compiles): camera position int-pun copy replaced by typed float stores into world.m[12..14] (identical bytes, 3316/2749); half local / decl order of half and p[1] -= fall: no change.
// 2026-12-08 rung 2 cont. (~40 compiles): the only [ebp-0x124] reload in the original is `this` re-read for splashSizeOld/New after tri took ebx (register priority tri > this there; ours keeps this in ebx). Plain `float thr = threshold;` before the drop loop gives size 3324 (2749 -> 2408 bytes) but insdiff 651 -> 678 lines and no this spill. No effect: sizes/splashDrawCount locals, s/sv/step declaration moves, qc,qa,qb,qd order, tri->normal/v0..v2 locals, v[0..3] indexing, camera-> instead of fwd->, dropDrawCount local; camera=esi/v=edi roles never flipped.
// Merge review 2026-12-08: `float thr = threshold;` NOT kept: it reaches 3324 bytes (2408 differing) but insdiff --norm rises 653 -> 680, so the size match is from the frame temp, not the structure. The ScenePoint retype alone is byte-identical (3316/2749, 653) with the original call targets.
// 2026-12-13 (iteration 124, rung 3b, ~45 compiles): insdiff --norm 762 -> 474 lines (3278 vs 3324 bytes, 2834 differing; bytes rose though lines fell). Natural: lo/hi copied from world.m[12..14] instead of camera->position (fewer camera refs flips camera=esi/v=edi like the original; either Set(lo/hi, camera->position) flips it back, 769), rel.z computed before rel.y (548 -> 540), splash loop as `for (RainSplash* e = s + splashDrawCount; s < e; s++)` (540 -> 474; counted local nsp 510). No effect: sphere.center from world (worse), r declared elsewhere/reference, local self for splashSize*, thr local (596), nearP/farP locals, drop-loop count/pointer forms, reorder.py on the splash setup (worse). Left: the original keeps r=&query.tris in a stack slot and tri in ebx with this spilled in the splash loop (ours keeps this in ebx, tri in edx), vf51 arg temps, CROSS slot reuse of dead param slots.
// 2026-12-13 (iteration 137, rung 3b, ~50 compiles): insdiff --norm 474 -> 433 lines, 3278 -> 3268 vs 3324 bytes, 2834 -> 2820 differing. Natural: both CROSS() blocks are the shared X87Cross(out, a, b) (macro removed; site 2 direct args alone 474 -> 439, the pointer-store order now matches; site 1 identical either way), lo/hi built with the +-20 in their initialisers (439 -> 433). No effect: ca/cb/cresult declaration order (6 perms, 474/475), fov/near/far locals or int copies (437-443), vf51 hoisted (454), Set(lo/hi, camera->position) (658-671), query stores without lo/hi locals (447), lo/hi after Clear (451), count/index forms of the splash loop (469-726), r/bools/eyeDot declaration moves, tri pick via query.tris/Tris()/size local. Left: this spill [ebp-0x124] with tri in ebx, vf51 args through dead param slots (+22 bytes), lo/hi int copies, Set(pos, ...) and axisA temps (+35/+27 bytes).
// 2026-12-14 (iteration 148, rung 3b, ~14 compiles): insdiff --norm 433 -> 417 lines, 3268 -> 3244 vs 3324 bytes. Natural: tri axis crossed straight into s->axisA (no axis temp, 425), eyeDot read through camera->forward instead of fwd (417). No effect/worse: pos temp removed (450), pos fused with normal*0.02 (455), fwd->camera->forward in splash facing test (510) or drop loop (692), double eyeDot (424), accumulated eyeDot (417 same). Left: this spill at [ebp-0x124], lens-scale fld y;fmul k order, camera int copies before identity stores, vf51 args via dead param slots.
// Merge review 2026-12-14 (iteration 148): kept only the camera->forward reads in eyeDot (3268 -> 3274 bytes, 263 -> 259 insdiff --norm lines, 2820 -> 2835 differing). The cross straight into s->axisA was NOT kept: dropping the axis temp and its Set copy shrinks the function by 24 bytes away from the original's 3324, so the original most likely has the temp and the copy.
// 2026-12-14 (iteration 162, rung 3b, ~8 compiles): no gain (3274 vs 3324, 2835 differing, insdiff --norm 431 unchanged). Lens scale: original is dx held in st (double), wind.y/z stored, `fld scale; fld 0.05; fdiv st,st(1); fstp k(dead param slot)`, then x = dx*k, y/z `fld y; fmul k`: `double dx; float k = 0.05f/camera->lensScale; x = dx*k; y *= k; z *= k` 463 lines, with `double scale` 438 (const becomes QWORD, fdiv st,st(1) matches), `(float)scale` 441, k-first single expressions 467 (3286 bytes). Not kept (more lines). Also worse: counted splash loop 492, guarded do/while 850, eyeDot before the query stores 440.
// 2026-12-15 (iteration 216, position-read lever, 1 compile): `RainMatrix world` as the real SceneTransform and its 12 reads of m[12..14] as world.translation().x/.y/.z: 3274 bytes / 2835 differing unchanged, insdiff --norm 431 -> 436 lines; not kept.
// 2026-12-17 (iteration 256, math-level sweep): sqrtf: no change.
// 2026-12-17 (iteration 258, ~60 compiles): 3274 -> 3304 vs 3324 bytes, 2835 -> 2747 differing, raw insdiff 763 -> 726 lines, --norm 259 -> 256. The EH tables already match (maxState 28, same parents); the triage "0,0" EH difference is the two bool stores (`mov [ebp+0x1b],cl` in the original, immediates here). BEHAVIOUR FIX: the original's splash loop is `for (j = 0; j < splashDrawCount; j++)` with `s++` at the end of the body, so `continue` (no triangle found) does NOT advance s (its `je` goes to the j++ at 0x474115, past the s++ at 0x47410c); ours advanced s on every pass (old: `for (RainSplash* e = s + splashDrawCount; s < e; s++)`). Kept (each from the original's code): r starts at 0 and is set to &query.tris after CollectNear ([ebp-0x80] zeroed before the loop); the SetProjection inline (vf51's three float parameter homes, exactly the original's 9 instructions); eyeDot through fwd (`mov eax,[ebp-0xdc]`); rel computed and adjusted x, y, z (iteration 124's z-before-y is not the original's order); `const ScenePoint& n = tri->normal` (the [ebp-0x128] home, raw 812 -> 739); Normalize(Vec3&) (the original's normalise schedule exactly).
// 2026-12-17 (iteration 258) evidence, not kept: lo/hi as `ScenePoint lo = camera->position; ... lo.x -= 20.0f` reproduce the original's 45-instruction setup block exactly (fld [cam+0x14]; int copies; adjust in memory) and size 3338, but flip camera/vertex registers in the drop part (camera=edi, 2774 differing, raw 840); every other spelling with camera reads (operator=, component copies, 3-float ctor) flips too, while lo/hi from world.m[12..14] keep camera=esi. No tie lever found: renames (camera, device, w, v), v/p and w/X87Cross order, fwd as the cross argument or in the drop test, qa/qb whole-Vec3 copies, Dot helper for eyeDot, sphere from world. The CROSS-macro form with ca/cb/cresult pointers set before the subtraction (as SnowFall's CROSS) moves the pointer stores before the normalise like the original (raw +20, not kept; it needs the asm duplicated). Tri pick forms (r->begin()[..], *(begin + ..), begin/count locals: identical or worse), a scope block around the pick, tri at function scope: identical. Scale(Vec3&, k) / spelled `size * A.y` for A, B: canonicalised (identical). Left: `this` spilled at entry ([ebp-0x124]) with tri/size in ebx in the pick block (ours: this stays in ebx, tri spilled at [ebp-0x14], 3 extra reloads), the A/B scale operand order, slot layout.
// 2026-12-17 (iteration 258 merge): the replaced body lines (vf51 call, eyeDot, `r = &query.tris`, the splash for-loop header that advanced s on every pass, the el sums, X87Cross / normal adds) are in git commit 0b745fb (iteration 257).
// 2026-12-22 (iteration 309): 3304 / 2747 differing -> 3324 (original) / 36; the instruction sequence is the original's except six commuted
// products. Changes, each from the original's code: matrix rows stored in order; qa..qd assigned before `right` is declared (its EH marker follows the
// stores); lo / hi declared, then copied from camera->position; the query filled through setters; shown before the two flags; Dot helper; p stepped
// at the end of the body; e and axis declared together (the markers between them had held back `fld e.x` and the cross pointers); no `n` local.
// Traced: tri (priority 616) must be coloured before `this` (638 with one more reference): it then gets ebx and `this` is spilled at entry.
// Left: wind.y / wind.z against the shared 0.05f / scale, and size against A.y, A.z, B.y, B.z: `fmul` operand order by symbol number (key = number * 32):
// size 598 must be above the components (599 to 607), wind.y (30) above the quotient's temp. Previous lines: commit ce65cf7e.
// 2026-12-22 (iteration 310, traced with the @X hooks, ~40 variants, nothing kept): all operands are named symbols at selection, so the larger key is
// loaded first. x is direct (A.x 1039, B.x 1041, wind.x 28); A.y/z, B.y/z are made late from the reference parameter of Scale (1165..1171), above the
// factor `size` (598): component first, the original needs them below. wind.y/z (30, 160) are early because of the direct `wind.y` / `qa.y = wind.y`
// uses, below the quotient (931): factor first. With no direct use of wind.y/z (subtract and clear helpers, `qa = wind`) they are late (1111, 1113) and
// load component first as the original, but wind.x then moves. A.x = s->axisA.x copies make y/z early (599, 601 < factor 736) but move the splash pointer.
// 2026-12-23 (iteration 324, ~14 forms, 36 unchanged): A / B as the construction's axis vectors (one pair for both uses, loop or
// function scope) or declared at loop / function scope move the frame (562-787 diff lines). Member copies from s->axisA / axisB (x, y, z)
// give A.y, A.z, B.y, B.z the original operand order, but B.x, the wind products and the splash pointer's base offset then differ.
// 2026-12-23 (iteration 332, traced, code unchanged): symbols are numbered in three passes: fields named in this body (1 to 607), fields at offset 0 reached through an
// inlined reference (834 to 1041), then the fields at offset 4 and 8 of such references (1103 and up, in text order). The wind products are the original's once wind
// is named only through Vec3 methods and helpers, and wind.x gets a lower number than Scale's k. LEAD, not merged (one-use reference, casts), 36 -> 32 differing bytes,
// raw insdiff 24 -> 16 lines, only A / B y and z left: `const ScenePoint& last = *(ScenePoint*)camera->previousPosition; wind = *(ScenePoint*)&world.m[12];
// wind -= last;`, `SetZero(wind)`, `qa = wind; qb = wind;`, `SetZero(qc); SetZero(qd);` with an inline SetZero(Vec3&). Without `last`, wind.x is 2 numbers too high.
// Left: A.y, A.z, B.y, B.z need numbers below the factor and B.x one above it; through any reference helper x comes before y and z. Named here, all three come before it.
// 2026-12-23 (iteration 334, traced; about 210 compiles, 112 of them the count below; code unchanged): the operand key is the number modulo 2048 (n << 5 in 16 bits). DIAGNOSIS on the
// lead: with 889, 897 or 929 assigned dummy ints at the head the function is EXACT (every other count from 880 to 935 is not): A.y .. B.z (1160 to 1166) then pass
// 2048 and sort below `size`, while A.x, B.x (989, 991) and wind.y / z stay above. So the four products are the only thing wrong in the lead, and either some
// 890 more numbers come before A.y, or y and z are numbered before `size` (542) with B.x after it. Not a residue of the TU: 900 more symbols in the function before, or 900
// more file-scope names, change no number. 1.00 (0x46da00) has the same operand orders in wind, A and B although its splash part is shorter.
// Tried for A / B (all keep x 98x to 109x, y and z above it): scale by reference, by pointer, by index, nested, both vectors in one helper, returning the vector, each field
// by reference, local references and pointers, components in the body; copies by constructor, operator=, Set, per field; size written out, through Lerp, declared early or
// late; the whole quad as an inline helper (vectors by value or inside): larger or the frame differs. With `Vec3 previousPosition` and SceneTransform `world`
// the lead needs no casts, but is 20 raw lines (against 16) and the reference `last` must stay (without it 60).
void RainEffect::Update(RenderDevice* device, Camera* camera, int a, int b, float dt)
{
    if (DAT_00501428 == 0) {
        return;
    }
    int step = FloatToInt(dt * 1000.0f);
    RainMatrix world;
    world.m[1] = world.m[2] = world.m[3] = 0.0f;
    world.m[4] = world.m[6] = world.m[7] = 0.0f;
    world.m[8] = world.m[9] = world.m[11] = 0.0f;
    world.m[0] = world.m[5] = world.m[10] = world.m[15] = 1.0f;
    world.m[12] = camera->position.x;
    world.m[13] = camera->position.y;
    world.m[14] = camera->position.z;
    ScenePoint wind;
    if (camera->hasPrevious) {
        wind.x = world.m[12] - camera->previousPosition[0];
        wind.y = world.m[13] - camera->previousPosition[1];
        wind.z = world.m[14] - camera->previousPosition[2];
        float scale = camera->frameTime;
        Scale(wind, 0.05f / scale);
    } else {
        wind.z = 0;
        wind.y = 0;
        wind.x = 0;
    }
    wind += velocity * 0.05f;
    ScenePoint qa, qb, qc, qd;
    qa.x = wind.x;
    qa.y = wind.y;
    qa.z = wind.z;
    qb.x = wind.x;
    qb.y = wind.y;
    qb.z = wind.z;
    qc.x = qc.y = qc.z = 0;
    qd.x = qd.y = qd.z = 0;
    ScenePoint right;
    Vec3* fwd = &camera->Forward();
    X87Cross(&right.x, &camera->Up().x, &camera->Forward().x);
    float w = streakWidth;
    qa -= (right * w) * 0.5f;
    qb += (right * w) * 0.5f;
    qc += (right * w) * 0.5f;
    qd -= (right * w) * 0.5f;
    float unit = boxSize * 1.5259022e-5f;
    int fall = FloatToInt(dt * velocity.y / unit);
    int offX = FloatToInt(world.m[12] / unit);
    int offY = FloatToInt(world.m[13] / unit);
    int offZ = FloatToInt(world.m[14] / unit);
    int* p = drops;
    EffectVertex* v = dropMesh->vertices;
    int drawn = 0;
    for (int i = 0; i < dropDrawCount; i++) {
        float half = boxSize * 0.5f;
        p[1] -= fall;
        if (p[1] < 0) {
            p[1] &= 0xffff;
            p[0] = (int)((float)(rand() & 0x3fff) * 3.9999390f);
            p[2] = (int)((float)(rand() & 0x3fff) * 3.9999390f);
        }
        ScenePoint rel;
        rel.x = (float)((p[0] - offX) & 0xffff) * unit;
        rel.y = (float)((p[1] - offY) & 0xffff) * unit;
        rel.z = (float)((p[2] - offZ) & 0xffff) * unit;
        rel.x -= half;
        rel.y -= half;
        rel.z -= half;
        if (Dot(rel, *fwd) > threshold) {
            Set(v->position, rel + qa);
            v++;
            Set(v->position, rel + qb);
            v++;
            Set(v->position, rel + qc);
            v++;
            Set(v->position, rel + qd);
            v++;
            drawn++;
        }
        p += 3;
    }
    dropMesh->primitiveCount = drawn * 2;
    dropMesh->vertexCount = drawn * 4;
    device->vf46(world.m, 1);
    device->vf48((const float*)&camera->Right(), 1);
    SetProjection(device, camera->fov, camera->nearPlane, camera->farPlane);
    device->SetRenderState(5, 0);
    device->vf42(4);
    device->vf35(material);
    device->vf64(dropMesh);

    // splashes
    RainSplash* s = splashes;
    EffectVertex* sv = splashMesh->vertices;
    SceneSphere sphere;
    sphere.center.x = camera->position.x;
    sphere.center.y = camera->position.y;
    sphere.center.z = camera->position.z;
    sphere.radius = 20.0f;
    ScenePoint lo, hi;
    lo = camera->position;
    hi = camera->position;
    lo.x -= 20.0f;
    lo.y -= 20.0f;
    lo.z -= 20.0f;
    hi.x += 20.0f;
    hi.y += 20.0f;
    hi.z += 20.0f;
    Tris()->Clear();
    TrackQuery* q = &query;
    q->queryKind = 0xf;
    query.SetSphere(&sphere);
    q->SetBox(lo, hi);
    std::vector<CollTri*>* r = 0;
    int shown = 0;
    bool searched = false;
    bool found = false;
    float eyeDot = Dot(camera->world.translation(), *fwd);
    for (int j = 0; j < splashDrawCount; j++) {
        s->delay -= step;
        if (s->delay < 0) {
            if (!searched) {
                searched = true;
                ((TrackGrid*)b)->CollectNear(Tris(), &sphere);
                r = &query.tris;
                if (r->size() > 0) {
                    found = true;
                }
            }
            if (!found) {
                continue;
            }
            s->delay &= 0xff;
            CollTri* tri = (*r)[rand() % r->size()];
            ScenePoint e, axis;
            e = tri->v1->pos;
            e -= tri->v0->pos;
            Normalize(e);
            X87Cross(&axis.x, &tri->normal.x, &e.x);
            float u = (float)(rand() & 0x3ff) * (1.0f / 1024.0f);
            float f1 = 1.0f - u;
            float f2 = (float)(rand() & 0x3ff) * f1 * (1.0f / 1024.0f);
            float f3 = f1 - f2;
            ScenePoint pos;
            Set(pos, tri->v0->pos * u + tri->v1->pos * f2 + tri->v2->pos * f3);
            pos += tri->normal * 0.02f;
            Set(s->pos, pos);
            Set(s->axisA, axis);
            Set(s->axisB, e);
            Set(s->normal, tri->normal);
        }
        if (Dot(s->pos, *fwd) >= eyeDot) {
            ScenePoint A = s->axisA;
            ScenePoint B = s->axisB;
            float t = (float)s->delay * 0.003921569f;
            float size = t * splashSizeOld + (1.0f - t) * splashSizeNew;
            Scale(A, size);
            Scale(B, size);
            Set(sv[0].position, (s->pos - A) + B);
            Set(sv[1].position, (s->pos + A) + B);
            Set(sv[2].position, (s->pos + A) - B);
            Set(sv[3].position, (s->pos - A) - B);
            Set(sv[0].normal, s->normal);
            Set(sv[1].normal, s->normal);
            Set(sv[2].normal, s->normal);
            Set(sv[3].normal, s->normal);
            BYTE alpha = (BYTE)s->delay;
            ((BYTE*)&sv[0].color)[3] = alpha;
            ((BYTE*)&sv[1].color)[3] = alpha;
            ((BYTE*)&sv[2].color)[3] = alpha;
            ((BYTE*)&sv[3].color)[3] = alpha;
            sv += 4;
            shown++;
        }
        // The original advances s here, so `continue` (no triangle found) keeps the same splash for the next count.
        s++;
    }
    splashMesh->primitiveCount = shown * 2;
    splashMesh->vertexCount = shown * 4;
    device->vf44(1);
    device->vf64(splashMesh);
}

// FUNCTION: RALLYTROPHY 0x474170
// SYMBOL: _$E26
typedef void Generated_474170();

// FUNCTION: RALLYTROPHY 0x474190
// SYMBOL: _$E25
typedef void Generated_474190();
