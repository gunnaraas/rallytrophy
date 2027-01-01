# Attempt history: src/controller_input.cpp (formerly src/unk_495640.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x495410 `bool GetAxisRange(IDirectInputDevice8A* device, DWORD object, float* min, float* scale, bool inverte`

One if-chain over all six axis GUIDs setting an analog index i or a rotation index j (both -1 if none).
Old history:
Was: NONMATCHING: Only the axis GUID if-chain layout differs: the original shares the analog-table copy between the X/Y/Z
tests (Y/Z blocks placed after it) and has one copy per table; 14 bytes shorter here.
2026-12-03 (rung 3, ~25 compiles): if/else-if chain 542/172 differing; `i = test ? 0 : test ? 1 : test ? 2 : -1` for the
first group (kept) puts the shared copy right after the X test like the original: 545/131, but the two copies swap
their store schedules and the -1 test costs a setne/dec/and/jns. Tried and not better: pre-set `i = 0`, memcmp result as i
(556 exact size, 147: sbb/cmp), nested ifs on the non-zero test, goto/for/switch(0) forms (identical to the chain),
forceinline store helper (678), assign-before-test nesting (562), sentinel 3/99/unsigned (546-550, 130-135).
2026-12-06 (rung 10, ~45 compiles): exact. An inline AxisIndex helper (-1 if none) fixed the layout (556/14, copy
schedules swapped); the original is one six-way chain with two indices, `i` for X/Y/Z and `j` for RX/RY/RZ.

## 0x495a60 `int T_56b0b4::Init(int unused, int players)`

Evidence: ev_4ed365b0cbf63abb24939040c5cb657c1776ec50aa6df6154220034f281fd370 (body/pseudocode),
ev_a822bdd79943b37f0fead09e596472f4c18bf4a9f10be94d8f8778d0425888ee (assembly),
ev_b25e98ef80db0bc0a1ac0d3946b3948142dc014cb9a56c005359702275f00557 (empty initial text).
Candidate 1500/1568 bytes, 1160 differing; the observed append forms reduced the first candidate's 1191 differences.
Tried 2026-10-31: 214->43 insns: names += playerText (A out of line), names default-ctor + assign(DAT_005070b0), Bal(1) at start (inline budget), m_names = m_cursor = new (store order), padA[32] volatile store in the loop (frame +0x28 the original has for a real local). Still differs: that one dead padA store (1 insn, shifts jumps by 5 bytes); real 32-byte local not identified (unused arrays vanish; number[64]/struct forms 117 insns).
Matched 2026-11-04 with char number[32] at function scope (after `names`): the frame is then 0x80 and the resize(0) temp sits at esp+0x60. Earlier: char number[80] (no padA) gives frame 0x80, insdiff --norm 0, differs only in the resize(0) temp slot (esp+0x40 vs 0x60: one 80-byte array sorts below the 0x30 temp, original = several <48-byte loop arrays); unused/Touch()/inline-local/struct-with-inline-dtor pads all vanish.
Tried 2026-11-01: ~27 variants of the 32-byte pad (volatile unused arrays/structs vanish; conditional uses, number[64], pad at function/loop/after-ctor positions); best is the volatile store after `total += 3` in the loop (43->37 insns differ). Still differs: that one dead padA store (+5 bytes shifts every later jump); the real 32-byte local is unidentified; permute -r 40 found nothing.
Creates DirectInput, names the players ("<text 0x94> <n>"), fills the
action format and maps each player's devices. Returns the HRESULT.

## 0x4974c0 `void ForceEffect::SetParameters(int a, int b, int c)`

Old history:
Same switch and field values as the original (the condition cases leave the DIEFFECT beyond the

## 0x496b30 (exact 2026-12-22, iteration 302)

```
// Same control flow and case order as the original; still differs in register allocation (controls in ebx,
// i spilled), the tail merging of the pow/SetThrottle/SetBrake calls and 8 bytes of size.
// 2026-12-05 (math.h f-wrapper sweep): 577 -> 576 bytes (1120 vs 1128), 144 -> 138 insdiff lines: powf(stale, DAT_..) for all five `(float)pow` sites.
// 2026-12-06 (rung 10): 576 -> 180 differing bytes, size 1128 = original. Levers: guarded do-while (`j = 0; if (j < count) { od = data; do {..} while (++j, od++, j < count); }`)
// reproduces the loop entry/back-edge; `int pressed = od->data != 0;` declared BEFORE `int value = od->data;` (value lands in ecx, pressed built in eax);
// `float* scale` declared before `float* min` (original pushes the scale pointer first); case 11 uses powf(fabsf(stale), ..) without the extra store (+8 bytes).
// 2026-12-06 (rung 10, tail-merge): tried and reverted, no gain over 180. goto into case 11's arms (needs `float x;` split from its init; compiles, case 2/3 then fstp+reload instead of fst because a label empties the x87 stack: 3 fewer tail bytes wrong but 2 hunks of fst/fstp); arms/cases as `powf(stale = fabsf(..), C)` vs statement forms (36 combos, identical output); distinct locals per site; arm order swapped (then case 2 jumps forward but case 3 merges back: the FIRST arm is always the surviving anchor, the second arm always jumps back to the earlier case); cases/case 11 reordered in source (layout no longer matches, 356+ bytes); early-`break`/goto/split-if forms of case 11.
// Still differs: VC6 tail-merges the case 2 throttle pow/SetThrottle block into case 2 itself (case 11's else arm jumps back); the original keeps both pow tails in case 11 (cases 2, 3 jump forward).
// 2026-12-09 (rung 1): 180 -> 18 differing bytes (instruction stream identical). Lever: case 2 ends in `continue;` instead of `break;` (different jump target flips the tail-merge anchor so cases 2/3 both jump forward into case 11). Left: stale/value+x frame slots swapped (original stale=esp+0x10, value/x=esp+0x14); declaration moves of stale/x/value, scope moves, extra locals, refcount rewrites (about 70 compiles) did not move them.
// 2026-12-09 (slot pass, ~60 compiles): slots are {value,x1,x11} at esp+0x14 and {stale} at 0x10 in the original, swapped in ours. Declaration scope/position of stale, value, x (function, loop, device, switch level: 25 variants), folded x expressions, split/fused stale stores, int/long/float value, stale hoists in case 11: all byte-identical (18 bytes). Only a separate stale2 in case 11 flips the order (VC6 orders slot groups by total refs, stale group needs more refs than the value+x group) but costs an extra slot (20 bytes).
// 2026-12-09 (rung 3, ~60 compiles): no gain over 18. Per-case locals for the stale temp in cases 1/2/3 put them at esp+0x10 and the value/x group at 0x14 (the original's order, 20 bytes) but case 11's uninitialised reader then lands in reacquired's slot (0x20); `float a = stale0` form 12 bytes, still stale0 in the wrong slot (it needs the same rank as the three locals). Also no change: fewer stale refs (cases 2/3 powf(fabsf(..)) direct), pressed from value (+4 bytes), raw/x/y splits of x, steer local in case 1 (own slot), stale at loop/device scope with local copies in any subset of cases 1-3.
// 2026-12-09 (rung 6, 67 compiles): not a symbol-table reactor. 0..30 unused typedefs at file top, after the last include, and right before Poll (odd counts), plus 1-5 dummy functions before it, and Poll moved to the end of the file: all stay at 18 differing bytes. The file has no naked/asm function, so the naked-predecessor effect does not apply.
// 2026-12-13 (iteration 129, rung 3b, ~42 compiles): no gain over 18 (stale/value+x slots 0x14/0x10 swapped). stale as float[1]/struct (+4 frame, 48 bytes), volatile (+44 bytes), double, init 0, address-taken ptr, `float& stale` pun (23); self-assign/+=0/*1 ref inflaters (optimised out, 18); x at function scope, x+=x forms, long/LONG value, value-first (584), bool pressed (603), od->data direct (630), stale moved to for/device/after-data scope, reacquired order: all 18 or worse.
// 2026-12-13 (iteration 131, rung 3b, ~145 compiles): 18 -> 8 differing bytes (18 -> 2 insns), frame now exact. The original's case 11 arms read slot 0x10, which is case 11's own x (just stored and sign-tested), so they are powf(fabsf(x), ..), not an uninitialised read of the shared temp: with that, x11 and the case 11 fabs temps share 0x10 with case 1's steering value and value/x1 take 0x14 (no cross-iteration `stale` is left; cases 2/3 now pass fabsf(..) straight to powf, same bytes). Left: at both outer-loop back edges ours reloads edx=this before eax=player*20 (original: eax first). b0 (arms reading stale) had the right order; it flips with case 11's reads, not with stale's liveness (stale read after the loop, L1) or x11's count alone. No effect (all 8 bytes): stale/steering scope (fn/for/do/case), case 2/3 named vs direct, `x = fabsf(x)` or a named fabs local in the arms, x one name for cases 1/11 (12), local declaration order (info/count/data/j/od/i), Acquire `>= 0` form (identical), ++i, InputDevice&. Also measured: a never-assigned float read in the arms (the old 'bug' reading) is placed like an empty-range variable that joins the most recently created slot: with 2 refs it lands in reacquired's slot, 3 in count's, 4 in steering's (the original layout), 5 in value's; no code-neutral +2 exists (redundant `else if` tests, unreachable reads, copies are all dropped before counting).
// Merge review 2026-12-13: merged. This is a behaviour fix as well: case 11's two arms read case 11's own x (slot 0x10 holds
// it in the original; that code is byte-identical now), not an uninitialised `stale`, so the earlier "bug in the original" reading
// was ours. 18 -> 8 differing; the frame is exact; left: the this/player*20 reload order at both outer back edges.
// 2026-12-13 (iteration 132, rung 3b, ~300 compiles): no gain over 8. Confirmed x11 really is at 0x10 (the fstp/test [esp+0x14] sit after `push 0`). Byte-identical but no flip: this-> / self alias, int i, ++i / i += 1, swapped or negated loop test, pointer/begin()/(m_players + n)/[-1 + player] spellings of both m_players[player - 1] uses, begin()[k]/+k spellings of m_devices[..] (12 combos), entry orders of reacquired/i, `controls == 0`, the per-case scale/min pointer locals dropped (all 15 subsets), fabsf vs (float)fabs at all five sites (31 combos), x11 scope (fn/loop/device/do), DWORD/long/unsigned& puns and a one-use bits temp, 1-12 dead int locals before the loop or in case 11. Flips the order but changes code: one arm without x (x11 count 4 -> 3), an extra call in case 1 or 3, a loop-carried `stale` written in cases 1-3 and read by the arms (frame then swaps value/stale; with `stale = fabsf(stale)` in the arms the frame is right but the fabs/fst tails cross-jump and x11 moves to its own slot). Adding a `this` reference, a player*20 reference or another call in case 11 does not flip it, so it is not a this-vs-temp count tie.
// 2026-12-13 (iteration 138, rung 3b, ~55 compiles): no gain over 8 (reload order at both back edges unchanged). The two reloads restore the loop-head registers (eax=player, edx=this, ebp=i); no spelling reorders them. Byte-identical: one extra USED local anywhere (first-pointer alias, device alias, appData id, Controls* alias, offset/calibrated/count copies, int result, InputDevice&, this alias, player copy), loop forms (--i/++i, (int)i, helper-in-condition or index via __forceinline free functions with either argument order), `player;`/(void)player/this; no-ops at the top, reacquired declared late, i declared outside. Worse: cmp reversed (10), while/!= loops, hoisted PlayerDevices* or int base (code changes, 560-800), dropping device/value locals (600+).
// 2026-12-13 (iteration 139, rung 3b, ~32 compiles): no gain over 8. Scripted sweep of N = 1..16 INITIALISED unused `int padK = 0;` locals (lever s), at the function top and at the start of the outer loop body: every N stays 1128 bytes / 8 differing (back-edge reload order unchanged), so no period-8 reactor here.
// 2026-12-16 (iteration 249, ~14 compiles, no change kept, still 8 bytes): `int reacquired = 0;` above the null check, count/data declaration swap (both byte-identical); loop test spelled `size() > i` (10 bytes), `i != size()` (687), a for(;;) with the test as an inner `break` (8), an `index` local for the m_devices subscript (8), a `std::vector<int>& list` alias for both m_players[player - 1] uses (794, size 1124), `.at(i)` (1160), `(unsigned)` cast on size() (8), `player--` with m_players[player] (778). The reload order at the back edges (eax = hoisted player*20 temp first, then edx = this) did not move.
// 2026-12-17 (iteration 256, math-level sweep): fabsf back to (float)fabs at the five sites: no change.
// 2026-12-18 (iteration 268, ~6 compiles, levers of iterations 264-267): still 8 (back-edge reload order). `this->DigitalSteering`
// (a thiscall member: the original loads ecx from this's home before the call), `DAT_00569e5a != 0`, `SetThrottle(0)`, and
// `if (device->Acquire() >= 0) reacquired = 1; continue;`: all identical. Lever (a) does not fit: the frame is exact and `this`
// (0x2c) ranks above the player*20 temp (0x34) in both builds, yet the original reloads the temp first, so the back-edge order is
// not the slot rank order. (b) / (c) / (d) are already in place (case-11 x shares 0x10 with case 1's steering; per-case blocks).
```

Moved from the source on 2026-12-25 (iteration 361); Bal removed, a call that did nothing, one inline site more in Init (same bytes without it)

```cpp
static inline int Bal(int a) { return a + 1; }
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    Bal(1);
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
        InputDevice& entry = m_devices[i];
// ----
device->EnumEffects(AddEffectType, &entry, 0)
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x495a60: "input: forced enumeration"
- 0x496240: "add device: ref"
- 0x496300: "release"
- 0x496460: "input addref[%i]", "release [%i]", "release [%i]"
- 0x497060: "stop forces", "unacquire devices", "cleanup devices"
- 0x4974c0: "WARNING!! SetForce failed for frictional force.", "WARNING!! SetForce failed for constant force.", "WARNING!! SetForce failed for periodic force."
- 0x497a50: "failed to set gain"
- 0x497c60: "delete effect - numefus: %i", "numref %i"

AddDevice 0x496240: 1.00 has Acquire, AddRef, log; 1.01 has AddRef, Acquire. The log stands behind AddRef. MapDevice 0x496460: 1.00 counts after the log,
in the AddRef call. The SetParameters, SetProperty and Release results are only used by the log. "cannot disable autocenter" of 1.00 has no place in 1.01.

## Notes moved from the source (2027-01-01)

### ForceEffect::SetParameters 0x4974c0

```text
Updates the effect parameters on every device: a constant force (type 1), conditions (types 4, 8)
or periodic effects (types 2, 0x20-0x100). Type 1 reads its magnitude from `a`; the condition types
take coefficients, the periodic ones a magnitude and period.
Case 1 copies `a` into a local magnitude (typeParams = &magnitude, not &a: the original stores it per iteration);
the effect memset comes before the periodic memset; the type-parameter stores are in the order the original emits
them, because VC6 keeps stores to a zeroed struct in source order relative to the argument loads.
History: analysis/history/controller_input.md
```
