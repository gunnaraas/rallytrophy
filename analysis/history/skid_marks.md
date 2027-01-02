# Attempt history: src/skid_marks.cpp (formerly src/unk_4741a0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x474600 `void SkidMarks::Expire()`

Was: built 157 vs original 165 bytes: the original keeps a zero in esi (xor esi,esi; cmp active/head against it, 3 stores,
prev = esi) with edi for the pointer temps; the compiler folds the constant. Tried zero locals/chained stores.
2026-12-04: ~30 more variants (int/pointer/unsigned zero locals, double/chained/conditional defs, loop/goto/do-while, forceinline helper with a zero parameter, int-bits lastLength store) all fold to the same 157-byte build; VC6 propagates every provably-zero local into immediates, so zero stays in edx.
2026-12-05 (rung 10): exact with the statement order `count--; head--; cur--; prev--;` (all 24 orders tried). head-- before the pointer steps keeps the decremented head live in eax up to `if (head < 0)`, so the count temp takes edx and the compiler's zero constant is pushed to esi: the "zero register" was never a source variable.
Drops the current segment from the ring when it is no longer than the minimum mark length, then clears the state.

## 0x474a80 `void SkidMarks::Render(RenderDevice* device, Camera* camera)`

Was: 401/401 bytes, 6 differing: depth sum terms load z,y,x where the original loads y,x,z (its induction pointer is the y field); ~20 association/order forms tried.
2026-12-03: `const Vec3& q = quad->position` for the sphere copy fixes the induction pointer (18 -> 13); float locals/double temps/p[-1] pointer/+= chains tried, none fix the term order.
2026-12-04: `depth = a*y + b*x + c*z; depth += view[14];` (separate add) 13 -> 6; the compiler orders the x/z terms itself (all 5 source permutations give y,z,x; ~40 variants).
2026-12-04 (rung 9): exact with the depth terms read through `quad->position.` at each use instead of the `q` reference (the sphere copy keeps `q`); x-through-quad only, s->v[0], double/float accumulators and forceinline ViewDepth helpers gave 6-140.
Evidence: ev_891367692d4806af0183bd305b094926435ef0d1cedc9f3f8ca0eb406ea0a6a6.
Cull each segment and submit its quad with depth accumulated in target y,x,z order.

## 0x4746b0 `void SkidMarks::AddSegment(const Vec3* pos)`

// 955 vs 972 bytes, 607 differing bytes. Keep componentwise scaling: REA target evidence
// ev_67f3ea7db45baa110e290e5d865f5e9d6c3f59005a093d7d924247edaa3d24f2 has no 0x40b0c0 scale-helper call.
// Ring-advance, corner-base CSE, and Cross/Scale argument homes remain different (PE observations).
// Tried 2026-10-30 night: 30+ variants; local width + __forceinline SkCopy(dst, a+side) (copies straight from the call's eax pointer) took 90->58 insns; still differs: ebx kept as zero reg in the original (ours hoists lea ebx,&s->b / xor edx later), inv/side scale fld order, fst/fstp pair order, p->b copy scheduling.
// Tried 2026-10-31 re-pass: 18 more variants (volatile zero reg zz for isNew/linked/v, componentwise delta, scale order permutations, double reciprocal, volatile cur/width, pos copied via Vec3 local, local pointer to s->b, side decl moved into branch); none beat 58 insns differ (several worse, up to 82); mesh volatile/WORD idioms do not apply (no mesh pointers). Still 58 insns, too far for permute.py.
// Tried 2026-11-13: `Vec3 side;` declared before `delta -= s->a` (55 -> 42 insns, 970 -> 966 bytes; side no longer gets the byte EH-state store). No effect: store-order swaps of v[0].v/v[1].v, pragma optimize s/t/g/y/a, `Z = 0` zero-register local (constant folded, worse 52), inv-scale forms, side before delta (62).
// 2026-11-15 r17: 42 -> 29 insns, 966 -> 972 bytes (size now exact): x87-kept double inv/w (double inv = 1.0f/len, ix copy for delta.x, double w, wx copy for side.x) give the original fld/fmul st,st(1) scaling; Cross args via a Vec3* pd local (delta pointer evaluated first). Open: zero register ebx (xor before isNew cmp), lea ebx,&s->b placed at the delta ctor not the b stores, fst/fstp order of v[0]/v[1].v copy; ~40 zero-reg/CSE variants no effect.
// 2026-11-17: 29 -> 24 insns (size 972): u stores as v[1]=v[2], v[0]=v[3]; v[2].v=v[3].v order. No effect: SkCopy/local ref for s->b, v[0]/v[1].v order, pv local, `!= zero` local, delta componentwise. Open: zero reg ebx (xor after b stores, before isNew cmp).
// 2026-11-18: ebx-pointer (&s->b hoisted to first b store) beats the zero reg (3 zero stores). No effect/worse: s->b = *pos (198), cur->b stores (55), delta from cur->b (61) or componentwise (78), b+-side componentwise (136), chained linked=v1=v0=0, linked-first order. v[0].v = v[1].v = p->v[3].v gives the original fst 0x64 / fstp 0x38 order but score stays 49.
// 2026-12-04 rung 6: 42 more variants, all 167 bytes / 24 insns or worse. Opaque zero locals (pos==0, !pos, id!=id, alpha!=alpha, count&0) are folded to immediates like literals, so no zero register; per-scope/per-use Z, memset zeros, linked-first, act local, bool isNew, b-store/alpha-store order, u store order: no effect or worse (up to 986 bytes). Context: predecessor Expire() is compiled (no naked function in this TU), so the naked-predecessor effect does not apply.
// 2026-12-05 (rung 10): 167 -> 49 bytes (size 972, 14 insn lines; both `if (isNew)` arms left). Evidence: 1.00 inlines Expire and has the same mid-function `xor ebx,ebx`, so the zero register is the compiler's constant, placed wherever ebx is free; it only needed ebx not to hold &s->b early. Levers: alpha stores and the b copy go through `cur` (SkCopy(cur->b, *pos) after the alpha stores) with `SkidSeg* s = cur` declared after them (the lea for &s->b then sits at the delta copy, ebx serves as copy temp and zero); `Vec3 delta; Vec3 side; SkCopy(delta, s->b);` gives the x/y loads through esi and z through ebx. No effect/worse: ring-advance orders (2 x 60 sweep, current order best), head local, struct assignment, Vec3(x,y,z) ctor, second pointer local. Open: store scheduling in the two arms; 36 SkCopy orders + 15 per-field orders reach 37-43 with no clean pattern (else arm wants A0, x, A1, Z0, y/z, Z1 emitted; linked arm stores a.y last after fst v[1]/fstp v[0]).
// 2026-12-08 (w3, ~27 compiles): still 28 bytes. No effect/worse: linked-arm orders (x,z,pa,A0,A1,v,y and 5 more), s->a = p->b / *pos struct copies (976 bytes, 586+), alpha-v0-first else order, px/py/pz or Vec3 pp locals for pos (worse), float zero local for v=0.
// 2026-12-08 (e2, ~75 compiles): 28 -> 20 bytes (972). Lever: int-indexed vertex helpers (SkVertA/SkVertV/SkVert, NOTES 77) and the linked arm as SkLink(s, prev) with the natural a.x/a.y/a.z order, then alpha+v per vertex; else arm order A0, x, A1, v0, y, z, v1 through SkVertA/SkVertV. Left: linked arm still stores a.y before the alpha pair (original last); else arm x store after both alpha stores and loads. No effect/worse: float locals for the loaded fields (592), y float temp stored last (48), seg[head] indexed helper (592), hoisting p, per-arm orders with y last (30+).
// 2026-12-08 (q4 rung 7, ~55 compiles): still 20 bytes (972). No effect/worse: linked arm with a.y last (loaded early or late, SkA(s, 1, y) int-indexed, SkB(p, k) indexed source loads, float locals x/y/z/v: 30-41, locals 573+), v1-then-v0 order (SkVertV(1) before (0), matches the original fst/fstp but 21 because a.y stays early), SkCopy(s->a, p->b) / const Vec3& b forms (21), indexed a.x/y/z stores in both arms (20), else-arm orders with helpers (A0 x y z A1 V0 V1 21, 6 more 21-31). Lead: both original arms sink the a.y store (linked: after the v stores; else: y and z after A1, v0, loads before A1), no natural form found.
// 2026-12-05 (math.h f-wrapper sweep): sqrtf: 49 -> 51 bytes; not kept.
// 2026-12-06 (rung 10, CullSphere/inline-member lever): 49 -> 28 bytes (972). The 0xb8..0xcc culling-sphere block is not touched here (0xb8/0xbc are SkidSeg v[3].u/v), so the lever is the store groups: inline members (Vec3::Set, EffectVertex::SetAlpha/Alpha(), SkidSeg::Begin/SetAlphaV in 7 body orders) reached 41 at best, a free SkStart helper 54; the else arm ignores every member/helper form. Per-statement sweeps (210 else orders, 420 linked orders, 44 float-local v copies) found the kept plain order: a.x first, then the alpha pair, then a.y/a.z, with v[0].v = 0 before a.y in the else arm. Left: linked arm fst/fstp issued right after a.x (original after the alpha pair) and a.y stored last; else arm stores alpha1 before the y/z loads, so y loads into eax (original keeps a in al and reuses edx).
// 2026-12-08 (r5 rung 9, ~80 compiles): still 20 bytes (972). 1.00 witness (function starts at 0x46eae0; v100.py's 0x46ec00 is mid-function): the only source change is Expire() inlined in 1.00 (declared inline there); with `inline` on Expire our source gives the 1.00 bytes except the same 12 arm lines (ring advance with esi as zero register reproduced exactly), and both builds have byte-identical arms, so the arm schedule is stable across register contexts. Arm analysis: original y (and z in the else arm) is loaded early into edx and stored late; else order A0 x y z A1 v0 v1 gives the original registers (y edx, z ecx; 21 bytes) but stores y/z before A1/v0; a later A1 frees eax and y takes it. No effect/worse: alpha byte via Rgba struct cast, char*, or a union {DWORD color; struct {BYTE cb,cg,cr,ca;};} member (plain union stores let loads pass the alpha stores but y still loads late), 36-form else sweep (helper/cast/union alpha x helper/plain v x 2 orders: 20-31), y-last linked orders (21-39), float y temp (41, x87), Pod3 struct copies (587+), by-value Vec3/float SkStart helper (not inlined / x87), const Vec3& SkStart helper (50), prev-> direct (564+), int a (20).
// 2026-12-08 (rung 5, tools/reorder.py -r 60 -s 11, ~200 behaviour-preserving orders): search space exhausted, no order beats the source (20).
// 2026-12-09 (iteration 115, rung 1b, ~2 compiles): still 20 bytes (972), 10 insdiff lines. Else arm with `Vec3 pp = *pos` copy between the A0/x and A1 stores to force y/z loads early: 56 lines, worse. Levers (a)-(d) judged not applicable: no member the original re-loads (the diff is store scheduling of A1/v/y only), no call or inline-result store in the arms, no x87 sums involved, no helper budget effect (arms byte-identical across contexts per 12-08 r5).
// 2026-12-13 (iteration 126, rung 3b, ~58 compiles): still 20 bytes (972), 10 insdiff lines; source unchanged. Steered best (scratch/best_steered.cpp, 9->10 bytes, 2 insdiff lines, NOT exact): linked arm as `s->a.x=; int y = *(int*)&p->b.y; s->a.z=; A0; A1; s->v[0].v = s->v[1].v = v; *(int*)&s->a.y = y;` is exact for the linked arm (y loaded early into an int local, stored last, chained v stores); else arm `A0; x; int y (pun); z; A1; v0=0; y; v1=0` leaves only the z store (original stores z after y). Else arm with both y and z as int locals makes the arm exact but newId-1 temp then takes eax not edx (23 bytes, 44 lines, register cascade). No effect/worse: DWORD-pun yy/zz outside order (34), z-only local (20/24), struct YZ copy (12/6), z via pointer (18/24), outer-scope y/z decl, u-computation forms, linked z local, natural chain-only forms (21/8, 30/12).
// 2026-12-13 (iteration 127, rung 3b, ~14 compiles): EXACT (972). Started from the 10-byte steered lead (linked arm exact). Else arm with y and z int locals fixed the arm but shifted every later scratch register by one (newId-1 eax, 23 bytes); an extra `int x` copy for a.x shifts the rotation back (VC6 hands out eax/ecx/edx round-robin per temp), giving MATCH. No effect/worse: volatile v[0].v or a.y store as barrier (k) with z copied after it (10/21/23: the z load moves late too), float x local (23), z-then-y local order (27). Removed the now-unused SkVertV/SkVert helpers.

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    d.x = r.x;
    d.y = r.y;
    d.z = r.z;
// ----
        double ix = inv;
// ----
        p->v[2].position.x = s->v[1].position.x;
        p->v[2].position.y = s->v[1].position.y;
        p->v[2].position.z = s->v[1].position.z;
        p->v[3].position.x = s->v[0].position.x;
        p->v[3].position.y = s->v[0].position.y;
        p->v[3].position.z = s->v[0].position.z;
// ----
        sphere.center.x = q.x;
        sphere.center.y = q.y;
        sphere.center.z = q.z;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }
__forceinline void SkCopy(Vec3& d, const Vec3& r)
__forceinline void SkVertA(SkidSegment* s, int k, BYTE a)
__forceinline void SkLink(SkidSegment* s, SkidSegment* p)
```

2026-12-28 (iteration 364): Render: `s->v->position` and ViewDepth replace the split depth sum; AddSegment 0x4746b0: `side = *fallback` and `side *= width` are exact only together (240 and 223 bytes alone). Still open: the normalisation (`delta *= 1.0f / len`: 307 bytes), the pointer pd (4), the int copies. The replaced lines:

```cpp
static inline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }
        SetZero(seg[i].v[0].position);
        SetZero(seg[i].v[0].normal);
        SetZero(seg[i].v[1].position);
        SetZero(seg[i].v[1].normal);
        SetZero(seg[i].v[2].position);
        SetZero(seg[i].v[2].normal);
        SetZero(seg[i].v[3].position);
        SetZero(seg[i].v[3].normal);
inline void SkCopy(Vec3& d, const Vec3& r)
{
    d = r;
}
        moved = t.x * t.x + t.y * t.y + t.z * t.z > 0.25f;
    SkCopy(cur->end, *pos);
    SkCopy(delta, s->end);
        side.x = fallback->x;
        side.y = fallback->y;
        side.z = fallback->z;
    // fakematch: 2026-12-25 (iteration 361, untagged until now): width twice, as two doubles; `side *= width` gives 223 differing bytes.
    double w = width;
    double wx = w;
    side.x *= wx;
    side.y *= w;
    side.z *= w;
    SkCopy(s->v[0].position, s->start + side);
    SkCopy(s->v[1].position, s->start - side);
    SkCopy(s->v[2].position, s->end - side);
    SkCopy(s->v[3].position, s->end + side);
// Cull each segment and submit its quad with depth accumulated in target y,x,z order.
// The depth terms read `quad->position.` at each use instead of the `q` reference (the sphere copy keeps `q`).
        SceneVertex* quad = s->v;
        // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference is read once; `sphere.center = quad->position` gives 6 differing bytes.
        const Vec3& q = quad->position;
        sphere.center = q;
            float depth = view[6] * quad->position.y + view[2] * quad->position.x + view[10] * quad->position.z;
            depth += view[14];
            device->DrawQuad(quad, texture, depth);
```

2026-12-29, tagged int copies tried as whole-vector copies: `s->start = p->end` 12 bytes, the second one (`s->start = *pos`) 11, both together 23. Closer than by float component (55).

2026-12-29, the whole function in plain form (AddSegment): 975 bytes instead of 972; SkLink's int copy decides the size. One group at a time: the else arm with whole-vector copies 7 bytes,
`&delta` without the pointer 4, SkLink with `s->start = p->end` 12. Kept: `delta.x *= (float)inv` without the local ix. The sum in steps is tagged now.

## Notes moved from the source (2027-01-01)

### SkidMarks::SkidMarks, 0x4741a0

This constructor has to be the first function emitted in the translation unit: the target clones the full epilogue
at each `return` of the inlined string assign, and VC6 only does that for the first emitted function (with any
function compiled before it the three returns merge into one shared epilogue, jmp 0x474406). SetQuality (0x474590)
therefore sits after it in this file.

### SkidMarks::AddSegment, 0x4746b0

Matches through int copies of the a.y (and a.z) fields: VC6 loads them early and stores them late, as the
original does; the scratch registers of later temps follow the count of such locals (x, y, z in the else arm).

### SkidMarks::Render, 0x474a80

The bit is set as `|= 1` over the constructor's 0 (the spelling of the exact CarLight::CarLight 0x46e8e0,
src/car_light.cpp, `boundsA.flags |= 1` after the SceneBounds constructor): `= 1` re-associates
the depth sum below to (z + y) + x (13 bytes).

## 2027-01-01: fakematch tags looked at again

0x4746b0: 7040 forms searched from the plain text, none exact. With `s->start = p->end;` in SkLink 12 bytes differ in the best order of the statements; with
`s->start = *pos;` in the other arm 10 (between the alpha store and the v store). Vec3::Set and a Vec3 temporary are worse. delta.Length() is 3 bytes too short.

## 2027-01-01: AddSegment 0x4746b0, a lead

With both starts of a mark as whole copies (`s->start = p->end`, `s->start = *pos`) everything behind them is exact in plain words: `float len = delta.Length();`,
`delta *= 1.0f / len;`, X87Cross(&side.x, &axis->x, &delta.x). Only the order of the stores in the two starts is then wrong (link 9 bytes, new 6 at best, of 52,000
orders and helper functions). With the integer copies of the two starts the same lines make the function 3 bytes shorter, so the five tags hang together.

## 2027-01-01: AddSegment 0x4746b0, the pointer `pd` gone

The cross product through X87Cross(&side.x, &axis->x, &delta.x), the shared function of x87_cross.h, needs no pointer local; the squared length is two
statements instead of three. Before: `Vec3* pd = &delta; CrossInto(*axis, *pd, side);` and
`float q = delta.y * delta.y; q = delta.x * delta.x + q; q = delta.z * delta.z + q;`.

What is left hangs on two things. A store through a reference or pointer parameter of an inline function is ordered against every other store of the region, a
store to a member written in the function itself is not. With the alpha stores through such a function and whole-vector copies only the store of start.y (link), or of
start.y and start.z (new), sits at another place (22 bytes in both arms together). And the integer copies of the two starts are four named values more than the
whole-vector copies: that turns the order of the three squares in delta.Length(). About 42,000 forms, none exact with Length() and the integer copies.
`double inv` stays: without the cast 4 bytes, with `delta *= 1.0f / len` the function is 4 bytes shorter.

## 0x4746b0 `SkidMarks::AddSegment`: compared with the 1.00 build

2027-01-02: 1.00 has another Expire. The instructions of the four tagged places are in 1.00; those of the plain forms (vector copies, Length(), `delta *= 1.0f / len`) are not.

## 2027-01-02 (AddSegment 0x4746b0, nothing replaced)

With both starts copied as whole vectors `delta.Length()` and `delta *= 1.0f / len` are exact behind them. So all four tags come down to the
order of the stores in the two branches. The original stores x, z, alpha 0, alpha 1, v of 1, v of 0, y for a continued mark and alpha 0, x, alpha 1, v of 0, y, z, v of 1 for a new one.
All orders of the seven stores by component (10,080 forms for each branch), and 5,616 for each branch with whole copies, Vec3::Set or an inline function for the start and plain,
chained or inline stores for alpha and v: none exact. Best: 12 bytes (new mark), 28 bytes (continued mark).

## SkidMarks::AddSegment 0x4746b0, 2027-01-02: all four tags gone

The new quad is filled through the member `cur` (`cur->start = prev->end; cur->v[0].alpha = prev->v[3].alpha; ...`), and `SkidSegment* s = cur;` comes after that block.
This replaces the int copies of SkLink and of the else arm, the helpers SkVertA and SkLink, the squared length in two steps (now `delta.Length()`) and the
double `inv` (now `delta *= 1.0f / len`). Same bytes; the distance to 1.00 is 64 lines before and after.

Why (the first half read from traces of c2, the second inferred from the results): a store through a local pointer used for a plain member path has no order against the other stores to the quad, so VC6 sinks the y of a copied vector. Through a
pointer that is read again from the object, or through a reference that survives inlining, the stores keep an order where their offsets overlap.
With `s->` in the block and whole-vector copies the function is 969 bytes instead of 972.
Of 2,160 forms with the block written through `cur`, 60 are exact, all with `cur->v[0].v = cur->v[1].v = prev->v[3].v`. With the two v stored in two statements the best
has 6 differing bytes, in the operand order of Length(). The copies can go through `prev->` (36 of the 60) or a local `p`; the order of `delta` and `side` is free.
