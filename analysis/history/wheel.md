# Attempt history: src/wheel.cpp (formerly src/unk_46c2c0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x46c2c0 `Wheel::Wheel()`

Was: NONMATCHING 317/317, 8 bytes (normal.y store before pop edi).
2026-12-04 rung 9: exact. normal set by one SetVector(v, x, y, z) helper (x, z, y) and forceA by ClearVector (z, y, x); either helper alone stays at 8-17 bytes (~1180 variants: per-component helpers, volatile z/x/touching, y position grids).
2026-12-04 rung 7: 144 x/z/y statement-position grids (best still 8), y via Wheel* helper, second __forceinline helper, local/pointer/int/double forms of y (66), chained/reversed touching/active, forceA, surface/steer, unk318/31c orders: no byte below 8.
2026-12-03: ehmap shows nothing missing (vec124 and normal/params/forceA/torqueB already typed); x/z swap or chained, `float one` y, early y: 10-66 B, no gain (still 8).
2026-11-18: F11 chains (x=z=0 either order, y before/after), x/z helper with plain y (66 bytes: y sinks to the very end, pop edi before x/z), y at every later position, y grouped in helper with x/z/touching/active, Z-only helpers, y via float& / One(): all 8 bytes (helper y) or 66 (plain y); none moved pop edi past one store.
2026-11-16 round 12: SetNormalY moved to every later statement position (2-3 insns worse), helpers for x/z, y+touching/active, flat/volatile y at every position: none beat 1 insn. pop edi always lands right after the y store (original: after z, before y).
2026-11-16: normal.y via inline SetNormalY (no volatile) 27 bytes/2 insns -> 8 bytes/1 insn; only the y store still lands before pop edi (original after). Vec3 ctor (init list 11 insns, body temp 15), flat x/y/z permutations, helper/reference/pointer forms all 2+ insns.
2026-11-12: the early ecx reload is the epilogue's fs:0 restore load; the original schedules it before the x/z stores and the y=1 store after pop edi. Whole-vector forms (inline Set helper, Vec3(0,1,0) temporary or named copy, static const, x/y/z orders) are 2 insns or worse (temporaries add a 16-byte stack copy).
Same size (317). Making only normal.y volatile reduces the mismatch from 66 to 27 bytes, but the target reloads ecx
before the three stores and pops edi between z and y; this build reloads ecx and pops edi afterward. Volatile x or z
individually, with y volatile, leaves the 27-byte diff unchanged. Plain objcmp.
Tried 2026-10-30 night: volatile on x/z/y/touching/active in 14 combos plus reorders of the normal stores; best stays 27 bytes (y volatile only), none moves the ecx reload or pop edi.
Tried 2026-10-31 re-pass: ~20 more barrier variants (this-cast volatile on x/z/y, Wheel* volatile self, volatile touching/active, volatile dummy reads of x/touching, y moved after touching) all >= 2 insns/27 bytes or worse; permute.py -r 40 stayed at (2, 27); ecx reload + pop edi still land after the y store.

## 0x46d5d0 `void Wheel::IntegrateSpin(float dt)`

Was: NONMATCHING 281/281 bytes, 2 differing (2026-12-04): brakeTorque/wheelTorque spill slots swapped.
2026-12-04 rung 9: exact. The "swapped slot" was a semantic bug: the original's in-branch fadd/fstp [esp+8] (after push edi) is the I slot, so the drivetrain term adds to the inertia, not to wheelTorque.
Was: built 281 vs original 281 bytes, 22 differing: original reads car->0x130 before the fstp and keeps lea edi; the zero-spin
branch is emitted first in the original (here last); original copies inertia/extraTorque into locals up front.
2026-12-03b: 22 -> 18 bytes: af/as float temps with `af > as` fix the fabs load order and compare direction; left: stack slots of I/wheelTorque swapped, car->0x130 load/lea edi (20+ declaration/split-decl/helper variants no change).
2026-12-04: 18 -> 2 bytes: ((WheelCar*)car)->drive used directly at both calls (no Drivetrain local/reference; fixes car->0x130 load + lea edi) and `I = 1.0f / I` reusing the inertia local (fixes I/wheelTorque slots); left: brakeTorque/wheelTorque spill slots swapped (0xc vs 8; decl order, += forms, expression forms no change).
2026-12-03: tried fabs(f) inline/af/as temps, !(>=)/swapped compares, declaration orders of I/wheelTorque/brake, Drivetrain* instead of reference: all >= 22 bytes.

## Wheel::UpdateForces 0x46c790 (exact since 2026-12-23, iteration 319)

Moved unchanged from the comment above the function.

```
// 2026-11-18 (not kept): lon normalise in the double-held form (double zv/yv before the lon compare, l = yv*yv + zv*zv + lx2, zv = sqrt(l), double k / float kf): norm 779 -> 744 and 3509 -> 3512 bytes, but raw 1190 -> 1200 and lonLen2 would be compared at double precision; same form on lat is worse (818-841). Largest size hunks: torque add (orig has no fstp [ebp-0xc4] group / EH state 0xd store), peakLat2 fstp+fld vs fst.
// Pass 2026-11-16 (L1): lon sqrt argument written as y*y+z*z+lx2 (not CSE'd with lonLen2, which is z*z+y*y then +lx2; same sums, commuted operands); 388->385 insns differ, 3501->3509 bytes. Tried: lat sqrt recompute (insns 387-391, bytes 3525), g4 reassociated sum (rejected, changes order).
// Pass 2026-11-13: ld assigned inside the && condition, torque add via inline WheelAddTorque(FUN_004203e0(...)) (uses the returned eax), arm built as a Vec3 argument temp; 412->388 insns differ, 3511->3501 bytes.
// Re-pass 2026-11-01: float-sum audit vs original fadd order; fixed latVel/lonVel (x,z,y chain), latLen2 (y,x,z chain), blendSpeed and slip relax (K before unk2ec); all other sums and field reads already agree; 420->414 insns differ, rest is frame size 0xfc vs 0xe4 and x87 lifetimes.
// Tried 2026-10-30 night: ~16 variants (load int local 433->420, vel field-wise, Vec3/array localPos, decl order, volatile S/ld, slip copy, fy/L2 split); remaining diff is frame size 0xfc vs 0xe4 (asm pointer temps share float slots in the original), missing EH-state store timing, and x87 lifetimes.
// 3506 vs 3573 bytes (2843 differing bytes). Stiction vector declaration groups reproduce target EH transitions 8,
// 0xb and 0xd before the scale, subtraction, and output stages (REA Evidence
// ev_e435fac9d046ad9215a458d11ef7434b9660e6fc42ca1f6de1e8904630099a6d). Remaining differences include stack slots
// (target asm pointer temporaries share slots with float locals), x87 lifetimes, and store scheduling.
// 2026-12-05 (math.h f-wrapper sweep): 2857 -> 2847 bytes, size 3509 -> 3505 (orig 3573), 553 -> 545 insdiff lines: sqrtf/sinf/cosf/atanf for 11 of 12 `(float)sqrt/sin/cos/atan(..)` sites (greedy over singles; the remaining (float)atan site stayed). Not exact.
// 2026-12-05 (asm->inline-helper sweep): inertia transform and cross as X87Xform/X87Cross calls with direct arguments (the point2/matrix2/result2 and a/b/result pointer locals were the hand-written parameter homes): insdiff --norm 547 -> 491 lines, 2847 bytes / 3505 size unchanged; WHEEL_XFORM_ROW/WHEEL_CROSS macros dropped. Not kept: X87XformT for the contact point (547, 3508), a file-local rotation helper for axle/forward (490 lines but 2854 bytes).
// 2026-12-06 (structure pass): 2847 -> 2526 bytes, size 3505 -> 3515 (orig 3573), insdiff --norm 691 -> 578 lines. Worked: `vel` and `arm` declared at first use (EH state 4 now stored right before the FUN_004204f0 call, as in the original; states 4/6/8/0xb/0xd at the original sites), `arm` as a fieldwise Vec3 declared before the body->force adds (orig sequential x,y,z stores), `ld` as an address-taken float local (original keeps the load in a stack slot; the int form is 2851 bytes). Not kept: lon z held in a float local / ref temp (lon z is read straight from the call result in the original, never stored; every form gave 2524-2827 bytes but larger size), POD arm (EH state 0xc), WheelBody::velocity as Vec3, forceinline Vec3-returning arm helper (not inlined by MSVC6), Vec3 lon at first use (extra EH state), fabs CSE variants (original re-reads fabs(lonVel) in the slip-ratio division), params.z/rest/lonN operand-order variants (no change). Left: frame 0xf0 vs 0xe4 (arm is a separate slot; the original's arm shares the hidden-return temp slot), lon z kept in the x87 stack, localPos load order, fabs(lonVel) sharing.
// 2026-12-06 (merge review): the agent's address-taken `float ld` pun (2526 bytes) was dropped as steering for a partial gain; merged without it: 3510 bytes, 2851 differing (positional), insdiff --norm 491 -> 390 changed lines.
// 2026-12-09 (iteration 105, rung 2, ~70 compiles): calls.py's three `!` rows are name-only (same addresses 0x4204f0, 0x4b5850, 0x414330); retyping r = contact - centre to ScenePoint gave 3488 bytes / insdiff 269 (worse, not kept). Kept: `lonN = (g * slipRatio) / h` (insdiff --norm 258 -> 250, bytes unchanged). Not kept (steering): a one-use `float gg = g * g` (or `ll = lonN * lonN`) puts g on the x87 stack as in the original (246/247 lines, 3512 bytes): VC6 gives the register to lonN otherwise; the original keeps g in st and lonN in [ebp-0x10]. No effect: declaration order of r/axis/tmp (all 6 orders), F/arm in own scopes, effInv/k spellings, `S->latScale * load` orders, absLon local, const-ref lon temp (297 lines). Left: lon.z read from the call result and never stored (x87 only), frame 0xf0 vs 0xe4 (original: tmp shares arm's slot at -0xcc, r/axis at -0xe4/-0xd8, operator- temp at -0xf0), ld store at [ebp-0x24], fabs(lonVel) re-read in the slip-ratio division.
// 2026-12-13 (iteration 124, rung 3b, ~75 compiles): `ld` is now a float snapshot of `load` taken inside the && condition (`*(const int*)&(ld = load) > ...`, so the load happens after the active test as in the original) and read through `ld` at 5 sites (params.z, invLoad, lonForce, latForce, k); the other 8 reads stay on the member (greedy per-site pick): 3510 -> 3499 bytes (orig 3573), 2851 -> 2512 differing, insdiff --norm 250 -> 238 lines. Mixed ld/load use is the greedy optimum, not a derived rule; it may count as steering at merge (fallback = the pre-iteration source). No effect: lon length sum spellings (3513), slipRatio/blendSpeed/relax spellings, peakLat2 operand order, (double)(float)fabs in the lat relax (325, worse). Left: localPos load/store register order, lon z in x87, frame 0xf0 vs 0xe4, fabs(lonVel) re-read.
// Merge review 2026-12-13: the `ld` snapshot assigned inside the condition and read at 5 of 13 sites chosen greedily is
// steering (cf. the 2026-12-06 review); NOT merged, source unchanged (3510 bytes, 2851 differing, 250 lines).
// 2026-12-13 (iteration 135, rung 3b, ~84 compiles): 3510 -> 3547 bytes (orig 3573), 2851 -> 2477 differing, insdiff --norm 250 -> 160 lines. Kept (natural): the load test as FloatBits(load) (an inline by-value helper: its parameter home is the original's [ebp-0x24] store, which the merged `int ld` never made); member reads of load/unk26c/body->mass/body->invMass through file-local inline getters WheelLoad/WheelUnk26c/BodyMass/BodyInvMass (the getter result is loaded first and held in st, as at every original site: params.z, unk314, latForce, effInv/k; all 11 load sites, 3542 bytes / 197 lines alone); `u = u * u; unk310 = 1.0f - u`; `(load * unk31c) * unk310 * peakLat2` (same tree, the explicit group stops VC6 reordering the chain; a direct `load` read there gives the same); `dir = slip` after the lq/len lines and `dir.x *= inv` (orig loads slip.y/z then fmul st,st(1)). No effect / worse: localPos copy spellings, fabs(lonVel) forms (fabsf/double/absLon/fabs(unk2f0): VC6 CSEs every form; the original recomputes it in the slip-ratio division and the lat relax), float ld snapshot at all sites (296-304), volatile load reads (231), Vec3 X()/Y()/Z() getters (no effect on locals), Square()/roll-product helpers, limLon inlined, effInv accumulation forms. Not kept: FloatBits(spin) in the aligning-torque sign test (reproduces the orig [ebp-0x44] store but misses its `mov eax,edx` copy and shifts later scratch registers: 197 -> 206), lon length as one expression `z*z + y*y + lx2` (175-177 lines but 12 bytes smaller: the sqrt then reuses the sum). Left: lon.z/lat.z held in x87 (orig [z,y,z] stack), fabs(lonVel) re-reads, len fstp/fld reload, held spin product in the final torque, localPos load order.
// Merge review 2026-12-13: the one-use FloatBits/BodyMass/BodyInvMass/WheelUnk26c helpers are steering and were not merged; the load getter became the member Wheel::Load() (all 11 reads). Merged: 250 -> 179 lines (3510 -> 3536 bytes); the agent's full form was 160.
// 2026-12-14 (iteration 149, rung 3b, ~12 compiles): lon length as `lx2 = x*x; lonLen2 = y*y + z*z + lx2` in one expression (sqrt argument spelling has no effect): 3536 -> 3524 bytes (orig 3573), 2853 -> 2826 differing, insdiff --norm 179 -> 176 lines (373 -> 370 raw). Not kept (steering): double zv/yv for the compare (3548 bytes, 2795 differing, 373 lines), also in the sqrt/scale (3541, 2775, 376); lat length as one expression (373 lines). Left: lon.z/lon.y held in x87 straight from the call result, ld copy store at the load test, u/spin hunks.
// Merge review 2026-12-14 (iteration 149): NOT merged. Folding the lonLen2 assignment chain into one expression moves the size away from the original (3536 -> 3524 vs 3573) for 3 fewer lines.
// 2026-12-14 (iteration 158, rung 3b, ~42 compiles): size gap -37 -> -20: double locals for the lon components the original keeps on the FPU (`double zz = lon.z; double yy = lon.y; double xx = lon.x`, used in the lonLen2 compare only; the sqrt/normalise keep float reads), and `matrix = body->rotation;` repeated before the forward-axis WHEEL_XFORM (the original re-stores its matrix home for each block): 3536 -> 3553 bytes (orig 3573), 2853 -> 2589 differing, insdiff --norm 179 -> 169 lines. No further XFORM blocks in the original (its 4 x87 blocks are the 3 macro uses + X87Xform). Not kept: double f4 for unk2f4 in the lat relax (3531, 163 lines), fabs(-lonVel) in the slip-ratio division (reproduces the re-fabs but adds an fchs: 3541), double xx also in the sqrt (3548, 2515 differing, 171), zz/yy in the sqrt/normalise (3538-3555, 170-207 lines), u-expression operand orders (canonicalised, no effect), const-ref/field-wise lon copies (EH state change). Left: z copy store before the compare (orig reads z straight from the call result), ld store at the load test, fabs(lonVel) re-reads in slip-ratio and lat relax, spin sign-test copy, u den-first order.
// 2026-12-14 merge review: kept the per-block `matrix = body->rotation;` re-store (the original re-homes the matrix before each asm block, as the existing code already does for the second block): 3536 -> 3539, 2853 -> 2821, insdiff 179 -> 176. Dropped the one-use `double zz/yy/xx` widening copies (steering; 3553 / 2589 / 169 saved as leads/wheel_updateforces_doublecopies_3553.cpp).
// 2026-12-17 (iteration 256, math-level sweep): the seven sqrtf sites back to (float)sqrt kept (2870 -> 2845, 3532 -> 3536 B); fabsf at the eleven (float)fabs sites: no change.
// 2026-12-17 (iteration 257, structure, ~50 compiles + ~30 testbed compiles): 3536 -> 3553 B (orig 3573), 2845 -> 2280 differing, raw insdiff -/+ lines 577 -> 512, --norm 129 -> 108. Kept: (1) FloatBits(Load()) at the load test and FloatBits(spin) at the aligning-torque sign test (both sites now the original's instructions and homes: [ebp-0x24] / [ebp-0x44] stores plus the register copy); (2) the force/torque update as WheelAddForceAt(body, F, contact) (the W5_AddForceAt / AddWorldForce shape of the other body TUs): arm is the helper's own local, so it shares -0xcc with the call temporaries and tmp, r/axis/op- temp land at -0xe4/-0xd8/-0xf0 and the frame is the original's 0xe4 (was 0xf0); (3) `contact` declared after localPos (EH states 2/3 now in the original's slot order; same bytes); (4) the stiction length/scale through a file-local Normalize(dir) returning the length (fixes the dir.y/dir.z `fld; fmul st,st(1)` form and the late `fstp st(0)` of inv; costs the slip.z `fst` -> fstp/fld). Not kept: FloatBits(rest) (2381 -> 2402); limLon assigned inside the compare (`fabs(..) < (limLon = ..)`, 2373, fcompp form); bool declaration order (no effect: the latStick/lonStick bytes stay swapped, a slot tie); Scale(dir, inv) or a DivideBy(dir, len) helper (no change); SpinMomentum(this) getter for the final torque product (steer term then loads first, 2364, worse); sqrtf at the len site (no change). Lead (not kept, raw worse): all three asm blocks as per-call homes (X87XformT for the contact point + a WheelRotate(result, point, matrix) helper around WHEEL_XFORM, or the same as scoped locals: identical bytes) -- the original's blocks do have their own homes (block 1 matrix/trans/point/result at -0x34/-0x24/-0x14/-0x20, blocks 2/3 at -0x20/-0x34/-0x24) and with Normalize this gives 3565 B / 1861 differing with --norm 108, but the small-slot groups then tie differently (frame 0xe8, latStick splits to -0x21) and raw rises to 748. Lon block lead: `(double)lon.z * lon.z + (double)lon.y * lon.y + lon.x * lon.x < 0.0001f` with the sqrt on float products reproduces the original's [z,y,z] stack, the x*x temp at [ebp-0x14] and the recomputed sqrt sum exactly (3554 B, 1786 differing) but compares against a QWORD constant (orig `fcomp DWORD` 0x4e1ee0); every float-typed spelling tried in a VC6 testbed (casts, float/double Sq helpers, `(t = ..) < k`, static/extern const operand) either pops the conversion temps before the compare or merges the products: not kept (wrong constant). Data: 0x4e1edc 0.01 / 0x4e1ee0 0.0001 / 0x4e1ee4 0.001 are named constants of this TU (0.0001 also exists as this TU's literal at 0x4e1f24, 0.001 as the shared literal 0x4e1398). Left: lon block, fabs(lonVel) recomputed in the slip-ratio division and the lat blend (testbed: VC6 CSEs every fabs spelling, named local, inline helper and the address-taken form), lat relax `fst` member hold, u (1.5707964 - limit) computed first and held, unk26c loaded first, localPos y-first copy, final spin product held to the end, bool slot tie.
// 2026-12-23 (iteration 313): DotZYX at the camber, camber-sign and stiction dots: 3561 bytes unchanged, 1800 -> 1799
// differing, raw insdiff 472 -> 460, x87check unchanged (8 differ). Open, by size (-12): fabs(lonVel) recomputed by the
// original in both divisions (-5, -4), body->mass / invMass and len (fstp; fld) loaded / held earlier in the stiction block,
// the steer product held to the end (-2). Same code as base: Scale for the normalisations, effInv / torqueB / Normalize
// spellings.
// 2026-12-20 (iteration 282, 1 compile, not kept): the shared-length lever on the lon block: `lon.SquaredLength()` in the compare
// and in the sqrt (the matched AIDriver::FUN_0049d720's repeated dir.Length() gives the original's spilled x*x and held [y, z]): here
// VC6 CSEs the whole sum (no recompute in the else arm, the x*x spill and [z, y, z] holds do not appear): 2280 -> 2388 differing,
// 3553 -> 3539 B, raw 512 -> 513. x87check unchanged (0 regrouped).
// 2026-12-23 (iteration 313): the body is the CarBody (include/unk_41b9e0.h; was the WheelBody view, same bytes), and both fabs(alpha) of the limit block are doubles (no float cast):
// 3561 -> 3567 bytes (original 3573); x87check unchanged (8 differ). Previous lines: commit ecb20a48. Refused: the sums latLen2, blendSpeed and the lonSlipState step as single expressions
// (x87check 8 -> 14); fabs(lonVel) as a double in slipRatio and blendSpeed (3565 bytes, but x87check 11); `latVel / (fabs(lonVel) + 0.01f)` without the float cast (3555, x87check 9).
// 2026-12-23 (iteration 318): 3567 -> 3563 bytes (original 3573), 1839 -> 1278 differing, raw insdiff 463 -> 115, frame 0xe4, x87check 8 -> 0 of 80.
// Previous lines: commit 66df2da8. The 8 x87check events were one tree with other local names (--locals: only the store order of
// 0x304). What moved it: Abs() in the products against double fabs() in the quotients; the slip states kept unrounded (no float
// cast on the relaxation target); own operand homes per x87 block; lonN / rest merged into lonForce / latForce; peakLon * 9.81f
// written twice; the length of slip taken before the copy; sqrtf at all seven sites again (its extra copy entry puts
// `mov edx,[comb]` before the fcomp, traced), which was worse while the rest was wrong.
// Merged in review (same day): CarBody::Mass() / InvMass(), and the locals target / range / lonSlipForce listed below: the original computes these values ahead of the expressions that use them and
// holds range on the x87 stack to the end, so they are statements of their own. 3573 bytes (the exact size), 41 differing.
// LEAD: a third getter, Wheel::InvRadius(), gives 27, but three new declarations in these headers flip FUN_004a2440 (src/winmain.cpp, tie by symbol count; any two do not).
// Leads, measured, as the agent reported them:
// - Getters Wheel::InvRadius(), CarBody::Mass(), CarBody::InvMass() (headers): the loads of the stiction block and of the lateral force.
// - One-use locals: `float target` (the relaxation target), `float range = 1.5707964f - limit`, `float lonSlipForce`.
//   With the getters and all three: 3573 bytes (the exact size), 27 differing, raw insdiff 38, every stack slot the original's.
// - Left then: the two x87 pops of the lon test come before the fcomp (the float conversion ends an expression; without it the
//   compare is `fld k; fcompp`, or has a QWORD constant), and operand-order ties that move with the symbol numbers.
```

## include/wheel.h: RawMatrix as a derived struct (unified in iteration 232)

Moved from include/wheel.h on 2026-12-25 (iteration 358).

// fakematch: 2026-12-15 (iteration 231 merge): RawMatrix and SceneTransform are one class in the original (0x4b5760 FromAxisAngle,
// 0x4b55e0 Multiply act on the same 16 floats); the derived shape is chosen because the typedef (methods moved onto
// SceneTransform) flips FUN_004a2440, LoadSlot, SnowFall and LoadConfig (declaration-count reactors). Unify when a real residue is found.
// 2026-12-15 (iteration 232): unified: RawMatrix is SceneTransform, which declares the four methods below (include/scene_object.h). Old text:

Moved from the source on 2026-12-25 (iteration 361); SetVector removed, a plain Vec3 assignment (same bytes)

```cpp
static inline void SetVector(Vec3& v, float x, float y, float z)
{
    v = Vec3(x, y, z);
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    SetVector(normal, 0, 1.0f, 0);
```

Moved from the source on 2026-12-25 (iteration 361); a comment that no longer describes the code:

```cpp
// Whole-vector stores in inline helpers: VC6 keeps each group in order (flat stores get rescheduled around pop edi).
```

Moved from the source on 2026-12-25 (iteration 361); a comment that no longer describes the code:

```cpp
// normal is set by one SetVector(v, x, y, z) helper (x, z, y) and forceA by ClearVector (z, y, x); both are needed.
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
    v.x = x;
    v.z = z;
    v.y = y;
```

2026-12-28 (iteration 364): 0x46c790 and the reset: Vec3::SetZero replaces ClearVector. UpdateForces keeps LengthSq (SquaredLength: 2127 bytes) and Combine (accessors: 16 bytes). The replaced lines:

```cpp
// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours and used once, for the order z, y, x; `tireForce = Vec3(0, 0, 0)` gives 2 differing bytes.
static inline void ClearVector(Vec3& v)
{
    v.z = 0;
    v.y = 0;
    v.x = 0;
}
// tireForce is cleared by ClearVector (z, y, x).
    ClearVector(tireForce);
static inline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }
    SetZero(tireForce);
    SetZero(dragForce);
```

## Notes moved from the source (2027-01-01)

### LengthSq 0x46c790

```text
Squared length through the accessors, the spelling of Car::UpdateSplits.
Each accessor result is a value of its own: the original holds y and z on the x87 stack until after the compare. Read directly
(v.x * v.x ...) the products are shared with the square root's sum and the held values are gone.
fakematch: 2026-12-25 (iteration 361, untagged until now): the accessors are used for the bytes only; with Vec3::SquaredLength() UpdateForces is 3567 bytes long and 2127 differ.
```

### NormalizeTo 0x46c790

```text
Scales v to unit length unless it is shorter than 1e-5; returns the length it had.
v is copied to out after its length is taken (the original reads slip, not dir, for the length; Vec3::Length() rounds it before the compare).
```

### Abs 0x46c790

```text
|x| as a float. The products with |lonVel| use it, the two quotients take the double fabs: the
original evaluates fabs(lonVel) again at both divisions.
```

### Combine 0x46c790

```text
result = a * s + b * t. The components are read before the first store, so result may be a or b.
fakematch: 2026-12-23 (iteration 319): used once. The original loads lat / lon before the forces in all three sums, so their operands are
not the numbered fields of lat / lon but copies; the plain expression per component gives 28 differing lines instead of 0.
```

### Wheel::UpdateForces 0x46c790

```text
Tyre forces of one wheel: contact patch velocity, relaxed slip ratio/angle, Pacejka lateral and longitudinal
force with a friction-circle limit, low-speed stiction, and the reaction applied to the car body.
The lon test goes through LengthSq() (accessors), lon's length is summed into a local before the reciprocal, as lat's is; one Dot() in x, y, z order; F
through Combine(); invRadius through a getter. Own symbols are numbered in order of first mention, declarations included: the length local puts lon's
fields first, and z before y in its sum gives y the larger number.
History: analysis/history/wheel.md
```

### Wheel::IntegrateSpin 0x46d5d0

```text
Turns the wheel for dt seconds: drive torque and tyre force first, then rolling resistance and brakes, which can stop it but not reverse it.
car->drivetrain is used directly at both calls (no Drivetrain local); `I = 1.0f / I` reuses the inertia
local.
The in-branch drivetrain term adds to the inertia I, not to wheelTorque.
History: analysis/history/wheel.md
```

## 2027-01-01 (tools/search.py, nothing replaced)

UpdateForces 0x46c790: 3,440 generated forms with both tags plain, 10,440 and two grids (446, 480) with Combine() alone plain; none exact. Written out per
component 25 bytes differ, with `tireForce.Set(...)` before it 16; then only the operand order is wrong (the force loads before the component of lat or lon).

## 2027-01-01

UpdateForces 0x46c790: the squared length through the accessors is exact in Car::UpdateSplits 0x4689b0 as well when both call one inline function, where
SquaredLength() and Dot() of Vec3 differ by 364 bytes. Combine(): 11 more forms, 8 bytes at best (the components read through X(), Y() and Z()).

UpdateForces 0x46c790: `lon /= sqrtf(lonLen2)` beside `lat *= 1.0f / sqrtf(latLen2)` is exact too; with `/=` at both 4 bytes differ. Combine() in plain form: about 4,200
more forms, 12 bytes at best; the force loads before the component.

## 0x46c790 `Wheel::UpdateForces`: compared with the 1.00 build

2027-01-02: The instructions of Combine are in 1.00; those of the expression per component are not.
