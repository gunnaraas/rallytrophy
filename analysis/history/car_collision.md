# Attempt history: src/car_collision.cpp (formerly src/unk_4581f0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x458590 `int Car::FUN_00458590(Car* other)`

Was: NONMATCHING (246/246 bytes, 18 differing: register naming only - ours keeps a/b/this in ebx/edi/ebp, original esi/edi/ebp with ebx a temp in the box call. History: 242 vs 246 with a/b/this in ebx/ebp/..., original keeps other on the stack; the `boxA`/`boxB` locals fixed the size, `b` declared before `a` cut 35 -> 18; tried this/other cast forms, increment orders, hoisting boxes, pos/mat locals; 2026-12-03 sb: ~15 more forms - other/this locals in 6 orders, no box locals (242 bytes), bare b/a declarations, hits += 1, pos as scalar diffs: all 18-35; 2026-12-04 rg: ~45 more forms - Car* self, o local, split decls, boxes inline/top/reordered, pos/mat locals, int-result local, hits forms, a-only/b-only, q order, plus permute.py 25 min: all 18 or worse; 2026-12-04 i3: ~35 more forms - forceinline helper, const locals, compare spellings, and real Car::body (CarBody position/axes) for pos/mat: 18, no gain; CarBody::box is the inline 0xa0 box not the 0x234 pointer (size 236), so boxes stay via M2_Body; Car::hits (0x14f4) not declared, header edit judged codegen-neutral and not done)
2026-12-04 rung 10: exact. The box locals are typed `M2_Box*` (the +4 comes from passing `box->lo`), and `a` is declared before `b` again: with float* locals already offset by one, VC6 gave the second box temp esi and pushed `a` to ebx; with the plain box pointers the temp takes ebx lazily and a/b follow declaration order (esi/edi).

## 0x4581f0 (exact 2026-12-22, iteration 309)

```
// 2026-12-22 (iteration 308, not kept: a one-site helper, function not exact): 67 -> 24 differing with `q->hits.erase(..); q->limit = 0x11;
// SetSphere(&vec1464, &sphere);` (SetSphere stores its pointer parameter's sphere, as G2_SetSphere in unk_4563e0.cpp): the whole query
// tail then matches and only the ay-scale / trans-pointer window is left (480 variants of that window: none).
// 931 vs 923 bytes. Logic and EH state order (lo, hi, ax, ay, az, mn, mx, h, sphere) match; the frame layout (h sits above ay in
// the original) and the sign-test code (original loads the edge component on the FPU before the test) do not.
// Tried 2026-10-30 night: Extend rewritten as e+mn, local sign words, ptr-select, pre-branch sums, volatile mn/sign (none closer); ay/az sign tests still use test [mem],eax + fld mn/fadd e where the original does mov ecx,[e]; fld e; test; fadd mn, and the frame layout (h above ay) still differs.
// Tried 2026-10-31 pass 2 (30 variants): h declared at every position/as float[3]/split floats/aliased on sphere.center/via pointer/volatile h.x, Extend with named floats, int sign words, by-value forceinline helpers, e+mn forms; none below 167 insns (stack slot of h never moves: it stays below lo; original stores h.x*0.5 to memory and Length reloads all three, ours keeps h.x on the FPU).
// Tried 2026-11-01 pass 3 (~65 variants): per-component Extend for ay/az as `unsigned sa=*(unsigned*)&e.c; float a=e.c; if (sg&sa){float t=a; t=t+mn.c; mn.c=t;}` DOES give the original's mov ecx,[e]; fld e; test; fadd mn shape (size 931->925) but h stays at the frame bottom; h declared before every local, h as float[3]+Vec3& (922 bytes, lo/hi slots then match but ay/az swap, h EH state lost), all 6 orders of ay/az/h, float[3] ay/az, qq volatile slot, volatile h.x store, volatile-view loads: slot order is not declaration-driven, so h above ay is unresolved.
// Pass 2026-11-13: Scale() helper for ay/az, matrix declared before box, trans after the scaling, Length as z*z+y*y+x*x: 167 -> 134 insns differ, 931 -> 925 bytes. Left: ay/az scale shape (original fld st(0); fmul mem), h slot above ay, EH-state/Collect tail order.
// Pass 2026-11-15: erase as M2_IntVec::EraseAll (copy + _Destroy both calls, call list now matches), ax/ay/az scaled with the written-out `hi.c - lo.c` (CSE), Extend per component with sign word + loaded edge: 134 -> 91 insns differ, 925 -> 915 bytes. Left: h/radius tail (original stores h to memory), mx(mn) copy order, Collect-arg order.
// Pass 2026-11-17 (~30 variants, no gain): early/late point/result/trans decls, h forms, `double r = sqrt(..)` kept on the FPU with radius stored after center (917 bytes, sqrt-on-stack shape matches, 92 insns); h slot above ay still unresolved.
// original: FUN_004581f0
// 2026-12-09 (iteration 95, rung 2): calls.py names (Noop403130 = _Destroy, RaceScene::FUN_004114c0 = Collect) are naming only, same addresses. Size 915 -> 923 EXACT, insdiff --norm 112 -> 32: radius kept as double and stored after the center (center copied per component so x stays on the FPU), `sqrt((h.z *= 0.5f) * h.z + ...)` gives the original's fst, sphere pointer written through the owner (v->query.sphere, edi+0x1490), `M2_Sphere sphere` declared after h.z += mn.z, mn/trans/point/result declared inside the ay scaling (Extend2 for ax: mn + e operand order). Tried without gain: float r, h via pointers, mode/sphere store order, EraseAll spellings, Extend x-shared sum, other decl positions (grid of 60). Left: ay scaling setups one slot early, ax first-component fld before the mx copy, tail store order (mode store, _Last) and the SEH restore after the last call.
// 2026-12-05 (asm->inline-helper sweep): M2_TRANSFORM_ADD as X87XformT (direct or via trans): byte-identical count (295/915), not kept.
// 2026-12-06 (rung 10): unreviewed M2_Vec inline-member scale/Len helpers (operator*=, 10 Len spellings) gave 887 bytes/332 differ: worse than 915/295, dropped.
// Merge review 2026-12-09: `(h.z *= 0.5f) * h.z` (unsequenced) replaced by `h.z *= 0.5f;` before the sqrt, and the Extend2 copy dropped for Extend: both plain and better (923 bytes, 106 differing, insdiff --norm 32 vs the agent's 34).
// 2026-12-09 (loop 96, rung 1): `q->mode = 0x11` written before EraseAll: 106 -> 83 differing bytes (still 923, insdiff 30). No gain: other mode/sphere store positions, mx per-component copy, ~1500 declaration-position grid for mn/trans/point/result among the ay/az scaling statements (floor 83).
// 2026-12-09 (rung 7, ~12 compiles): M2_IntVec::EraseAll replaced by the real `q->v.erase(q->v.begin(), q->v.end())` (identical object code, 923/83/insdiff 18, hand twin dropped); query min/max as two Vec3 members assigned whole: worse (insdiff 38); mode store at each of 7 positions after EraseAll: all 18 (the compiler hoists it). Types (sphere/Vec3 dtor states, vector<int>) already match ehmap; no shared-header type change indicated.
// 2026-12-13 (iteration 127, rung 3b, ~190 compiles): steered lead (volatile mode after erase) reproduced: 61 differing, insdiff 16. Hoisting ax's first component (`float sx0 = mn.x + ax.x` before `Vec3 mx(mn)`, Extend taking a pre-summed x flag/value) moves the fld next to the original's: 80 differing, insdiff 14, tail kept (saved as scratch/best_steered.cpp). A separate ExtendYZ helper or inline y/z blocks flip the erase to fully inlined (inline budget, 920 bytes). Grid of mode x sphere store positions (128): none beats mode right after erase / sphere right after. Left: fld before `mov eax,[mn.x]` and mx.z store after the sign test, mode store after the lea/loads (before sphere store), ay setup slot order, lo/ax slots. Not kept (steering only, not exact).
// 2026-12-13 (iteration 125, rung 3b, ~50 compiles): mode store sits before the erase call in ours (original: after the _Last store): a file-local `volatile int mode` in M2_Query with the store right after erase gives 83 -> 61 differing, insdiff 18 -> 16 (steered, not kept; saved as scratch/v_vol.cpp). Extend2 (shared sum, mn+e) for ax matches the original's fld mn/fadd e shape but swaps the lo/ax frame slots (110 differing, insdiff 22; also by-value, ptr, int-sign, += spellings, decl-order of ax/mn/hi: all worse). mode position grid with volatile (8 positions): position right after erase is best. Left: ax first-component fld before mx copy, ay setup slot order, mode/sphere store schedule after _Last.
// 2026-12-13 (iteration 131, rung 3b, ~50 compiles): steered lead reproduced (volatile mode after erase: 61 differing, insdiff 16). Extend2 for ax only (y/z as `mn.c + e.c` summed before the sign test, x pre-summed `mn.x + ax.x` before `Vec3 mx(mn)`, non-volatile mode) fixes the y/z fld/fadd order: 78 differing, insdiff 14 steered (saved as scratch/best_steered.cpp); natural Extend2 alone (x old form) 103/18, worse than committed 83/18, so not kept. lo/ax slots stay swapped (lo -0x64, ax -0x70; original lo -0x70, ax -0x64) with Extend, Extend2, ax-before-lo declaration (worse), assign-vs-construct spellings, `x = x * d` spellings, sign read dropped: no spelling moves it, likely because M2_TRANSFORM_ADD is asm and hides lo's 3 reads from the reference count (original reads lo in C++). Mode store grid after erase (7 positions, volatile) and 30 mn/trans/point/result declaration positions: floor stays. Left: lo/ax slots, fld before `mov eax,[mn.x]`, mx.z store after the sign test, ay setup order, mode store after the lea/loads.
// 2026-12-14 (iteration 150, rung 3b, ~75 compiles + ~2900 grid/reorder variants): 83 -> 67 differing, insdiff --norm 18 -> 12 (923 bytes). Kept (natural): ax extend as ExtendFirst (mx starts equal to mn, so both arms store `mn.c + e.c`: fld mn/fadd e hoisted as the original) with `Vec3 mn, mx;` declared together and `mx = mn;` after the transform (the copy ctor or memberwise copy leave the fld after the mx.z store). Left: (1) ay scaling: original issues add edx,0x14 (trans) after `fmul ay.y`, ours before it; 1000-cell grid of trans/point/result positions, reorder.py (750 orders), X87XformT with named or direct args, operand spellings, dx/dy locals (slot added, worse), local-count probes: floor 67. (2) tail: the mode store sinks to the end when written after the erase (90), and goes above the calls when before it (67); original stores _Last, mode, sphere in order with mn.x/mn.y loads ahead. Query derived from vector<int> (calls then alias mode; still sinks), Reset/Begin/SetMode/SetBox inline members (clear()/extra inline level un-inlines erase, 900 bytes), v->query spellings, reference q, tail reorder.py: no gain. Steered lead: `volatile int mode` stored after erase gives 45 differing / insdiff 10 (scratch only); a volatile sphere pointer gives 52 (blocks the mn loads too).
// Merge review 2026-12-14 (iteration 150): NOT merged. ExtendFirst is a one-use copy of Extend that relies on mx == mn to store mn.c + e.c in both arms (a one-use helper, steering while not exact). Saved as scratchpad leads/car_4581f0_extendfirst_67.cpp (67 differing); a `volatile int mode` steer on top reaches 45 (leads/car_4581f0_volatile_mode_45.cpp).
// 2026-12-18 (iteration 267, ~6 compiles): 83 unchanged (923 B, raw insdiff 28 -/+ lines). Kept: the rotation pointer is the body's typed
// `mat[0]` (was the raw `(const float*)body + 8`), same bytes. Not kept: axes built with the three-float constructor from matrix[i]
// (940 / 753); Extend's arms as `mn.c += a; else mx.c += a` for all three components (929 / 383); x arms reading e.x without the
// named a (identical, 83); x arms as `t = mn.x; t = t + a` (925 / 417). Left as before: ay scaling schedule
// (`add edx,0x14` one slot early), ax's hoisted sum operand order (original mn + e), the limit store before the erase call.
// Old line: `    const float* matrix = (const float*)body + 8;` (commit de55727).
// 2026-12-19 (iteration 273, ~12 compiles): 83 unchanged (923 B, raw insdiff 28). Kept (same bytes): the query and the stage are the Car's own
// members (`&vec1464`, `vec1464.sphere`, `stageRef.stage`). Not kept: Extend arms as `mn.c += a` for all three axes (929 / 383: ax's hoisted sum
// becomes the original's `fld mn; fadd e`, but ay / az lose the hoisted e load), `mn.c = e.c + mn.c` / `a + mn.c` (identical to +=), `t = mn.c + t`
// (identical to the current 83: VC6 orders the hoisted sum's operands itself), a by-value per-component ExtendC(float, float&, float&) (called
// out of line: 919 / 473), `Vec3 mn` declared before ax (144) or before lo (158): the ax sum operand order is not declaration-keyed; the limit
// store after the erase through vec1464.limit (926 / 124: it sinks below the box copies, as does the _Last store); one `float t` for all
// arms (94: y / z load e before the sign word), a pointer-select arm `*p = a + *p` (896 / 482). Sibling: U40A850Prop::Fn 0x40a850 (not exact)
// has the same box-of-box block in the original (ax sum `fld mn; fadd e` hoisted, ay / az `fld e` before the test, the 0x11 store late).
// 2026-12-19 (iteration 274): the body is the Car's CarBody and its box the holder's SceneBounds (M2_Car / M2_Body / M2_Box retired; previous
// lines `M2_Car* v = (M2_Car*)this;`, `M2_Body* body = v->body;`, `const float* matrix = body->mat[0];`, `M2_Box* box = body->box;`,
// `Vec3 lo(*(Vec3*)box->lo);`, `Vec3 hi(*(Vec3*)box->hi);`, `const float* trans = body->pos;`: commit 893319e).
// 2026-12-20 (iteration 282, 2 compiles): the box axes as matrix rows. `Vec3 ax(body->local.Row(0))` with the float* matrix kept for the
// x87 block: 175 differing (raw insdiff 28 -> 118 lines). Kept: `matrix` typed as the SceneTransform (the asm loads the same pointer) and
// `matrix->Row(0..2)`: raw insdiff identical (923 / 83).
// 2026-12-22 (iteration 298, ~70 compiles): 83 -> 67 differing (923 B), raw insdiff 28 -> 14; x87check 0 regrouped, --resolve --hidden empty,
// ehcheck same structure. The x87 operand-order rule (NOTES 293 / 295) explains the extend block: the ax step's two arms merge into one hoisted
// sum (mx starts as mn), which the original loads mn first, while ay / az load the edge first. Kept: (1) Extend's arms as `corner = a + corner`
// (no t copy: an inline local outranks every field, so the old spelling loaded the edge first in the ax sum too); (2) ay / az scaled through
// Vec3::operator[] so their fields are never named in the body (inline-only fields rank above the named mn / mx: ay / az edge-first, while ax,
// named by its scaling before mn, loads mn first); (3) `Vec3 mn, mx;` with `mx = mn;` after the transform (the fld of the ax sum moves above
// the mx stores, as iteration 150 found); (4) `h += mn; sphere.center = h;`: same stores, but without them VC6 inlines std::copy inside the
// erase (920 B), consistent with an inline budget counted in inlined code (the plain-sum Extend is smaller). Measured: macro EXTEND (no inline) 920-926,
// Scale() for ay / az (y / z fields then rank above the scale: 931 / 920), ExtendFirst not needed. Left: (a) the ay-scaling schedule (add edx,0x14
// / lea / stores one slot off; declaration grid of 8 positions 67-103; redundant parentheses on the ax scaling move it (+1: 93, +3: 84) but not
// to the original: the scheduling-window lever, not reached), (b) the limit store: before the erase it sits above the _Destroy call, after
// the erase (any of 3 positions) it sinks to the end with the _Last store (90-95). Old lines in dated `#if 0` blocks (commit 10ee0b4).
// 2026-12-22 (iteration 304, scheduler rules, ~170 variants compiled): 67 unchanged. Both leftover hunks are scheduling. The original stores the limit
// after the erase call; written that way it lands at the end of our window (67 -> 90 differing), so the line stays before the call for now. VC6 schedules windows of 81 list entries (EH state markers and x87 copies count). Replays of the traced graph give the
// original's order when a window ends elsewhere. Tail: the window ends after {eax = end, its store, lea &sphere, the limit store, the loads of
// mn.x and mn.y}, with the lea before the limit store; our window ends at the epilogue. ay scaling: a window that ends at `fld st(0)` of ay[1],
// with trans's add after that fld, gives the first 7 of 11 instructions; ours ends at the same fld but already holds the add. Not found: which
// source gives those windows (statement orders, box setters, loops, h / centre spellings and the four declarations' places do not).
// 2026-12-22 (iteration 305, x87 copies, ~200 variants): 67 unchanged, none under the 14 differing lines. Tried to move the windows by x87 copies: the axis scale as a float or double local, a double cast, `v = v * d`
// and `v = d * v`; h and radius as single statements, Length(), a statement sum; the centre and box statements; each with the limit store before and after the erase.
```

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
inline void Scale(Vec3& v, float s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    h.x *= 0.5f;
    h.y *= 0.5f;
    h.z *= 0.5f;
    double r = sqrt(h.z * h.z + h.y * h.y + h.x * h.x);
```

## Notes moved from the source (2027-01-01)

### Extend

Adds the edge e to the lower or upper corner of the box, per component, by the sign bit of e.
Each arm is the plain sum `a + corner`: a copy (`t = a; t = t + corner`) would rank the edge first in every sum, also in
the ax step whose two arms VC6 merges into one hoisted sum; the original loads mn first there (NOTES-log.md, iteration 298).

### Car::CollectNearbyGeometry (0x4581f0)

Exact (923 bytes), one fakematch; the first scheduling window needs two more entries without code before ay[1]: h's EH
marker (declared with mn and mx) and one x87 copy, from the parentheses in the lo.y line.

### Car::CollectNearbyGeometry (0x4581f0), the lo.y line

fakematch: 2026-12-22 (iteration 309): `lo.y -= 1.5f;` with redundant parentheses. They leave one x87 copy entry in the scheduling
window, so that it ends at the fld before `ay[1] *=` as in the original (comment above).

### Car::CollectNearbyGeometry (0x4581f0), the query setup

The limit after the erase, sphere and box through the query's setters.
    q->hits.erase(q->hits.begin(), q->hits.end());
    q->limit = 0x11;
    nearbyQuery.SetSphere(&sphere);
The corners are Vec3 members, assigned here (through SetBox: 911 bytes).

## 2027-01-01 (tools/search.py, nothing replaced)

0x4581f0: 6,240 generated forms, none exact (926 bytes instead of 923 at best).

## Car::CollectNearbyGeometry 0x4581f0, 2027-01-01

4,100 written forms of the enlarged box, the scaled axes and the half extent without the parentheses: 25 bytes at best. The same variations of StageSign::Step
0x40a850 (4,000) give 1056 or more.
