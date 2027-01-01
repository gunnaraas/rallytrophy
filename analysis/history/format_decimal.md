# Attempt history: src/format_decimal.cpp (formerly src/unk_401000.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4013c0 `void RecPool::Push(Car* car, int clock)`

Was: NONMATCHING. Sampling/playback behavior matches the observed PE paths; current candidate is 558/579 bytes with 451 differing bytes, primarily frame and register allocation. Plain PE/object comparison.
2026-11-17 (~34 variants, 41 insns): car/clock ebx/ebp swap is use-count driven: a redundant `&& clock >= *(int*)nx` loop test swaps them (32 insns) but costs 2 bytes (cmp form); inert clock uses, Lerp helper, store orders, loop forms: no effect.
Tried 2026-10-30 night: volatile self copy of this (spill slot), else-arm cur=0, volatile c->time compare, >=0x28 (169->59 insns); still differs: car/clock registers swapped (ebx/ebp), 'mov dl' byte load vs dword, so the Lerp8 arg reloads differ.
Tried 2026-11-01 re-pass: ~30 variants (m0 read before self store, volatile mode/clock/car/player reads, local copies of car/clock, named Lerp8 temps per call, volatile 0x1350 byte store, early/late player load, extra clock uses); none moved the ebx/ebp swap (use-count driven) or the Lerp8 byte-arg register order; best 57 vs 59 insns differ, not an improvement in kind.
Pass 2026-11-16 (r21): 59 -> 41 insns differ (158 bytes) by storing 0x134c (r) after the last Lerp8 store; ~140 variants (named Lerp8 temps x32, store permutations, typed Car members, extra clock uses) did not move car/clock to ebp/ebx (only a redundant `&& clock >= *nx` loop test flips it, +2 bytes) nor delay the Lerp8 fstp as the original does.
2026-11-18: volatile c-compare replaced by `*(int*)cur == clock` (reads the member, no CSE with c): same 579/158, one volatile fewer. Removing `self` volatile (this spill) puts this in ebp/clock spilled (577 bytes, 446); with it removed AND a redundant `&& clock >= *(int*)nx` loop test, ALL registers match the original (this=edi car=ebp clock=ebx, insns 116->83) but the compare is `mov eax,[esi]; cmp ebx,eax` = 581 bytes/344 diff; ~25 free-use forms (copies, clock-=tm, dup compares, locals for mode/tail) fold away or add code.
2026-12-05 (rung 10, ~75 compiles): 158 -> 0. Typed program: Player* player = car->player, RecSample/CarStateView members (registers car=ebp clock=ebx then fall out without the volatile `self` copy); t as `t = clock - a; t /= b - a;` (fidiv slot); throttle/clutch/damage/handbrake through an inline setter (fstp sinking).

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline int RoundF(float v)
```

## Notes moved from the source (2027-01-01)

### unit borders

Float formatter (0x401000), its own TU: the ctype<wchar_t>::id initialiser pair 0x4010e0 ends it.
