# Attempt history: src/car_setup.cpp (formerly src/unk_465e90.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x465e90 `void Car::FUN_00465e90(int value)`

2026-12-03: matched with a volatile d[2] store in Put3x (fakematch); earlier history follows.
2026-11-18 iteration 17: Put3x copy1/copy2 as swapped statements or one 8-byte pair copy: same 4 bytes; int locals for the two values 33-34; d[0] = v0 before or between the copies 10.
2026-11-18: Put3x holds the x[0] product in a local (`float v0 = k[0]*d[0]; copy1; copy2; d[0] = v0;`): x[0] fstp now precedes the next lea; raw 4 -> 2 lines (1 insn: copy1/copy2 stores swapped, ours copy2 first). No change from: double temp + (float) cast (worse 12-26), x0 store helper, named/by-value temp, Bal(1) 3/6/9, copy-order/scale-order permutations (all >= 2, mostly worse).
2026-11-17 (Claude): zFriction through Put2x (copy0, k-first scale0, copy1, d-first scale1): 4 -> 2 insns. Left: x[0] fstp after the next GetVector2 temp lea in ours (orig stores first); all 90 legal Put3x statement orders and a Put2c helper for c: no change.
1649 vs 1644 bytes. Strings (PathString: out-of-line _Tidy, inline assign), the nine key-template copies, the
digit patching and the per-surface fld/fmul/fstp sequence match; open: the induction pointer is biased to record+0x10
(original +0x18), the digit chars are kept in cl/dl (original al), and the runtime_error copy inlines _Tidy (original
calls 0x402700).
Tried 2026-10-31 (second pass, 87->35 insns, size now 1644 = original): 6 trailing discarded Bal(1) keep the runtime_error _Tidy out of line (4 do nothing, 6-12 same); int tens/ones + (char)(t+'0') puts the digits in al; a float* cp induction (zStiffness.v[2], cp += 16) gives the original +0x18 bias. Still differs: value lands in ebx instead of ebp when cp exists (any cp placement, volatile reads of value tried), and the fld/fmul operand order of the vec3 scales (expression form, temp k, volatile all leave it). Earlier: byte-cursor induction (sibling 0x45e480 idiom) for all or only the first four stores moves the bias only to +0x14 or breaks ebp allocation; remaining diffs are EH/string setup, digit regs (cl/dl vs al) and fld/fmul operand order of the vec3 scale.
Tried 2026-10-31 night (third pass, 35->32): per-scale `{ float c_ = cp[k]; cp[k] = scale->f * c_; }` is the best of ~45 variants (named s/c temps, interleaved store/scale order, flips, value/cp/scale/i placement and k-copies, volatile all worse or equal); still differs: value in ebx not ebp (inline PathString strlen temp takes ebp), movs/mov-esi scheduling, and fld/fmul operand order of the vec3 scales which VC6 will not flip.
2026-11-11: the record and cp are now derived from surface[i] inside the loop body (no hand-walked pointer) and the
four scalars are stored through the record: value is back in ebp and the string setup matches (100 -> 89 bytes).
Left: the stepped pointer sits at record+0x14 (original +0x18) and the x scale of each vector is fld scale/fmul
value in the original; `*=` and `scale * cp[k]` forms (115), cp shifted by 1-2 floats, and all 7 mixes of
cp/record destinations for the first vector copy leave the offset at +0x14 or +0x10.
2026-11-16: per-element multiply form (scale-held-in-local `{ float c_ = scale; cp[k] = c_ * cp[k]; }` on x[1],x[2],c[1],xF[1]) flips fld operand order like the original: 89 -> 77 bytes, 46 -> 44 insns. Still open: z-vector int-store/fmul interleave and scale-first order on z[0], x[0], c[0], xF[0].
2026-11-17: cp = &zStiffness.v[1] (indices shifted -1) gives the original +0x18 bias (44 -> 10 insns); __forceinline Put3 (z) / Put3x (x) / Put2y (xFriction) helpers (copy0, scale0 scale-first, copy rest, scale rest) fix z[0], x[0] and xF[0] operand order: -> 4 insns. Left: x[0] fstp sits after the lea of the next temp (orig before), c[0] fld/fmul order (c0 scale-first or Put2x/Put2y both worse).

## 0x466520 `void Car::FUN_00466520(int value)`

Was 100 vs 111 bytes: the original re-reads setup.value[2] from [this+8] before the 2nd..4th table loads; we kept it
in eax. Tried plain stores (int copies), SetRate helper, inline getter for the index.
2026-12-04: exact once the four rates are `wheel[n].rate` of a typed CarWheelSetup array (stride 0x34, 0xce8 up to
the drivetrain) written through a forceinline SetRate(v, n, rate): the store through the array keeps VC6 from
forwarding the setup index (agent found it with a padded-struct cast; the typed array gives the same bytes).
SYMBOL: ?FUN_00466520@Car@@QAEXH@Z
original: FUN_00466520
Suspension preset: the four setup-derived values are stored before the four ApplyWheel calls.

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
static inline int Bal(int a) { return a + 1; }
// ----
static __forceinline void SetRestLength(
```

## 2026-12-28 (iteration 364): `Car::LoadTyreDynamics` 0x465e90 without helpers

The five Scale helpers are gone: TyreF2 and TyreF3 have `operator*=`, and each vector is read and then scaled (`surfaces[i].zStiffness *= scale.zStiffness`). A free
function in its place gives 316 bytes (the inline share of the error message is 5 nodes too large). The last 8 bytes, two operand orders, came from the index of
the scale record: `tireSets[setup[0]]`, not `tireSets[value]`. `surfaces[i]` is written out each time; through a reference 8 bytes differ.

`Car::SetSuspensionPreset` 0x466520, still tagged: pointer, reference and value forms without the setter give 102 bytes, an accessor for the rate 100.

2026-12-28 (iteration 365): `Car::SetSuspensionPreset` 0x466520: the setter is a member, CarSpring::SetRest (was the free helper SetRestLength).

## Notes moved from the source (2027-01-01)

### Car::SetSuspensionPreset (0x466520)

which takes the damage into account. The four rest lengths are stored before the four calls.

## Car::SetSuspensionPreset 0x466520, 2027-01-02 (tag kept)

Plain stores 55 bytes, from `value` 55, as two chained stores 46.
