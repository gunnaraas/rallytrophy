# Attempt history: src/record_table.cpp (formerly src/unk_48fe20.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x48fe40 `void RecordTable::FUN_0048fe40()`

2026-12-04 rung 0: fixed 1 relocation target (GetSystemTime, not GetLocalTime)
Plain indexing; the byte pointer at unk1f declared before the memset anchors the strength-reduced loop pointer
at +0x1f (with record->unk1e/unk1f stores it anchors at +0x1e).

## 0x490050 `int RecordTable::FUN_00490050(ScoreRecord* record, int a, int b)`

Matched 2026-11-20: every record access written as the plain indexed expression RT_REC (no first/p/key locals);
VC6 does its own CSE and strength reduction. Earlier attempts kept below.
Insert by the 0x54 time into the list of the stage and the list of the car class.
Same structure and size as the original; register allocation differs (key/record/first end up in other registers).
Tried 2026-10-30 night: declaring i after result (i gets ebx) and `!a ? 0 : a*11+2` (jne layout) took 70->61; indexed loops, key/first order, self pointer, tp++ walkers did not help; original keeps this in ebp, key in esi, first in edi, ours allocates them differently (330 vs 341 bytes).
Tried 2026-10-31 re-pass: char* p computed from the base (records + list*230*0x60 + 0x54) beside first took 61->43 insns; ~45 variants (decl-order permutations, list/key forms, volatile record/this, rederived first, first[i] stores) stayed at 43; original keeps this in ebp/record in eax short-lived and spills list into the key slot, ours puts this in eax and record in ebp (332 vs 341 bytes).
Pass 2026-11-15 (r18): second loop with fresh locals (l2, f2, p2, k) keeps this in ebp like the original: 43 -> 35 insns, 332 -> 328 bytes; first-block decl permutations, scoped i in loop 1, key forms did not move it.

## 0x4901b0 `int RecordTable::FUN_004901b0(ScoreRecord* record, int a, int b)`

Matched 2026-11-20: every record access written as the plain indexed expression RT_REC (no first/p/key locals);
VC6 does its own CSE and strength reduction. Earlier attempts kept below.
Insert by the 0x58 time.
Same structure and size as the original; register allocation differs (key/record/first end up in other registers).
Tried 2026-10-31: i declared after list (i gets ebx-like early zero not reproduced) took 70->61; i before/after result, chained init, indexed first[i].time, block-scoped time, key/first order did not help; original keeps i in ebx, key in esi, first in edi, ours puts i in eax (330 vs 341 bytes).
Tried 2026-10-31 re-pass: char* p = records + list*230*0x60 + 0x58 stepped by 0x60 (61->43), then second store as first[i] = *record (43->35); ~30 variants (decl orders, ternary forms, volatile p/this, result placement, first derived from p) stayed at 35; still ours puts key in edi and this/record swapped vs original (this in ebp, key esi, first edi).
2026-11-11 (permute.py with the new mutations): `int i = 0` before `list += b + 3` and `i = 0` before the class
list expression give the original's first half (this in ebp); 35 -> 13 insns. The original recomputes the last
store from list and i (exact size with that form, but then this/record swap registers throughout); 128 ordering
combinations, all 720 declaration orders and eight zero-first forms did not combine the two.
2026-11-18: flat second store records[list*10+i] (also via this-pointer, first-based, hoisted idx before/after first, flat compare, first[i].time compare without p) all regress 14 -> 56..96 insns (this/record swap, this in eax); no variant kept.
Pass 2026-11-16 (r21): fresh locals (l2/f2/p2/k) in the second loop, with or without a fresh counter, regress 13 -> 35 insns here (this form needs i reused); fresh f2/p2/l2 with i reused stay at 13; recomputing the last store from list+i gives exact size but 54 insns.

## 0x490310 `int RecordTable::FUN_00490310(ScoreRecord* record, int a, int b)`

Matched 2026-11-20: every record access written as the plain indexed expression RT_REC (no first/p/key locals);
VC6 does its own CSE and strength reduction. Earlier attempts kept below.
Insert by the 0x58 time, without the +3 list offset.
Same structure and size as the original; register allocation differs (key/record/first end up in other registers).
Tried 2026-10-31 night: i first + result = i, (!a ? 0 : X) + b gave 70->68; a?X:0, if-form, indexed first[i].time, record-pointer loop, base alias, key/first predeclared, volatile key did not help; original keeps i in ebx, key in esi, first in edi, time in ecx (ours: i eax, key edi, time esi).
Tried 2026-10-31 re-pass: char* p = records + list*230*0x60 + 0x58 stepped by 0x60, second store as first[i] = *record (70->35); ~30 variants (decl orders, p from first/&first->time, key/first order, volatile key, ternary forms) stayed at 35; ours puts key in edi and first in esi where the original has key esi, first edi (326 vs 339 bytes).
2026-11-11 (permute.py with the new mutations): `int i = 0` before `list += b + 3` and `i = 0` before the class
list expression give the original's first half (this in ebp); 35 -> 13 insns. The original recomputes the last
store from list and i (exact size with that form, but then this/record swap registers throughout); 128 ordering
combinations, all 720 declaration orders and eight zero-first forms did not combine the two.
Pass 2026-11-16 (r21): fresh locals (l2/f2/p2/k) in the second loop, with or without a fresh counter, regress 13 -> 35 insns here (this form needs i reused); fresh f2/p2/l2 with i reused stay at 13; recomputing the last store from list+i gives exact size but 54 insns.

## 0x490470 `void RecordTable::FUN_00490470(const char* file)`

Was: NONMATCHING, 2 bytes (the 23-slot reloaded into esi in the original, ecx in ours).
2026-12-04 (rung 5): permute.py 3 seeds x ~95 rounds x ~15 variants (about 4000 compiles, 63 min), reorder.py on the store block (search space exhausted), 54 base/h/e/c type combinations, counts temp/split/post-increment forms, h+base+3 and 3+base+h orders, record fields re-read from the slot, unk5c order: all still 2 bytes (esi vs ecx).
2026-12-03 (agent): ~45 more (store order, c as int/unsigned/char/pre-decrement, counts[c] split or via temp, base+h+3 permutations in either or both stores, h from 3, record at e-loop scope, memset size, ternary form, field assignment order): still 2 bytes.
2026-12-03: ~14 more (counts[c] split/temp/commuted forms, record/old declared at h/g/function scope, c from old.unk24, loop h from 3, store order): still 2 bytes (esi vs ecx).
2026-11-20: 543 -> 2 differing bytes (929 = 929) by dropping every cached local: RT_REC(base + h, k, e) written out at each use
in the first format (no record pointer), RT_REC(base + h + 3, ...) in the second (no hoisted +3), c = unk1f - 1 with car c + 1,
and counts[c]++ (unsigned char) as the index. Residual: the 23*(base+h)+70 slot is loaded into esi in the original, ecx here
(`mov esi,[esp+0x10]; add eax,esi`). No change from ~45 variants + permute.py (30 rounds): operand orders, raw index expressions,
count pointer/reference, index/list/car locals (all worse), shared or unsigned loop variables, continue form, unk5c/time order.
Earlier history (cached-pointer forms, 914-918 bytes, 77-94 insns) is in git.
Loads the highscore file: the current format is the whole table, enciphered; the older formats are converted.
2026-12-04 rung 6 (agent, ~65 compiles): RT_REC as byte-arithmetic/&arr macro, free or member Rec() accessor (worse: 913 bytes), h-loop body as forceinline/inline helper (all 24 parameter orders: same 2 bytes), trivial predecessor, load after save, counts at function/g scope: no change; the esi/ecx pick looks independent of context.
2026-12-04 (loop rung 7): ~62 more variants (index types, counter temps, hoisted record/old, memcpy/zero loop): the same 2; counted `left` loops, list/count views and a slot reference go far worse (100-750).
2026-12-04 (rung 10): exact. The rank is read into an int first (`int n = counts[c]; *RT_REC(.., c + 1, n) = record; counts[c]++;`): the zero-extended count is then evaluated before `c + slot`, so ecx is taken when the slot is reloaded and VC6 picks esi. `counts[c]++` inside the index, or an `int n = counts[c]++` temp, evaluates the count after the sum (ecx free). unsigned n also matches; char/short/unsigned char n do not.

## RecordTable::SetDefaults 0x48fe40 (2026-12-28)

The pointer `char* p = &record->carModel;` with `p[-1] = 0; p[0] = car;` is gone. The plain member assignments are exact when
`nationality` and `carModel` are set before `date = now`; in the other order (date first) 9 bytes differ, which is what the
pointer had been compensating.

## Notes moved from the source (2027-01-01)

### RecordTable::LoadRecords, 0x490470

RT_REC(base + h, k, e) is written out at each use (no cached locals); the rank is read into an int first:
`int n = counts[c]; *RT_REC(.., c + 1, n) = record; counts[c]++;` (picks esi for the slot reload).
