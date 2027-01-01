# Attempt history: src/single_race.cpp (formerly src/unk_4807d0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x480ce0 `void SingleRace::Slot6()`

Was: NONMATCHING, 1069 vs 1076 bytes; logic complete. The ebp frame, the stack copies of the two ints before
fild and the fistp come out as in the original (the function has an __asm block). Remaining
differences: stack slot numbering, the first copy of the body position (this build adds 0x14
to the pointer first), and the vector arithmetic of branches 2/3 which the original keeps in
FPU registers.
Tried 2026-10-30 night: member-wise copies of position/a/b, named la plus a progress temp in branch 2 (149 -> 91 insns), next/prev inline, declaration hoisting, permuter; still differs: stack slot order (next/before/closing), branch 2 evaluates b.Length() before a.Length() and stores them, and lea/test scheduling after NearestCheckpoint.
Re-pass 2026-11-01 (91 -> 47 insns): doubles la/lb keep both lengths on the FPU, span reuses the dead next slot (float& alias), duplicate FUN_00414fb0(1) call removed, branch 3 subtracts b before a.Length(); still differs: stack slot order of stage/i/closing/before/d2 and i/eax register swap, declaration order has no effect.
Pass 2026-11-16 (r21, 47 insns unchanged): no source gain; i stays in eax (orig ecx), tried int/unsigned i, unused j/k removal, ++i, while loop, != bound, prev/next/a/b statement orders (96-98 bytes but 48-55 insns), swapped 1a1c/1a50 stores, hoisted stageCount.
2026-11-18: `Pos3 a = position;` (copy ctor) plus member-wise b: 100 -> 81 bytes at exact size 1076. Failed: both copy-ctor (1070 bytes), b by ctor/helper/from a (no gain), next/prev reorders (88-100), if-condition spellings, i=0/accumulator/pointer-local forms for `total` (xor stays after fadd; accumulator puts it after fld but frees eax so i stays in eax, 80 bytes but x87 order differs). Remaining: i in eax not ecx (xor must land between fld and fadd while eax live), test/BYTE-state after b copy, slot numbering.
2026-12-05 (rung 10): 81 -> 49 bytes at 1076. Evidence: the 1.00 build prints progress after each of three statements in branch 1 (`progress = next distance; progress -= prev distance; progress *= ratio; progress += prev distance`), which puts progress in the original's slot; the original sets EH state 2 after b's stores and re-reads the source floats, i.e. a user copy constructor (`Pos3(const Pos3&)` float by float) with `Pos3 a = position; Pos3 b = a;` (fixes the test/BYTE hunk); fld/fistp through the house FloatToInt helper instead of a raw __asm block (same code). Left: i lives in eax (orig ecx; begin pointer gets eax there) and `before` shares the FloatToInt argument slot (orig: own slot -0x24, argument shares d2's -0x34). Failed: reused counter (rally/int n), size() > i, begin()[i], break/while/nested-if loop forms, i = 0 hoisted, natural float span locals (72; the next-slot alias is still needed), loop-scope d1/d2 or one shared temp for d2/estimate (worse), before +=/2-step/cast forms, Laps(int, float) helper (1072), Fraction helper (159+).
2026-12-05 (rung 10, second pass): 49 -> 0, exact. The eight 1.00 debug-log calls restored (no byte change on their own). Levers: (1) `before += progress` at the end of each of the three branches instead of once after them: VC6 orders the frame slots by reference count before it tail-merges the three copies, which gives `before` its own slot -0x24 and leaves the FloatToInt argument in the d2 temp slot; 1.00 agrees (after the join it stores `before` with fstp and reloads it for the 'driven dist' log, where the in-block logs use fst). (2) `int finished = player->unk30;` as a named local takes eax first, so the loop counter gets ecx. With those in place the older steering went: a plain loop-scope `float span` (was a float& alias on next), `prev = last - 1;` as a statement, float d1/d2 in branch 2 (were doubles).
Estimates the stage time of every player who is still driving: the distance along
the stage is interpolated between the nearest checkpoints.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4811c0: "set raceorder", "race order", "champ order", "random order"

## Notes moved from the source (2027-01-01)

### SingleRace::FinishRace, 0x480ce0

Has an __asm block (ebp frame); `before += progress` at the end of each of the three branches; restored 1.00
debug-log calls are byte-neutral.
