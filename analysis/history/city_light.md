# Attempt history: src/city_light.cpp (formerly src/unk_46eec0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x46eec0 `CityLight::CityLight(LightSource* source, TextureLoader* loader, Sprite* glowSprite, Sprite* flareSp`

Was: NONMATCHING, 1044/1044 bytes with 30 differing (history below).
The original copies the child matrix with 16 strictly sequential ecx load/store pairs and keeps three
overwritten translation stores. Volatile destination stores preserve those three, and scalar translation
copies avoid three indirect stores; current candidate is 975/1044 bytes with 630 differing bytes. The
corner helper still uses a different register schedule.
Tried 2026-10-31: CopyV int copy for corner stores plus this->corner[k] for corners 1-3 (c only for corner 0) took 101->~19 insns; kind/flags barriers and load permutations done; still differs in EH state store placement (early vs just before Concat), flags/position14 register choice, and x87 operand order of the first corner add.
Tried 2026-10-31 re-pass: local ViewMat-derived TmpLV with inline copy ctor (EH state 2 now lands before Concat as in the original) and tmp.m[14] stored after it took 19->14 insns; sweeps of flags/position14 load order, glow/flare/matrix store order, volatile tmp stores, and AddRC/AddCR x87 operand helpers did not move the remaining diffs (add esi,0x20 slot, edx/eax roles for position14/flags, first-component fld order of corners 0 and 1).
Tried 2026-11-15 (r14): 144 load/store/flags-load permutations of the position14 copy, flags written as f/f|1 forms, glow/flare/unk8 store reorders: none below 14 insns (px lands in eax, original edx; the 1 byte size gap is and al,0xfd vs and dl,0xfd).
2026-11-17: matrix source pointer hoisted before the glow store (add esi,0x20 hunk fixed, 14 -> 13 insns); remaining hunk: px/pz/py land in eax/ecx/edx, original edx/ecx/eax (dl vs al flags byte = the 1 byte); decl-order, helper, f/g split forms all equal.
Tried 2026-11-16: position/flags/initial-position inline helpers and interleaved forms; direct-argument CopyPosFlags reaches 12 insns but is still 1043 vs 1044 bytes and 558 differing bytes, so it was not merged.
2026-11-18: ~60 compiles, all 534 B / 1043 or worse: 24 load-order x flags-position permutations (flags position is irrelevant, only xzy store order gives 534), member-direct flags (&=/|= forms 534-596), int-typed flags, Point3 struct copy (768), mixed float/int copy, pointer-indexed copy, reuse names; removing the kind/flags volatiles worsens (561/565). Corners already match; only the px/pz/py + flags register hunk remains.
2026-12-03: 3 more interleaved px/pz/py + flags orderings (store px before flags load, reversed loads): 534-537 B, no gain; still 1043 vs 1044.
2026-12-03 (ehmap): ebp-0x70/-0x64 are LOCAL ScenePoints (up/right), not members; corner[] is now ScenePoint[4] and up/right are `ScenePoint x = *(ScenePoint*)&m[..]` declared after `size = 1.5f` (ScenePoint operator* calls now match): 534 -> 531 differing bytes. Left: flags/px reg roles, EH state-3/4 stores land after the arg pushes, and first fld/fadd operand order of one corner (AddRev accumulator helper tried: no gain).
2026-12-03 (loop, rung 2): ~40 new compiles, none better than 1043 B / 16 insns: 24 decl-order permutations of px/pz/py/f (split declare-then-assign), int* / int[3] / unsigned / float copies, interleaved flag stores, g-only volatile, flags loaded first, py-first loads, f|1 direct; tools/reorder.py on the block found no improvement. px stays in eax (original edx), so flags use al (and al,0xfd = 2 bytes vs and dl,0xfd = 3).
2026-12-05 (rung 10): 1043 -> 1044 bytes, 536 -> 30 differing. The double flags store is two RMWs through inline helpers taking `BYTE&` (ClearBit/SetBitOn; VC6 does not let a store through an inlined reference kill/be killed by another store, but still forwards the value), with plain float copies of position14 (x/z/y then land in edx/ecx/eax, flags in dl). `bias = 0` before up/right (bias store hunk), and AddTo/SubFrom reference helpers for the corner sums (x87 operand tie-break of corner[0].x). Left: the y store (eax) sinks past both flag stores to just before `mov eax,3.0`; tried ~1500 variants: copy orders/forms (ScenePoint, int, CopyPoint ref/ptr helpers, accessor-returned pointers), flag forms (pointer/Self()/SetTo/one helper merge to one store), placements, clear/unkb8 orders, reorder.py: none pins it.
2026-12-05 (rung 10, CullSphere): exact. Loose members b8..cc replaced by the shared `CullSphere bounds` (include/unk_46e880.h) and every store group written as an inline member of its sub-object: `position14.Set(matrix.translation); matrix.translation.Clear(); bounds.SetSphere(3.0f); bounds.Enable();` (Point3::Set/Clear are new). Plain x/y/z copies of position14 leave the y store late whatever the flag form (30 B); Set() alone with BYTE& flag helpers 24 B; all four as members exact. With the members the corner sums are plain ScenePoint `+=`/`-=` (the AddTo/SubFrom and ClearBit/SetBitOn reference helpers are gone; corner[0] and corner[1] must be `+=`, with AddTo there the fld/fadd tie-break flips). ~700 compiles.

## 0x46f360 (exact 2026-12-22, iteration 310)

```
// 1777 vs 1767 bytes. The eye-relative vector follows the target's component load/subtract/store order; separately
// named right/up flare-angle contributions preserve their scale-before-add sequence. Volatile flare intermediates
// remain at different stack slots, and projection, normalization, and UV code still differ.
// Tried 2026-10-30 night: shared float temp/bit-compare for near plane, pos*m operand order, forceinline ScaleVec for normalise and R/U, Vec3 d*inv, double inv, quad normal x,y,z order, local declaration order (204 insns, only the inline inv multiply changed); still differs: original keeps inv on the FPU stack (fld y; fmul st,st(1)), frame is 4 bytes larger (extra 8-byte slot before depth), depth/near compare via [ebp+0xc] float copy, return-path layout.
// Tried 2026-11-01 re-pass: 17 more variants (depth operand order pos*m, sqrt as double 1.0/ls, volatile/shared nearZ, nearZ in dead camera param slot, sign-test branch flip, dead float/volatile locals for the extra frame slot); none under 204 insns differ. The 4-byte larger frame and nearZ in [ebp+0xc] are not reproduced; permuter not run (far over 10 insns).
// 2026-11-13 pass: 205 -> 190 insns differ (1777 -> 1765 vs 1767 bytes): c -= ScenePoint operator*(1.0f) (0x40b0c0, call now matches), per-component corner positions then += corner[j], int dz copy for the near clamp. Remaining: nearZ dead store to [ebp+0xc] + 4-byte larger frame, inv kept on the FPU stack, R/U scale (size loaded once, fstp st(0)), angle math with DrawQuad args pushed early, return-path layout of the f sign test.
// 2026-11-15 pass: 190 -> 179 insns differ (1765 vs 1767): everything after the alpha clamp nested under if (bits(a) >= 0) with the else-if return kept; sibling forms (sign test nested, a>0.001 nest, per-component R/U scale, Dot/depth operand swaps, d*=inv variants) were equal or worse.
// 2026-12-05 (math.h f-wrapper sweep): sqrtf/powf/cosf/sinf, each single or all: 1198 -> 1199 bytes, 303 -> 307 insdiff lines; not kept.
// 2026-12-06 rung 10 (Sonnet): 1198 -> 444 differing bytes (1765 -> 1758 vs 1767), insdiff --norm 280 -> 132 lines. Levers: the near-plane compare reads the near bits through an inlined by-value helper `FloatBits(*(float*)&camera->nearBits)` (its param temp lands in the dead camera slot [ebp+0xc], reproducing the dead store, the mov ecx/cmp ecx,eax and mov edx,eax of the clamp); the view-matrix depth in a ViewDepth(m, p) helper; ls as one expression; R copied per component (x through the FPU, so ScaleVec's first multiply becomes `fld k; fmul st,st(1)` as in the original); inv as double with a float copy for x (original keeps inv on the FPU stack and pops it); the volatile on FlareUV's `ms` removed (CSE temps now match). Left: z/y operand order of the depth sum (VC6 commutes every source spelling), normal store order x,y,z (source order has no effect), R.y/R.z operand order, hoisting of the -sn temp across the first DrawQuad (the original computes -sn once before DrawQuad #1 and keeps it in a param temp; `float nsn = -sn` before the first call gave 1762 bytes but the same insdiff count).
// 2026-12-06 merge review: the two steers above (the FloatBits(*(float*)&nearBits) round trip and `double inv` + `float k`) were NOT kept: no steering in an inexact function. Without them (nearZ int copy, float inv) the rest of the pass is 1747 vs 1767 bytes, 1284 differing, but insdiff --norm 305 -> 159 lines; the untagged volatile on FlareUV's ms is gone.
// 2026-12-09 rung 2 size gap (Sonnet, ~90 compiles): 1747 -> 1758 vs 1767 bytes, differing 1284 -> 374, insdiff --norm 79 -> 46 lines, all plain code. Levers: the near clamp as the sibling's idiom (`float n = nearBits; if (bits(depth) <= bits(n)) depth = n;`: n takes the dead camera slot [ebp+0xc], reproducing the dead store, mov ecx/cmp ecx,eax and mov edx,eax; no helper, no round trip); the normalise through yy/zz copies (`d.x = inv * d.x; d.y = yy * inv; d.z = zz * inv`, inv now popped like the original); ls as `(x*x + z*z) + y*y`; normal stores in x,y,z order; R/U copied with the early `float rx = camera->right.x` before the uv constants and `Vec3 R/U` after them, then `s = size; R.x = s * rx; R.y *= s; R.z *= s`. Left: normal base register (VC6 puts the loop pointer on the 2nd stored member, the original on the 3rd: source order only moves it), U scale `fld st(0); fmul U.x` form (u2/u3 `k` locals 50/56 lines), Dot operand order (the fld lands on the -d temp in every spelling, incl. the sibling's Dot formula), corner-loop fld placement, FlareUV: the original stores -sn to two temps (ms and the second call's arg) and pops it, ours keeps it on the FPU (nsn local / ms parameter / sn = -sn: 102 / 74 / 50 lines). Rejected: ClampMin int helper (81), FloatBits round trip.
// Merge review 2026-12-09: merged without the single-use `zz`/`yy` copies in the normalise and the `rx` duplicate of R.x (steering in a non-exact function): 1750 bytes, insdiff 79 -> 66 (the agent's form: 1758 / 374 differing / 46 lines, a lead if the rest goes exact).
// 2026-12-09 iteration 121 rung 3b (Sonnet, ~65 compiles): re-applied the rung-2 lead (yy/zz, rx: 1758 / 374 differing / 46 lines) and tried on top of it: FlareUV `ms` as a separate parameter (-sn computed at the call), `float nsn = -sn` before the first call or after it, `sn = -sn` between the calls, `0 - sn` / `sn * -1.0f` second argument, `double sn` (1766 bytes, 49 lines, but -sn is then stored as a double), `double cs`; all 8 operand orders of the U scale with and without a `k` local, a member-function ScaleVec, `*=` forms; Dot(-d, axis), nd local, hand-written sums, const Vec3& nd. None beat 46 lines. Finding: the original stores -sn twice (fst A; fstp B) before the first DrawQuad (B = the first call's ms, A = the second call's s), so the 9-byte size gap is the two spills across the call; every spelling here keeps -sn on the FPU or in one slot. Left: that spill pair, `fld st(0); fmul U.x` form of the U scale (VC6 commutes every spelling), Dot operand order, normal base register.
// 2026-12-13 (iteration 134, rung 3b, ~400 compiles incl. sweeps): 1750 -> 1759 vs 1767 bytes, insdiff --norm 66 -> 42 lines (differing bytes 1200 -> 1208). FlareUV takes `const float& s` and an explicit `ms`; caller `float nsn = -sn; FlareUV(quad, cs, sn, nsn); ... FlareUV(quad, cs, -sn, -nsn);`: the second call's s/ms now come from memory like the original. With `float s` by value the first call matches the original exactly (fst A; fstp B) but the second call copies A through ecx into [ebp+8] (47-56 lines, 1768 bytes); const ref drops A (frame 4 bytes small, the original's t2 sits at [ebp-0x38], ours at the dead param slot [ebp+8]). Also tried: 5x4x10 sweep of s/ms by-value/ref/internal x call arg forms (nsn, s2, -sn, -nsn), R/U as Vec3& locals (lever i), s/k locals for U scale, v[3] operand spellings: none beat 42. Left: A spill slot, R/U `fld y; fmul st,st(1)` form, normal base register, int-copy scheduling.
// 2026-12-14 (iteration 145, rung 3b, ~45 compiles): no gain, 1759 / 1208 differing / 42 lines unchanged. Tried: ScaleVec for R too, all four ScaleVec operand spellings, split s/s2 locals for R/U (42 each); R scale through `double s` (135); 1-5 initialised float locals before quad (46, lever s); pointer loop for the quad init (139); 12 random group-order shuffles of the init loop body (47-66); nsn as double (69), second call `-sn, sn` (125) or `nsn, sn` (94). Finding: the original's -sn temp A sits at a normal slot [ebp-0x38] below c (-0x44..-0x3c), our nsn takes the dead device param slot [ebp+8], which is what makes the frame 4 bytes small and shifts every slot; nothing natural keeps it out of [ebp+8].
// 2026-12-14 (iteration 152, rung 3b, ~75 compiles): no gain, 1759 / 1208 differing / 42 lines unchanged. Tried: R/U scale in 7 spellings (size direct, s local, ScaleVec for both: 75-124 insns), Dot operand order (2 argument orders x 14 term spellings in a file-local helper, const-ref/pointer/local -d and axis: Vec3 nd locals grow the frame to 1791-1809), ls in all 6 term orders as one expression and as accumulated sums (best q: x,z,y accumulated: 71 insns but 44 insdiff lines, worse), Vec3::Length/SquaredLength for the normalise, exponent/ang/col/depth spellings, second FlareUV call as (nsn, sn) (1728 bytes, 215). Left: inv popped via `fld mem; fmul st,st(1)` in the normalise (VC6 keeps `fld st(0)` for y/z without yy/zz copies), A spill slot, Dot loads the -d temp first.
// 2026-12-14 (iteration 160, rung 3b, ~35 compiles): no gain, 1759 / 1208 differing / 42 lines unchanged. Tried: R/U scale with s/size/separate t locals and direct camera->up reads (42-138 lines; ScaleVec(U) form is still best), indexed/reference quad-init loops (42), Dot via `const Vec3& nd = -d` as inline sums in 4 term orders and double (45-49, frame grows 24 bytes), ang in 4 spellings (42-50), 5 orders of the eight quad[].position +=/-= statements (52-94). Left: unchanged from iteration 152.
// 2026-12-17 (iteration 256, math-level sweep): cosf at the cos site kept (1208 -> 1204); sinf alone 1204; both 1207; powf: no change.
// 2026-12-18 (iteration 263, ~17 compiles): kept the one-use `ls` folded into inv's sqrt (quality rule; same sum): 1204 differing unchanged
// (1759 / 1767 B), raw insdiff -/+ lines 156 -> 152, --norm 54 -> 50 (a commutative tie in the corner loop's += flips to the original's
// `fld [eax-0x2c]; fadd [edx-0xc]`). Size gap read: the 8 missing bytes are exactly two keep-and-pop sites, the normalise (orig
// `fld d.y; fmul st,st(1)` / `fld d.z; fmul st,st(1)` then `fstp st(0)`) and R.x (orig `fld s; fmul st,st(1)` then `fstp st(0)`):
// in both the original multiplies memory-first and keeps the x87 operand, ours puts the register operand first and consumes it at its
// last use; the same commutative tie as the ls sum (orig x*x first, ours z*z), Dot and depth orders (cf. TraceNodeSweep iteration 263,
// where retyping one unrelated local flipped two product sites). No change: ScaleVec(d, inv) and ScaleVec(d, 1.0f / sqrt(..)) (inlined
// to the same code), `d.y *= inv; d.z *= inv`, `float inv` declared before d, ls as `y*y + (z*z + x*x)` (VC6 still loads z*z first),
// `float s` before R/U (1731 / 1200 but raw 224). Worse: pow(f, exponent) without the e local (1729 / 290 lines: e's memory copy is
// the original's), the near test against camera->nearPlane without nearF (1752 / 161).
// 2026-12-19 (iteration 275, ~45 compiles): 1204 -> 1200 differing (1759 / 1767 B), raw insdiff 152 -> 102, the FRAME NOW MATCHES
// (every slot from -0x10 to -0x54 at the original's offset; c -0x44, depth -0x48, the `0.5f - ms` temp -0x38). Kept, plain code:
// (1) the flare's second call through the same variables (`sn = -sn; nsn = -nsn; FlareUV(quad, cs, sn, nsn);`) with FlareUV's ms by
// const reference: both inline expansions then read one symbol, so `0.5f - ms` is one CSE temp with one slot (the original's -0x38 in
// both calls; ours had the second call's temp in the dead device slot [ebp+8], the frame 4 bytes small and every slot shifted);
// (2) the squared length as statements in the spelling of the exact sibling 0x4a0420 (unk_49fee0.cpp `float sq = dir.x * dir.x;
// sq += dir.z * dir.z; sq += dir.y * dir.y;`): loads x, z, y as the original (152 -> 144 alone; it flips the corner loop's += tie back,
// 4 lines, still a net gain). Header lead (probe with a cast, not kept): the quad normal as one Vec3 store (`quad[i].normal = <axis as
// Vec3>`) puts the init loop pointer on &normal.z as the original (102 -> 72 raw): axis (0x80) is SceneNode::world row 2 and position
// (0x90) the world translation, so CityLight on the real SceneNode (`normal = Forward()`) is the fix; Point3 -> Vec3 members alone
// break the ctor (Vec3's destructor adds EH state). No effect or worse: `d.Length()` and `(y*y + z*z) + x*x` (VC6 loads z, y, x),
// `double inv` (y/z get the original's keep-and-pop but x flips, 1023 B / raw 146 at the old frame; type steering, not kept), the
// exact sibling 0x45bc20's `d.x *= (inv = 1.0f / ..)` (no change), 1/sqrt(sq) written at each use (CSE, same consume), a named `hm`
// in FlareUV (stored, worse), 1-8 unused locals or 1, 2, 3, 5, 8 typedefs before the function (no keep-and-pop; insensitive), FlareUV c / s
// by value or by reference (identical), `quad[i].position = c` (98 lines but the loop pointer moves to position.x), the corner loop's
// `quad[j].position = c` (100 / 1201), ScaleVec(R, size) (102 / 1201), `float s` + ScaleVec(R, s) (106). Left (8-byte size gap): the
// two keep-and-pop sites (normalise y/z `fld d.y; fmul st,st(1)` ... `fstp st(0)` and R.x `fld s; fmul st,st(1)` ... `fstp st(0)`):
// the original keeps every operand in source order there (also U.x `fld st(0); fmul U.x` and the Dot's first two terms), ours puts the
// x87-held value first and consumes it at its last use; then the corner loop fadd tie and the second FlareUV call's push schedule.
// 2026-12-19 (iteration 276, ~6 compiles): CityLight on the real SceneNode (include/unk_46eec0.h): axis (0x80) / position (0x90) are
// Forward() / Position() (world row 2 / translation), and the quad normal is one Vec3 store, `quad[i].normal = Forward();` (was three
// float copies): the init loop pointer is on &normal.z as in the original; raw insdiff 102 -> 68 -/+ lines (70 counting the header
// lines), 1200 differing unchanged (1759 / 1767 B: the 8-byte gap is still the two keep-and-pop sites, every later byte shifted).
// 2026-12-20 (iteration 283, 1 compile): R / U read through camera->Right() / Up() (Camera's row accessors, SceneTransform::Row) instead of
// the CameraAxes view, which is retired (include/view_object.h): 1200 differing, raw insdiff identical (68 -/+ lines), x87check --sym
// --resolve --locals 0 differing events; no byte cost (the iteration-236 note's 1209 was measured before the frame and Row changes).
// 2026-12-22 (iteration 292, ~20 compiles): no gain, 1759 / 1200 differing, raw insdiff 68 unchanged; --resolve --hidden: no call or
// global the original has and we lack (the 8 bytes are the two keep-and-pop sites, no missing code); x87check 0 differing. Reading:
// at every site left the original evaluates commutative operands in source order (normalise `inv * d.x`, `d.y * inv`, `d.z * inv`
// = ScaleVec's order; `s * R.x`; ScaleVec(U)'s `k * U.x`; Step 0x40a850's `ay.x + mn.x` corner updates the same) and pops the held
// value afterwards, ours swaps the pair so the held value is consumed (or, for U.x, loads U.x first). Tried: k = 4, 13, 21, 32, 47,
// 58 typedefs before the function (identical: not the mod-64 symbol tie), ScaleVec(d, 1.0f / sqrt(sq)) (1201 / 72), a file-local
// ScaleVec with `const float& k` for the normalise (1201 / 72), `const float inv`, `const float s` (identical), `#pragma optimize`
// "a" off / "w" on (1741 / 97), "t" off (1494), "y" off (identical).
// 2026-12-22 (iteration 293, ~12 compiles): 1759 / 1200 -> 1767 / 96 differing (size now the original's), raw insdiff 68 -> 40 -/+ lines,
// --norm 50 -> 38; x87check --sym --resolve --locals 0 differing / 0 regrouped, --resolve --hidden empty. Lever (NOTES iteration 293):
// VC6 loads the NEWER leaf of a commutative pair first, a struct field counting from its first DIRECT naming (accesses inside inline
// functions / members do not name it). The original's keep-and-pop sites (x: held value first, y / z: memory first, then `fstp st(0)`)
// are the `v.x *= (k = ..); v.y = v.y * k; v.z = v.z * k;` form (exact sibling Car::PhysicsStep 0x45bc20) over a vector whose y / z
// were not named before: d built and tested through Vec3 operations (`d = Position(); d -= ..; Dot(d, camera->Forward())`), the length
// through an inline x, z, y statement sum (the original's order and association: SquaredLength() regroups it, x87check); R and U scaled
// the same way (`R.x *= (s = size)`, `U.x *= (k = size)`; ScaleVec in `#if 0`). Measured on the way: the normalise alone 1763 / 990,
// + R 1767 / 90 (U through ScaleVec: U.x hunk left), sqrt(d.SquaredLength()) 90 but regrouped (behaviour), d.Length() 96 / 54, one-
// expression (x*x + z*z) + y*y helper 94 / 52 (z loaded first), the statement sum inside the old direct spelling 1204 (y / z named before
// inv). Left: the corner-update schedule after `+= R` (mov / push / fstp placement), Dot(Forward(), -d)'s operand order (the -d temp
// loaded first; both indirect), the sq sum's faddp one push early, one jl target.
// 2026-12-22 (iteration 294, ~46 compiles): 1767 / 96 -> 1767 / 82 differing, raw insdiff 40 -> 30 -/+ lines; x87check --sym --resolve
// --locals 0 differing, --resolve --hidden empty. Kept, in order: (1) `Dot(-d, Forward())`, the argument order of the exact sibling
// CarLight::Render 0x46ea20: the x term loads the -d temporary first as in the original (96 -> 90); (2) a clamped as f is (`< 0` -> 0,
// `> 1` -> 1) and one `a <= 0.001f` return: the original's a < 0 test jumps to that return's cleanup block (VC6 threads the stored 0
// into the test), the jl target now matches (90 -> 89; same behaviour: a < 0 and a <= 0.001 return, a > 1 becomes 1; the rest of the
// body is no longer nested); (3) the corner loop's centre copy as one Vec3 store, `quad[j].position = c;` (the corner fld follows the
// x store, 89 -> 85); (4) the normalise line of Car::PhysicsStep 0x45bc20, `1.0f / (float)sqrt(SquaredLengthXZY(d))` with its
// W5_LengthSqN spelling (x * x, z * z into locals, y * y + (a + c); the same (x + z) + y sum): the sq faddp after the constructor's
// last push (85 -> 82). Left: the first DrawQuad's argument pushes / fstp interleave after `+= R` (two slots), the flare Dot's z / y
// terms (the original loads Forward() first; the argument order moves only the x term; Dot bodies in 12 spellings, by-value / pointer
// helpers, Forward() named in the init loop or not at all: no change or worse), the second flare call's mov / pushes one slot early.
// No gain: LengthXZY bodies (`sq = sq + ..`, sqrtf, `sqrt(sq + y*y)`, one-expression `x*x + z*z` then `+= y*y`: 89-95),
// world.translation() for Position() at any of the four sites (identical), `nsn = -nsn` before `sn = -sn` (1776 / 231), the init loop's
// `quad[i].position = c` (91), the near test as Dot(camera->Forward(), d) (identical), `if (a < 0) return;` early-return forms (217).
// 2026-12-22 (iteration 296, ~40 compiles, nothing kept: 1767 / 82, raw insdiff 30). Refined operand-order rule (NOTES iteration 295)
// applied to the flare Dot: both operands are indirect (the -d temporary through the operator's eax result, Forward() through this).
// Finding: with the init loop's `quad[i].normal = Forward();` removed (probe) the Dot's x term flips to Forward() first, y / z stay
// temporary-first: the loop's inline-only read gives Forward().x (offset 0 of the row) an age, as point 1 says for frame fields, here
// through a this-relative reference too; the y / z terms are the unordered late class. Same 82 / identical Dot: body spellings
// `a.x * b.x + b.y * a.y + b.z * a.z` and CarLight's `(a.y * b.y + a.z * b.z) + b.x * a.x`; `world.Row(2)` / `*(const Vec3*)&world.m[8]`
// for Forward(); Dot(Forward(), -d) (88: x Forward() first, y / z still temporary-first); `quad[0].normal` as the second argument (87:
// frame leaf ranks first at y / z, but it reads the quad copy). Inline locals of b in the helper (`float bz = b.z, by = b.y;`, rule:
// inline locals rank above late fields) DO load Forward().y / .z first, but VC6 hoists both loads ahead of the products (fxch, 1769 /
// 676; one local only 672 / 673; statement-chain form 667): steering, not kept. `const Vec3& nd = -d;` with a written sum copies the
// temporary into the frame (1799 / 792). Typedef counts 1, 3, 6, 9, 14, 19, 24, 29, 35, 40, 45, 50, 55, 61 before ViewDepth: all
// 82 / raw 30 (no tie). Second flare call: `FlareUV(quad, cs, sn, -nsn)` 116, `FlareUV(quad, cs, sn = -sn, nsn = -nsn)` 1776 / 224,
// `sn = -sn; FlareUV(quad, cs, sn, nsn = -nsn);` identical. The two schedule hunks: in both our block issues its integer argument
// work (depth / glow / vtable loads, pushes) one x87 instruction earlier than the original; the x87 streams are identical.
// 2026-12-22 (iteration 299, ~10 compiles, nothing kept: 1767 / 82, raw 30). Dot z / y terms again under the refined rule (an inline-only
// `this` read outranks a named frame leaf): the -d operand is not a frame leaf but the out-of-line operator-() result read through eax, so
// that clause does not apply; naming Forward()'s fields in the init loop (`quad[i].normal.x = Forward().x; ...` in x, y, z or z, y, x
// order: 98 / 99, the loop moves its pointer base) leaves the Dot temporary-first at y / z. Scheduling window: the first DrawQuad's integer
// work starts 2 instructions early with identical instruction streams before it, so a window boundary would be an IL-count fact; IL-only
// respellings before it do not move it: the chained u / v stores split (95 / 114, the hunk stays), `v2 = u2 = 0` split (identical),
// 1-3 redundant parenthesis pairs in ViewDepth (82, 82, 86: the hunk stays).
```

## TmpLV, the parent matrix on the LightSource view

Moved from src/city_light.cpp on 2026-12-25 (iteration 358).

```cpp
// 2026-12-19 (iteration 276): the source is the SceneNode (its local matrix 0x20, position 0x14); the struct below reads
// c->local.m[] where it read c->matrix (LightSource view, include/unk_46eec0.h). Old struct (previous commit bed2c18):
#if 0
// fakematch: the volatile stores keep the three translation stores the original overwrites (16 sequential
// load/store pairs, then position x/y on top); a plain copy lets VC6 drop them.
struct TmpLV : public SceneTransform {
    TmpLV(LightSource* c) {
        m[0] = c->matrix.m[0];
        m[1] = c->matrix.m[1];
        m[2] = c->matrix.m[2];
        m[3] = c->matrix.m[3];
        m[4] = c->matrix.m[4];
        m[5] = c->matrix.m[5];
        m[6] = c->matrix.m[6];
        m[7] = c->matrix.m[7];
        m[8] = c->matrix.m[8];
        m[9] = c->matrix.m[9];
        m[10] = c->matrix.m[10];
        m[11] = c->matrix.m[11];
        *(volatile float*)&m[12] = c->matrix.translation.x;
        *(volatile float*)&m[13] = c->matrix.translation.y;
        *(volatile float*)&m[14] = c->matrix.translation.z;
        *(volatile float*)&m[15] = c->matrix.w;
        m[12] = c->position.x;
        *(volatile float*)&m[13] = c->position.y;
    }
};

#endif
```

## 0x46eec0: the constructor on the LightSource view

Moved from src/city_light.cpp on 2026-12-25 (iteration 358).

```cpp
// 2026-12-19 (iteration 276): the constructor on the SceneNode (kind / unk8 = type / id, matrix = local, position14 = position,
// bounds = boundsA's c / d / e / flags, Name() = name, the source's child = its parent). Old definition (previous commit bed2c18):
#if 0
CityLight::CityLight(LightSource* source, TextureCacheState* loader, Sprite* glowSprite, Sprite* flareSprite)
{
    unk8 = 0;
    Name() = source->Name();
    const LightMatrix* sm = &source->matrix;
    glow = glowSprite;
    flare = flareSprite;
    matrix = *sm;
    matrix.translation.x = source->position.x;
    // fakematch: the int copy of y and the volatile kind store pin `kind = 5` between the y load and store
    // (plain forms or Point3::Set move it and flip a corner fld/fadd order, 6-38 B).
    int ty = *(int*)&source->position.y;
    *(volatile int*)&kind = 5;
    *(int*)&matrix.translation.y = ty;
    matrix.translation.z = source->position.z;
    LightSource* child = source->child;
    if (child) {
        TmpLV tmp(child);
        tmp.m[14] = child->position.z;
        ((SceneTransform*)&matrix)->Multiply(&tmp);
    }
    position14.Set(matrix.translation);
    matrix.translation.Clear();
    bounds.SetSphere(3.0f);
    bounds.Enable();
    if (loader) {
        if (glow && glow->texture == 0) {
            glow->texture = loader->Load("data/global/flares/cityglow.tga", 0x40);
        }
        if (flare && flare->texture == 0) {
            flare->texture = loader->Load("data/global/flares/cityflare.tga", 0x40);
        }
    }
    exponent = 1.0f;
    scale = 1.0f;
    size = 1.5f;
    bias = 0;
    ScenePoint up = *(ScenePoint*)&matrix.m[4];
    ScenePoint right = *(ScenePoint*)&matrix.m[0];
    corner[0] = up * -0.75f;
    corner[3] = up * -0.75f;
    corner[1] = up * 0.75f;
    corner[2] = up * 0.75f;
    corner[0] += right * 1.5f;
    corner[1] += right * 1.5f;
    corner[2] -= right * 1.5f;
    corner[3] -= right * 1.5f;
}
#endif
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    float ang = rightAngle + upAngle;
    ang = ang * 3.1415927f;
```

## 2026-12-28 (fakematch tags replaced)

Render 0x46f360: `d *= 1.0f / sqrtf(d.SquaredLength())` instead of the four statements through `inv` (tag gone), with every dot product through Vec3::Dot; the free
helper Dot is gone. Cause: the two angles at the end named d.x, d.y, d.z directly (`(d.z * camera->Right().z + ...)`), and that changes the normalisation at the top;
with the sums left in place the plain forms are 1763 of 1767 bytes.
Constructor 0x46eec0: `position = local.Row(3); local.position.Clear();` instead of `position = local.translation(); ClearTriple(&local.m[12]);`. SetCullSphere and EnableCull stay
(written in place 26 and 24 bytes differ, both 1036 of 1044 bytes).

## 2026-12-28 (second pass, nothing replaced)

Constructor 0x46eec0: ParentMatrix without the volatile stores 6 lines, SceneTransform copies 37 to 47; centre.Clear() 4 lines; `ownBounds.flags |= 1` 2 lines.

## 2026-12-28 (audit of the replaced tags)

0x46f360: `Forward().Dot(-d)`, as in CarLight::Render, in place of `(-d).Dot(Forward())`; exact. sqrtf(SquaredLength()) tagged (Length(): 10 bytes).

## 2026-12-29

0x46f360: `d *= 1.0f / d.Length()` as in CarLight::Render, in place of sqrtf(SquaredLength()), together with that function's named local for the distance along the view direction
(`forwardDistance`); exact. Without the local 4 bytes differ (the operand order of one sum in the last corner loop), so the evidence for it is the bytes and the sibling.

## Notes moved from the source (2027-01-01)

### SetCullSphere and EnableCull, used by CityLight::CityLight 0x46eec0

2026-12-19 (iteration 276): fakematch: the CityLight's store groups as inline helpers (the inline-helper lever), as the
exact constructor had them through the Point3 / CullSphere members of the old view. Measured
on SceneNode: plain stores, Vec3::operator=, SceneBounds::SetOriginSphere (an out-of-line Vec3 assignment here) or a helper
on the SceneBounds alone move the y store of the position copy or the first flags store (2-38 B); the culling helper needs
the centre as its own reference (the old CullSphere sub-object began at the centre, 0xb8). The world position is read through
Row(3) and cleared through the row's own Clear().

### FlareUV, used by CityLight::Render 0x46f360

ms by const reference: both calls pass the same caller variable, so `0.5f - ms` is one expression (one CSE temp, one
slot: the original's [ebp-0x38] in both calls).

### CityLight::Render, 0x46f360

Exact: R and U are scaled with Vec3::operator*= (`x *= (k = size)` leaves an x87 copy in the scheduling window), and the
operand ties follow whole-vector and uniform spellings: `quad[i].position = c` in the init loop as in the corner loop,
FlareUV's last corner written `0.5f - c + s` as the others, `Forward().Dot(-d)` as CarLight::Render.

## 2027-01-01: fakematch tags looked at again

0x46eec0: the search from the plain text found no exact form. Without ParentMatrix 615 bytes differ (21 too few), with a copy of the whole matrix 732 (100 too
few), with the cull group read in place 560 (8 too few).

## 2027-01-01: constructor 0x46eec0, ParentMatrix

1585 more forms of the copy of the parent's matrix (constructor, function, sixteen members, rows, loop, integer copies, position inside or behind): VC6 drops the
three overwritten stores in all of them (21 bytes too few).

## 2027-01-02: 0x46eec0, ParentMatrix against SceneTransform

ParentMatrix is the copy constructor of SceneTransform plus the position. With `SceneTransform tmp(above->local); tmp.position = above->position;` the function is 21 bytes short: the
compiler drops the three overwritten stores. A constructor from matrix and position keeps them, but then 109 lines differ. About 340 forms, none exact.

## 2027-01-02: CityLight::CityLight 0x46eec0 with SceneTransform::operator=

2 bytes differed; exact with `position = local.translation();` (was `local.Row(3)`). Both tags stay: about 150 more forms without ParentMatrix are 21 bytes too short, and the plain cull
group leaves 24 bytes.

## CityLight::CityLight 0x46eec0, 2027-01-02: one tag left, for the place of `above`

ParentMatrix (volatile stores) is a SceneTransform copy with its position set; SetCullSphere and EnableCull are SceneBounds::SetOriginSphere (as in CarLight 0x46e8e0) and Enable. Exact in 1.01; 1.00 agrees.
`above` has to be declared inside the `if`; in front of it the operand order of one sum differs. 5,184 combinations of eight small choices were compiled, 18 exact, all with `above` inside.
