# Attempt history: src/unk_49b8e0.cpp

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
tuning values and the speed. See docs/analysis/ai-driver-speed-brake.md.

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
