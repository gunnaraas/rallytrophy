# Attempt history: src/stage_animals.cpp (formerly src/unk_416f30.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x417430 `void PropStage::Reset()`

2026-12-04: matched by writing the 0x1378 centre through a Vec3 view (cx/cy/cz are adjacent floats); the cy store then schedules before the ptrs load.

## 0x417e60 `int PropStage::NearSphere(const float* p, float r)`

2026-12-06 rung 10: exact. ScenePoint declared then assigned and `d -= centre` (as BoundsNode::Split's ext) gives the
x fld from p and y/z dword copies; naming the squared length (`float sq = d.SquaredLength();`) keeps the dead dz store.
Old history:
Was: 124 vs 120 bytes: original loads p->x straight and copies y/z through int stack temps and spills dz; we int-copy x as well. Tried Vec3, POD copies, float locals (about 12 variants).
2026-12-03: 2-float struct copy of y,z gives 116 bytes but 13 insns differ (worse); dz store `fst [esp+8]` is dead and gets eliminated by every dead-store form tried.
2026-12-03 (overnight loop): ~27 more variants (x read from p[0] + {y,z} struct, 3-float struct, int copies, union/array/pointer-aliased dz stores, q.y = dz): 2-float struct = 116 bytes/13 insns; 3-float struct re-adds the x copy (126); only a volatile dz store reaches 120 bytes (28 differing, fakematch, not exact so not kept). Original frame has 3 slots with dz spilled into the y slot.

## 0x418370 `int BoundsNode::PartitionAxis(int axis, const TriMesh* mesh)`

Was: 187 vs 189 bytes (now 189, 8 differing bytes), 14 insns differ (was 188, 68): original reads max/min as axis*4 offsets (shared lea) and runs the loop as guarded do-while with n and tris spilled. Tried do-while, hoisted tris/count, ushort shift local.
2026-12-03: guarded index loop (`if (i > 0)` around `for (j < i)`), `int idx`, `Tri* tris` hoisted before the guard, int shift
give the original's body and spill layout; left: original loads indices into ecx and copies to edi/esi (+2 bytes), count/shift swap edx/eax. ~250 variants.
2026-12-04 loop: declaring `short* src = indices;` BEFORE `short* dst = indices;` closed the size gap (187 -> 189, 126 -> 18 differing bytes); all 120 orderings of the five top locals tried, none beat 18 (edx/eax swap and edi/esi copy order remain).
2026-12-04 i2: counted loop `for (int j = 0; left; left--, j++)` with `int left = i;` fixed the edx/eax swap (18 -> 8 differing bytes); left: `mov edi,ecx` sits after `and ebx,0xffff` in the original (~60 more variants).
2026-12-04 rung 10: exact. No hand-walked pointers at all: one `short* idxs = indices;` and a plain swap of idxs[j] with idxs[n]
(VC6 strength-reduces both into the esi/edi pointers itself and then copies them after the hoisted `and ebx,0xffff`).

## 0x418430 `bool BoundsNode::Split(const TriMesh* mesh)`

Matched 2026-12-03: early `return false` first (separate xor al,al tails), `while (1)` with plain ++/compares, and
ScenePoint ext declared then assigned (`ext = max; ext -= min;`: x subtract first, y/z dword-copied) with `axis = 1` before `ext.x = ext.y`.

## 0x418220 `typedef void Generated_418220();`

SYMBOL: ?_Construct@std@@YAXPAUStageProp@@ABU2@@Z
std::_Construct(StageProp*, const StageProp&): placement copy through the implicit copy constructor.
Was: hand ConstructProp (field-wise copy under `if (dst)`), exact; the real template instance is also exact (2026-12-06).

## 0x418270 `typedef void Generated_418270();`

SYMBOL: ??4StageProp@@QAEAAU0@ABU0@@Z
StageProp's implicit operator= (ScenePoint::operator= inlined, then the length/checkpoint/flag tail).
Was: hand body (`int f = src->flag; *(int*)&v[7] = ...; flag = f;`), exact; the generated one is also exact (2026-12-06).

## 0x417ee0 `std::vector<StageProp>::insert`

std::vector<StageProp>::insert(iterator, size_type, const StageProp&), the real VC6 template instance (Load's
push_back calls it out of line), as for S10Elem at 0x416a40. 766 vs 818 bytes, 419 differing: the call pattern
N C C C D F C C C = is right (op= inlined in the branch-2 fill and copy_backward, called in the last fill), but VC6 will not
inline ScenePoint::operator= inside the inlined StageProp::operator= (two calls per site; the original copies
seven floats singly there), and M/last swap esi/edi as before.
2026-12-06 rung 10: replaced the PropVec::Ins hand twin (804 bytes, 391 differing) by the real template: the
element StageProp = {ScenePoint a, b; float length; int checkpoint; int flag} with implicit copy/assign/dtor
makes _Construct 0x418220 and the implicit operator= 0x418270 exact as generated code. Measured (~250 compiles):
an op= of 9 scalar statements (flat or through a.x..) is called in the branch-2 fill and copy_backward and inlined
in the last fill; 7 statements: called only in the branch-2 fill; 5 statements (POD Pt) inline all three; nested Pt::operator= is inlined only
with a 1-statement body (memcpy: right call pattern, but pointer-temp copies and op= 73 bytes); inline_depth
pragmas, dtor/ctor/void-return variants change nothing. Next: what makes c2 inline a 3-statement
ScenePoint::operator= at depth 3 here (S10Elem's memcpy operator= inlines at that depth).
Old history (PropVec::Ins hand twin):
Was SYMBOL: ?Ins@PropVec@@QAEXPAUStageProp@@IABU2@@Z
Layout twin of std::vector<StageProp>: 0x417ee0 is its insert(pos, n, x), emitted out of line (the loader
calls it), with _Construct (0x418220) and the per-element _Destroy (empty, folded to 0x402c90) as calls.
allocator.destroy(p): a thiscall on the element that the linker folded into the empty function 0x402c90.
The in-class body of StageProp::operator= (inlined at two of the three copy loops).
Was: 797 vs 818 bytes: the three branches, calls and loops are in place. Open: M lives in esi (ours edi, swapped with
last), and the two inlined element copies address the element from +0x14 (ours +0x8); a plain-order copy helper
and a derived operator= twin did not change that.
Tried 2026-10-30 night: cached last/M locals, M-first compares, int-typed/reordered/by-reference CopyProp bodies, P+M hoist, else-without-guard; none moved M/last registers or the +0x14 element base (int copies and reversed order made it worse); 3rd-loop lea base still differs.
Tried 2026-11-01 re-pass (baseline 132 insns differ): S10Vec volatile first, self-pointer last, volatile M/X, sz local, M-first cmp, raw/ref/local-src/hoisted-flag/reversed/indexed copy loops, *F=X in last loop; best 99-103 only by changing byte count or structure (rejected); register swap M/last and the +0x14 copy base unchanged.
Tried 2026-11-11: the real std::vector<T>::insert instance (as for 0x416a40) with a twin element type. It needs
operator= inlined at two sites and called at the third (true with 6-7 copy statements, e.g. one 3- or 4-float
sub-struct plus single floats; 9 single copies give two calls, two sub-structs none) and the element anchored at
+0x14 (4-float sub-struct first). Best layouts still swap M and last (esi/edi), the same residual as this body.
2026-11-13 pass: third branch reads `last` once into a local (Oe, as the STL's _Oend): M/last swap fixed, 132 -> 94 insns differ, 797 -> 804 bytes. Left: third-loop copy_backward element copy (original biases pointers at +0x14, 5 insns less) and the P+M fill loop.
Follow-up: the original calls operator= only at the last of its three sites (calls N C C C D F C C C =). Nine single
copies (the layout its _Construct/operator= helpers show) give calls at both fill sites here; {3-float, 2-float
sub-structs + singles} gives the original's pattern but different copy code. Not moved by: how the instance is
forced (address-of, push_back, insert, resize), earlier fill/copy_backward/operator= uses, ten operator= shapes.
2026-11-20 (agent, ~33 compiles, not merged): real std::vector<Elem>::insert instance again. Only the element
`struct { P4 a; float v[3]; Pr pr; }` (P4 = float[4], Pr = {float; int}; 36 bytes) with
`operator=(o) { a = o.a; v[0..2] singly; pr = o.pr; }` gives the original's call pattern (N C C C D F C C C =,
operator= out of line at the last site only) and the +0x14 element base, but 830 bytes / 423 differing: its inlined
copy moves P4 through a pointer temp where the original loads the int pair first, then seven single floats. Nine
singles: 2 calls (754); implicit operator=: rep movs (714). A compiled predecessor or moving the instance changes
nothing for any shape. Next: an operator= spelling as cheap as that one that copies seven singles.

## 0x417540 Stage::UpdateAnimal (exact 2026-12-23, iteration 315)

Attempt history (moved here 2026-12-23, iteration 315, when the function went exact):

```
// 2026-12-22 (iteration 312): 496 -> 7 differing (2332 of 2332 bytes), x87check 62/62, 0 differ. Stage::GetReplayMode() at every read
// (the compare then takes a register operand while webs are coloured: weight 0 for the constant 1, immediates as the original);
// obj->local.Row(n) at every row use. Open: two load orders only: local30 against r->a.x, and the zero store of animalDir.y against
// the y subtract (moving `animalDir.y = 0` after the difference stays refused: it reads as another result).
// LEAD, not merged: `animalDir.y = 0.0f` after `animalPhase = 0.0f` leaves only the first pair. It is probably the author's line (flatten the direction), undone by /Oa in the original
// binary, where y ends as r->b.y - r->a.y; to be merged, with that said beside it, only if the function goes exact. Traced (1073af90) for the first pair: both loads have height 203; r->a.x
// has 5 successors, three of them the stores of up[] (a pointer of unknown target against a local whose address is taken), local30's load 3: the original has at least 2 fewer or
// 2 more. up as Vec3 / RawVec3 / AVec / const, at 9 places, and 40 orders of the block: none.
// 2026-12-22 (iteration 311): 629 -> 496 differing (2329 of 2332 bytes), x87check 0 events differ. Open: (a) the constant 1 has two
// references (animalActive = 1, replayMode == 1), weight 1, so it takes edi (`@C` web from v1, allowed 8 only); the original uses the
// immediate at both, i.e. one reference / weight 0 there; (b) local30 and r->a.x load order (scheduler priority: 6 successors against 3);
// (c) the y / z loads of the two animalSide copies and fst against fstp / fld in the ov normalise.
// Tried 2026-10-30 night: int tests for rec[8], <=0 / !(<) guards, d > inner, dz*dz+dx*dx order (423->410), off, int idx, car decl position; original keeps idx in ebx and i in edi with no record-pointer strength reduction, ours spills idx and hoists edi, so the whole register map and frame (0x90 vs 0xa0) differ.
// Tried 2026-11-01 re-pass: spill of r2, int/unsigned i, px/pz load order and int-copy, local decl orders (car/idx/local30), indexed record pointer, Bal(1) sweep 1-10 at start (no effect, nothing inlined differently); all stay 409-413 insns differ (410 base) since the original has no hoisted record pointer and a different lo/hi/trace store order.
// 2026-11-13 pass: record loop via a vector-style V24::size() (first==0?0:last-first) fixes the register map (idx ebx, i edi, no hoisted base); r[2] read via int copy, DIR copied member-wise, local30 declared in the block, r0 pointer for the rec[8] test: 396 -> 369 insns differ, 2267 -> 2292 bytes. Left: floor/ph (original keeps a float ph temp, ours a double temp), dv/POS copies, x87 order in Length.
// 2256 vs 2332 bytes; the nine calls and the cleanup states (0, 3, 5, 8 stored; nine Vec3-like locals in the
// original's order: dv, lo, hi, sphere, a, b, n1, n2, down) match, and the record lerp / box / sample points are
// vector operations as in the original. Left: register allocation (the original keeps the record pointer in edi
// and the trace in edi later) and the frame layout.
// 2026-11-16 pass: POS/DIR/dv/lo/hi/sph copies as int-bit stores, dv -= POS, `a += Scale()`/`b += Scale()` (reads the returned pointer), rand compare flipped: 369 -> 297 insns differ, 2292 -> 2346 bytes (orig 2332).
// 2026-11-17 pass: plain float ph local instead of the dt alias (297 -> 295 insns). No effect: sph/box store order, helper for box updates, trace pointer forms. Original floors the unrounded st0 and keeps ph as a real float slot ([ebp+0x10], fst); ours spills a double temp (frame +8); floor-first (ae) gives 2333 bytes but 314 insns.
// 2026-11-17 pass 2: `int local30;` declared bare, `local30 = 0;` only in the else arm (ref-count slot order): 295 -> 279 insns, 2346 -> 2337 bytes. No effect: ph as inline Frac helper / address-taken / dt alias / `f=ph=expr` forms (all keep the double temp), px/pz/pz2 hoisted, car/local30 decl order, extra car refs.
// 2026-12-06 (vector sweep, not kept): V24 as std::vector<E24> (size() only) is byte-identical (1961); also indexing the records through vec[i] / E24& / vec.first[i] instead of F(0x13ac)+off: 1961 -> 1990, 2337 -> 2342 bytes.
// 2026-12-06 rung 10 (not kept, ~35 compiles): the original (and 1.00) store local30 = 0 right after `xor edi,edi` before the mode test, so `int local30 = 0;` at block top fixes hunk 1 (1961 -> 1901 bytes) but grows to 2346 bytes / 475 insns (base 2337 / 460); `float best = r2; best *= DAT_004e1330;` fixes the fld/fmul order of best (-6 insns); Length() as `(a*a + b*b) + c*c` -2. No effect: REC as typed E24 index, record test via r/r0/inline, px/pz as AVec POD copy (px/pz live in the n2 slots in the original, frame 0x90 vs ours 0x98), decl order of px/pz/r2/best/off, p inside the if, zero-store chain. Moving the 0x139c/0x13a0/0x1394 zero stores after the DIR copy matches the store order (460 -> 454) but would change DIR.y semantics: the original loads y before the zero store.
// 2026-12-08 iteration 92 (struct pass, ~62 compiles, insdiff --norm 462 -> 410, 2337 -> 2342 bytes, orig 2332): `int local30 = 0;` at block top; `F(0x13a0) = F(0x13a0) - (float)floor(F(0x13a0))` after the phase add (gives the real float ph slot [ebp+0x10] with fst/fst and the unrounded floor argument, -36 insns); `if (r[6] < f5)` without the f4 temp (-14); trace->sphere stored as F(0x13e4); `i++, off += 0x24` in the for header (-4); p declared inside the record test. No effect: moving the 1374/13ec compare (CSE of the constant 1 into edi remains: `!(F(0x13ec)-1)` or a bool store hides it, -12, steering not kept), local30 decl positions, sph store order, car as repeated expression (worse), Length() forms, f4 <= / > rate branch (compiler normalises), r0 index forms. Left: car/local30/px slots (original car lowest at ebp-0x90, ours frame 0x98), DIR copy via eax pointer, tail lo/hi/sphere schedule, POS.z += operand order. (Merge review 2026-12-08: `trace->sphere = &sph` kept typed instead of the raw F(0x13e4) store, and the compare written `r[6] < f5` (the agent's `!(f5 <= r[6])` differs for NaN); both cost nothing: 2339 bytes, insdiff --norm 410.)
// 2026-12-09 iteration 117 rung 2b (~48 compiles, insdiff --norm 380 -> 290, 2339 -> 2345 bytes, orig 2332): kept: obj+0x14..0x1c position copied as int bits (380 -> 360; an AVec copy from POS re-bases the whole function, 2248 bytes/553), ov/o2 pointers declared inside each branch so their lea is just in time (360 -> 306), o2 copied as ints (neutral), zero stores 139c/13a0 moved after the DIR statement (2349 -> 2345), lerp split as `(1-f4)*F238; rate += f4*F234` (-4), rate = F234/F238 as int-bit copies (-12). No effect: DIR via pointer/chained operator=/DirOf() helper (copy gets fused, 2311 bytes, or unchanged), call fence on hi.z / sph.r (float& accessors, At(), AddZ member, hi += AVec: lea edi,[esi+0x13b8] and the Erase argument loads still hoist into the lo/hi x87 chain), sph x/y/z stores after hi, `f4 <= F244` / `F244 >= f4` / `!(f4 > F244)` (VC6 normalises, lerp stays first and compares F244 against f4), off+0x20 / BYTE* record test. Left: lea/Erase hoist (+62/-53 bytes), DIR copy through eax from the first store, loop head registers, volatile members not tried (no member is reloaded where ours caches).
// Merge review 2026-12-09: the int-bit copies of rate and of the obj+0x14..0x1c position (380 -> 290 with them) are type
// puns (steering) and were NOT merged; the natural part (ov/o2 scoped per branch, the 0x139c/0x13a0 zero stores after
// the DIR copy, the split lerp) is merged: 2345 bytes, insdiff --norm 380 -> 320 lines.
// 2026-12-13 (iteration 130, rung 3b, ~52 compiles, insdiff --norm 535 -> 525 lines, 2345 -> 2339 bytes, orig 2332, 55 hunks vs 57): kept (natural): plain float ph local `ph = F13a0 + (...)/F234; F13a0 = ph - floor(ph)` (-6 bytes, +8 lines alone), record pointer r loaded after the time store (-4 lines), `float up[3] = {0,1,0}` declared before the 0x1394 zero store (-14 lines). Steered variant (scratch/steered.cpp, 512 lines, size unchanged): Erase(first, *(void* volatile*)&last) and a volatile store of hi.z keep the lea/arg loads behind the x87 chain and put the sph int stores right before the call, but the EH state store and sph store order still differ. No effect: px/py/pz decl permutations, REC via E24 indexing, lerp reorderings, DIR memberwise (2345) / r3-r0 subtract (2325 bytes, 541 lines, different code), POS += as scalar adds (2333 bytes but 563 lines), up[] positions. Left: Erase lea/arg hoist (+62/-53), AnimCross/DIR copy (+26/-36), POS.z += operand order.
// Merge review 2026-12-13: merged all three (2345 -> 2339 bytes, insdiff --norm 320 -> 307 by the merger's count; 312 without ph).
// ph checked against the original: it also keeps the sum on the FPU, stores it to a float temp and passes the unrounded
// value to floor; it additionally stores the sum to the member before the call (overwritten after it), which ph lacks.
// 2026-12-13 (iteration 137, rung 3b, ~6 compiles): the file-local AnimCross block replaced by the shared X87Cross(o, a, b) (output first) at both call kinds (record cross, obj cross x2): insdiff --norm 525 -> 501 lines, size unchanged (2339, 1862 differing bytes). No effect: o2/ov declaration order swapped (503), o3 local for the output (501). Left: same as it.130 (Erase lea/arg hoist, DIR copy, POS.z += order, obj+0x14 int-bit copy at the tail which is a pun and not kept).
// 2026-12-14 (iteration 149, rung 3b, ~38 compiles, no change kept: 2339 bytes, insdiff --norm 501): no effect (identical 501): r0 index forms (idx*0x24+base, int r0, flag temp), flag-test address spellings in the scan loop, px/pz decl order, extra initialised locals (lever s, 1-3), F244 compare spellings (VC6 normalises), trace pointer after Erase args, trace->mode/sphere store position, rate store after dv.z, dv.z/hi/lo statement order. Worse: r instead of r0 (510), REC(idx)[8] float test (539), `rate`/`f4` as double (523), e244 local/reference (507/515), `trace->lo = lo` struct copies (539), b2 inlined (519), rate as int copy (520), member-first ph forms: `F13a0 = ph = ...` adds the original's pre-floor member store but +12 bytes (2351, 504), `F13a0 += ...` (511). Left unchanged: original keeps rate in an int-copied slot and dv at ebp-0x44 (ours -0x40), compares `fld f4; fcomp F244` (ours reversed), Erase lea/arg hoist, DIR copy via lea eax.
// 2026-12-14 (iteration 161, rung 3b, ~35 compiles, insdiff --norm 501 -> 469 lines, 2339 bytes unchanged, orig 2332, 1862 -> 1861 differing): kept (natural): `AnimSphere sph;` declared at its first use after the lo/hi arithmetic (EH state 3 store now lands right before the Erase call as in the original, 501 -> 481), and `AnimVec down(0, DAT*DAT, 0)` built by a Vec3(x,y,z) constructor so its stores precede the state-8 store (481 -> 469). Steered variant not kept: SetColour(*(float*)&F(0x13a0, int)) gives the original's `mov eax,[mem]; push eax` argument (469 -> 458, 2336 bytes) but mixes int/float spellings of one member. No effect or worse: sph store order r,y,z,x; `AVec* dir` local for the DIR copy (copy fuses, 2316 bytes, 505 lines); a/b both copied before the y adds (524); up declared before `DIR *=` or before the cross (475); AVec up; down.x = down.z = 0; f4 <= F244 branch order (VC6 normalises); px/pz decl swap (px/pz still take a fresh slot: frame 0x9c vs 0x90, the original shares them with n2); float stores for the 0x139c/0x13a0 zeros (495); o2 as three float stores (463 lines but +8 bytes: fld/fstp instead of int copies); obj+0x14 as AVec copy from POS (2245 bytes, re-bases). Left: frame layout (px/pz slots, a/b rank, down vs n1/lo rank), Erase lea/arg hoist, DIR copy through eax, mov edi,1 CSE, SetColour argument load.
// 2026-12-15 (iteration 243, ~60 compiles): 2334 -> 2338 bytes (orig 2332), 1802 -> 1548 differing; frame 0x9c -> 0x90 and EH states 0-3, 8 at the original's slots. Kept (natural): the player position and the record point read as 12-byte AVec copies `pp` / `q` (member-wise, so VC6 drops the dead y / x,y stores; a float local cannot reuse a 12-byte slot, these share n2's and down's slots as in the original: frame 0x9c -> 0x94 -> 0x90); dv built by an AnimVec(const Vec3&) ctor from the car body's position (state 0 store after the copy, x forwarded into the subtract: exact block); lo = POS; hi = POS; then the box arithmetic with `lo.x -= ..` before `rad` (exact block, Erase args as the original); sph from POS members; `SV->trace.sphere` through this (the original stores it via esi); a = POS; b = POS; before both y adds (a/b slots and the forwarded a.y exact); `if (f4 <= fade) rate = speedB; else lerp` (the original's block order); `w13a0 += ..; w13a0 -= floor(w13a0)`; AVec::Length as one expression (fsqrt before the pops); 1023.0f as a literal (fld limScale first; the DAT is a pool constant); dir an AnimVec member; obj typed (ModelObject: boundsA.a.z / b.z, local.m rows, position); ov / o2 as AVec*. No effect / worse: DIR via AnimVec& / AVec& / AVec* / chained / SetUnitDir forceinline helper (copy fuses or re-bases, 1547-2008), dir.y zero after the subtract (same bytes but zeroes y in our build: behaviour change, not kept), Normalize() member (1620), ov Length() (1550, fuses), *(AVec*)obj->position = POS and POS = r3 block copies (re-base, 1587-1607), pos as AnimVec member, ph as `ph = w += ..` (fst member/ph swapped, 1563) or `w = ph = ..` (1531 at the time), hi.y = rad + hi.y / operator+= as v.x + x (VC6 normalises), sph store order, ms += dt, `up` declared before the cross (1550). Names: n1 / n2 / down renamed frontNormal / backNormal / ray (the three 12-byte locals tie in weight and VC6 breaks the tie by name, NOTES iteration 70; na/nb, front/back, hitA/hitB, normalFront/normalBack and down/drop/probe kept a swap): every frame slot now equals the original's (ehcheck --nonmatching: no [frame] hint left). Left: DIR / ov copies store x direct before the lea, ph fst order, POS += r0 operand order, register choices in the scan loop / mode-2 path / ms update. Car is incomplete in this TU (include/unk_45e480.h clashes with unk_4af950.h / unk_4843e0.h here), so `car` stays an int with the +0x24 body offset.
// 2026-12-15 (iteration 244, ~25 compiles): 2338 bytes (orig 2332), 1548 -> 1547 differing, insdiff --norm 431 -> 426. Kept: `car` is the real Car
// (include/unk_45e480.h now includes here; the body is Car::body: byte-identical, the +0x24 offset is gone); w139c / w13a0 plain floats instead of the
// AnimWord int/float union (the POS += y operand order became the original's); dir.y zeroed as 0.0f, cur assigned without the pun, REC(i) as a typed
// index (all three byte-identical). No effect: vec1384 as AnimVec; AVec operator+= as `x = x + v.x` or declared before -=; ph as `float ph = ..;
// w = ph; w = ph - floor(ph)` or `w = ph = ..` (all three spellings give the same fstp / int copy / fld instead of fst ph; fst w); 1, 2, 3, 5 block-scope
// typedefs at the top (no tie); `mode == 1u` (edi = 1 CSE stays). Worse: `up` declared after `active = 1` (1550 / 437); DIR copy through an AnimVec*
// (the copy fuses into the subtract: 2318 B / 1528 / 420, the original stores and reloads) or AVec* / `(AVec&)DIR =` (2350 B / 1966); pos copied from
// r[3..5] as floats (flips the y += order back: 1548 / 431). Left: DIR / ov copies store x before the lea, ph int copy (the +6 bytes), POS += x order,
// edi = 1 CSE, scan-loop base+off CSE, register choices in the mode-2 path.
// 2026-12-16 (iteration 248, ph block, ~25 compiles): 2338 -> 2332 bytes (= original), 1547 -> 1478 differing, insdiff --norm 241 -> 227. Kept (tagged fakematch at the site): `float step = ..; float ph = w + step; w += step; w = ph - floor(w);` gives the original's `fst ph; fst member; fstp qword; call floor; fsubr ph` (the second sum CSEs to the first, so the value stays on the x87 stack for the floor argument and the member store is `fst`). Same code with the sum written out twice instead of `step` (227). No effect (241, `fstp ph; int copy; fld ph`): `*pw` through a `float*` (245), `*(float*)&w` forms, `w -= floor(w)` after `ph = w + step` alone, `w = ph; w = ph - floor(ph)`, `w = ph; w = ph - floor(w)`, `double fl = floor(w = ph)`. Worse/other: `ph = w + e; w = ph - floor(ph)` with no member pre-store (228: fst ph; fstp w; fld ph), `w += e; float ph = w; w = ph - floor(ph)` (229: fst member before fst ph, order swapped), `w = (ph = ..) - floor(ph)` (235: fld st(0); fstp ph).
// 2026-12-16 (iteration 248): POS += r0 operand order, 3 more spellings (all 233, worse than 227): `POS.x = r[0] + POS.x; POS.y += ..`, `POS.k = POS.k + r[k]` x3, `POS.k += r[k]` x3 (scalar statements instead of AVec::operator+=). Left: DIR / ov copies store x before the lea, edi = 1 CSE, scan-loop base+off CSE, register choices.
// 2026-12-16 (iteration 248 merge): the redundant-second-sum form above was NOT merged — steering is allowed only in exact functions; it is recorded as the lead that reaches the original size (keep it in mind if the rest of the function goes exact).
// 2026-12-17 (iteration 255, ~90 compiles): 2338 -> 2332 bytes (= original), 1547 -> 1480 differing, raw insdiff 307 -> 293 lines, 156 -> 148 insns. Kept (natural): `w13a0 -= floorf(w13a0)` (math.h's float floor, one inline level: VC6 keeps the sum on the x87 stack, `fst ph; fst w13a0; fstp qword; call floor; fsubr ph` exactly as the original; `floor(float)` is the C++ overload that calls floorf, a second inline level that spills and int-copies the sum; this replaces iteration 248's redundant-second-sum fakematch); `(frontNormal.y + backNormal.y)` (fld backNormal.y; fadd frontNormal.y as the original); the ov normalise as `*ov *= 1 / ov->Length()` (identical bytes, the original's fld z/y/x reloads are AVec::Length). No effect / worse: `floor((double)w)` and `(float)(w - floor((double)w))` (1547 / 1996), `w = w - floor(w)` (2328 B, 1997), `ph = w + e; w = ph; w = ph - floor((double)ph)` (1547); POS += as scalar statements in four spellings (2344 B, 159 insns: r reloaded) and AVec::operator+= as `x = v.x + x` (identical: VC6 normalises; after floorf the x and y adds load r first, the original POS first); ov / o2 as AnimVec* (identical or 2340 B); `up` declared after `active = 1` (155 insns), DIR through an `AnimVec& dir` reference with dir.y zeroed through SV or the reference, with and without that `up` move (2303-2312 B: the copy fuses into the subtract); `float len = ov->Length()` (identical); reorder.py over the DIR block (no reorderable change) and the tail (lo.z / hi.y swap: 147 insns but 1583 bytes, not kept). Left: pos / ms / DIR scheduling (the original loads local30 first and stores ms before pos.y, so eax is free for the `lea eax,[esi+0x1390]` before the first dir store; ours stores dir.x through [esi+0x1390]), edi = 1 CSE, register rotation (ms update ebx/edi, lo/hi int copies eax/ecx/edx shifted by one), scan-loop base+off CSE, POS += x / y operand order, ov copy via an extra edx copy and fst z instead of fstp / fld.
// 2026-12-17 (iteration 261): PropPath (Stage::Load's path string, same TU) given <xstring>'s destructor shape through the shared XStringRep: this function unchanged (2332 B, 1480 differing, raw insdiff identical); it has no string, so the iteration-260 append lever has nothing to act on here.
// 2026-12-18 (iteration 271): named UpdateAnimal (previous line `void Stage::FUN_00417540(Player* player, int time, int dt)`: commit da8e196). Evidence:
// Stage::Load 0x416f30 loads models/animal_run.bmf into owned13a4 (the MeshSet this function animates with Interp) and the path
// records of data/stage<N>.apf it walks; the speeds / distances it reads are the stage ini's AnimalSpeed (0x234, two values),
// AnimalAnimationSpeed (0x23c), AnimalActivateDistance (0x240), AnimalScareDistance (0x244) and AnimalPropability (0x248)
// (StageConfigLoader::LoadConfig 0x411600, include/unk_411600.h); the spawn log at 0x13ec.. is the replay data (mode 1 records
// (record, time) pairs, mode 2 plays them back; Stage::SetReplayMode / Save). Called by ReplayRace::Update and GhostRace::Update.
// 2026-12-18 (iteration 271): the AnimStageView members are named after the stage ini keys and the replay log (see the view); every
// `SV->` use below follows (previous names speedA / speedB / phaseScale / radius / fade / limScale / cur / ms / w139c / w13a0 / vec1384 /
// recs / mode / histCount / histCursor / hist: commit da8e196).
// 2026-12-18 (iteration 271): the scalar words are read through the real Stage members (same types, identical bytes): cur / ms / active /
// w139c / w13a0 / animal / mode / histCount / histCursor are animalRecord / animalTime / animalActive / animalDistance / animalPhase /
// owned13a4 / replayMode / saveHead / saveHead2 (include/stage.h). The view stays for the members whose Stage types differ (pos ScenePoint,
// side / dir StVec3, records vector<StageProp>, the trace TriCollector parts, saveBlock int[0x80]) and the ini values inside StageScene.
// 2026-12-18 (iteration 271, ~12 compiles): 2332 / 1480 unchanged (names and real members only). Probe: 1-7 and 9 typedefs before the function
// (symbol count): identical, so the register rotations (ms update, lo/hi copies) are not a symbol-count tie.
// 2026-12-19 (iteration 272): the AnimStageView is retired (only the trace view is left, see AnimTraceView): the ini values are
// scene.animalSpeed .. animalPropability, the position Stage::vec1378 (ScenePoint operators; its `*= f5` written out per component), side /
// dir Stage::animalSide / animalDir (AnimVec), the records StageProp (`&recs13a8[i]`: a / b / length / flag; the scan loop indexes
// recs13a8[i] instead of the hand-made +0x24 byte offset and the raw `first + 0x20 + off` flag read) and the spawn log saveBlock's (record,
// time) word pairs. 2332 B, 1480 -> 1472 differing, raw insdiff 295 -> 223 -/+ lines (the typed scan loop). Every `SV->` / REC / POS / DIR
// line replaced in the body is in the previous text: 3ac94a9.
// 2026-12-19 (iteration 275, ~2 compiles): the hit sphere is the SceneSphere (AnimSphere in #if 0; centre + radius, the centre's ScenePoint
// gives the empty-destructor EH state: ehcheck --nonmatching same structure), the CollectInSphere cast of it is gone. 2332 / 1472 unchanged.
// 2026-12-19 (iteration 277, ~3 compiles): the trace typed TriCollector (AnimTrace / AnimalTrace retired): 2332 / 1472 unchanged, raw insdiff 221 -> 275 (the mn / mx float-array stores schedule the CollectInSphere push and registers differently from the AVec lo / hi). An out-of-line ~TriCollector to type the Stage member breaks Car::~Car / ViewManager::~ViewManager (NOTES iteration 277).
// 2026-12-22 (iteration 293, ~10 compiles): BEHAVIOUR FIX: `animalDir = *(AVec*)&r[3]` read the segment end three StageProp records
// further (+0x6c) since iteration 272 typed r as StageProp* (it was a float index); the original reads r+0xc (`mov edx,[edi+0xc]`):
// now `animalDir = r->b; animalDir -= r->a;` (AnimVec / AVec ScenePoint overloads, no casts): 1472 -> 1473 differing (2332 B), raw
// insdiff 275 -> 277 (kept as a behaviour fix). Checked: the branch sequence (every jcc / call / ret in order, same senses) and the
// EH structure equal the original's; the first hunk (jne target) is the idx block being 8 bytes longer (edi = 1 CSE: `mov edi,1` +
// `mov [active],edi` vs the original's immediate store, and the up[] stores placed early), made up in the tail. No gain now: `up`
// declared after `animalActive = 1` or right before the cross (raw 299), `animalActive = 1` after the cross (2334 B, 1599),
// animalSide copied as three member stores in both branches (2340 B, 1578), `animalDir.y = 0` after the phase zero store (raw 275,
// but VC6 then keeps it after the y subtract: y stays 0, a behaviour change; the original's zero store lands between the y load and
// its store, so its VC6 saw no alias there).
// 2026-12-22 (iteration 310): 1473 -> 629 differing, 2332 -> 2329 bytes (original 2332), masked diff 131 -> 82 lines, same x87 expressions. Whole copies of the record
// points (r->a after animalTime), Vec3 instead of AnimVec (Stage::animalSide / animalDir too, include/stage.h), corners assigned to the query, Scale / Length3 helpers
// (Vec3::Length() is worse), up[] declared before the cross product, half height written out. Open: ours keeps 1 in edi (original immediates), `animalDir.y = 0` lands
// early, the scan loop's flag is read before &p is formed in the original. Previous lines: commit 5acfd786.
// History: analysis/history/stage_animals.md
```

## Retired fakematch tags

Moved from the source on 2026-12-25 (iteration 358).

```
0x416f30 Stage::Load:
// fakematch: 2026-12-23 (iteration 323): one use. The two appends behind the file block stay calls only with one more inline site behind them (inlsim.py: 834 nodes
// without it, 889 with it; the function has 879).
static inline void SetLoop(MeshSet* set, int loop) { set->loop = loop; }

2026-12-25 (iteration 358): MeshSet::GetOwner gives the inline sites.

View of Stage::groundTrace (the struct has been gone since iteration 349):
// fakematch: 2026-12-24 (iteration 341): view of one Stage member; why it is not declared in Stage is told above.
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
                f4 = f4 - scene.animalScareDistance;
                f4 = f4 / scene.animalScareDistance;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline int RoundF(float v)
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
            AnimalPath* r0 = &animalPaths[idx];
            if (r0->available == 0) goto tail;
```

## 2026-12-28 (fakematch tags replaced)

Stage::Reset 0x417430: `animalPosition.Clear()` (Vec3::Clear) instead of a file-local Clear(Vec3&).

## 2026-12-28 (PropPoint, traced, nothing replaced)

vector<AnimalPath>::insert 0x417ee0: fill and copy_backward have 8 and 10 nodes left for AnimalPath's two point copies, and Vec3::operator= has 57. It is expanded only as __forceinline or with at most 40 nodes. As
__forceinline in Vec3 itself PropPoint is not needed, but eight functions break (Car::Car, UploadVertices, ReadBlock, ReadMeshChunk, ReadBatch, ReadBatchSmall, Stage::Stage, LoadConfig), so the original's is a plain
inline member. AnimalPath with its own operator=, constructor or destructor: no change; nine stores by field: 754 bytes instead of 818.

## 0x417ee0 vector<AnimalPath>::insert, 2026-12-28: what PathPoint stands for

With `Vec3::operator=` `__forceinline` in vec3.h, `Vec3 a, b;` in AnimalPath is exact and PathPoint is not needed. Not adopted: a forced `operator=` breaks functions in car.cpp, model_file.cpp, model_cache.cpp and
stage.cpp. The other forced Vec3 members (stage.md, 0x40c9b0, set S2) do not help here: 766 bytes instead of 818.

## Notes moved from the source (2027-01-01)

### Stage::UpdateAnimal 0x417540

```text
The up axis is a Vec3 temporary: with a named local the scheduler gets three more possible-alias edges, and local30 would not be loaded first. The zero
of animalDir.y stands after animalPhase (see the line).
The running animal: takes the free path whose start is nearest among those between (activate - scare) and activate distance of the car
(or the path of the replay's log), with the chance animalPropability, and moves the animal along it, faster when the car is near.
History: analysis/history/stage_animals.md
```

### Stage::UpdateAnimal 0x417540

```text
The binary does NOT flatten the direction: y is overwritten by the two lines below and ends as r->b.y - r->a.y. (The same store placed after
animalPhase = 0 would give the original's store order, because /Oa lets the `-=` overtake it, but then reads as y = 0.)
```

### Stage::UpdateAnimal 0x417540

```text
Reads as "flatten the direction", probably the author's line, but the binary does NOT do it: /Oa lets the y of `animalDir -= r->a`
above be stored after this zero (fsub at 0x417775, zero at 0x41777e, fstp at 0x417787), so y ends as r->b.y - r->a.y.
```

### std::vector<AnimalPath>::insert 0x417ee0

```text
AnimalPath's points are PathPoint (Vec3 + a __forceinline operator=), so the inlined
AnimalPath::operator= copies a/b singly instead of calling Vec3::operator= twice per site; the dtor call
resolves to the folded empty function 0x402c90.
fakematch: the __forceinline PathPoint::operator= (plain ScenePoint::operator= is not inlined at that depth).
History: analysis/history/stage_animals.md
```

## vector<AnimalPath>::insert 0x417ee0, 2027-01-02

The ends of AnimalPath are Point3 (include/vec3.h), which SceneBounds uses too; PathPoint and its tag, and the tag at this function, are gone. The one tag for the forced members is at Point3.
