# Attempt history: src/car_body.cpp (formerly src/unk_41b9e0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x41ba60 `unsigned int CarBody::PlaneMask(const float* planes, const float* p)`

75/75 bytes, 6 differ: plane term p[1]*q[0] loads in the other fld/fmul order and the sign temp sits in the planes slot (esp+0xc) instead of esp+0x10; ~12 source shapes tried.
Today: 24 operand-order/accumulate forms are all identical (6 bytes); a dummy `const float* r = p;` with `r[1] * q[0]` fixes the fmul order (2 bytes left, only the sign temp slot esp+0xc vs 0x10) but is a steering copy, not kept; decl-order/loop-form/planes++ variants leave the slot unchanged.
Later 2026-12-03: ~30 more forms (float copies of p, sign copy locals, extra locals, planes/p reassigned): none fix the slot. The original's sign temp is p's dead arg slot (esp+0x10 after 2 pushes), ours reuses planes' slot (esp+0xc).
Bit i is set when p lies on the negative side of plane i (6 planes of a,b,c,d).
2026-12-03 (late): advancing `planes` itself (planes++, planes += 4) instead of a q pointer fixes the fmul order: 6 -> 2.
Left: the sign temp lands in planes' dead arg slot [esp+0xc]; the original uses p's [esp+0x10]. Tried d declared outside
the loop, mask/bit order, countdown loop, `>> 31` / `(int) < 0` / byte sign tests: no slot change.
2026-12-04: EXACT. Indexing the planes as `planes + 4 * i` (no advancing pointer) gives the biased pointer, the p[1] fmul order and the sign temp in p's slot; `p[1] * pl[1]` operand order picks the fld order.

## 0x41bab0 `CarBody::CarBody(const CarBody* proto, float m, const DWORD* s, const DWORD* u)`

Matched 2026-11-16: zero-store groups live in inline free helpers (Z3), so they keep source position against the EH-state and vtable stores.

## CarBody::Integrate 0x41c010 (old NONMATCHING notes)

NONMATCHING: RALLYTROPHY 0x41c010
built 523 vs original 523 bytes (143 differ, insdiff --norm 98 -> 22 lines; EBP frame and the Rot3 block match). Left (older text, see 2026-12-08): the original reads force/torque.x straight into st0
and copies only y,z to stack temps with k=dt in a stack slot, and its zero stores sit after the angMom adds; ours keeps x in a temp and hoists the
stores. Tried Scale/ScaleBy/by-value/AddScaled/pointer helper shapes.
2026-12-04 (rung 3): ~60 more forms (float x,y,z locals, t.y/t.z-only temps, k-first/by-value/reference helper params, ZA/ZB zero helpers, int-aliased k):
none beat 422 without a DWORD alias on k (`*(DWORD*)&k = *(DWORD*)&dt` + t.y/t.z copies + zero-store helper + `m.x = t.x + m.x` gives 523 bytes, 352 differ, but is steering-only and not exact, so not kept). x*k always goes through a temp, never stays in st0.
2026-12-08 (rung 2): size closed. Plain `IV t = { force.x, force.y, force.z }; float k = dt; t.x *= k; ...; linMom += t;` (members, no `*(IV*)&force` cast, which put force/torque in esi/edi) plus the zero stores as Z3(force) etc. (z,y,x order). Left 22 lines: original does `fld y; fmul k` (we do `fld k; fmul y`, k*y/y*k/helper/by-value/IVm method/DV forms all identical) and does not hoist the torque.y/z copies above the first fstp. ~45 compiles.
2026-12-06 (rung 10): out-of-line Vec3::operator* (`linMom += force * dt`) 483 bytes, 482 differ: worse (it adds calls); reverted.
- 2026-12-09 (rung 1): EXACT with `ScenePoint t(force); float k = dt; t.x *= k; t.y *= k; t.z *= k; linMom += t;` (inline copy ctor instead of `IV t = {...}`; ~17 compiles).

## 0x41ef60 (exact 2026-12-23, iteration 314)

```
// Tried 2026-10-30 night: first loop rewritten with Vec3 v/c locals, direct PointVel pointer use, sign-branch order and negS compare flipped, 24 declaration-order permutations of posS/negS/limit/c (740->734 insns); loops 2-3 differ structurally (original has inlined Vec3 helper/normalize/operator* temps, 3319 vs our 3079 bytes), not reachable by local variants.
// Tried 2026-11-01 re-pass: re-derived every float sum association from the original x87 (pen, k denominator, dn, t2, p/q/F projections, work, first-loop d), fixed the depth test to read h[12..14] (n*d) not h[9..11]; e0..e2 now (a*s)*h[12] via a Vec3 copy; 740->712 insns, 3122 of 3319 bytes; still differs structurally (inlined Vec3 helper temps, per-axis select copies through int slots).
// 2026-11-16 round 29: no gain (589 insns, 3345/3319); tried loop counter spill/address-taken/volatile, h/c/limit decl orders, second-sqrt for inv (CSE'd back), n=h+8 bias pointer, arm/r/l as direct Vec3(h[i]-BF()) (arm: 3321 bytes, 113 hunks but 597 insns), none lowered insns.
// NONMATCHING: Xform (this+0x15c) and cross-product x87 blocks now inline asm like the original; frame matches; remaining diffs are register/stack allocation and statement order (3107 of 3319 bytes, 2990 differing).
// 2026-12-06 (rung 10, Sonnet): 3345 -> 3287 bytes (orig 3319), 2692 -> 2758 differing (byte count worse only because the code no longer happens to align; matching instruction lines 572 -> 684 of 933). Levers: cross product declared as returning Vec3 so `V(0x208) += FUN_004203e0(F, arm)` and the AddWorldForce helper (`-g` temp, force + torque) read the result through eax like the original; `if (depth * k > maxImpact)` / `(depth = -(..)) > limit` compare shapes; if/else on the sign instead of a ternary (keeps `fld a.x` before the branch); typed RespBody members (m[12], contacts, hitPos...) because operand order follows how a field is spelled; typed RespContact records, with the first loop using a walking pointer for the fields plus `contacts[i].active` (gives the original's two pointer induction variables and the loop counter in a stack slot). Still open: original zeroes through edx and keeps ebx = record pointer / edi = record + 0x20 (loop 2: 0x28, loop 3: 0x44; ours picks +0x18/+0x38/+0x48), so our prologue pushes ebx first; frame slot order of posS/negS/fp/fn is swapped.
// 2026-12-09 (rung 2, Sonnet, ~70 compiles): insdiff --norm 492 -> 366, 3287 -> 3298 bytes (orig 3319), 2758 -> 2729 differing. Levers: friction vector as ScenePoint (`vel -= n->operator*(dot)` reads the 0x40b0c0 result through eax), `tl` float used only for len and a separate `tg = tl * invDt` (tl stays an x87 value), `inv` from a second sqrt(t2), dir re-read as a Vec3 copy with fx/fy/fz all computed before the sign branches (fn arm first), cap tests written `fp.x > cap`. No gain: ct->active in loop 1 (3271 bytes, insdiff 359, 2946 differing: one induction pointer instead of the original's ebx/edi pair), double tl, declaration-order permutations of posS/negS/fp/fn/c/limit (no effect), explicit Vec3 add helper for the two cross-product accumulations (original: x = this + c at V(0x208), x = c + this in AddWorldForce), operand spelling of the q/m products. Open: zero kept in edx (ours ebx, so ebx is pushed at entry), the second sqrt is CSE'd back into tl, frame 0x10c vs 0x100.
// 2026-12-09 (iteration 118, rung 3b, ~70 compiles): no gain kept (best stays 3298 bytes, insdiff 366). Found: (a) `double t2d` accumulated z,y,x (`t2d = z*z; t2d += y*y; t2d += x*x`) + `if ((float)t2d > K)` + `float t2 = (float)t2d` + `double tl = sqrt(t2d)` + second `sqrt(t2)` stops the sqrt CSE and gives the original's `fst [vz]; fmul [vz]`, `fst [t2]; fcom K`, two fsqrt, tl on the x87 stack (needs `ct->len = (float)tl`; `ct->dir[2] = vel.z = inv * vel.z` gives the `fst`/`fstp` z pair); but every spelling that fixed that block moved later hunks and the total went 366 -> 378..435. (b) v.x as a `double vx` (original holds v.x on the x87 stack across the flag if/else, `fstp [ct->v[0]]` at the store) is the right shape for the flag arm (insdiff 428 with the (a) block, 464 alone). (c) Dead ends: single `float ff = ct->f` in loop 3 (386/392), `fp.x = fx + fp.x` / `+=` spellings (VC6 re-commutes: no change), union Vec3 member for dir, ct->active / `ct = &contacts[i]` per-iteration pointer in loop 1 (one induction pointer, 3275-3285 bytes), removing/adding reads in loop 3 (IV base stays dir[2]=0x48). Open: the IV bases (orig 0x20/0x28/0x44, ours 0x18/0x38/0x48) do not follow the first/last/only-read field of the loop in any of ~8 probes; fp/fn fz add keeps `fadd [mem]` (commuted) where the original has `fld fp.z; fadd st,st(1)`.
// 2026-12-13 (iteration 133, rung 3b, ~58 compiles): insdiff --norm 684 -> 655, 3298 -> 3295 bytes (orig 3319), 2729 -> 2721 differing. Kept (natural): `depth > limit` instead of `limit < depth` (-6 lines), and k's invInertia add as its own statement `k = k + invInertia;` (-23 lines). Probe results: (1) a local `RespContact* base = contacts` with `base[i].active` in loop 1 gives the original's ebx/edi pair (ebx = record, edi = record+const) but costs a spilled base slot and shifts zero to edi when declared late (v8: 830) or pushes ebx early when declared at the top (v9: 734; zero then lands in edx like the original); every placement was worse overall, saved in scratch/v9.cpp. (2) IV base offsets (orig 0x20/0x28/0x44, ours 0x18/0x38/0x48) did not move with dot/av statement order. (3) Original frame is 0xc larger: it has one more distinct Vec3 hidden-return temp (-0x118,-0x10c,-0x100,-0xf4 vs ours 3), so every temp after the first FUN_004204f0 call is 12 bytes off; scope moves of v/av/F/rn/bv to function scope did not add it. (4) No effect: operand commutation of imp/f/tg/bounce/dk/cap (canonicalised), `double` for depth/bounce/imp/k (worse), `(depth = -(..)) > limit`, chained vs separate zero stores, flipped compares of grip/maxImpact/t2/pen. Open: mass*K operand order in cap (orig fld mass; fmul K), fp/fn fz add (orig `fld fp.z; fadd st,st(1)`), the third/fourth hidden Vec3 temp.
// 2026-12-14 (iteration 149, rung 3b, ~32 compiles): 3295 -> 3319 bytes (size gap closed), 2721 -> 2696 differing, insdiff --norm 655 -> 655. Kept (natural): declaration order limit, c, posS, negS (the zero stores and Vec3 c copy now sit where the original has them in size). No gain: reusing r for the 0x208 cross (3232 bytes, 752 lines: the original recomputes arm), r built per component (759), arm without its brace scope (655, 3298), cap = K * mass / local K (canonicalised / 671), SurfaceGrip inline accessor for SF(0x42c..) at both or one site (665-674), float cf = ct->f in loop 3 (719; the original keeps f on the x87 stack across the m.* stores, ours reloads it), cf*(d*m) one-expression forms (660), double cf (683), posS/negS/limit other orders (656-659). Open: zero in edx (ours ebx pushed first), the fourth hidden Vec3 temp (orig -0x118, ours -0x10c), original's second fsqrt keeping tl on x87.
// 2026-12-14 (iteration 159, rung 3b, ~30 compiles): 3319 bytes kept, 2696 -> 2695 differing, insdiff --norm lines 341 -> 337. Kept (natural): q.y/q.z written as one-expression sums (fld m; fmul n order like the original), `Vec3 arm` built before `V(0x1fc) += F`. No gain: zero stores before limit/c (3295 bytes), ct->imp[] instead of av in the sign sums (369), explicit vel component subtract through a pointer (360), cap = mass; cap *= K (349), per-loop counters (361), i = 0 at top (353), arm copy after the first force add (353), base pointer for active (488, 3307), double w0 / sg temp / SF*w0 (354-365), fz inline (402). Open: zero in edx (ours ebx), original loads fld mass; fmul K, ct->f held on x87 in loop 3, IV bases.
// 2026-12-15 (iteration 232, rung 3, 2 compiles, no change): the FUN_004204f0 result as a by-value `Vec3 w2` copy (3329 bytes, 2958 differing) or copied into a `Vec3 hold` before the adds (3339, 2971) does not add the missing fourth hidden Vec3 frame temp; both worse than 3319 / 2692.
// 2026-12-17 (iteration 253, ~100 compiles): 3319 -> 3313 bytes, 2692 -> 1764 differing, raw insdiff 975 -> 365 lines (--norm 351 -> 211). The iteration-232 body is in git (7fa64c6) for comparison.
// 2026-12-17 (iteration 253) behaviour fix: the friction step now subtracts v * dot(v, n) (`ct->v.operator*(..)`); the old body passed ct->n as `this`, but the original calls 0x40b0c0 with ecx = &ct->v (lea ecx,[edi-0x4] at 0x41f4af).
// 2026-12-17 (iteration 253) kept: `Vec3 posS(0,0,0)` / `Vec3 negS(0,0,0)` through the 3-float constructor (2649 -> 1764: EH states 0/1 and the slot groups now line up; only the z,y,x store order of the zeroes is left); `ct->active` in loop 1 (original prologue: zero in edx, ebx = record, edi = record + 0x20, ebx/edi pushed after the c copy); `v += FUN_004204f0(ct->pt)` in the flag arm (no int-pun temps); `ct->v = v` as a whole-Vec3 store; `av = ct->n; av.x *= d ...`; a/F/tx temps dropped from the sign selects; workPos/workNormal as Vec3 copies; dot product spelled x,y,z; float literal 9.81f in grip and cap (puts the constant second like the original: fld grip; fmul K / fld mass; fmul K); p as natural x,y,z sums; RespContact pt/n/v/imp/dir typed as Vec3 (no byte change, removes the (Vec3*) casts).
// 2026-12-17 (iteration 253) no gain: plain `v.y = ct->v[1]` stores in the else arm (+10..+16), `v = *(Vec3*)ct->v` (+73), `ct->imp = av` (-8 bytes but norm 211 -> 227), fp/fn via the 3-float constructor (2389), posS ctor + negS chain or the reverse (1766/1774), `(t2 = ..) > K` / `K < t2` (2302/2310), 1e-6f literal (no change), `*(Vec3*)ct->v * dot` spelled operator (1784), dot computed into its own local first (1848), q as natural sums (1785) or all three accumulated (1819), `*=` spellings of vel/F/g/a scaling (no change), hitNormal as Vec3 copy (+3), pen/depth natural sums (+1/+4), inlining `one` (1787) or `dk` (1783), tx/ty/tz removal undone, base[i].active (3320 bytes, 2816).
// 2026-12-17 (iteration 253) finding: the never-stored Vec3 `unused3` (EH state 17, original -0x130) gets a frame offset beyond the frame that moves 4 bytes per named scalar local declared before it, and commutative operand order (torque2 += cross, depth terms) flips when the set of named locals changes: symbol-set ties, so removing or adding a named local moves unrelated hunks. Open: posS/negS zero stores z,y,x after the car compare (ours x,y,z before it), the per-axis sign sums `fld acc; fadd tmp` (ours hoists the tmp load), IV bases of loops 2/3 (orig +0x28/+0x44, ours +0x38/+0x48), F/arm scheduling (the 0x10c frame and the -0x118 temp now match).
// 2026-12-17 (iteration 256, ~150 compiles incl. ~45 probes): 3313 -> 3318 bytes (orig 3319), raw insdiff -/+ lines 363 -> 325, --norm 209 -> 205; differing bytes 1764 -> 1882 (positional: the loop-2 slots and jumps shift with the size). Kept (natural, same values): loop-2 `a` copied per component and the friction step reading v through `const Vec3& cv = ct->v` (together they move the loop-2 induction base to the original's ct+0x28; alone 0x44 / 0x2c); loop 3 as `m.x = m.x * d.x` (the original's fld d; fmul m), `m.z = m2 * d.z; Scale(m, ct->f);` (f loaded once and kept on the x87 stack across the m stores, exactly the original's block).
// 2026-12-17 (iteration 256) finding: the strength-reduced pointer of a loop is (in a small testbed) the last component of the first copy-constructed Vec3 whose reference argument is a field of the record (`Vec3 a = ct->imp` -> imp.z); component copies do not create one. In this function other address uses shift it (loop 3 stays dir.y), so probe the base after each loop-2 copy change.
// 2026-12-17 (iteration 256) no gain: dot product term orders / `ct->v * dot` (canonicalised, 377), `fp.x = fv.x + fp.x` forms (canonicalised), k typedefs (1..8) or unused / dead-initialised locals before the body (no or +-4 lines), copy ctor a + cv (0x2c base), `Vec3 a(imp.x, imp.y, imp.z)` (930), `a = ct->imp` (409), float local f (381-393), `float work = grip[..]; ... work = work * w0;` (307, but only by flipping commutative operand orders in loop 2 (friction dot, depth, q products), the work hunk itself unchanged: a tie effect, not kept), float ternaries for m.x/m.y (identical before the Scale change, +4 after), m.z selected into m itself (318-322), `float grip` local (300: grip loaded before the dot as in the original, not kept: a one-use temp), file-local Dot(a, b) (313), grip * (sum) one-expression forms (canonicalised z,y,x: 304-331), fv via the 3-float ctor (650) or declared before dd (same). Left: posS/negS zero store order, the loop-1 imp.x / v.x store schedule, loop-2 a copy schedule (fld a.x before the a.z store), vel copy schedule, sqrt `fcom; fst` (ours fld st0; fst; fcomp), fp sums `fld fp; fadd fv` (ours fv first), bounce / F / arm / l schedules, depth `fld imp.x; fmul n.x` (ours n first since the base change), hitImpulse/hitPos schedule, d.z*m.z operand order and the grip load (orig first) in work, AddWorldForce force add operand order (orig fld force; fadd result).
// 2026-12-19 (iteration 276): defined on CarBody (the RespBody view of include/unk_41ef60.h is retired): contacts = elems (BodyElem is the
// contact record), m = SceneNode::local, pos = position, invInertia = invMass (the 1 / m term of the impulse denominator), inertia =
// CarBody::inertia (its m), hitPos / hitImpulse / hitNormal = the ScenePoint members, bestWork / workPos / workNormal = CarBody's 0x268 /
// 0x26c / 0x278 (were d268 / g26c / g278), FUN_004204f0 = PointVel, FUN_0041c010 = Integrate; the car is the Car (limit = damageSpeedMin
// 0x1080, the RespCar view retired); the stage stays the ImpStage view (its surface tables are not yet Stage members). The old definition
// follows the new one in a dated `#if 0`.
// 2026-12-19 (iteration 277): the stage is the Stage (ImpStage retired, include/unk_41fc60.h): bounce = scene.elasticity (Stage + 0x29c), grip =
// bodyFriction (0x42c), surfaceActive = sparks (0x4cc): the stage ini's per-surface Elasticity / BodyFriction / Sparks values, indexed by the
// triangle's surface id. Previous lines (commit f85f30c): `void CarBody::Respond(Car* car, void* stage, int flag)`,
// `float grip = ((ImpStage*)stage)->grip[SID(ct)] * 9.81f;`, `float bounce = imp * ((ImpStage*)stage)->bounce[SID(ct)];`,
// `... float work = w0 * ((ImpStage*)stage)->grip[SID(ct)];`, `if (((ImpStage*)stage)->surfaceActive[SID(ct)] != 0 && ...`.
// 2026-12-20 (iteration 279, 1 compile): behaviour fix: x87check --sym --resolve showed VC6 had re-associated q.y and the three hitImpulse
// sums (z + y) + x to (z + x) + y; parentheses keep the original's association. 1883 -> 1884 differing (3318 bytes), differing events 8 -> 4.
// 2026-12-20 (iteration 282, 4 compiles, nothing kept, 3318 / 1884, raw insdiff 293): the shared-length lever on the friction
// normalise (the original: `fcom K; fst [t2]`, tl = fsqrt of the held sum, then `fld [t2]; fsqrt` again and `fld st(0); fmul v.x`).
// `if (vel.SquaredLength() > K)` with `sqrt(vel.SquaredLength())` for inv: the compare is the original's fcom, but tl and inv then
// share ONE sqrt (3309 B, 1966); `float t2; if ((t2 = vel.SquaredLength()) > K)`: 3319 B (size exact), 1745 differing, but raw
// 293 -> 523 (fst / fld / fcomp, and the fn / fp frame block 4 bytes off); `if (DAT_004e1444 < t2)`: 3319 / 1747, raw 511 (fld K;
// fcomp [t2]); inv unnamed at its three uses (`(DAT_004e1348 / (float)sqrt(t2)) * vel.x` ...): 3318 / 1886, raw 315.
// 2026-12-22 (iteration 310): 3318 / 3319, 1884 -> 1864 differing (masked diff 145 -> 135). posS / negS declared, then assigned (the
// zero stores), q's rotation rows read through a local m as in ResolveContacts. No gain: copies / Scale() of v, av, imp, a, F, g,
// hitPos, literals for the DAT_ constants, continue, fp += spellings. Open: the fp / torque2 add order, `fcom; fst t2`. Previous lines: commit 5acfd786.
// 2026-12-22 (iteration 312): 3318 -> 3319 bytes (size exact), 1864 -> 104 differing, x87check events 4 -> 2. Same spelling as ResolveContacts:
// Zero(), vectors declared then assigned, DotXYZ() with the rotation row first, continue in loop 1, loops that step ct, `x += v` arms, the arm
// vector in its own scope; AddWorldForce adds with +=. Previous lines: commit 8b843699. The parentheses of the work sum keep the original's
// (x + z) + y; DotXYZ(d, m) there is re-associated to (z + y) + x. Left: operand order, and `depth`, which VC6 sums (z + y) + x where the
// original has (z + x) + y (the two events).
// ehcheck: state 17 (unused3) is at ebp-0x130 in the original's unwind table, ebp-0x148 here (ebp-0x144 before): its place is 0x10 plus the size of the
// named locals declared before it (4 per scalar, measured), so the original names 24 bytes less there. The code does not depend on it.
```

## 0x41fc60 (exact 2026-12-23, iteration 315)

```
// NONMATCHING: Xform (this+0x15c) and cross-product x87 blocks now inline asm like the original (shape matches); frame already matched; first loop/EH-state structure and slot allocation still differ (1719 of 1861 bytes, 1634 differing).
// Tried 2026-10-30 night: 17 variants (function-scope Vec3 for EH state 1, v write-back in loop 1, Vec3 copies of n/v/imp/pt, n passed as *(Vec3*)c->n, dot/decl/loop-form changes) only moved 393 to 387-402 insns; original keeps loop-1 accumulators on the FPU stack, copies n/v/imp/pt through Vec3 temps (EH states 5,7,0xa) and is 185 bytes larger, needs a whole-function Vec3-operator rewrite.
// Tried 2026-11-01 re-pass: fixed dot/pen/denominator/lp/ln/torque sums and the spd data (imp, not v) to the original's fadd order and fields, n passed as c->n; 10 more loop-1 v-copy/writeback variants (Vec3 copies, int-routed v1/v2, holder Vec3, volatile reads) stayed at 379-393 insns; still needs the whole-function Vec3 rewrite (built 1677 vs 1861 bytes).
// Tried 2026-11-13 pass: kept neg.y = neg.z = DAT and lp/ln as constructed Vec3(x,y,z) (397 -> 385 insns, 1732 -> 1727 bytes); r2/j as Vec3 copy of pt/n then scaled in place gives bigger size (1749-1755) but 408+ insns; rejected loop-count forms (i = cnt; i--), k<cnt loop 2, Vec3 copy of v, unsigned/int/float-compare tests on dot, k134c local (all 393-404 insns).
// Tried 2026-11-16 pass (r31): reorder.py hill climb on the pos/neg reciprocal stores (385 -> 382 insns, 1727 -> 1738 bytes); scalar px..nz accumulators, V3i (copy-ctor-less Vec3) copies of v/n in loop 1 stayed or got worse (385-421 insns).
// Tried 2026-12-06 (iteration 58, Sonnet, rung 10): 1737 -> 1796 bytes (original 1861), 284 -> 306 of 564 instructions aligned. Levers: Vec3 compound ops for the original's `fld x; fsub; int-copy y,z` shape (`Vec3 r(pt); r -= pos;`, `d -= pos14`, `*(Vec3*)(this+0x1fc) += j`, `+= FUN_004203e0(j, r2)` with no named temp); a plain V3 copy of c->v in loop 1 (v.x stays on the FPU stack, v.y/v.z go through dword temps; also moves the loop counter to a stack slot like the original); `if ((pen = -pen) > DAT)` / `if ((spd = -spd) > thresh)` for the original's `fchs; fst; fcomp`; lp/ln assigned per component. No 1.00 twin exists (v100.py finds none). Still open: the original holds the loop-2 contact pointer in a stack slot with edi = &c->imp, accumulates only three of the six sums on the FPU, and keeps the last d component on the FPU (`fsub; fst; fmul`).
// 2026-12-06 merge review: the agent's separate `float vx = c->v[0]` next to the V3 copy (306 of 564 original insns aligned) was NOT kept (a second read of the same field to steer x87 use); with vv.x the pass is 1790 bytes, 1605 differing, 299 of 564 aligned (from 284). The Vec3 field casts use the V(this, off) accessor next to F().
// 2026-12-09 (iteration 105, rung 2, ~90 compiles): 1790 -> 1846 bytes (original 1861), differing 1605 -> 1543, insdiff --norm 515 -> 296 lines. Levers: ScenePoint copy-ctor locals (vv, t, j: the x copy folds, y/z go through dword temps; t/j scaled in place per component), write-back of the unchanged c->v after the scale (the original stores v.x/y/z back; behaviour-neutral), neg.z then neg.y loaded from DAT separately (keeps both on the FPU), `neg.x > DAT` compare direction, reciprocals in x,y,z / neg,pos order, Bits(const float&) helper (the constant lands in a temp like the original), w products as `tx = w.x; if (sign) tx *= neg.x; else tx *= pos.x` (fld before the test), `c = base + i` in the for step (loop 1 then keeps the counter in memory like the original). Still open: original keeps cnt in edi and base in ebx (we swap them), neg.y/z/pos.y/z arms use `fxch; fadd mem; fxch` and `test [t.y],edx` (we hoist fld + faddp), thresh is an int copy in the original, r/r2 copy scheduling, `V += cross` operand order (original: result + this), loop-2 pointer setup (edi = c+0x34, ebx = c). No header edits needed except possibly ImpStage float member at 0x1080.
// 2026-12-09 (iteration 119, rung 3b, ~60 compiles): 1846 -> 1841 bytes (original 1861), differing 1543 -> 1563, insdiff --norm 296 -> 216 lines. Worked: reading the rotation rows (this+0x20) and position (this+0x14) through local float pointers m/p flips VC6's operand order for `local * member` to the original's `fld local; fmul member`, and `(d.z -= p[2]) * m[2]` gives the original's `fst`; sums accumulated z,y,x (`a = ..; a += ..`) for lp and the 0x250/0x254/0x258 stores; `spd * inv > F(this,0x240)` gives the original's `fcom mem; jne`. No effect or worse: base declared before cnt (321), k < cnt in loop 2 (302, 1834 bytes), c = base + k in loop 2 (1862 bytes but 331), separate dz copy, component-wise d (fsubr order), second pointer vp = c->v (292), re-reading base for loop 2 (232), BITS test/mask spellings, volatile reads of t, AccV `+=` operand order (VC6 canonicalises result+this to this+result), thresh as int pun and q pointer for 0x240 (-4 lines each, dropped as steering). Still open: cnt/base registers (edi/ebx swapped), the loop-1/loop-2 second induction pointers (orig edi = c+0x34 in loop 2, ours c+0x38), `fadd mem` accumulate arms (ours hoists fld t.y above the sign test), EH state 7 store position.
// Merge review 2026-12-09: kept with `d.z -= p[2]` as its own statement (natural; 219 lines, 1844 bytes, 1550 differing) instead of the
// in-expression `(d.z -= p[2]) * m[2]` (216 lines); the pointer locals and accumulated sums are kept as natural (no fakematch tag).
// 2026-12-13 (iteration 134, rung 3b, ~42 compiles): 1844 -> 1842 bytes (original 1861), differing 1550 -> 1544, insdiff --norm 402 -> 392 lines. Kept (natural): `F(this, 0x240) < spd * inv` and Bits(t.x/y/z) in the loop-1 sign tests. The -17 byte gap is 8 missing fxch: the original accumulates the y/z arms as `fxch st(k); fadd [t.y]; fxch st(k)` with `test [t.y],edx` (constant kept in edx), ours hoists one shared `fld t.y` above the sign test and uses faddp (VC6 head-merges the identical arm loads); operand order (t.y + neg.y), += form, int-array pun, const float* tp, volatile read of t.y in one arm, unsigned >> 31 and `< 0` tests all gave the same hoist or worse. No effect or worse: reversed 0x25c/0x260/0x264 store order (414), lp stores before the 0x258 sum, AddRev(d, s) with `s + d` (canonicalised to this + result, so the original's `fld [eax]; fadd this` for V += cross stays open), const ref to the cross result (reads a stack temp, 423), `k < cnt` in loop 2 (409), `c++`/byte-offset step in loop 1 (437), base re-read for loop 2 (443), Bits(dot) (402), Bits(w.x) in loop 2 (neutral). Still open: edi/ebx cnt/base swap, thresh as int copy (steering), `fld x; fsub; int-copy y,z` for r/r2, the loop-1 fxch accumulate arms.
// 2026-12-14 (iteration 147, rung 3b, ~42 compiles): no natural gain, source unchanged (1842 bytes, 1544 differing, 392 lines). Steps loop 2 as `c = base + k` gives 1858 bytes / 1509 differing but 459 lines (edi = c, original edi = c+0x34 with c kept in a stack slot), so not kept. No effect: ternary thresh (402), `for (i = 0, c = base; ...)`, c declared inside loop 1 (451), `ScenePoint& vr` for v (509), loop-1 bound read from this+0x23c (416), `n` pointer local in loop 2 (451), `ScenePoint r(pt.x - p.x, pt.y, pt.z)` (443), mixed `+=`/`x = x + t` accumulate arms and swapped spd/ln operands (canonicalised, identical), BITS() on t.y/t.z or t.x (402/392), lp stores moved between the 0x250/0x254/0x258 sums (identical; VC6 schedules them), `spd * inv > F(0x240)` (1844 bytes). Steered but not kept: `Vec3 tq = cross; V.x = tq.x + V.x ...` for the 0x208 add gives 1852 bytes / 1526 differing but 423 lines. Still open: cnt/base edi/ebx, loop-2 induction pointers, thresh int copy, loop-1 fxch arms, inv frame slot (orig ebp-0x20, ours -0x30).
// 2026-12-14 (iteration 153, rung 3b, ~42 compiles): 1842 bytes (original 1861), differing 1544 -> 1549, insdiff --norm 392 -> 377 lines. Kept (natural): file-local Scale(ScenePoint&, float) for the loop-1 impulse t (copy of n scaled in place; 392 -> 380 together with ip) and for j, and `const float* ip = c->imp` in loop 2 for the imp reads (387 alone; lever g). Steered, not kept: thresh as a one-float struct copy (F1) gives the original's int copy of st+0x1080 (hunk closes, but 380 -> 390 lines without Scale; 380 with it). No effect or worse: base[i]/base[k] indexing in either loop (441-451), Scale on c->imp in place with t re-read (1857 bytes but 518 lines), double accumulators for pos/neg (1926), sign-test spellings (u, +=, t + neg, aliases, z-first order), initialised dummy locals (no effect), n/v/ip+1 pointer locals in loops, np pointer in loop 2 (394-434), accumulated dot. Still open: cnt/base edi/ebx, loop-1 IV (orig eax = c+0x20), loop-1 fxch accumulate arms and `test mem,edx` with the constant held in edx, loop-2 edi = c+0x34.
// 2026-12-19 (iteration 272): named ResolveContacts (previous line `void CarBody::FUN_0041fc60(void* stage, void* unused)`: commit 3ac94a9). Evidence:
// loop 1 keeps the recorded contacts (elems / contactCount, filled by CollideWith 0x41d7d0 and ColBody::Collide) whose point velocity
// runs into the normal and sums their normal impulses per axis and sign; loop 2 scales each by the reciprocal of those sums, turns it
// into an impulse through the inverse inertia ((r x n) I^-1 x r . n + invMass) and adds it to force2 / torque2, reports contacts faster
// than the car's car.ini damage speed (Car::damageSpeedMin, 0x1080; 1000 without a car) to Car::AddContact 0x459890 and keeps the
// strongest one (maxImpact / hitPos / hitImpulse / hitNormal); then Integrate 0x41c010 and contactCount = 0. Callers: Car::ApplyCarCollisions
// 0x458690 (this Car) and the tumbling prop (src/unk_40a640.cpp, no car). The first argument was read through the ImpStage view
// (`ImpStage* st = (ImpStage*)stage;`, st->speedThreshold, st->AddContact(&lp.x, &ln.x, spd)); it is the real Car now. Previous text of
// the retyped lines (`st` is `car` now): 3ac94a9.
// 2026-12-20 (iteration 279, 1 compile): behaviour fix: the impulse denominator's dot (r x n) I^-1 x r . n was re-associated by VC6 to
// (x + y) + z; the original adds (y + z) + x, as written: parentheses keep it. 1539 -> 1535 differing (1840 bytes), differing events 10 -> 4.
// 2026-12-22 (iteration 310): 1840 -> 1846 bytes (1861), 1535 -> 1390 differing (masked diff 136 -> 121). pos = Vec3(0, 0, 0),
// `continue` in loop 1, d -= position. Open: cnt / base registers (ebx / edi), loop 1's second pointer &c->v (orig eax = c+0x20), its
// accumulate arms (`fxch; fadd mem; fxch`), loop 2's edi = c+0x34. Previous lines: commit 5acfd786.
// 2026-12-22 (iteration 311): 1846 -> 1860 bytes (1861), raw insdiff -/+ 527 -> 190 lines, 56 with slots masked, x87check --sym --resolve --locals 2 -> 0
// differ; the positional byte count rises 1390 -> 1575 (code one byte short, frame slots below -0x6c still permuted). Previous lines: commit 80d23ce6. What did it: both
// loops walk `c = elems` with c++ against contactCount (no base / cnt locals: with them c is computed from base + i and the second pointer never
// forms); Dot by reference in loop 1; r, rn, av and d, lp declared before they are filled (EH markers are barriers), r2 before force2 += j, ln
// after lp; pen and spd as one negated expression (fewer references: inv shares the loop counter's slot as in the original); lp in one expression.
// Left: neg.y / neg.z add arms (traced in ours: neg is symbol 12 / 10, t 26 / 30; inferred: the original numbers neg above t); r2 must rank below rn / thresh / k (slot -0x90, ours -0x78); hitNormal / hitPos schedule.
// 2026-12-22 (iteration 312): 1860 -> 1861 bytes (size exact), 1575 -> 4 differing. Zero() by reference, `neg.x += t.x` arms, loop 2 steps c,
// r2 in its own scope (the asm use sets no longer count it twice), rows first in DotXYZ(), no ip / m pointers. Previous lines: commit 8b843699.
// Left: the torque2.x add loads [esi+0x208] first; the original loads the cross product's x first.
// After the merge with Collide's changes (same iteration) torque2.x matches and one product is left: ln.x loads the row first, the original c->n.x. Diagnosed with 1 to 16 assigned dummy
// variables at six places: the operand orders repeat every 8 symbols and no count gives torque2.x, ln.x, ln.y and ln.z together, so the spacing between the inlined calls differs. One rotate helper
// for lp / ln / hitImpulse (48 forms): pointer arguments 14 raw lines, others 30 and more, against 4 here; 313 pairs of declaration and spelling variants: none.
```

## CarBody::CollideWith 0x41d7d0 (exact since 2026-12-23, iteration 326)

Moved unchanged from the comment above the function.

```
// NONMATCHING: centre-point Xform x87 block (box+0x1c through mat, pos) now inline asm like the original; frame matches; rest (plane build, triangle loop, register/stack allocation) differs (5502 of 6021 bytes, 5419 differing).
// Tried 2026-10-31: plane n/d via Vec3 view with the original d sum load order, Vec3 cc/p + 2 dead Vec3 (EH state 3), rad next to cc, cull compare as int bits (dx*dx+dz*dz+dy*dy) 1399->1348 insns; still differs: this/box register roles (orig ebx/esi), EH state-0 store before plane ctor, temps at -0xd0/-0xe0, loop induction vars, frame 0x284.
// Tried 2026-11-01 re-pass: x87 stream now identical to the original (532 ops): contact dots are z,y,x order, plane2 d is x,y,z, both cull sums are x,z,y chained, dd compare as int bits, dv built field-wise with dot chained, v1/v2 velocities copied as ints; 1348->1323 insns; still differs: this/box register roles, frame 0x284 vs 0x278, EH states, temps at -0xd0/-0xe0, loop induction vars.
// Pass 2026-11-13: this=ebx/box=esi via direct this->mat/pos paths (no row/pos aliases); dv = -dv in place (6 unary-minus temps like the original); A->n kept in An; contact v/pt copied int/member-wise (struct copies made &c->pt induction vars); no cx/cy/cz locals; tmp declared after q. 1348 -> 1058 insns differ, size 5700 -> 5842 of 6021. Still differs: An/B-pointer register roles (orig edi=An, ebx=c1, esi=c2, B pointers on stack), plane-stage load scheduling, frame 0x278 vs 0x284.
// Pass 2026-11-16: inlined Sph/SphC::Contains (setle returns, S414Sphere form) for both sphere culls, Edge `!= DAT` on shA e[1]/e[2], c1 declared after v1/v2, Mask() helper for the vertex-mask cells; 1058 -> 874 insns differ, size 5842 -> 5898 of 6021. Still differs: cull loop counts down (orig keeps i + ntris spilled), c1/c2 register roles, EH state store before plane ctor.
// Pass 2026-12-09 (rung 2, ~95 compiles): EH map now the original's (SphC gets an empty dtor = state 0; tmp/hit inside the Test block = states 14/15; v1/v2 declared after shA/shB), member-wise plane normals through a `m` row reference with parenthesised d sums (x87check: plane trees equal the original), Bn = B->n local (IV base +0x20 like the original), c1++ before the count increment; insdiff 1100 -> 952, size 5898 -> 5895. Open: (1) the original's c1/c2 velocity is stored then scaled from memory (int copies give that, but then the B induction pointer takes edi from An: insdiff 1530; float copies for both give c1=ebx/c2=esi/An=edi but size 5787, insdiff 762); (2) both cull loops count up in the original (ntris reloaded from a slot; ours count down: om->nTris bound, t++ and shared-counter forms all reversed); (3) va += v1 fadd operand order; (4) frame 0x280 vs 0x284.
// 2026-12-13 (iteration 123, rung 3b, ~45 compiles): cull loop 2 as `while (i < ntris) { t = &tris[i]; i++; }` (counts up like the original; differing bytes 5174 -> 4649), c2 declared before c1 (insdiff 1259 -> 1212 lines, size 5895 -> 5917). No effect: const float* row/pos pointers for the plane build (lever g), int copies of c2 pt/n, unsigned/!= bounds, om->nTris bound, declaration swaps of hits/gen/head/tail/f1/f2, k-count-up inner loop (worse). Worse: int copy of c2->v (insdiff 2050), Mask as a j-loop (size 5835, 1254), float copies of c1->v (size 5787 but insdiff 1222, drops the stored-then-scaled reload the original has). Open: loop 1 (zeroing) still counts down while the original keeps ntris in a stack slot and counts up; c1/c2/An register roles.
// Merge review 2026-12-13: merged only the up-counting cull loop 2 and c2 declared before c1 (natural): 5917 bytes, 4782
// differing, insdiff --norm 941 -> 908 by the merger's count. The agent's int-bit copies of c2->pt/n (puns) and the mp/pp row
// pointers were NOT merged (not exact).
// 2026-12-14 (iteration 150, rung 3b, ~65 compiles): size 5917 -> 6016 of 6021 (-104 -> -5), insdiff --norm 1212 -> 923 lines, differing bytes 4782 -> 4780. Kept (natural): contact velocities copied as floats then scaled in place by a file-local Scale(Vec3&, float) (the original stores v then fmuls it from memory: closes the -18 bytes per c2 record and drops the c1 int puns; c1 pt/v puns removed too, same code), c1 record in the c2 order tri/pt/n/v (c1 stores now as the original), `va += v1` (same code), v1/v2 by Vec3 copy of the typed vel field and Transform(&mat[0][0], pos) (no FL offsets left but 0x130), Mask() in the sibling VertMask two-return form with `c = M0; c &= M1; c &= M2;` (orig: one c slot, `and` test). Alternative (not kept, size farther): `CTri* A = head;` plus c1 declared before c2 (the original computes A, c1, c2 in that order): 6000 bytes, 917 lines, 4461 differing, but `other` then leaves esi during the cull (-27 bytes there). Tried, no gain: `c2->v = dv` / `c2->pt = hit` / `c1->v = dv` struct copies (strength-reduced &c->v IVs, 6085+), int copy of c2->v (Bn takes edi), shB.Init/Test via B->n, no Bn/An locals, a2..a0 declaration order, cnt++ before c2++, mass sum commuted (same code), plane-0 term orders (VC6 still loads the z term first), `(c & M2) == 0` (test instead of and), int Mask. Probe: passing &ntris to a call makes both cull loops count up with ntris reloaded each pass exactly like the original, so the original's ntris looks address-taken/escaped (an inline `int&` helper or a volatile pointer does not do it). Left: cull loops count down, plane d term order, c2 record store schedule, mask result merge (orig converges in eax and stores c after the join), tm/this register roles in the setup.
// 2026-12-14 (iteration 151, rung 3b, ~65 compiles): size 6016 -> 6018 of 6021 (-5 -> -3), differing bytes 4780 -> 3697, insdiff --norm 923 -> 810 lines. Kept (natural): plane d as accumulated sums `d = N.x * p.x; d += ...; d += ...` (lever c; every plane now loads the x term first like the original, and plane 4 is (x + z) + y as its instructions show; alone 923 -> 807 lines), `CTri* A = head;` declared after v1 with `for (; A != 0; ...)` (the original copies head to A before hits/gen: frame slots of the Bn IV/f2 now as the original, 3697 bytes). ntris escape (lead 1): no visible `&ntris` in the original (its slot -0x58 is shared with b2), but synthetic probes show VC6 keeps a count-up loop with ntris reloaded each pass ONLY when ntris's address escapes to a real call, and a dead one is enough: `if (0) Probe(&ntris);` gives the original's zero loop instruction for instruction (inline out-param helpers, references, asm reads, struct members, redefinitions, i used after the loop all still reverse). Best steered variant (scratch/v_probe.cpp in the iteration-151 workspace): that dead escape plus `CTri* A = head;` and c1 before c2 ahead of the contact pointers: 6031 bytes, 621 lines (cull loop and t=ebx/other=esi roles as the original; for-loop or t++ cull forms are worse there). Tried, no gain: single-exit Mask (m or separate r), `(M0 & M1 & M2) == 0`, reversed Mask branch, `int c`, c1/c2 record store orders (4 each), hits/gen swap, A = head at other positions, c1 before c2 (6000 bytes). Left: the natural source of the ntris escape, c2 record store schedule (31 lines x6), mask merge register, head shares hits (orig: gen), this slot -0x24 vs -0x20.
// Merge review 2026-12-14 (iteration 151): merged. The plane-d accumulated sums are one uniform form for all six planes (the file's own d2 accumulator idiom), and their x, z, y grouping follows the original's instructions (plane 4 regroups from x + (z + y) to (x + z) + y as the original computes it). The dead `if (0) Probe(&ntris)` variant (621 lines) is a lead only: scratchpad leads/u40a850body_41d7d0_probe_621.cpp.
// 2026-12-14 (iteration 155, rung 3b, ~12 compiles): no gain, nothing kept. ntris escape: the original's ntris load/store happens right after om->Transform and its slot is shared with b2, so no real call takes its address; tried `const int`, `int* pn = &ntris` bound read through the pointer, ntris read before Transform, zero loop as `while (i < ntris) { z = &tris[i]; i++; }` and as `for (...; i++, z++)` with a separate z pointer, separate for-scoped i/j for the two loops (size 6001, insdiff 433 lines vs 461 but bytes 4612: farther from 6021, not kept), hits/gen declaration swap: the zero loop still counts down. Slot finding: the original keeps hits at ebp-0x38 and head shares gen's slot (-0x3c); ours puts head with hits at -0x1c and A in -0x34, which pushes f1/f2 and this one slot down (this -0x24 vs -0x20). Left: the ntris source, this slot, head/gen sharing.
// 2026-12-15 (iteration 244, ~40 compiles): kept (natural loop shape, same behaviour): both cull loops as `i = 0; if (ntris > 0) do { ...; i++; } while (i < ntris);` -> both count UP with ntris spilled and reloaded exactly like the original (the for/while forms are reversed by VC6; no &ntris escape needed). insdiff raw lines 955 -> 789 (difflib, slot offsets included), --norm 810 -> 812, size 6018 unchanged, differing bytes 3697 -> 4948 (positional: the main-loop entry moved from -9 to +3 bytes against the original; judge by lines). Left in the cull: other in ebx / om,t in esi (orig esi / ebx), t biased +4 (orig unbiased), mask result merged per branch. Frame finding: the original's top of frame (f1 -0x1c, this -0x20, hit -0x2c, A -0x30, bt -0x34, hits -0x38, head+gen -0x3c) is reached as soon as the cull's `c` is no longer merged into gen's slot: removing c (one-expression test) or a single-exit Mask fixes every top slot except an f2/this swap, because head (5 refs) then shares gen's slot instead of hits'; ours c counts 5+ (store sunk into both Mask arms, `and [c]`), the original's c 4 (one store after an eax join). Both of those probes cost more in the mask code (raw 838-844; single-exit Mask spills m, 823). No gain: A = head before c2 / after Init / right after the head test (A then above hit, raw 1835), hits or gen before the copy (head merges with A, -0x14), for-init A, explicit t++ pointer (same code), int-returning Mask (899), Mask re-reading *cell (same code), `(c & M2) == 0` (same), `c = M0 & M1` (838), ntris read before tris (same), loop 1 as for with loop 2 do-while (loop 1 reverses again), c1 before c2 (other loses its register, size 6007). Lead: a Mask/caller form whose result joins in eax and is stored once (the original's `mov eax,ecx` in the else arm).
// 2026-12-17 (iteration 254, ~55 compiles): kept (natural, same behaviour): the cull mask as `unsigned int c = ~0u; c &= M0; c &= M1; c &= M2;` (the all-ones start folds away; c's first store now follows the Mask join, the original's single `mov [ebp-0x4c],eax`, and c counts 4 refs like the original instead of 5): c leaves gen's slot, head joins gen, and the frame top is the original's (f1 -0x1c, hit -0x2c, A -0x30, bt -0x34, hits -0x38, head+gen -0x3c, c -0x4c, i -0x50) except an f2/this swap; and the RECORD velocity sums as `va.x = v1.x + va.x` (component form: the original's `fld va; fadd v1` in all 36 sums, `va += v1` loads v1 first). Raw insdiff -/+ lines 1278 -> 762, --norm 454 unchanged (it masks stack offsets), size 6018 -> 6023 (orig 6021; the moved slots change disp8/disp32 encodings), differing bytes 4948 -> 5249 (positional). Tried, no gain: one-expression mask test (frame top right, raw 1125, both temps stored in the arms), c0/c1 split (1118, M0 stored in both arms), `c = c & M` / `(c & M2) == 0` (same as before), Mask with a separate call-result r, inverted test or one exit (the join stays in ecx; the original joins in eax), Scale(Vec3&, const float&) or written out (same slots), `cnt++` (same), f2 computed before f1 (same slots), c1 before c2 (raw 736 but 6013 bytes and the cull registers worse), `Tri* A = head` before c2 (same), plane d products as `p.z * N.z` (identical: VC6 canonicalises the operand order). Left: f2/this slot swap (final counts 19 / 18), Mask join register (ecx vs eax) and `and [c],ecx` (orig load/and/store), cull other/t in ebx/esi (orig esi/ebx), t biased +4, a0/a1/a2 and dv slots in the main loop, tm in a register (orig memory).
// 2026-12-19 (iteration 272): named CollideWith (previous line `int CarBody::FUN_0041d7d0(CarBody* other, int flag)`: commit 3ac94a9). Evidence: it
// clips the other body's collision triangles (other->attach->p, transformed to world) against this body's box planes and sphere, tests them
// against this body's own triangles (CShape::Test / Edge) and for each touching point records a contact (triangle, point, normal, relative
// point velocity) in this body's contact array (elems / contactCount) and, when `flag` is set, the mirrored one in the
// other's; it returns the number of hits. Callers: Car::CollideWithCar 0x458590 (flag = 1, counts the hit on both cars) and the tumbling
// prop (src/unk_40a640.cpp); Car::ApplyCarCollisions then resolves the contacts (ResolveContacts 0x41fc60). The model reads go through the
// real ColHolder (`attach->p`, was `*B1(x)->model`: same bytes); the contact array stays the BodyTail view (CarBody::elems is the opaque
// BodyElem, CHit the contact layout). Retyped lines' previous text: 3ac94a9.
// 2026-12-19 (iteration 277, ~6 compiles): BodyTail / B1 / FL / CPointVel retired (elems, contactCount, invMass, PointVel): 6023 / 5249 -> 6019 / 5284, raw 764 -> 768, only the invMass block differs (register tie: this ecx / other edx, original edx / ecx). Tried: `f * invMass` operand orders, `other->invMass + invMass` (canonicalised, identical), m1 / m2 locals (6026, raw 827).
// 2026-12-20 (iteration 278, ~5 compiles): 6019 / 5284 -> 6023 / 5249 (raw 768 lines): f1 / f2 as `float f1 = invMass; f1 *= f;` (the exact sibling 0x453940's copy-then-scale; the invMass block now has the original's instruction shape, `this` in ecx vs the original's edx and the f2 / this slots -0x20 / -0x18 swapped remain). Tried: the shares with the common factor written out twice (CSE'd to the same code as f), c1 declared before c2 (6013 / 5258).
// 2026-12-20 (iteration 281): the six plane rows as `const Vec3& m = local.Row(n);` (were `*(Vec3*)&local.m[4 * n]` casts; previous text:
// commit 6c4453f): bytes identical (6023 / 5249).
// 2026-12-20 (iteration 281, ~10 compiles): 6023 / 5249 -> 6013 / 5248, raw insdiff 768 -> 736 lines (--norm 460 -> 454): `Tri* A = head;` then c1
// before c2 (the original's order: it stores A first and builds c1 from `this` in ebx before c2 from `other` in esi). With it `this` is
// in the original's slot (-0x20, f2 at -0x18) and the invMass block has the original's registers (this edx, other ecx). Left: `other` is
// no longer held in esi across the cull loops (reloaded from [ebp+8] for c2; the original keeps it in esi with om / ntris in ebx), tris
// in esi (original edx -> ebx), 8 bytes short. No effect / worse: `ColModel* om;` declared at the top (identical), the cull section in
// its own block with head / tail before it (6030 / 4938, raw 771), `contactCount++` (identical), A first with c2 before c1 (6023,
// raw 768), 1..8 typedefs before the function (identical: not a symbol-count tie).
// 2026-12-21 (iteration 286, ~20 compiles): which copies the iteration-285 probe (no user Vec3::operator=: 5248 -> 4664, raw insdiff
// 734 -> 488) moves. Per-group probes with a scratch POD block copy (`*(PodV3*)&x = (const PodV3&)y`, not kept): the six `p = bx[k] * m
// + position` and the six `dv = -dv`: 734 (no effect); the three negated plane normals `N = -m` (planes 1 / 3 / 5): 488, the whole
// probe result. No assignment in the original is a rep movsd or a base-pointer mov run: every Vec3 copy reads the operator result
// through [eax] into the destination's own slots under both operator= forms, and what moves is the frame layout (XformT argument homes
// -0xc8 / -0x58 -> the original's -0x54 / -0x5c, the operator temp -0xd4 -> -0xd0) and the cull-loop registers. The effect is
// cumulative: one or two of the three normals as block copies give 734 / 738, all three 488. Member-wise copies in every spelling give
// 734: `planes[k].n = -m` without the N reference, void AssignV(Vec3&, const Vec3&), Vec3&-returning AssignR, float* source, PodV3*
// destination with Vec3 source reads. So the original assigned the three negated rows through a trivially assignable type, while
// Vec3 keeps its proven user operator= (iteration 285) and the implicit operator= of a struct holding a Vec3 (CPlane) would still call it.
// Not landed: 0x4203b0's result is Vec3 and no honest local type gives the block copy. Lead: the class of 0x4203b0 / 0x4203e0 / 0x420430
// (iteration 223: these were the pre-merge Vec3's, which had no user operator=; ScenePoint had it) for CPlane::n and the negated rows.
// 2026-12-22 (iteration 287, ~20 compiles + 1 full probe run): the plane-normal type lead, decided: no second class, nothing kept. Evidence:
// 0x4203b0 stores the never-read return flag (`mov [esp],0`), so its result class has a destructor, and its 33 call sites (Collide,
// CollideWith x9, Respond, ViewManager::UpdatePose, the mirror camera, CarLight / CityLight, ParallelShadow::Prepare, SnowFall `-Up() * s`
// into 0x40b0c0, DrawNameTagWide, ReadCamera2) all use it as today's Vec3 (dv = -dv here, Vec3 rows elsewhere); the six exact callers are
// indifferent to the user operator=. CPlane has no other user than Collide / CollideWith. A trivial CPlane::n is only reachable without
// casts as a POD base of Vec3 (`class Vec3 : public Vec3Pod`, CPlane::n a Vec3Pod; scratch probe): here 5248 -> 4664 (6017 B, raw 488),
// Collide lines better but its positive copies locally wrong; full run: every other function identical, two reactors flip
// (FUN_004a2440, LoadConfig) and the asm-kept 0x4b5850 does not compile (`fstp r.x` cannot name an inherited member in VC6 inline asm).
// The original's copies of the negated rows are the same instructions under both operator= forms (iteration 286), so the gain is a
// frame / register basin, not a copy shape: no type landed. NOTES iteration 287.
// 2026-12-22 (iteration 288, ~95 single-file compiles in a scratch copy): the frame layout of the POD probe, without changing the copy type.
// Finding: it follows the NUMBER of block copies into planes[], not which ones and not the copy instructions: with any three of the six
// plane normals as block copies (scratch casts: planes 1 / 3 / 5, or 0 + 1 + 3, or 0 + 4 + 5, or 0 / 2 / 4) the XformT homes go to the
// original's -0x54 / -0x5c, the operator temp to -0xd0 and `other` to esi (planes 0 + 4 + 5: 6021 B / 2266, raw 548; 1 / 3 / 5: raw 488);
// one or two copies change nothing, four to six keep only other = esi. Dropping six reads of planes[] elsewhere (probe: d of planes 0 / 2
// from m) also gives other = esi, so the lever is the IL reference count of planes[] (refs through `Vec3& N`, a `CPlane*` pointer or
// helper parameters are counted the same after propagation). No natural spelling with Vec3's user operator= removes them: identical
// (734): `N = m` for the positive rows, no N references, one function-scope d, a `CPlane* box = planes` pointer for the masks, a
// WorldSphere(SphC&, ...) wrapper around XformT (reference, SceneBounds and pointer forms), Mask as VertMask(TVert*) or reading t->v[k]
// (VC6 keeps the cell in ebx across the call; the original re-reads [ebx+0x28] only because t holds ebx), t / c / i / tm declared at
// function scope, 0..8 temporaries in a function compiled before this one (not a TU-level count). Worse: `Vec3 neg = -m; N = neg;`
// (2162), `q = -m; N = q;` (q is not the negated row: 1604), copy before p (880), d as one expression (786), head / tail first (722
// raw but 6017 B / 5298), the masks in one TriMask(t, planes) helper (952). So the original's three negated normals are block copies
// (their local shape equals the member-wise one, the positive rows' does not), i.e. the copy type is the cause; see NOTES iteration 288.
// Kept (same bytes and relocations): the box read through the typed ColHolder (`col->box.a / b / c / d`, no float* cast or raw
// indices) and Collide's VertMask for the cell masks.
// 2026-12-23 (iteration 313): 6013 / 5248 -> 6021 (size exact) / 299 bytes, raw insdiff --resolve 736 -> 102 lines, x87check 64 -> 0 of 133. Kept:
// the contact records as whole-vector copies (RECORD); planes N = m; each cull loop with its own element pointer taken from om->tris (a
// pointer copied from another local gets the loop optimiser's +4 base, one loaded from the member does not: combine pass 0x10746a2f);
// `if (head == 0)`; hits / gen before v1; An after a0..a2; VertMask with one exit. Previous lines: commit ecb20a48.
// Left: operand order (N or p loaded first) of three plane products; the scratch register rotor is one step off from the first mask on
// (traced: the original gives the first vertex edx and the third ecx, ours the reverse), which also orders c1 / c2; `A = head` is stored later.
// The six plane distances are one spelling, DotXYZ(p, planes[k].n) (the third sum's different order came from VC6, not from the source): 299 -> 252 bytes, planes 0 and 1 match,
// x87check still 0 of 133. Previous lines: commit ef69630f. 252 block forms scanned (setter helpers, m by row or accessor, p per block, N by reference): none better.
// The original's unwind state 3 (q, ebp-0x68, the slot of v1) is never read or written; Collide's state 8 is the same case.
// 2026-12-23 (iteration 314): the contact dots through inline functions: planes 0 to 5 and the contact blocks now equal the original (the
// twelve calls add twelve symbols: planes[2].n.y becomes the last number of its block of 32, planes[2].n.z starts a new block; computed
// from the trace first, confirmed with 12 dummy variables). A single plain DotXYZ gives the planes too, but sums the shA contacts x, z, y.
// Left: only the scratch rotor from the first vertex mask to c1 / c2. Traced: the reload of t->v[0] after PlaneMask must be coloured after the
// first `c = v->pad` web (ours: priority 80 against 68), the reload of t->v[2] before the third one (80 against 84). Then v[0] avoids ecx,
// the first mask gets ecx and every later scratch register follows. About 450 cull-loop, VertMask and declaration forms: none.
// 2026-12-23 (iteration 316, code unchanged): correction, our q is at ebp-0xa8, not at the original's ebp-0x68 (v1's slot). Its slot depends on the names of
// the locals (see Collide); 12 names with 24 sets of names for the other locals do not give -0x68. Mask loop, priorities: first pad 68 against the
// reload of v[0] 80, second reload 88 / pad 84, third reload 80 / pad 84; the original needs first pad > reload and third reload > pad.
// 2026-12-23 (iteration 321, code unchanged): re-traced. First mask: the c = v->pad web has 68 = 2 * (4 * n10 + 6 * n12) (n = webs in its two blocks), the reload of v[0] 80;
// third: c web 84, reload 80. So either one more web in each of the first mask's two pad blocks (88 > 80), and for the third one web fewer in its pad block
// or one more in the reload block. The 46 single and paired accessor forms (see Collide): none scores better than the present code.
```

## CarBody::Collide 0x41ca70 (exact since 2026-12-23, iteration 327)

Moved unchanged from the comment above the function.

```
// 2026-12-23 (iteration 326): 436 -> 54 differing bytes. TriMask (above) keeps the mask in ebx as in the original.
// LEAD: an unused Vec3 after `pt` (the original's state-8 object) leaves 6 bytes: `mov byte [ebp-4],4` stands one place too early, before
// `fmul st,st(1)` (0x41cb0c). Replayed: the mark is ready in cycle 24 and fills the free integer slot of cycle 28; the original issues it from
// cycle 29 on. No spelling of the scaling, the declarations of mn / mx or the transform's arguments moved it. Not kept, because not exact.
// 2026-11-16 r27 (not kept): literal `return 0` early exits + late `result` gave 695 -> 683 insns but left the exact size (3423 -> 3408) and +6 bytes. Original has 4 ret: its first exit reuses the entry `xor eax,eax` zero in eax, so its epilogue differs and is not merged; ours keeps zero in edx, exits merge (2 ret). Lever: get the entry zero into eax.
// NONMATCHING: size now equal (3423) but frame is 8 bytes smaller (0x170 vs 0x178) and register roles differ (original keeps &ax in edi and &pos in a spill slot, t in memory, hit in esi)
// 2026-11-13: flat `while (it != end)` + `if (head == 0) return 0;` (early epilogue now inline like the original), mask pass fixed (c0/c1 = Mask result, `while (cur)`), top-level `int result`, hit/mt/nTris/t/cnt/gen decl order: +47 -> 0 bytes, 711 -> 695 insns differ; pl[] stays at -0xfc vs -0x100, op*/op+ plane code still differs
// Tried 2026-10-31: base pointer bp=&box->mn for mn/mx/ctr/rad (b+4 as in the original), mn/mx select-then-store form, extra Vec3 (EH state 5 before pl), decl-order sweeps of mn/mx/ex/ey/ez/bp; 772->752 insns; still differs: frame 12 bytes smaller (original keeps sphR, one more spill, locals at different slots), early b==0 return is an inline epilogue (original has 4 separate return epilogues, ours merges them).
// 2026-11-04: EH stores/calls now identical to the original: sph is a CPlane (sph.d = bp[9] is kept), Tri3 has an empty ctor/dtor + Init() so ta/tb are states 15/16 declared before the loop, pt is a ScenePoint (operator+ = 0x419f00 ScenePoint), `if (head == 0) return 0;` before the model pass. Remaining: frame 0x170 vs 0x178 (result/cnt/t slot reuse), epilogue/register roles.
// Tried 2026-11-01 re-pass: overlap test as `a >= lo && b <= hi` through a forceinline In() (752->751, +13 bytes); the original preloads the second vertex value (fld tv4->y; fld tv6->y; jb pops it) which no helper signature, temp pair, double args, & or ! forms reproduced; ey/ez chains (original hoists fld ey before the sign test, mov ecx,[ey]) unchanged by float/unsigned temps; x87 mnemonic streams otherwise agree.
// 2026-12-06 (agent t2, ~45 compiles, not kept unless noted): kept `nHits = 0; if (b == 0) return nHits; int result = 0;` (2810 -> 2806 bytes, size equal). Not kept: literal `return 0` on every exit + flat while loop + `if (head == 0) return 0;` (3410 bytes; same code as nested form); literal early exits + late `int result` after Init (3463 bytes, +40, but then both ehvec_dtor calls and the early b==0 epilogue line up with the original: the original returns result only at the end, from a spilled zero at [ebp-0x104]); wrapping pl/sph in an inner scope (3385 bytes; dtor lands before the head test but the final dtor disappears); `Vec3& AX = ax` alias, `const Vec3& tn = t->n` hoist, head/tail decl moves (no effect or worse). Open: the original keeps the entry zero in eax and &ax in edi (lea edi,[ecx+0x20]) and `t` in the dead q slot [ebp+8] with &t->n in ebx; ours puts the zero in edx.
// 2026-12-09 (loop 97, rung 1, structural, ~75 compiles): insdiff --norm 1472 -> 1131 lines (size 3423 -> 3383, 2806 -> 2915 bytes: the size moved, judge by lines). BEHAVIOUR FIX: both list appends did `tail = t; tail->next = t` (t->next = t, a self-loop); now `if (head == 0) head = t; else tail->next = t; tail = t;` as the original (pass 1 duplicates `tail = t` into both arms). Structure now as the original: literal `return 0` exits, sph then pl declared after the head test (EH 5 -> ehvec), `int result` after HashMap::Init, `mx = mn` before the ex selects, ey/ez through the Extend helper of unk_4581f0.cpp (sign word + loaded edge; a plain `a + mn.x` body is 1239), box test as preloaded x87 locals `yb`/`ya` in nested ifs (as TriCollector::Contact 0x419770), mask pass with a VertMask() helper (same as 0x41d7d0's Mask) iterating `scan` and relinking a saved `cur`, plane d as `pt.x * n.x + ...` (gives the original's n.z-first loads), `int touch = dd <= rr` (setle, as 0x419770), memberwise hit stores (a Vec3 `hit->pt = cp` made three strength-reduced hit pointers), `tn = &t->n` (ebx as the original), for loops with `t = t->next, gen++`, `result = 2` before `nHits = cnt`. CPMask::Mask / Tri3::Init are 0x41ba60 / 0x4b5920 (CarBody::PlaneMask / CShape::Init): names only. Left (register map, not structure): edi holds &pos where the original keeps &ax (so the entry zero lands in edx and the plane code differs); the first-loop `it` gets ebx where the original spills it to [ebp+8]; in the main loop t wins edi and m is spilled (biased +4) where the original spills t to [ebp+8] and keeps m in edi (a probe without the six `hit->tri = t` stores flips it; e-key, w0..w2, loop-form, copy-variable, decl-order variants do not). Not kept: ScenePoint/POD copies of t->c (EH state 0x11 / hoisted), Vec3& or float* alias for ax (spilled), by-value ScenePoint sphere helper (not inlined), unsigned index loop (jbe), two-return VertMask (c spilled).
// 2026-12-09 (loop 98, rung 2, ~80 compiles): insdiff --norm 789 -> 706 (size 3383 -> 3394 of 3423). Kept: `Vec3 cp` declared once before the loops (after ta/tb) while `Vec3 nrm` stays in the Overlap block: the original's frame (0x178) has nrm in its own slot at ebp-0xa0 instead of sharing the plane temporaries' slot, cp shares; `pl[0].n = az` before the plane-0 `pt =` (n-first for plane 0 only: 750 -> 706; other planes worse); first loop caches `end` in a local. Steering lead, NOT kept (not exact): `pl[3].d = -(pt.x * ax.x + pt.y * ax.y + pt.z * ax.z)` (or `pt.x * -ax.x + ...`) raises ax's use count so VC6 keeps &ax in edi and the entry zero in eax as the original (first 370 lines then match): 706 -> 672/666 lines; the same for az/ay planes, or d via az for plane 0/1, is worse. Open register map: the original keeps &az in ebx for planes 0-1 and &pos spilled at [ebp+8] (ours: &pos in ebx, &az spilled); in the first loop `it`/`end` both spilled ([ebp+8], [ebp-0x30]) and in the main loop t spilled / m in edi (ours the reverse): these cost ~9/14/12 bytes at the Find/Init/Overlap calls. No effect: Vec3 alias or `const ScenePoint& P` for pos/az, `&pos.x` vs `&pos` spelling, `return nHits`/zero locals for the entry zero, do-while mask loop (the original keeps the entry test), c0/c1/c2 mask locals, TVert* locals, AxisPlanes helper (911+), address-taken t, m/gen declaration moves.
// Merge review 2026-12-09: the old `Vec3 dead;` steering local (EH state 8) removed: insdiff --norm (autojunk off, fixed tool) 825 -> 789 without it, base was 1202. The list-append self-loop fix verified against the original (no `mov [reg+0x14],reg` self store).
// 2026-12-09 (iteration 122, rung 3b, ~60 compiles): insdiff --norm 706 -> 628 lines (size 3394 -> 3389 of 3423, 2927 -> 2484 differing bytes). Kept (all natural, behaviour-neutral): `pl[0].d` and `pl[3].n` written through az.x / -ax.x member reads (more source references to ax/az: VC6 then keeps &ax in edi and the entry zero in eax as the original, the earlier `-(...)` steering without its fchs); `dx/dy/dz = m->c - t->c` (m first); one-expression `VertMask(v0) & VertMask(v1) & VertMask(v2)`. Tried, no gain: the same member-read form for pl[1]/pl[2]/pl[4]/pl[5] n or d (+10..+90 lines), pl[0].n after pl[0].d, a Record() forceinline helper for the six hit stores (same bytes: no t-count change), e0/e1/e2 locals for t->e (+4), m as `&mt[n]` index, while/do-while outer loop (same), end() in the loop test (same), rr via float/double temp or swapped (same), c0/c1 separate mask locals. Open: &az is not an address candidate (az.x reads are this+off), so pos wins ebx and &az is spilled where the original keeps &az in ebx and &pos at [ebp+8]; original accumulates `c = M0; c &= M1; c &= M2` in ebx with each inline result in eax/ecx, ours keeps c in memory in the one-expression form (lines fewer, structure worse); main loop still has t in edi and m spilled.
// Merge review 2026-12-09: kept the statement form `c = M0; c &= M1; c &= M2;` (the original's structure; 638 lines, 3385 bytes,
// 2481 differing) instead of the one-expression mask (628 lines, 2484 differing); the Record() helper is kept (byte-neutral, six uses).
// 2026-12-13 (iteration 135, rung 3b, ~50 compiles): insdiff --norm 638 -> 574 lines (size 3385 -> 3401 of 3423, differing bytes 2481 -> 2898: shifted, judge by lines). Kept: `pl[3].n = -ax` (the original has the unary-minus call there: call count now 39 = 39), VertMask with two returns (mask loop now matches the original's c-in-ebx shape), `te1 = t->e[1]` hoisted (two uses; te0/te2/all three are worse). Tried, no gain: t/m register flip via tc/tr/td/tcx/mc locals, `tail == 0` for the second head test (loop test at top, +9 bytes, 582), pl[0]/pl[2]/pl[3] n/d spellings (597-664), first-loop it/end/decl-order variants, inner loop forms (572-584). Cause of the remaining -22 bytes: the original keeps t spilled in [ebp+8] and m in edi, with the outer loop entered by `jmp` to a bottom test (head != 0 not elided); ours keeps t in edi, no entry jmp.
// Merge review 2026-12-13: `int* te1` (only e[1] hoisted out of the loop) is steering and was not merged; without it `pl[3].n = -ax` is worse (652 lines), so only the VertMask two-return form is kept: 638 -> 623 lines, 3385 -> 3381 bytes.
// 2026-12-14 (iteration 148, rung 3b, ~38 compiles): insdiff --norm 623 -> 544 lines (size 3381 -> 3401 of 3423, differing bytes 2482 -> 2805: shifted, judge by lines). Kept: `int e1 = (int)t->e[1]` hoisted out of the inner loop (two uses, Find+Insert; e[0] alone 577, e[2] 617, e[0]+e[2] 553, all three 619, e[1] declared inside the Overlap block 623; position among the loop-top locals is irrelevant) and `int result = 0` declared at the top (544 vs 545; result after the entry zeros). Tried, no gain: shared `CTri* t` for the first/main/mask loops (548-627), me0..me2 hoists of m->e (same), end() in the first loop test, nTris/mt inline (620), VertMask(t, i, pl) index form (identical code: VC6 CSEs v), pl[3].n = -ax / pl[1] / pl[5] memberwise / pl[0].d via pl[0].n (574-772), `int c`, `!c`, cur declared with c (same). Left: mask loop keeps c in memory because v takes ebx (original: c in ebx, v re-read from scan->v[i] after each call); main loop still t in edi / m spilled, no entry jmp.
// Merge review 2026-12-14 (iteration 148): NOT merged. The `int e1 = (int)t->e[1]` hoist is asymmetric (only edge 1 of three; like the rejected te1 hoist) and raised differing bytes (2482 -> 2805); the `int result = 0` move alone is 2481 bytes / 622 lines, not worth moving the declaration away from its use.
// 2026-12-14 (iteration 162, rung 3b, ~13 compiles): nothing kept; insdiff --norm stays 961 lines (size 3381 of 3423, 2482 differing). Tried: index loop `list[i]` for the first pass (3388 bytes, 963 lines: sub/sar count test, not the original's pointer compare), `while (it != end) t = *it++` (3379, 964), `tail == 0` for the second head test (3393, 981; fewer-line only with the old baseline), `pl[3].n = -ax` (3383, 1042), w0..w2 as inline `&m->v[i]->x` (1022), `touch` local removed (3376, 972), `Vec3 mn, mx` declared before ex/ey/ez (984), `tn` local removed (identical). Still open: original keeps `it` in [ebp+8]/`end` in [ebp-0x30] in the first loop (ours: it in ebx) and &pos in ebx for planes 2-5 (ours &pos spilled to [ebp+8], this copy in ebx).
// 2026-12-15 (iteration 220, ehcheck --nonmatching): the original's unwind map has a state 8 (a Vec3-sized object at ebp-0x80, empty dtor) between pt (7) and the six operator* temporaries (9..14, their parent is 8, ours 7); built had 18 states, original 19. Kept: `Vec3 pp = pos;` declared after pt, the six plane points use `+ pp` (EH structure now equals the original's: 19 states, parents equal). Size 3381 -> 3421 of 3423, differing bytes 2482 -> 2407 (1 compile).
// 2026-12-19 (iteration 276): defined on CarBody (the ColBody view of include/unk_41ca70.h is retired): box = attach (the ColHolder: mn =
// box.a, model = p), ax / ay / az = the rows of SceneNode::local (references to local.m[0] / [4] / [8], as CollideWith's), pos =
// position, hits = elems (BodyElem is the contact record), nHits = contactCount. The old definition follows the new one in a dated `#if 0`.
// 2026-12-20 (iteration 281, 2 compiles): the axes as local.Row(0 / 1 / 2) (were Axis(local, n), the retired helper above; previous
// text: commit 6c4453f): bytes identical (3416 / 2393).
// 2026-12-22 (iteration 287, probe only, nothing kept): CPlane::n as a trivially assignable 3-float base of Vec3 (`struct Vec3Pod
// { float x, y, z; }; class Vec3 : public Vec3Pod`, include/ scratch copy; the CollideWith lead): 3416 / 2393 -> 3421 / 2407, raw insdiff
// 1259 -> 1242 lines, --norm 725 -> 690. Locally contradicted: `pl[0].n = local.Row(2)` becomes a block copy hoisted above the k * v call,
// while the original copies the positive rows z / y / x interleaved with the d products (member-wise shape, as CollideWith's planes 0 / 2 / 4).
// 2026-12-22 (iteration 288, shared-cause check for CollideWith's frame layout, no compile of its own): Collide's plane copies are not
// count-sensitive the way CollideWith's are (iteration 286: its negated normals as block copies change nothing). Kept, same bytes: VertMask
// calls the real CarBody::PlaneMask (was the CPMask view; the call now resolves to 0x41ba60). 3416 / 2393, raw insdiff 1259 unchanged.
// 2026-12-22 (iteration 312): 3428 / 2267 -> 3426 / 2258 bytes / differing, raw insdiff 1248 -> 815 lines (683 with the lead at pl[]),
// x87check 1 -> 0. Every plane d reads its own pl[i].n; points add `position`; SceneBounds instead of the float view; no `mt` local (m in
// edi and t spilled as the original); cp beside nrm; centre distance as t - m. Open: the first loop's `it` gets ebx (colouring priority
// 41, the original leaves it in [ebp+8]); the mask loop keeps c in memory (original: ebx); our centre copy is hoisted out of the inner
// loop (original: inside); hit store order. Previous lines of the body: commit 8b843699.
// 2026-12-23 (iteration 313): 2258 -> 2290 differing, raw insdiff 813 -> 885 from VertMask's one exit (it brings CollideWith to its exact size).
// The state-8 object (ebp-0x80): no instruction uses it, its slot is shared with scalars, as with CollideWith's q. Used forms tried in its place: a
// normal n copied into the pl[].n (positive, negated or all six rows), the centre copy tc, the difference d, cp and nrm: all contradict
// the original's unwind map or its stores, or are worse than an unused object. Not merged.
// 2026-12-23 (iteration 314): the vertex masks start from ~0u and the six plane distances use DotXYZ, both as in CollideWith (the first: raw
// insdiff 883 -> 813, 2290 -> 2258 bytes; the second: same bytes). Previous lines: commit e92556f4.
// 2026-12-23 (iteration 315): 2258 -> 451 differing bytes, 3426 -> 3423 bytes (exact size), raw insdiff 813 -> 805 (403 / 390 with the LEAD below). No block scope around
// the planes (VC6's alias edges depend on the scope of the declarations: with sph / pl / pt at function level, as in CollideWith, the
// plane block is identical); the main loop runs on `A` and reads model->nTris in the inner loop, both as in CollideWith; the box
// test reads the packed indices into ib / ia first, as TriCollector::Contact 0x419770; the distance subtracts in place in tc. Left: the mask
// loop's registers. The original keeps c in ebx and the second and third vertex are read again after PlaneMask; here those two vertex
// webs (priority 80 and 52) and the first (56) stand before c (44), so c is spilled. Previous lines: commit c9eaac7c.
// 2026-12-23 (iteration 316): 451 -> 436 differing bytes: the mask starts as `c = ~0u; c &= ...`, as in CollideWith; the first mask now equals the original.
// Previous lines: commit 75ebb745. Traced, the priority formula gives every number: c was 44, now one web of 56, v[1] = v[2] = 72. c needs 72 (a tie
// goes to c, it is defined later): one more counted use in the last block, or two more webs there. 55 VertMask signatures give the same code.
// LEAD: `c &= ` in both arms of VertMask (c by reference) puts c in ebx with both reloads, raw insdiff 428 -> 151, but the arms do not join,
// `test ebx,ebx` stays, and CollideWith goes 46 -> 1000 or more. State 8: the slot of an unused object depends on its name and on the names
// of the other locals, not on its place in the source: `Vec3 v` gives the original's ebp-0x80 if pl / sph / pt are called planes / cc / p, as in
// CollideWith (a coincidence is possible: 1 name in 12). Start: the state 4 mark takes the free slot in cycle 28, the fmul is ready in 29;
// the original's mark is not ready before 29. Seven places for mn / mx and the widths: none.
// 2026-12-23 (iteration 321, code unchanged): accessor webs tried at every read of t->v[k], v->pad, attach, attach->p, nTris, tris, e[k], contactCount, elems
// (singly and in pairs) and next: none puts c in ebx. LEAD, not merged: an accessor for attach (or attach->p) in this function alone gives 436 -> 432
// differing bytes, raw insdiff 402 -> 395 (one-site helper, function not exact). The condition stays: c needs priority 72.
```

## include/car_body.h: PlainMat4 (retired in iteration 232)

Moved from include/car_body.h on 2026-12-25 (iteration 358).

```cpp
// fakematch: 2026-12-15 (iteration 217): PlainMat4 is unused since CarBody::world became SceneNode::world; retiring it (-9 symbols in every TU)
// flips LoadConfig 0x411600 (the symbol-count tie of iteration 199, 6 bytes), so the declaration stays.
// 2026-12-15 (iteration 232): retired (unused); the reactors it held are settled with real declarations (NOTES iteration 232). Old text:
#if 0
struct PlainMat4 {                      // 4x4 float matrix without constructor or destructor
    float m[16];
};
#endif
```

Moved from the source on 2026-12-25 (iteration 361); unused helpers, no caller left.

```cpp
static inline const Vec3* Addr(const Vec3& v) { return &v; }
// Adds the edge e to the lower or upper corner of the box, per component, by the sign bit of e
// (the same helper as Car::FUN_004581f0's in car_collision.cpp).
inline void Extend(const Vec3& e, Vec3& mn, Vec3& mx)
{
    unsigned int sign = 0x80000000;
    unsigned int sx = *(unsigned int*)&e.x;
    float a = e.x;
    if (sign & sx) { float t = a; t = t + mn.x; mn.x = t; } else { float t = a; t = t + mx.x; mx.x = t; }
    unsigned int sy = *(unsigned int*)&e.y;
    float b = e.y;
    if (sign & sy) { float t = b; t = t + mn.y; mn.y = t; } else { float t = b; t = t + mx.y; mx.y = t; }
    unsigned int sz = *(unsigned int*)&e.z;
    float c = e.z;
    if (sign & sz) { float t = c; t = t + mn.z; mn.z = t; } else { float t = c; t = t + mx.z; mx.z = t; }
}
inline int Bits(const float& f) { return *(const int*)&f; }
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    v.x *= k;
    v.y *= k;
    v.z *= k;
// ----
    pu->x = u->x;
    pu->y = u->y;
    pu->z = u->z;
// ----
    centre.x = off.x + centre.x;
    centre.y = off.y + centre.y;
    centre.z = off.z + centre.z;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline float DotGroupYZ(const Vec3& a, const Vec3& b) { return a.x * b.x + (a.y * b.y + a.z * b.z); }
static __forceinline float DotGroupXZ(const Vec3& a, const Vec3& b) { return (a.x * b.x + a.z * b.z) + a.y * b.y; }
static __forceinline void Z3(Vec3& v){ v.z = 0; v.y = 0; v.x = 0; }
static __forceinline float DotXYZ(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static __forceinline void Record(BodyContact*& hit, Tri* t, const Vec3& cp, const Vec3& n)
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    float sx = scaleInv.x;
    SceneTransform* mi = &inertia;
    mi->m[0] *= sx; mi->m[1] *= sx; mi->m[2] *= sx;
    float sy = scaleInv.y;
    inertia.m[4] *= sy; inertia.m[5] *= sy; inertia.m[6] *= sy;
    float sz = scaleInv.z;
    inertia.m[8] *= sz; inertia.m[9] *= sz; inertia.m[10] *= sz;
```

## 0x41d7d0 `CarBody::CollideWith`: Vec3 pointers for the triangles (2026-12-28)

With the Vec3 pointers of Tri3 22 lines differed at the first planes. It was the counters: `contactCount++` and `other->contactCount++` instead of `contactCount = contactCount + 1`
make the plain form exact. (With `&...position.x` cast back to Vec3 in at least six of the eight pointers it was exact too, for no good reason.) No tag.

## Notes moved from the source (2027-01-01)

DotGroupYZ and related dot products

DOT2: the original chains dot2 z,y,x for the shA edges and x,z,y for the shB edges.

CollideSphere (LEAD)

LEAD (2026-12-25, iteration 355): one test for both, or SceneSphere::Contains 0x414370 expanded: with that function's body the second test has its sum in the
other operand order (6 of 6021 bytes), the first one needs three floats (a Vec3: 1698 bytes); as free functions both fail.

CarBody::CarBody 0x41bab0

Zero-store groups are Vec3::Clear, so that they keep source position against EH-state and vtable stores.

CarBody::Integrate 0x41c010

Adds the forces (times dt) and the impulses (force2, torque2) to the momenta, clears them and works out the velocities.
Scaling goes through Vec3's inline copy constructor (`Vec3 t(force)`): its dead x copy folds away, so

CarBody::IntegrateRotation 0x41c540

Moves the body by one step dt: the centre of mass by the velocity, the orientation by the angular velocity; the position follows.
Declare dq BEFORE the products (gives the original's lea ecx / EH state 2 placement).
A single-trip for loop (folds only by constant propagation) separates the products from the k scaling.

CarBody::IntegrateRotation 0x41c540 (loop)

fakematch: the original has a block boundary between the four products and their scaling (dq is constructed
first, yet the products are evaluated in place); a branch that only constant propagation removes gives it.
`int once = 1; if (once)` and a loop over the scaling/add/normalise statements are byte-identical.

EXTEND macro (CarBody::Collide)

Moves one coordinate of the lower or upper corner by the edge component e, by e's sign bit. A macro: the edges'
fields have to be mentioned in Collide itself, then they are numbered before ScaleEdge's width and the width stays the first factor.

CarBody::Collide 0x41ca70

The unwind slot of the unused object is set by the names of the locals: a named local that nothing references keeps the
offset it gets while the locals are read, minus the sizes of all named locals listed up to and including it, in the order
of the front end's 16-bucket name hash. So do not rename the locals.
Collides the body's collision model with the collected track triangles: culls them by the moved box and its planes, then records the
contacts (2 if there are any, else 0). Nothing checks their number against the 256 records.
An entry without code takes the original's integer slot of cycle 28: the x87 copy of the edge's width. The width is the
first factor only if its symbol number is above those of ey.y / ey.z / ez.y / ez.z, so these are mentioned in this
function (EXTEND, not an inline function). The body of EXTEND decides the order of tc's squares.

CarBody::Collide 0x41ca70 (LEAD)

The original copies the centre (y and z through the stack), 12 bytes of its frame.
LEAD (2026-12-25, iteration 355): as a Vec3 the triangle pair loop differs (3448 of 3423 bytes; `Vec3 tc = a - b`: 3415).

CarBody::CollideWith 0x41d7d0

Collides the triangles of two bodies and returns the number of touching edges. A contact is recorded on this body, and with `flag` on
the other one, if the bodies approach there; its velocity is shared by the inverse masses.
The unused object's unwind slot is the original's (ebp-0x68), by the name rule above Collide 0x41ca70.
TriMask takes the three vertices: that gives the reloads of v[0] / v[2] the original's registers (edx / ecx / ecx). A (head)
declared before ta / tb settles the last 4 lines (found by trying). A named mask variable here costs 24 lines.

CarBody::CollideWith 0x41d7d0 (shares)

Each share is the body's invMass scaled by f, the spelling of the exact sibling 0x453940 (src/car_animation.cpp,
`float a2 = range1; a2 *= t2;`): the original loads invMass and multiplies by the f it keeps (`fld [this+0x130];
fmul st,st(1)`, then `fstp st(0)`).

CarBody::Respond 0x41ef60

Response of the body to its contact records: sums the approach velocities per axis, turns each contact into an impulse and
a friction force on force2 / torque2 and force / torque, reports the hit to the car and leaves the strongest friction work for the sparks.
flag: 1 = take the velocity at the point from the body, 0 = from the record.
Nothing reads or writes unused3 (state 17, at -304; the same in 1.00's table); it stays because the
original's unwind states count an object there.
Its slot depends on the names of it and of the other locals (rule above Collide): with this set of named locals
unused3's name has to fall in hash bucket 4 to 6 (tools/localslots.py): f, friction, tmp and res fit as well; m, r, v or
arm do not. The surface's friction limit `grip` is a named value of loop 2 for that; which of the loop's values had a name
is a guess. Names for the inverse length, the speed, the force, the denominator of k, the normal velocity and the friction
in loop 3 change the code.
The free helpers are right here: `v *= k` for the Scale of av, vel or F changes the code (34 lines each).
With the triangle's id as an int (as in 1.00) this text also gives the 1.00 function 0x41d420 instruction for instruction.

Dot (ResolveContacts)

The point velocity against the normal in ResolveContacts, summed z, y, x like DotZYX of the exact ParallelShadow::RasteriseObject
0x4721b0 (src/parallel_shadow.cpp). The reference parameters put loop 1's field pointer on &c->n.z (c + 0x20) as in the original.
A copy of DotZYX (dot_product.h): with the shared one 54 bytes of ResolveContacts differ, as its symbols are numbered at the include.

CarBody::ResolveContacts 0x41fc60

Response to the contacts of CollideWith (car against car or sign): a fully elastic impulse (factor 2) without friction, and the damage report.
ln.x is a tie-break by symbol numbers: the address temporary of c->n.x must be 3 mod 4, that of c->n.y odd and of c->n.z even,
and the row pointer of ln.x 4 or 5 mod 8. Four spellings together give that: w weighted in place as in Respond (no tx / ty / tz),
Scale() for t and j, one counter for both loops as in Respond, no separate `imp`.

## 2027-01-01: fakematch tags looked at again

0x41fc60: with the products per component in place of `Scale(w, c->imp)`, Vec3::Dot for `w` and `rn`, and `*=` for `t` and `j`, only 4 bytes differ: the operand
order of one product (`local.Row(1).x * c->n.x`). About 8600 written forms around that text keep the 4 bytes.

0x41ef60: 1800 searched and 576 written forms, none exact; 38 bytes differ in the best written one. 0x41ca70: 4640 searched forms, none exact; with the plain
text one store of the exception state is one instruction early. 0x41c540: 6800 searched forms, none exact.

## CarBody::IntegrateRotation 0x41c540, 2027-01-01: solved with members of Quat

The loop that runs once is not needed when the quaternion algebra is written with the members `operator*=(const Quat&)`, `operator*=(float)` and
`operator+=(const Quat&)` of Quat: `dq *= orientation; dq *= dt * 0.5f; orientation += dq;` and `orientation *= 1.0f / (float)sqrt(n);` give the original's bytes.
As free functions, by reference or by pointer, 471 or more bytes differ. The members are in include/car_body.h.

## 2027-01-01, second pass (nothing replaced)

Respond 0x41ef60: about 12,000 forms with plain products and lengths, 17 bytes at best (the order of two products at 278, and of the sum in `torque += CrossProduct(...)`); with the
torque part as a member shared with ResolveContacts 2,257 bytes.
ResolveContacts 0x41fc60: the products of w per component leave 4 bytes, the operand order in `local.Row(1).x * c->n.x`. 64 compiling forms of a shared
world-to-body function: 4 bytes at best, written out. Unused temporaries (0 to 1008) or symbols (0 to 8 at ten places) do not change it.

## 0x41ef60 `CarBody::Respond`: compared with the 1.00 build

2027-01-02: The 1.00 source is ours with `int surfaceId` in the triangle; same code. One expression for the work is 20 lines off, Vec3::Dot 14.

## 2027-01-02: Respond 0x41ef60 and ResolveContacts 0x41fc60
- 0x41ef60: 34 spellings of the work, with the products per component, by Scale() or by operator*=: 1,224 forms. Only the sum in two statements is exact;
  one statement leaves 6 lines at best.
- 0x41fc60: 2,324 forms of the products, `pen`, `inv`, `j` and the torque. Exact only with Scale(w, c->imp); `w.x *= c->imp.x;` and its like leave 2 lines
  (4 bytes) at best, in both builds.

## 2027-01-02: ResolveContacts 0x41fc60, operator*=(Vec3&, const Vec3&)

The tag moved to the operator, because only this function needs it. Before: `static inline void Scale(Vec3& v, const Vec3& s)` of this file for `Scale(w, c->imp);`. Now `w *= c->imp;` with the operator of include/vec3_scale.h, which
MeshModel::Scale 0x4b8ee0 uses too. Of 2,688 forms only the function or the operator is exact; three lines per component leave 4 bytes at best. As a member of Vec3 the operator is exact
here as well (then with `t *= dot;`), but any further member of Vec3 moves a tie in SnowFall::SnowFall 0x474c50 (4 bytes, two reloads swapped; 8 of 64 declaration counts are exact).

## 2027-01-02: Respond 0x41ef60, the work in one expression (tag stays)

All products as vector operators and `float work = m.Dot(dir);` leave one tie (2 lines, 8 bytes at 0xe1: the first dot product loads y before x):
`m *= dir; m *= ct->f; av *= d; vel /= vel.Length(); g *= work; 1.0f / (rn.Dot(ct->n) + invMass); -ct->imp.Dot(ct->n)`, the rest as it is. The same with
`pen = -a.Dot(ct->n)`, `vel *= 1.0f / vel.Length()` and `tl = sqrtf(t2)`. About 22,000 forms around the two (spellings of every dot product, vector copies, helper functions
for the rows, other first loops): none exact.
