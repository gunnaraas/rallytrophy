# Attempt history: src/ai_driver.cpp (formerly src/unk_49b8e0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x49bb80 `void AIDriver::Init()`

Tried 2026-10-30 night: int id local for _itoa arg (fixed 35->2, size now 962); 720 tuning store orders, 3/5 moved after later stores (x anchors, 4-perms), volatile barriers, permute -r 20; only [ebp+0x190]/[0x198] stores still land before the zero stores instead of after unk168.
Tried 2026-10-31 re-pass: 40 variants (tuning[3]/[5] stores after unk168 plain/volatile/int-temp/block-temp, 12 tuning source orders, volatile on unk168/unk560/unk180) and permute -r 40; all stay at 2 insns (the [0x190]/[0x198] stores sink no later than the zero stores; reordering tuning loads shifts the register choice instead).
2026-11-16 r20: int locals a/b for tuning[3]/[5] declared in all 720 orders with the 4 other tuning loads, stores after unk168: still 2 insns (load registers swap, [3]/[4] trade eax/ecx); no gain.
2026-11-16 MATCH: tuning[3..5] stores wrapped in forceinline StoreTuning345 placed after unk168 (inline helper pins the store group).
Init: default tuning, clears the state and reads data/extras/ai_<car model>.ini.

## 0x49bfa0 `void AIDriver::FUN_0049bfa0()`

Same instructions; the original chains player->car->body through eax only (ours alternates edx/eax: 2 bytes differ).
2026-12-03: CarBody* local + x-then-z member order 6 -> 2 bytes; raw float locals, float* local, Car* local, helper forms, store orders did not move the chain register.
2026-12-03 (later): no-local chain, float* local, x/z temps, y-first order, inlined Normalize, Vec3& alias all 2..107 bytes; no change.
2026-12-04: exact. Reading `c->body` in each statement from a Car* local (instead of one CarBody* local) keeps the chain in eax.
Heading of the car: its forward vector flattened to the ground and normalised.

## 0x49d060 `void AIDriver::FUN_0049d060()`

Was: NONMATCHING (36 bytes, notes below).
2026-12-03: size now exact (1042) with a body pointer local (`b->velocity.x/y/z` copy) and `float sq = dz * dz;`;
36 bytes differ (original copies x/y/z through one reloaded body pointer, operator+ arg lea order, fld st(0)).
2026-12-03 (later, ~15 variants): whole Vec3 copy/float* copy/temps change size (-4..+14); no-car-local 43; z*z forms 36..42; no gain.
2026-12-04: exact. `int idx` local for the segment index (36 -> 10: fixes the register rotation from the velocity copy on) and `double dz` for z*z (keeps z on the FPU stack: fld st(0)). Twin-function re-read of car->body per statement made it worse (670).
Logic and branch structure match; still differs in the copy of the car velocity (the original copies the
three words straight from [body+0x1cc..]; we form the address first), the order of the two operator+ argument
leas, z*z kept on the FPU stack (fld st(0)) and the resulting register choices (1 byte shorter).
Chooses the throttle and brake from the distance to the target on the path, the skill and
tuning values and the speed. See docs/behaviour/ai.md.

## 0x49d560 `void AIDriver::FUN_0049d560(int full)`

Finds the path segment closest to the car and stores its index in Player::unk1a7c. With `full` it
scans every segment, otherwise only the next five and the previous one.
2026-12-04 overnight: matched by funnelling every path into one trailing `unk1a7c = bestIndex` (the previous-segment
win assigns bestIndex = previous instead of storing early); VC6 then clones that store per exit as the original.
Earlier tries (separate returns, early-return loops, helpers, empty()/size() splits) kept the exits merged.

## 0x49d720 `AIDriver::FUN_0049d720`

Same calls and EH layout (two Vec3 locals); the original copies each operator- result field by field while it
accumulates the squares (y, z, x order, x*x spilled, sqrt kept on the FPU stack as double) and is 65 bytes longer.
2026-12-04 (AI wave): Vec3::Length() written twice per compare (`if (dir.Length() < best) best = dir.Length();`, the original recomputes the sqrt after the compare) 306 -> 157 differing bytes, 484 -> 555 size; a dummy `float r = best; return r;` tail gives 542 bytes / 153 differing (not kept: steering-only, not exact). Tried ~30 variants: double best/mid temps, float temps (476-525 bytes), ternaries, PV copy for the last step (486), sqrt(sum) spellings, declaration order: none better. The original keeps x*x spilled and reads the last z straight from the operator- result.
2026-12-06 (rung 10): the whole gap is the last block. There the original keeps z as an FPU register value read straight from the operator- result (`fld [eax+8]`, never stored to dir.z) and reuses it in both sqrts (`fld st(1)`), while x/y go through dir; blocks 1-2 already match. `double z = dir.z;` + `if (dir.Length() < best) best = (float)sqrt(dir.y * dir.y + z * z + dir.x * dir.x);` reproduces the true branch exactly (yy, z*z from the register, + xx) but the compare's Length still reloads dir.z and dir.z is still stored (559 bytes, 194). Also tried: fresh PV/Vec3/POD-with-Length locals for the last difference (copy, RVO, copy-ctor, 3-float ctor, field assigns: 486-597 bytes), by-value LenV(PV)/Vec3 helpers (550-597), free helpers in every term order (full sqrt CSE, 506), ternary/early-return/len-local/reference tails, F by reference, no Vec3 dtor, `dir = *point - nearest` with the real Vec3 operator- (identical to now), float z / double z in other places, sqrt of (double)z in compare and/or true branch (508-559). In a mini bench nothing short of a register z reproduces it.
2026-12-08 (iteration 77, Sonnet, ~20 compiles): member-length struct (AiDir::LengthYZX/ZYX), last block via PV temp / const PV& temp / SubV in place of nearest with a `float z` and different sqrt term trees (sqrt CSE'd: 486-541 bytes, 201-236 differing), reading z from the temp for the compare only, local len0 (559/369): none beat 555 bytes / 157 differing. Term order z,y,x vs y,z,x is canonicalised.
2026-12-08 (rung 2): EXACT with ScenePoint dir/nearest and ((Vec3*)&dir)->Length() (was PV/Vec3: 555 bytes); SLen/SquaredLength spellings CSE the sqrt (468 bytes).

## 0x49d970 (exact 2026-12-22, iteration 305)

```
// Now 2612 vs 2631 bytes (2026-12-09 iteration 119 line below). Older note:
// 2560 vs 2631 bytes; logic complete (racing-line target: spline point, look-ahead point, lateral target, steer
// inputs unk34/unkc8/unkd4). Differences: stack layout of the Vec3 locals (vel/fwd/vel2 at +0xb0/+0xa4/+0x88 in the
// original), the original copies only x and z into dir2 and keeps dir.y/dir2.y in the length sums (the build folds the
// zero stores away), and keeps the look-ahead sums in memory instead of the FPU stack.
// Tried 2026-10-30 night: ~50 variants; CopyXZ for dir2 (tail-merges the three operator- calls like the original), volatile k (separate k1) gave 372->319; original keeps phase/k1/acc/dir2 spill slots above pts and car above fwd (frame 0xe8 vs 0xf0) and no declaration order/volatile combination reproduced that layout.
// Tried 2026-11-01 re-pass: 13 variants making dir.y/dir2.y zero stores and the segLen/len2 y terms volatile (keeps the 3-term sums, builds 2520 vs 2631 bytes) all scored 383-415 insns differ vs 319 for the base because the shifted spill layout misaligns the rest; float sum orders (look, segLen z+x+y, len2, dots) match the original.
// 2026-11-16 r29: Sub/Eval call sites already match structurally (only the callee symbol differs); SubV/PV for dir/dir2/unk60/unkc8/unkd4 (all combos), t/len2 reorders, unk48 temps all 145-490 insns vs 144; kept sideways.z negated after the subtract (144 -> 140 insns).
// 2026-12-06 rung 10 (Sonnet, ~55 compiles): 2600 -> 2608 bytes (orig 2631), differing bytes 2113 -> 1631: the blend `m` is now computed in the if arm with the x store in each arm and the z store shared (`m = unk80` in the else), the original's tail-merged shape (the 31-byte shortfall was mostly this); `sideways.x/z = unk48.x/z` copies then `-=` pos (aligns the frame slots with the original: car/pts/vel2 offsets now agree). Not fixed: original keeps sl on the FPU with two dead `fld st(0)` copies and stores t then reloads (all-float/double split/order variants tried, 8 forms), stores f1 after the Eval arg pushes, loads unk80 before lateral.x in the else arm (operand order is canonicalised), copies only unk48.z into sideways (a `float sx` local for the x difference breaks the frame alignment; reusing inv/len1/t/u too), k1 in ecx not ebx (non-volatile/index+1/k+1 forms are far worse), statement order of f1/len2/spline stores (6 permutations, current best).
// 2026-12-08 steering cleanup: removed `int* pk = &k` + volatile k1 read (k1 gone, next = At(k + 1)), the volatile .y reads in the dir/dir2 squared lengths and the u34 dot; plain code 2608 -> 2572 bytes, 1631 -> 1777 differing bytes (the steering bought ~146 bytes and 36 of size). Tried: single-expression sums, x,z,y order, k1 = index + 1 / declared earlier, AiLenSq/AiDot helpers (1781): no change. Follow-up (~25 compiles): the volatile .y reads only mattered because VC6 folds y*y once it has seen dir.y = 0 (the original keeps all three products); AiVec3 with converting ctor/operator= and a LenSq() member (1780), dir.y/dir2.y zeros read from DAT_004e134c (1825-1856, worse), k1 declared after acc (1779) all fail to defeat the fold; dropping the dir.y = 0 stores gives 1742 but changes behaviour, so not kept.
// 2026-12-08 (ScenePoint lever, Sonnet, ~55 compiles): dir/dir2/vel/fwd/vel2/sideways and the unk60/unkc8/unkd4 differences now go through ScenePoint::operator- (0x414330): call targets match the original except one extra call in the loop switch (the original tail-merges all three dir2 calls, ours merges two) and SplineCoefficients::Eval vs PathSpline::Eval (symbol only); `index` is advanced in the loop instead of a copy `k` (insdiff --norm 553 -> 340 lines, 2572 -> 2580 bytes, differing bytes 1777 -> 1847); unkc8 reads player->car->body like unkd4. Tried without gain: Step/StepXZ forceinline helpers (13 calls, +40..70 bytes), u0/u1 pointer locals for the shared lea (no CSE into ebx), switch case orders/default/y zeros inside cases, k1 variable forms (k1 = k+1, k1++, early/late; 800+ lines or no change), DAT_004e134c for sideways.y/unk48.y/unkc8.y/unkd4.y (+16..32 bytes, same lines), ScenePoint for lateral/sideways/vel/fwd/vel2 (identical output). Left: loop dir2 tail merge, shared `lea ebx` CSE of the seg pointer, the 3-term y sums for segLen/len2/u34 (VC6 folds y*y), original keeps k1 in memory.
// 2026-12-09 (Opus, from 0x49e3d0): `sideways.y = inv2 * sideways.y` keeps the sideways.y*forward.y term (a component scaled after its zero store is folded only after constant propagation, so it is stored as 0 but not known as 0): 2580 -> 2596 bytes, 1855 -> 1847 differing, insdiff 247 -> 245. The dir/dir2 y*y terms after the loop are a different case (no scale between the zero and the use; not solved).
// 2026-12-09 (iteration 119, rung 3b, Sonnet, ~68 compiles): 2596 -> 2612 bytes (orig 2631), differing 1847 -> 1309, insdiff --norm 245 -> 100 lines. Register-candidate lever: the original keeps `index` (and path, phase, k1, acc) in memory with ebx free, so the `&seg->unk28[n]` lea is CSE'd into ebx in both dir/dir2 switches and the loop (the single dir2 tail merge and 19+ bytes of size gap); ours gave ebx to `index`. At(owner->unk1a7c) / At(owner->unk1a7c + 1) read the member instead of a local (as 0x49e3d0 does) and `int index = owner->unk1a7c` is a second read right before `phase` (the original stores index there, after the car loads): index is no longer a register candidate. `int k1 = index + 1` after the dir.y/dir2.y zero stores (the original stores k1 after them). Tried without gain: seg2 = At(k1 + 1) (path takes ebx, 2616/554), dir2 declared before pts/at the top (slot layout does not follow declaration order; frame 0xe0 vs 0xe8, dir2 after acc instead of before pts), chained dir2.y = dir.y = 0, AiVec3 dir/dir2 with LengthXZY(), pointer/reference reads of dir for the sums, vel2 assignment permutations (5), look declared before vel/vel2/body, lateral/sideways double temps (lx/lz/sz, 6 forms), unk80/unk11c operand swaps (canonicalised), the unk48->sideways copy forms (z int copy, x = unk48.x - pos.x: 2596/113), t as `double over`/two-step (b: 1284 bytes, 2620, one dead copy instead of the original's two). Leads: (1) the y*y terms of sl and len2 (original keeps all three products; ours folds them once dir.y = 0 is stored): `*(int*)&dir.y = 0` keeps them (2608 bytes) but VC6 then shares one `xor ecx,ecx` for the int zeros (original: separate immediates) and the frame/order gets worse (1668 bytes, 462 lines), so it is not kept; (2) the else arm of u: `double segLenD = segLen; u2 = (u - 1.0f) * segLenD` reproduces the original's `fld segLen; fxch; fsub 1.0; fmul st,st(1); fxch; fstp st(0)` (insdiff 100 -> 86, 2620 bytes, 1323) but is a steering duplicate, so not kept; (3) frame: original dir2 sits right after index (before pts) and the frame is 8 bytes larger.
// 2026-12-13 (iteration 137, rung 3b, ~8 compiles): unchanged 2612 / 1309 / insdiff --norm 100. Tried without gain: dir/dir2 declaration order, index/phase order, spare 8-byte locals before pts or after w (dropped as unused, no frame change), sl as one expression x,z,y (179 insns raw, same bytes), seg2 = At(index + 2) moved after segLen (2620 bytes, worse). Left: unchanged leads (y*y terms of sl/len2 folded, frame 8 bytes, k1 in memory).
// 2026-12-14 (iteration 146, rung 3b, ~35 compiles): vel2 = struct copy of body->velocity (`*(Vec3*)&body->vel`, int moves like the original), fwd kept as x,z,y member stores (a struct copy of fwd is worse: x,y,z order): insdiff --norm 100 -> 94, differing 1309 -> 1287, size 2612 unchanged; everything before the sl sum now matches. Tried without gain: vel2/fwd/vel ctor forms (2576-2604 bytes, 227+ lines), do-while loop shape (identical), unkd4 = AsSlot(operator- result) Vec3Slot struct assign (89 lines but 2608 bytes, 1289 differing, extra lea base for the stores; unkc8/unk60 the same way worse), sl as float segLen only (101), sideways = unk48 struct copies (102-108), lateral store order, unk48.y late, unk28/seg2/k1 placement, spline t store order (no change). Left: y*y terms of sl/len2 (the same fold also keeps dir2 below pts/w in the frame), sl dups before t.
// Merge review 2026-12-14 (iteration 146): `Vec3 vel2 = *(Vec3*)&body->vel;` kept as the file's existing float[3]-as-Vec3 view idiom (26 such casts here); the clean fix is typing CarBody::velocity as a 3-float struct in the shared headers (about 30 uses, not done).
// 2026-12-14 (iteration 146, rung 3b, ~35 compiles): vel2 = struct copy of body->velocity (`*(Vec3*)body->velocity`, int moves like the original), fwd kept as x,z,y member stores (a struct copy of fwd is worse: x,y,z order): insdiff --norm 100 -> 94, differing 1309 -> 1287, size 2612 unchanged; everything before the sl sum now matches. Tried without gain: vel2/fwd/vel ctor forms (2576-2604 bytes, 227+ lines), do-while loop shape (identical), unkd4 = AsSlot(operator- result) Vec3Slot struct assign (89 lines but 2608 bytes, 1289 differing, extra lea base for the stores; unkc8/unk60 the same way worse), sl as float segLen only (101), sideways = unk48 struct copies (102-108), lateral store order, unk48.y late, unk28/seg2/k1 placement, spline t store order (no change). Left: y*y terms of sl/len2 (the same fold also keeps dir2 below pts/w in the frame), sl dups before t.
// Merge review 2026-12-14 (iteration 146): `Vec3 vel2 = *(Vec3*)body->velocity;` kept as the file's existing float[3]-as-Vec3 view idiom (26 such casts here); the clean fix is typing CarBody::velocity as a 3-float struct in the shared headers (about 30 uses, not done).
// 2026-12-14 (iteration 179): the two lines above refer to the CarBody `velocity` float[3] used through casts; since the single CarBody definition (include/unk_41b9e0.h) the member is typed (`vel`), the code was edited accordingly.
// 2026-12-14 (iteration 155, rung 3b, ~34 compiles): u2 as one expression `(u - 1.0f) * segLen * f2` (same association): 2612 -> 2616 bytes (orig 2631), insdiff --norm 94 -> 92, differing 1287 -> 1319 (the 4-byte shift moves later code; the else arm now only differs in scheduling). Tried without gain: the join fold of the y*y terms is the whole size gap (-10 bytes each in sl and len2): it only breaks when ONE path stores y as an int (`*(int*)&dir.y = 0` in the loop alone keeps both sums, insdiff 99, but VC6 shares one `xor ecx,ecx` for the two int zeros where the original has immediates; volatile float, float*, forceinline ZeroY, zeros placed after acc/ls0, no zero on either path: all fold or worse); CopyXZ for the pre-loop dir2 (identical), lateral.z via double (identical), else-arm unk48.x operand orders/`m = unk80` first/pointer read (canonicalised or 123 lines), SetV in x,z,y order for unkc8 (identical), sideways.x = unk48.x - pos.x with z copied (2604/104: z stays on the FPU via fst, original int-copies it), `double segLen` (QWORD spill, 1881), (u-1)*(segLen*f2) (2620/1292/92, re-association), 1-3 initialised unused locals (lever s: no effect). Left: y*y terms, t dups (`fld st(0); fld st(1)`, fstp+fld before the compare), lateral.z fst vs fstp+fld, sideways z int copy, unkc8 store order x,z,y.
// 2026-12-14 merge review: kept the one-expression u2 (same association as the two statements): size 2612 -> 2616 toward 2631, insdiff 94 -> 92; differing bytes 1287 -> 1319 only from the 4-byte shift. The loop-only int pun on dir.y/dir2.y (y*y terms back) is steering and was not kept.
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at the lateral/sideways lengths (963, 982) kept (1319 -> 1318); at 880/931 neutral; in the shared AiVec3 helpers 49e3d0 gets worse (1526 -> 2332).
// 2026-12-18 (iteration 271): named UpdateLookAheadTarget (previous line `float AIDriver::FUN_0049d970()`: commit da8e196). Evidence: ComputeSteer
// 0x49c100 calls it between UpdatePathTarget and ProportionalSteer (0x49d950), which steers by (unk110 - steerOffset); it walks the
// path pieces from the current one (phase unkc0) until their summed length reaches look = forward speed * 1.43 + 1 (at least 5, at
// most 36 while unk170), stores that segment (unk17c: FUN_0049d060 brakes when its curve value unk14 exceeds 70), evaluates the
// racing line there (unk140) and 1.25 further (unk14c), offsets the target sideways by the path width (unk48) and sets steerOffset
// to the heading's component along the unit perpendicular of (target - car). Its float result (0) is discarded.
// 2026-12-18 (iteration 271, ~35 compiles): 2616 bytes, 1318 -> 1312 differing, raw insdiff 348 -> 340 -/+ lines. Kept: the PathSpline view
// of unk134 retired (a typed `Vec3Slot* spline = &unk134` with Vec3Slot::Spline: identical bytes; through the member directly 2632 B / 1321, the
// original keeps &unk134 in ebp for the stores and the calls); no-op casts dropped (`*(float*)&seg->a->offset` etc. on float members, 8 lines;
// previous text: commit da8e196); vel2's length written out (`sqrt(x*x + y*y + z*z)` gives the original's z, y, x loads, the inline
// Vec3::Length x, z, y; 1318 -> 1312; the other five term orders 1316-1318, SquaredLength 1318). Probe: 1-7 and 9 typedefs before the function
// (symbol count): no change at all, so the remaining hunks are not a symbol-count tie. Finding: the frame differs only by dir2's place (the
// original puts its 12 bytes before pts, ours after acc: pts / w / acc 12 bytes lower); dir2 (and dir) gain weight in the original from the
// unfolded y*y reads of sl / len2, so the y*y fold is the one cause of both the size gap and the frame shift. Note: the original's last dir.y
// zero store and the sl read are separated by the At(index + 2) call; an address-taken dir would be reloaded there (not found in source).
// 2026-12-19 (iteration 276, ~25 compiles): no kept change (2616 B, 1312 differing). Finding: the original's loop is not the inverted
// while VC6 makes of ours: its bottom test `jne 0x49dc54` jumps back to the header test (fld acc; fcomp look; je exit), which the pre-loop
// path also falls into; ours jumps past it to the body (0x49dc67). So in the original the header test is a real loop header joined by
// the back edge, and the post-loop block is reached from it: with constant propagation that does not iterate over the back edge, dir.y /
// dir2.y are unknown there, which would keep the y*y terms of sl / len2 (ours: exits only from the pre-loop test and the bottom, both
// after a zero store). Every loop spelling tried is threaded to the body the same way (identical bytes): `for (;;) { if (!(acc < look))
// break; ...}`, an extra `if (acc >= look) break;` at the bottom, `if (acc < look) continue; break;`, a label + `if (acc < look) goto`.
// Also identical (y*y still folded): `dir[1]` (Vec3::operator[]) for the zero stores and the sl / len2 reads, `dir2.y = dir.y` in the
// loop, a Vec3Slot view of dir for the sl read, dir / dir2 as Vec3Slot with whole-struct copies (probe; the y terms stay folded, only the
// frame moves), 40 / 200 extra float locals before dir (probe: not a candidate-count limit). `#pragma optimize("g", off)`: 4626 B (no).
// `(segLen - (acc - look)) / sl` (1283 / 342) reads the rounded segLen back from memory: a different computation, not kept. The int pun
// on dir.y in the loop alone keeps both sums but shares an `xor ecx,ecx` with dir2.y's zero (original: immediates).
// Also tried: the bottom test on the value of the assignment, `if ((acc += len) >= look) break;` (in the while and in `for (;;)`
// with a header `if (acc >= look) break;`): VC6 keeps that test AND adds its own copy of the header test jumping to the body (2628 B,
// 1543 / 654), y*y still folded; a volatile read of acc in the while condition: identical (the copy at the bottom compares the x87 value).
// 2026-12-20 (iteration 281, ~45 compiles): 1312 -> 406 differing, raw insdiff -/+ lines 340 -> 64; match.py's built size 2616 ->
// 2656 counts the switch table: the code up to `ret` is 2597 -> 2638 B (original 2631). The first 560 instructions are now the
// original's; EH: states 3 / 8 at the original's frame offsets (left: a hint on the never-referenced `unused` Vec3Slot, no bytes).
// (1) Loop: a bool-valued header (`while ((bool)(acc < look))`) is not rotated by VC6 (a plain relational header is copied to the
// bottom and the back edge threaded into the body, as every spelling of iteration 276 was), and the bottom's own `if (acc >= look)
// break;` becomes the original's `fst acc; fcomp look; jne header` (1312 -> 1251, raw 340 -> 114). Without the bottom break the bool
// header gives `fstp acc; jmp header` (1647); the bottom break with a plain header gives three tests (iteration 276). With the post-loop
// block reached from the real header, the y*y terms of the length sums are kept and dir2 takes the original's slot (0x2c): the
// iteration 271 / 276 diagnosis confirmed. Identical bytes: `(acc < look) != 0`, `acc < look ? true : false`, an inline `bool
// Short(float, float)`; not it: `while (look > acc)` (rotated, 1331), `while (!(acc >= look))` + bottom break (rotated, 1312), a `bool
// more` flag (1285 / 345), `for (; acc < look; acc += ..)` (rotated), `do { if (!(acc < look)) break; ... } while (acc < look)`
// (rotated), the same do-while with the bottom test on `(acc += ..) < look` (1543: VC6 adds its own header copy). The `(bool)` is a
// stand-in: the original's header was some non-plain condition (its spelling is unknown); flagged for review. (2) Behaviour fix: u2's
// product parenthesised (VC6 had re-associated it). (3) The piece length as LenZXY(dir) at each use (t, f1, u2: one CSE, the original's
// x87 copies and segLen slot; 1250 -> 422, raw 115 -> 78), LenZXY for dir2 / lateral / sideways too (the original's z, x, y order at
// all four; it also restores m's operand order). (4) sideways through CopyXZ / SubXZ (Vec3Slot forms): the original's z int copy,
// x from the member and the &position pointer (422 -> 406, raw 78 -> 64; CopyXZ alone 65). Tried, no gain: `(segLen * (u - 1.0f)) *
// f2` / `f2 * ((u - 1.0f) * segLen)` (1250), unparenthesised `segLen * (u - 1.0f) * f2` (re-associated, 1251); `unk11c * pathWidth`
// (canonicalised); sl as float (1288; float sl + segLen = sl: 1287), `float segLen = sqrt; double sl = segLen` (identical), `double
// over = acc - look` (1259: one copy, the original has two), an inline Fraction(double, double) for t (identical: parameters are
// propagated), a double-returning LenZXY with segLen kept (556 / 100: the copies right, not the u2 arm), the double LenZXY with no
// segLen (1876: the CSE spills as a QWORD, frame shifts); sideways = unk48 struct copy (958 / 155 lines), sideways.x = unk48.x - pos.x
// with z copied first (134 lines), `const Vec3& pos` for the subtracts (369 / 82 lines), SubXZ alone (82 lines); lateral through a
// PerpXZ(d, s) helper (444 / 78), `lateral.y = 0` first (identical), z before x (448 / 102). Left: lateral.z kept by `fst` and squared
// against its memory copy in the original (ours fstp + fld: the +7 bytes), the u2 arm's fxch / fstp st(0) after the f2 multiply,
// pathWidth * lateral.x load order in the else arm, unkc8 / unkd4 copy registers, the epilogue's `pop edi` placement.
// 2026-12-20 (iteration 283, ~20 compiles): 2656 / 406 -> 2648 / 84 differing (match.py size now the original's; code to `ret` 2631 B),
// raw insdiff -/+ lines 64 -> 52; x87check 0 differing events. Kept: `lateral.y = 0; unk48.y = 0;` before lateral.x / z: the lateral.z
// store then directly precedes its read in LenZXY and VC6 keeps it (`fst; fmul [z]`, the original's; the +7 bytes and the u2-arm shift).
// unk48.y moved alone (before lateral.x) is not it (450). Tried, no gain: `lateral.x * pathWidth` / `m = pathWidth` first in the else arm
// (canonicalised / 313), u2 as two statements `u2 = (u - 1) * len; u2 *= f2` and `f2 * (...)` (identical), a SetPowers(spline, t) helper
// for the arms (535), SetXZY / a temp Vec3 / SubV for unkc8 (84 / 314 / 128), `unkd4 = ...` through Vec3::operator= (identical),
// `return DAT_004e134c` (2197: the global is CSE'd from the t test), 1-8 typedefs before the function (identical: no symbol-count tie).
// Left: the u2 arm pops the length copy after the f2 multiply (original before it), `pathWidth * lateral.x` loads lateral.x first
// (the original pathWidth; UpdatePredictedTarget has the same else-arm hunk), the unkc8 / unkd4 address chain is a register rotation
// (car eax -> ecx, body ecx -> edx, temp edx -> eax; UpdatePredictedTarget's identical SetV lines match), the epilogue fld placement.
// 2026-12-21 (iteration 284, AI vector types): 2648 / 84 unchanged (bytes and relocation targets identical) with sideways / lateral /
// unused as Vec3 (were Vec3Slot), the members' casts retired, dir / dir2 spelled Vec3 and the Vec3Slot overloads of LenZXY / CopyXZ gone.
// 2026-12-21 (iteration 285, ~25 compiles): 2648 / 84 unchanged (raw insdiff 52), nothing kept. u2 arm (pop of the length copy after
// the f2 multiply): `(LenZXY(dir) * (u - 1.0f)) * f2`, `f2 * (...)`, `(float)((u - 1.0f) * LenZXY(dir)) * f2`, a float or double `len`
// local in the arm: identical (double len 88); `(double)LenZXY(dir)` in the product 2640 B / 554, cast back to float 2652 / 553 (the
// arm's pop moves to the original's place but adds `fld st(1); fmulp` and flips the if arm's pathWidth * unk11c order: the operand
// tie-break is count-sensitive here); the f2 quotient inline (a different association, 265). Else arm (`pathWidth * lateral.x` loads
// lateral.x): `unk140.x + pathWidth * lateral.x`, `lateral.x *= inv` normalise: identical; `m = pathWidth` first 2644 / 327; 1 unused
// initialised int (probe, lever s): identical, 2-3: 2656 / 407; `(&pathOffset)[1]` probe: identical (folded to the same tree). unkc8 /
// unkd4 (the original stores the first copy x, z, y and rotates eax / ecx / edx the other way): `unkc8 = ...` and both through Vec3's
// operator=: identical (not kept: operator= is a header lead to retire). Epilogue fld: pts / w and the body in an inner block ending
// before `return 0.0f` (probe): identical. Left as before: the four hunks.
// 2026-12-22 (iteration 298, ~45 compiles, operand-order rule of NOTES iterations 293 / 295): 2648 / 84 unchanged, nothing kept.
// Else arm (`pathWidth * lateral.x` loads lateral.x; the original pathWidth): the rule ranks the frame leaf lateral.x above the
// this-leaf pathWidth, so the original read pathWidth THERE through an inline function: probe `WidthOf(this) * lateral.x` with a
// file-local `inline float WidthOf(const AIDriver* d) { return d->pathWidth; }` gives the original's `fld [esi+0x80]; fmul
// lateral.x` (84 -> 77, raw 52 -> 48), the m reload unchanged. Not kept: a one-use helper for one arm is steering (no exact
// result); all three reads through it 2644 / 374 (m becomes register-held); lateral[0] everywhere (inline-only lateral.x ranks
// higher still: 2644 / 408); `(m = pathWidth) * lateral.x` (f-form, m held: 2632 / 325). Header lead: an inline accessor of
// pathWidth on AIDriver (UpdatePredictedTarget's else arm has the same pathWidth-first adds). If arm `pathWidth * unk11c`: a tie
// on redundant float parentheses (NOTES 297): + 0 / 1 pairs (look line, f1 line, lateral.x scale) right, + 2 / 3 flip (period 4
// at f1: 1..7 pairs = 77 81 81 77 77 81 81). u2 arm pop: 7 spellings (two statements, `*=`, f2 first, float temp, len first,
// predeclared u2, double L) identical or worse, and paren pairs at look / t / f1 / ls0 / LenZXY (window lever) never move it.
// unkc8 / unkd4 registers: one eax / ecx / edx round-robin chain (the call's copy registers follow the last register handed
// out before it); pairs in the tail block (unk48.z line 1..8, inv2, u34, lateral.z) move only the last block's schedule (the
// epilogue fld lands at the original's place with 1 or 7 pairs), never the chain. Left: the four hunks.
// 2026-12-22 (iteration 299, header accessor, not kept): `float PathWidth() const { return pathWidth; }` on AIDriver at every read of
// the file (3 here, 3 in UpdatePredictedTarget): 84 -> 374 (2644 B): an inline-only read is loaded at the head of its block, so
// the if arm's `PathWidth() * unk11c` read is hoisted above the `je` with the else arm's and m is register-held (no reload after
// the unk48.x store). Per read: if arm direct + else arm through it = 77 (the m read either way); if arm through it alone 357.
// Blend spellings in the arm (operand swaps, parentheses: all 374). `const float& PathWidth()`: identical to direct (84). A
// two-use member `BlendedWidth()` for the (1 - unk11c) * unk88 + pathWidth * unk11c of both functions + PathWidth() at the else
// reads: 77 here (the original's else arm; the blend reads stay in order), but UpdatePredictedTarget 1330 -> 1357 at best (its
// note), so not kept. A setter for the writes: 77 / 1547. Left: the u2 pop, the unkc8 / unkd4 register chain, the epilogue fld.
// 2026-12-22 (iteration 304, scheduler rules): 27 -> 18 differing, natural code; the epilogue hunk is gone. VC6 schedules windows of 81 instructions, x87
// copies without code included. The original's last window ends at `mov fs:0`, so the block before it holds no such copy: the length without
// the y term (-1) and the dot as one expression (-2). The dot then needs sideways.y numbered after x / z: y = 0 after the rotation.
// Left: the u2 pop, and `pathWidth * lateral.x` (operand sort: pathWidth, key 18007, sorts second; key of lateral.x not read).
```

## 0x49e3d0 AIDriver::UpdatePredictedTarget (exact 2026-12-23, iteration 317)

```
// 2026-12-23 (iteration 316): SegmentIndex() (top of the file) at every plain read of the segment index in this file (the exact functions here stay exact with it). It changes only this
// function: the integer registers from the segment loop on are now the original's (raw insdiff 480 -> 95 lines, x87check 0 of 106; 3592 -> 3590 of 3592 bytes, so the
// positional count goes 1330 -> 1476). Left: x87 load order (the n squares, the LengthXZ sites, some +=). Previous lines: commit 75ebb745.
// 2026-12-23 (iteration 313, lead only, code unchanged): the first register difference is in the segment-advance loop (`mov eax,
// [ecx+0x1a7c]; lea edx`, ours edx / eax), the scratch rotor one take off from there on. HorizontalLength(v2) in the two arm
// conditions (the original's x*x then z*z through st) makes arm 3's condition block equal but leaves 3588 bytes: not kept.
// Also without gain: `v += p` for the arm adds (3594), HorizontalLength at single length sites, `n.x *= kN`.
// 3680 vs 3592 bytes; logic complete (control flow, calls and constants checked against the disassembly; not tuned). Finds the AiSegment the car is on from the p 1.43 s
// ahead of it, evaluates the racing line (Catmull-Rom through the segment's nodes/corner points) at the car and 1.25
// units ahead, offsets the p sideways by the road width and derives the steering offset (unk34).
// Tried 2026-11-01 re-pass: lazy dist2 sqrt inside the && compares and 0.0f read as DAT_004e134c for v0/v1/v2/gap/unk14c .y (787->698 insns, 3502->3543 bytes vs 3592); ~30 variants (other .y sites, p.y, unk28, dist order, local pointer/declaration order) no better; still differs: original keeps player in edi/path in ebp (ours ebp/ebx) so the whole register allocation and several fst/fstp reloads of the n/v components differ.
// Pass 2026-11-13: 720 -> 594 insns differ (3545 -> 3532 bytes vs 3592): u0/u1 as #define expressions not locals (-55), body cached via CarBody* + int-copied velocity, p.y=0 in the cap branch, v0.y/v1.y literal 0.0f at two sites, t2<=1 branch order in cases 1-2. Not fixed: player/index register split (index reloaded from player->unk1a7c; orig keeps it in ebx), x87 preloads in dist0/dist1 Length.
// Pass 2026-11-16 (L1): 594 -> 564 insns differ (3532 -> 3537 bytes vs 3592): case-3 t2<=1 as the if arm with unk14c.y=0 only in the t2>1 arm (orig jumps over the store), .y zeros as immediates at v1 init/gap/unk14c, v1 init y via DAT, separate lenN/kN for the final normalisation. Ctor forms of v0/v1/v2/gap, pair flips of the other .y sites: worse.
// 2026-12-05 (math.h f-wrapper sweep): 2797 -> 2789 bytes (3537 vs 3592), 839 -> 837 insdiff lines: `sqrtf` at two of twelve sites (the 1074/1110 lengths); the other ten singles were neutral or worse.
// 2026-12-06 (rung 10, Sonnet, ~80 compiles): 3537 -> 3601 bytes (orig 3592), differing bytes 2789 -> 2307, register-normalised diff lines 1081 -> 457. Levers that worked: `v.y = 0.0f` stored AFTER v.z (the scheduler hoists the immediate; it also kills the fst CSE of z, so the original's fstp z / fld z reload appears: v0/v1/v2 init, gap), v0/v1 post-SubV y as literal 0.0f; dist0/dist1 as `double y,z` locals with `sqrt((z*z + y*y) + x*x)` (the original's fld y; fld z; fld st(0)... preloads, fstp st(2) leaving the result on the FPU); Len2D(x, double z) for the lazy dist2 compares (fld z; fld x; fmul x; fld st(1)); `double zero = DAT_004e134c` shared by v2.y and gap.y (zero kept in st(0) like the original's fld/fst); `float xx = p.x*p.x` before p.y/p.z are read (fld x scheduled before the int copies); `Car* car` after `unk28 = 0`; side: `float sx` + `double sz = -unk60.x` (squares from the FPU copies, side.z fst); `double width` (the original keeps width in st(0) for both arm stores, pop at arm end); n: `float px = n.x; n.x = n.z; double nz = -px` same shape; unk60/unkc8/unkd4 via SetV(Vec3-minus) with player->car->body re-read for each. Not fixed: the speed-cap arm (original keeps k in st(0) and pops at the merge: float/double k, local outside the if, `speed = cap/speed` all give fmul-consuming + jmp; double speed breaks the fcom), case-body nl/n copies (original copies n y/z twice, by-value PV sum 3635 bytes), v0.x/z + p operand order (compiler canonicalises), zero reused for later .y stores (3573-3593 bytes, worse).
// 2026-12-06 (merge review): the double field reads (dist0/dist1), `double zero` holder, Len2D double parameter and double sz/nz/width temps were dropped as steering for a partial gain; merged without them: 3568 bytes (orig 3592), 2789 -> 2525 differing, insdiff --norm 839 -> 781 changed lines. The agent's full version (2307 bytes, 3601) used them.
// 2026-12-08 (rung 10, Opus, ~105 compiles): 2525 -> 2258 differing (3568 -> 3537 bytes vs 3592), insdiff --norm 779 -> 733 lines, raw diff 967 -> 733; typed only. Worked: the later .y zeros read DAT_004e134c (the .rdata 0.0f; VC6 CSEs the global load and holds it in st(0) from v2.y through every case like the original's fld/fst, no holder variable needed); dist0/dist1 as repeated member calls in the conditions (`v0.LengthXZY() < v1.LengthXZY() && v0.LengthXZY() < ...`: a CSE'd inline member keeps y/z on the x87 stack, `fld y; fld z; fld st(0)...`, a named dist local or a free/static helper does not) with the original's x,z,y term order, which matches dist0 and dist1 exactly; a file-local `AiVec3 : Vec3` with LengthXZY()/LengthXZ() members for the vectors (same members added to Vec3 in unk_481390.h changed SaveGame::LoadSlot and SnowFall::SnowFall elsewhere, so they stay local); LengthXZ() for every 2D length (side and n normalise now exact: `fst side.z; fld st(1); fmul st,st(2)`), n swap as `px = n.x; n.x = n.z; n.z = -px`; AiSpline (now a Vec3Slot with an inline Set(t): unk134 goes through ebx as in the original; Spline replaces the duplicate Eval declaration); typed unk2c/unk24/unk80/unkec; case 3 `v2.y = p.y` int copy; the two volatiles removed. Hypotheses that failed: float locals/accessors/by-value PV or scalar helpers for y,z (VC6 copy-propagates plain float copies of stack memory; only conversions or member-call CSEs survive), zyx-order free Length, ScaleXZ member / CSE'd `cap / speed` / LengthXZ in the speed test (k still consumed by `fmul [p.z]` + jmp), width written twice (identical code). `double width` reproduces the original arm exactly (`fld side.x; fmul st,st(1)`, pop at the end, no tail merge) and so does a QWORD `1.0` (wrong constant), so width and k are double-held in the original. Left: speed-cap arm, width arm, case-body n copies (original fld's n.y and spills y/z to two temps in z,y order), lazy v2 compare consumes z (`fmulp`; original keeps it, `fstp st(1)`), n.y*forward.y term folded without the volatile (original reloads n.y), frame slots (n at -132 vs -124, len0/len1 above it).
// 2026-12-09 (rung 2, Opus, ~95 compiles): 3537 -> 3569 bytes (orig 3592), 2258 -> 1731 differing, gnu diff of normalised listings 587 -> 400 (insdiff --norm 683 -> 754: SequenceMatcher pairs the three near-identical arms one arm off, hunks -327,8/+326,227 and -375,224/+593,4). The n.y*forward.y fold: VC6 propagates a stored constant 0 into later reads (0*x folded away), but a component scaled after its zero store (`v.y *= k`, as the original's full-vector normalise/scale does) is folded only after propagation: the store stays `mov [v.y],0` and later reads of v.y are kept; n.y *= kN reproduces the tail, p.y *= k the cap arm's second zero store. `n = unk48` through ScenePoint::operator= (a reference read of this->unk48 is not matched to the earlier unk48.y = 0 store, so n.y - pos.y is computed as in the original); the arms' n = u0 - a etc. through ScenePoint::operator- (0x414330; restores the frame slots the copy moved); AiVec3 now derives from ScenePoint, p is a ScenePoint (operator* 0x40b0c0 / operator+ 0x419f00 as called). Tried without gain: v0/v1/v2 = n - p instead of SubV (1740), cap-arm statement orders and k*p forms (k still consumed), lenN inlined, pz swap form. Left: speed-cap/width arms (k/width kept on the FPU), case-body n copies, frame slots.
// 2026-12-09 (iteration 120, rung 3b, ~40 compiles): 3569 -> 3573 bytes (orig 3592), 1731 -> 1633 differing, insdiff --norm 754 -> 86 (the old figure was mostly SequenceMatcher pairing arms one off). Kept: the next-segment index in a named local before the cur/next shuffle (`int following = player->unk1a7c + i + 2;` then At(following): the three arms line up again, -98 bytes differing) and unk48.y = 0 written after side.y (4 bytes closer). Tried without gain: p.z/p.y order and `k` as double, repeated `p.x * (cap / speed)` (1726 differing, same arm), speed as double (+19 bytes, 2241), `double width` (3580 bytes but 1695 differing, steering), loop as for(;;) with break (2985), index forms i + 2 + unk1a7c (canonicalised), side.y = 0.0f / side stores in other orders, LengthXZ with double/float locals or z-first order (worse), n.LengthXZY() as a local / expanded sqrt in the three term orders (worse). Left: speed-cap arm keeps k on the FPU in the original (fld p.z; fmul st,st(1); pop at the merge), the x87 squares of side/n/v2 (original keeps z live, `fstp st(1)`), arm-1 n term order (ours y,z,x vs original x,z,y) and frame slots one dword off.
// Merge review 2026-12-09: the one-use `following` temp is steering (not exact) and was NOT merged; without it: 3573 bytes, 1667
// differing (was 1731), insdiff --norm 750 (the 86-line figure needs the temp: it re-pairs the three arms).
// 2026-12-14 (iteration 148, rung 3b, ~30 compiles): 3573 -> 3590 bytes (orig 3592), 1667 -> 1523 differing, insdiff --norm 750 -> 725. Kept (natural): `double width` (the original holds it on the FPU for both arm stores: -141 differing) and the unk34 dot as an accumulated sum `u34 = n.y*fy; u34 = n.z*fz + u34; u34 = n.x*fx + u34` (the file's idiom; -3 bytes, -9 lines). No gain: double inv/kN/lenN/speed/k, kN without lenN, 1-4 initialised unused locals (lever s: 3584 bytes/1729 differing, worse), swapped operand spellings in the width/else arms (canonicalised), return forms (0.0f/gap.y/v2.y), total and unk24 term orders.
// Merge review 2026-12-14 (iteration 148): kept `double width` only (the original keeps width on the FPU for both arm stores). The accumulated `float u34` for unk34 was NOT kept: a local only to swap operand order (steering while not exact).
// 2026-12-14 (iteration 159, rung 3b, ~30 compiles): no kept change (3586 of 3592, 1526 differing, insdiff --norm 736). AiSpline::SetD at the nine sp.Set sites: all 3610/2252/810, t sites only 3596/2039/759, t2 arms only 3590/1957/764, else arms only 3590/2054/802 (the original's Set stores are already the plain Set instruction sequence: fld t; fmul t; fst y; fmul t; fstp z, only the scheduling of the next call's argument loads differs, so SetD is not the original shape here). unk34 term permutations (6) are canonicalised; accumulated float u34 3590/1523/727 (steering, not kept); unk80 operand swap / const float& / accumulated store in the else arm unchanged; unk80 in a one-use local m (z line only) 1519/732 (steering). Left: the speed-cap arm (original keeps k in st(0), final fld p.z; fmul st,st(1), pop after the merge; ours fmul consumes k + jmp: +4 bytes), arm tails.
// 2026-12-18 (iteration 271): named UpdatePredictedTarget (previous line `float AIDriver::FUN_0049e3d0()`: commit da8e196). Evidence: AIDriver::Update
// 0x49c020 calls it right before FUN_0049d060 (throttle / brake), which reads the unkd4 (= unk140 - car position) and unk24 it sets;
// the point is the car's position 1.43 s ahead (DAT_00500d00) with the horizontal speed capped at 15 (DAT_00500d08), the segment is
// advanced while the next one is closer to that point (FUN_0049d720), and the racing line is evaluated at it (unk140, unk2c = the
// position along the segment) and 1.25 further (unk14c). Its float result (0) is discarded.
// 2026-12-18 (iteration 271, ~25 compiles): 3586 / 1526 unchanged (raw insdiff 546, --norm 734). Kept: no-op casts dropped
// (`((Vec3*)cur->a)->x`, `((Vec3*)cur->b)->x`, `((Vec3*)&next->control[0])->x` are `cur->a->x`, `cur->b->x`, `next->control[0].x`; 22 lines,
// identical bytes; previous text: commit da8e196). Tried: speed-cap statement orders x,z,y / z,x,y / y,x,z and `speed = cap / speed` with
// x,z,y (1526-1529: the p.y * k fold happens before the allocation, so k is still consumed by the z multiply); 1-16 typedefs before the
// function (symbol count): identical every time, so the eax/ecx/edx rotation from the segment-index sum on is not a symbol-count tie.
// 2026-12-19 (iteration 276, ~6 compiles): no kept change (3586 / 1526). The speed-cap arm: the original keeps ONE value on the x87
// stack on both paths into the merge (speed on the else path, k = cap / speed after the fdivr on the if path) and pops it there, so z's
// multiply cannot consume it (`fld p.z; fmul st,st(1)`); `speed = cap / speed` reusing speed for k, and x, z, y order: identical to
// the k form (consumed + jmp). The register rotation from the segment-index sum on is a consistent eax -> ecx -> edx -> eax renaming
// (scratch choice, LRU-like); `segmentIndex + 2 + i` / `2 + i + segmentIndex`: canonicalised (identical).
// 2026-12-20 (iteration 279, ~4 compiles): behaviour fix: with relocations resolved (x87check --sym --resolve, fsqrt chains compared)
// the three `t /= n.LengthXZY()` divisors add (x + z) + y in the original; VC6 had re-associated ours to (z + y) + x. They call the
// parenthesised AiVec3::LengthXZYGrouped now; the v0 / v1 / v2 lengths keep LengthXZY (their chains already matched; parentheses
// in LengthXZY itself broke them: 2167 differing). 1526 -> 1518 differing (3586 bytes). Left: steerOffset's dot adds (x + z) + y
// where the original adds (y + z) + x, but its y term is 0 * forward.y (n.y = 0): the same value, a tie.
// 2026-12-20 (iteration 281, no compile): checked against the iteration 281 levers of UpdateLookAheadTarget: its do-while already has
// the original's shape (bottom test back to the body top, 0x49e571), x87check --sym --resolve --locals: 1 differing event (the
// steerOffset tie above), its lengths go through AiVec3 helpers already; no new lever applies, still parked.
// 2026-12-20 (iteration 283, ~5 compiles): 3586 / 1518 -> 3590 / 1519 differing (orig 3592), raw insdiff -/+ lines 520 -> 503; x87check
// --sym --resolve --locals 1 regrouped -> 0 differing events. Kept: steerOffset's dot parenthesised (VC6 re-associated it to (z + x) +
// y; the original adds (y + z) + x: the iteration-279 "tie" line above), 1518 -> 1514, raw 512; `n.y = 0` after the swap: the scaled
// n.z is stored and reloaded for the dot as in the original (raw 512 -> 503, +5 positional, size 3586 -> 3590). Tried: `kN = 1 /
// n.LengthXZ()` inline (identical). Left: n's squares (the original keeps z, x on the x87 stack: `fld st(1); fmul st,st(2)` ... `fstp
// st(1)`; ours consumes z, `fld st(0); fmulp`, though side's identical-looking LengthXZ matches), the else arm's pathWidth operand order.
// 2026-12-21 (iteration 284, AI vector types): 3590 / 1519 unchanged (bytes and relocation targets identical) with the casts retired
// (members, control points, AiNode position, the sp / AiSpline view: SetSpline(unk134, t)). Tried, not kept: `v0 = n - p;` (and v1,
// v2) in place of SubV: 3588 / 1738 (SubV through a Vec3 overload was identical here).
// 2026-12-22 (iteration 291, ~25 compiles): 3590 / 1519 -> 3592 / 1339 differing (size now the original's), raw insdiff 503 -> 486 -/+
// lines; x87check --sym --resolve --locals 0 differing events before and after (no regrouped or swapped float expression left).
// Kept: the speed cap as one vector scale, `p *= DAT_00500d08 / speed;` through a new inline AiVec3::operator*=(float) (p is an
// AiVec3 like n and v0; the named k is gone). Same value: x, y, z each times cap / speed. The arm's own bytes are unchanged (k still
// consumed by the z multiply + jmp); the gain is elsewhere: the n normalise squares (`fld st(1); fmul st,st(2)` ... `fstp st(1)`)
// and the three SetSpline t * t loads now come out as in the original. It is a tie, not proof of the spelling: one or two unused
// int locals (diagnostic only) give 1519 / 1738, `v0 += p` (and v1) gives 1519 again, a named `float k = cap / speed; p *= k;` 1519,
// `speed = cap / speed; p *= speed;` 1339 (same as kept). Operator body `x *= k` / `x = k * x` / returning AiVec3&: identical.
// Tried, not kept: `n *= kN` for the n scale (1519); `float kN = 1 / n.LengthXZ()` without lenN (identical); `next = path->At(i +
// player->segmentIndex + 2)` (identical); side declared before n (identical); `p = car->body->vel; p.y = 0;` with an inline
// sqrt (3589 / 2992); `const Vec3& vel = car->body->vel` for body (3591 / 2965); speed as `p.LengthXZ()` without xx (3590 / 1557); no `body` local (car->body read three times: 3597 / 3021,
// but the eax/ecx/edx rotation after the loop then matches the original, so it too is tie-driven). Left: the cap arm (k kept to the
// merge), the v2.LengthXZ compares and arm 3's v2.LengthXZY (original x * x first with z kept on the stack; ours z * z first: same
// value), pathWidth * side operand order in the else arm, the integer register rotation from the loop's segment-index sum on.
// 2026-12-22 (iteration 292, ~70 compiles): no kept change (3592 / 1339). Every x87 difference left is a commutative operand order:
// the cap arm keeps k only because p.z is loaded first (`fld p.z; fmul st,st(1)`), the v2.LengthXZ / arm-3 sites keep z only because
// x * x is evaluated first; plus the eax/ecx/edx rotation. Naming lever (measured): the arms' `v.x = p.x + v.x` load p first (x, z) and
// v first (y) in the original; ours loads v first for all three as long as p.x / p.z are named directly before the arms. `p =
// body->vel; p.y = 0; float speed = p.LengthXZ();` (no xx; body kept: the copy stays at direct offsets [eax+0x1cc..0x1d4]) gives all
// six adds in the original's order, so the original did not name p.x / p.z before the arms; but it loses the top's x * x-first schedule
// and the n-normalise tie: 3590 / 1561 (raw 483); with `float k = cap / speed; p *= k;` the cap arm matches too (3590 / 1557, raw 481,
// register-renamed diff 140 -> 135 lines) but p.x * k flips. Not kept (byte loss; the rest is the tie). Same tie in either family:
// `p.Length()` (y folded), LengthXZ as `z * z + x * x` (canonicalised, identical), speed declared at the top, v0 / v1 += p (1519).
// Tie location: one dead store (int or float, any value) anywhere before arm 1's inner-else SetSpline flips it (1519), two or more
// 1738 at any count up to 48 (not a mod-64 count); after that SetSpline, or an unused uninitialised local, nothing. Arm locals at
// function scope (t / t2, steps): 2571 / 2733. xx removed (`sqrt(p.x * p.x + p.z * p.z)`): 1377, same tie state, only the top's
// x-first schedule lost; copies in z, y, x order give x first but store in that order (1380). `SetSpline(unk134, (t2 - 1) * len0 *
// step1)` for the reused t2: arm 1 only 1339 (raw 488), all three arms 1539. Body-free `p = car->body->vel`: base-pointer copy (2992).
// 2026-12-22 (iteration 294, ~18 compiles): 3592 / 1339 -> 3592 / 1330 differing, raw insdiff 486 -> 480 -/+ lines; x87check --sym
// --resolve --locals 0 differing, --resolve --hidden empty, ehcheck same structure. Kept: `p = body->vel; p.y = 0; speed =
// HorizontalLength(p);` (a statement sum: x * x first without naming p.x / p.z, the one-use xx gone) and the cap as Car::PhysicsStep
// 0x45bc20's `p.x *= (k = cap / speed); p.y = p.y * k; p.z = p.z * k;`: the cap arm and the merge `fstp st(0)` are now the original's
// (AiVec3::operator*= retired). The six arm adds stay v-first (the cap names p.x / p.z before the arms). Finding (not kept, 3590 B):
// the same cap through Vec3::operator[] (`p[0] *= (k = ..); p[1] = p[1] * k; p[2] = p[2] * k;`, or `p[1] *= k`) leaves p's fields
// unnamed: the top, the cap AND all six adds come out as the original's (p, v, p / p, v, p / p, p), but the late-leaf ties at the n
// normalise squares and the v2 length sites flip (3590 / 1514, raw 473): the first spelling found that satisfies top + cap + arms.
// Also measured: free ScaleW(Vec3&, const float& k) for the cap 3592 / 1339, raw 460 (adds and cap z right, cap x loads p.x first);
// AiVec3::operator*=(const float&) 3590 / 1523; the f-form inside a helper with its own k (z consumes k, 3590 / 1527); LengthXZ
// (z * z first, 1561); `a = x*x; c = z*z; sqrt(a + c)` or `(c + a)` (an fxch / fadd form, 3596 / 2900); a member statement length
// (2397 / 2401); AiVec3::LengthXZ itself as statements (3578 / 2666: the CSE'd y / z holds elsewhere are lost); no body local (3591 /
// 2965). The integer rotation after the loop: not changed (tie-driven, iteration 291).
// 2026-12-22 (iteration 299, header accessor, not kept): an inline AIDriver::PathWidth() at the two else-arm reads gives the
// original's pathWidth-first adds, but ANY by-value inline read of pathWidth in this function (one else read, both, the if arm,
// a probe store at the top or the end) flips the late-leaf order of the three n length sums (n.x vs the CSE'd n.z copy at [esp+0x10])
// and the n normalise (3590 / 1496); typedefs before the body do not move it, two dummy int locals do (a temp / IL tie, not a
// symbol count). `const float&` accessor: identical to direct. Restoring n: LengthXZYGrouped as `s = x*x; s += z*z; sqrt(s + y*y)`
// (same association) fixes the three sums, lenN through it (n.y is 0: the y term folds, 3592 B) fixes the normalise, but the
// v2 length site (third arm), the SetSpline stores' schedule in the third arm and the blend's operand order (BlendedWidth member) or
// the epilogue move: best 3592 / 1353 (if arm written out, inconsistent with UpdateLookAheadTarget) / 1357 (BlendedWidth in both);
// the same two length changes without the accessor 1371. Not kept (1330 holds). SetPathWidth() for the writes 1547.
// 2026-12-22 (iteration 305, x87 selection read, ~150 variants compiled): 3592 / 1330 unchanged. The else arm loads side.x / side.z because VC6 puts a named local before a
// memory operand; `(double)pathWidth * side.x` (as in UpdateLookAheadTarget, exact) gives the original's order there, but costs elsewhere (3590 / 1496). With the cap
// through Vec3::operator[] as well: 3590 / 1500, register-masked diff 190 -> 183 lines (180 with LenXZ(n) for lenN, also 1500). Not kept (more differing bytes).
```

## 0x49c130 AIDriver::UpdatePathTarget (exact 2026-12-23, iteration 318)

```
// 2026-12-23 (iteration 318): exact (3882 -> 3877 bytes, 2786 -> 0 differing). Rewritten in the vocabulary of the exact UpdatePredictedTarget: Vec3 operators,
// Vec3::Length(), literals, SegmentIndex(player) at each use, unk134 through SetSpline, one n for every offset from the car. What had held it back:
// the local w (the original reads unk20 back) and the order of the two compared lengths. The two leads about a missing scratch take in arm 1
// (iterations 313, 315) are settled by the same rewrite: C.y / D.y / A.y are the literal 0.0f. Previous lines: commit 66df2da8.
// 2026-12-22 (iteration 312), lead only, code unchanged: the original reads DAT_004e134c once (`fld` at 0x49c34f) and keeps it on the
// x87 stack for C.y, D.y and the branch stores A.y / B.y (`fstp` of st(0) at 0x49c4bd / 0x49c752). Spelling B.y alone as
// DAT_004e134c: raw 568 -> 549 (3884 bytes), not kept (A.y spelled so too moves the branch layout: raw about 960); relocset still differs.
// 2026-12-23 (iteration 313, lead only, code unchanged): with A.y and B.y both DAT_004e134c the constant becomes an x87 web (the
// original's fld / three fstp) and the start and jump order equal the original's: no block moves. The growth of the raw diff
// (3863 bytes) is the block-local scratch rotor: C.y / D.y no longer take eax / ecx, and from arm 1 on the registers are one take
// (mod 3) behind. A diagnosis-only volatile read before the arms test restores them (segment diff 174 -> 158), so the original has
// one more scratch take, probably between the car load and `lea &nearest` in arm 1. B.y alone: 3884 / 2658; not kept (A.y stays 0).
// Target point and lateral offset along the AI path. Logic complete; instruction scheduling and stack slots
// not matched.
// Tried 2026-10-31: ~15 variants (member-wise A/B/C init 809->804, z-first init, reads, scoped/reused n1-n3, flat as floats, CopyXZ for A/B/C, D moved into last arm, dead diff removed); original (frame 0x94 vs our 0xb8, ~46 bytes longer) reloads the A/B/C components from memory for each sqrt and shares slots among the Vec3 temps, which no declaration/scoping change reproduced.
// Tried 2026-11-01 re-pass: dC is computed lazily inside the compares (inline sqrt, original has 2-comp sqrt only on the dA<dB path), 1.0f/0.0f read as DAT_004e1348/DAT_004e134c (C.y, D.y use the global 0, 3 compare/fsub sites), insns 804->777; ~20 more variants (Len2D helper, component reads, shared zero, D field order, double ls for il1-3, q0/q1 placement, total order) did not help or moved size away. Still differs: original reloads A/B/C z from memory (fstp+fld) where we fst, shares zero in st(0) across C.y/D.y, and keeps il sqrt on FPU stack (fdiv st,st(1)).
// Pass 2026-11-13: SetV member-wise copies for unk60/unkc8/unkd4 (+player->car->body for unkd4), unk134.x=t after f2, len1 local before 1/len, lateral x,z,y store order, sideways z before x: insns differ 176->144, size 2540->2588 (orig 2631); open: k1 lives in ebx (orig memory; volatile pk1 read gives 142 but rejected), vel2 spill layout, sl dup (fld st0/st1) before t, Eval arg pushes hoisted above len2.
// Tried 2026-11-01 pm: 0.0/1.0/5.0/36.0 compares as DAT_ globals (no change in insns), double ls for acc and segLen/t (matches the original's FPU-resident sqrt; fixes those sequences), k as plain int with k1 read via a pointer: 319->314; ~30 variants (declaration orders of vel/fwd/vel2/dir/dir2, phase/k, full dir2 copy, dir2.y early) no better; the original has dir/dir2/k below pts/w and acc/phase/k1 above, ours puts dir2 above w and phase low, and it reads dir.y from memory in segLen (ours folds).
// Tried 2026-11-13: q0/q1 locals removed (seg->unk28[i] CSE'd lazily like the original: this/seg registers swap, z read at seg+0x30/0x3c), A/B/C/D y stored after z (C.y init literal 0, DAT_004e134c after SubV), D by members: insns differ 652->411, bytes 3210->2899, size 3802->3819 (orig 3877); original keeps dA/dB on the FPU stack (fst/fxch/fcomp), shares the DAT zero via st(0) for C.y/D.y, and has flat as Vec3 (EH state 6; r2 variant gets size 3868 but scores 433), tail n1/n2/n3/P share one Vec3 slot.
// Pass 2026-11-16: il1-3 divide by the unrounded double sqrt (fdiv st,st(1)): insns differ 411->409, size 3819->3839 (orig 3877); tried zero-register local, player->car->body reload for flat: no gain.
// Pass 2026-12-09 (rung 2, ~61 compiles): tail n1/n2/n3/P share one ScenePoint n (Scale/+=/-=, operator- for unk54 and P), Q an AiPoint copy, unk134 via AiSpline::Set, A.y/B.y reset to the global zero, arm2 copies C.y from the car (original mov), n/flat init interleaved: size 3839->3795, bytes differ 2901->2785, insdiff 318->651 (arms now misalign in SequenceMatcher; gnu diff of listings 314->409). Left: the original keeps n.y*k and n.y*forward.y (VC6 folds them after n.y = 0; only an int-typed store `*(int*)&n.y = 0` reproduces it, steering), dead m store (fst dA / mov dB at [0x68]; m-variable forms are eliminated or add fcompp), dA kept on the FPU stack, n3 fst+dot, unk3c operand order, fxch/fdiv vs fdivr in arms.
// Merge review 2026-12-09: NOT merged (insdiff --norm 318 -> 651, size 3839 -> 3795 of 3877, differing 2901 -> 2785). Lead: the shared ScenePoint n slot (EH state 5), AiSpline::Set for unk134, the A.y/B.y zero resets and arm 2's C.y copy look like the original's shape (masked diff 222 -> 125); the blocker is VC6 folding n.y*k once n.y = 0 (only an int store keeps it, as in 0x49d970/0x49e3d0).
// 2026-12-09 (Opus, from 0x49e3d0): n1/n2/n3 now scale y with x and z (`n1.y *= il1`): VC6 propagates a stored constant 0 into later reads (0*x folded away), but a component scaled after its zero store (`v.y *= k`, as the original's full-vector normalise/scale does) is folded only after propagation: the store stays `mov [v.y],0` and later reads of v.y are kept, so n1.y*w, n2.y*w and the n3.y*forward.y term are real multiplies as in the original; unk3c.y = 0 before the n3 normalise and unk3c.x/z scaled by the just-stored unk78 (the original keeps it in st(0)). 3839 -> 3881 bytes (orig 3877), insdiff --norm 318 -> 292, gnu diff 314 -> 290, differing 2901 -> 2984. Lead: the shared-n form of 2026-12-09 should now be retried (n1.y + unk140.y stays in a register only when n2.y = 0 kills the same variable).
// 2026-12-09 (iteration 116, rung 2b, ~14 compiles): ehmap shows 8 EH states (nearest, A-D, flat, n, Q); flat and the shared tail vector n (n1/n2/n3, y scaled by il) are ScenePoint objects declared together before flat is filled, P and n3 stay POD (PV): state stores 6 (n) and 7 (Q) now sit where the original has them, size 3881 (orig 3877), insdiff --norm 292->288, differing bytes 2984->3114. Variants: n1-only ScenePoint (no flat) 3925/291; flat only 3911/285 (but state 7 at P); flat+PV P/n3 separate n1/n2/n3 3869/301; Q as ScenePoint or built later or inside the if: no gain/worse (297/395). Left: the original keeps n.y*n.y in d1s from memory (mov [n.y],0 late) and has no Q copy at P (P shares the n slot).
// 2026-12-13 (iteration 125, rung 3b, ~58 compiles): AiSpline moved above the function and unk134 set via AiSpline::Set(t) (6 sites), unk54 via SetV(operator-) (SetV declarations moved up beside SubV), d1s/d2s as one-expression sums (x,y,z / x,z,y): insdiff --norm 288 -> 224, size 3881 -> 3838 (orig 3877), differing 3114 -> 3154. Tried without gain: shared-zero as double z0 (chained or per-site C.y/D.y/A.y/B.y: zero then lives on the FPU stack as in the original, but size drops to 3862-3844 and arms misalign, gnu diff 500+; steered `double z0` + chain only gives 262 vs 266), double dA from an inline sqrt (dA stays in st(0) but the compare becomes fld st(1)/fcompp, original dups before dB), local unk140 reference/pointer (224, size 3819), t as double/split divide forms (fdivr vs original fxch+fdiv unchanged), Set through a local AiSpline reference. Left: original zero held in st(0) from C.y through the arms, dA dup + fcomp st(1), unk134 stores through ecx (lea hoisted), ebp zero register for the unk16c/unk30 stores, tail n/P slot sharing.
// Merge review 2026-12-13: merged the AiSpline Set and the SetV(unk54, unk14c - unk140) copy; the d1s/d2s one-expression sums
// were NOT merged (they change the float summation order: y + (x + z) -> (x + y) + z), so the old chained sums stay: 3838 bytes,
// 3151 differing, insdiff --norm 288 -> 234 by the merger's count (224 with the reordered sums).
// 2026-12-14 (iteration 149, rung 3b, ~40 compiles): steered variant (saved as scratch/steered_v3.cpp, NOT kept: one-use temps) gets insdiff --norm 539 -> 502, size 3838 -> 3856, differing 3151 -> 3060: `double la = X.Length(); double lb = NLEN(nearest); t = la / lb;` in the three arms (reproduces the original's `fxch st(1); fdiv st,st(1)` instead of fdivr, 539 -> 517) and a double t^2 in the arms' AiSpline::Set (`double tt = t*t; y = tt; z = t * tt`: original's `fld t; fmul st,st(1)` for z, 517 -> 502; the shared Set cannot change, 0x49e3d0 gets worse). No gain: `C.y = D.y =` chain 542, double z0 zero holder (842+), double dA/dB in any form (501-518), dC local, inline-sqrt dA/dB in x,y,z / x,z,y term orders, il1 as a one-expression `1.0 / sqrt(..)` (543-555), unk134.x/y/z through SetD in the arms 530. Left: zero held in st(0) from C.y through the arms, dA dup + fcomp st(1), unk134 stores through ecx, tail n/P slot sharing.
// 2026-12-14 (iteration 156, rung 3b, ~34 compiles): AiSpline::SetD (t^2 held as a double across the y and z stores, as in 0x49e3d0) in the six arm sites, `double pz = P.z` for lp, `double qy, qz` for the Q norm, `double dA`, d1s/d2s summed z, y, x (n.y is 0 there, so the value is unchanged; the original loads the y term second): size 3838 -> 3872 (orig 3877), differing bytes 3151 -> 3174, insdiff --norm lines (match.py then insdiff, +/- count) 236 -> 214. No gain: NLEND unrounded divisor (268), tail Vec3Slot alias for unk140 (size 3857/3835, insdiff 212/230), Q built inside the if (330), one-expression qs (233), unrounded sqrt for iq (239), double dB (229), double t (590), unk78 operand swap (same), chained unk18 = d1 (same). Left: la/lb fxch+fdiv (needs a one-use double temp), zero held on the FPU stack from C.y, unk140 via ebx, ebp zero register, P/Q slot sharing.
// 2026-12-14 merge review: kept SetD (t^2 used by two stores, as `double width` in 0x49e3d0), double dA (two compares) and the z,y,x d1s/d2s order (the original loads the y term second). Dropped the one-use `double pz` / `double qy, qz` widening copies (steering: 3872 bytes / 3174 / 214 lines, saved as leads/aidriver_49c130_doublecopies_3872.cpp). Kept state: 3838 -> 3850 of 3877, 3151 -> 2728 differing, insdiff 236 -> 217.
// 2026-12-14 (iteration 159) re-review: SetD reverted. In 0x49e3d0 the original's spline stores are exactly the plain Set sequence (SetD there makes every site worse), so the original had one Set; a double twin used only here is a context steer, not the source. Without SetD: 3838 bytes, 3153 differing, insdiff 221 (double dA and the z,y,x sums kept).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at all sites 3153 -> 3159; not kept.
// 2026-12-17 (iteration 258, ~18 compiles): kept: d1/d2 as NLEN(n) and AddV(n, unk140). The original sums the edge distances as
// 2026-12-17 (iteration 258 merge): the replaced lines (the d1/d2 sums and `n.x += unk140.x` ...) are in git commit 0b745fb (iteration 257).
// (z*z + x*x) + y*y (z on the stack, x from its slot, y = n.y + unk140.y kept on the stack: `fld st(2); fmul st,st(3)` last);
// the chained d1s/d2s gave x*x + (y*y + z*z). Same value here (n.y is 0), but NLEN is the original's tree (the 2026-12-14 line's
// `the original loads the y term second` is not what the listing shows). AddV: the original adds unk140 through ebx
// ([ebx], [ebx+4], [ebx+8]); ours read y/z as [edi+0x144]/[edi+0x148] (12 bytes of disp32): 3838 -> 3826 bytes (orig 3877),
// differing 3153 -> 3167, raw insdiff 933 -> 925, --norm 221 -> 227. Tried without gain: dropping `n.y *= il1` (the original
// has no y*il instruction, but that is VC6 folding 0 * il while keeping the y store and the later y*w read; without it 0*w
// folds too: 3806 / 3139 / raw 722 but the y store and multiply vanish, so not kept), ScaleV(n, w) helper (by value, by
// forceinline or inline, k*v or v*k: identical; the original's w param home [esp+0x10] does not appear), ScaleV for il too
// (3838 / 3150 / 933), `unk20 = w = ...` (identical), unk134.x/y/z through ((AiSpline*)&unk134) in the arms (identical; the
// original stores them through the Spline `this` in ecx). Left: w kept on the FPU across the il normalise (original
// `fst [w]; fst unk20` then the k home), x/y spill pattern in the edge blocks, la/lb fxch+fdiv, P/Q tail.
// 2026-12-20 (iteration 282, ~8 compiles): 3167 -> 2887 differing (3826 -> 3870 bytes, orig 3877), raw insdiff -/+ lines 925 -> 919, --norm
// 227 -> 221. Kept: (1) the iteration-281 shared-length lever: dA / dB as `A.Length()` / `B.Length()` written at each use in the two
// conditions (one CSE each) give the original's `fsqrt; fld st(0)` copy of |A|, `fst [dB]`, `fxch st(1); fcomp st(1); fstp st(0)` and
// the else path's `fcomp [dB]` reload: 3167 -> 2652, raw 925 -> 915 (old lines in the #if 0 block at the conditions). (2) Behaviour fix:
// `P.y *= ip` in the P normalise. The original stores the folded 0 * ip into P.y there (`mov [P.y],0` after the 1.0 load) and so keeps
// the P.y * Q.y term of unk30's dot (fmul [P.y]); ours dropped it (VC6 propagated the earlier P.y = 0), which differs when Q.y is inf /
// NaN. x87check --sym --resolve --locals: the unk30 event now equal (91 -> 90 differing events, 0 regrouped). Costs 2652 -> 2887
// differing (positional: +36 bytes, size now 7 short), raw 915 -> 919, --norm 225 -> 221. Not kept: iq = 1 / Q.Length() (Vec3's
// x, y, z order: x87check 1 regrouped, (x + y) + z where the original adds (y + z) + x; raw 913), the parenthesised one-expression
// sqrt((Q.y*Q.y + Q.z*Q.z) + Q.x*Q.x) and a file-local inline LenYZX(Q) (both identical to the chained qs: the original's [z, y]
// x87 holds do not appear). Left: the [esp+0x68] stores of |A| / |B| (the original writes the compared distance to one slot on
// both paths: an inline by-value parameter home? `LongerXZ(const Vec3&, float d)` for the two C-length compares is copy-propagated,
// identical bytes, not kept), the lp / P.z hold, the d1 / d2 tail, Q copy slots.
// 2026-12-20 (iteration 283, ~30 compiles): 3870 / 2887 -> 3882 / 2786 differing (orig 3877), raw insdiff -/+ lines 919 -> 568, --norm 221 ->
// 174; x87check --sym --resolve --locals 0 regrouped. Kept (sizegap first: the missing computation was the original's `mov [diff.y],0`):
// (1) `PV diff = (const PV&)unk3c - (const PV&)*POS;` (the operator builds into diff, its y store stays; FUN_0049d060's spelling): +8 B;
// (2) Q a copy of unk3c and iq = 1 / Q.Length(): the original's [z, y] x87 holds and (y*y + z*z) + x*x tree (iteration 282's
// regrouping came from the float-ctor Q; with the copy VC6 re-associates Length the original's way, as in FUN_0049d060's vel.Length()):
// raw 920 -> 575; (3) n declared before flat (EH states 5 / 6 = n / flat as in the original; bytes identical); (4) `n -= flat` at d1 / d2
// (y - 0 folds: x stored, y held, z held, the original's edge blocks): 2835 -> 2842 positional, size 3870 -> 3886; (5) `float w = unk20 =
// ...` (fst unk20; fstp w as float stores, no int copy): 2842 -> 2786, raw 575 -> 568. Tried, not kept: SetPV / XZ-only copy for P (P.y
// copy gone but its zero store still dropped: 3847 / 2902), memberwise P from a named PV (scalar-replaced, frame 0xb8), a pointer
// LenYZXp(&Q) (memory squares), ScaleK(n, w) with k * v (identical: the original's k home [esp+0x10] shared with il1 / il2 does not
// appear). LEAD (rule-blocked, not kept): P is the original's n slot (esp+0x18, EH state 5): `n = unk3c - *POS;
// n.y = 0;` and n for P everywhere gives the original's P.y = 0 store before the if, the dropped y copy and the stored / reloaded P.z
// (raw 568 -> 451, 3850 / 2908; with lp = n.Length() 444) -- a variable reused for a second meaning, so left to review (NOTES 283).
// Left: scalar slots (len / car / il / w homes), the zero held in st(0) from C.y, w held on the x87 stack across the il normalise with the
// scale's own home [esp+0x10], ebp as the zero register, P / lp (see the lead).
// 2026-12-21 (iteration 284, AI vector types): 3882 / 2786 unchanged (raw insdiff 568, x87check --sym --resolve --locals 0 regrouped,
// bytes and relocation targets identical) with the AIDriver / AiSegment / AiNode vectors as Vec3 and their casts retired, diff a Vec3,
// unk134 set through SetSpline. Tried, not kept: SubV through a Vec3 overload (A / B / C / nearest from Vec3 temps): 2784 differing,
// raw 578, --norm 184, Q's length regrouped (x87check 1 regrouped: a behaviour difference); P as a Vec3: maxState 9 (original 8),
// 3892 / 2797. So P and SubV stay on the POD PV.
// original sums |nearest|^2 as (x*x + z*z) + y*y
// 2026-12-23 (iteration 315, code unchanged): in the original's arm 1 the car pointer takes eax and `lea &nearest` edx; with
// the A.y / B.y form ours takes ecx for the lea. The missing take emits no instruction (inferred from the order of the
// takes). `nearest = seg->control[0] - seg->a->position` for the SubV calls lowers the positional count (2786 -> 2771)
// but regroups float sums (x87check) and raw insdiff goes 568 -> 988: refused.
// (retired 2026-12-23) #define NLEN(v) ((float)sqrt(((v).x * (v).x + (v).z * (v).z) + (v).y * (v).y))
```

## AIDriver::CanOvertake 0x49f1f0 (exact since 2026-12-23, iteration 333)

Moved unchanged from the comment above the function.

```
// 2026-12-23 (iteration 332, 25 variants, code unchanged: 520 / 338). The 1.00 function (0x498640) is the same code. None nearer: inline Speed(const Car*)
// helpers (real Vec3 or AiVelocity local) for one or both speeds, Length helpers taking va / a / b, a squared-length helper for q1, a and b as whole
// struct or Vec3 copies, speed1 written open through the accessors (same bytes), Length through SquaredLength() (same), const float& accessors.
// 2026-12-23 (iteration 326, 46 variants, nothing kept, 338): a filled by setters taking references / pointers, a Copy(a, va) helper or indexed
// stores, in all field orders and three Length() orders: none better than today's form.
// 2026-11-17: 58 -> 53 insns (496 bytes vs 522; insdiff 114 -> 104 lines): a from float locals ax/ay + by-value Len(a) (a.x stays on the FPU
// as in the original); b side now matches. Residual: original loads a.y via fld and stores it twice ([34], temp [14]) and a.z via int to
// [38] then [10]; ours moves y with ints. Older tries: x*x temps, double y/z locals, sqrt(expr), ref copies, Len for b too (514 bytes).
// 2026-11-18: 64 -> 41 insdiff lines (534 bytes): Player* me=player then other->car (prologue order matches); AiVelocity t=a; t.y=ay before Len(t) (y fld'd, stored twice); q1 uses a.y.
// Round 2: chained t.y = a.y = ay = 43 lines/+7 bytes; Sq/Len2 helpers for distance, b-copy reorders, Len term orders, unshared ax: no gain (43-53).
// 2026-11-18 round 3: float dz2 = dz*dz local in distance: raw 81 -> 77 (norm 39 unchanged, still 534 bytes). Failed: Len3(z,y,x) floats (full CSE, 109 raw), LenYZ(AiYZ,x) / *(AiYZ*)&a.y (y,z CSE'd with q1), t.x=ax variants (87), q1 via t.x/a.x (87-120), shared xx local (92), distance orderings (no change).
// 2026-12-06 (rung 10): distance as `double dz2 = (double)offset.z * offset.z;` gives the original's `fld z; fld st(0); fmulp` square (the double-product lever; float dz/Sq/LenC/sqrtf/offset.Length() all give `fmul [mem]`): 313 -> 305 differing bytes, still 534 vs 522. The a-part is the 12-byte gap: the original never stores a.x (x*x is one CSE shared by speed1 and q1, `fld st(0); fmulp`), fld's a.y once and stores it to its home and to a temp, int-copies a.z home -> temp, and squares y/z for speed1 from those temps (not CSE'd with q1). Tried: natural `AiVelocity a = *(AiVelocity*)va` + Len(a)/a.Length() (533/495 bytes), per-field a.x/y/z assigns in all 6 orders x Len z,y,x / x,y,z orders (470-496 bytes: a fully scalarised, y*y/z*z CSE'd with q1), speed1 = Len(*(AiVelocity*)va) before/after a (514-533), double xx = (double)a.x * a.x shared or in a LenD helper (485-544): none better.
// 2026-12-09 (rung 2, ~75 compiles): 534 -> 522 bytes (size exact), differing 305 -> 163, insdiff --norm 70 -> 60 lines: `AiVelocity a` gets only y/z (x stays the float local ax, never stored), `t = a; t.x = ax; t.y = a.y` (the copy-then-override form; y fld+fst/fstp as the original). Left: the original loads y on the FPU with x and squares y/z of speed1 from the temps, not CSE'd with q1 (ours shares y*y+z*z). The call to 0x414330 differs only by symbol name (alias of ScenePoint::operator-): typing offset as ScenePoint adds EH state (562 bytes), so Sub stays. Tried: ctor-built a/t, LenX(x,v) helper, per-field orders, q1/q2 term orders and positions (VC6 canonicalises), a from *(AiVelocity*)va, float ay locals (524-528).
// 2026-12-09 (rung 1, ~65 compiles): 522 bytes / 163 differing / insdiff 36 unchanged. Original: y fld+fst [t.y]+fstp [Len param y], z int-copied home -> param, q1 reads the homes (not CSE'd with speed1). Tried: Len(float x, v) / AiYZ helpers (471 bytes, 54 lines), Len by ref, t built from va directly (521-538), ay float local variants (528-541), b member-wise/reordered/Len(b), t/b declaration orders, t=a without t.y=a.y (528 bytes but 25 lines: no CSE of y/z with q1, but y/z int-copied via extra slots; not kept, size gap).
// 2026-12-09 (rung 3, ~60 compiles): zero-fold does not apply (offset.y = 0 is never scaled; nothing here scales a vector). AiVelocity operator= (inline ScenePoint-style) makes q1 share y*y+z*z more (496 bytes, 41 lines); ScenePoint itself adds a dtor/EH state. A ctor AiVelocity(x,y,z) with `Len(AiVelocity(ax, a.y = ay, a.z))` (ay a float local) gets the original's fld/fst/fstp for y and drops insdiff 36 -> 24, but the param slots land at [40]/[44] not [10]/[14] and size is 519 (334 differing): not kept. Declaration positions of t, Len by const ref/non-inline: no change.
// Merge review 2026-12-09: a.x is deliberately never written (the original never stores it either; ax is used directly), so `t = a` copies an unset x that `t.x = ax` overwrites at once: results unchanged.
// 2026-12-13 (iteration 137, rung 3b, ~28 compiles): 522 bytes / 163 differing / insdiff --norm 36 unchanged. Tried without gain: x as double local, q1 term orders, AiVelocity built with aggregate init / per-field assigns in 3 orders / t member-wise in 3 orders then Len(t) (496 bytes, 302 differing, y/z CSE'd with q1), declaration order of b vs a, ctor AiVelocity(x,y,z) with Len(AiVelocity(ax, a.y = ay, a.z)) in 3 declaration orders (516-519 bytes, 323-334 differing, 32-34 insns). Left: y fld+fst+fstp and z int-copy param slots at [10]/[14] vs ours [44]/[40].
// 2026-12-13 (iteration 139, rung 3b, ~45 compiles): lever (s) sweep, N = 1..12 initialised unused int locals at the top: 522 bytes / 163 differing / insdiff --norm 36 for every N (no reaction at all; also 9 more variants: before result, after me, float/int after ratio, N=3/8); same on the ctor variant Len(AiVelocity(ax, a.y = ay, a.z)) for N = 0..8 (519 bytes / 334 differing / 24 lines, constant). This function has no count-sensitive operand order; the gap is the y/z home and param slots, not an x87 order flip.
// 2026-12-13 (iteration 142, rung 3b, ~85 compiles): 522 bytes / 163 differing / insdiff --norm 36 unchanged (nothing kept). Original frame read: a = [30..38] in memory with a.x never written, speed1's y/z operands are separate scalar temps [14]/[10] (not a struct: z sits below y; they share slots with q2/bxx and speed1), x stays on the FPU. Tried: scalar Len3(x,y,z) with a.y/a.z, `a.y = ay` chains or ay/az locals (a fully scalarised, y*y/z*z CSE'd with q1: 471 bytes); a 2x2x2x2x2 grid of ay/az local defs x order x Len3 vs memberwise t (471-520 bytes, 314-336 differing); a with a user ctor (non-POD) + ctor-built or memberwise temp, Len by value/const ref/member Length (499-522, 159-334; the temp keeps the y fst/fstp and no CSE but lands in offset's slot [40]/[44] as a struct); t = a; t.y = a.y = va[1] / = ay (522-528). Finding: a stays in memory only when a second struct temp exists (c1/k2 shapes); the missing piece is a temp that is scalarised (fields in [10]/[14]) yet not copy-propagated into a's homes.
// 2026-12-14 (iteration 181, 2 compiles): 522 bytes / 163 differing / 36 unchanged baseline. q1 from va[1]/va[2] directly: 533 bytes / 324 differing; q1 from t.y/t.z/t.x: 521 bytes / 342 differing. Both worse, reverted; remaining levers are the ones listed above (y/z param slots).
// 2026-12-17 (iteration 252, ~85 compiles): kept (typing only, bytes unchanged 522 / 163): `Vec3 offset = theirs->body->position - mine->body->position;` (the real Vec3::operator- 0x414330; no EH state: no call while it is alive) replaces the S414Vec3::Sub cast, and `const Vec3& va = me->car->body->vel` replaces the float* view. Tried without gain: real `Vec3 a(vel)` / `Vec3 b(vel)` copies with a.Length() / b.Length() / SquaredLength (477-499 bytes: a fully scalarised on the FPU, no a homes), Vec3 a with LenVec(Vec3 v) by value (570), Vec3(a).Length() (499), Vec3(ax, ay, az).Length() temporaries from float locals or POD members (471-497, y*y / z*z CSE'd with q1), accessor reads va.X()/Y()/Z() (no effect, 163 / 496), POD a + Len(a) by value in five body spellings (member Length, sqrt, local copy, `float r`, const param, plain inline: all 471, the param copy is propagated), AiVel with a component-wise copy ctor (LenV is then called out of line, 516-519), Len3(va.x, va.y, va.z) or va.Length() before / after the a copy (498), Sq(const AiVelocity&) for q1 (496), `t.y = va.y` instead of a.y (538: the aggregate t copy kills the vel.y load CSE), b as Vec3 or member-wise copy with the t hack (525).
// Finding (iteration 252): the original's a is a memory struct (a.x slot 0x30 never written, as POD a + Len(a) by value gives: c01 shape, 496 bytes), but its speed1 operands y / z are scalar temps at [0x10] / [0x14] (z below y: not a struct), y forwarded from the vel.y fld and z reloaded from a.z, so the param copy is materialised and not copy-propagated; no source form found that keeps the by-value copy from being propagated.
// 2026-12-18 (iteration 267, 7 compiles, nothing kept, 522 / 163): the speed1 y / z temps sit in the 4-byte temporary group ([0x10] shares with speed1, [0x14]
// with b.x*b.x), so tried them as an inline helper's LOCALS (lever: helper locals share call temporaries' slots): LenL(const AiVelocity& v, float x) /
// LenL(AiVelocity v, float x) / LenL(float x, const AiVelocity& v) with `float y = v.y, z = v.z` in both orders: all 471 B / 336 (copy-propagated into
// a.y / a.z, y*y and z*z CSE'd with q1, as the Len3 params before); helpers that write their parameters (`y *= y; z *= z;` in both orders 504 B / 295,
// by-value v with v.y *= v.y 540 B / 334) keep them apart but lose the shape.
// Name lead (iteration 267, for the owner of include/unk_481390.h:80 and src/unk_49fee0.cpp:484/490): CanOvertake(Player* other). It returns 1 when our
// squared speed beats the other car's by 2.5x (1.5x when the other is the local player within 12 m), and stores in unk9c an overtake push of
// (speed ratio * closeness + 1) * 2 when ratio >= 1 and (speed1 > 5, speed1 > 2 with unk114 == 1, or the other is local), x1.25 on a hit. Its caller
// AIDriver::FUN_004a0420 (src/unk_49fee0.cpp) clamps unk110 to +-0.1 when it returns 0 or the other player is not local.
// 2026-12-18 (iteration 268): renamed FUN_0049f1f0 -> CanOvertake here, in include/unk_481390.h and at the two calls in src/unk_49fee0.cpp (previous text: commit fcea41e).
// 2026-12-20 (iteration 279, ~5 compiles): behaviour fix: Len (speed1) and q1 were re-associated by VC6 to (x + z) + y; the original
// adds (z + y) + x / (y + z) + x as written: parentheses keep it. 163 -> 310 differing, 522 -> 528 bytes (all of it from Len; a
// statement-chain Len and x-first parentheses cost the same); differing x87 events 6 -> 0.
// 2026-12-21 (iteration 284, AI vector types, 1 compile): `Vec3 b = theirs->body->vel;` in place of the AiVelocity view: 534 / 326
// (528 / 310 before), not kept: the AiVelocity POD (no destructor) and its cast stay.
// 2026-12-22 (iteration 295, ~50 compiles): 528 / 310 -> 520 / 333 differing (positional; size now 2 under), raw insdiff 92 -> 61,
// --norm 34 -> 25; x87check 0 regrouped (its 2 built-only events are the constructed operand's stores of va.y / va.z: same values);
// --resolve --hidden empty before and after. Operand-order rule (NOTES iteration 293): a.z named before a.y and q2 written
// `b.z * b.z + b.y * b.y + ..` -- both PREDICTED (the y squares are then the newer leaves and load first, as in the original; 6 raw
// lines each); with `t.y = a.y` dropped everything after speed1 is the original's but the shifted jump targets. speed1 now takes a
// constructed AiVelocity(ax, a.y, a.z) (x never stored, as in the original). Left: the a block. The original fld's va.y and stores it
// to a.y (fst) and to a scalar temp [0x14], int-copies a.z to [0x10] (a materialised, scalarised copy not CSE'd with q1); ours
// int-copies a.y and builds the constructed operand at [0x40] / [0x44] by fld / fstp. No gain: `t.y = a.y = va.y` chained (y on the
// FPU as the original, but y*y CSE'd with q1: 525 / raw 102), member-wise t before or after b (scalarised and CSE'd, 493),
// Len(a) with a.x (471-479), LenX(v, x) helpers (493, or identical when nested), `t = a` before b (526 / raw 87), the constructor by
// const float& (493) or storing z, y, x (raw 63), Len's pair y first (speed1's squares flip, norm 29).
// 2026-12-23 (iteration 315, code unchanged): the lead `float ay = va.y; a.y = ay;` measures 522 / 68 differing: the only
// difference left is the speed1 operand. The original stores va.y from the FPU to a.y and on to a scalar temp [0x14]
// (`fst`, `fstp`) and int-copies a.z to [0x10]; the lead builds the constructed AiVelocity at [0x40] / [0x44] with fld / fstp.
// Accessor Y() / Z() arguments into an inline taking const float& give the scalar temps (z first, both by fld, slots
// swapped); helper, constructor, setter and parameter-order forms gave nothing exact (about 700 variants).
// 2026-12-23 (iteration 316): 333 -> 338 differing (520 B, positional), raw insdiff 61 -> 51, x87check 8/10 -> 8/8 with 0 differing. The original's scalar temporaries [0x14] / [0x10] are the results of the float accessors:
// Length written with Y() * Y() and Z() * Z() puts them in the 4-byte slot group and keeps q1's squares apart (a by-value struct or
// scalar parameter does not: the shared-expression pass sees through it). Left: ours moves a.y by int and copies both with fld / fstp
// (op 162, added when 10711afa forwards an accessor result); the original forwards va.y (fst, fstp) and copies a.z by int (op 15b),
// which needs temporaries made by the shared-expression pass itself, as b.y / b.z in speed2 (b is a block copy, its field values are
// unknown to the pass). With the held-back `float ay = va.y; a.y = ay;` only the copies differ. No whole copy, constructor, setter,
// operator=, by-value or reference form of a gave both.
// LEAD, 2026-12-23 (iteration 320, merge review, not merged): `float ay = va.y; a.y = ay;` gives 522 bytes (the exact size), 60 differing. Refused: slot [0x14] is not that local. With it the build
// stores a.y, reloads it and copies it to [0x14], so [0x14] is the y() temporary of Length(), as [0x10] is z's. Left with it: the original stores y by `fst` + `fstp [0x14]` and copies z by integer moves.
// 2026-12-23 (iteration 327, traced, 16 variants, code unchanged): the y / z temps are the results of Y() / Z(). Pass 0x10711afa forwards each of them (one
// definition, one use) and puts an x87 copy (op 162) around the forwarded read, so both are moved by fld / fstp. The original needs plain float copies
// (op 15b) that this pass does not forward and the shared-expression pass does not see through: z is then an integer move and y, whose value is known
// from va.y, the fst / fstp. Sq(float) by value, locals in Length(), SquaredLength() and a copy of a: folded into a.y / a.z, or the same op 162.
```

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

include/race.h, AiBody (retired in 245):

```
// 2026-12-15 (iteration 243): fakematch: unused (the AI driver reads the real CarBody: position, vel at 0x1cc, local.m, boundsA.a / .b at
// 0xa0 / 0xac; BuildObstacleCorners takes a CarBody*). Kept only for the declaration count: without it (-21/-22 symbols) LoadConfig
// 0x411600 and FUN_004a2440 flip (analysis/NOTES.md iteration 243); retire it in a round that plans that residue.
```

## Retired fakematch tags (2026-12-25, iteration 358)

Moved from the source on 2026-12-25 (iteration 358).

```
UpdateLookAheadTarget 0x49d970:
        // fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): the member itself, in parentheses (redundant parentheses keep the value's own x87 copy, as the inline result did). Previous lines: commit 4b5812f9.
        // Was: 2026-12-22 (iteration 305): PathWidth() here, while the blend above reads the member (through the accessor it differs by 9 lines).
        // VC6 puts a named local before a memory operand whatever the sort key says and would load lateral.x first; an inline function's result is
        // a value, so pathWidth stays first, as in the original. Previous lines: commit 43e1adac.
                steerTarget.x = (targetLineOffset) * lateral.x + pathPoint.x;

Prediction 0x49e3d0:
    // 2026-12-23 (iteration 317): fakematch: the blend in statements through a local (operand order). Previous line: commit ee7ce195.
    float w = 1.0f - predictedSegmentPos;
    w *= cur->startNode->halfWidth;
    w += cur->endNode->halfWidth * predictedSegmentPos;
    predictedHalfWidth = w;
```

## Retired helper SetV (2026-12-25, iteration 358)

Moved from the source on 2026-12-25 (iteration 358).

```
__forceinline static void SetV(Vec3& d, const Vec3& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3, so the ScenePoint overload below is the Vec3 one above.
#if 0
__forceinline static void SetV(Vec3& d, const ScenePoint& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
#endif
```

## AIDriver::Init 0x49bb80: helpers and pragmas retired

Moved from the source on 2026-12-25 (iteration 358).

```
2026-12-25 (iteration 358): the source had two forceinline helpers and an auto_inline pragma pair around Init, untagged:

```
// Helper keeps these three stores at their source position (flat stores sink above the zero stores).
static __forceinline void StoreTuning345(float* t) { t[3] = g_aiOversteeringStrength; t[4] = g_aiSlowDownHardness; t[5] = g_aiSlowDownStart; }
#pragma auto_inline(off)
static __forceinline void SetZero(float& f) { f = 0; }
// 2026-12-24 (iteration 341): the path points are cleared through a float helper. Previous lines: commit a8c87605.
// The tuning[3..5] stores are wrapped in forceinline StoreTuning345 placed after unk168 (the helper pins the store
// group).
```

Both helpers replaced by plain stores in the same places is exact, with or without the pragmas. One at a time misleads: only SetZero replaced (StoreTuning345 kept) differs in 72 lines; the three tuning stores moved up behind tuning[2] differ in 4.
```

Moved from the source on 2026-12-25 (iteration 361); unused helpers, no caller left.

```cpp
// v += s per component (s through a pointer register, as the original's [ebx], [ebx+4], [ebx+8]).
// 2026-12-21 (iteration 284): unk140 is a Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `static __forceinline void
// AddV(ScenePoint& v, const Vec3Slot& s)`.
static inline void AddV(Vec3& v, const Vec3& s)
{
    v.x += s.x;
    v.y += s.y;
    v.z += s.z;
}
static inline void Copy(Vec3& d, const Vec3& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
```

Moved from the source on 2026-12-25 (iteration 361); CopyXZ removed, the callers copy whole vectors (same bytes)

```cpp
static inline void CopyXZ(Vec3& d, const Vec3& s) { d.x = s.x; d.z = s.z; }
```

Moved from the source on 2026-12-25 (iteration 361); LenXZ removed, the callers use Vec3::Length(), y is 0 there (same bytes)

```cpp
static inline float LenXZ(const Vec3& v) { return (float)sqrt(v.z * v.z + v.x * v.x); }
```

Moved from the source on 2026-12-25 (iteration 361); SubXZ removed, the callers subtract whole vectors (same bytes)

```cpp
static inline void SubXZ(Vec3& d, const Vec3& s) { d.x -= s.x; d.z -= s.z; }
```

Moved from the source on 2026-12-25 (iteration 361); HorizontalLength removed, UpdateLookAheadTarget takes the lengths directly (same bytes)

```cpp
inline float HorizontalLength(const Vec3& v)
{
    float sq = v.x * v.x + v.z * v.z;
    return (float)sqrt(sq);
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    vel.x = b->vel.x;
    vel.y = b->vel.y;
    vel.z = b->vel.z;
// ----
    double dz = diff.z;
// ----
    float sq = dz * dz;
    predictedOvershoot = (float)sqrt(sq + diff.x * diff.x) - predictedHalfWidth + skill[0];
// ----
    double ls0 = sqrt(dir.x * dir.x + dir.z * dir.z);
    float acc = (1.0f - (float)splineParam) * ls0;
// ----
            CopyXZ(dir2, seg->control[1] - seg->control[0]);
// ----
            CopyXZ(dir2, seg->endNode->position - seg->control[1]);
// ----
            CopyXZ(dir2, next->control[0] - seg->endNode->position);
// ----
    splineParams.x = t;
// ----
    spline->y = t * t;
    spline->z = t * t * t;
// ----
        spline->x = u;
        spline->y = u * u;
        spline->z = u * u * u;
// ----
        spline->x = u2;
        spline->y = u2 * u2;
        spline->z = u2 * u2 * u2;
// ----
    float len1 = LenXZ(lateral);
    float inv = 1.0f / len1;
// ----
    CopyXZ(toTarget, steerTarget);
    SubXZ(toTarget, car->body->position);
// ----
    float inv2 = 1.0f / LenXZ(toTarget);
    toTarget.x = inv2 * toTarget.x;
    toTarget.y = inv2 * toTarget.y;
    toTarget.z = inv2 * toTarget.z;
// ----
    float speed = HorizontalLength(p);
// ----
        float k;
// ----
        p[0] *= (k = g_aiMaxPredictionSpeed / speed);
        p[1] = p[1] * k;
        p[2] = p[2] * k;
// ----
        float t = v0.Length();
        t /= sqrtf(n.SquaredLength());
// ----
        float t = v1.Length();
        t /= sqrtf(n.SquaredLength());
// ----
        float t = v2.Length();
        t /= sqrtf(n.SquaredLength());
// ----
    double dz2 = (double)offset.z * offset.z;
    float distance = (float)sqrt(dz2 + offset.x * offset.x);
// ----
            float* v = &car->body->vel.x;
            if (v[0] * v[0] + v[1] * v[1] + v[2] * v[2] < 1.0f) {
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void Normalize(Vec3& v)
static __forceinline void AddV(Vec3& v, const Vec3& s)
__forceinline static void CopyXZ(Vec3& d, const Vec3& s) { d.x = s.x; d.z = s.z; }
__forceinline static void SubXZ(Vec3& d, const Vec3& s) { d.x -= s.x; d.z -= s.z; }
__forceinline static void Copy(Vec3& d, const Vec3& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
    float sq = v.x * v.x;
    sq += v.z * v.z;
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    Car* car = player->car;
    car->SetSteering(value);
```

## 2026-12-28 (fakematch tags replaced)

UpdatePathTarget 0x49c130: `result = -n.Dot(forward)`, `Q *= 1.0f / Q.Length(); unk30 = -n.Dot(Q);` instead of the sums written out and
`Q[0] *= (iq = 1.0f / Q.Length()); Q[1] *= iq; Q[2] *= iq;` (tag gone). Cause: a dot product spelled with the fields names them directly, which numbers them early
and turns the order of the squares in the next Length(). Left: LengthXZYGrouped (n.Length() alone 32 bytes, nearest.Length() 92) and the parentheses at
trackHalfWidth (14 bytes).
UpdateLookAheadTarget 0x49d970: `PlayerCar(player)` is `player->GetCar()` (race.h; tag gone); LenZXY(dir) is dir.Length() at its four sites, LenZXY stays for dir2 (4 bytes).
Tried without success: loop test without the cast, `* dir.Length()` for the double, a Lerp helper for the half widths and offsets.

## 2026-12-28 (fakematch tags replaced, second pass)

UpdatePathTarget 0x49c130: the class AiVec3 with LengthXZYGrouped is gone, `nearest` and `n` are Vec3 with Length() (one tag gone, one new at the parentheses). Two causes. `nearest`: the products
in the three arms are parenthesised, `(t * len0) / total`, `(t * len1) + len0`, `(t * len2) + len1 + len0`; each parenthesis leaves one entry in the scheduling window (without them
27 lines; tagged). `n`: `n.y = 0` stands before the x and z of the perpendicular; with y between them the sum in d1 and d2 is (x + y) + z instead of (x + z) + y (14 lines).
Not reachable: `n = Vec3(...)`, `n *= trackHalfWidth / n.Length()`, 1 to 33 dummy symbols in front of n.
UpdateLookAheadTarget 0x49d970: LenZXY, the double ls0, the `(bool)` loop test, the double len and `u2 *= f2` are gone (four tags). Together only: `vel2.Length()`, `vel2.Dot(fwd)`,
`(1.0f - splineParam) * dir.Length()`, `acc += dir.Length()` and `dir2.Length()`; every one alone or in part differs by 4 to 18 lines. The loop is
`do { if (acc < look) { ... } } while (acc < look);`, which VC6 does not rotate; `while (acc < look)` in any form has 283 more lines. The spline argument is `u2 * step2`.
The locals f1, f2 and m are step1, step2 and offset: the unwind code of `side` ([ebp-0x80], which the double ls0 supplied before) depends on the hash of the names of the
locals (tools/localslots.py). With the old names ehcheck gives [ebp-0x78]. The new names were picked among fitting ones; no other evidence for them.
UpdatePredictedTarget 0x49e3d0: `n.Length()` twice instead of sqrtf(n.SquaredLength()), with the products of the three arms parenthesised as above (one without the other 14 and 16
lines); `side.y = 0` first as in UpdatePathTarget (same bytes). Left: spline and t2 at function scope (in the blocks 24 lines at best, with `splineParams` direct and `t2 * step`),
the parentheses at predictedHalfWidth, the double lineOffset (float 25 lines; float with side.X() / side.Z() 4 lines: the order of the first product).

## 2026-12-28 (audit of the replaced tags)

0x49c130 (two of the three perpendiculars) and 0x49e3d0 (`side`): x, y, z in place of y first; exact. The first `n` of 0x49c130 needs y first (32 bytes, tagged). 0x49d970: the do / while with the inner test is tagged.

## 2026-12-28 (fourth pass, nothing replaced)

Segment position in statements (`x = t * len0; x /= total;`), as quotients, and the half width in statements, in both functions: UpdatePathTarget at best 4 lines, UpdatePredictedTarget 2.

## Notes moved from the source (2027-01-01)

### SegmentIndex 0x49c130

```text
The player's segment on the AI path, read through a getter at every plain read in this file. Really a member of Player beside
GetAiPath(); it stands here because any new declaration in include/race.h flips StageConfigLoader::LoadConfig 0x411600 (tie by symbol count mod 64, NOTES-log.md iteration 199).
```

### AIDriver::UpdateForward 0x49bfa0

```text
Heading of the car: its forward vector flattened to the ground and normalised.
Read `c->body` in each statement from a Car* local (one CarBody* local changes the register chain).
History: analysis/history/ai_driver.md
```

### AIDriver::Update 0x49c020

```text
The original divides (the constant has its own place in .rdata, 0x4e27b4: VC6 names an unrounded reciprocal differently).
```

### SetSpline 0x49c130

```text
splineParams: x, y, z = t, t^2, t^3 for Vec3Slot::Spline.
z as t * t * t: same bytes at every site, but one shared expression less each, which UpdatePredictedTarget needs.
```

### AIDriver::UpdatePathTarget 0x49c130

```text
Finds the car's place on the AI path: nearest spline piece, the target and look-ahead points, the distances to both track edges, and the heading errors.
History: analysis/history/ai_driver.md
```

### AIDriver::UpdatePathTarget 0x49c130

```text
The shorter one on the left in both tests: the original keeps |A| / |B| in a slot of their own.
```

### AIDriver::UpdatePathTarget 0x49c130

```text
fakematch: 2026-12-28: the parentheses around the product, here and in the two other arms: each leaves the one x87 copy the scheduling window
is short of (without them 27 lines differ). In the other arms the sum stands before `/= total`: as one quotient 11 lines differ.
```

### AIDriver::UpdatePathTarget 0x49c130

```text
The whole-vector subtract (flat.y is 0, so y - 0 folds). The original stores x, keeps y on the x87 stack for the
length and reloads x, as this gives; two component lines kept x on the stack.
```

### AIDriver::UpdatePathTarget 0x49c130

```text
n again for the offset from the car to the target point: the original keeps it in n's own slot (EH state 5, esp+0x18;
a separate object would need a ninth state), as UpdatePredictedTarget does with its n.
```

### AIDriver::UpdatePathTarget 0x49c130

```text
Q is a copy of racingLinePoint (the original's int copy). VC6 re-associates Q.Length() to (y*y + z*z) + x*x here and
holds y, z on the x87 stack, as the original does.
```

### AIDriver::UpdatePathTarget 0x49c130

```text
startOffset is stored in both arms: three paths then end in `return result`, which gives result the reference count its slot needs.
```

### AIDriver::FindNearestSegment 0x49d560

```text
Finds the path segment closest to the car and stores its index in Player::segmentIndex. `full`: tests all segments, else the
current one, the four after it and the one before it.
Every path ends in the one trailing `segmentIndex = bestIndex`; VC6 clones that store per exit as the original.
History: analysis/history/ai_driver.md
```

### AIDriver::UpdateLookAheadTarget 0x49d970

```text
Finds the point to steer for: goes along the path by the look-ahead distance (forward speed * 1.43 + 1 m, at least 5 and,
with limitLookAhead, at most 36), takes the point of the racing line there and stores its sideways part as steerOffset. Always returns 0.
fakematch: 2026-12-28: the names step1, step2 and offset were picked because the frame slots depend on the names of the locals (tools/localslots.py):
`side` must be at the original's ebp-0x80, which only the unwind table shows. step1 and step2 mean the same in the functions below.
History: analysis/history/ai_driver.md
```

### AIDriver::UpdateLookAheadTarget 0x49d970

```text
perpendicular of the path direction, normalised in the plane
The two y zeros are written before lateral.x / z, so the lateral.z store is followed directly by its read in the
length: VC6 then keeps the value (`fst lateral.z; fmul lateral.z`, the original's).
```

### AIDriver::UpdatePredictedTarget 0x49e3d0

```text
The path point, track width, racing line point and steerOffset for the place where the car will be in 1.43 s (at most 15 m/s), on the nearest
spline piece there. Always returns 0.
Which square of a length VC6 loads first follows from the number of its shared-expression temp (key 192 * number
mod 65536; NOTES); the lines tagged fakematch settle the numbers.
History: analysis/history/ai_driver.md
```

### AIDriver::UpdatePredictedTarget 0x49e3d0

```text
2026-12-23 (iteration 317): fakematch: the sum in two statements, spline and t2 at function scope: the shared-expression numbers of the
squares below decide which operand loads first, and they need these counts (NOTES).
2026-12-24 (iteration 338): the sum is one statement again; the scopes of spline and t2 stay.
```

### AIDriver::UpdatePredictedTarget 0x49e3d0

```text
Blend the node values and take the line direction.
2026-12-25 (iteration 358): fakematch: the parentheses around the first product add the one entry the scheduling window is short of (as at trackHalfWidth
above); without them 2 bytes. The same parentheses stand in the three arms (`(t * len0) / total` and so on): without them 14 lines differ. The blend in statements through a local is gone: its operand order came from targetLineOffset read without the accessor below.
```

### AIDriver::UpdatePredictedTarget 0x49e3d0

```text
n.y = 0 after the swap (the original's store sits between the z subtract and the px store); written before it, VC6 kept
the scaled n.z on the x87 stack for the steerOffset dot, the original stores and reloads it.
```

### AIDriver::CanOvertake 0x49f1f0

```text
Decides whether the driver can pass another car: 1 if its squared speed times 2.5 is above the other's (the second test, times 1.5 for a
local human closer than 12 m, adds nothing to that). Also sets overtakeFactor, the divisor of the throttle behind that car: 0 (no effect)
unless this car is at least as fast and faster than 5 m/s (2 m/s in the start phase, any speed behind a local human); it grows with the ratio
of the speeds and as the distance falls below 14 m, and is a quarter larger when the result is 1.
EXACT. What makes it match: the speeds are sqrtf(SquaredLength()) (with Vec3::Length() 499 bytes instead of 522), a and b
are copied by the Vec3 constructor (the original copies x, y, z), and q1 names a.z first, as q2 does.
History: analysis/history/ai_driver.md
```

### AIDriver::UpdateWander 0x49f7d0

```text
The original divides (the constant has its own place in .rdata, 0x4e15c8: VC6 names an unrounded reciprocal differently).
```

## Tags tried again in plain form (2027-01-01)

About 150 forms, none exact, so the tags stay:

- UpdatePredictedTarget 0x49e3d0, `lineOffset` as a float: 60 forms, 7 differing bytes at best.
- UpdatePathTarget 0x49c130, the perpendiculars and the half width of the track: 106 differing bytes at best.

## 2027-01-01: UpdatePathTarget 0x49c130, UpdatePredictedTarget 0x49e3d0

0x49c130: all three perpendiculars set y first, so they agree; the tag stays, because the order is still needed in the first (x, y, z in that one: 32 bytes differ; the order of the other two
makes no difference). The locals d1 and d2 are gone: the two edge distances are read from the members. The position on the segment is one quotient in all arms.
In 0x49e3d0 it is too. Still needed are the parentheses around `t * len0` and around the products of the half width. The replaced lines:

```
        // fakematch: 2026-12-28: parentheses around the product in all three arms; without them 27 lines differ. In the
        // other arms the sum stands before `/= total`; as one quotient, 11 lines differ.
        segmentPos = (t * len0) / total;
        segmentPos = (t * len1) + len0;
        segmentPos /= total;
    // fakematch: 2026-12-28: y before x and z; the order x, y, z of the other two perpendiculars gives 32 differing
    // bytes.
    n.y = 0;
    n.x = -pathDirection.z;
    n.z = pathDirection.x;
    float d1 = n.Length();
    leftEdgeDist = d1;
    float d2 = n.Length();
    rightEdgeDist = d2;
```

Generated forms without an exact one: 0x49c130 7,560, 0x49d970 4,040, 0x49e3d0 3,800. `lineOffset` as a float, with the two scopes of `spline` and `t2`: 576 forms,
exact only with the double and both at function scope.

## 2027-01-01: SegmentFraction

UpdatePathTarget 0x49c130 and UpdatePredictedTarget 0x49e3d0: the three places of each that compute the position along a segment call
`SegmentFraction(t, length, before, total)`, `(t * length + before) / total`. It replaces `(t * len0) / total`, whose parentheses were a tagged trick (25 and 26
bytes), and the two longer sums. The parentheses in the half width stay (14 and 4 bytes); blends as a function of two values or of the segment are 27 or more
bytes off (109 and 189 forms). The perpendiculars of 0x49c130 as Set, constructor, Clear or a shared helper: 393 or more bytes. 0x49d970: 96 loop forms and
0x49e3d0: 144 forms of the scopes, 5,080 searched; none exact.

## 2027-01-01, half widths

UpdatePathTarget 0x49c130: 680 forms of the half width, the perpendiculars and the lengths; 14 bytes without the parentheses. Accessors for halfWidth: the same 14.

## 0x49d970 `AIDriver::UpdateLookAheadTarget`: compared with the 1.00 build

2027-01-02: Our text gives the 1.00 code; `while (acc < look)` is 167 lines off.
## 2027-01-02: UpdatePathTarget 0x49c130, UpdatePredictedTarget 0x49e3d0, UpdateLookAheadTarget 0x49d970

`n /= n.Length();` and `side /= side.Length();` replace the products with 1.0f / Length(), and `t2 *= step1;` replaces `t2 = t2 * step1;` (also step2, stepGap). All exact; the tags stay.
- 0x49e3d0: with the blended offset written out in both lines instead of the double, 332 bytes differ and the function is 20 shorter. With `spline` not named, that form and the
  double give the same code (1,390 bytes differ), so the double may come from the same numbering of shared temporaries. Scopes, half width, differences, sums: 1,152 + 1,440 forms, none exact.
- 0x49c130: 192 forms of the half width, the perpendiculars and the lengths; 14 bytes without the parentheses.
- 0x49d970: `while`, `for`, a break at the top and `if` with do/while: 1,271 bytes or more differ.
