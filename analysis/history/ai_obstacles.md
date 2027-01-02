# Attempt history: src/ai_obstacles.cpp (formerly src/unk_49fee0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x49fee0 `void AIDriver::FUN_0049fee0()`

Was: NONMATCHING (193 vs 189 bytes, 115 differing bytes; history below).
2026-12-06 (rung 10, ~55 compiles): EXACT. The flattened velocity is a copy-constructed Vec3 with y cleared
afterwards (`Vec3 v(*(Vec3*)&body->vx); v.y = 0;`, the same shape as ownVel in 0x49ffa0) and the test is the
inline `v.Length()` (VC6 drops the 0*0 term and keeps z in st0); `Car* car` / `AiBody* body` as two named locals and
`unk110 = 0` before the copy give the original's eax chain and store order.
Old history:
2026-12-03: 191 vs 189 bytes, 114 differing bytes. Original copies vx as a dword, keeps z in st0 (fst to v.z, z*z, then x*x from memory) and compares with fcomp m32 (no fcompp, no spare st regs); ours reloads z into extra FPU slots and ends in fld/fcompp. ~25 variants: Vec3 ctor/copy/field-wise, int copy of vx (193 B, 112 diff), z local, (float)sqrt, double len, DAT < len, swapped sum order.
2026-12-03 (later): ~20 more (z local + int vx copy, Flat() helper out-of-line call, double accumulator, field order): none under 114 diff; best stays (float)sqrt 191 B.

## 0x4a0420 `void AIDriver::FUN_004a0420()`

Was: NONMATCHING (2615/2615, 14 differing bytes: the slots of `best` and k/dotA1 swapped; history below).
2026-11-04 (ws-I): EH states and frame (0xb0) now exact. The missing 4th persistent object is a function-scope RotMatrix (empty dtor, state 0) re-initialised by the out-of-line 0x4b5760 (rot.Set(&up,..)); `up` is a block-local Vec3 destroyed before the multiply; Vec3*Rot (0x4b5850) and Sub return plain structs read through eax; p is a Vec3 declared before the Sub call. Left: scheduling/register differences.
2026-11-16 (r29): 208 -> 123 insns differ, 2583 -> 2615 bytes (size exact), 2156 -> 188 differing bytes: best/leftSum/rightSum declared before `rot` (immediate zero stores), separate len2/k2 for axis, `Vec3 up(0,1,0)`, `Vec3 t(*(Vec3*)&unkd4); t.y = 0` and p/dir stores x,z then y, `if (!calls) again = 0` (no `more` temp), first limit branch split into `if (!f) .. else if (!local)`. Left: p lea ecx hoist / register picks in the p loop, `found` mov ebx,1 ordering, dotV term fld order.
2026-11-16 (r30): reorder.py statement order (rightSum decl first, unk104/best, p.x, dir.x/z/y stores): 129 -> 124 insns differ (188 -> 192 bytes, size exact); found/best store order, early lea hoist (Vec3* alias, const ref, found placement) not movable by source.
Current: 2546/2615 bytes, 2189 differing bytes, instruction-multiset delta 54. The target frame is 0xb0 vs 0xa4.
Its unwind map arms separate cleanups for the argument/result Vec3 temporaries and the two branch-local rotation
axes. Branch-local Vec3 `up` gives candidate states 4/5/6/7; the exact frame/register schedule still differs.
Reading normalized vector fields directly reduced instruction-multiset delta 69->65 before the lifetime probes.
Tried 2026-10-31: ~30 variants; 288->250 insns differ by building vel field-wise as a Vec3 (not Vec3Slot copy); p-before-rel, Vec3Slot/ctor forms of dir/vel/axis, sqrt term order did not help; original has baseline EH state 3 (ours 2) and frame 0xb0 (ours 0xa4), i.e. one more function-scope Vec3 object we cannot identify.
Tried 2026-11-01 re-pass: 14 more variants (unused/dead-store/volatile/copy-init extra function-scope Vec3 at 6 positions, branchy `more` forms); best 250->243 insns (extra Vec3 pre with dead stores) but bytes grow and frame/EH states still differ; unreferenced Vec3 gets elided, and the 12-byte slot is still unidentified.
2026-11-18 (lever8): first loop's dir init as x,z,y: 192 -> 187 differing bytes (size exact; raw 260 -> 276). Volatile vel.y: `*(int*)&vel.y = found` removes it at exact size but 313 bytes (zero register: ebx replaces ebp for the EH state store, i=0 sinks); pointer/inline-member/NormalizeXZ/Dot3 forms all fold ny*0. Dead: found/best store order (6 forms), operand swaps of k/k2, double k, extra car/rightSum decl moves.
2026-11-18 (lever12): normalise products vel.z*k, axis.y*k2, axis.z*k2 as `{ float c = comp; comp = c * k; }` (plain-copy of the component) gives original's fld [comp]/fmul [k]: 187 -> 184 bytes, size exact. dotV1 plain-copy subsets (32) x term orders xyz/chain/zyx/yzx/xzy/yxz/zxy (224 compiles) and sqrt-sum term orders: no change at all (hunk 6 and the left-sum slot 0x20/0x1c unmoved).
2026-11-20: second loop reads obstacles[i] directly (no Obstacle* local): 184 -> 173 bytes, size exact.
2026-12-05 (rung 10, ~330 compiles): 173 -> 14 differing bytes, size exact, every instruction now equal; the volatile vel.y read is gone. Levers, all plain code: (1) `vel.y *= k` after `vel.y = 0.0f` (a full 3-component scale of the flattened velocity): VC6 folds the multiply away but then keeps the `ny * vel.y` terms, so no volatile/int pun is needed; (2) dot products, the sqrt sum and the side test as statement sums (`d = a; d += b;`), a `double right` for the final left-hand sum; (3) frame: `SubPod rs` declared inside the side loop (shares the 12-byte slot with `up`), the normalised direction as a `Vec3 n` (x, y) plus `float nz` (shares the t/p slot): frame layout now equal except one swap; (4) register rotation: direct Sub call instead of the SubP wrapper (this, argument, result evaluated in the original's order), `int idx = unk104` before the left FUN_004a1050 call; (5) first loop indexed (`obstacles[i].`, no walking `o`): unk104/best/found stores in the original order. Left: the slots of `best` (0x2c) and k/dotA1 (0x28) are swapped (14 offset bytes). Not movable: declaration order of any local (40 random orders, k/dots/f first), best/unk104 statement order, ternary/uninitialised-then-assigned best, vel.y scale position, len reuse; one variable for k and dotA1, k reused for k2, fewer best references all change the layout elsewhere. tools/slotmap.py's listing (build/slotmap/*.asm offsets) was the guide for (3).
2026-12-05 (rung 10, last mile, ~230 compiles incl. a 120-variant reorder.py run that found nothing): EXACT. The slot swap was variable SCOPE, not reference counts: `float f` is declared inside each do-loop body (two loop-local variables, 2 slot references each, sharing one slot) and `best2` is ONE function-scope variable (found by enumerating 32 scope partitions of f/best2/again/tmp/an uninitialised max; f alone fixed best vs k/dotA1 but swapped rightSum/car, f + best2 fixed both). Also plain-code cleanups at equal bytes: the `goto select` pair is an if/else (`if (f >= 0.0f) again = 1; else { dots }`, VC6 threads the f = -1 path itself); the velocity/axis scaling goes through the inline ScaleVec helper, which replaces the `vel.y *= k` fakematch and the plain-copy blocks (`v.y = v.y * k` / `*=` bodies give 6 bytes). Dead ends for the swap: unreferenced/dead/folded extra references to best, k or dotA1 (12 forms: none counts), block scope or inline-parameter k, an uninitialised `maxF` for the do-loops (VC6 puts it in best's slot, 35 bytes), again per loop (20), block-local tmp (no effect). Standalone toy (scratch): VC6 slot counts are flat per variable (no loop weighting); equal counts -> the variable whose LAST reference comes first gets the lower address; a low-count variable joins the most recently created compatible slot.

## 0x4a0e60 `float AIDriver::FUN_004a0e60(Obstacle* ob, Vec3* unused)`

The second parameter is unused (a Vec3* the caller passes).
2026-12-05 (rung 10): the volatile read of lat.y (and the `pl` alias) replaced by scaling all three components
(`lat.y = inv * lat.y` after `lat.y = 0`): VC6 folds the product but keeps the y term of each dot product. Still exact.

## 0x4a1050 `float AIDriver::FUN_004a1050(Obstacle* ob, Vec3* dir, int side)`

Was: NONMATCHING (819/819, 25 differing bytes: `mov ebx,[ebp+0x10]` one slot early, from a volatile read of `side`; history below).
2026-12-05 (rung 10, last mile, 2 compiles): EXACT. `idx` is an UNINITIALISED local in the original (`int idx;`): VC6 gives it the `side` argument's slot as its home and loads ebx from there before the loop, which looked like `idx = side`. No volatile needed (same pattern as get_sockaddr's savehent).
2026-11-18 lever8 (~25 compiles, no gain, stays 49 bytes): volatile removed -> 816 bytes/299 diff, ebx=side is hoisted to the top `test` (CSE of the two side reads) with idx declared at top/before branches/after perp/in loop head/`idx = side` per branch/address-taken side/`side != 0`; idx=side in both branches 818/356, idx=const 817/686. Dropping car/own locals for per-use player->car->body in loop or box reads 827-851 bytes (worse).
2026-11-18 lever7 (~25 compiles, no gain, stays 24 norm/26 raw): double temp on c.z add, on perp.x/perp.z, on the return expression (34-38 worse); idx read after/between perp stores (26-36 worse: perp/EH stores hoist before ebx); point declared after matrix / assigned after / (Vec3*)&c.x / BodyMatrix inline helper / matrix hoisted above c.y (78 worse): lea still emitted before the matrix home store.
2026-11-15 reg sweep (~25 compiles): side branch matrix before point 18 -> 17 insns (49 bytes unchanged); else-branch swap, hoists, own/car chains, c.* load order all worse; matrix/point temps still edx/eax vs original ecx/ecx.
2026-11-13 pass: (float) cast on the return expression 14 -> 13 insns (return fld still one slot early elsewhere). No effect: matrix/point decl order, per-branch slot order (side: point first), const/DWORD/void* types, pos/matrix per-use or via car/own (worse), idx placement before/after/in perp or loop head (ebx hoist moves perp stores), named result.
Logic complete (819 bytes, 70 -> 18 insns differ). Tried 2026-10-31 re-pass: f scale via `double ls = sqrt(..); float inv2 = (float)(DAT_004e1348 / ls);` (fld dword K; fdiv st,st(1)), ez/ey temps with e.x read directly, idx read after perp. Fixed: `best` assigned after the z add in the side branch
(keeps the two y/z add tails from merging), volatile read of `side` for idx (no ebx hoist), e/f sums in original
order. Tried 2026-10-31: inline-function and macro forms of the transform, operand swaps, volatile on matrix/point,
many tails for f; Still differs: matrix/position pointer chain regs (ecx vs edx/eax), ebx=side load one slot early, return fld [ebp+0x10] one slot early; older note: the
perp.z / EH-state store scheduling before the loop, and f's 1/len kept in memory (fdiv st,st(1)).
2026-12-04 (rung 10, ~300 compiles): 49 -> 25 bytes. The matrix chain reads through named locals per branch
(`Car* xformCar = player->car; AiBody* body = ...; matrix = body->matrix;`, matrix before point) and the position
re-read after the asm through a second `Car* posCar = player->car;`: all three chains now use the original's ecx
/ edx,eax,eax registers and the post-join allocation matches (body/cc only in one branch, or a function-scope cc,
shifted every later register by one). `best` is a ternary after the corner block: VC6 threads it into both
branches (same bytes as per-branch stores). Left: only `mov ebx,[ebp+0x10]` (idx = side) one slot early, from the
volatile read; a plain `int idx = side` is merged with the top test load (816 B) under every form tried:
unsigned/long/short/char idx, (int&)/*(DWORD*)/*&side, const int& alias, copy `int s = side` for the test or idx,
idx per branch / in the loop init / at the top, `side != 0` / `(bool)` / `!!` tests, volatile param (worse),
the corner block as an inline helper returning best (worse).

## 0x4a1390 `void AIDriver::FUN_004a1390(Obstacle* ob, AiBody* src)`

Was: NONMATCHING (286/286, 54 differing bytes; history below).
2026-12-03: 287 vs 286 bytes, 198 differing bytes (was 251 B / 266 before the changes below). Frame, ix slot, src in esi, dword copies via ternary on Pod ints and the in-place x87 helper (as an inline function it gives the ebp frame) match; the transform loop keeps its induction pointer in a slot. Left: corner-loop register picks (original n=edx, iy=edi, iz=ecx; ours n=edi, iy=ebx, iz=edx) and the transform-loop pointer/counter homes. No effect: declaration order of ix/iy/iz/n (4 variants), row-level c++ pointer, operand order of the position adds, pointer-compare loop (worse).
2026-12-03 (rung 2, size gap): transform loop as for (k = 8; k; k--) with Vec3Slot* p = &ob->corners[8 - k] and p->x/y/z += position gives 286 B (size exact), 54 differing bytes (the plain i<8 index loop gives 58; the counted p++ loop was 287 B). No effect: do-while/--left, k-- with p++, operand-order adds, i down, pointer compare (297 B), copied position (300 B), bare corners[i] (284 B); corner loop n in for-init / n++ in index / computed index (57, 302, 292 B). tools/permute.py, 168 rounds (~2400 variants), no improvement on 54 B.
2026-12-03 (later): also no effect: ix/iy/iz declared up front, running Pod* c++, n++ in the for header, n declared in for-init, swapped ternary arms, != loop tests (285 B, 209 diff), hoisted min/max Pod pointers.

## AIDriver::ScanObstacles 0x49ffa0 (exact since 2026-12-23, iteration 333)

Moved unchanged from the comment above the function.

```
// 2026-12-23 (iteration 332, 58 variants, code unchanged: 1142 / 183). The success arm as an inline helper (Obstacle pointer or index, CarBody) does
// not move the argument registers after `diff`. With the zero through the array (`self->obstacles[i].unk0.y = 0`, the rest through `ob`) it has the dead
// y copy and two separate exits without the v4 / ForwardSpeed changes of iteration 328: 1147 B / 178, x87check 0 differing, cursor based at +4 (original
// +8), more raw lines than now: not kept (mixed spelling), analysis/leads/scanobstacles_332_fill.patch. The same helper all through `ob`: 1142 / 172, no
// y copy, more raw lines. r3 and v4 both through oc->body with ocb declared after v4: 223.
// 2026-12-23 (iteration 326, 49 variants, nothing kept, 183): accessors for car->body / body->position / body->vel at every read, crossed with five
// spellings of the unk0 copy and obstacles[i] everywhere: all further off. obstacles[i] everywhere bases the cursor at +4 and drops the dead y copy.
// 2026-12-09 (iteration 106, rung 3, ~20 compiles): zero-fold lever does not apply here: the original already keeps diff.y * forward.y
// and drops rel.y in Length(), as ours does (checked in the listings). Tried: ob declared inside the branch (92 lines), diff = rel copy
// (137), ownFwd after unkbc (92), no gain over 90 (insdiff --norm, 1142 of 1149 B).
// 2026-12-08 (iteration 94, ~55 compiles): rel/r3/v4/diff retyped ScenePoint (SP() cast helper): calls.py now equals the
// original (0x414330 x4, 0x419f00 x3, same relocation targets), but size stays 1142 and the raw diff 507 (the Vec3 operators
// gave the same stream shape). Tried, no gain: ownVel/ownFwd/otherFwd as ScenePoint; `ob` declared at five other places;
// obstacles[i] spelling for single stores (else exits, valid, y=0: 1133-1140 B, worse); distance as double / inline sqrt /
// two Length() calls / flipped && order (fld st(0)+fcomp stays); ScenePoint assign into ob->unk0 (1116 B). The dead unk0.y copy
// IS kept by `{ float* py = &ob->unk0.y; *py = 0; }` (or int/ref forms of the zero store), but then VC6 merges the two
// valid = 0 exits (jne to the shared else, 1134 B) in every spelling tried (idx/ptr/int exits, flipped or ! <= conditions).
// Remaining gap lives after 0x2db: dead y copy (6 B) + ob base +4 vs +8 + the ownBody->vx lea CSE.
// 2026-12-06 (rung 10, new hypotheses): 1142 -> 1142 bytes, 931 -> 507 differing bytes. Plain code now: the out-of-line
// Vec3 operator- / operator+ (0x414330 / 0x419f00) return Vec3 by value (`rel = a - b;`, `Vec3 diff = a - b;`
// constructed in place at the original's 0x58 slot: the EH states 4,5,6,7,8,6,9,10 and the 0xc0 frame stay exact
// without SubPod/SubP), the normalise is an inline Normalize(dir) of `Vec3 dir(forward)`, `AiBody* ocb` declared just
// before v4 (this in edi, oc/ocb in esi as the original), along before otherFwd, unk554 = 0 before ownVel, the
// distance test one `&&` condition (the original's shared else), and 0x4a1390 is an AIDriver member (ecx = this at the
// call). rel/r3/v4 are file-local AVec3 (field-wise operator=): VC6 then drops their dead y copy as the original (the same
// operator= on Vec3 in unk_481390.h breaks ModelObject::CheckTriangles 0x4a7920, so it stays local; without it 1160 B).
// Left (size 7 under): ob strength-reduction base +4 vs +8 and the kept dead `unk0.y` copy (writing the y = 0 through
// `obstacles[i].` gives both, but VC6 then merges the speed-fail else: 1133 B), `lea ecx,[ebp+0x1cc]` CSE of the own
// velocity, ownFwd/otherFwd copy order (x,z,y in the original), `fld st(0); fcomp` vs fcom on the distance.
// 2026-11-18 (not kept, two rounds): call sequences already equal (calls.py: 7 calls each side). dir normalise as `float dx = forward.x; ... double dl = sqrt(dir.z*dir.z + dir.y*dir.y + dx*dx); float inv = (float)(DAT_004e1348 / dl);` clears the first sqrt hunk (norm 365 -> 364, raw 420 unchanged). Second Sub result used in place (`dq->y = 0`, no Vec3 diff) + otherFwd declared after `along`: norm 314 but raw 421 and size 1142 -> 1105 (orig 1149), rejected. Open lead: `t0.y = 0` with direct t0 reads gives raw 412 but swaps this/ocb (esi/edi). Original has a 10-insn block at 0x4a0111 (reloads oc->body, a +/Sub pair) and a 4-insn block at 0x4a0183 that ours folds away.
// 2026-11-18 (ws4, 30 compiles; raw counted as +/- lines of insdiff, base 294/norm 268, 1142 B): (a) kept: norm 266, raw 294, 1142 B. (a)+(b) (t0.y=0, direct t0 reads): frame 0xc0 exact but 1121 B, raw 309/norm 329, this=esi/oc=edi. Swap is cured NOT by extra oc uses/ocb hoist/own-position local/ocb first (all still swapped) but by cutting this uses: cache forward.x/y/z into locals fx,fy,fz at loop top (dir and along read them): this=edi, norm 275, raw 299, 1116 B; plus obstacles[i] indexing instead of ob++ (strength-reduced pointer, base +4, original +8): raw 287, norm 233, 1109 B (best; not kept, size 40 under). Original ob pointer is this+0x1b0 (=&obstacles[0]+8), keeps the dead unk0.y store; ours drops it. Not kept: size further from 1149.
// 2026-11-04 (ws-I): EH map now exact (states 4,5,6,7,8,6,9,10 as the original). Cause: the out-of-line Sub (0x414330) returns a plain struct (SubPod, no unwind state) read through the returned pointer; rel/r3/v4 are three function-scope Vec3 declared before ownVel (states 0-2), dir/diff in-loop, `other` is re-derived from the Car pointer (oc->body) at every use. Left: this in esi vs edi, frame 0xc4 vs 0xc0.
// Tried 2026-10-30 night: ~25 variants; 215->170 insns by declaring rel/diff Vec3 outside the loop (assigned per pass) and copying forward into dir field by field; original still has frame 0xc0 (ours 0xd8), EH state 4 before the loop and this in edi/i in ecx with the dir inverse sharing i's slot.
// Tried 2026-11-01: ~18 more variants (dir/r3/v4/otherFwd hoisted out of the loop, extra dummy Vec3, int i, double length, result=0); only hoisting otherFwd up to after 'other' helped, 170->168; still frame 0xd8 vs 0xc0 and EH state 3 vs 4 at loop entry.
// 2026-11-15 (r15): 206 -> 142 insns differ, 1146 -> 1142 bytes: `diff` is the out-of-line Sub result (plain SubPod t0, no volatile y read) copied into a Vec3 diff (x,0,z); oc->body cached in a local after the Subs; this now in edi as the original. Left: frame/slots (0xe4 vs 0xc0), ownVel/ownFwd store schedule, ob base +0x1a8 vs original +0x1b0.
// Logic complete (1110 vs 1149 bytes). The original has four Vec3 objects (EH state 4) alive before the loop and
// reads the results of the out-of-line Vec3 +/- (0x419f00/0x414330) straight from the returned pointers; the
// build's temporaries, EH state numbers and register allocation (original: this in edi) differ.
// 2026-12-13 (iteration 134, rung 3b, ~45 compiles): not exact. Found: (1) calling ((Vec3&)rel).Length() twice instead of the `distance` local gives the original `fcom` (no fld st(0)): insdiff --norm 90 -> 87 but raw 507 -> 575, 1140 B (not kept). (2) the lea [ebp+0x1cc] CSE of &ownBody->vx (call arg) that turns later vx reads into [ecx] is cut by reading `((AiBody*)ownCar->body)->vx` in the ownSpeed dot product only (steering): with (1) norm 82, raw 320, 1142 B (saved in scratch/best_steered_320raw_82norm.cpp). Tried, no gain: own->vx spellings, speed block moved earlier (worse), ForwardSpeed inline helper (1116 B), reload of vy/vz (no-op), test reads reloaded (worse), unk0.z/x/y store orders, py/volatile y store (kept dead copy but merges the valid=0 exits, 1134 B). Left: call-arg scratch regs (eax/ecx vs ecx/edx, lever l), otherFwd/ownFwd copy schedule, ob base +4 vs +8 with the dead unk0.y copy.
// 2026-12-14 (iteration 150, rung 3b, ~30 compiles): ownFwd/otherFwd copied field by field (x, y, z; the Vec3 copy constructor schedules differently): 1142 -> 1146 B, insdiff --norm 90 -> 72, raw 507 -> 520 (shifted offsets; ownFwd alone: 1142 B, norm 86, raw 471). Tried, no gain: double ownSpeed/otherSpeed/along (worse), ownVel field-wise, ownVel/ownFwd swapped, unk554 after ownVel, otherFwd after the ownSpeed block (182), Vec3Slot struct copies for unk0 (1157 B), unk40 (86), unk4c (90, 1135 B). Left: lea [ebp+0x1cc] CSE, call-arg scratch regs, fld st(0)+fcomp vs fcom, ob base +4 vs +8.
// 2026-12-14 (iteration 158, rung 3b, ~35 compiles): ownFwd copied x, z, y (the original's order): raw 524 -> 520 differing bytes, 1146 B, norm 72 (otherFwd permutations: no change; ownFwd/unk0 other orders: no gain, unk0 with y copied last drops the dead copy: 1133 B). Not kept (scratch/v_a.cpp): two `((Vec3&)rel).Length()` calls instead of `distance` give the original's fcom (norm 69) but 1144 B, raw 527; dead unk0.y copy via py/ref/int/idx forms again merges the exits (1136 B, norm 82); own-> instead of ownBody-> in r3/v4/speed worse. Left: lea [ebp+0x1cc] CSE, call-arg scratch regs, dead unk0.y copy, ob base +4 vs +8.
// 2026-12-14 (iteration 163, rung 3b, ~21 compiles): no gain, 1146 B / raw 520 / norm 72 unchanged. Tried: otherFwd copy z,y order (521), ownFwd copied at loop top (1160 B), speed blocks swapped (1124 B), otherFwd declared at otherSpeed (raw 503 but norm 182, 1142 B), unk40 store permutations (210: 1143 B raw 515 norm 81; others no change), own-> in r3 only (norm 61 but 1159 B raw 950; adding own-> to v4/diff worse), ownBody vx via SP(Vec3*)/ownCar->body respellings (no change), dropping the dead ownVel local (1113 B). Left: lea CSE of own vx, call-arg scratch regs, fcom, dead unk0.y copy, ob base +4 vs +8.
// 2026-12-15 (iteration 242, ~30 compiles): the bodies are the real CarBody (Car::body) instead of the AiBody view: position,
// vel (Vec3 at 0x1cc) and the forward row local.m[8..10]; bytes unchanged (520), only BuildObstacleCorners still takes the AiBody
// view (header: its parameter should become CarBody*, boxMin/boxMax = the 0xa0/0xac bounds, matrix = local). `obstacleCount = 0`
// before the ownCar/own loads: the original's store order of the first hunk (520 -> 511, 1146 B). Tried: `ob->unk0 = position`
// (same as field-wise); `obstacles[i].unk0 = ...` / `ob->unk0 = ...; obstacles[i].unk0.y = 0;` / field-wise + obstacles[i] y=0:
// the original's ob base +8 and the kept dead y copy, but the two valid = 0 exits merge (1138-1139 B) in every exit form tried
// (obstacles[i]/ob mixes per exit, all-obstacles[i] 1140 B, success-only obstacles[i], `if (!(own > other) && unk164 != 1)
// {...; continue;}`, outer early continue); obstacleCount = 0 after ownVel (525); vel.SquaredLength() or a `const Vec3&` for the
// speed test (1127 B, 926). Left: call-arg scratch regs of the operator calls, lea [ebp+0x1cc] CSE, fld st(0)+fcomp vs fcom,
// dead unk0.y copy + ob base +4 vs +8 (the u3 form above, if the exits can be kept apart).
// 2026-12-15 (iteration 243, ~12 compiles): BuildObstacleCorners takes the CarBody (no `(AiBody*)ocb` cast; bytes unchanged, 511).
// The u3 form (`ob->unk0 = ocb->position; obstacles[i].unk0.y = 0;`) again: 1139 B / 505, exits merged; with it, no change from
// the six unk4c store orders (the scheduler restores one order), the y = 0 store after `side = 0`, nor from one combined
// `along && distance && (own > other || unk164 == 1)` condition (1138 B / 507, one exit). The merged exit is a register tie: the
// original's two exits load ob into ecx (exit 1, after the `cmp [edi+0x164],ecx` with ecx = 1) and eax (exit 2), so they differ.
// 2026-12-17 (iteration 255, ~8 compiles): no gain (1146 / 1149, 511). The first hunk (`lea eax,[edi+0x1b0]`, ours 0x1ac) is the ob induction
// pointer's base field (original &obstacles[0].unk0.z, ours .y; Obstacle and AIDriver::obstacles 0x1a8 are typed right: valid +0x14 matches at
// every exit), i.e. the dead unk0.y copy again. Second hunk family mapped: from the operator+ call at 0x4a00a5 on, the call-argument scratch
// registers are rotated one step (original ecx/edx, eax/edx, ecx/edx where ours has eax/ecx, edx/eax, eax/ecx) although every instruction before
// is identical: one int temp more (or less) between the `diff` call and r3's first operator+ in the original's IL. Tried: diff.y = 0 after r3
// (1158 B / 950), `ScenePoint& diff = a - b;` (same 511 but the TU's static-init symbols renumber: _$E22 missing, rejected), `Vec3& p = ob->unk0;
// p = ocb->position; ob->unk0.y = 0;` (keeps the dead y copy, exits merge again: 1138 B / 515), u3 form listing read (both exits merged into one
// edx block; its success block also loads unk4c / unk40 in another register order than the original's eax, ecx, edx rotation).
// 2026-12-18 (iteration 269, ~12 compiles): the distance test is two `rel.Length()` calls in the condition instead of the named
// `distance` local: VC6 forms one sqrt (a CSE) and keeps it on the x87 stack with `fcom` / `fcomp`, the original's block (no `fld st(0)`;
// lever (b) of iterations 264-268: a CSE temp and a named local are treated differently). Raw insdiff 126 -> 119 -/+ lines and the
// whole distance block is the original's; 1146 -> 1144 B, so the positional count rises 511 -> 518 (iterations 134 / 158 measured
// it against bytes only and did not keep it). Same behaviour (one sqrt either way). Tried, no gain: `CarBody* ocb` before r3 with
// r3 on ocb (562 / 107 insns), ocb after diff (748), direct-initialised diff (identical), rel on `own` (965); the u3 form
// (`ob->unk0 = ocb->position; obstacles[i].unk0.y = 0;`) with the two Length() calls: 1137 B / 517, exits still merged, and the
// call-argument register rotation after the `diff` call is unchanged by it (the +8 ob base and the dead y copy do not shift it).
// 2026-12-19 (iteration 277, ~70 compiles): 518 -> 193 differing, 1144 -> 1142 B (original 1149), raw insdiff -/+ lines 119 -> 82. Both
// speed tests are ForwardSpeed(fwd, car) calls (a file-local inline helper reading `car->body->vel`, not the loop's ownBody / ocb
// locals). Cause found by probes: the address &ownBody->vel of r3's operator+ argument formed one CSE web with the ownSpeed dot
// product (`lea ecx,[ebp+0x1cc]` ... `fmul [ecx]`, the "lea CSE" of the notes above) and that web rotated the call-argument registers
// after the `diff` call (`lea eax/ecx` where the original has ecx/edx). r3 removed (probe): no lea. The original's code has no such
// web, so its speed tests do not read vel through the same expressions as r3 / v4: through `ownCar->body->` / `oc->body->` written
// out (identical bytes to the helper) or the helper; through ocb or the ownBody local (as before) or a helper taking the CarBody*
// (518), a helper with a `CarBody* b = car->body` local (630), only the own block via the car (630), the other car via
// `listeners[i]->car->body` (709, 1225 B), r3 on ocb with ocb declared before it (261), v4 on oc->body (237), a helper taking
// `const Vec3& vel` (523: the whole own body pointer becomes &vel, `add ebp,0x1cc`), the x term via vel.X() / vel[0] (460 / 518),
// two-return or if/else helper bodies (916). Then otherFwd stored z, y, x (was x, y, z): the original's loads x, z, y and
// registers (197 -> 193; x,z,y / z,x,y / y,x,z 197-199). Not a symbol-count tie (1-48 typedefs before the function: identical).
// No gain on top: `ob->unk0 = ocb->position` (identical), the u3 dead-y-copy forms (`obstacles[i].unk0.y = 0`, with obstacles[i]
// exits, ob declared in the success arm: 1134-1135 B / 219-225, the two valid = 0 exits still merge), `float ownSpeed; ownSpeed =`
// and `ownSpeed = unk568 = ...` (identical). Left: the argument registers of r3's oc sum and of v4's operator+ / operator- calls
// (the original does not reuse the register it just pushed for the result-temp address), v4's copy registers, unk568's int-copy
// register (eax), the dead unk0.y copy with the +8 ob base and the separate exits.
// 2026-12-20 (iteration 281, ~6 compiles): no kept change (1142 / 193, raw 82). The u3 form (`obstacles[i].unk0.y = 0`) read again
// (1135 B / 221 / 91 lines): the merge of the two valid = 0 exits is late cross-jumping of identical code (both exits load the cursor
// into edx there; the original's exit B uses ecx, freed by the constant-1 CSE), after which the success block becomes the fallthrough;
// so the u3 blocker is the same register-choice rotation as r3 / v4 / unk568, not a block-order effect. Tried: an inline
// `ScenePoint Ahead(CarBody*)` (position + vel) for r3's two sums and v4 (1119 B / 709 / 210: by-value returns add temporaries),
// ownSpeed / otherSpeed declared at the top of the loop body and assigned later (identical). x87check --sym --resolve --locals:
// 0 differing events (no hidden re-association). Left as iteration 277.
// 2026-12-21 (iteration 284, AI vector types): 1142 / 193 unchanged (bytes and relocation targets identical) with forward a Vec3
// (`Vec3 dir(forward)`, cast retired).
// 2026-12-22 (iteration 308): 193 -> 191 differing, 1142 B unchanged. `Obstacle* ob` declared in the success arm and the two
// failure exits written `obstacles[i].valid = 0`: the cursor is now based at obstacles[i] + 8 (`lea eax,[edi+0x1b0]`) as in the original,
// and the exits stay separate. Previous lines: commit a913c86d. Measured with it: `continue` against nested if / else on both tests (all
// four combinations) compiles to identical code. Every spelling that keeps the dead unk0.y copy (the 6 of the 7 missing bytes) still
// merges the two exits (1134 B): both load the cursor into edx; the original has ecx and eax.
// 2026-12-23 (iteration 315, code unchanged): the listing has no stack temporary at the unk0 copy: x, y, z are int moves
// straight from position into the cursor, then y = 0 through the same cursor. Not found: a source form that keeps the y copy
// and separate exits (block copy goes through a pointer register; inline ZeroY helpers drop the copy again).
// 2026-12-23 (iteration 320): 191 -> 183 (1142 B): `along` as one expression. The 7 missing bytes are the dead y copy of ob->unk0
// alone (original: load and store of position.y, 6 bytes, and x stored as [ebx-8], 3 bytes against ours [eax], 2). Tried, no dead copy:
// copy by Vec3 operator=, field-wise, by operator[] or through a Vec3&, with the zero by .y or operator[] (25 pairs). The argument
// registers after the `diff` call did not move with ownBody / ocb / oc respellings or SquaredLength() / Length() in ForwardSpeed.
// 2026-12-23 (iteration 328, 60 variants, code unchanged: 1142 / 183). Traced: the registers after `diff` are scratch picks, which turn only for temps of
// one block. Ours shares &oc->body->vel (r3) with ForwardSpeed's vel.x read and &ocb->vel (v4) with unk40.x, so both are coloured webs (eax) and do not
// turn; in the original both are scratch picks. Also there r3 takes &position before the by-value argument is pushed, v4 after it. Conditions: neither
// address shared across blocks, and the body web above `this` (computed: 846 against 860 with v4 read through oc->body and the y copy kept).
// Leads, not kept: ForwardSpeed taking the CarBody and one `body` local in the success arm: 167; the same with `obstacles[i].unk0.y = 0`: 1147 B / 173,
// the first form that has the dead y copy and still two separate exits (its cursor is based at +4). Both need v4 to mix oc->body and ocb.
```

## ScaleVec (0x4a0420): retired fakematch tag (its two locals are gone since iteration 338)

Moved from the source on 2026-12-25 (iteration 358).

```
// v *= k on all three components, including a zeroed y (the original's normalise-all-components form, NOTES.md
// iteration 105: VC6 then keeps the y terms of later dot products). The plain `v.y *= k` spellings (all 27 operand
// forms x 6 orders tried) swap the fld/fmul operand order of three products; reading y and z into locals first
// reproduces it. fakematch: those two locals.
```

Moved from the source on 2026-12-25 (iteration 361); unused helpers, no caller left.

```cpp
// A copy of a vector with y cleared (an inline helper in the original).
static inline Vec3 Flat(const Vec3& v)
{
    return Vec3(v.x, 0, v.z);
}
// ScenePoint view of a Vec3 (the decomp keeps two vector classes the original probably had as one).
static inline const Vec3& SP(const Vec3& v) { return v; }
// Scales the x/z components of a vector to unit length (inline in the original, 0x4a0e60).
static inline void NormalizeXZ(Vec3* v)
{
    float inv = 1.0f / (float)sqrt(v->z * v->z + v->x * v->x);
    v->x = inv * v->x;
    v->z = inv * v->z;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    float len = (float)sqrt(lat.z * lat.z + lat.x * lat.x);
// ----
    lat.x *= inv;
    lat.y *= inv;
    lat.z *= inv;
// ----
    return (float)sqrt(d.x * d.x + d.z * d.z);
// ----
        c.x = c.x + pos->x;
        c.y = c.y + pos->y;
        c.z = c.z + pos->z;
// ----
        c.x = c.x + pos->x;
        c.y = c.y + pos->y;
        c.z = c.z + pos->z;
// ----
    e.x *= inv;
    e.y *= inv;
    e.z *= inv;
// ----
    float ls = (float)sqrt(f.z * f.z + f.y * f.y + f.x * f.x);
// ----
        p->x += pos->x;
        p->y += pos->y;
        p->z += pos->z;
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
        Vec3* pos = &posCar->body->position;
        c += *pos;
```

## 2026-12-28 (traced, nothing replaced)

AvoidObstacles 0x4a0420: the plain form (`Vec3 vel(body->vel); vel.y = 0; vel *= 1.0f / vel.Length(); axis *= 1.0f / axis.Length();`, in the loops `Vec3 n(dir);
n *= 1.0f / n.Length(); dotV = n.Dot(vel); dotA = n.Dot(axis);`, and `dotV2 + dotA2 < dotV1 + dotA1`) has the right size and 24 differing lines, with three causes: (1) the order of x and z
in vel's length (z first in the original), (2) the order of y and z in dir's length, right with 10 to 14 more symbols at the head of the function, (3) dotV2 + dotA2, where dotA2 needs the lower
symbol number, so it is mentioned first in the original. About 45 natural forms meet neither (1) nor (3).

## 2026-12-28 (ScanObstacles, BuildObstacleCorners, nothing replaced)

BuildObstacleCorners 0x4a1390: `+= src->position`, `+= src->GetPosition()`, with a reference or the element itself in place of `p`: the same 4 bytes (the x term loads p first). By component: 12 to 142.
ScanObstacles 0x49ffa0: CarBody::GetPosition and GetVelocity in v4 and in the last block, with oc->body or ocb: 57 to 111 lines.

## 2026-12-28 (ObstacleSideDeviation without the second Car pointers; the rest scanned)

ObstacleSideDeviation 0x4a1050: `player->GetCar()->body` instead of the locals xformCar and posCar; `player->car->body` directly 32 lines.
BuildObstacleCorners 0x4a1390: `*p += src->position` is exact with 4 to 7 more symbols at the head; a helper (point, matrix, position) for the transform and the sum gives them,
but in ObstacleSideDeviation the same helper has 24 to 114 lines, so it would have one user. Other loops, braces, references: the same 4 bytes.
ScanObstacles 0x49ffa0: GetCar() for both cars changes nothing; one path for the body 70 to 177 lines.
AvoidObstacles 0x4a0420: Vec3::Normalize for vel, axis and n, in 120 combinations with the five ways to set vel: at best 25 lines, as before with Length().

2026-12-29, AvoidObstacles in plain form (`*= 1.0f / Length()`, Dot, the sum as one expression): right size, 52 bytes; 40 with vel filled x, z, y. Left are operand orders in the two lengths, in
the dot products and in the final sum.

## Notes moved from the source (2027-01-01)

ForwardSpeed

The speed of a car along a forward axis, 0 while the car is at rest (both speed tests of ScanObstacles).
Reads the body through the car (`car->body->vel`), not through ScanObstacles' ownBody / ocb locals: with the locals, VC6
shares the address &ownBody->vel between r3's operator+ argument and the dot product (`lea ecx,[ebp+0x1cc]` ... `fmul [ecx]`,
2 bytes) and rotates the call-argument registers after the `diff` call. The
original has neither (518 -> 197 differing).
Takes the CarBody; the callers pass `ownCar->body` / `oc->body` for the same reason.

AIDriver::ScanObstacles 0x49ffa0

Marks as obstacles the cars that are ahead, closer than 30 m and slower than this one (while unk164 is 1: closer than 40 m, at any speed), with
their position, direction, velocity and corners. obstacles[i] belongs to opponents[i]. r3 and v4 (relative places one second on) are worked
out and never used.
The match rests on which reads share `&body->vel`: r3 through oc->body, v4's velocity through ocb, a `body` local in the success
arm; also otherFwd stored x, z, y and the success arm through obstacles[i] with whole-vector assignments of position and velocity
(the assignment keeps the dead copy of position.y, 7 bytes, and the cursor at +8).

AIDriver::ScanObstacles 0x49ffa0 (v4)

2026-12-23 (iteration 333): fakematch: the position through oc->body, the velocity through ocb (the same body): with one path for both,
`this` and ocb exchange registers or the argument registers turn.

ScaleVec (LEAD)

fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): the y and z locals are gone; the parentheses keep each component's own x87 copy.
2026-12-28: lead: `vel *= 1.0f / vel.Length()`, the same for pathDir, and in both loops `n = dir; n *= 1.0f / n.Length()` with n.Dot(vel), n.Dot(pathDir) has the right size;
24 lines are left: the order of x and z in vel's length, of y and z in dir's length, and of dotV2 + dotA2 (see the history file).

AIDriver::AvoidObstacles 0x4a0420

Works out avoidSteer: turns the direction to the path point to one side, then to the other, until no obstacle is in the way, and
takes the side whose direction is closer to the velocity and the path direction. side: 1 in the way, 2 left, 3 right.
Bugs of the original: `toPathPoint * rot` uses the address of the matrix, not its contents (scene_transform.cpp), so the turned direction
is meaningless; dotV1, dotA1, dotV2 and dotA2 can stay unset.
`float f` is declared inside each do-loop body (variable scope, not reference counts, decides the slot swap).
Function-scope RawMatrix (empty dtor, EH state 0) re-initialised by the out-of-line FromAxisAngle 0x4b5760; `up` is block-local.

AIDriver::ObstacleDistance 0x4a0e60

Distance (m) to an obstacle that is in the way of the car's velocity, -1 if all its corners pass more than 1.2 m to one side.
The second parameter is unused (a Vec3* the caller passes). lat is normalised on all three components
(`lat.x *= inv; lat.y *= inv; lat.z *= inv;`), including the zeroed y: VC6 only folds lat.y * inv to 0 later, so the
y terms of the dot products below stay (NOTES-log.md, zero-fold). A plain full-vector scale, no steering.

AIDriver::ObstacleSideDeviation 0x4a1050

1 - cos of the angle between `dir` and the line from a front corner of this car to the obstacle's outermost corner on one side.
side: 1 = own corner at max x and the obstacle's corner least far along perp, 0 = min x and the farthest one.
`int idx;` is UNINITIALISED here: VC6 gives it the `side` argument's slot, so no volatile read is needed.
The car is read through Player::GetCar, again for the position after the inline assembler.

AIDriver::BuildObstacleCorners 0x4a1390

The corner loop is float if/else stores through the indexed `ob->corners[n].x` (no corner pointer: VC6 builds the original's
.y-based induction pointer itself); the transform loop is a plain `for (i = 0; i < 8; i++)` with `Vec3* pos` read after the
transform (ebx = 8 down-counter, fld p / fadd pos operand order).

AIDriver::BuildObstacleCorners 0x4a1390 (pos)

fakematch: 2026-12-25 (iteration 363, untagged until now): the pointer is read once; `*p += src->position` gives 4 differing bytes (exact with 4 to 7 more symbols at the head of the function).

## 2027-01-01: the pointer in BuildObstacleCorners 0x4a1390

The pointer `pos` is gone. It only changed the symbol numbers; the same numbers come from one counter `i` that both loops use (`int i, j, k;`).
With a counter of its own in the second loop 4 bytes differ. The replaced lines:

```
    for (int i = 0; i < 8; i++) {
        Vec3* p = &ob->corners[i];
        X87XformInPlace(&p->x, src->local.m);
        // fakematch: 2026-12-25: the pointer is read once; `*p += src->position` gives 4 differing bytes.
        // History: analysis/history/ai_obstacles.md
        Vec3* pos = &src->position;
        *p += *pos;
```

ScanObstacles 0x49ffa0, plain start form: 6,480 generated forms, none exact (score 21, 1147 of 1149 bytes). The tags stay.
ObstacleSideDeviation 0x4a0420: 4,920 forms, none exact (score 20).

## AvoidObstacles 0x4a0420, 2027-01-01

Both lengths divided with Vec3::operator/= and `dotV2 + dotA2` without the double: 8 bytes at best. With ScaleVec kept and only the double gone 2 bytes, the order of
that sum. About 11,000 forms, none exact. Left to explain: x and z in the length of vel, y and z in the length of pathDir, and that sum.

## 2027-01-02: ScanObstacles 0x49ffa0, one getter in place of two tags
The velocities of r3 and v4 are read through BodyOf(), `ocb` is declared behind v4 and the block of the obstacle uses it. Exact, in the 1.00 build too. Replaced:

```cpp
        r3 = (oc->body->position + oc->body->vel) - (ownBody->position + ownBody->vel);
        CarBody* ocb = oc->body;
        // fakematch: 2026-12-23: the position is read through oc->body, the velocity through ocb (the same body).
        v4 = (oc->body->position + ocb->vel) - ownBody->position;
        float otherSpeed = ForwardSpeed(otherFwd, oc->body);
                // fakematch: the local `body` beside ocb.
                CarBody* body = oc->body;
                obstacles[i].position = body->position;     // also corners, forward and velocity
```

Cause: an inline function that returns the pointer keeps VC6 from sharing the address of `vel` with that of `position`. Of 2,916 mixes of plain reads, references
to the member and the pointer getter 320 are exact; all of them read at least one of the two velocities through the pointer getter and no position. Plain reads
give 238 differing bytes, as do CarBody::GetVelocity() and getters that return a reference to the member; all reads through the pointer getter give 735. The
getter has one user, so it keeps a tag.
