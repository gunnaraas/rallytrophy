# Attempt history: src/player.cpp (formerly src/unk_490950.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x490950 `void SampleBuffer::Reset()`

Was: NONMATCHING (original holds -6000 in eax and -5000 in edx together, zero stores as immediates; ~30 shapes all 73).
2026-12-05 (rung 10): exact. Evidence: 1.00 inlines this into both Player ctors with stores in the order time, 173c,
1738, b88, b8c, 1724; that order keeps both constants live, and unkba0 = 0 ahead of them leaves no free register for
a zero (25 of 84 zero placements match; all put unkba0 first).

## 0x491c10 `void FUN_00491c10(SampleBuffer* buffer, PlayerSample* from, PlayerSample* to, int copyFrom)`

2026-12-04 (rung 10): exact. A dummy int store before the slopes showed the copyFrom test sits a fixed instruction count into the block (2-3 scheduled-then-removed instructions short); a two-step conversion of the biased field (`float a4 = value[4] - 128; a4 *= K127;`, both samples) plus a float `dt` supplies them with plain slopes (34 of 144 swept forms match).
Was: NONMATCHING, 473 vs 473 bytes, 9 differ (history below).
2026-12-04 (rung 7): 32 more (flag int/bool local at top/after inv/after b-block, named d4 and all-d, d*inv vs inv*d, static __forceinline Slope helper in 3 param orders, ternary offsets, float* pair): plain forms 16 bytes, helper same, ternary 178+; accumulator form (9 bytes) stays best.
2026-12-03: 8 more (int temps for the value[4]-128 terms, s4 accumulator, /127.0f, d4 temp, early copyFrom const copies, (void)copyFrom): still 9 bytes.
2026-11-16 (F7): accumulator form (float s0=b0; s0-=a0; s0*=inv) for s0,s1 moves the copyFrom mov/test one slot earlier: 2 -> 1 insn differ (9 bytes); a third slot is not reachable (~270 accumulator/double combos).
2026-11-16 (F13): ~50 more with static inline FREE helper wrapping (each slope alone, s2..s4, s0..s4, final fsub/fmul pair, offset store block, return and by-ref forms): best stays 1 insn; return-form (b-a)*inv helper worsens to 2.
2026-11-16 (F10): ~200 more: cf as bool/int/inline-helper (local struct Get, by value and by ref) at all 19 statement positions, constant-first s2..s4, if (Get(copyFrom)), mixed accumulator/inv-first/inv*x forms: test never moves, 1 insn stays.
Tried 2026-10-30 night: bool/int copy of copyFrom, inline slopes (worse), ternary offset temps (worse), volatile copy (worse); the mov ecx,[esp+30h]/test still sits after the fsub/fmul pair instead of before them.
Tried 2026-10-31 re-pass: volatile copyFrom read at 8 positions (best case moves mov+test one slot too early, 2 insns), split slope decls, plain int copy; permute.py -r 40 found nothing better than the (2,8) baseline.
2026-11-16 (round 32): ~45 more variants (copyFrom copy local at every statement boundary incl. const/!!/unsigned/const param, slopes inline/declared per store, product order, two-if split, goto): all stay at 2 insns; the test position never moves.
2026-11-18: double-temp lever (L1) on s0..s4 / inv as double (invd, 3 casts) / interleaved stores / ~14 accumulator shapes / inv declaration position: ~700 compiles, none below 1 pair (2 lines, raw 2); double forms only push the pair later (4-9 lines).
473 vs 473 bytes, 8 bytes differ: the original loads and tests copyFrom (mov ecx,[esp+30h]; test)
one FPU op earlier than any source ordering tried (temps, copy local, reordered stores).
Turns the u8 fields of two samples into per-field slopes (per ms) and offsets. cdecl.

## 0x491490 `int Player::FUN_00491490(const void* data, int size)`

Was: NONMATCHING (384 vs 388, 16 insns: Stage spill to the size slot and the delta conditional not reproduced).
Handles one network message about this player and returns its length.
2026-12-05 (rung 10): exact. Evidence: the 1.00 twin (0x48ba30, with debug logs) has the plain if-form `delta = time;
if (sections > 0) delta -= ...` and reads the 8-byte appearance like a memcpy. The lever: case 2 reads the existing
MsgStage struct (11 bytes = the return value) and delta re-reads msg->time instead of copying a `time` local, so VC6
cannot fold the copy into the subtraction and keeps delta live (spilling the Stage); case 3 is memcpy(appearance).
Old history:
2026-11-12 (sizegap): original spills ebp to [esp+0x18] around the per-section block and lays the ternary out without the jmp; if/else, ternary-in-store, prev temp, total computed late/inline, stage reload, split store order: none below 16 insns (base).
388 vs 388 bytes, logic complete. The original keeps `size` in eax from the start (the default case
returns it) and switches on ecx; case 2 then differs in register allocation (time/total swapped,
the Stage lives in ebp and is spilled around the idiv).
Tried 2026-10-30 night: ~25 variants (decl order, size reuse, case 4 as length=3;break); length=3;break took 36->25 insns differ (380 vs 388 bytes); case 2 still allocates time/total swapped and the original spills the Stage into the size arg slot [esp+0x18], not reproduced.
Tried 2026-10-31 re-pass: ~34 more variants (volatile spill of Stage into the size slot via *(Stage* volatile*)&size, element-in-local for the delta sub, case 3 temp/volatile-store copies, decl/statement order of total/distance/time, size-as-return); none beat 25 insns differ; the volatile spill gets the [esp+0x18] store but then total/time registers and the idiv-region ordering diverge (stage ends in ecx/eax not ebp).
2026-12-03: 30 more shapes of the `delta -=` conditional (if/ternary/!(<=)/idx local/decl order/pointer): the ternary stays best (384, 16 insns); the if forms drop to 380/25.
2026-11-15 (round 17): case 3 load-order locals, if-form/goto/pointer-out/combined-expression delta: none below 16 insns.
2026-11-11: the lap delta as `delta -= sections > 0 ? unk1884[...] : 0` puts time in edi and total in esi as in the
original (25 -> 16 insns, 384 vs 388). Left: the original keeps delta in eax across the test, computes the index in
ebp (spilling the Stage to the size slot) and skips the subtraction when sections <= 0; 40 shapes of the
conditional (shared index variable, prev/idx locals, goto, else arms) all compile to the old 25-insn form.

## 0x491130 `void Player::FUN_00491130()`

2026-12-08 (rung 7, ~75 compiles): EXACT. A copy of `local` (`int isLocal = local;`, fakematch) before the a/b/mode declarations fixes the ranking (mode=esi, a=ebx); with it the unk40==2 block order mode,flag,b,a,setup puts b=edi and setup=ebp (5 other orders leave 6 bytes: a/b swapped). The earlier sweeps lacked the copy, so no order could rank setup last.
2026-12-08 (rung 1, ~75 compiles): block order mode,flag,setup,a,b gives 27 bytes (was 38; flag must sit right after mode, other 24 orders 35+); remaining diff is a 3-cycle setup=esi/mode=edi/b=ebp vs original ebp/esi/edi (rank is the reverse of the original's). No change from clamp operand locals, ternary/in-call setup, setup=0 initialiser, int setup, extra mode/a/b references, setup computed once after the branches (35-240).
2026-12-08 (rung 2, ~135 compiles, still 27): full 120-order sweep of the unk40==2 block stores (best 27, three orders tie); branch layouts (!local first, index ternary, per-branch a/b loads, early-return with two Car calls 371 bytes, setup += base, setup folded into a separate if); mode=local!=0; a=b=0; setup=(BYTE*)flag/(BYTE*)a. None moves the setup/mode/b rotation.
2026-12-04 (rung 10, ~2700 variants, still 38): allocation rule measured: setup ALWAYS gets esi and the reloaded this edi; a/b/mode take edi, ebx, ebp in the order of their assignments inside the unk40==2 block (declaration order, init order, setup's type/form, the position of setup=0/flag=0, the tail form and inline helpers MakeCar/NewCar/MinInt change nothing). Original needs mode=esi, b=edi, a=ebx, setup=ebp (this reuses esi), i.e. setup ranked LAST. Block order b,mode,flag,a,setup gives the original's block instruction order (setup,b,mode,flag,a) but a/mode/setup rotated (35 bytes, 18 insns). Moving the a/b/mode initialisers into the branches changes the ranking (b in both branches: this=esi but b=esi, setup=edi) yet none of the 8 placements x 24 block orders gives setup=ebp with mode=esi. Open lead: what makes a variable without an entry-block definition (setup) rank first.
2026-11-18: ~60 variants (decl order a,mode,b; flag=(int)setup / chained zero stores; mode=flag-derived; extra real uses of setup via ||!setup; mode/setup types; setup += forms; setup-first/mode-first decls) all stay 38 bytes or worse (39-157); mode/setup stay swapped.
2026-11-17 (Claude): all 6 orders of the local-branch assignments x 4 orders of the unk40==2 block: 14-15 insns, mode/setup stay esi<->ebp swapped.
2026-11-17: new Car in a local (Car* c; car = c; c->player = this) 17 -> 14 insns; ~25 more (setup/mode decl order, += setup, ternary mode, self copy, helper) keep setup/mode swapped (ebp/esi).
2026-11-12: all 16 placements of the a/b/mode/flag initialisers (declaration vs both branches) tried; the declaration form (17 insns) stays best.
Same size and flow; VC6 gives the four live values (a, b, setup, mode) other registers
(original: ebx=0x501428 value, edi=0x50142c value, ebp=setup pointer, esi=mode).
Tried 2026-10-30 night: local declaration reorders, a/b clamp order and forms, mode/branch/zeroing restructures, Car* temp, permute -r 20 (no MATCH, best 18); register allocation of a/b/setup/mode still differs (22 insns), hand edits only reach 20-21.
Tried 2026-10-31 re-pass: ~20 variants (decl order, clamp forms, zeroing-store order, volatile flag, early mode=1); zeroing order setup,flag,b,mode,a gave 22->17; permute -r 40 no MATCH; a/b/setup/mode still get other registers.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4909b0: "pl type: %i"
- 0x490c30: "Create cpu driver"
- 0x491410: "player::ResetChampionship()"
- 0x491430: "restore championship: rank/points %i/%i"
- 0x491450: "backup championship: rank/points %i/%i"
- 0x491490: "-RTNET_PCMD_KEYFRAME: id/time [%i / %i]", "-RTNET_PCMD_DAMAGEFRAME: %i / %i", "-RTNET_PCMD_CHECKPOINT %i %i", "-RTNET_PCMD_SETUP %i", "-RTNET_PCMD_PROGRESS %i: %i"

## Notes moved from the source (2027-01-01)

### K255 and K127 0x4e2780

```
// Constants of this file, not shared literals (their own places in .rdata).
```

### BuildSampleSlopes 0x491c10

```
// Convert the biased field in two steps (`float a4 = value[4] - 128; a4 *= K127;`, both samples) plus a float `dt`.
```

### Player::SimulateStageTimes 0x491e20

```
// FUNCTION: RALLYTROPHY 0x491e20
    // The original divides (the constant has its own place in .rdata, 0x4e15c8: VC6 names an unrounded reciprocal
    // differently).
```
