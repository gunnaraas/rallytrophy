# Attempt history: src/unk_49fee0.cpp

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
