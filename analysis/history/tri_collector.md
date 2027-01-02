# Attempt history: src/tri_collector.cpp (formerly src/unk_418760.cpp)

## 0x418b90 (exact 2026-12-22, iteration 307)

```
// reason: register rotation in loop 1 (this/begin/first in esi/edi/ebp) and the prologue schedule; EH map, frame and control flow match
// Tried 2026-10-31: original builds dead Vec3 e1/e2/e3 edge vectors, a dead bounding sphere (struct with dtor), Vec3 mn/mx/q locals (all added, 423->322); still differs in regalloc: original keeps this/esi, org/ebx, chain/ebp and spills i,p to [esp+0x18]/[0x14]; tried volatile self, head/chain reorder, first/last order (no effect).
// Tried 2026-11-01 re-pass: float sums re-checked against asm (d2, plane num/den dots, normal length fixed to the original association; dead e3 = b-c); 322->326 insns differ is the cost of correct sums. d2 as double/volatile, bestT/chain/edge split decls, e1/e2 order, for-loop, folded operator chain: no gain; d2 stays on the x87 stack in the original (fcom then fsqrt) while ours spills it.
// Pass 2026-11-13 (r6418b90): 307 -> 253 insns differ (2140 -> 2157 bytes): hit test as if(fun) hit else edges (block layout), loop-2 iterates `volatile first` (orig keeps first/t in one [esp+0x10] slot, reloaded), loop bound hits.size() w/o p!=0, `Vec3 sm; sm = ...` default-ctor form. Rejected: non-volatile t (size 2059 but 373 insns), ScenePoint types (same bytes, only symbol names differ), mn/mx/bestT decl moves, extra self ptr, rv/else return shape.
// Pass 2026-11-16 (r29): 253 -> 251 insns differ (size unchanged 2157): `first = 0` declared before `Vec3 e`, chain test flipped to `if (chain == 0) first = t, chain = t; else last->next = t;`. Rejected: nesting/rv/else forms for the early return (epilogue still cloned), per-iteration `t = first` local (size 2085 but 312-352 insns: regalloc org/dir/t shuffles), chain/last decl moves, num-before-den.
// Pass 2026-11-17 (Q): 251 -> 199 insns differ (2138 -> 2124 bytes): `Vec3 sm; sm.x = org[0]; sm.x += e.x; sm.y = org[1]; sm.z = org[2]; sm.y += e.y; sm.z += e.z;` (x added on the x87 stack, y/z via int copy) matches the orig sum sequence. Rejected: ctor form Vec3 sm(org+e) (z,y,x order), operand swaps (canonicalised), sph.c per-component/reordered (orig keeps sm.x on x87 stack, stores sph.c.x last: unresolved).
// Round 2 (Q): 199 -> 181 insns (2124 bytes): `Vec3 mn, mx;` per-component org copies, `CTri* chain = 0;` declared before `first`, `p = hits.begin()` before the loop. Rejected: sph.c.x last via helpers (HalfCS/SC), chained/temp hx forms, int-copy sm forms, non-volatile first (2051 bytes but 361 insns).
// 2026-12-06 (rung 10): 2124 -> 2053 bytes (orig 2054), 1178 -> 1097 differing, 181 -> 103 insns differ; volatile and the second `chain` list variable gone. Evidence: the original stores `first` to its slot AND keeps it in ebp in loop 1 (`mov [esp+0x10],edx; mov ebp,edx`), and loop 2's entry jumps past the `mov ebp,[esp+0x10]` reload, so ebp and the slot are ONE variable that VC6 enregisters in loop 1 and keeps in memory in loop 2 (org wins ebx there). A diagnostic with extra org uses reproduced exactly that split; the natural lever is fewer `first` uses: `Vec3& n = first->n;` for the plane dots/q/point test. Also: `continue` exits in both loops, `num = first->d - num;` (fsubr), e3 = c - b (original order), `Vec3 e = org + dir * bestT` (temp passed straight to operator+), `bestT, bestTri, edge, hit` / `bestTri = first; edge = k;` store order. Open: callee-saved rotation in loop 1 (original this=esi, begin=edi, first=ebp; ours first=esi, this=edi, begin=ebp) and the prologue schedule it drags, tail `inv` kept on the FPU, edge loaded early at loop exit. Rejected: cc/ctor forms for sm/mn/mx (they drop org uses and give first ebx again: 173-385 insns), first declared after the loop-1 iterator (375), separate loop-2 iterator t (375), inline Append(first,last,t) and &first (no effect), m0..m2 mark pointers (no effect).
// 2026-12-06 (rung 2, Sonnet): 2053 -> 2054 bytes (size now equal), 1097 -> 470 differing, 103 -> 155 insns differ: `CTri** p = hits.begin();` moved up to sit after the mn/mx init, before the min/max compares (first drops out of ebp, now in a scratch reg in loop 1; position-sensitive: other spots give 523-545 at 2054 or 1097 at 2053). Rejected: tail inv via forceinline/struct/declare-then-assign/operand swap (identical output; orig keeps inv in memory), `last == 0` test, first/last decl moves above e/d2 (375-391 insns), self alias, i/p moved after sph/sm/dv.
// 2026-12-08 (rung 10, Opus, ~105 compiles, no gain, 470 kept): mapped the rotation: loop 1 orig this=esi/begin=edi/org=ebx/first=ebp, t=edx, s reuses this's reg; 470 basin gives t=esi, first=edx; 1097 basin (p after mn/mx -= r) gives t=edx right but first=esi/this=edi/begin=ebp, and its loop-1 body is otherwise identical after renaming (its `or ebp,-1` edge init and the tail both follow from begin's reg being free). Tail is the same kind of rotation (orig edge=ebp, bestTri=edx, zero=eax). No change (both basins): hits[i] / p[i] / *p++ / ++i / int i / for-scoped i, t at function scope, CTri*& t, int/ushort s, int** e / TVert** v / per-iteration copies of first in loop 2, first/last decl scan (11 spots), last-before-first, list-append flips/chains, Vec3 e default-ctor+assign, outN *= / compound forms, edge/bestTri def order, reorder.py over the prologue. Worse: separate loop-2 iterator (cur = first / = head / reuse last: coalesces with first, takes ebx, 1675-1683), first->n instead of n (1683), whole loop 1 as __forceinline helper (1098-1821), *(Vec3*)outN = bestTri->n (edge then gets ebp as orig, but 1286 overall).
// 2026-12-09 (rung 1, Sonnet, ~70 compiles + permute 190, no byte gain, 470 kept): retyped e/dv/mn/mx/hitPtV/q/n (e1-e3 as ScenePoint: 2030 bytes, 1749 differing, so Vec3) and the final tail vector to ScenePoint and declared the edge sweep as SweepSphereEdge (alternatename to _fun_004b4090): call sequence now equals the original (0x40b0c0 x2+1, 0x419f00, 0x4b4090 x3) but bytes unchanged at 470 (call targets are relocations). sm/sph.c as ScenePoint: 2050 bytes, 1626 differing (extra EH state), so they stay Vec3. Rejected: first=0 before e (488-540), *p reloads (CSE'd), list-append forms (483-1840), sph.c/edge/num/a decl moves (470-480), p-use raising. permute.py only found 115 insns via int-copy steering (1274 bytes), not applied.
// 2026-12-09 (iteration 121, rung 3b, Sonnet, ~65 compiles, no gain, 470 kept): register-ranking lever: `first = 0` hoisted to the top / before e (xor first,first then moves first to esi: this=edi/begin=ebp rotation, 143 insns but 1382 bytes at 2053; before e 488 bytes), reducing loop-2 first refs (fv/fe/fd/cur/n.d locals: byte-identical, CSE'd), raising this refs (size&&begin, head stores in loop: 2042-2061 bytes), `last == 0` list test, *p / hits[i] without t (473 / 1554), t decl/register/s ushort/tn ref/cmp negation (no change or worse). sph.c.x last (sph.c.y/z then .x, elementwise, interleaved, c=sm then c.x): x and y both stay on the x87 stack and size drops 4-12 bytes. Tail inv: separate len, declare-then-assign, double vx/inv, reversed stores, inline division: no change or worse (orig stores inv to memory with vx left on the stack).
// 2026-12-13 (iteration 143, rung 3b, ~42 compiles, no gain, 470/445 kept): lever (u)/(q) one-use locals: a/b/c TVert locals removed (pa..pc straight from first->v: 2053 bytes, 1191 differing, 423 lines), pb alone from first->v[1] (2053, 1273 / 314 lines; with p after mx += r: 1098 / 293 lines; size is off by one so not kept), t->sel without s (no change), accumulated-sum den/num/dn forms, num folded into tt (2058), double ll / double d2 (no change / 2058), while loop 2 (1789 bytes), pa/pb/pc and a/b/c reordered (474-569), bestT/edge/bestTri decl order (488), last==0 list test (2075), for-scoped i, sm.y/z mul order, dummy locals (no change). Best steered-free 2054-byte result stays 470/445.
// 2026-12-14 (iteration 155, rung 3b, ~65 compiles): 470 -> 466 differing (2054 bytes, insdiff --norm 445 lines unchanged): loop-1 dot written x-first (`dv.x * t->n.x + dv.y * t->n.y + dv.z * t->n.z`) now emits the original z-first fld/fmul order (the z-first spelling emitted x first). Model of the rotation (NOTES "esi, edi, ebx, ebp by use weight"): orig ranks t (scratch edx) > this esi > begin edi > org ebx > first ebp; the 470 basin ranks first (edx) > t esi > this edi > org ebx > begin ebp, the 1097 basin t edx > first esi > this edi > org > begin, so first is far too heavy in both; the prologue sm.y fld/fadd st(1) hunk and the tail bestTri/edge regs follow from it. No change: sm sum spellings (8, all canonical), Vec3 e, sph.c copy orders (reverse/yzx/interleaved: x,y,z all kept on x87, 2042-2046), first/last/p decl spots (v1-v8), 1-8 unused initialised locals, (*p) without t (473), `first = head` loop 2, address-taken first probes (optimised away). Tail: orig slots vz 0x14 < vy 0x18 < inv 0x1c (inv lightest; ours inv 0x14) and operand order follows the slot rank; vx/vy/vz *= inv, decl orders, const/double inv, CSE (1/len) forms: no change or worse. Worse: duplicated list-append arms (1711-1840).
// 2026-12-14 merge review: kept the x-first dot product: with it our build loads dv.z * n.z first and then dv.y * n.y, the original's instruction order (insdiff), so the float evaluation is the original's. 470 -> 466.
// Old history:
// reason: first draft; original frame 0xc4 keeps all pseudocode locals (no reuse), 0x418b90 EH states for Vec3 temps differ
// 2026-12-15 (iteration 225, 69 compiles): not count-sensitive: k = 0..63 unused typedefs at the TU top (64 compiles) and k = 1,9,17,33,50 right before the function all give 1626 differing; the 466 -> 1626 jump of iteration 224 is structural: it is the old 'sm/sph.c as ScenePoint' result (2050 bytes, 1626), now that Vec3 = ScenePoint the Vec3/ScenePoint split the 466 basin used is gone. insdiff --norm (435 lines): this/first rotation is edi/ebx/esi instead of esi/ebx/ebp, first=0 init and the sm sum schedule (orig keeps edx/eax copies in a different order, ours loads ebx fields first) differ from the prologue on.
// 2026-12-15 (iteration 226, ~22 compiles incl. Sky's TU): call sequence equals the original (0x40b0c0 x3, 0x419f00, SweepSphereEdge x3). Removing Vec3's user-written operator= (header probe, restored) gives back exactly 466 (2054 bytes). It is a class-level effect: with every Vec3 assignment in this file spelled member-wise (`sph.c.x = sm.x; ...`, TriCollector's P.c / lo / hi / res from pos[] / cp fields; a private-operator= probe shows no other use in the TU) the user-operator= class still gives 1626, and the member-wise sph.c copy is byte-identical to `sph.c = sm`. Locally the original copies sph.c like the user operator= (fst / fstp floats; the implicit one copies through eax), so 466 was the better basin, not the local form. Not kept (no gain). Needs a header decision (NOTES iteration 226).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at both sites: no change.
// 2026-12-19 (iteration 272, ~75 compiles): 1626 -> 1009 differing (2050 -> 2058 bytes, original 2054), raw insdiff 351 -> 108 -/+ lines;
// EH data now identical (ehcheck: same structure, no hints) and the loop-1 / loop-2 registers are the original's (this esi, begin edi,
// org ebx, first ebp, t edx; loop 2 pa edi / pb esi / pc ebp). Levers, all plain source: `TVert* a, b, c` loaded in a, b, c order (the
// c, a, b order put first in esi: the whole this/begin/first rotation came from it); the loop-1 cursor as Closest 0x4193a0 writes it
// (`unsigned i = 0; Tri** it = hits.begin(); for (; ...; i++, it++)`: t in edx); sm copy-constructed from org then `sm.x += e.x; ...`
// (y / z become the original's int copies; the inline `sm += e` loads e.y / e.z first); mn / mx as Closest's `lo = *(ScenePoint*)pos`
// (identical); `ScenePoint e; e = org; e += dir;` (declare-then-assign: the pushes and e / dv copies in the original order); the unreferenced
// state-7 local is `ScenePoint p` as in Closest (frame slot ebp-0xc like the original; EmptyD z7 gave -0x38); the dead sphere is
// SceneSphere (identical bytes and EH); `ScenePoint& n = first->n` without the identity cast (identical). Left: the state-0 store /
// `xor ebp,ebp` sits after the dv copies (original: first thing after the pushes), `n.x * org[0]` loads org first, and the tail: edge is
// enregistered in edi from its init (`or edi,-1`, original immediate store) so outPt gets ebp (+1 byte per use) and the zero / copy
// registers follow; vz / inv slots swapped. Tried (no gain): first / last before e or d2 (L5/L6 2007-2025 B), first/last after the cursor
// (2032), separate loop-2 iterator (2025-2029), it / i declaration orders and for-scoped forms, hits[i] without it, names of sm / the state-7
// local (bytes unchanged; the slot follows the name), sm declare-then-assign, `sm += e` (e first), first->n without n (2025 / 1681),
// edge / bestT / bestTri orders, `*(ScenePoint*)outPt = hitPtV`, `*(ScenePoint*)outN = bestTri->n`, inv * v and x-first sqrt sums (identical).
// Intermediate (kept here as a record): with the c, a, b order, sm / mn / mx forms and `it` between mn / mx and the compares: 2054 B, 421 differing, 299 lines.
// 2026-12-19 (iteration 276, ~30 compiles): 1009 -> 922 differing (2058 B, original 2054), raw insdiff 108 -> 96 -/+ lines; EH data
// unchanged (ehcheck --nonmatching: same structure). Kept: e and dv declared together and assigned afterwards (`ScenePoint e, dv;
// e = org; e += dir; dv = dir;`), the spelling of the exact sibling Closest 0x4193a0 (`ScenePoint lo, hi; lo = *(ScenePoint*)pos;
// hi = ...`): the state-0 store and its `xor ebp,ebp` zero now come first after the pushes, as in the original (dv copy-initialised
// later put them after the dv copies). Tried without gain: first / last declared between sph and sm (926 / 100), `org[0] * n.x`,
// `((ScenePoint*)org)->x` reads in num, `ScenePoint* n = &first->n` (all identical: the x term still loads org first), `edge`
// declared then assigned / renamed (hit, kind, side) and inv renamed (k, scale, il, f, rl): identical; `*(ScenePoint*)outN =
// bestTri->n` identical; edge declared after hitPtV (907, but its store then follows bestTri's, against the original's order: not
// kept). Left: the sm sum schedule (sm.z store before the e.x add), `n.x * org[0]` operand order, and the tail: edge in edi from
// `or edi,-1` (original: immediate store, edge loaded late into ebp, outPt in edi, the zero in eax from the outPt test on, esi the
// copy scratch), bestTri's reload in the loop latch instead of the exit block, vz / inv slots swapped.
// 2026-12-22 (iteration 298, ~20 compiles, nothing kept, 2058 / 922): sizegap: the +4 bytes are all the tail register choice (edge in edi
// from `or edi,-1`, outPt in ebp: +1 byte per [ebp+0] use, `test ebp,ebp`), no instruction is missing; `--resolve --hidden` empty, x87check
// 0 differing. Not a count tie: dropping one edge store (probe) or declaring edge after hitPtV / before bestT keeps edge in edi. Tail x87
// order (rule, NOTES 293 / 295): the original loads vx / vy / vz before inv in the three products, so its v ranks above inv; scalars named
// before inv cannot (ours: inv first). A file-local `struct { float x, y, z; } v` filled and summed through inline helpers and named only in
// the products gives exactly the original's x87 order (inline-only fields, then named after inv) but spills v.y / v.z to new slots
// (raw 96 -> 225, renaming v does not move them); the products through an inline ScaleTo(out, x, y, z, k) (identical), a NormTo helper with
// the differences as arguments (2043 B), the differences written out per use (2062 B): worse. Open: the outer-region rank of outPt vs edge.
```

## 0x4193a0 `TriCollector::Closest`: retired fakematch tag (the local is `p` since iteration 231)

Moved from the source on 2026-12-25 (iteration 358).

```
#if 0 // 2026-12-15 (iteration 231): renamed, see the next line
    ScenePoint unused; // fakematch: the original unwind map has a storage-less destructible local here (EH state 4)
#endif
```

## 0x418b90 `TriCollector::Cast`: retired fakematch tag (RecipLength)

Moved from the source on 2026-12-25 (iteration 358).

```
// 1 / length of (x, y, z).
// fakematch: 2026-12-22 (iteration 307) one-site helper called at each of the three uses in TriCollector::Cast; a named reciprocal sorts before vx / vy / vz.
// The compiler shares the value, one sqrt is computed.
static __forceinline float RecipLength(float x, float y, float z)
{
    return 1.0f / (float)sqrt(z * z + y * y + x * x);
}

// - RecipLength written at each use instead of a named inv: the shared value sorts after vx / vy / vz, which also gives the vz / inv slots.
                float vx = e.x - outPt->x, vy = e.y - outPt->y, vz = e.z - outPt->z;
                // 2026-12-22 (iteration 307): the reciprocal is no named local (was `float inv = ...`: commit 75f23497), so it sorts after vx / vy / vz.
                outN->x = vx * RecipLength(vx, vy, vz);
                outN->y = vy * RecipLength(vx, vy, vz);
                outN->z = vz * RecipLength(vx, vy, vz);
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
                out->x = res.x;
                out->y = res.y;
                out->z = res.z;
// ----
                nrm->x = found->n.x;
                nrm->y = found->n.y;
                nrm->z = found->n.z;
// ----
                point->x = cp.x;
                point->y = cp.y;
                point->z = cp.z;
// ----
        float kf = (float)k;
        s.x = kf * s.x;
// ----
    direction->x = s.x;
    direction->y = s.y;
    direction->z = s.z;
// ----
                point->x = cp.x;
                point->y = cp.y;
                point->z = cp.z;
// ----
        float kf = (float)k;
        ss.x = kf * ss.x;
// ----
    direction->x = ss.x;
    direction->y = ss.y;
    direction->z = ss.z;
```

## 2026-12-28 (fakematch tags replaced)

ContactList: `ss.Clear()` and `ss *= 1.0f / ss.Length()` (tag gone), `dp = dv.Dot(t->n)` in both. Cause: `ss.x = ss.y = ss.z = 0` names the fields directly and gives them low numbers; through
the inline member they are numbered late. Contact with the same form is 9 bytes off (about 57 numbers too few in front); its spelling stays, with the cause in the tag.

## 2026-12-28 (second pass)

Contact and ContactList: `*normal = t->n;` instead of three component copies (same bytes). Contact 0x419770 with `s.Clear()` and `s *= 1.0f / s.Length()`: 4 lines, x squared before y; not moved
by lo / hi as `-= Vec3(r, r, r)`, hits.begin()[i] or *normal; everything else is worse. Cast 0x418b90: dv.Dot(t->n) 4 lines, also with sm and d2 as vector operations.

## 2026-12-28 (Cast: tag gone)

Cast 0x418b90: `t->n.Dot(dv)`, the normal first as in the sums of the second loop, instead of the reference with the sum written out. Contact and ContactList have the same order (same bytes
as `dv.Dot(t->n)`). Contact with `s.Clear()` and `s *= 1.0f / s.Length()`: still 4 lines, with 1 to 31 more locals too; Tri::Low / High in the box test 114 to 268 lines.

## Notes moved from the source (2027-01-01)

### TriCollector::Walk 0x418760

```
// std::vector<Tri*> as Walk uses it: push_back expands VC6's insert(end(), 1, x) inline, with _Construct,
// _Ucopy, _Ufill, _Destroy and size() left as calls (0x403140, 0x424320, 0x424350, 0x403130, 0x414460).
```

### TriCollector::Gather

```
            // The box test is TriCollector::Overlaps per axis. Its inline cost leaves the fill insert (469 nodes) out of the budget, so 0x4bc680 is called
            // as in the original.
```

### TriCollector::Cast

```
// What makes it match (tested step by step from traces, reference weights of hook 10725b42):
// - `continue` after the face hit instead of an else around the edge sweeps (922 -> 33, size 2054): the zero constant's web weighed 2 and had
//   only edi left, so outPt avoided edi (cost 100 * 2) and edge took it. With the continue its weight no longer counts against edi.
// - sph declared with e / dv, sm declared then assigned (33 -> 24, then the last 9 bytes): schedule of the sum.
// e and dv are declared together as the sibling Closest 0x4193a0 declares lo / hi: the state-0 store comes first, as in the original.
    SceneSphere sph; // declared with e / dv (its EH state marker is a scheduling barrier)
    Vec3 p; // unreferenced (EH state 7, ebp-0xc in the original), declared as Closest 0x4193a0 declares its state-4 local
            continue; // an else around the edge sweeps gives other register choices (see above)
```

### TriCollector::Closest 0x4193a0

```
// The state-4 local is unreferenced, so VC6 gives it a slot by symbol-table order, which depends on its name (bytes unchanged for every name); `p` gives
// the original's ebp-0xc.
// Loops use `continue` exits and declare-then-assign copies (SceneSphere P; P.center = *pos; P.radius = r; Vec3 lo, hi).
// Hit loop builds e1 by copy-ctor with pa/p1/p2 pointers up front; loop 2 walks headT itself; res copied last.
// res is a Vec3 and an unused Vec3 supplies EH state 4.
    Vec3 p; // unreferenced local (EH state 4; the original's unwind table shows this object): its frame slot follows the name, `p` gives ebp-0xc as the original
    for (; headT != 0; headT = headT->next) { // walks the list variable itself, as the original (one register)
```

### TriCollector::Contact

```
// Use `if (...) continue;` exits, not nested ifs (each exit is an EH-state restore, which changes register weights).
// Copy-construct dv/e1/e2 at first use; `SceneSphere P; P.center = *pos; P.radius = r;`; lo/hi stay declare-then-assign.
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the doubles, the float copy of the length and the second use of zv are for the bytes only.
        // `s.Clear()` above with `s *= 1.0f / s.Length()` here, as in ContactList, differs in 9 bytes: x is squared before y, because about 57 numbers too few are taken in front (c2trace).
```

### TriCollector::ContactList

```
// A `for (; t; t = t->next)` loop with `continue` exits keeps EH state 1 in dl; e1/e2 use the copy-ctor form.
// SceneSphere P is set up after the zero stores and before `t = head; n = 0;`.
```

## 2027-01-01 (tools/search.py, nothing replaced)

0x419770: 5,320 generated forms, none exact (9 bytes at best).

## Contact 0x419770, 2027-01-01

396 forms of the sphere test (written out, as a shared function of two spheres, sums in five orders) with `s *= 1.0f / s.Length()`: 9 bytes at best. The test as a
function shared with ContactList is exact in ContactList; in Contact 4 bytes differ.

## Contact 0x419770, 2027-01-01, second pass

About 37,000 more forms, none exact; the plain tail (`s /= s.Length()`, `s.Clear()`) gives 9 bytes, the square of x before that of y. The order depends on the amount of
code in front: with 57 or 58 unused temporaries more it is exact. Plain changes that move towards it: the sphere test as a function of two spheres (2 missing),
`lo -= Vec3(r, r, r); hi += Vec3(r, r, r);` (6), an index name per axis (23). Together with `s = Vec3(0, 0, 0)` the box form leaves 2 bytes, the order in which the
zeros are stored. Exact forms need redundant parentheses around a compared value, which is no gain.

## Contact 0x419770, 2027-01-02, third pass
About 20,000 more forms (the start of s, the box, the sphere test, the normal at the end, the axis tests), none exact; `s = Vec3(0, 0, 0)` with the box moved by a
Vec3 still leaves 2 bytes, the order in which the zeros are stored.
