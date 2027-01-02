# Attempt history: src/trace_ray.cpp (formerly src/unk_4bb170.cpp)

## TraceNodeSweep 0x4bb3a0 (exact since 2026-12-23, iteration 333)

Moved unchanged from the comment above the function.

```
// Logic complete; original keeps the node in ebx and 0 in edi, and orders the translation dot-products differently (1662 vs 1635 bytes).
// Tried 2026-10-30 night: AddTo inline vec add, copy-init Vec3, switch(DAT_00581e28), d/e/facing in dead param slot, GV3 memory diff vectors, TraceMeshPart nTris at 0x0e, guard first, reversed dot order; still differs: original keeps 0 in edi (i=0 CSE'd with push 0/cmp), c/rad reloaded from [ebx+0xc4] without address CSE, translation dot loads w[14] first, stack slot order.
// Re-pass 2026-11-01: all 15 float sums re-associated to the asm fadd order (m12-14, d, df, tri d, ef, t, second, den; rounding fix, score unchanged 251 insns); also tried zero-in-edi (i/volatile z at top), set/list/seg/guard declaration order, volatile list load: no change or worse.
// Pass 2026-11-13 (big-function agent): 252 -> 206 insns differ, size 1616 -> 1633 (orig 1635). Kept: sphere centre/radius read straight from the node (CC/RAD macros), parts[i] re-read per member, p = tv+24 via the re-read, dir pointer for the first sphere dot and first loop dot, if(cnt) do-while. Rejected: zero-in-edi via i declared early (pools 0 but spills i), inlined dq, named SegmentInfo fields, dir for the 2nd loop dot. Still open: 0 pooled in edi / node in ebx, tv kept in a stack slot with tris in ebx, 2nd loop dot lea of &s[9].
// Pass 2026-11-15 (r15): 206 -> 204 insns differ (per-iteration loads reordered: model, tri, p, then twoSided); zero-in-edi/i-early/list-size/CC-form/df-without-q variants all no gain or worse.
// Pass 2026-11-17 (ws3): 204 -> 202 (guard declared after loc); df accumulate/CC pointer/reordered, twoSided in loop/inline, list re-read via n, hoisted size: no gain or worse.
// Pass 2026-12-06 (rung 10, Sonnet): 1155 -> 912 differing bytes (1633 -> 1644; instruction diff lines 255 -> 153). The first ~170 instructions now match exactly (node in ebx, 0 pooled in edi, `cmp esi,edi`, prologue order). Levers: (1) NO nParam reference hack: d is a plain `float d` declared after the Xform block, so VC6 puts d/t and the Xform temps in the dead [ebp+8] param slot by itself; param named n directly (no copy). (2) TraceGuard g declared FIRST (EH state store before the At call, 0 shared via edi). (3) `unsigned i = 0;` declared inside the `if (-RAD <= d ...)` block BEFORE `Vec3 q` (any later spot or `for (unsigned i = 0;...)` loses the pooled 0; the cost is one early store of i that the original does at the loop head). (4) seg declared inside the list/set block so esi is free for list. (5) Sub3 forceinline for df = q - centre gives `fld q.x; fsub centre`. (6) dq as one inline expression in the if (RAD loaded first), t >= DAT_004e134c, TriTestA returns int (test eax,eax). Open: the early i store, begin held in ebx at the loop head (tv/p regs follow), s[13]+RAD operand order (orig fld s[13]; fadd RAD), first loop dot via direct s[9..11] while 2nd dot uses a lea &s[9] (CSE of s+9 with `dir` defeats it), tail `jne/jmp` shape of the cnt loop.
// 2026-12-08 (rung 3, ~20 compiles, no change kept): d <= s[13] + RAD operand forms (RAD + s[13], cast, named sl local: never the original's fld s[13]; fadd RAD); unsigned i = 0 placement (after best 1649, top of function, const z0, while loop: no gain); caching list->begin() in a local gives 1631 (4 short) but 913 differing: the original keeps begin in ebx (spilled) and reloads tv into ebx, ours keeps begin in edx and tv in edi; 7 tv declaration positions no help.
// 2026-12-09 (rung 2, ~70 compiles): kept (insdiff --norm 153 -> 147): `DAT_00581e20 >= DAT_004e1348` for the final return test (original operand order; removes the jne/jmp return hop), den test and t-range as nested ifs (original pops den inline), and the first dot product inside the condition `twoSided != 0 || (d = ..., d <= 0)` (original tests twoSided before the dot). Size stays 1645 vs 1635. Tried without gain: p = tv + 6 (1631, but tv takes ebx and tri spills; 223-229 lines), tv/tri/model/cnt/verts declaration orders, tv/cnt declared outside the loops, tv address-taken/volatile/char*/unsigned pun, dots via p[-6], r*r >= eq / !(eq > r*r) / inline eq (flips fcompp polarity but adds fcomp st(1) pop or fst), final return via local/goto/cast, early-return else form, for/while forms of the cnt loop. Open: tv should live in a stack slot with tri in ebx (allocator gives ebx to tv as soon as tv is a real local), i in the pooled-zero edi with slot -0x10.
// 2026-12-13 (iteration 133, rung 3b, ~380 compiles incl. a 360-permutation search): kept (insdiff --norm 123 -> 111, differing bytes 926 -> 917, size still 1645 vs 1635): p = tv+24 declared inside `if (cnt != 0) {` (original computes it after the cnt test) and the per-iteration decls reordered cnt, tv, verts, model, twoSided, tri (all 360 orders of the six tried; best 111). Tried without gain: PartAt() forceinline accessor for parts[i] (original reloads parts[i] 3x, ours CSEs; no change), p = tv + 6 inside the block (1625 bytes, 122). Open: original keeps list->begin in ebx and spills tv to a slot, p = lea [tv_slot+24] after the test (ours holds tv in edi and stores it to the param slot), early i store, s[13]+RAD operand order.
// 2026-12-14 (iteration 150, rung 3b, ~18 compiles, no change kept): tv dropped for p[-6] (1615, 159 lines, worse), p = tv + 6 again (1625, 120), -RAD/-r compare as !(d < -r), first dot with d += , while form of the i loop, for(;;) form of the cnt loop, tv/model/twoSided order, t/t2/den declared at outer scope: all unchanged (1645, 111 lines). Left: begin in ebx with tv spilled, early i store, s[13]+RAD operand order.
// 2026-12-14 (iteration 156, rung 3b, ~28 compiles): kept (insdiff --norm 111 -> 107, differing bytes 917 -> 909, size still 1645 vs 1635): `s[13] + nf[0x31]` for the sphere-limit test (fixes the original's fld s[13]; fadd RAD operand order) and `dir[0] * tv[0]` for the third dot term. Tried without gain: sl reference for s[13] (113), dir[4], `p` declared first in the iteration (155), while(cnt) with if dropped (115), den test as !(a > b) / >=, r*r >= eq / !(r*r < eq) (fcomp st(1)+fstp instead of fcompp), early-declared i with `for (i = 0;`, best before i, vector reference, dir for the other two loop dots (111). `dir[0] * p[-6]` gives size 1643 but 126 lines/919 bytes (kept dir[0]*tv[0]). Left: early i store, begin in ebx with tv spilled and p = lea [tv_slot+24], den-fail pop inline (ours shares the pop with the loop tail: extra jmp hop), fxch before fcompp, tv held in edx (orig) vs reloaded (ours), copy-register rotation at the hit copy.
// 2026-12-14 merge review: NOT kept: `s[13] + nf[0x31]` spells RAD differently from the `-RAD` in the same test only to steer the operand order (steering); dir[0] alone measures 917 / 111 (no gain), so the file is unchanged.
// 2026-12-14 (iteration 166, rung 3b, ~6 compiles, new TU context): kept the natural cleanup of dropping the byte-identical TraceXform copy for the shared Xform (same bytes, 1645 / 917 / 205 lines unchanged); the file-static 0x581de8/e20/e24/e28 already address as the original does (no load-width or direct/indirect hunk in insdiff); `int i` (917/205) and signed loop test (925/204) no gain. Left as before: early i store, begin in ebx with tv spilled, s[13]+RAD operand order.
// 2026-12-15 (iteration 216, position-read lever, 2 compiles): the inverse's translation sums read through `n->world.translation().x/.y/.z` (TraceNode is a SceneNode; with and without a const ScenePoint& local) instead of w[12..14]: 1645 -> 1672 bytes, 917 -> 1373 differing; the first 170 instructions already matched, so not kept.
// 2026-12-15 (iteration 220, ehcheck --nonmatching, 2 compiles): the original's unwind state 0 is the 0x38-byte SegmentInfo `loc` (frame slot -0xec, the lowest) with an empty dtor, not a separate one-byte guard: `TraceGuard g` removed, `TraceSeg loc` (SegmentInfo with empty ctor/dtor, declared first) is state 0. EH slot order now equals the original's (frame offsets of states 2/4/5 still 4 bytes off); 1645 / 1635 bytes, 917 differing (unchanged). Declaring loc after list/set gave 935 differing.
// 2026-12-17 (iteration 256, math-level sweep): fabsf: no change.
// 2026-12-18 (iteration 263, ~70 compiles): kept, 917 -> 745 differing (1645 -> 1630 B, orig 1635), raw insdiff -/+ lines 301 -> 172,
// --norm 107 -> 77; previous body: commit 0795377. Same values everywhere. (1) The triangle records are typed (TraceTri, one pointer `rec`
// stepped by rec++) and ef = w - rec->centre goes through Sub3(&ef.x, &w.x, rec->centre): VC6 then bases the strength-reduced record
// pointer on &centre[2] (+0x18, edi) and keeps rec itself in its slot (the IV-base lever, iteration 256), so the old double load of
// (*list)[i] for p / tv and the extra IV arithmetic are gone (1645 -> 1625 B). (2) `for (unsigned i = 0; ...)` again: with (1) the
// i = 0 store lands at the loop head and i in [ebp-0x10] (orig), 922 -> 789. (3) the sphere dot as `sd[2] * c[2]` (sd for all three
// terms, and AddTo(w, d * sd)): the original's `lea ecx,[esi+0x24]` base, best/rec slots now the original's (789 -> 755, 1632 B).
// (4) model declared first (model, cnt, rec, verts, twoSided, tri; 8 of the 360 orders tried: begin now in ebx at the loop test, as
// the original; 302145 gives 1635 B / 711 but rotates the i / begin slots, 198 lines). (5) the cnt loop as `for (; cnt != 0; cnt--,
// rec++, tri += 3)` (same code as if + do-while, 171 -> 167 lines). (6) df / ef as Vec3 with named members and the squared sums inline
// `y*y + (z*z + x*x) <= R*R`: VC6 emits the original x, z, y order at both sites and, at the ef site, the original `fld r; fmul r;
// fcompp; test ah,1` (no fxch); GV3 retired (`#if 0`). Tried without gain: an index loop `for (j...) &tv[j]` (1624 B / 1006, no
// countdown, rec+0x10 base), rec++ with plain field reads (no &centre[2] base: one IV, 1605 / 1304), ef by the 3-float ctor (IV base
// moves, 559 lines), df by the 3-float ctor (kept on the x87 stack, 430 lines), inline eq as `r*r >= ...` (r*r first) or with the
// array spelling (fst ef[2], z first), `r*r >= eq` (fcomp st(1) + fstp), the first loop dot's s[9]*n[0] operand order (5 spellings,
// rec declared at 3 earlier spots: VC6 always loads [edx] first), the translation rows written x-first or through `t = w + 12`
// (identical / re-associated), `continue` for the den test (den pop inline as the original, but cnt / verts and q / w / ef slots rotate:
// 760 / 232; an `else continue;` too; the whole body in continue form 1413), `for (j = 0; j < cnt; j++...)` counters (1278 / 1291),
// `dir` instead of sd (744 / 178). Left: the loop head (the original reloads parts[i] three times and keeps set->parts in eax),
// the den-fail pop inline + near jmp (3 bytes; only the continue form gives it), the w copy / call push registers that follow,
// the translation-row and s[13] + RAD operand orders, the final return's `mov ecx,[ebp-0xc]` placement.
// 2026-12-18 (iteration 264): `std::vector<TraceTri*>* list` and `TraceTri* rec = (*list)[i];` (the header's real element type; the
// `(TraceTri*)(*list)[i]` cast is gone; previous lines: commit 26f2d14).
// 2026-12-20 (iteration 278, ~45 compiles): kept (readability, typed members): the node's bounding sphere is n->boundsA.c / .d and the
// world matrix n->world.m (TraceNode is a SceneNode) instead of `float* nf = (float*)n` with the CC(k) / RAD raw-offset macros and
// `nf + 0x18`; replaced lines: commit d3332be. 745 -> 756 differing (1630 B), raw insdiff 172 -> 174: the sphere-limit test now loads
// s[13] first as the original (`fld [esi+0x34]; fadd [ebx+0xc4]`) and the loop's sd dot loads [edx] first, but the first sphere dot
// flips to `fld dir[2]; fmul c.z` (commutative tie; `dir[k] * c.k`, a `const ScenePoint& c`, all identical). The `(&n->boundsA.c.x)[k]`
// macro keeps 745 exactly (identical bytes), so the +11 is the named-member operand tie, not a different computation.
// Size gap read again: the 5 missing bytes are the loop head's two reloads of the chunk pointer (+6: the original reads set->parts[i]
// three times, ours CSEs it) and the den-fail pop placement (-1 net). Header lead (prototyped in a scratch copy, include/ not touched):
// TraceNode is ModelObject (meshes 0x124 = MeshList, At = 0x4a6800 MeshList::At; triangleCache 0x128, whose records vector is the
// triData list; TraceTri = TriangleRecord with circle (SceneSphere); TraceMeshSet = MeshNode, parts = chunks (MeshChunkVec, a
// std::vector<MeshChunk*>), TraceMeshPart = MeshChunk: model = material (twoSided = material->flags & 1), verts = vertices, tris =
// indices, nTris = triangleCount; TraceMat::SetInverseOf is SceneTransform's 0x472c90). With `TraceNodeSweep(ModelObject* n)`,
// `MeshNode* set = n->meshes.At(0)` and `set->chunks[i]->...` the vector operator[] reproduces the original's three chunk loads exactly
// (its by-value index parameter keeps VC6 from CSEing chunks[i] across the records[i] load), but the pooled zero in edi is lost (list
// takes edi, i edx): 1642 / 1127. Not recovered by: the six per-iteration declaration orders (10 tried, 1636-1644 / 1154-1415), int /
// size_t i, i declared outside / before best, set declared first (1380), begin()[i] for chunks and records (identical), a
// MeshChunk* const* chunk alias, typed bounds (1122). Also: den test as `continue` (1629 B / 771), as an empty-then-else (756),
// folded into the && chain (756). Lead: the zero/i web vs list in the real-type form.
// 2026-12-20 (iteration 279, ~45 compiles): kept (views retired, bytes unchanged 756 / 1630 B, raw insdiff 174 -> 180): the node is the
// ModelObject (n->triangleCache, n->meshes.At(0)), set the MeshNode, the parts its chunks (`MeshChunk** parts = set->chunks.begin()`
// per outer iteration, then parts[i]->material / triangleCount / vertices / indices; twoSided = material->flags & 1), rec the
// TriangleRecord (offset, circle.center / radius), the inverse a SceneTransform (TraceMat retired), PointInTri's corners the vertex
// positions (float*, as the definition). Previous body: commit d8a61fb. Isolated: the 1642 / 1128 of iteration 278's prototype comes
// from the chunk access alone -- set->chunks[i], begin()[i], *(begin() + i), (&front())[i], a MeshChunkVec& alias, a forceinline
// ChunkAt helper (any inline member call on the vector) all give it; a raw pointer array gives back 756, and the parts local is that
// array (+6 raw lines: the loop's s[9] * normal[0] and sd[0] * center.x operand ties, same bytes). On the operator[] form: early
// `return` for the list / set test (1130), int i (1128), declared-then-assigned list / set (1128), records through a reference
// (1124), i before best (1128): the zero / i web keeps losing edi to list. `MeshChunk* chunk = set->chunks[i]` once per iteration:
// 1630 / 764 (raw 176). Not changed: the record field spellings ((&center.x)[k], a local TT view: identical), list as the
// records vector pointer (identical).
// 2026-12-22 (iteration 298, ~25 compiles, operand-order rule of NOTES iterations 293 / 295 / 296): kept, 756 -> 723 differing (1630 B,
// orig 1635), raw insdiff -/+ lines 180 -> 134; x87check --sym --resolve --locals 0 differing / 0 regrouped, --resolve --hidden empty.
// Every dot product goes through the file-local DotZYX (same sums): (1) the inverse's translation as -DotZYX(w.Row(i),
// w.translation()) with `const SceneTransform& w = n->world` (the reference keeps the esi base; through n->world directly VC6
// addresses [ebx+0x90..] and the rows load first, 1666 B): all nine products load the translation first as the original, also
// m[14]'s x term (w[8] first) once (2) is in -- the translation entries are reached only inline (rule: late leaves rank first);
// argument order (Row(3), Row(i)) the same bytes, (Row(i), Row(3)) 760, a `const Vec3& t` 764-766. (2) the bounding-sphere dot
// as DotZYX(n->boundsA.c, s + 9): c.z / c.y loaded first (752 -> 723; the old `(&c.x)[k]` result without the macro). (3) the
// loop's normal dot DotZYX(rec->normal, s + 9) (s[9] first at x, as the original) and t / t2 / den as DotZYX(s + 3 / s + 6 / s,
// rec->normal) (t's x term normal first): raw 142 -> 134, bytes equal. Tried, no gain: the sd dot through DotZYX (raw +6),
// the normal-first argument order for t / t2 / den (+8), the den test as `continue` (1629 / 738), set->chunks[i] (1642 / 1138:
// the zero still loses edi). Left: the loop head (+6 B parts reloads vs the pooled zero), the den-fail pop, the copy-register
// rotations at the q / hit copies and the final return.
// 2026-12-22 (iteration 307): 723 -> 102 differing (1630 -> 1635 B, the original's size). Traced
// (hook 10725b42 / 107330fd): with set->chunks[i] at all four reads i has five uses at the loop head, priority 142, and takes edx before
// the sd web (124); list then has only edi and the zero loses it. With material and count from one read i has four uses; with the den
// test as `continue` i's web splits before the inner loop, list gets esi and the zero edi. One more `continue` (the ef or the t test)
// gives the original's size. Left: the loop head's registers (the original has chunk edx, begin ebx, cnt ecx; ours ecx, edx, ebx), three
// `s[k] * normal[0]` operand ties (rec's symbol number: record first is 31; 224 / 225, i.e. material before rec, flips them), a few frame
// slots one place off and the final return's fld. Material first (MSRVTC: chunk, model, twoSided, rec, verts, tri, cnt) has fewer lines with the slots masked
// (28 against 48) but 1633 B.
// 2026-12-22 (iteration 308, ~2500 variants): 102 -> 100 differing (1635 B). Kept: `return 1.0f` (was DAT_004e1348, commit a913c86d): the last return's fld is now
// in the original's place. Traced: i takes edi (and the zero stays pooled) only if a short web takes edx at the loop head, so that i has no register left
// and is split before set (priority 20) is coloured. That happens when material is read while the chunk web is still live (material before count); the
// original reads count first and still has i in edi, with five uses of i. All orders of the six reads with chunk-> for material and count, three quarters of the orders
// with set->chunks[i] throughout, and samples of the other mixes, 64 `continue` / nested combinations, counted-up and int loops: none gives that. A chunk local used for the count alone (material, twoSided,
// record, indices, vertices, count) gives 41 bytes with all slots right, but loads the chunk pointer once instead of three times: not kept (one-use local).
// 2026-12-22 (iteration 309, ~900 variants, nothing kept; raw insdiff lines, base 116): the whole triangle loop as one inline helper
// (all 120 parameter orders): 502 and more. The head with an inline ChunkAt accessor or inline field accessors (all 32 mixes) over 12
// declaration orders: the field accessors change no code, nothing below the base.
// 2026-12-23 (iteration 322, ~1700 variants, code unchanged: 1635 / 100): lead 64 bytes with a one-use count accessor and the
// vertices declared first: analysis/leads/TraceNodeSweep-count-accessor.cpp.txt.
// 2026-12-23 (iteration 328, 7 variants, code unchanged: 1635 / 100). Traced colouring of the loop head: the chunk pointer (priority 156) takes ecx before
// the count's widening temp (108), which then gets ebx, and the records' begin (60) gets edx. Condition for the original's edx / ebx / ecx: the count is
// coloured before the chunk. 1.00 (0x4b6c20) also reads count, then material from one chunk pointer, and tests the count before storing it. Tried: count
// as unsigned short, int, in the for's init, `> 0`, and declared before material: none does it.
// 2026-12-23 (iteration 332, code unchanged: 1635 / 100). Traced: count and loop counter are one web here (weight -20), so it is split and its short part (176, then 108)
// is coloured after the chunk (156). With a separate loop counter the count is a short web (224 to 280) and gets ecx, the list's data eax. Still open: the records' begin
// must find edx taken by the chunk. Best form, 27 bytes and all x87 events equal, not merged: analysis/leads/TraceNodeSweep-count-first.cpp.txt.
```

## 0x4bb170 SegmentInfo::Update: the tagged form (resolved in iteration 358)

Moved from src/trace_ray.cpp on 2026-12-25 (iteration 358). Resolved by Vec3 members, `dir *= 1.0f / Length();` with the length through an accessor, and one DotZYX.

```cpp
// Copies one 3-float vector through pointers; VC6 keeps the stores (a plain member copy gets folded into the subtract).
static __forceinline void CopyVec3(float* d, const float* s)
{
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
}

// Scale a vector in place / dot product with the operand order of the original (see Update).
static __forceinline void Scale3(float* v, float s)
{
    v[0] *= s;
    v[1] *= s;
    v[2] *= s;
}

static __forceinline float Dot3(const float* p, const float* q)
{
    return p[2] * q[2] + p[1] * q[1] + p[0] * q[0];
}

// FUNCTION: RALLYTROPHY 0x4bb170
// Segment b-a, its length and unit direction, and the plane distance of a along it.
// Exact: dir[1]/dir[2] are stored after len and scaled through Scale3, so dir is re-read from memory; Dot3(a, dir)
// gives the a*dir operand order.
// fakematch: `*p + 0` is the only form that makes VC6 emit `fld len; fdivr 1.0f` instead of `fld 1.0f; fdiv len`.
// 2026-12-09 iteration 114: tried plain 1.0f/len, const& Scale3, Len3 helper, Div3/Recip helpers, `this` alias (size ok,
// but fdiv not fdivr), int/double literals: none give fdivr; `*(len*1.0f)` is equally steering.
// History: analysis/history/light.md
void SegmentInfo::Update()
{
    CopyVec3(diff, end);
    float x = diff[0] - start[0];
    diff[0] = x;
    float y = diff[1] - start[1], z = diff[2] - start[2];
    diff[1] = y;
    diff[2] = z;
    len = (float)sqrt(diff[2] * diff[2] + diff[1] * diff[1] + diff[0] * diff[0]);
    dir[0] = x;
    dir[1] = y;
    dir[2] = z;
    float* p = &len; // fakematch: len read through a pointer so VC6 reloads it for the reciprocal
    Scale3(dir, 1.0f / (*p + 0)); // fakematch: see above
    dist = Dot3(start, dir);
}
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline int RoundF(float v)
```

## 2026-12-28 (second pass)

TraceNodeSweep 0x4bb3a0: the reference `sd = seg->dir` is gone; `den` is declared at its value and the hit fraction is a local of its own, `f = -(t / den)`. The tag at the plane
distance is now about the argument order only (4 bytes). With `const Vec3& normal = rec->normal` and seg->Length() at both tests uniform argument orders leave 4 lines
(the load order of `r + seg->Length()`). The loop count cannot go (114 lines).

## 2026-12-28 (fourth pass, nothing replaced)

TraceNodeSweep 0x4bb3a0: point first or normal first in all plane distances, with and without the accessor Length() in the two range tests and the references: at best 4 lines.

## Notes moved from the source (2027-01-01)

### SegmentInfo::Update 0x4bb170

```
// The constructor and destructor of the global at 0x581de8 are the linker's folded empty functions 0x490ad0 and 0x402c90.
// `fld len; fdivr 1.0f` is the length read through an accessor (its value has a web of its own); `1.0f / len` gives `fld 1.0f; fdiv len`.
// Compiler-generated $E initialiser and atexit registration of this global.
// File-statics of the TU (only 0x4ba440-0x4bbdef reference 0x581de8..0x581e28).
// Defined without initialiser in the original's order: with a precompiled header the compiler lays them out from the last to the first.
```

### TraceNodeSweep 0x4bb3a0

```
// What makes it match: count (own loop counter) takes ecx and the
// list's data eax; material's web takes edx, which splits the index web early (edi). With twoSided computed before the record is read, the records' begin is left ebx only.
// Then only s[k] * normal[k] ties were left: the inlined parameters' numbers mod 8 (start 0, record 1) and the record pointers' numbers 0 mod 4. The segment's named
// members, the `start` and `center` references, t2 with the offset taken off at once and FloatBits give these numbers (two of 384 grid forms were exact).
                    // The chunk list is indexed per use as the original loads it: each member is read through set->chunks[i].
```

### SampleAlphaBilinear

```
// Why it matches: the tests read m->data directly; with the p0/p1/b0/b1 locals VC6 held pitch in a register, spilled r0 and gave r1 eax.
```

### g_floatZero 0x4e134c

```
// Behind its use: visible before it, VC6 takes the value. In the original this is the 0.0f literal all files share, so `return 0.0f;`; with it the 15
// bytes of one dot product stand in another order (a tie), so the named constant stays: 4 bytes too many in .rdata.
```

## 2027-01-01: TraceNodeSweep 0x4bb3a0 in plain distances

Two tags replaced by one. The distances are one expression each with the center first, the test of `den` has no cast to double, and the function returns the
literal 0.0f, so the named constant g_floatZero at the end of the file is gone. What is left is the reference `start`, used for `t` only: without it 12 bytes
differ, with it at every use 8 (2,048 combinations with references to the bounds, the center and the end point gave no exact form without it). The replaced lines:

```
        const Vec3& start = seg->start;
        // `d` must be computed in two statements for the match.
        d = DotZYX(n->ownBounds.center, seg->dir); d = d - seg->dist;
                        // fakematch: 2026-12-28: dir is the first argument (center first: 4 bytes differ), and two
                        // statements (one expression: 26 differ).
                        d = DotZYX(seg->dir, center); d = d - seg->dist;
                        // fakematch: 2026-12-28: the cast to double; without it 27 bytes differ.
                        if (!((double)0.0001f <= (float)fabs(den)))
// The constant must stay named and defined after its use for the match; the original has the 0.0f literal here.
extern const float g_floatZero = 0.0f;  // 0x4e134c
```

SegmentInfo::Update 0x4bb170: 12,080 generated forms. Exact without the accessor only with a one-use local for the length (`float l = len = diff.Length();`),
which is no gain.

## SegmentInfo::Update 0x4bb170, 2027-01-01: solved with Vec3::operator/=

`dir /= len;` replaces `dir *= 1.0f / Length();` and the accessor `float Length() const { return len; }`, which only Update used. The divisor is a parameter of
the operator, a value of its own, so the original's `fld len; fdivr 1.0f` comes out; with `1.0f / len` in place it is `fld 1.0f; fdiv len`. The operator is in
include/vec3.h: `return *this *= 1.0f / k;` (also exact with the reciprocal in a local, but then SnowFall::SnowFall 0x474c50 has 4 differing bytes). Vec2 has the same as `operator/(float)`, a function of the original (0x46fe50).
Written as `*this *= 1.0f / k` it is exact here too, but not in BarycentricWeights (0x4b3470).

## 2027-01-02: TraceNodeSweep 0x4bb3a0

Without `start` 14 bytes differ (the order of operands in four places); with up to 39 more own locals 12 at best.

## 2027-01-02: TraceNodeSweep 0x4bb3a0, `start` and `cnt`
- One function for the four plane distances, `p.Dot(n) - d`, and seg->start in place of `start`: 2 lines (6 bytes), the operand order of one x product in t.
  3,500 forms around it (order of the parameters, the other products, center, the counter, the vectors): none exact. DistanceTo members of TriangleRecord and
  SegmentInfo: 6 lines or more (1,800 forms).
- One variable for `cnt` and the loop's counter: 103 lines or more in every combination.
- The squared distances through a function shared by both places: 51 lines or more.

## 2027-01-02: TraceNodeSweep 0x4bb3a0, a plane class

`struct Plane { Vec3 normal; float offset; }` with a distance member, as the base of TriangleRecord and as a member of SegmentInfo (dir, dist): 16 lines. As the base of TriangleRecord only, with
one function or plain products for the segment: 2 lines (6 bytes), the same pair as with one shared function. About 2,600 forms, none exact. Both tags stay.
