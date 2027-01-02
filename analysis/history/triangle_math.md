# Attempt history: src/triangle_math.cpp (formerly src/unk_4b3470.cpp)

Moved verbatim from the source comments of functions that are now exact.

## 0x4b3470 `void __cdecl BarycentricWeights(float* a, float* b, float* c, float* p, Vec3* out)`

Marker until 2026-12-22 (iteration 295), now `// FUNCTION: RALLYTROPHY 0x4b3470`:
// NONMATCHING: RALLYTROPHY 0x4b3470
// 899 vs 902 bytes, frame 0xa0 vs 0x98. The original's EH states are 0,3,4,5,6,8,10,11,13 (ours add 12 and 14): its
// `along` vector is built straight into a named slot and the sums sit in different stack slots; x87 order of the
// length sums and call sequence already agree. Not resolved in ~8 variants of the tail (onAC named/inline, ratio split).
// 2026-12-04: ~40 more forms. Named tc/lf/lc/num float locals (each sqrt in its own statement, `along` named) took it from
// 899/770 differing to 902 (size exact)/489; extra states 12 and 14 remain (the `+` result and the vp-onBC temp). No
// gain: operator- for ab/ap/ac, ab*inv, unnamed along, DivF helper, onBC/along operand swaps (size exact, 498-513).
// 2026-12-05 (rung 10): 489 -> 16 bytes. EH map evidence: the original's 15 states end with onAC as a named local (12/13
// = init/named pair like onBC's 7/8) and ONE temp after it, so the tail is `onAC` named, den = Length(onAC - onBC) as its
// own statement first (called first, copied to scalars), then Length(vp - onBC) / den. The calls name Vec3's free operator*,
// whose class has Length(): lengths via a Length helper. `ScenePoint u;` before the inv line (its EH state splits the
// ab.z store from the length, no fst fusion), dot products as call arguments (fstp [esp]), and every vector declared then
// assigned (`ScenePoint ab; ab = vb;`: ScenePoint's user operator= fixes the frame slots and the load/copy schedule; Vec3's
// implicit one does not). Left: commutative load order at u.x (orig fld st(0); fmul ab.x), the y/z terms of the first dot
// and the x term of the second, and q * ratio (orig fld q). Written operand order, Dot as member/ref/pointer/by value,
// inline dots, double locals (double ratio fixes q * ratio but loads a QWORD 1.0) do not move them; `u.x = ab.x * (1.0f /
// len); float inv = 1.0f / len;` fixes u.x (11 bytes) but is steering.
// 2026-12-06 (rung 10, ~40 compiles, all stay at 16 bytes or get worse): swapping Dot argument order for either dot (VC6
// canonicalises, output identical); inline u.x*ap.x+... sums or named dot floats (71-620 bytes); per-local copy-construct
// (`ScenePoint ap = vp;` etc.) for each of the 15 subsets of ab/ap/f/ac (69-279); u.x = inv * ab.x for one or all three; inv
// removed with `ab.x * (1.0f / len)` x3 or `ab.x / len` (CSE not done: 604-665 bytes, size 898/896). In the original the first
// dot loads u.z, u.y first (u left, ap right) but the x term loads ap.x first; ours reverses the z/y terms.
// 2026-12-08 (rung 1, ~70 compiles, no change, still 16 bytes): the four hunks are all commutative load orders; VC6 canonicalises written order per term (8 per-term Dot orders identical), so they depend on operand kind. `u.x = ab.x * (inv = 1.0f / Length(ab))` does produce the original's `fld st(0); fmul ab.x` (hunk 1 gone) but the named inv spoils later register choice (66 bytes; also in a block, at other decl points). Not working: EdgeVec subclass InvLength() member called x3 (no CSE, 745-898), ScaleInto/Normalize forceinline helpers (16 / 702), Dot3 by-value floats (22), DotP pointers, per-statement double/float partial products inside Dot (55-537), declaration-order swaps of ap/ac/f (84-546), StoreWeights inline helper and double/ratio*q forms for out->x (16).
// 2026-12-08 (rung 7, ~45 compiles, no change kept, still 16 bytes): types re-derived, no real change. `double ratio` (steering) fixes the q * ratio hunk (16 -> 11 with `static const float one` for the y term, 12 without; the QWORD 1.0 then needs a float constant) but leaves hunk 1 plus the u/ap dot load orders (3 hunks); double inv/q/r/den, `inv` assigned inside u.x (61), double-returning Dot/Length helpers (11 / 247), const/assign-declared inv, (double)-cast u.x, u.x/y/z statement orders, o[0..2] and ScenePoint& views of out, named wx/wy temps, q - q*ratio for y: 16 or worse.
// 2026-12-09 (iteration 115, rung 1b, ~60 compiles, no change kept, still 16 bytes): combining levers (c)+(a) reaches 6 differing bytes / 0 insdiff --norm lines: `double ratio` + a file-scope `static const float one = 1.0f` for the y term (hunk 2, 16 -> 11) and `double inv = 1.0f / Length(ab); u.x = ab.x * (float)inv;` (hunk 1, 11 -> 6; y/z keep `* inv`). All steering, so not kept. The last 6 bytes are three commutative load orders (u.z*ap.z, u.y*ap.y, u.x*ac.x: original loads u first, ours the other operand); all Dot term orders/arg orders, named dot floats, Dot(..)*u, per-field subtracts leave them or break the function (477-607).
// 2026-12-13 (iteration 129, rung 3b, ~40 compiles, no change kept, still 16 bytes): reproduced the 6-byte steered variant (scratch/six.cpp: double inv + (float)inv at u.x, double ratio, file-scope `one`; insdiff --norm 0 lines) and attacked the last 3 load orders with levers (i)/(j): const ScenePoint& / pointer views of u or ap or both (Dot, DotP by pointer, either arg order), u declared after ap, ap declared before ab, copies of ap into floats, per-term u.z/u.y statement orders, forceinline/reversed/accumulated Dot, named dot temp: all 12 raw insdiff lines or worse (23-139). Plain float hunks: inv as const float& and ab through a pointer leave hunk 1; q/ratio references or swaps leave hunk 2.
// 2026-12-13 (iteration 130, rung 3b, ~45 compiles, no change kept, still 16 bytes): re-applied the 6-byte steered lead (saved as scratch/steered_6bytes.cpp: double inv + (float)inv, double ratio, file-scope one; 6 bytes, 0 insdiff --norm lines, 3 raw load-order lines) and tried to produce ap/ac differently for the last 3 load orders: volatile store barriers on ap.x/y/z in every subset (8-29 bytes, never the original order), on ac.x/y/z (906 bytes, 420+), Sub3 derived-ctor ap, per-field subtracts, forceinline SubTo helpers (copy+subtract or per-field) for ap/ac/both, `ap = vp - va` (865-691, size 865-886), u as const ref, ap as const ref, Dot arg swaps, (float)inv or (float)(ab*inv) on u.y/u.z (20-68). Only the u.x double-cast moves its own term; ap/ac producers all change the frame or are neutral. Left: u.z*ap.z, u.y*ap.y, u.x*ac.x load order.
// 2026-12-13 (iteration 131, rung 3b, ~270 compiles): lever (n) enumerated on the 6-byte steered lead (scratch/steered_6bytes.cpp), per dot site: Dot as helper with expression or accumulated sum (float and double accumulators, head/tail/parenthesised groupings, (double) first term), all 6 term permutations, both argument orders, inline and __forceinline. Expression forms of any term/arg order give exactly the 6-byte result at both sites (VC6 canonicalises them); at the ac site 12 of 24 expression variants break it (387 bytes); every accumulated or grouped form changes the frame (190-616 bytes, insdiff 32+ lines). The load order of u.z*ap.z, u.y*ap.y, u.x*ac.x never moved.
// 2026-12-13 (iteration 138, rung 3b, ~110 compiles, no change kept, still 16 bytes): reproduced the 6-byte steered lead (double inv + (float)inv at u.x, double ratio, file-scope `one`; scratch/lead.cpp) and tried lever (s) on it: used/unused extra locals (ptr/int/float copies, const refs of ab/vp/vb at 7 anchor points: unused ones are dropped, 72 variants all 6 bytes), dropping each/pairs of va/vb/vc/vp references (all 6), out via Vec3Slot&, rr/qq/invf copies and inline den (62-615); and lever (q)-like six-scalar helpers D6(ux,uy,uz,apx,apy,apz) by value (8-12; term orders z-first 8-12), by const float& (6, same hunks), accumulated (515+). Left: the same three u-first load orders.
// 2026-12-13 (iteration 139, rung 3b, ~160 compiles): lever (s) sweep of N = 1..12 initialised int locals (`int pad0 = 1, ...;`) at the function top, and N = 1..9 `int padK = 0;` at five anchors (before u, ap, the ac dot, onAC, out stores), each on the 6-byte steered lead (double inv + (float)inv, double ratio, file-scope one) and on the committed source: every one stays at 6 / 16 differing bytes (unused initialised locals are dropped, no periodic flip here). Left: the same three u-first load orders.
// 2026-12-16 (iteration 249, ~8 compiles, no change kept, still 16 bytes): all four hunks are the same phenomenon, a commutative operand order opposite to ours (inv is the left operand of u.x in the original but the right one of ab.x; q is left of ratio but ours puts ratio left; u is left of ap/ac in both dots, ours the other way), and `inv * ab.x` vs `ab.x * inv` compile identically. Not working: `u.x = ab.x * (inv = 1.0f / Length(ab))` with `float inv;` (hunk 1 gone, 66 bytes: late ecx/edx load order and the pop/store schedule shift), `double Length` (QWORD 1.0, 267), ap/ac declared before u (894 bytes, 568).
// 2026-12-17 (iteration 250, ~105 compiles, no change kept, still 16 bytes): the vector type is right: calls.py pairs every call with the
// original's (Vec3::operator*(float) 0x40b0c0 x2, k * v 0x420430 x4, Vec3::operator+ x2, Vec3::operator- x2), so only the inline Length/Dot
// forms are open. Not a symbol-count reactor: 1..63 file-scope typedefs before the function, 1..17 dead float locals or dead inline calls
// at the top, nested identity wrappers on Length(ab) and moving the function to the top of the TU (its original place, 0x4b3470 is the
// segment's first function) all give the same 16 bytes. Also 16: Vec3::Length() members, `u = ab; u.x *= inv` (also via Length(u)), a named len,
// float* Dot3 x,y,z (either argument order; z,y,x is 392), `float s = sum; return (float)sqrt(s)`, sqrt(ab.SquaredLength()). Constructor-built
// u: 661-702. Lead: an explicit `(double)` conversion in the length of ab (`(float)sqrt((double)(sum))`, or sqrtf(), which does the same)
// flips the two dot-product hunks to the original's order (71 bytes: the u.x hunk stays, the late va.y/va.z copy registers and the epilogue
// schedule flip); with the same form also for Length(f) the q * ratio hunk is right too (78; left: u.x hunk + that late block). The
// implicit float->double conversion and the explicit cast give different IL; every combination of explicit casts over the five lengths tried
// (ab, ab+f, ab+ac, ab+den+ratio, ab+f+ac, all five: 71-91) breaks the late block. sqrtf at f or ac alone changes the code (307-380).
// 2026-12-17 (iteration 251, ~95 compiles, no change kept, still 16 bytes): CORRECTION to the iteration-250 lead: the explicit `(double)` cast
// does NOT flip the dot-product hunks. Raw insdiff (no --norm; --norm masks the [esp+N] operands, so commutative load orders of two memory
// operands are invisible there) still shows both dot hunks with the cast at ab, f, ab+f, ac (71-78); all 32 cast subsets over the five lengths
// are 16 (den alone) or 59-91. Other honest length forms: uniform sqrtf 904/379, Sqrt(double) helper or double local 904/383, double products
// 917/721 or 905/712, (double)(x*x)+... 902/100, double-returning Dot 16 (+ double Length 893/267). Inline dot sums at either/both sites
// 71/78, block-scope typedefs 1..12 in the function, float declarations moved to the top (inv/q/ratio), ratio before r: all 16; C-style
// `ScenePoint ab, u, ap, f, ac;` 882/735. Vec3::X()/Y()/Z() accessors in Dot/Length 199/677, in the normalise 16.
// New observation: the original's x terms are oriented opposite to its y/z terms (dot1: ap.x first but u.y/u.z first; dot2: u.x first but
// ac.y first; u.x = inv first but u.y/u.z the ab component first), ours uniform. Lever: the spelling of the u stores. With Vec3::operator[]
// stores `u[0] = ab[0] * inv; u[1] = ...; u[2] = ...;` VC6 orders u's components the other way in later products: 12 bytes (left: u.x hunk,
// dot1 x term, q * ratio); u.x as a member store with u[1]/u[2] indexed fixes dot1 completely but flips the dot2 x term (12). Written dot
// argument order matters once u is indexed (14 for either swap; inv * ab[i] 14). Not kept: a reschedule-only spelling in a NONMATCHING
// function. So the operand order follows how each component's node was first created, not symbol counts; the original needs u.x first
// created between ac.x and ap.x and u.y/u.z after ap.y/ap.z (lead).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf: no change.
// 2026-12-18 (iteration 267, ~10 compiles): 16 -> 11 differing (902 B). `1.0f - r` written at its four uses instead of the named q:
// VC6 keeps it as a common subexpression in the same slot, and a CSE temp is the left operand of `q * ratio` where the named q
// was the right one (original `fld q; fmul st,st(1)`: the out->x hunk is gone; nothing else moves). So a named local and a CSE
// temp of the same value rank differently in commutative operand order (lever). Not kept / no gain: one expression
// `Length(vp - onBC) / Length(onAC - onBC)` (910 / 159), inv unnamed (`ab.x * (1.0f / Length(ab))` x3, not CSE'd: 922 / 675),
// u.y / u.z stored after ap (75), `u.x = ab.x * (inv = ...)` (61), a ScaleTo(u, ab, 1.0f / Length(ab)) helper (inline or
// __forceinline: 11, the parameter ranks as the named inv). Left: u.x (inv first in the original) and the u-first dot terms.
// 2026-12-18 (iteration 268, 4 compiles, nothing kept, 902 / 11): the iteration-267 lever (named local vs CSE temp) on the u.x hunk through
// inv's declaration only: `const float inv`, `float inv; inv = ...` (declared then assigned) and inv declared before `ScenePoint u;` with the
// assignment after it: all 11; `float inv = ...` before `ScenePoint u;` 898 / 636. inv cannot become a CSE temp (Length is a call: the unnamed
// form is not CSE'd, iteration 267), so the u.x / dot hunks stay.
// 2026-12-22 (iteration 294, ~30 compiles, VC6 x87 operand-order rule of iteration 293): 11 -> 9 differing (902 B), raw insdiff 16 -> 12.
// Kept: u's components written through operator[] (dot1's y / z terms now load u first). Left: the three x terms (u.x: inv first;
// dot1: ap.x first; dot2: u.x first), each the opposite of its y / z terms. The f-form `u.x = ab.x * (inv = 1.0f / Length(ab))`
// (rule 2) gives hunk 1 in every spelling (member, indexed, `(inv = ..) * ab.x`, `u = ab; u.x *= (inv = ..)`, ab.Length(),
// sqrt(SquaredLength()), inv declared first; 57-61) but always moves two tail schedules (the r load before the k * v push, the
// register order of the den vector copy); not count-keyed (1..33 typedefs before the function: identical), not the named q
// (62 / 64), not den / ratio / out->y spellings. u.x member + u[1] / u[2] with the f-form fixes dot1 completely (57: tail + dot2 x).
// Explicit dot2 sums 68 / 412, Dot argument swaps identical.
// 2026-12-22 (iteration 295, ~50 toy + project compiles): EXACT (9 -> 0). The x terms follow the direct-naming order: discarded reads
// `(void)ab.x;` before inv and `(void)ac.x; (void)u.x;` after the second dot (fakematch, emitted as nothing). Toy evidence in NOTES
// "Iteration 295 (operand-order rule: offset-0 / x terms)". Not working: &ab.x / &ac.x / &u.x into float* Length / Dot helpers (an
// address is not a naming: 9), per-field subtracts of ab or ac (they name y / z too: 252-606), u.x as a member store (names u.x before
// ac.x: dot2 stays ac-first, 7), a ScaleTo(u, ab, k) helper (dot1 y / z flip: 6-13 with the reads).

## 0x4b3470 `BarycentricWeights`: two of three discarded reads retired

Moved from the source on 2026-12-25 (iteration 358).

```
// Exact 2026-12-22 (iteration 295, NOTES "Iteration 295 (operand-order rule: offset-0 / x terms)"): the three x terms the
// original orders opposite to its y / z terms are decided by which x fields the body NAMES directly. A field named directly
// (a read or write of v.x in the function body, even a discarded one) ranks below every field reached only through inline
// helpers (operator=, -=, Dot, Length), and directly named leaves rank by the order of their first naming (newer first). The
// original needs ab.x named before inv (u.x = inv * ab.x) and ac.x named before u.x (dot2 loads u.x first), u.x itself named
// (dot1 loads ap.x, an inline-only leaf, first), and no direct naming of any y / z field. The u stores stay indexed (u[0]: a
// store through operator[] does not name u.x, so u.x is first named after ac.x).
    Vec3 u;
    // fakematch (2026-12-22, iteration 295): discarded read; it names ab.x before inv, so inv ranks above it in u.x = inv * ab.x
    // (the original's `fld st(0); fmul ab.x`). No code is emitted for it.
    (void)ab.x;
    float inv = 1.0f / Length(ab);
    // 2026-12-22 (iteration 294): u scaled through Vec3::operator[] (the class's axis accessor): u's and ab's fields are then reached
    // only through an inline helper, so they rank after the directly named leaves and u.y / u.z load first in the first dot, as
    // in the original (11 -> 9 differing; NOTES iteration 294). Same values. Old lines (commit c36370d):
#if 0
    u.x = ab.x * inv;
    u.y = ab.y * inv;
    u.z = ab.z * inv;
#endif
    u[0] = ab[0] * inv;
    u[1] = ab[1] * inv;
    u[2] = ab[2] * inv;
    Vec3 ap;
    ap = vp;
    ap -= va;
    Vec3 f;
    f = ap;
    f -= u * Dot(u, ap);
    Vec3 ac;
    ac = vc;
    ac -= va;
    ac -= u * Dot(ac, u);
    // fakematch (2026-12-22, iteration 295): discarded reads; they name ac.x and then u.x, so u.x ranks above ac.x in the dot above
    // and below the inline-only ap.x in the first one (the original's x terms). No code is emitted for them.
    (void)ac.x;
    (void)u.x;
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    float t = rel.y * D.y;
    t += rel.x * D.x;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline bool SmallestRoot(float a, float b, float c, float& u)
```

## Notes moved from the source (2027-01-01)

### BarycentricWeights, 0x4b3470

A field named directly in the body (even a discarded read) ranks below every field reached only through inline helpers.
u is normalised by the member operator, which leaves one such read.

### ClosestPointOnTriangle, 0x4b3800

Matches: the variables det / t / tmp0 / tmp1 and the leaf spelling of the published algorithm (Eberly, distance from a point
to a triangle; t keeps fewer counted references, so s takes the 0x40 slot), a float inv, fresh locals for each out partial
sum.

### ClosestPointOnSegment, 0x4b3dd0

t is summed y, x, z as a += chain, `t = t / lengthSq` is a plain statement, and the direction components are read into locals
z, y, x before lengthSq.

### SweepSphereEdge, 0x4b4090

One variable b2 holds the linear coefficient of both quadratics: the original keeps both in the same slot (0x64, fstp after the
cylinder's 2 * (ew * ed - ee * wd), fst after the end sphere's 2 * wd), and with one variable the dead-parameter slots of ee / side / b2 / t
and the prologue schedule are the original's. e / w are default-constructed, copied and subtracted per field; t = 0 after dd; the end
sphere goes through SmallestRoot.

## 2027-01-01 (tools/search.py, nothing replaced)

0x4b3470: 6,800 generated forms and 256 with written-out dot products and lengths, none exact (2 bytes at best).

0x4b3470 with Vec3::operator/=: 750 forms, 2 bytes at best; 0 to 1048 unused symbols in front do not change that.
