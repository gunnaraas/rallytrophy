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
