# Attempt history: src/car_physics.cpp (formerly src/unk_45ad10.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x45ad40 `void Car::UpdateSteering(float dt)`

Was: NONMATCHING (1404 vs 1404 bytes, 5 differing: wheel 0's `mov ecx,[cosA]; fsin; mov [row2[2]],ecx`, ours both movs before the fsin).
2026-12-05 rung 10 last-mile (~90 compiles): exact. Lever: math.h's inline float wrappers `cosf(a0)` / `sinf(x)` / `atanf(..)` instead of `(float)cos(a0)` on the double intrinsic; the wrapper's by-value float parameter is the only tree difference and it delays the int copy of cosA past the fsin. `cosf(a0)` alone is enough; the whole function now uses the f-forms (same bytes). No effect first: 63 placements of the row2[1]/row2[2] stores among the wheel-0 statements.
2026-12-05 rung 10: 79 -> 5 differing bytes (1404 = orig), one instruction left: the original has `mov ecx,[cosA]; fsin; mov [w0.row2[2]],ecx`, ours both movs before the fsin. Lever: the front wheels share ONE set of function-scope scratch floats (cosA, sinA, sinToe assigned again for wheel 1) instead of per-wheel locals; that gives every original home (a1 -0xc, l1/sinA -0x10, cosA -0x14, sinToe in the dead dt slot) and keeps wheel 1's cos on the FPU stack. Found by sweeping the 150 variable-merge partitions consistent with the original's slot sharing. The asm cross macro is now the shared inline X87Cross (same bytes). No effect on the last instruction (~450 compiles): 30 orders of the row2 stores, double temps on 16 expressions (singles and pairs), by-value/by-reference row setters, 8 cross-helper signatures, chained stores, declaration positions, l0/a0 merge, permute.py 12 rounds. 1.00 has the same mov/fsin/mov shape, so it is source shape, not the 1.01 edit.
2026-11-18 (nothing kept, 4 agent rounds): frame is `sub esp,0x1c` vs the original's 0x20 (not exact). Homes: original sx/sy in the dead dt slot [ebp+8], a1 [ebp-0xc], l1 [ebp-0x10]; ours a1 [ebp+8], l1 [ebp-0xc], sx [ebp-0x10]. Merging sx/sy into one variable gives the original homes for a1/sx but 1396-1400 bytes. Wheel-1 sin-before-cos lowered the raw line count 62 -> 59 but RAISED differing bytes 79 -> 89, so it was reverted. No effect: by-value SinCos helpers (5 forms), double a1/l1/sx/sy (QWORD slots the original lacks), double temps on the angle products, extra sx uses, declaration orders.
Round 18 (2026-11-17): rear block reuses front sp1/tb variables (one slot each, frame now 0x20 = orig; y2 accumulates in tb) 38 -> 26 insns. Left: orig a1 at -0xc/l1 at -0x10 (ours a1 takes dead dt slot +8, l1 at -0xc); decl order, scopes, ref-local, steer-test placement did not move it.
Tried 2026-10-30 night: hand-inlined Toe/Camber using the dt param slot as the ref temp (matches orig [ebp+8]) with base/spring1 copied to locals, and reloading wheel damage per use (114->73 insns differ); still differs: orig keeps x and spring0/base on the FPU stack across the steer math (slot/frame 0x20 vs 0x1c), a/x/y declaration order and wheel-ptr hoisting had no effect.
Tried 2026-11-01 re-pass: loads of spring0/toeBase into locals (all-operands-first fld) plus reusing tb as the y accumulator (y stored in the toe-base slot) 73->53 insns differ; still differs: orig interleaves the tb/sp1 int spills with the flds, frame 0x20 vs 0x1c, and wheel-matrix temp slots.
Round 17 (2026-11-15): rear block mirrors front (cb, sp2 int spills, then s3/cb0 fld; sp1 loaded before tb) 53 -> 41 insns, size 1404 = orig; left: frame 0x20 vs 0x1c (orig keeps sp1 slot reserved, l1 at -0x10, a1 at -0xc; declaration/scope/ref-local variants did not move it).
2026-12-05 (rung 10, dead-log pass): the 1.00 twin (0x4549d0-0x454e28) has no logger call, so the 5-byte gap is not a dead-log effect.

## 0x45b2c0 `void Car::FUN_0045b2c0(void* camera, int time, int dt)`

Was: 198 vs 198 bytes, 79 differ: original loads time/dt/camera into eax/edx/ecx before the first store and schedules the velocity copy and accumulator clears interleaved; tried camera/dt locals, camera store order, velocity copy placement.
History: 2026-12-04 rung3 store order permuted over 120 orders (79 -> 13 differing); rung7 prevVel.SetBits(body velocity) (typed helper, no raw int casts) made it exact.
## 0x45c400 `void Car::ApplySuspensionForces()`

original: FUN_0045c400. Same logic, 739 vs 756 bytes. Open: the original loads the compress pair with
non-popping fsub (fld A, fld B, fxch, fsub st,st(1)) and keeps four separate pointer temporaries; the
Vec3 local slots (arm/dead) and the torque add operand order (fld tmp; fadd torque) are not reproduced.
Anti-roll store order and aggregate initialization each worsened the count by one; a local torque result did too.
Tried 2026-10-30 night: 9 more variants (plain a-b, swapped mul order, split front/rear, const-ref and volatile Sub helpers, hoisted spring locals); 84-87 insns differ at best (hoisting gives 84 but +20 bytes); original keeps both compress loads on the FPU as `fld A; fld B; fxch; fsub st,st(1)` + `fstp st(0)` (a by-value inline float call) which no source form reproduced.
Tried 2026-10-31 re-pass: 20 more variants (named-temp spring compress pair, init of dead/arm/world Vec3 from body fields, store order of lastLoad/load, volatile lastLoad store, arb fill order, decl order of body/c, rp increment placement, per-component force); still 84-87 insns differ; dead=*(Vec3*)rotation init makes size 756 = original but 84 insns; remaining diff is the original fld A; fld B; fxch; fsub st,st(1) compress pair and its four distinct induction pointer temps, not reproduced.
Pass 2026-11-16 (r25): 87 -> 77 insns differ (739 -> 754 bytes, orig 756): W6_Sub takes float temps (t=b; u=a) and its first args are read through W6_Rd, which reproduces the `fld A; fld B; fxch; fsub st,st(1); fstp st(0)` pairs; arb[3] copied as int bits (original fstp/mov eax). Open: loop induction slot numbers (arb/w/count at -0x18/-0x1c/-0x20 in the original, asm operand temps after them), dead/arm Vec3 slot swap, torque add operand order.
Pass 2026-11-17 (ws7): 77 -> 76 insns differ (754 bytes): `trans` declared after the force multiply (original assigns it between the two xforms). Tried without gain: ap/lp pointer induction, arm/dead/world decl order, contact int local, AddTo operand forms for torque, Vec3 arg temp for arm, statement swaps of force add/arm. Next: original keeps contact in ebx and pushes the cross-call args mid-force-add.
Pass 2026-12-03: wheel pointer `w++` as a second loop induction instead of `&c->wheel[i]`: 645 -> 464 differing bytes (753 bytes, orig 756). No gain: dead Vec3 init (771/748 bytes), arm=world init, contact int local, plain lf, left-counter loop, lastLoad pointer local.
Pass 2026-12-04 (size gap, not kept): W6_AddTo returning its vector, nested as the cross's first argument, gives 464 -> 462 (force add interleaves with the arg pushes as in the original, but arm is still computed before the adds); rejected as a contorted form for a 2-byte gain. No gain: ap/lp/count-down pointer inductions (740-754 bytes), asm operand locals at function scope, arm declared before dead/world, Vec3(...) temp for arm, i counted down.
2026-12-06 (rung 10, Sonnet): source-shape retries, none kept. X87XformT for the second transform with any parameter order of a file-local asm helper (mtpo/mtop/pmto/omtp/tmpo/ptmo: 753 -> 755 bytes, 464 -> 286-288 differing but insdiff 61 -> ~180); X87Xform for the first transform too (770 bytes, 494). Remaining evidence: the original stores &arb, lastLoad, the wheel pointer and the count 4 in frame slots (-0x18/-0x14/-0x1c/-0x20) before the loop and keeps the compress pair as `fld A; lea; fxch; mov; fsub st,st(1)`; the Coplanar-style chain-order lesson (test order in the asm layout is inverted: je = not equal) does not apply here.
2026-12-05 (asm->inline-helper sweep): W6_XFORM_ADD as X87XformT with direct arguments: 464 -> 280 bytes and 753 -> 755 size (orig 756) but insdiff 61 -> 182 (transform block moves); with the old locals 463 bytes / 67 lines. Not kept.
2026-12-08 (rung 10, Opus): 464 -> 188 differing bytes, 753 -> 755 (orig 756). The 3 missing bytes were the original re-storing matrix for the second transform: each asm transform gets its own block of operand locals (slots now match); point = w->up declared before dead (stored before EH state 0); arm declared before the force add in its own block (the cross pushes interleave with the force add, arm slot below dead). Open: lastLoad's IV init coalesces with this (add ecx,0x1e34 instead of an early lea edx), which rotates every later scratch register and leaves mov eax,ecx where the original reloads w (1 byte). The original's preheader order (arb, lastLoad, count, edi, w) appears with the spring pointer as a compiler IV (&c->spring[i].vel), but VC6 then anchors it at k (0xcf4), not vel (0xd10); /FAs probes with EH gave 0xcf4 for ~100 equivalent body forms (named fields, Force(), int-read and r-10 forms). No gain: user lastLoad pointer, indexed last = c->lastLoad, arb pointer, wheel as &c->wheel[i], for-init/do-while/i at top, increment order, inverted contact test, arm as a Vec3 temporary.
2026-12-08 (rung 10, Opus, fresh eyes): 188 -> 87 differing bytes, 755 -> 756 (= original size). The loop's eax/ecx/edx rotation was not caused by lastLoad's preheader coalescing (a probe with lastLoad in edx kept it); it came from the end-stop compare: naming both int operands (`int comp = ...; int limit = ...; if (comp < limit)`) fixes the rotation, the w reload at the then-end and the torque add order (comp alone: 96 bytes, torque order flipped). Left: only the preheader (lastLoad init via `add ecx,0x1e34` last instead of an early `lea edx`). Probes: compiler IV inits follow all user pointer inits, so the IV created after lastLoad must be the spring one (&c->spring[i].vel gives the exact preheader order), but VC6 rebases it, and a user `W6_Spring*` too, to k (0xcf4); the rebase depends on which fields are read (dropping k -> dampRebound, dropping the end-stop add -> compress, a new offset in k's place wins) but not on expression form (18 more forms gave 0xcf4). No gain: lastLoad as array reference / const pointer / user pointer (merged with arb's IV), store order, chained stores, closing the Vec3 block before the stores, named damp/over locals, point moved, PassFloat wrappers.
2026-12-08 (rung 10, Opus, IV base): 87 -> 51 differing bytes, 756/756. The spring IV is now a compiler IV (W6_Spring* s = &c->spring[i], named fields) based at vel as in the original, which restores the preheader order (arb, lastLoad, count, spring, wheel; no add ecx). Lever: the damping term written as if/else of two products; with `(sign ? dR : dB) * vel` VC6 bases the IV at k. Probe findings: the base does not follow absolute offsets (shifting the array kept k); it follows the first memory-operand load of a two-load op, skipping fields also read as int or in another block (mini /FAs probes). Left: the arb/lastLoad latch order (lastLoad loaded into ecx first), the rateFront fmul scheduled 2 insns early in the preheader, and the torque add commuted (fld torque; fadd [eax]). Any extra local (dummy, `float* ll = &c->lastLoad[i]`, `float zero`) fixes the torque order: 42 bytes, steering, not kept. No gain: ?:/temp/if-only damping forms (base k/dB/dR), comp/limit placement, body/arb/w decl order, lastLoad pointer/array-ref, store order, torque add forms.
2026-12-08 (rung 10, Opus, latch): 51 -> 38 differing bytes, 756/756. `float* last = &c->lastLoad[i]` declared at the loop top (used by both branches) makes the latch update arb's IV before lastLoad's (ecx/ebx as in the original) and un-commutes the torque add; the same pointer declared at the store only fixes the torque add. Left: only the preheader (rateFront fmul 2 insns early: the original puts push esi; mov esi,body between fsub and fmul). The interleave did not move in ~60 /FAs probes: body/arb/w/front/rear/arb-store order, W6_Sub shapes (const-ref, temp order, plain a-b, a W6_Roll helper), named setup index, const/reinterpret casts, c->wheel, int contact, loop counter forms, user spring/arb pointers (fix the interleave but move the IV inits after the arb stores), wheel by index, continue/inverted contact, c->body in the loop.
2026-12-08 (rung 10, Opus, preheader): 38 -> 9 differing bytes, 756/756. The fmul interleave follows the IR of the anti-roll helper, not body/IV placement (body anywhere, c->body via this: no change): W6_Sub with W6_Rd(&a) (2 early) -> plain args with `u = a; t = b` (1 early, ~40 helper/arg forms) -> W6_Roll(a, b, const float& rate) doing the multiply inside (exact preheader). Left: the torque x add is commuted again (fld torque; fadd [eax]); it flips with the preheader helper form (the W6_Rd/S1 forms kept it), not with dummy locals now (float zero, ll copy, torque pointer, last as reference/+i, refs in W6_Roll); `last` declared at the stores fixes it but breaks the latch (13). Named setup index, split multiply, rate local/reference, member rate getter: structural (748-768 bytes).
2026-12-08 (rung 10, Opus, torque add): 9 -> 0, EXACT 756/756. The commuted torque x add came back to `fld [eax]; fadd torque.x` with a torque-only helper W6_AddTorque that reads v.x into a temp (`float x = v.x; dst[0] = x + dst[0];`, tagged fakematch); `dst[0] += x` works too. No gain: `*(Vec3*)torque += cross`, swapped helper parameters (v, dst), `+=` forms, `dst[0] = dst[0] + v.x`, by-value Vec3 param (729 bytes), named Vec3 cross temp (757), temps for all three components (773); the temp in the shared W6_AddTo breaks the force add (22).

## 0x45bc20 `void Car::PhysicsStep(float dt)`

// Best tested source form: 1946/2002 bytes, 1529 differing bytes outside relocations. A volatile rotp pointer
// improves the target's frame-home shape; direct centre updates reduce the differing bytes further. Volatile posp,
// loop-counter, and radius-local variants are worse. Reordering speed2 to y/z/x emits the target's x/z/y square
// sequence without changing the total mismatch count; hoisting wp2 to match the persistent Vec3 lifetime helps.
// Remaining differences include EH state numbers (target: 3 persistent Vec3 locals), transform argument slots,
// the radius-sum FPU stack, and post-collision centre-of-mass update order. Evidence: ev_c92c59602c67fd58248c61d5b8be6532014a74b970e4fb2582dd1e42d5e74d32.
// Pass 2026-11-17 (ws10, 240->232 insns, 1989->2002 of 2002 = exact size, insdiff 530->~490 lines): savedPos[1..2] read through posp (original `lea esi,[ebx+0x14]; [esi+4]`), centre[1] also cached in a float local (cy, cz), V->dt stored before V->rate. Tried without gain: drag built in place from a Vec3 copy (frame 0x84, size 1983), arm/drag as float[3] PODs (EH states 4,3,5,6 vs orig 4,3,5,7), const-ref named cross-product temps, dropping volatile rotp (1975 bytes, worse). Orig facts: frame 0x8c (ours 0x90), wp2 persistent, arm at -0x38, cross-product return temp at -0x2c shared by both calls, n/loop count in frame slots, rate stored via fld/fstp.
// Pass 2026-11-16b (1594->1450 differing bytes, 242->240 insns, 1986->1989 of 2002): centre[2] update reads cz into a float local first (int copy-in, fld/fadd/fstp-to-member as the original's centre[1..2] shape). Tried: 2-float YZ struct temp (1451 bytes but 2013 size), delayed centre.x store via local/double/duplicate store (R1/R2: no effect), dup store on cz, double cz, cy+cz locals: all worse.
// Tried 2026-10-31: 24 variants (PassFloat removal/order, volatile posp/rotp, gravity local, radius-sum helpers, Vec3 local order/vel field copy, const-ref f, centre volatile stores); best is field-wise vel copy plus wp declared with wp2 (270->257 insns); EH states, radius-sum FPU stack and Xform temp slots still differ.
// Tried 2026-10-31 re-pass (257->246 insns): the original sums wheel radii as (r3+r2+r1)+r0 from four loaded locals (the draft summed r0..r3 in a different rounding order); also tried prologue int-copy of dt, Vec3 decl orders, torque field-wise add, volatile/pointer n counter loops (no gain). Still differs: n/loop counters and posp/rotp spilled to frame in original, EH state 3 persistent Vec3s, Xform temp slots.
// 2026-12-06 (rung 10, Sonnet, ~75 compiles): 1523 -> 1505 differing bytes at 2002. Kept: W5_Xform parameter order (matrix first; 24 orders tried, 8 give 1509), saved[] stored in the original's order 1,0,3,2 (24 orders tried). Findings: dropping both pointer locals (b->rot / b->position everywhere) reproduces the original's frame homes (n and loop count in slots, edx/esi spilled right after the savedPos copy) but costs +4 bytes and 1608 differing; posp/rotp const/volatile/plain grid: only volatile rotp keeps 2002; drag as one in-place Vec3 (copy ctor then *=k, k expression x3, helper) makes VC6 store k to a slot (1575-1628, 1983-1988 bytes); arm/arm2 as Vec3(...) temporaries inside the cross call reproduce the original's pushes-before-arm-stores order (insn ratio .729 -> .747) but cost 70-95 bytes; Vec3 typed position/savedPos, W5_Scale/W5_Dot helpers, Dot as statements, rate store forms (plain, *1.0f, double, volatile) all no gain (original's `fld rate; fstp DAT` never produced; PassFloat inlines to an int copy). v100.py twin matches except offsets: no debug logs here.
// Pass 2026-11-16 (245->242 insns, 1964->1986 of 2002): drag built as Vec3 drag(drag0.x*k, drag0.y*k, drag0.z*k) from a copy (k stays in a register as the original); tried PassFloat/volatile centre stores, arm field-wise, expression k, volatile n/i: no gain.
// 2026-12-08 (rung 3, Opus, ~100 compiles): 1505 -> 276 differing bytes at 2002 (frame and EH states now match). No pointer locals (b->rot/b->position CSEs are the compiler's), drag a function-level Vec3 scaled in place, wp2 inside the speed block, both force-at-point sites one inline W5_AddForceAt (arm declared before the force add, f passed as the operator* temporary), vel copy-constructed, savedPos/position copied through W5_Copy/W5_Set (position via its pointer, savedPos direct), delta = savedPos copy -= position, Dot rows as Vec3 refs (row 0 through the rot CSE), centre copied out and back through a Vec3. The function is at its inline budget: any extra inline site (Scale, AeroFactor, centre +=, first-component temp in AddTo) turns a torque/force add into a call. Open: rate store fld/fstp (and gravity ctor store order), Xform param stores hoisted above the radius sum (radius loads rebased on this+0x1070), drag/normalise x scaled as fld st(0); fmul x, squared-length term order x,z,y, down tail (fstp st(4) then * speed2), block-2 param store order, centre copy-in scheduled early.
// 2026-12-08b (steering cleanup + PhysicsStep pass, ~70 compiles): 276 -> 56 differing at 2002, no steering. `Vec3 wp` declared right before the first Xform block (not before vel) stops VC6 hoisting the Xform parameter stores above the radius sum (166 -> 72); both Xform blocks assign matrix, trans, point, result in that order; `Vec3 centre = b->centre` copy-init (copy-in after the position add, 276 -> 166 with the next two); the down term as `factor = (...) * sc; down = factor * speed2` (pops before * speed2); `vel.x *= (inv = 1/sqrt(..))` (fld st(0); fmul x); plain `DAT_00509418 = V->rate` (W5_PassFloat dropped: frees an inline site, fixes the torque add order). Left: rate store via fld/fstp + gravity ctor store order, LengthSq x/z order at both sites, drag x as fld st(0) (the `drag.x *= (k = ...)` form fixes it but moves EH state 4 later: 91), the second force add commuted, fchs/push order before it. No gain: LengthSq groupings, SquaredLength(), W5_Downforce helper (budget), dt/rate order, b->centre = centre (1999 bytes).
// 2026-12-08c (rung 1, Opus, ~95 compiles): 56 -> 32 differing at 2002. `float rate = V->rate;` gives the original's fld/fstp rate store (saved[] then stores in natural 0,1,2,3 order); `float weight = mass * 9.81f; gravity(0, -weight, 0)` gives the x,y,z ctor store order; `float step = V->dt;` flips the commuted adds back (gravity*0.5, torque 1, force 2 all match; without it 47). Left: LengthSq x/z order at both sites, drag.x fld st(0), edi reload placement, fchs/push before the second force. VC6 canonicalises every one-expression sum (pairs higher offset first: z,x / y,x; flat a+b+c -> z,y,x; across inline helpers too: SqSum(x,z), Dot(v,v), member, pointer forms); only a statement chain (s = x*x; s += z*z; s += y*y) gives x,z,y, but at site 1 it moves EH state 4 below the first force add (out-param: 72-85; return form makes speed2 a copy: k operands and down tail flip, 867; direct statements: 1998 bytes). Site 2 chain alone: 50 (EH 5 store after the faddp, torque 2 commutes). drag.x: k*x, x*k, double k, `*= (k = ..)` (76), k before drag: no gain. (Merge review 2026-12-08: the single-use `float rate`/`float step` copies are temp-copy steering in a non-exact function and were NOT merged; without them 51 differing (weight local and saved[] order kept). Restore them (tagged fakematch) only if the rest goes exact.)
// 2026-12-09 (rung 7, Sonnet, ~9 compiles): 51 -> 51 differing at 2002, no change kept. calls.py shows the original's body methods are split over classes (CarBody::Integrate/Damp, PhysBody::FUN_0041c540/0041c390, ColBody::Collide, RespBody::Respond; single-offset calls, no this-adjust) and the two scale products call the ScenePoint operator* (same bytes as Vec3's): neither changes codegen at the call sites. Type-level tests: torque add as W6_AddTorque (1975 bytes, 1038 differing) or Vec3 temp + W6_AddTo (2000, 1508) both exceed the inline budget; `-down * vel` (2003, 682); `vel * (0.0f - down)` and rate via (float)(double) or *1.0f: same 51; rate stored before gravity: 91.
// 2026-12-09 (rung 9, Sonnet, ~7 compiles): 51 -> 51 differing at 2002, no change kept. v100 (1.00 at 0x455a20, class changed) differs from 1.01 only by layout numbers, plus (a) the first force-at-point torque add (drag site): 1.00 `fld [cross]; fadd torque.x`, 1.01 `fld torque.x; fadd [cross]`, while the second site (downforce) is `fld [cross]; fadd torque.x` in BOTH builds (so the devs edited only the drag site; our shared helper gives the 1.01 shape at site 1 and the wrong one at site 2, same as the 1.00 shape the helper never produces for `+=`), and (b) a new `mov ecx,edi; call` (one extra method call on this before the collision call) in 1.01, which our source already has. Everything else (rate fld/fstp store, gravity ctor order, drag fld st(0), LengthSq order, fchs/push order) is byte-identical in 1.00, so those are old source shapes, not 1.01 edits. Tried: template<bool> helper with W6_AddTorque at site 2 (1948 bytes, 1012 differing: both sites became calls, budget), site 2 written out with Vec3 temp/const-ref plus field-wise torque add (2031 bytes, 1605).
// 2026-12-13 (iteration 129, rung 3b, ~48 compiles): 51 -> 51 differing at 2002, no change kept. Best steered variant (scratch/v32.cpp, 32 differing, 3 insdiff --norm hunks): `float rate = V->rate; float step = V->dt;` (this order only; step first gives 1654) stored as DAT = step / rate. Left there: edi (this) reload placed after the e load instead of before the drag int copy, drag.x `fld st(0); fmul x` (orig) vs `fld x; fmul st,st(1)`, fchs before push. Tried without gain: drag k forms (x*k, k*x, double k, k-before-drag, ds local, split k, component orders, `(k = ..)` forms 76, row-pointer ctor 1992 bytes); the down negation as `0.0f - down`/`(float)-(double)down` fixes fchs/push but commutes the site-1 torque add (41); named nd local 2005 bytes.
// 2026-12-13 (iteration 130, rung 3b, ~65 compiles): 51 -> 51 differing at 2002, no change kept. Best steered variant (scratch/best25.cpp in the ws4 workspace, 25 differing, 1 insdiff --norm hunk): iteration-129 lead (`float rate`, `float step`) plus `double k = -(..); drag.x *= (float)k;` (gives the original's fld st(0); fmul x, but commutes the site-1 torque add) plus `vel * -(down + 0.0f)` (fixes the fchs/push order AND flips the site-1 torque add back: the two commutations cancel; `0.0f - down` and `(float)-(double)down` give 28, `-1.0f * down` 710). Only left there: `mov edi,[this]` placed after the e load instead of before the drag int copy. Tried for that without gain: dragScale as float/const-ref local before or after the drag copy (34-2006 bytes), car pointer local, k before drag (2000 bytes), drag copy via const ref/ctor/body pointer spellings, (void)V->dragScale and volatile read (2011), commuted k product order (same 25). Per-site torque spelling via template<bool> with a Vec3& t local or W6_AddTorque shape in one branch: 1948-2016 bytes (budget) or 37 (the commute just moves to the other site).
// 2026-12-13 (iteration 131, rung 3b, ~55 compiles): 51 -> 34 differing at 2002 (natural change kept: `Vec3 drag; W5_Set(drag, &b->rot[4]);` instead of the copy-init, which also fixes the `mov edi,[this]` placement before the drag int copy). Best steered variant (scratch/best8_steered.cpp in ws w5): that plus the iteration-130 steering (`float rate/step` temps, `double k` + `(float)k`, `vel * -(down + 0.0f)`) = 8 differing, 0 insdiff --norm lines; the only left difference is the squared-length term order at both LengthSq sites (ours z,x,y; original x,z,y; W5_Set flips it, the copy-init form had it right but loses the edi hoist; LengthSq groupings, chain forms, W5_SetV/W5_SetR/W5_Row helpers, const float* row, drag declared earlier or later, vel via W5_Set, dragScale temps before/after drag, e*ds product temps, drag before wp, k before drag, tools/reorder.py: no gain). Lead: find what ranks vel.x above vel.z in the sums while drag is built by float assignments.
// Merge review 2026-12-13: merged the W5_Set drag copy (natural; replaces the Vec3 pointer cast): 51 -> 34 differing,
// insdiff --norm 18 -> 16 by the merger's count. The steered 8-byte variant is not merged (not exact).
// 2026-12-13 (iteration 132, rung 3b, ~130 compiles): lead's three fakematch pieces carried over (8 differing, 0 insdiff --norm lines; saved as scratch/best8_steered.cpp, not merged). LengthSq per-site sweep: 24 expression/accumulated(float,double) forms x 6 term orders at both sites, each site alone (others fixed), pointer/const float* params, W5_Dot(v,v), by-value, local-copy forms, direct vel.x*vel.x at the call site (942 bytes: inline budget) on both the W5_Set and the copy-init drag: every spelling emits the same z,y,x (W5_Set) or z,x,y (copy-init) order, source order and grouping only move between 8 and 10-12 (the x,z,y source gives 48); accumulated float sums are far worse (830+). The order is not a function of the sum's spelling. Left: x,z,y order at both sites.
// 2026-12-13 (iteration 138, rung 3b, ~420 compiles, mostly scripted sweeps): EXACT (34 -> 0 differing at 2002). On top of the 8-byte lead: site 2 (normalise) summed through named squares a = x*x, c = z*z (W5_LengthSqN), site 1 (speed2) as (float)(double)(x*x) + z*z + y*y, and six unused int locals (lever s: the torque-add operand orders cycle with the count of initialised locals, period 8; type and position do not matter, uninitialised ones and references do not count). Findings: a direct (non-reference) read of vel at site 1 gives x, z there but forwards the normalised vel.z/vel.y into the dots (1995 bytes); a pointer/reference read of a component ranks it first; chains/casts at site 1 moved EH state 4 except the flat cast form. Every exact function stays exact; UpdateWheelContact/0x45cc30 unchanged.

Comment above the file-scope W5_LengthSq helper before the exact match (moved 2026-12-13):

// Squared length (VC6 orders the terms itself; this grouping gives z, x, y, the original has x, z, y).

2027-01-01, tools/search.py on 0x45bc20 with the fourth power and the downforce vector in plain form (`expf(s * s * s * s * -3.0f)`,
`Vec3 downForce = b->Up();`, 20 bytes differ): about 90,000 forms by random rewriting alone, none exact (3 bytes left). With 15 further
spellings of the power and 7 of the vector, 13 exact forms among 6,440. All 13 square s in place (`s *= s;` or `s = s * s;`) before
`expf(s * s * -3.0f)` and declare downForce before they assign it. The code already had both.

## 0x45cc30 (exact 2026-12-22, iteration 309)

```
// Pass 2026-11-13: 251 -> 178 insns differ (1912 -> 1025 bytes, 3635 -> 3631/3623). hit[] is a plain local BYTE array (the world-slot volatile alias was wrong: it also aliased the original's dword load + test al/ah), dir.x *= (k = -kRay) keeps k in the x87 stack as the original, `float top` local before g = localY - top, q->mode store non-volatile. Rejected: rideHeight local (worse, 197-237), spring top as double expression (194), rr/normalZ/q decl moves, trans/pos store orders, v1408 non-volatile (180).
// Current candidate: 3635/3623 bytes, 1947 differing bytes outside relocations (baseline: 3581/3623, 2573 differences).
// Tried 2026-10-30 night: k1414/v1408 store order swapped, wheel-reset loop forms (ptr/dec/block counter), hoisting best/h/mn/mx/rr decls (worse), sphere decl moved after pos (262->253 insns); first-loop counter still gets its own slot (orig shares ebp-0x14 with the h pointer) and query-box store schedule still differs.
// A volatile induction pointer to &hitNormal[0].z (passing normalZ-2) aligns the final wheel loop and target frame;
// aliasing volatile hit bytes to the dead `world` argument home reproduces [ebp+index+0xc] and improves the prior
// hit-array form by three bytes. Volatile mode/pointer stores make the query setup follow the target schedule;
// the query bound stores then match the target's minX/maxX/minY/minZ/maxY/maxZ order. Evidence: ev_94c4b49df374c54afa3ccb2d12c5551b367a918fb3e2702ae31379d071864a29.
// Ordered volatile stores for v1408 and moving the step assignments before them help.
// Reversing the direction-component multiply order, with and without the vector copy, was much worse and was reverted.
// Remaining issues include transform operand/Vec3 frame slots, the x87 schedule of dir *= k, and query-box / settle-
// loop register allocation. Evidence: ev_dd5399404fe4d12b8d49a8529f09c470d3a5a926f29c4ce866384c642263bd97;
// hit-slot detail: ev_94c4b49df374c54afa3ccb2d12c5551b367a918fb3e2702ae31379d071864a29.
// Tried 2026-11-01 re-pass: 12 variants (wheel-reset loop as separate j/countdown/pointer/volatile index, 0.02f via local, v1408 volatile mix, trans[0] volatile, pos add field-wise, body->pos store order, z20a8 order); all stay at 253 insns differ or worse (still far from the permuter range; frame slots and query-box schedule dominate).
// 2026-12-05 (asm->inline-helper sweep): W7_TRANSFORM/W7_TRANSFORM_ADD/W7_CROSS as X87Xform/X87XformT/X87Cross with direct arguments, singly and together: neutral or worse (all: 1025 -> 1053 bytes, insdiff 274 -> 310). Not kept.
// 2026-12-06 (rung 10, Sonnet): 1025 -> 921 differing bytes, 3631 -> 3604 (orig 3623), insdiff 342 -> 295 lines. Final wheel loop: the volatile normalZ walking pointer is gone (it forced separate hitB/z-normal inductions and the ebp+8 slot); plain `v->hitNormal[i]` indexing lets VC6 merge hitNormal/hitA/hitB into one induction, `v->tyreRadius * 0.45f` literal gives the original's fld tyre/fmul K operand order, and an in-loop `float rh = v->rideHeight` (while `a` still reads v->rideHeight) reproduces the original's `mov eax,[rideHeight]` temp. Tried, no gain: spring-top g/min forms (f > localY-top), `dir.x *= (k = -len)` / `dir.x = k*dir.x`, v1408/k1414/z20ac chain forms, function-scope `best` (351, worse), rr as inline expression (worse). Left: original keeps the merged normal pointer based at hitNormal[i].z (esi-8/[eax-8] x store) while ours bases at x; frame slot order (best at ebp-0x50 before pos) and the top store schedule of v1408/z20ac.
// 2026-12-06 merge review: the agent's `0.45f` literal (921) was reverted to W7_kTyreScale (923): the original loads the .rdata constant at 0x4e1c18, a literal would pool elsewhere.
// 2026-12-08 (steering cleanup): v1408 cleared as a plain chain like its neighbours (the volatile stores only pinned their schedule: insdiff 159 either way) and the sphere pointer is the typed W7_Query::sphere member (+0x2c) written as v->query.sphere (the original addresses it from the car, [ebx+0x145c]; q->sphere gives [edi+0x2c] and 3 bytes less). 3604/923 -> 3604/936 differing bytes, insdiff 159 -> 159 lines.
// 2026-12-09 (rung 2, size gap, ~95 compiles): 3604 -> 3621 bytes (orig 3623), insdiff --norm 141 -> 131 lines, differing bytes 936 -> 1218 (size moved, so bytes are not comparable). Levers: pos/up/centre/top/bottom/dir retyped ScenePoint (calls to 0x419f00/0x40b0c0/0x414330 now equal the original's: ??HScenePoint/??DScenePoint/??GScenePoint); W7_Length (ColVec::Length idiom, z,y,x loaded first) for the sphere radius gives the original's fld [eax+8],[eax+4],[eax] sequence; W7_Spring::Top() accessor used twice in `if (f > localY - Top()) f = localY - Top()` recomputes the clamp in the then-branch like the original (+8 bytes; `float g`/`top` locals CSE it); `Vec3 qp(w->localX, w->localY, w->localZ)` (+12 bytes); `rh` declared after `a` and `rr = tyreRadius; rr *= K` (insdiff 143 -> 131). Tried, no gain: min as ternary/negated/!(<=) forms, double top/g, hitNormal store orders, dir.x = k*dir.x / *= (k = -len) in the settle loop, rr operand orders, wp/a/w declaration orders. Left: original bases the wheel/normal induction pointers at .z (edi=&localZ, esi=&hitNormal[i].z) while ours bases at localY / hitNormal.x (all [edi-4]/[esi-8] vs [edi]/[esi] hunks), qp copy order, top zero-store schedule.
// Merge review 2026-12-09: merged without the one-use W7_Spring::Top() accessor and the one-use W7_Length helper (steering; W7_Length alone changes nothing) and with `rr = tyreRadius; rr *= W7_kTyreScale` (the workspace file had a `/ 2.2222222f` probe). Kept: ScenePoint retype (original call targets), field-wise qp, rh order: 3613 bytes, insdiff 141 -> 137. Lead: the Top() recompute is +8 bytes toward the size if the function ever goes exact.
// 2026-12-09 (iteration 122, rung 3b, ~65 compiles): no kept change (3613 bytes, insdiff 137, 1152 differing, as before). Size lever FOUND, not kept: the spring clamp as `float top = v->spring[i].top; if (f > w->localY - top) { top = v->spring[i].top; f = w->localY - top; }` (a second read of the member, or a separate `float top2` local, in the then-branch) reproduces the original's `fld top; fld localY; fsub st,st(1); fld f; fcompp` compare and the then-branch reload exactly and moves the size to 3623 = original (+10), but insdiff rises 137 -> 146 because the sphere-radius sqrt hunk (x*x+y*y+z*z tree, fld st(2)/fmulp st(3) vs fxch) then changes shape for no visible reason (any variant that reloads `top` triggers it; unused locals/declaration scope of the local do not). Lead: find what keeps that sqrt tree in the original's shape while the clamp reloads (steering, would need // fakematch: and exactness). Tried, no gain: a volatile W7_Spring::top (file-local twin; single read through a local changes nothing, double read = 3617/151), the clamp as ternary/negated/double top/g/g-first forms (3613-3621, 149-159), z1354 loop forms (down-count, own j scope, before/after z1374), moving z20a8/z20b8 after the loop, swapping v1408 and k1414 (the scheduler emits the same bytes for any source order of those stores; the original keeps v1408 before k1414 and the loop setup after z20ac), qp built field-wise with y = localY + rr (size -12, no gain), a/rr declaration order and function-scope declarations.
// 2026-12-13 (iteration 136, rung 3b, ~25 compiles): no kept change (3613, insdiff 137, 1152 differing). Spring clamp as the NATURAL form `if (f > w->localY - sp.Top()) f = w->localY - sp.Top();` with a file-local W7_Spring::Top() member accessor (lever q, header change would be Spring::Top()) reaches 3623 = original size but insdiff 146 (2082 differing bytes): the same sqrt-tree change as iteration 122. Not fixed by: SquaredLength replaced by a helper summing in any of 4 orders (all identical: sums are canonicalised), a ScenePoint difference local with accumulated/double sums (149), `double dd` (146), `r += margin` / `margin + sqrt` forms (146), top/bottom declaration swap (146). W7_Wheel::LocalY() accessor at all three localY reads (152) or only the g/lower read (137, no change); W7_Spring::Rest() accessor for `a` (146). Lead: the sqrt hunk flips with any reload of `top` in the clamp, so it is a function-wide x87 allocation effect, not local to the sphere code.
// 2026-12-14 (iteration 145, rung 3b, ~85 compiles): 3613 -> 3614 bytes (orig 3623), insdiff --norm 137 -> 88 lines, 1152 -> 838 differing bytes. Kept (natural types): W7_Wheel pos/local as ScenePoint members (`ScenePoint qp(w->local)`, `ScenePoint u(w->pos)`) rebase the wheel IV at local.z like the original (edi=&localZ) and make u re-read pos.y after the `pos.y = f` store; hitNormal[4] and W7_Wheel::normal as ScenePoint with `w->normal = v->hitNormal[i]` rebase the normal IV at .z ([esi-8]/[eax-8]); `u.y -= v->rideHeight - rr` (orig fld [rideHeight], not rh); `len` declared before qp (after wp: EH order wp, qp). The spring-top reload clamp now costs only the sqrt hunk: on top of this it is 3625 bytes (+2: one fxch in the sqrt tree), insdiff 93; the sqrt tree flips with unrelated loop edits (wheel retype alone flips it bad, the hitNormal retype flips it back; not local counts, names, statement splits or sqrt spellings). Left: sqrt tree vs reload, top store schedule (v1408/z20ac after the z1354 rep stos setup), query-box store order, `dir *= k` fmul/push interleave in loops 1-3, qp int loads before `fstp a`. Lead: UpdateWheelContact has the same .z IV symptom; its hitNormal is float[4][3] (W6 view): a ScenePoint retype may help there too.
// 2026-12-14 (iteration 152, rung 3b, ~32 compiles): 3614 bytes (orig 3623), insdiff --norm 88 -> 84 lines, 838 -> 824 differing bytes. Kept (natural): `q->Erase(q->first, q->last)` (reads the range through q like the original; moves the `lea edi`/push order), query bounds stored in struct order minX,minY,minZ,maxX,maxY,maxZ (the original's 0x14..0x28 order). No gain: `k = -kRay; dir.x *= k` split (90), `double k` (211), dir built component-wise from up*k (131), mode/sphere store swap, mx before mn (102), mn/mx declaration swap, z20ac after the z1354 loop or after z20b8, asm-macro operand declaration permutations (6, worse or equal), hitNormal store permutations (84-89; y,z,x gives 777 bytes but 89 lines), spring-top reload clamp variants (3625/89 with `top = v->spring[i].top` in the then-branch; 3616-3621/93-99 with direct re-read), initialised dummy locals as symbol-count reactor (no effect or worse). Left: sqrt tree vs reload clamp, mode-store position after Erase, `dir *= k` fmul/push interleave, settle-loop `fld st(0); fmul [dir.x]` operand order.
// 2026-12-15 (iteration 215): the preamble (maxStrength .. wheel Reset) writes Car members through W7_Zero (a __forceinline Vec3 clear): 824 -> 773 differing bytes, 3614 bytes as before; the middle part uses Car's spring, skid, frontStatic / rearStatic, tireWidth / tireRadius, hitPoint / hitDepth, tyreSurface members. W7_Car shrank to wheel / body / query / stage / hitNormal (ScenePoint wheel and body fields, CarTrace as the query class, Stage tables, Vec3 hitNormal).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf 749 -> 754; not kept.
// 2026-12-17 (iteration 259, ~30 compiles): 749 -> 745 differing (3614 bytes), raw insdiff -/+ lines 86 -> 76: the asm operand homes declared in the original's store order (loop 1: point, matrix, result -> matrix home [ebp-0x3c] stored before result [ebp-0x40]; final loop's TRANSFORM_ADD: point before result -> lea order &u/&wp as the original). SIZE LEVER (header, not kept): the spring clamp is a member-accessor read twice, `if (f > w->local.y - spring[i].MinLength()) f = w->local.y - spring[i].MinLength();` with `float MinLength() const { return suspMin; }` on EmptyBlock<0x34> (include/unk_45e480.h, prototyped in a scratch copy): 3623 bytes = original, 143 differing, raw 54, --norm 50, and the sqrt tree no longer flips (the iteration-122/136/152 obstacle is gone after the iteration-215 Car-member rewrite); the file-local W6_Rd(&spring[i].suspMin) read (the accessor UpdateWheelContact uses for the same field and clamp) gives the same 143 but is a steering read here. Left at 143 (all scheduling): trans[1]/trans[2] zero stores one slot off around the pos.x fstp (pos/trans orders and chains: same), the query limit store after Erase (sinks; same as 0x4581f0), `dir *= k` push/fmul interleave in loops 1-2, b's home store after the fwd.y fsub, qp copy-ctor int loads, settle-loop `fld st(0); fmul dir.x` (k * dir.x / `(k = -len)`: same or worse). No gain: `body->pos = pos`, trans before pos, b declared after the fwd.z line or before W7_CROSS (3607 / 1662), plain re-read / ternary / swapped-compare clamp forms (CSE'd: 3612-3614).
// 2026-12-17 (iteration 260, ~12 compiles): 745 -> 143 differing at the original size (3614 -> 3623 bytes), raw insdiff -/+ lines 76 -> 54: the spring clamp reads the minimum length through the inline accessor CarSpring::MinLength() (EmptyBlock<0x34>, include/unk_45e480.h) twice, `if (f > w->local.y - spring[i].MinLength()) f = w->local.y - spring[i].MinLength();` (the original's two `fld top; fld ly; fsub st,st(1)` reads). No gain on top: sphere store before limit (143, same bytes), limit after the mn/mx copies (151) or sphere after them (162), qp copy before len (159, also with len declared first), `dir.x = k * dir.x` in the settle loop (143, VC6 commutes it), `(k = -len)` inline there (167), b declared before a or after `*a = 0` (143), `body->right.x = 1.0f` for `*b` (3607), `vec1430.limit` (3626) or `q->sphere` (3620) for the query stores. Left (scheduling only): trans[1]/[2] zero stores around the pos.x fstp, the limit store sunk below the mn/mx copies, `dir *= k` push/fmul interleave in loops 1-2, b's home store, qp int loads, settle-loop `fld st(0); fmul dir.x`.
// 2026-12-17 (iteration 261, ~14 compiles + 4 VC6 toy probes, no change kept; 3623 / 143, raw insdiff 54): settle-loop `W4_Scale(dir, k)` / `W4_Scale(dir, -len)`
// (143, same), loops 1-2 `W4_Scale(dir, -W7_kRay)` (3621 / 2014: k no longer stored), `float k = -len` before the dir copy (3621 / 926), `dir.x *=
// -len` per component (258), `q->limit = 0x11` before Erase (208: the limit store moves above the call, the mn0-before-sphere order stays),
// `TriCollector& q = vec1430` (143, identical), q through `((Car*)v)->vec1430` (143), the world copy as a SceneTransform assignment (143, identical).
// Toy probes (VC6 /O2 /G6, the post-Erase block with q = &member, sphere through this, mn/mx locals): every spelling (sphere via this, via q, via a
// cast view of this, type-punned; five store orders) schedules the immediate `limit` store last, as ours; it is not an alias barrier (stores through q
// and this reorder freely). The original's early limit store (before the sphere store) has another cause, not found.
// 2026-12-18 (iteration 266, 1 compile): 3623 / 143 unchanged. Probe from UpdateWheelContact's shape (its local.x / local.z int copies before
// the t sum, local.y after it, which compiles to the original's order there): `ScenePoint qp; qp.x = w->local.x; qp.z = w->local.z; float len
// = a + W7_kOne; qp.y = w->local.y + rr;` builds 3629 / 1111 (the default-constructed qp moves the EH states); the copy constructor stays.
// Not repeated: the qp copy before len (159, iteration 260/261). The hit block here already has the shape UpdateWheelContact took in this
// iteration (`int s` before the normal copy, `pr` for the pair) and matches.
// 2026-12-19 (iteration 273, ~12 compiles incl. scratch-copy probes): 3623 / 143 unchanged, no kept change. The query tail's limit store sinks
// below the box copies; Stage::UpdateAnimal 0x417540 (same `Erase; mode = ..; sphere = ..; box` order) keeps its mode store early in our build,
// as both originals do. Probes, the store still sinks: TriVector::Erase returning void (scratch header copy), Collect called on this, the box /
// limit stores through a POD view of the query (float arrays or x/y/z members), an UpdateAnimal-shaped Erase(first, last) through a POD view (194).
// Trans zero stores: `body->trans` as a Vec3 cleared with W7_Zero (144), reversed zero-store order (144: the pos.x fstp follows the first zero
// store in source order; the original has it after two). `this->body->Reset()` for the phantom W7_Body::ClearForces: 3598 / 2486 (the body
// register is reloaded). x87check --sym: 0 differing events.
// 2026-12-22 (iteration 307, ~45 variants): 3623 / 143 unchanged. Scheduler trace: the sphere store (through this) has priority 24576 from alias
// edges to two later box loads, the limit store (through q) 16384 with the call as its only successor. No gain: an inline helper taking q (box by
// const Vec3& / const float*: identical or longer), q declared elsewhere, mn / mx as floats, float[3] or constructed Vec3 (all worse).
// 2026-12-22 (iteration 307, not kept, still 143): the missing alias edge of the `limit = 0x11` store appears when the sphere is set through a pointer, as in
// ViewManager::UpdatePose (exact): 101 differing bytes with a method TriCollector::SetSphere and both corners through one CopyCorner helper. The member in
// include/unk_418570.h costs LoadConfig 0x411600 6 bytes and UpdatePose 2; a one-site helper is steering; CopyCorner alone gives 159.
// 2026-12-22 (iteration 308): 143 -> 124 differing (3623): the sphere and the box through TriCollector::SetSphere / SetBox (include/unk_418570.h), as
// in UpdatePose (exact) and CollectNearbyGeometry; LoadConfig is settled again. Left: the trans / pos zero stores, `dir *= k` in loops 1-2, the push of
// the query before the Collect call, b's home store, qp's loads, dir.x in the settle loop. A SetBox written as two Vec3 assignments gives 101 here but
// 911 bytes in CollectNearbyGeometry (original 923), so it is not the original's. Previous lines: commit a913c86d.
```

## Car::UpdateWheelContact 0x45c700 (exact since 2026-12-23, iteration 328)

Moved unchanged from the comment above the function.

```
// 2026-12-17 (iteration 260): the four W6_Rd(&r[-3]) suspMin reads as spring[i].MinLength() (the new CarSpring accessor): 1158 bytes / 919 differing (the i * 0x34 index replaces the r walk's [r-0xc]); not kept, W6_Rd stays (1138 / 235).
// 2026-12-17 (iteration 261, ~4 compiles, no change kept; 1138 / 235): the pair copy through a pointer (`const W6_Pair* pr = &st->pair[...];
// ... = *pr;`, one-use, not kept) gives the original's `lea eax,[eax+ecx*8+0x38c]; mov eax,[eax+4]` (1141 B, 239 differing): +3 of the 6-byte gap;
// the rest is the wheelSurface walk pointer reloaded from its slot ([ebp-0x18]) in the surface block. Slots: the original puts pNew in t's slot
// (-0x24) and vNew at -0x20, ours the reverse (4:4 count tie); `dt * vNew`, `pNew > t2`, `pNew = vNew * dt; pNew += prev`: no slot change.
// 2026-12-22 (iteration 306, traced): the loop pass already steps the surface pointer before the normal one. The swap comes from colouring: the normal
// pointer's latch web takes eax (original ecx, as the surface's), so the scheduler may run its chain first.
```

## 0x45c400 ApplySuspensionForces: W6_Roll (resolved in iteration 358)

Moved from src/car_physics.cpp on 2026-12-25 (iteration 358); the lengths are read through the accessor SpringLength now.

```cpp
// Anti-roll term of an axle: (length a - length b) * rate.
// fakematch: the u/t copies give the original's fld a; fld b; fxch; fsub pair; the multiply inside the helper
// fixes the preheader interleave (ApplySuspensionForces).
static inline float W6_Roll(float a, float b, const float& rate) { float u = a; float t = b; return (u - t) * rate; }
```

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
inline float W6_Rd(const float* p) { return *p; }
```

Moved from the source on 2026-12-25 (iteration 361); W4_Set removed, plain assignments (same bytes)

```cpp
static inline void W4_Set(Vec3& d, const Vec3& s)
{
    d = s;
}
```

Moved from the source on 2026-12-25 (iteration 361); W4_CopyBits removed, a plain assignment (same bytes)

```cpp
static inline void W4_CopyBits(Vec3& d, const Vec3& s)
{
    d = s;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    W4_CopyBits(frameStartVelocity, b->vel);
// ----
    W4_Set(frameAcceleration, body->vel);
// ----
    W4_Set(stepAcceleration, body->vel);
// ----
    d.x *= k;
    d.y *= k;
    d.z *= k;
// ----
        world.x += body->position.x;
        world.y += body->position.y;
        world.z += body->position.z;
// ----
            wp.x += body->position.x;
            wp.y += body->position.y;
            wp.z += body->position.z;
// ----
        wp.x += body->position.x;
        wp.y += body->position.y;
        wp.z += body->position.z;
// ----
    float rr = tireWidth;
    rr *= W7_kTyreScale;
// ----
        wp.x += this->body->position.x;
        wp.y += this->body->position.y;
        wp.z += this->body->position.z;
// ----
        float base = W6_Depth(this->body);
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void W4_Zero(Vec3& p)
static __forceinline void W4_Set(Vec3& d, const Vec3& s)
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
static __forceinline void W4_CopyBits(Vec3& d, const Vec3& s)
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
static __forceinline float W6_Depth(const CarBody* b)
static __forceinline void W7_Zero(Vec3& v)
```

Moved from the source on 2026-12-25 (iteration 361); the members were read through a local copy of `this`:

```cpp
    Car* v = this;
    if (!v->analog) {
        float a = (float)fabs(v->steerAnalog);
        if (a > v->steerPeak) {
            v->steerPeak = a;
        if ((float)fabs(v->steerDigital) < 0.1f) {
            v->steerPeak = 0;
            v->steerAnalog = (float)pow(1.0f - v->tireCenteringSpeed, dt) * v->steerAnalog;
            float rate = (1.0f - v->steerPeak) * v->steeringSpeeds[0] + v->steeringSpeeds[1] * v->steerPeak;
            if (v->steerDigital < 0.0f) {
            float s = rate * dt + v->steerAnalog;
            v->steerAnalog = s;
                v->steerAnalog = 1.0f;
                v->steerAnalog = -1.0f;
    float sp1 = v->spring[1].length;
    float tb = v->frontCamberAngle;
    float s0 = v->spring[0].length; float tb0 = v->frontCamberAngle;
    dt = v->frontStatic[v->setup[2]];
    if (s0 < dt) x = (dt - s0) * v->frontInvStatic[v->setup[2]] * v->frontCamberTravelUp + tb0;
    else x = (s0 - dt) * v->frontInvTravel[v->setup[2]] * v->frontCamberTravelDown + tb0;
    if (sp1 < dt) tb = (dt - sp1) * v->frontInvStatic[v->setup[2]] * v->frontCamberTravelUp + tb;
    else tb = (sp1 - dt) * v->frontInvTravel[v->setup[2]] * v->frontCamberTravelDown + tb;
    float steer = v->steerAnalog;
    float l0 = (1.0f - v->wheel[0].steerDamage * 0.5f) * steer - v->wheel[0].steerDamage * 0.25f;
    float l1 = (1.0f - v->wheel[1].steerDamage * 0.5f) * steer + v->wheel[1].steerDamage * 0.25f;
        a0 = l0 * v->lockOut;
        a1 = l1 * v->lockIn;
        a0 = l0 * v->lockIn;
        a1 = l1 * v->lockOut;
    Wheel* w = &v->wheel[0];
    w = &v->wheel[1];
    if (v->solidRearAxle) {
        float* row2a = &v->wheel[2].local.m[0];
        float* row3a = &v->wheel[3].local.m[0];
        float ang = atanf((v->wheel[2].position.y - v->wheel[3].position.y) /
                                (v->wheel[2].position.x - v->wheel[3].position.x));
        float p = ang - v->rearCamberAngle;
        v->wheel[2].local.m[1] = sinf(p);
        float q = ang + v->rearCamberAngle;
        v->wheel[3].local.m[1] = sinf(q);
        v->wheel[2].local.up = CrossProduct(v->wheel[2].local.Row(2), v->wheel[2].local.Row(0));
        v->wheel[3].local.up = CrossProduct(v->wheel[3].local.Row(2), v->wheel[3].local.Row(0));
        sp1 = v->spring[2].length;
        tb = v->rearCamberAngle;
        float s3 = v->spring[3].length; float cb0 = v->rearCamberAngle;
        dt = v->rearStatic[v->setup[2]];
        if (s3 < dt) x2 = (dt - s3) * v->rearInvStatic[v->setup[2]] * v->rearCamberTravelUp + cb0;
        else x2 = (s3 - dt) * v->rearInvTravel[v->setup[2]] * v->rearCamberTravelDown + cb0;
        if (sp1 < dt) tb = (dt - sp1) * v->rearInvStatic[v->setup[2]] * v->rearCamberTravelUp + tb;
        else tb = (sp1 - dt) * v->rearInvTravel[v->setup[2]] * v->rearCamberTravelDown + tb;
        Wheel* w3 = &v->wheel[3];
        Wheel* w2 = &v->wheel[2];
    Car* c = this;
    CarBody* body = c->body;
    float front = (SpringLength(c->spring[1]) - SpringLength(c->spring[0])) * c->frontRollBar[c->setup[2]];
    float rear = (SpringLength(c->spring[2]) - SpringLength(c->spring[3])) * c->rearRollBar[c->setup[2]];
    Wheel* w = &c->wheel[0];
        CarSpring* s = &c->spring[i];
        float* last = &c->lastLoad[i]; // at the loop top: the latch then steps arb's IV before this one
    Car* c = this;
    float b = c->brake * c->brakeTorque * 0.5f;
    float f = b * c->brakeFrontShare;
    c->wheel[0].brakingTorque = (1.0f - c->wheel[0].brakeDamage * 0.7f) * f;
    c->wheel[1].brakingTorque = (1.0f - c->wheel[1].brakeDamage * 0.7f) * f;
    float r = (1.0f - c->brakeFrontShare) * b;
    float h = c->handbrake * c->handBrakeTorque * 0.5f;
    c->wheel[2].brakingTorque = (1.0f - c->wheel[2].brakeDamage * 0.7f) * r + h;
    c->wheel[3].brakingTorque = (1.0f - c->wheel[3].brakeDamage * 0.7f) * r + h;
    Car* v = this;
    v->brake = v->skipInput ? 1.0f : a;
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
        float* row2a = &this->wheel[2].local.m[0];
        float* row3a = &this->wheel[3].local.m[0];
// ----
    Vec3* position = &body->position;
    ResetPoint* cp = stage->NearestResetPoint((Vec3*)position, 0);
// ----
            d -= *position;
```

## 2026-12-28 (iteration 364): spellings replaced

`Car::PhysicsStep` 0x45bc20: all tricks taken out together (copy / set / length / dot helpers, references `centre` and `force`, quaternion temporaries, a double
exponent, a product with the inverse, `+ 0.0f`, a copy of the rate). The plain body needs: `expf` of math.h, `vel *= 1.0f / vel.Length()`, `downForce = b->Up()`,
Vec3 operators, and one helper AddForceAt for both aerodynamic forces (written per component for the first two sums: `+=` and `-=` there exceed the inline budget).
Left with a tag: GroundClearance (1988 bytes without) and SetPhysicsStep (28 bytes differ without).

`Car::UpdateWheelContact` 0x45c700 and `Car::PlaceAt` 0x45cc30: W6_PassFloat and W7_PassFloat stood for an accessor of the stage. Stage::Roughness(surface) gives the
copy through the FPU in both and in Car::SetState 0x4658a0 (there it was a block with a local). The contact depth is read through Depth() in both functions.
Still tagged in UpdateWheelContact: the four references (each needed: 16, 558, 865, 16 bytes; as references to the whole vectors 467, 921) and range / params
(a Vec2 assignment 96, two floats 13 bytes).

2026-12-28 (iteration 365): `Car::PhysicsStep`: the ground clearance is read through a member, Wheel::GroundClearance (was a free helper).

## 2026-12-28 (audit of the replaced tags)

0x45cc30: the operand locals (trans, matrix, point, result) of two transforms are gone; exact. In 0x45c700 match.py is exact without them too, but ehcheck is not (the slot of the unused v): tagged. Those of 0x45c400 are needed (753 bytes instead of 756) and tagged, as are AddForceAt, dragForce, downForce and `s *= s` of 0x45bc20.

## Notes moved from the source (2027-01-01)

### g_inverseGravity 0x508f5c

```text
0x4e1c28 is a constant of this file (the literal 0.001f is at 0x4e1398).
1 / g; nothing reads it (dead global). The compiler makes two functions of the dynamic initialiser: the init-table
entry (a jmp, 0x45ad10) and its body (0x45ad20).
```

### Depth 0x45ad40

```text
The contact depth of the body. UpdateWheelContact and PlaceAt load it before the rest of the sum, as an accessor's value is.
```

### CarSpring::Length 0x45c400

```text
The anti-roll terms read the lengths through CarSpring::Length(), as CarInput::Update does: an accessor's value is
a web of its own, so both lengths are loaded before the subtraction.
```

### Car::UpdateSteering 0x45ad40

```text
---- functions in address order ----
Steering and wheel angles for a step of dt seconds. With digital input steerAnalog moves toward the pressed side at a rate between
steeringSpeeds[0] and [1] (by steerPeak, the largest deflection since the last release) and decays when released. Then the
rotation of each wheel is built from its steering angle and its camber, which follows the spring travel. A damaged front wheel
(steerDamage) steers less and is turned by up to a quarter of the lock.
Use math.h's inline float wrappers cosf/sinf/atanf, not (float)cos(...): they delay the int copy past the fsin. The
front wheels share ONE set of function-scope scratch floats; the rear block reuses the front sp1/tb variables.
History: analysis/history/car_physics.md
```

### AddForceAt 0x45bc20

```text
The force f applied at the world point p: added to the body force, and (f x (p - centre)) to the torque. Written per
component: with `+=` and `-=` for the first two PhysicsStep exceeds its inline budget.
fakematch: 2026-12-28: ours, and used by PhysicsStep only; with CarBody::AddForceAt, the same in the plain form, that is 1925 bytes long instead of 2002.
```

### W7_ScaleNegated 0x45cc30

```text
Turns an up axis into the downward probe ray of the given length (the three sphere casts of PlaceAt).
One helper for the three casts; PlaceAt's comment has the trace. UpdateWheelContact's probe ray uses it too.
```

### Car::UpdateWheelContact 0x45c700

```text
Wheel contact of the four wheels: spring travel and force, the surface under each wheel, its friction and tyre parameters.
Exact. (1) Base registers: the loop pass merges the field addresses of one object into the one with the most uses;
an address reached through a reference or a sub-object is made one round later and visited first. `rate` as a
reference makes spring.vel the base (+0x28), the copy constructor of `local` makes wheel.suspensionTop.z the base (+0x12c);
suspensionTop.y must keep fewer uses than z collects, so t2 and spring.length read it directly. (2) Scheduler: accesses through
references with equal offsets inside their object get alias edges. top / active hold the store of active below the
load of suspensionTop.y; rate / height / active hold the stores of spring.length and vel above position.y and the load of active.
(3) `add ecx,0x5a` has priority 27; the store of normal.y had 25 and needs two more edges: the 8-byte copy into
`params` through a reference overlaps it twice.
History: analysis/history/car_physics.md
```

### Car::UpdateWheelContact 0x45c700

```text
Failure first, `int tyre` before the normal copy and the range through a pointer: the shape of the exact
sibling Car::SetState (0x4658a0).
```

## 2027-01-01: ApplySuspensionForces 0x45c400, UpdateWheelContact 0x45c700

0x45c400: the operand locals of the transform are gone. They were needed only because of the element pointers `w`, `s` and `last`; with the arrays indexed at
each use the transform and CarBody::AddForceAt are ordinary calls. The replaced lines:

```
    Wheel* w = &this->wheel[0];
    for (int i = 0; i < 4; i++, w++) {
        CarSpring* s = &this->spring[i];
        float* last = &this->lastLoad[i]; //
        if (w->active) {
            float f = s->rest - s->length;
            f *= s->springConst;
            if (*(unsigned int*)&s->vel & 0x80000000) {
                f += s->rebound * s->vel;
            } else {
                f += s->bump * s->vel;
            }
            int comp = *(int*)&s->length;
            int limit = s->limitBits;
            if (comp < limit) {
                f += (s->limit - s->length) * s->bumperConst;
            }
            f += arb[i];
            if (*(unsigned int*)&f & 0x80000000) {
                f = 0.0f;
            }
            Vec3 dead;
            X87Rotate(&dead.x, &w->local.Row(1).x, body->local.m);
            Vec3 force = body->local.Row(1) * f;
            Vec3 world;
            // fakematch: 2026-12-28: the four locals; X87XformT(&world.x, &s->anchor.x, body->local.m,
            // &body->position.x) gives 753 bytes instead of 756.
            {
                const float* trans = &body->position.x;
                const float* matrix = body->local.m;
                const float* point = &s->anchor.x;
                float* result = (float*)&world;
                X87XformT(result, point, matrix, trans);
            }
            {
                Vec3 arm; //
                body->force += force;
                arm = world;
                arm -= body->centre;
                body->torque += CrossProduct(force, arm);
            }
            float lf = (*(unsigned int*)&f & 0x80000000) ? 0.0f : f;
            *last = lf;
            w->load = lf;
        } else {
            *last = 0.0f;
            w->load = 0.0f;
        }
    }
```

0x45c700: of the four references (suspensionTop.y, vel, position.y, active) two are left, `rate` and `height`; suspensionTop.y is read through Vec3::Y(), and
`surface` is assigned with a cast to its own type instead of `*(void**)&w->surface`. The three operand locals of the transform are gone. The unused vector was
named `v`; with these changes its slot is right only under a name of another hash bucket (`offset`, `n`, `point`, `normal` ...), which the unwind code alone shows.
Each is needed: without `rate` 558 bytes differ, without `height` 472, with the plain suspensionTop.y 16;
`range`/`params` as CopyVector, a Vec2 assignment or two floats: 13 bytes at best. About 7,800 forms in all.
The replaced lines:

```
        // fakematch: 2026-12-23: four fields are read and written through references (vec124.y partly direct); see the
        // history.
        const float& top = w->suspensionTop.y;
        float& rate = sp->vel;
        float& height = w->position.y;
        int& active = w->active;
        // fakematch: 2026-12-28: the three locals; with the operands in the call the code is the same, but the unused v
        // lies 4 bytes higher in the frame (seen in the unwind code only, tools/ehcheck.py).
        const float* matrix = body->local.m;
        const float* point = (const float*)&local;
        float* result = (float*)&world;
        X87Xform(result, point, matrix);
```

## 2027-01-01: CopyVector for a Vec3 (one tag gone)

Car::UpdateWheelContact 0x45c700: `CopyVector(w->params, stage->forceRange[wheelSurface[i]]);` replaces the two named pointers `range` and `params` with a memcpy
of 8 bytes, and the one-use `Stage* st`. Car::PlaceAt 0x45cc30 uses the same helper in place of `const Vec2* pr` with two stores; Car::SetState 0x4658a0
(src/car_state.cpp, unchanged) is exact with it too. `rate` and `height` stay: without them 558 bytes differ, with the spring indexed at each use 8 to 13;
with `suspensionTop.y` for Y() 16 bytes differ (352 forms).

Car::PhysicsStep 0x45bc20: CarBody::AddForceAt written per component serves PhysicsStep only; the other users (ApplySuspensionForces, UpdateForces, Respond)
then differ in 9, 13 and 1743 bytes. All other mixes of the two forms leave PhysicsStep 46 or more bytes short or its callers different, or both. So the original had two texts.

## 2027-01-01

0x45bc20: `frameAcceleration /= dtSec;` for `frameAcceleration *= 1.0f / dtSec;`; both are exact.

## 0x45bc20 `Car::PhysicsStep`: compared with the 1.00 build

2027-01-02: The 1.00 source is ours without the CollectNearbyGeometry() call after IntegrateRotation(). Our text leaves 2 lines, the operand order of the first torque sum in AddForceAt; 16 header positions do not change them, so the wording of that helper is not settled. Each plain form of the six tags is wrong in both builds.

## 0x45c700 `Car::UpdateWheelContact`: compared with the 1.00 build

2027-01-02: The 1.00 source is ours with the velocity as `vNew = V - (dt * invTireMass) * s`; same code. The plain rate, height and Y() forms are 13, 6 and 4 lines off.
## 2027-01-02: PhysicsStep 0x45bc20

The drag without `dragForce` (`factor *= speed2;`): 12 bytes, a store two instructions early; 0 to 16 more own locals give 12 to 39. 882 + 990 forms of the whole function, none exact.

## 0x45bc20 `Car::PhysicsStep`: three plain lines

2027-01-02: Exact in 1.01 only together: `b->centre = centre;` (was three component stores), `vel.Normalize();` (was `vel *= 1.0f / vel.Length();`) and
`float s2 = s * s; float e = expf(s2 * s2 * -3.0f);`, which replaces the tagged

```cpp
s *= s;
float e = expf(s * s * -3.0f);
```

With `Vec3 vel(b->GetVelocity());` 1.00 keeps its 2 lines (9 bytes, with the 1.00 offsets of Car, see car_damage.md); with `Vec3 vel(b->vel);` it is 18 lines
off. Those 2 lines flip with the number of named locals anywhere in the function, and no form was exact in both builds, so the builds probably differ by one
named value and not in AddForceAt. Of 1,040 wordings of AddForceAt, free or as a member of CarBody, only the present text is exact; `+=` on whole
vectors is 156 lines off or more, with an unlimited inline budget too.
- downForce as an initializer: 3,000 combinations, best 2 lines (17 bytes).
- No dragForce: 3,000 combinations and 1,904 forms of the drag block, best 4 lines (12 bytes).
- `float rate = this->invDt; g_physicsStep = this->dt; g_physicsRate = rate;` instead of SetPhysicsStep is exact in some combinations; it only trades the
  function for a local that is used once.

## 0x45c700 `Car::UpdateWheelContact`: plain members, exact in both builds

2027-01-02: The references `rate` and `height` and the Vec3::Y() calls are gone. From the damping on, the spring and the wheel are indexed (`spring[i]`,
`wheel[i]`), as in ApplySuspensionForces, whose damping and bump-stop lines are the same; before that and for the final `w->position.y = t2` the pointers
stay. With the 1.00 offsets of Car the old text was 8 lines off in 1.00, at the end of the loop; the new one is exact there too.
The replaced lines:

```cpp
float& rate = sp->vel;
float& height = w->position.y;
...
float V = rate;
s += (((*(unsigned int*)&rate) & 0x80000000) ? sp->rebound : sp->bump) * rate;
int limitBits = *(int*)&sp->limit;
...
sp->length = w->suspensionTop.Y() - t2;
rate = vel;
height = t2;
```

The mix is needed: with pointers everywhere or indices everywhere the function differs. Of about 2,000 regular mixes (one stretch of the loop, one kind of
member) 95 are exact, all with `spring[i].vel = vel` and `wheel[i].active = 0` in the first branch, and all of those fit both builds. The store
to position.y has to go through `w`.
Without the two references the unused vector moved by 4 bytes in the unwind table; the local `x` is named `drop` now, which puts `offset` back at
ebp-0x58.

## 2027-01-02: PhysicsStep 0x45bc20, third pass
1,677 forms of the power, the downforce, the drag and AddForceAt. `Vec3 wp, downForce;` in one declaration is exact as well, whatever the order of the factors;
every exact form assigns downForce after its declaration and keeps dragForce.

## 2027-01-02: PhysicsStep 0x45bc20 with SceneTransform::operator=

The two matrix copies are inline sites now and 6 bytes differed (the operands of one sum, `b->force += gravity * 0.5f`). Exact with `b->SetTimeStep(dt);` (was `b->dt = dt;`) and
`centre += delta;` (was three component sums). The setter is tagged in include/car_body.h: of 6,000 forms with `b->dt = dt` none is exact, and StageSign::Step, its other user, is exact without it.
In 1.00 (our text without CollectNearbyGeometry) 6 lines are left, before it was 2. With `downForce = b->local.Row(1);` instead of Up() 1.00 is exact and 1.01 leaves 2 lines or more: of 11,000
forms 146 are exact in 1.01 and 78 in 1.00, none in both. So the wording of this function is not settled. The four other tags stay (28, 1919 bytes long, 29 and 133 bytes).
