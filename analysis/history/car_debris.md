# Attempt history: src/car_debris.cpp (formerly src/unk_47b4c0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x47c1a0 `void CarEmitterC::SpawnOne(float cost, float scale, float age)`

Was: NONMATCHING (500/500 bytes, 42 differing).
2026-12-03: Set(p->velocity, dir * ...) (inline copy, not operator=) + AddTo for the += chains + store order head/age/lifetime/x/y/z -> 500 bytes, 42 differing (was 502). 120 permutations + 400 random store orders tried; left: head store delayed until after origin.y load, push/lea order of the third operator* call.
Same operations and constants as the original, but the scheduling differs: store order of the particle
initialisation, register choice around the Vec3 temporaries and the first x87 operand order of the += chains.
2026-12-04 (rung 10): exact. Lifetime store before Set(p->position, origin) fixed the init store order (42 -> 26);
the third operator* call's push sat 4 slots late: one more removed copy per component in the first sideways add
(AddToViaLocals) moves it one slot each (26 -> 11 -> 0); second add is plain Vec3::operator+=. ~230 variants.
Emits one particle: a random direction in a cone around dir, widened sideways along axisA/axisB.

## 0x47b730 `void CarEmitterC::Render(RenderDevice* device, Camera* camera)`

// 2113 vs 2113 bytes, same structure, but stack slots/registers differ (frame 0x208 vs 0x204; the original keeps
// the camera in esi, device in edi, the view matrix only in memory) and several commutative fadd/fmul operand orders are flipped.
// Tried 2026-10-30 night: dropped the alias local for GetViewMatrix (224->170 insns), ~20 variants (camera/device locals, nearZ/farZ hoists, scale=DAT_004e1348, depth term order); still differs: original keeps device in edi/camera in esi before the virtual calls, scale lives on the FPU stack into 0.03f/scale (fld 1.0 / fdiv st,st(1)) and k in the dead camera param slot [ebp+0xc].
// Tried 2026-11-01 re-pass: 0.03125f is the global DAT_004e225c (fld K; fadd v, 170->166 insns, applied); ~25 more variants (volatile or address-taken view/viewB, camera/device locals, nearZ/farZ hoists, double k) did not move edi=device/esi=camera or the memory-resident view pointers; the register allocation follows use counts and no source form changed it.
// Tried 2026-11-13: ScenePoint (not Vec3) for all point locals/temps so the five out-of-line operator* calls are the original's (??DScenePoint), ScenePoint::operator+= added; scale = DAT_004e1348 in the else arm (218 -> 173 insns differ, size 2115 vs 2113). Still differs: device/camera registers (edi/esi at the top), k in the dead camera slot [ebp+0xc], scale kept on the FPU stack (fld/fst), lens copy load schedule, depth term order.
// Tried 2026-11-15 (round 16): removed the stale `Camera* volatile cvol`, else-arm `scale = 1.0f` (immediate store like the original, was DAT_004e1348), `view[2] * pos->x` for the last depth term, farZ read before nearZ (173 -> 161 insns, 2107 vs 2113). Reading `camera->hasLens` into a local before the GetViewMatrix call puts camera in esi and device in edi like the original (rest of the frame then nearly matches, 167 insns by raw offsets) but is an extra early read; not kept. No form found for scale on the FPU stack (fld/fst, fdiv st,st(1)); ternary scale, k=0.03f*(1/scale), decl-order moves, struct/array view pointers did nothing.
// 2026-12-08 (rung 2, Sonnet): the lens block moved into the inline LensView() helper and `k = 0.03f / (hasLens ? (scale = LensView(..)) : (cam = *view, scale = 1.0f))` as one expression: 2106 -> 2113 bytes (size now exact), insdiff --norm 150 -> 74; the lens scale stays on the x87 stack across both arms (fld/fst, fdiv st,st(1), fstp st(0)) with a single scale local. Tried without effect: ternary/if forms of scale alone, k inside the arms, double scale/k, k/scale declared earlier, pos local moved/const, u/v store orders, lens copy store orders (m15/pos first/last), depth term operand orders. Left: top store schedule (v[0] edx copy late), lens copy load rotation, depth fld/fmul operand order, pos spill.
// 2026-12-09 (iteration 117, rung 2b, ~75 compiles): kept only the u/v sum lines after the normal zero stores (2106 bytes, 1585 -> 1438 differing, insdiff --norm 66 -> 62; the original sinks the v[0].v copy store to just before GetViewMatrix). Not kept (steering): `k = 0.03f / (hasLens ? (scale = LensView(..)) : (cam = *view, scale = 1.0f))` with the sums after the normals reaches 2113 bytes, 143 differing, 16 norm lines (leftovers: lens copy load rotation, pos spill one slot early, depth fld/fmul order of the x term). Without assignments inside the ?: arms (helpers returning scale, scale as initializer, IdentityView helper, double scale/k, 0.03f*(1/scale), (float)(0.03/scale), default-then-override, DAT_004e1348 in else) the scale does not stay on the x87 stack; a nested inline (ViewScale calling LensView) spends the inline budget and LensView goes out of line (1774 bytes). Lens copy via memcpy/loop/ptr/reversed pos order, pos local moved into the block or declared outside the loop, depth term spellings: no effect.
// 2026-12-09 (iteration 121, rung 3b, ~45 compiles): on the iteration-117 ternary/LensView variant (2113 bytes) the pos spill is fixed by dropping the loop-top `pos` local: depth reads p->position.*, X87Xform args use &p->position, and `const Vec3* pos = &p->position;` is declared inside the `if (depth in range)` block for the pt/pc copies (143 -> 100 differing bytes, 16 -> 14 norm lines; the lea edi CSE temp is then spilled to the pos slot in the block like the original). Without the ternary the same pos change does nothing (70 lines, 2106 bytes); pos in the block alone or with every other use via pos changes the register ranking (view takes edi, 2118-2120 bytes). Left: lens copy load rotation (first load ecx=[+0x148] vs eax=[+0x144]; every m[] store permutation gives the same schedule) and the x depth term `fld [edi]; fmul view[2]` operand order (x*v2, v2*x, +=, accumulated, double, single-expression, local pointer, non-const view, pos declared before view: all identical). Best variant saved as scratch/best_m_2113_100bytes_14lines.cpp (steering, not kept).
// 2026-12-13 (iteration 125, rung 3, ~50 compiles): rebuilt the 117/121 steered variant (2113 bytes, 100 differing, 14 norm lines) and found that reading the lens matrix through an alias, `const float* L = lens.m;` (or `const float (&L)[16]`) for the t0/t1/t2 translation sums, flips both lens fmul operand orders AND the x depth term order AND the e/f/pc frame slot order: 2113 bytes, 96 differing, 10 norm lines; only the lens copy load rotation is left (ours loads m1,m0,m2 first and interleaves the rest; the original copies in strict source order with a three-register rotation, pos loads bunched after m15). Lens copy forms that did not change it: const float*/reference sources, M pointer destination, Camera reference, int-typed copies, memcpy, volatile source/destination, lens hoisted out of the helper, pos/m15 orders, struct-ref bases. Declaration-order permutations of e/f/pc/q, view as array reference, pp reference in the depth block: no effect. Variant saved as scratch/best_2113_96bytes_10lines.cpp (steering, not kept).
// 2026-12-05 (asm->inline-helper sweep): the three TRANSFORM44 blocks and the CROSS_ASM block as X87Xform/X87Cross calls with direct arguments (no in/out/mat/fwd/pra/prb locals): 1649 -> 1643 bytes, insdiff --norm 199 -> 167 (2107 vs 2113 unchanged); the same calls on the old locals are byte-identical to the macros; TRANSFORM44 dropped.
// 2026-12-06 (rung 10, Sonnet): 2107/1643 -> 2113/290 bytes (same size, insdiff --norm 165 -> 68). Levers: `Vec3* right = &camera->right; Vec3* up = &camera->up;`
// declared at the top (as ExhaustSmoke::Render does) puts camera in esi and device in edi like the original; the lens scale stored through a
// chained `scaleK = scale = ...` (both arms) keeps it on the x87 stack (fst, fdiv st,st(1), fstp st(0): the missing 6 bytes) while k = 0.03f / scaleK;
// 2026-12-06 merge review: the `scaleK = scale = ...` duplicate (2113 bytes, 68 norm lines) was NOT kept: a second copy of scale exists only to steer the x87 stack. Without it the rest of the pass is 2106 bytes, 150 norm lines (from 165), and the three swapped reloc targets are fixed. Lead: a source shape where the lens scale stays on the x87 stack across both arms for 0.03f / scale.
// atlas sums read DAT_00561d78 first (reloccheck had 3 swapped-target findings, now 0); all three depth terms read through p->position (not pos->x); e = t2 + t1; the lens translation rows summed x, z, y; nearBits read before farBits.
// Left: store schedule of the u/v chain (edx copy sits too early), lens copy load order, rows 2/3 of the lens translation load m12 first
// (original m4 first; VC6 canonicalises), pos spill one slot early, e/pc/f frame slot order, ra/rb lea order.
// Merge review 2026-12-08: the ternary form above was NOT merged (assignments inside ?: with a comma operator and a raw view cast; plain if/else with the same LensView helper stays at 150 lines, so the gain is steering for a partial match). Lead: the original keeps the lens scale on the x87 stack across the hasLens join (fld/fst, fdiv st,st(1), fstp st(0)); find a natural form that does that.
// 2026-12-13 (iteration 127, rung 3b, ~150 compiles): EXACT from the iteration-125 lead (2113 bytes, 96 differing). The lens copy rotation was the EH state: the original builds the lens with a constructor (LensMat(camera) copies rot rows + w, state 2 is stored after it) and sets the position afterwards (SetPos); that alone matches the copy schedule (96 -> 30). `ScenePoint pc, q; pc = *pos;` (operator= from a ScenePoint view of p->position) fixes the pc/f slot swap and the pc.z store after state 9 (-> 12; a copy-ctor fixes the slots but not the store). Lever (k) volatile stores pinned the first triple only and moved the state store (not kept). Steering left (fakematch): LensView + ?: scale, the `L` alias, split `t = L[4]; t *= L[12]` products for the m4/m8 x terms, and accumulated v[2]/v[3].x sums (e.x/f.x loaded first). Every remaining x-term order (lens rows, depth x, v[2]/v[3].x) was one coupled tie-break: mixed L/R/direct spellings also reach 4 bytes; plain if/else still loses the x87 scale (1362).

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

The two old lines of `float k` in `#if 0` blocks (the live line keeps its tag):

```
// fakematch: scale assigned inside ?: arms
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
static __forceinline void AddTo(
// ----
static __forceinline void AddToViaLocals(
// ----
    float az = a.z;
    z += az;
// ----
        ownBounds.min.x = p->position.x;
        ownBounds.min.y = p->position.y;
        ownBounds.min.z = p->position.z;
        ownBounds.max.x = p->position.x;
        ownBounds.max.y = p->position.y;
        ownBounds.max.z = p->position.z;
// ----
    u.x = u.x * inv;
    u.y = u.y * inv;
    u.z = u.z * inv;
// ----
(*(const Vec3*)&p->velocity) * scale
// ----
(*(const Vec3*)right) * nx
// ----
(*(const Vec3*)up) * ny
```

## 2026-12-28 (iteration 364): spellings replaced

`CarSparks::Update` 0x47b560: AddTo is gone. FloatBelow(age, lifetime), `position += velocity * dt`, SceneBounds::Extend (three users) and `velocity.y += g` are exact together.

`CarSparks::Render` 0x47b730: the helper PreviousCameraView, both `__forceinline` and the assignment inside `?:` are gone. The previous camera is written out in the
function as if / else, and the loop reads the position through `const Vec3& pos` (the last 4 bytes, one operand order of the depth sum). One tag is left: the divisor is a
second local beside `scale` (2106 bytes without). Not exact: one helper with two returns (2088), k computed in both arms (2114).

`CarSparks::SpawnOne` 0x47c1a0, still tagged: AddToViaLocals. With `+=` 28 bytes / 14 lines in every order of the factors, with a random-number helper 498 bytes.

2026-12-28 (iteration 365): `CarSparks::Render` 0x47b730: the second local is set in one chained assignment per arm. `k` itself as that local (`k = 0.03f / k`) is exact too.
`CarSparks::SpawnOne` 0x47c1a0: a sum of two terms or of all in one expression 538 to 552 bytes, `+=` through a reference or with a named factor 28 differing bytes.

## 2026-12-28 (audit of the replaced tags)

0x47bf80: `union { float* pointer; int integer; } scratch`, the pointer `pa` and their casts replaced by `int ay` and `X87Cross(&u.x, &axis.x, &d->x)`, `X87Cross(&axis.x, &u.x, &d->x)`; exact. 0x47b730: depth tagged.

2026-12-29, CarSparks::Render: without the second copy of the frame time 2106 bytes instead of 2113 in six earlier spellings too. Depth through `p->position` with `pos` declared after it: 4 bytes.

## Notes moved from the source (2027-01-01)

### kInv32767, used by CarSparks::SpawnOne 0x47c1a0

In the original this is the constant of stage_sounds.cpp (0x4e13ec), not one of this file: rand() / (float)RAND_MAX (only a division is not folded with
the factor behind it). In that form SpawnOne has the original's 500 bytes, but 20 of them differ (the schedule of the first sideways add), so the named
constant stays: 4 bytes too many in .rdata.

### CarSparks::Render, 0x47b730

Why it matches: the lens is constructor-built (EH state after the copy), and the loop reads the position through one reference.

### AddToViaLocals, used by CarSparks::SpawnOne 0x47c1a0

fakematch: the first sideways term is added through local copies of each component; the extra
scheduled-then-removed copies place the next call's argument push where the original has it.
Only that push is left: `a.x = a.x + b.x` per component gives the original's operand orders (`+=` does not), but 10 lines differ then.

### CarSparks::SpawnOne, 0x47c1a0

Lifetime store before p->position = origin; the first sideways add goes through AddToViaLocals, the second
is plain Vec3::operator+=.

## 2027-01-01: one fakematch tag removed

`CarSparks::Render` 0x47b730: the reference `pos` is gone; the depth is one sum of `p->position`. It is exact because the translation of `cam` is written with
Vec3::Dot; with DotZYX() the same sum gives 4 differing bytes and ViewDepth() 8. The old lines:

```cpp
        cam.m[12] = -DotZYX(lens.Row(0), lens.Row(3));
        cam.m[13] = -DotZYX(lens.Row(1), lens.Row(3));
        cam.m[14] = -DotZYX(lens.Row(2), lens.Row(3));
        const Vec3& pos = p->position;
        float depth = pos.z * view[10];
        depth += pos.y * view[6];
        depth += pos.x * view[2];
        depth += view[14];
            pt = pos;
            pc = pos;
```

The second copy of the frame time stays: 5760 searched forms and 124 written ones without it have no plainer exact one. One other exact text sets
`k = scale = camera->frameTime` in both arms and divides afterwards (`k = 0.03f / k`).

`CarSparks::SpawnOne` 0x47c1a0: AddToViaLocals stays. 5800 searched forms and about 1590 written ones (order of the factors, named sines and cosines, one
or several statements) have no exact one. The closest keeps `double cA = cos(azimuth)`: 16 differing bytes.

CarSparks::Update 0x47b560, 2027-01-01: of the five particle classes only this one needs FloatBelow(); TyreSmoke, ExhaustSmoke, WheelSpray and
CarParticles compare `*(int*)&p->age < *(int*)&p->lifetime`. Written so here, 4 bytes differ; 18,720 forms of tools/search.py, none exact (1 byte
at best).

## 2027-01-01: CarSparks::Update 0x47b560, tag retired

The ages are compared as integers in place, as in the other particle classes, and an empty list resets the bounds with Vec3::Clear(). With the
six components set to 0 one by one the written-out comparison differs in 4 bytes: the number of inline expansions in the function decides the
operand order. `FloatBits(p->age) < FloatBits(p->lifetime)` with the components set one by one is exact too. FloatBelow of include/float_bits.h
has no user left, and car_debris.cpp does not include that header any more.

## 2027-01-01: CarSparks::Render 0x47b730, evidence for the tag on `frames`

Both arms of the branch leave the frame time in two places, on the x87 stack (divided into 0.03 right behind the join, 0x318) and in the slot
[ebp-0x90] that the loop reads. VC6 gives one variable one place, so there are two variables. 2457 forms with one variable (k set behind the join or in the arms,
`?:`, an initialiser, a double) were compiled: none exact, the nearest two bytes shorter.

## 2027-01-02: CarSparks::Render 0x47b730 with SceneTransform::operator=

4 bytes differed; exact with `cam.m[12] = -DotZYX(lens.Row(0), lens.Row(3));` and the two rows after it, the wording of trace_ray.cpp and parallel_shadow.cpp. The tag on `frames` stays.
