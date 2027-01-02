# Attempt history: src/view_manager.cpp (formerly src/unk_4563e0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x456820 `void ViewManager::FUN_00456820(float dt)`

Was: NONMATCHING. Same size (442), 4 differing bytes: in the smoothLook update the original schedules `push ebp` (the &smoothEye argument of the
following `*pos + smoothEye`) before the fadd of y, we after it. Tried struct-copy vs G1_Set for eye/look, pos local vs body->position.
Today: tools/permute.py 30 rounds found nothing under 4 bytes; temp Vec3/reference temps, operand-swapped adds, const pos, alias refs, interleaved update/set order (g0-g7, h0-h5) all >= 4.
2026-12-03b: ~17 more forms (Ease/Place forceinline helpers, pos as body->position/ref/pointer-walk, e/l declared in swapped order, const-ref smooth*, 1.12 levers) all >= 4 bytes; still only the `push ebp` slot.
2026-12-04 (rung 5): ~150 hand forms (update as +=/component-wise/ref/temp x set as G1_Set/assign/temp/component, k as local/double, operand-swapped sets, interleaved order) all >= 4 bytes (best is the current source); permute.py 15+ rounds also stayed at 4.
2026-12-04 (rung 6): ~70 more compiles, all >= 4 bytes: Vec3::operator+= as void/forceinline/x=x+o.x/array/by-value/out-of-line, free AddTo/Ease/Set helpers (inline and forceinline, ref/pointer/3-arg), member refs/pointers as locals, temps for *pos+smoothEye, swapped statement order, function moved before 456780/4566e0/after 4569e0 (predecessor), early-return form, pow temp forms. Only the `push ebp` slot ever differs; header operator lever and predecessor are dead.
2026-12-04 (rung 9): 1.00 (0x450930, v100.py also pulls in the tail of 456780) has the same `push ebp` slot with
members 4 lower, so this is a pure source-shape tie; EH map matches. A 40-line standalone repro gives the same 4 bytes;
~1400 repro compiles (3888-way knob grid: +=/G1_Set/pos/get/decl/dt/cond forms, views, arrays, operator=, refs,
friend +=, context symbols, RTM compiler) never gave the original slot with identical bytes elsewhere. Only loads
from a named stack temp (not via eax) move it.
2026-12-04 (rung 10): exact. The slot is not a tie: VC6's /G6 scheduler places `push ebp` at a time that depends on
how many instructions the block held before it (each extra instruction anywhere earlier in the block moves the push
one slot up; an extra Get argument or a dummy store both give the original slot). The original block was one
instruction longer at scheduling time: `dt = (float)pow(stiffness, dt); dt = 1.0f - dt;` (two statements) presumably leaves a
store/reload of dt that is removed after scheduling (inferred, not observed). Flags, Vec3 operator shapes and no-code statements do not move it.
original: FUN_00456820
Cheap per-frame follow: eases the smoothed eye/look offsets towards the preset's offsets (relative to the car) by
1 - stiffness^dt, then places the camera at the car position plus the smoothed offsets.

## 0x4578c0 `void ViewManager::FUN_004578c0(float* eye, float* look)`

forward/right are two float[3] locals (0x28 frame), presets[v->view] is indexed directly, and fwd[2] is read through
volatile for the fld/fld st(0) squares. What made it exact (2026-11-11): each G3_TRANSFORM sits in its own inner
block with its own trans/matrix/point locals (slots follow declaration order within the block); statement orders
found by permute.py (eye assigned before the second block, fwd[2] before fwd[0], right[2] before right[0]); and the
first product of look[2] in a named temporary, which makes it the first term loaded.

## 0x458150 `void ViewManager::FUN_00458150()`

// itself (presets[6] = 0x508d68: lookAt, position), so the function writes through `CameraPreset& p`; the look-at x add
// through a named `float a` keeps x on the x87 stack (fld [eax]; fld a; fadd st,st(1); late fstp st(0)). Copy order from
// a 720-order sweep. Left: the fstp st(0) and the position[1] store sit one slot off. No effect: x locals, Vec3 copies,
// Set3f/SetV by-value setters, Vec3 operator+=, offset as float[3], pointer/reference/index spellings, 1800 orders with
// the add among the copies, split/two-step adds.
// 2026-12-06 (rung 10, fresh eyes): still 100/9. Orig order: lookAt1=y, pos0=x, lookAt0=x+a, lookAt2=z (via eax), fstp st(0), pos1=y, fld lookAt1, pos2=z; ours pops before the lookAt2 store and stores pos1 after the fadd. No effect: chained z stores (13/22), commuted adds, z/y float locals (96 bytes), z-first adds (20), pos1 after lookAt2 (103/7).
// 2026-12-06 exhaustive order sweeps (try_variants): all 720 orders of the six copy stores (best at size: the current L0 P0 L1 P2 P1 L2, 9 bytes; L0 P0 L1 L2 P2 P1 gives 5 bytes at 103), then 144 tails (6 add orders x {no local, `a` for x, `x = x + c` form, a/b/c locals} over the 6 best orders): nothing below 9 at 100 bytes, and only the x-offset local (as now) keeps the size. The pos1 store / fstp st(0) placement is not a statement-order effect.
// 2026-12-08 (rung 1, ~20 compiles): interleaved add orders from the original listing (L1 P0 L0 A0 L2 P1 A1 P2 A2 and 7 more: 90-99 bytes, 18-25 differing), a/b/c offset locals, x local, y local, forceinline AddOffset/AddXOffset helpers: all 100/9 or worse; the pop and the position[1] store stay two slots early/late.
// 2026-12-08 (rung 2, ~135 compiles): int-indexed inline helpers (Cp(float*, int k, v) / Ad) per NOTES 77/78 on the adds, on every subset of the six copies (2 orders x 63 masks), and a k-loop for the copies: adds through Ad change nothing (100/9); indexed copies cost 3-5 bytes and 7+ insn diffs (best near miss: 5 differing at 103 bytes, store order L0 P0 L1 L2 P2 P1 with only lookAt[0] through Cp); the pop/position[1] slots do not move.
// 2026-12-08 (rung 7, ~10 compiles): types re-derived (presets[6] CameraPreset float[3] members, offset globals are plain floats at 0x508c98/9c/a0, viewport = Vec3 at car+0x100c): viewport as const float*/Vec3&/Vec3*, float* l = p.lookAt alias, offset read through const float* o, `a` hoisted first, `x = lookAt[0]+c` commuted, x local: all 100/9 or worse (96-97 bytes, 10-14 differing). No type change moves the pop or the position[1] store.
// 2026-12-08 (rung 7, struct): the three offset globals are now one POD `CameraOffset DAT_00508c98 {x,y,z}` (header, ctor, loader, this fn converted; no other users). With the adds written `lookAt[i] = lookAt[i] + o.i` through `const CameraOffset& o`: 100 bytes, 9 -> 2 differing (same pop / position[1] slot diff, other bytes now equal). `+=` forms: 9-10 differing; by-value copy 34; 10 store orders re-swept with the struct: none better.
// 2026-12-08 (rung 9, ~95 compiles): 1.00 is "same" at 0x452240; no sibling copies a preset and adds an offset (the two callers in unk_491fb0 only pass car+0x100c; other presets[] uses are G2_TRANSFORM_ADD reads). Store order L0 P0 P1 P2 L1 L2 (24-order re-sweep with the struct adds) gives 0 differing bytes at 100, but reloccheck shows the y/z adds commuted: ours fld [o.y]; fadd [lookAt1], original fld [lookAt1]; fadd [o.y] (4 wrong targets; the previous order had the same swap plus P1/P2, 6). Every spelling that keeps the x87 x copy (late fstp st(0)) loads the offset first: commuted adds, +=, o as ref/ptr/direct x p as ref/ptr/direct, float* / float[3] / Vec3 offset, separate float globals, offset defined/declared before presets, AddOffset inline helpers, x/y add placements. Forms that load lookAt first (direct float/array/Vec3 globals with p as a ref, the helpers) fold the x add into fadd [o.x] (96 bytes, 10 differing).
// 2026-12-08 (rung 10, fresh eyes, ~115 compiles): the operand order follows the offset access, not the source order. A reference/pointer to the offset used 2+ times is loaded first (offset-first everywhere); a single-use ref or direct `DAT_00508c98.y` loses to the look-at (look-at-first, which y/z need) but then x folds (`fadd [o.x]`, 96 bytes) unless the x offset goes through a float local: `const float offsetX = DAT_00508c98.x;` + `lookAt[0] + offsetX` + direct `DAT_00508c98.y/.z` adds gives every add operand in the original order (x kept on the stack, y/z look-at first) at 100 bytes, 9 differing: now only scheduling (our fstp st(0) before the lookAt[2] store and fld lookAt[1] before the position[1] store; orig the reverse). 8 store orders re-tried with it (best 9 at 100, 5 at 103 with L0 P0 L1 L2 P2 P1). No effect on the order: lookAt through other refs/pointers/const refs, do-while/for blocks, helpers, Vec3 +=, chained/position-sourced copies. Next: full reorder.py sweep on the offsetX form.
// 2026-12-13 (iteration 123, rung 3b, ~45 compiles): goal was the relocation targets (bytes already MATCH, 4 swapped targets: y and z adds loaded offset-first). The operand order follows the use count of the offset reference: `o` used for x and z (y through the global) keeps 100 bytes / 0 differing and fixes the y pair (2 swapped targets left, z: ours fld o.z; fadd lookAt[2], orig the reverse). Making z lookAt-first with o still used for x: z through the global/another ref/`o.z+...` forms fold the x add (96 bytes, 10 differing); offsetX local forms keep the right operand order but the pop is one slot early (100/9). No effect: dummy second uses of o, (&o)[0], float& oz, 0*o.x, l[] refs, offsetX/a hoisted before the copies, 4 pointer/ref spellings. Left: z pair only.
// Merge review 2026-12-13: the mixed `const CameraOffset& o` (x/z through o, y direct) is aliasing for steering in a
// non-exact function; NOT merged, source unchanged.
// 2026-12-13 (iteration 124, rung 3b, ~35 compiles): EXACT. The add operand order is a rank of the two operand bases: a 2+-use
// offset reference > p > the direct offset global > the direct presets global. y/z need p vs the direct offset (look-at first);
// x needs the offset first, which a direct offset gets only against the direct presets global, so x reads presets[6] directly.
// No effect / worse: (void)o, `o = 0`, `o.z - o.z` (still fold x), const/non-const o, o declared first, z via +=/commuted/
// float&/float*/direct presets with o.z (o.z always wins), x as `pos->x + DAT.x` (88 bytes), `DAT.x + p.lookAt[0]` (96).

## 0x456b10 (exact 2026-12-22, iteration 307)

```
// Same size (3489), logic-complete, EH state numbers (0, 5, 7, 8, 0xa) and the inline-assembler blocks identical; the
// frame slots (the original orders them by use count: d, p0, c, max, hit, min, e, sphere) and the register choice
// differ, and the view-8 normalisation uses fdivr/fst where the original has fld 1.0 / fdiv st,st(1) / fstp.
// Camera step called once per frame by Car::Update (and by FUN_004566e0 with dt 0): saves the previous pose, then
// builds the view pose (V->pos, V->matrix rows right/up/forward, V->fov, V->nearPlane) from the stage camera zone
// (+0x1e8), or from the preset of camera view +0x1d4 (0-5 chase with ray-cast clearance, 6 rigid look-at, 7/8 mounted).
// Tried 2026-10-30 night: savedPos store order, int-copy temps, volatile barriers, pos/matrix local order/macros, hoisted locals; only z-before-y savedPos helped (422->419); frame slots (matrix/pos spills at -0x20/-0x30, 12-byte local at -0x48) still differ.
// Re-pass 2026-11-01: 11 prologue variants (px/py/pz locals, int-copy temps, volatile dt/savedPos stores, decl order); best 413 vs 419 baseline but size 3496, none matched; ~415 insns differ, far beyond permuter range, root cause is frame-slot/regalloc layout of whole function.
// Pass 2026-11-13: 396 -> 342 insns differ, size 3492 -> 3505 (loop walks cam with cp++, G2_NormLen keeps the view-8 sqrt live (fdiv form), matrix declared after savedPos stores, trace declared before cam, c built member-wise with member-wise sph.center; still open: d/c fp-forwarding order of c.y/c.z adds, trace/cam esi/ebx swap, frame slots of pos/matrix/this).
// Pass 2026-12-06 (rung 10): 3505 -> 3486 bytes (orig 3489), 513 -> 402 differing lines. The inline-asm blocks name the live locals directly (G2_CROSS_OF(row0, row2, up): the original's asm operands are the row/up variables in their own frame slots, not per-block a/b/dst copies, which cost ~20 bytes); view 6 builds row2 from float components (fld/fst, not an int struct copy) then subtracts pos; trans/mtx/point/result declared in the original's slot order; savedPos x,z,y then dt. Still open: dt/matrix/trans frame slots ([ebp+8] reuse), early y load in the prologue, view-8 normalise, look-at crosses (not yet converted to named operands).
// 2026-12-06 merge review: view 6 spells its rows uniformly as &V->matrix[0/4/8] (404 norm lines); the agent's `row0 = matrix` (the local alias) with rows 1-2 via V->matrix gave 402, and all three via the local alias 710.
// 2026-12-08 (iteration 81, ~70 compiles): 406 -> 324 insdiff lines, 2473 -> 2042 differing bytes, size 3493. Prologue and zone-block asm operands now match: `matrix` declared before `V->dt = dt` (keeps the dt slot [ebp+8] free for the first asm operand local `trans`, as in the original), trans/mtx/point/result declared in that order, zoneFov read before the camPos copies, look-at tail rows via the `matrix` local. No effect: renaming matrix/pos, V->pos instead of pos, trace/cam declaration order (trace late gives cam=esi). Open: zoneFov should be fld/fstp (x87) not an int copy; chase block cam=ebx/trace=esi (trace lea after the loop); local.z/y sphere/d x87 order.
// 2026-12-08 (iteration 83, ~85 compiles): insdiff --norm 324 -> 311 lines, 2042 -> 1461 differing bytes, size 3493 -> 3497. Kept: G2_Normalize takes the length first (`float len = sqrt(..); float inv = 1.0f / len;`, 324 -> 313) and `V->trace.sphere = &sph` through V (the original stores it via edi+0x24c, not esi; 313 -> 311, 2041 -> 1461 bytes). No effect or worse: zoneFov through accessor/chained store/double/neg/fabs forms (the original's fld/fstp temp never appears), trace declared late or at 8 other points, trace local removed (338), V->trace.Erase args (311 but +6 bytes), member-wise boxMin/boxMax (378), cam as reference, hit.y via cam, commuted/reordered normalise multiplies in view 6 (original keeps inv in st0 for the first multiply: fst/fmulp; still open), chase cam=ebx/trace=esi register swap still open.
// 2026-12-13 (iteration 133, rung 3b, ~78 compiles): insdiff --norm 269 -> 171 lines, 1461 -> 1221 differing bytes, size 3497 -> 3491 (orig 3489). Kept: look-at builds row2 from float components and subtracts pos like view 6 (rows via V->matrix), its crosses name the live locals (G2_CROSS_OF(row0, row2, up) with up = worldUp, G2_CROSS_OF(row1, row0, row2): 258 -> 213, -6 bytes); G2_NormalizeZXY reads x/y/z into locals (the original loads z, y, x); view 7 asm operands declared trans, mtx, point, result like the other blocks (fixes the int-register rotation of view 7's tail and view 6's head: 213 -> 193); view 8 crosses declare b, a, dst (the original's lea/store order: -> 185); view 6's first branch copies up into its own asm operand `a` (the original stores it inside the branch: -> 171). No effect: c += p0 member-wise or through references (c.y/c.z still p0-first), view 7 struct copy / V->matrix memcpy, nearPlane before the memcpy, matrix local removed (pure CSE, identical), G2_Normalize as inv * p[i] / unnamed reciprocal / double len / NormLen (the original's `fst inv; fmul st,st(1)` x-held form never appears; component locals in G2_Normalize: 232-243), trace declared after the loop with Erase args via V (187-215, +6 bytes: box stores go through lea; member-wise box stores give direct [reg+0x14] but 242-318), cam replaced by V->camPos / fewer cam references (cam stays esi, trace ebx). Leads: `V->nearPlane = G2_kNearRigid` moved before the view 6 row pointers gives 167 lines (view 6 head matches) but +1 byte and 1380 bytes; a one-use `float nearPlane` in view 7 gives 205 at the earlier base. Frame: `this` now ranks below the three asm-operand slot groups (ours -0x10, original -0x1c; mtx/b/point groups shifted by 4), ~45 instructions.
// Merge review 2026-12-13: view 6's `const float* a = up;` (a one-use copy of a pointer local) is steering in a non-exact function and was reverted (185 lines, per the agent); the rest is kept.
// 2026-12-14 (iteration 147, rung 3b, ~42 compiles): no natural gain, source unchanged (3491, 1259 bytes, 341 diff lines). Tried: view 6 nearPlane before the row pointers (335 lines but 3492/1395 bytes), view 6/look-at x (or x,y,z) stored through V->matrix[8..10] (original stores x with a direct [reg+0x40] then leas the row: all 338-439, direct xyz gives 3486 but int copies), nearPlane between the row2 stores (no change), lo/hi forms hi(lo)/swap/assign, trace->sphere, cam tail via V->camPos (identical: CSE'd), G2_NormalizeZXY in view 6, G2_Normalize with double inv / x-first local / inv*p. Steered variant (not kept): `p[0] *= (inv = 1.0f / len);` in G2_Normalize gives the original's x-held fst/fmulp in view 6 (341 -> 330 lines, 1463 bytes).
// 2026-12-14 (iteration 153, rung 3b, ~18 compiles): kept the fov clamp written as a single store (`if (angle > zoneFov) angle = zoneFov; else if (angle < min) angle = min; V->fov = angle;`): 1259 -> 1252 differing bytes, 341 -> 331 insdiff lines, size 3491 unchanged. No effect or worse: float/double zoneFov forms, zoneFov after the camPos copies (3488 but 2343 bytes), local copy as a struct or via a float temp (the original has the dead z/y copies, removing them is worse), trace declared after the loop, lo/hi order and hi(lo), cam indexed by i in the box loop, view 8 n built member-wise, double inv in G2_NormLen. Left: original holds zone->fov in x87 across the camPos copies (fld/fstp temp), cam=ebx/trace=esi swap, x-held inv in the normalises (only the steered `p[0] *= (inv = ..)` form), frame slots.
// 2026-12-14 (iteration 159, rung 3b, ~38 compiles): view 6 writes row2 y/z through the function's `matrix` local (matrix[9], matrix[10]) with the nearPlane store after row2[0]: 3491 -> 3488 bytes (orig 3489), 1252 -> 1215 differing bytes, insdiff lines 183 -> 180 (178/1225 with nearPlane after y). No effect: row2 x/y direct via V->matrix then pointer (CSE-identical), box store order (limit/boxMin/boxMax permutations identical), trace declared after the loop (cam=esi still, 3497), cam tail via V->camPos (identical), 1-4 dead initialised locals (lever s: +1..+2 bytes, worse). Worse: matrix[8] x write (1203 bytes but 205 lines; xyz 3490/1449; xz 3486/1376), same change in the look-at tail (t2 3483/1176/212, int-copy blowup with y too). Left: cam=ebx/trace=esi swap with late trace lea, zoneFov fld/fstp temp, x-held inv in the normalises, row2 x/y direct with z through lea.
// 2026-12-14 merge review: NOT kept: row2[0] through `row2` but y/z through `matrix[9]`/`matrix[10]` spells one row two ways (steering); the nearPlane store move alone measures 3491 / 1252 / 181 (no gain).
// 2026-12-15 (iteration 236): G2_View is retired: the camera step reads its own members (ViewManager / Camera: local = the
// rows at 0x20, position, previousPosition / previous / hasPrevious / frameTime, the zone is a Camera, buffer = the trace); the followed
// Car is read through the G2_Car view (STEP_CAR: Car is not restructured). Was `#define V ((G2_View*)this)`.
// 2026-12-15 (iteration 243, ~12 compiles): 3485 -> 3491 bytes (orig 3489), 2068 -> 865 differing, insdiff --norm 319 -> 238 lines. Kept: `TriCollector* trace = &buffer;` declared at the Erase and the Erase arguments read through it (VC6 folds them to [this+0x224/0x228] as the original, and the late lea gives trace esi / cam ebx: the register swap is gone); the `cam` alias of look dropped (pure CSE, identical bytes). No effect: trace declared at the block top but assigned at the Erase. Left: zoneFov loaded by fld / stored after the look copies, d copy schedule, lo / hi loads hoisted into the radius sqrt (original loads them after), view 6 / look-at row2 x87 forwarding, x-held inv in the normalises, `this` slot rank.
// 2026-12-17 (iteration 255, ~30 compiles): 865 -> 861 differing bytes (3491 / 3489), raw insdiff 298 -> 290 lines. Kept: previousPosition stored x, y, z
// (the original's first hunk: pos.y loaded early, z stored first; the x, z, y order of 2026-10-30 is now one hunk worse); zone->Fov() (the real Camera
// accessor) for G2_PassFloat (identical bytes). The first hunk's [ebx+0x18] / [ebx+0x1c] was this store order, not a member offset (Camera is typed right).
// Frame finding (/FAs, ebp frame: the slot nearest ebp is created first): ours puts `this` alone at -0x10 because view 6's and the look-at's row0
// (copies of the local.m CSE) merge into matrix's web (-0x20, live from the prologue), so no late-only slot is left for the this home; the original
// has a slot {view 6 row0, look-at row2} that the this home joins (-0x1c), look-at row0 with pos (-0x30) and the row2 z temps in matrix's slot (-0x20).
// Probe (not kept, unnatural): view 6 `float* row0 = row1 - 4;` (row0 no longer a copy of the CSE) puts view 6 row0 at the original's -0x1c and gives
// 848 / raw 262, but `this` stays at -0x10; the same in the look-at 897, both 848. No effect or worse: row0 = matrix / local.m + 0 / &local.m[1] - 1 in
// view 6 (CSE'd, 861-863), view 6 rows via &matrix[0/4/8] (1003), look-at row0 = matrix (909), look-at rows declared row2 first (860, slots unchanged),
// view 6 row0 declared after the dot (942), STEP_CAR as a static inline accessor (864), fewer `this` reads (hasPrevious / reset / car->body->size
// probes: this stays at -0x10, so its rank is not count-marginal), zoneFov declared at the zone block top (2778), zone->fov read directly at both
// uses (963: the compare reads the member, the original reads the [ebp+8] home), c += p0 as `c.y = p0.y + c.y` (identical: the fld p0.y; fadd c.y
// order stays), Vec3 c(d.x * 0.5f, ...) (2233), f[3] initialised in its declaration (863) or declared earlier (861).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf 861 -> 863, fabsf 861 -> 863; not kept.
// 2026-12-18 (iteration 270, ~25 compiles): renamed UpdatePose (evidence below). ViewManager is the real class (ctor 0x456490, vtable 0x4e1b74,
// `class ViewManager : public Camera`); the views left in this function were G2_Car / G2_Body (target / target->body): retired, the body reads
// the real Car (target, body, vec20b8; SetCockpitView without the `(Car*)` cast of the view) and CarBody (position, local.m, boundsA.a / b / c / d).
// 861 -> 863 (3491 / 3489): only the chase block's `look += d * t` x term flips its commutative operand order (fld look.x; fadd tmp.x -> fld tmp.x;
// fadd look.x) — a tie keyed on the chase block's body type alone (G2_Body* there 861, any CarBody* / const CarBody* spelling 863), not kept as a view.
// Frame model (this round, /FAs listing + both disassemblies): the 11 EH objects (p0, d, c, sph, lo, hi, hit, e, p, n, rows) are at the original's
// slots; only the top scalar slots differ. The slot groups are laid out by their total counted references (original -0x10 / -0x14 / -0x18 / -0x1c
// / -0x20 groups total 18 / 18 / 18 / 17 / 14; ours 21 / 19 / 18 / 14 / 14), so what is wrong is group MEMBERSHIP: the original's `this` home
// (9 refs) is shared by view 6's row0 and the look-at's row2 (17), and the x87 temps of row2[2] (eye.z, then eye.z - pos.z) go to -0x14 and the
// dead matrix slot -0x20; ours puts view 6's and the look-at's row0 into the matrix CSE web's slot (the self-copy `mov edi,[ebp-0x20]; mov
// [ebp-0x20],edi`), so the x87 temps join the this home (21) and it sorts first, pushing the three asm-operand groups down by 4.
// No effect or worse: the look-at rows renamed (right/upRow/forward, r0..r2, x/y/z, a0..a2, side/up2/fwd, rowX..rowZ: 863, not name-keyed);
// view 6 rows declared row2, row1, row0 or row0 after the nearPlane store (863, identical slots); look-at rows declared at the block top (862 /
// raw 300 vs 294); one row0 / row1 / row2 at function scope assigned in each block (893 / raw 362), initialised there (3516 B); view 6 rows
// before its transform block (3499 B); `ViewManager* v = this;` with every member through v (probe: copy-propagated, this home unchanged, 1067);
// view 6 `float* row0 = matrix;` (861 but the same self-copy into -0x20: a tie flip, not the frame; one row spelled two ways, not kept).
// 2026-12-18 (iteration 270): renamed FUN_00456b10 -> UpdatePose (previous line `void ViewManager::FUN_00456b10(float dt)`: commit d47d37b).
// 2026-12-19 (merge review, iteration 270): the body now reads the real Car / CarBody members in place of the G2_Car / G2_Body /
// STEP_CAR views (34 lines retyped; previous body: commit d47d37b, src/unk_4563e0.cpp).
// Evidence: it is the camera's per-frame pose update. It saves the previous pose (previousPosition, previous, hasPrevious), then writes
// the new pose (position, the local rows, fov, nearPlane) from the stage camera zone or from the preset of `view` (0-5 chase with the
// ray-cast clearance, 6 rigid look-at, 7 / 8 mounted). Car::EndFrame 0x45b390 calls it once per frame with the frame time, and
// PlaceCamera 0x4566e0 calls it with 0 after it resets the smoothing.
// 2026-12-19 (iteration 275, ~12 compiles): no gain, source unchanged (3491 / 3489, 863 differing, raw insdiff 294). Read: the view 6
// and look-at blocks are the only places the slot groups differ (this home -0x10 vs the original's -0x1c: ours puts view 6's / the
// look-at's row0 into the matrix slot -0x20 and the eye.z / eye.z - pos.z x87 temps into the this group; the original has {this, view 6
// row0, look-at row2}, look-at row0 with pos -0x30, the z temps at -0x14 and -0x20). Tried: look-at row0 declared after
// G2_Normalize(row2) (914 / raw 416, frame +4); the `matrix` local removed (this->local.m at the four memcpys: identical, CSE);
// view 6's three cross operands through one reassigned `axis` variable (the original stores one [ebp+8] operand in each branch:
// identical, ours already shares [ebp+8]); `const Vec3& neg = -..` in the third branch (the original passes the operator's eax result:
// UpdatePose unchanged, but the TU's static-initialiser symbols renumber and two exact functions DIFF: rejected); G2_Normalize in the
// exact sibling 0x45bc20's spelling (`p[0] *= (inv = 1.0f / len); p[1] = p[1] * inv; p[2] = p[2] * inv;`: raw 294 -> 291 and the
// view 6 x-held `fst inv; fmulp` of the original, but 863 -> 1067: the chase block's look += d * t fadd ties flip; not kept);
// 1-3 typedefs before the function (identical: not count-keyed). Lead (CityLight::Render, this iteration): two inline expansions
// that read one caller variable through a reference share their CSE temps' slot; check whether the original's z temps / rows come
// from a helper taking the row by reference.
// 2026-12-22 (iteration 290, ~25 compiles): 863 -> 779 differing (3491 / 3489), raw insdiff 294 -> 132 lines. Kept: view 6 and
// the look-at tail build their forward row through one inline G2_UnitDir(row, eye, position) (row = eye - position,
// G2_Normalize): the this home is at the original's [ebp-0x1c] and the three asm-operand groups at -0x10 / -0x14 / -0x18
// (152 lines; the helper in only one block 141 / 151, 3493 B); view 6 declares its rows in build order row2, row0, row1 (152 -> 132;
// any order without row0 first is 132, the look-at's rows in that order 134-136). Identical: Vec3& or float* parameters,
// worldUp declared at the look-at top or after the call, view 8's f before rows. Worse: view 6's nearPlane after the call (178).
// Not kept: G2_Normalize as `float inv; p[0] *= (inv = 1.0f / len); p[1] = p[1] * inv; ...` (132 -> 129 lines, 779 -> 1021 B;
// not the exact sibling 0x45bc20's spelling, which inlines the sqrt: 166, 3493 B). Left: zoneFov fld / fstp, chase d / c
// schedules (c += p0 fadd order), view 8 f[3] at -0x54 (original -0x48, since the helper), view 6 row2 first store through the
// pointer (original direct [ecx+0x40]), the x-held inv in the normalises, the look-at inv slot.
// 2026-12-22 (iteration 291, ~45 compiles): 779 -> 616 differing (3491 -> 3492 / 3489), raw insdiff 132 -> 93 changed lines (--norm 218 ->
// 172). Kept: view 8's f scoped to its cross block (f joins the [ebp-0x48] slot of c / q / worldUp as in the original; was hi's -0x54;
// declared at the view 8 top or as a G2_P3 struct: unchanged); G2_Normalize in the exact sibling 0x45bc20's spelling (x-held inv in
// both expansions; `p[1] = inv * p[1]` and `p[1] *= inv` give the same bytes); view 6 stores nearPlane before the rows and declares
// them row1, row2, row0 (row2 first stores direct [ecx+0x40] / [ecx+0x44] then the lea, as the original: 125 -> 105); the look-at rows
// in the same order (105 -> 101; row1, row0, row2 103; row2, row1, row0 109); view 6's first branch names its own cross operand `a`
// like branches 2 and 3 (the dot's up pointer stays in ecx and the [ebp+8] store moves into the branch: 107 -> 93 in the final state;
// the dot read without an `up` pointer gives [esi+0x38] operands instead). Cost: the chase block's `look += d * t` x fadd tie flips
// (4 lines; two unused locals at the function top flip it back -- a count tie, probe only, nothing kept). Not kept: `&(-body->Forward())[0]`
// as the third branch's operand reproduces the original's `mov [ebp+8],eax` (3489 B) but the temporary dangles after its full
// expression and moves the chase slots (1729 B); `const Vec3& neg` still leas [ebp-0x78] (the +3 bytes left). zoneFov read after
// the look copies (also with a (float) cast) is still an int copy and drops the [ebp+8] reload (3488 / 3489 B, 2120-2561 B). worldUp
// scoped to the look-at cross (identical). Left: zoneFov fld / fstp, the neg lea (+3 B), chase lo / hi / box / hit schedules and
// c += p0 order, the look-at inv / z temp slots (-0x10 / -0x20 swapped) and its row0 home store, view 6 / look-at `inv * y` order.
// 2026-12-22 (iteration 294, ~15 compiles, VC6 x87 operand-order rule of iteration 293): 616 -> 612 differing (3492 / 3489), raw insdiff
// 93 -> 85. Kept: `d -= p0` per field (c += p0 now loads c first, predicted). `inv * y`: an unnamed CSE'd reciprocal `p[i] *= 1.0f / len`
// still loads the forwarding temps first (3500 / 880); component locals in G2_Normalize or G2_UnitDir load inv first but drop the row's
// intermediate stores (3480-3516 B, 1990-2183). Left as before: zoneFov fld / fstp, copy schedules, look-at inv / z slots, neg lea, the
// `look += d * t` x tie. NOTES iteration 294.
// 2026-12-22 (iteration 295, no compile of this function, analysis only): the offset-0 naming rule (NOTES iteration 295) does not reach
// the `look += d * t` x term: both operands are indirect (look through ebx, the operator's result through eax) and look.x / .y / .z are
// all named directly, so the rule gives one order for x, y and z (ours: the result first). The original's x-only flip stays the count
// tie of iterations 270 / 291. No other x-term hunk here (the `inv * y` hunks are y terms).
// 2026-12-22 (iteration 306): 612 -> 154 differing (3492 -> 3489 bytes, the original size), raw insdiff -/+ lines 77 -> 42 (jump targets masked).
// Kept: view 6 / look-at crosses through G2_Cross (the third branch passes `-body->Forward()`: the +3 bytes are gone); d, lo, hi, hit
// declared before they are assigned; the sphere radius from d.Length(). Previous lines: commit b939dcff.
// zoneFov: probe only, `float f = c->fov; return f;` in an inline getter, called after the look copies, gives the original's fld / fstp
// block completely; the plain Fov() is an int copy. Also open: `inv * y` in G2_Normalize loads inv first in the original. Traced on the
// probe build (larger key is loaded first): y / z temps have key 64 * number (1852, 1856 in view 6; 1909, 1913 in the tail), inv has
// 0x10000 + 32 * number (808 / 814), so with these keys inv comes first only if the y / z temps are numbered below 1428 / 1431.
```

## 0x4578c0 `ViewManager::GetPresetPosition`: retired fakematch tag (alias of this) and the volatile reads

Moved from the source on 2026-12-25 (iteration 358).

```
// forward/right are two float[3] locals, presets[v->view] is indexed directly, fwd[2] is read through volatile.
// Each G3_TRANSFORM sits in its own inner block with its own locals; keep the permute-found statement orders
// and the first product of eye[2] in a named temporary.
// History: analysis/history/view_manager.md
void ViewManager::GetPresetPosition(float* look, float* eye)
{
    // 2026-12-15 (iteration 236): was `G3CameraView* v = (G3CameraView*)this;` (the view is ViewManager itself; the car goes through G3CameraCar)
    Car* car;
    // fakematch: 2026-12-15 (iteration 236): a local alias of `this` (the shape the view cast had); with `target` / `view` read
    // through `this` directly one fmul operand order differs (5 bytes; not count-driven: k = 1..6 typedefs before it unchanged).
    ViewManager* v = this;
    car = v->target;
    if (0 == car) {
        look[0] = 0;
        look[1] = 0;
        look[2] = 100.0f;
        eye[0] = 0;
        eye[1] = 0;
        eye[2] = 0;
        return;
    }
    CarBody* body;
    body = car->body;
    if (6 == v->view) {
        {
            const float* trans = &body->position.x;
            const float* matrix = body->local.m;
            const float* point = &CameraTable::presets[6].lookAt.x;
            G3_TRANSFORM(point, matrix, look, trans);
        }
        look = &body->position.x;
        {
            const float* matrix = body->local.m;
            const float* point = &CameraTable::presets[v->view].position.x;
            G3_TRANSFORM(point, matrix, eye, look);
        }
        return;
    }
    float fwd[3];
    float right[3];
    fwd[2] = body->local.m[10];
    float z;
    fwd[0] = body->local.m[8];
    z = *(volatile float*)&fwd[2];
    if (z * z + fwd[0] * fwd[0] <= 0.001f) {
        if (*(unsigned int*)&body->local.m[9] & 0x80000000) {
            fwd[0] = body->local.m[4];
            fwd[2] = body->local.m[6];
        } else {
            fwd[0] = -body->local.m[4];
            fwd[2] = -body->local.m[6];
        }
    }
    float z2;
    z2 = *(volatile float*)&fwd[2];
    float inv;
    inv = 1.0f / (float)sqrt(z2 * z2 + fwd[0] * fwd[0]);
    fwd[0] = fwd[0] * (inv);
    fwd[2] = fwd[2] * (inv);
    right[2] = -fwd[0];
    right[0] = fwd[2];
#define P CameraTable::presets[v->view]
    look[0] = right[0] * P.lookAt.x + fwd[0] * P.lookAt.z + body->position.x;
    look[1] = P.lookAt.y + body->position.y;
    look[2] = right[2] * P.lookAt.x + P.lookAt.z * fwd[2] + body->position.z;
    eye[0] = fwd[0] * P.position.z + right[0] * P.position.x + body->position.x;
    eye[1] = P.position.y + body->position.y;
    float fz = fwd[2] * P.position.z;
    eye[2] = fz + right[2] * P.position.x + body->position.z;
#undef P
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
// ----
    float inv;
    p[0] *= (inv = 1.0f / sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]));
    p[1] = p[1] * inv;
    p[2] = p[2] * inv;
// ----
            sph.center.x = c.x;
            sph.center.y = c.y;
            sph.center.z = c.z;
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    Vec3* pos = &body->position;
    G1_Set(smoothLook, look - *pos);
    G1_Set(smoothEye, eye - *pos);
```

## 2026-12-28 (fakematch tags replaced)

UpdatePose 0x456b10: whole-vector statements for the field copies (eye, position, the box centre, `c = d; c *= 0.5f`, e, rows.Row(1), worldUp and f as Vec3), `n *= 1.0f / n.Length()`
instead of G2_NormLen, `local.Row(0) *= 1.0f / local.Row(0).Length()` in view 6; G2_UnitDir takes the length into a local instead of an assignment inside the product (tag gone).
Several of these are exact only together (single ones 2 bytes off). Left: G2_NormalizeZXY (112 bytes), d and previousPosition by field (6 and 25 bytes),
GetInCarLookAt / SetPoint in the constructor.

## 2026-12-28 (second pass, nothing replaced)

Constructor 0x456490: `g_inCarCameraLookAt = Vec3(...)`, a local copy, Clear() and two fields, operator[]: 105 to 111 lines.

## 2026-12-28 (third pass)

Constructor 0x456490: `buffer.Reserve(0x400); g_inCarCameraLookAt.Set(0.0f, -0.1f, 10.0f);` instead of `buffer.hits.reserve` with the helpers GetInCarLookAt and SetPoint (one tag gone). Cause:
reserve is expanded one inline level down, through TriCollector::Reserve, which Car::Car uses too.
UpdatePose 0x456b10: `previous = local` instead of a memcpy; the unused helpers G2_Normalize and G2_NormLen are gone. G2_NormalizeZXY stays: with MatrixRow::Normalize or
Vec3::Normalize on the row 9 lines differ, all from the one sum (ours x, y, z, the original z, x, y). With `previousPosition = position`, `d -= p0` and Normalize together the order of
d's length and one load in the chase block change too; both are ties of the symbol numbers (right with 4 to 7 more symbols at the head of the function), the row's sum is not
(1 to 31 more symbols, 1 to 15 more shared-expression temporaries: never right).

## 2026-12-28 (audit of the replaced tags)

0x456b10: the block round the first transform and the operand locals of the second cross product are gone, and in the function that fills look and eye `look = &body->position.x` is replaced by the operand itself; exact. The locals of the first cross (2 bytes) and of the transforms of views 6, 7 and 8 (13 bytes too many each) are tagged.

## 2026-12-29

0x456b10: `previousPosition = position;` is exact now (it was by component, tagged with 2 differing bytes). The tag was out of date after other changes in the function.

## Notes moved from the source (2027-01-01)

ViewManager::UpdateFollowCamera 0x456820

Follow step (every 4 ms car step): eases the smoothed eye/look offsets towards the preset's offsets (relative to the car) by
1 - stiffness^dt, then places the camera at the car position plus the smoothed offsets.
Keep `dt = (float)pow(stiffness, dt); dt = 1.0f - dt;` as two statements: it moves the scheduler's `push ebp` slot.

G2_NormalizeZXY

sqrtf as in G2_UnitDir.
fakematch: 2026-12-25 (iteration 361, untagged until now): the order of the sum is for the bytes only; with MatrixRow::Normalize 112 bytes of UpdatePose differ
(9 lines, all from this sum: x, y, z in place of z, x, y).

G2_UnitDir

The unit direction from `to` towards `from` written into a matrix row (row = from - to, normalised). View 6 and the look-at tail
both build their forward row this way (row2 = look - position): as one shared inline function the two expansions give the
frame of the original (the this home at [ebp-0x1c], the three asm-operand slot groups at -0x10 / -0x14 / -0x18).
Each component of the difference is a local that is stored and then used for the length, and the normalisation is written out
here: named locals sort after inv, temps before it (key 0x10000 + 32 * number against 64 * number), which gives the original's
`fld inv; fmul y` and its -0x10 / -0x20 slots. sqrtf as Normalize of the exact Sky::Update: one x87 copy entry more, which
places the load of `position` in view 6.

ViewManager::UpdatePose 0x456b10 (chase)

d subtracts p0 per field, as the exact sibling SweepSphereEdge 0x4b4090 (`e = *b; e.x -= va.x; e.y -= va.y; e.z -= va.z;`).
p0's fields are then named before c's, so in `c += p0` c is the newer leaf and is loaded first (`fld c.y; fadd p0.y`),
as the original. d, lo, hi and hit are declared first and assigned after (fewer differing bytes; probably because
constructor markers are scheduling barriers, not traced).
fakematch: 2026-12-28 (untagged until now): by component; `d -= p0;` gives 6 differing bytes.

ViewManager::UpdatePose 0x456b10 (locals)

fakematch: 2026-12-28 (untagged until now): the four locals, here and in views 7 and 6; the operands written in the call give 3502 bytes instead of 3489
for each of the three, 3483 for all together.

ViewManager::UpdatePose 0x456b10 (cockpit)

f is scoped to the cross that reads it: it then shares the [ebp-0x48] slot with the chase
block's c, view 7's q and the look-at's worldUp as in the original.

ViewManager::UpdatePose 0x456b10 (mounted)

The forward row through G2_UnitDir (shared with the look-at tail). nearPlane is stored before the rows, and the first
branch's cross operand is its own `a` like the other two branches (the original keeps the up-row pointer of the dot
in ecx and stores it into the [ebp+8] operand only inside the branch).

ViewManager::GetPresetPosition 0x4578c0

The point looked at and the camera position of the current preset in world space. View 6 is fixed to the car; the others follow only its
heading. Without a car: from the origin along z.
The forward vector is a Vec3 (the matrix row with its y cleared) normalised by the member operator. The first test needs the
X() / Z() accessors (their results are values of their own, as in the original).

ViewManager::UpdatePose 0x456b10 (2027-01-01)

Three tags retired together; each replacement alone makes the function differ. The names `matrix` (local.m) and `pos` (&position.x) at the top of
the function are gone, and with them the operand locals of the transforms of views 8, 7 and 6 (`trans`, `mtx`, `point`, `result`) and of the
first cross product (`a`, `b`, `dst`); `d -= p0;` replaces the subtraction by component. With the names kept, the
three direct transforms are 3487 bytes (2547 differ), but only four x87 instructions of `d.Length()` in the zone block really differ. That order
turns with the number of locals in the function. Also `Vec3 d; d = look;` (as in the chase block), `rows.Row(i)` in both cross products and
`local.Row(0).Normalize()`. The Vec3 of the zone block, which hid the member `local`, is named `point`.
Still tagged: zoneFov, `c = d; c *= 0.5f;` with `e = hit; e -= p0;`, and G2_NormalizeZXY. Vec3's binary `-` and `*` are functions out of line
(0x414330, 0x40b0c0) and the original calls neither for c and e, so the compound operators are the only ones of the class that fit there.

ViewManager::UpdatePose 0x456b10 (2027-01-01, one more tag retired)

zoneFov is gone: `fov = zone->Fov();`, and the limit of the automatic angle compares and assigns the member `fov` itself. `zone->Fov()` at the three
places is 4 bytes longer. The tag on `c = d; c *= 0.5f;` and `e = hit; e -= p0;` stays, but the original has no call of Vec3's out-of-line
binary operators there. Still tagged: G2_NormalizeZXY.

## 0x456b10 `ViewManager::UpdatePose`: compared with the 1.00 build

2027-01-02: 1.00 normalizes the side row of the look-at camera in the order x, y, z, as MatrixRow::Normalize does; 1.01 in the order z, x, y. In 1.01 Normalize stays 112 bytes off at 28 header symbol counts, so it is not a tie of that count. Eight spellings (Vec3 Normalize, `*= 1 / Length()`, `/= Length()`, sqrtf of x, y, z and of z, x, y, locals) give 112 bytes or more. The z, x, y code itself comes from a plain `d.Length()` in the zone branch of the same function.
## 2027-01-02: UpdatePose 0x456b10

`local.Row(0).Normalize()`, `*= 1.0f / Length()` and `/= Length()` for G2_NormalizeZXY: 3 bytes longer, 2,038 differ. The numbering of shared temporaries is not the cause
(no better with 106 to 113 or 780 to 860 skipped).

## 2027-01-02 (UpdatePose 0x456b10, tag of G2_NormalizeZXY retired)

Replaced: G2_NormalizeZXY, G2_UnitDir, the float pointers to the three rows and the pointer walk of the min/max loop. The rows are references from `local.Row()`, the
look-at directions are `forward = look; forward -= position; forward *= 1.0f / forward.Length();`, the side rows `right *= 1.0f / right.Length();`, and the box loop
indexes the vectors. Cause: the order z, x, y of the squares comes from the numbers VC6 gives to shared temporaries, which depend on all the code in front. Changing only
the normalization (112 bytes off) could not be right while the rest of the function was written out in floats.

1.00: with its chase block (`sph.center = eye; sph.radius = d.Length(); trace->hits.clear(); stage->CollectInSphere(trace, &sph, 0);`, no SetBox) the text gives the same
code as 1.00; the text before was about 35 lines off with the same edits. `local = body->local` instead of the memcpy is wrong in both builds (112 bytes; 2 lines).

The tag on `c` and `e` stays: `Vec3 c = d * 0.5f;` is 11 bytes shorter, `e = hit - p0;` 16 longer.

## UpdatePose 0x456b10, 2027-01-02: nothing replaced

20 forms of the middle point (in the sphere itself, from eye and p0, by component): exact only with `c` in two statements.
