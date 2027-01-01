# Attempt history: src/col_model.cpp (formerly src/unk_419f00.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x41b270 `void ColModel::Transform(float* m, float* t)`

2026-12-04 (rung 7): raw offsets replaced by typed ColTri members (v, n, d, c); the dec-before-spills diff stayed until the sqrt result got a named float `len` (~45 variants total), then exact.
2026-11-16 (Kimi, 2 rounds, 24 candidates): end-pointer, centre-pointer and index induction, counter recomputed from pointers, aggregate loop state, inline-helper body, scope destructors, first-loop local reuse, counter types and guard forms. Best was 6 insns at 695 bytes; nothing beat 1 insn.
Tried 2026-10-31 re-pass (11->1 insn): vertex loop as plain `for (k = n; k != 0; k--)` (fixes je/setup), Dot arg v[0] re-derived from tr+0x28,
Length as local c=z,b=y,a=x via `ColVec* q`, e1 from `float* p1 = &v[1]->x` (reproduces the dead add eax,4); only `dec ebx` still sits
before the two [ebp+8]/[ebp+0xc] pointer spills instead of after. Tried while/do/--i/i>0/unsigned/volatile c,tr,i/pointer-arith c++/tr++ order, permute -r 40 (no MATCH, best 1).
2026-11-14 pass (~30 more variants, still 1 insn): i-- inside for-comma/body-top/while/early --i, c++ before tr++, tr++/c++ folded into the call, comma increments, reusing n/k/i, m/t as loop vars, do-while (size 687), if-break loop (worse). idiom.py found no source form for dec-after-spills.
2026-11-16 pass (~25 more, all 1 insn or worse): m/t reused as loop pointers (86+ insns), counter as while/if-break/do-while-guard/i-- in body, ptr-arith forms, unsigned i, nTris cached, c/t order: dec stays before the spills.
2026-11-16 pass 2 (~20 more, all 1 insn or worse): ++tr/tr+=1/i-=1/i=i-1, decl order, n3 copy + if/do-while(--i) (moves mov ebx,esi and still dec first), while+i-- at end, reorder.py on loop body (no gain), idiom.py -e 'mov [..],reg; dec; jne' = 0 hits.
2026-11-16 pass 3 (11 more, no gain): store-placement rule probes (c-first/ptr-arith/tmp-next increments, no-op use of tr/c after increments, address-taken tr/c): original spills sit BEFORE dec like the preheader ones sit between test and je only when not sunk; no source form found.
2026-11-16 pass 4 (~18 variants): inline-helper advances (ref-param Adv/Dec: 702 bytes, 45 insns; value-returning NxT/NxC/Dc before/after dec, in for-update, temps): all still 1 insn, dec before spills.
2026-11-18: ~20 more (params m/t as the walked cursors with typed local copies: 698-715 bytes, 26-87 insns; cursors as for-comma vars, tr/c/i decl order, n as counter, i = i - 1, all-ref Nx3/Nx2 helpers: 702 bytes, 45 insns). Only b4 (n as counter) and the base keep 7 bytes; dec still precedes the two spills.
2026-12-03: ref alias of tr, c-before-tr, decl swap, byte-pointer advance, double n: 7 bytes or worse; dec still precedes the spills.

## 0x41b590 `void ColModel::ComputeSel()`

Was: NONMATCHING (see the history lines below)
Tried 2026-10-30 night: swapped compare shape (`lo > v1` else-arm, `v1 > hi`), hi loaded separately from lo, shared lo/hi locals, int mins/maxes, partial result kept in maxx, pointer-based loop, v2 re-read from v[]; 115->61 insns differ; still differs: original keeps the tri pointer in ebp with the counter spilled, ours spills the pointer; x/y/z register reuse (esi/edi/ebx) differs.
Tried 2026-11-01 re-pass: ~45 variants (induction pointer v as loop var with +16 steps, base 0x28/0x2c/0x30, for/while/end-pointer loops, volatile t/n/v0/v1, volatile v[1] reloads (matches the original's per-use reload, 413 bytes), separate xb/yb temps, unsigned char flags, lo/hi hoisting, combos); 61 insns stay (best 60 with volatile t); VC6 always spills the tri pointer and uses ebp as the shl/or scratch, original keeps the pointer in ebp and the counter spilled, so min/max registers rotate; Y/Z combine as shl 6/shl 4 instead of lea/or/shl.
Tried 2026-11-15 (r14): while (n--) + t = v + 0x14 step gives exact size 412 (352 differing bytes, 61 insns); if/else, v[1] temps, init order, v-as-induction (+12 TVert*), t-relative store, hi=lo=: no gain.
Tried 2026-12-04 (rung 7): typed ColTri/ColVert members (AXIS(x/y/z), t->v+1 induction, t->pad12 store), no raw offsets: still 412 bytes, 352 differing (61 insns). ~14 more variants (for/do-while/end-pointer, v0/v1 locals, hi=lo= chain, init order): none better; index/for(i) loops and end-pointer loops are worse (396-404).
2026-12-05 (rung 10): exact (352 -> 0 differing bytes). Four changes: the counted `for (int i = nTris; i != 0; i--)` loop with `t++` as in Transform (VC6 makes the &t->v[1] induction pointer itself); vertices read as t->v[k] at every use instead of v0/v1 locals; `maxy << 2` instead of `maxy * 4` (VC6 distributes the multiply form over the << 4); and the clears before the loads in AXIS (`mini = 0; maxi = 0; lo = ..; hi = ..`), which spills minz to the stack like the original.

## 0x419f30 (exact 2026-12-22, iteration 302)

```
// reason: logic complete; original uses an ebp frame and 2386 vs 2510 bytes (register allocation differs); throw type/ctor arity (orig takes 1 stack arg) unverified
// 2026-11-13 pass (490 -> 362 insns differ, 2234 -> 2307 bytes): edge insert unrolled x3 with top-tested search + id=e->id; tri cursor; ternary min/max; tr=(ColTriRaw*)tris+i with ti2; int-register vertex copy; unrolled final e[] fixup via tris member.
// Pass 2026-11-16 (L1): wverts stored after tris alloc via W local, p2/p3/p1 y,z int-bit copies, *to triOk cursor, srcT loaded inside the || test, V3D Sub returns used by X87Cross, DAT_005085xx update order 04,08,0c: 362 -> 350 insns, 2307 -> 2345 bytes (orig 2386); open: tri loop keeps this/tris base in stack slots in the original, tri filter cursor (orig edi=tp, ours tp+8), mesh reload from [ebp+8] after first test.
// Rung 10 2026-12-06 (Sonnet): 1932 -> 1442 differing bytes (2345 -> 2350 of 2386). Tri filter: remap stores read tp->a/b/c (orig [edi+4..0xc], not st[i]), `tp = VM->tris` loaded separately from st, p3 declared inside the second if and p1 after the p2 y/z bit copies (orig computes them lazily), edge 1 min/max as if (b < c) {..} else {..}, V/W locals for verts/wverts with nVerts cached in `nv`. Open: orig caches nVerts in edi (nVerts temp then wverts share edi, V on stack) while ours gives edi to V; orig keeps `table` in ebx and `this` in [ebp-0x10] in the edge loop; this ctor does not exist in 1.00 (v100.py: none).
// Tried 2026-11-01 re-pass: plain zeroing loops + no volatile mesh reload + volatile zero reg z improved 591->557 insns differ (2529->2489 bytes); memset, tri cursor, srcV hoist, z in loops, volatile p2.y/z all worse or equal; plateau far from 10 so no permuter.
// Tried 2026-10-31: memset zeroing, LV/LT/LL vector-ctor new[], volatile reload of the mesh param (VM), per-iteration verts reload, size CSE (630->591 insns); still differs: original keeps 0 in esi, frame 0x74 vs ours 0x80, and the tri-filter keeps p2.y/z in stack temps; Vec3-copy and EH-state variants all landed worse.
// 2026-12-08 (k2, size gap): re-deriving `tr = (ColTriRaw*)tris + i` after X87Cross in the normalise branch (orig reloads this->tris there, esi recomputed) 2350 -> 2389 bytes, 1442 -> 1393 differing; no effect: V/W as locals or members, nv via unsigned/copy/helper/const, nv in later loops, W declared early (orig keeps nVerts+wverts in edi, ours reloads [ebx] for the cookie and CSEs the size into a stack temp); worse: nVerts directly in new[] (1634), count as local loop counter (1540), tn temp pointer (1445). NOT MERGED (merge review 2026-12-08): the whole gain comes from the redundant `tr = (ColTriRaw*)tris + i;` re-assignment after X87Cross (steering in a non-exact function; without it 2350/1442; a named `float* n = tris[i].n` normal pointer gives 2410/1428). Lead: the original reloads this->tris after the cross product.
// 2026-12-09 (rung 2, w4): 2350 -> 2394 bytes (orig 2386), 1442 -> 1437 differing, insdiff --norm 380 -> 277 lines. Plain-code changes: loop counters scoped per loop (`{ int i; for ... }`, this/srcT frame slots now match the original at ebp-0x10/-0x14), srcT without the srcT0 copy, post-cross code reads `tris[i]` (TR) like the 0x41a890 sibling, normal via `float* n = tr->n` before the Sub calls, a/b/c and ia/ib/ic read in orders that fix the first-loop register order, u (dtor) / w (plain) swapped to the original's EH layout, edge insert `id = next; e->id = id; ... next++`, ColTriRaw.v ints. Open: tr lives in edi (orig esi, a copy `mov edi,esi` after the lea), b stays on the stack (orig ebx), nVerts/V/W in edi (orig nv edi, W edi), table in [ebp-0x3c] and this in [ebp-0x10] in the edge loop. No gain: pa/pb/pc as expressions, TR for SetTriple/radius/stores (worse, 380-520), *to=1 order, nv direct, W declared first.
// Merge review 2026-12-09: merged without the one-use `float* n = tr->n` alias before the Sub calls (steering; 277 -> 279 lines without it).
// 2026-12-09 (iteration 117, rung 2b): no gain, source unchanged (2394 vs 2386, 1433 differing, insdiff --norm 279). Tried ~45 compiles: a/b/c read straight from TR.v[] before `tr = &TR` in orders abc..cba (orig loads +0x28,+0x30,+0x2c = a,c,b into edi,eax,ebx; best 275-277 lines but 2396 bytes and 1516-1519 differing, ours puts a in ebx and tr in edi); declaration orders of a/b/c, ti2 removed, `id` declared outside EDGE, table/remap local copies, table const/EdgeEnt* (all identical output); edge search hi-first, while-form, id=next order, nested if/else (worse or equal); W size via nVerts member, unsigned, volatile nv, W/V order, W after tris (2386 bytes but wrong order, 1568 differing), verts/wverts stores after both news (the second new[] size stays CSE'd into a stack temp, `lea` + `mov [ebp-N],eax`, where the orig recomputes `mov eax,edi; shl 4; add 4`: that is the -16 byte hunk at line 142). Lead: orig keeps table in ebx and id in edi in the edge loop with tr in esi; ours has tr in edi, id in ebx and table on the stack.
// 2026-12-13 (iteration 135, rung 3b, ~60 compiles): 2394 -> 2389 bytes (orig 2386), 1433 -> 1268 differing, insdiff --norm 279 -> 134 lines. Plain changes: a/c/b read from TR.v[] before `tr = &TR` (so tr gets esi like the original), edge id stored through TR.e[K] (tris reloaded), edge insert `id = next; e->id = id; e->lo = LO; next++; e->hi = HI`. Together they gave the gain (each alone ~0). No gain: size-recompute for the W new[] (nVerts direct, nv copies, W before V, helpers; the -16 hunk), q via local ColVert* va (2386 bytes but 145 lines, wrong fld order), q via pa[] (worse, 181), cursor loop (622), a/b/c orders/unsigned, double kk, prefix-sum loop forms. Left: `float* n = tr->n` early (orig add esi,0x18 before first Sub) is steering; nVerts in edi for prefix loop; W size recompute; first EDGE jmp/reload tail.
// 2026-12-14 (iteration 146, rung 3b, ~30 compiles): 1268 -> 1242 differing, insdiff --norm 134 -> 124 lines, size 2389 (orig 2386). Natural change: the triOk cursor `to` replaced by `triOk[i] = 1` (drops the early ecx load of the cursor in the filter-loop preheader). No gain: `to` init in the for header / after st,tp / to++ at body end (128), triOk[i] store position, prefix-sum loop forms (while, cnt local, total-n), ey/ez int-copy interleave in the p3 block (scheduler output identical), W size via nVerts member / V via member / LW distinct type (2391, 216 lines) / forceinline NewV helper (138). Left: the -4 frame slot is the CSE'd `nv*16+4` of the second new[] (orig recomputes from edi, no spill); fsub vs int-copy scheduling in the p3/p1 distance blocks; *to-store scheduling after the remap stores.
// 2026-12-14 (iteration 153, rung 3b, ~40 compiles): 2389 -> 2380 bytes (orig 2386), 1242 -> 761 differing, insdiff --norm 264 -> 251 lines (match.py count). Natural changes: the first verts new[] reads the nVerts member while W keeps the nv copy (the second size stops being CSE'd into a stack temp: the -16 hunk is gone), the prefix-sum loop indexes remap[i] instead of a cur pointer. No gain: member-store group reversed (1254), nt copy for the nTris news, nv in the prefix loop, iz read after ey -= (1130-1269), p3 block int-copy/ex order (identical), q via pa[] (1028), q operand order (identical), TR.e[] in the e fixup (identical), filter loop tp = st + i (1849). Left: orig computes the W size after `xor eax,eax` (scheduling), `*triOk = 1` right after nTris++ (orig keeps the cursor store there), fld vert before fmul n in the plane-distance sum, edge-loop register ranks.
// 2026-12-14 (iteration 154, rung 3b, ~25 compiles): no byte gain (2380 vs 2386, 761 differing, insdiff --norm 251). Natural cleanup kept (identical output): ColTriRaw.v[] for the tris int stores/reads (no ti[k*16+N] raw offsets), `tr->n[1] = 1.0f`, ti2 alias dropped. No gain: `to` cursor with *to=1 after nTris++ (1637 differing), triOk[i]=1 reordered around nTris++/remap stores (identical or +3), q as const ColVert& (806), q operand order / single-expression sum (identical), wverts via &wverts[a] / reversed lea operands (identical), W local base (1238), table as EdgeEnt* (identical), nv after V (identical), while-form / swapped nVerts++ in the weld loop (identical / 767), iz read after ey -= in the first filter block (788). Left: cursor store timing, fld vert before fmul n, scratch register rotation (orig V size in edx, W size in eax; ours ecx/edx).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf: no change.
// 2026-12-17 (iteration 262, ~25 compiles): 761 -> 645 differing (2380 -> 2381 bytes, orig 2386), raw insdiff 278 lines: the plane distance is `tris[i].d = PlaneD(VP(&verts[a]), tris[i].n);`, the sibling 0x41a890's own spelling (old q lines in `#if 0`): the original flds the vertex before the normal. Same 645: TR.d =, VP(verts + a), VP(a + verts), n.Dot(vertex). Worse: q with tr->n[k] (1042), tr->n + tr->d (800), PlaneD(*(ScenePoint*)pa, ..) (1025), the centre copy as the sibling's `*(ScenePoint*)&centers[i] = *(ScenePoint*)tris[i].c` (828, 2378 B) or from ((SceneSphere*)tr)->center (1014). Real `std::logic_error(std::string("missing collision model"))` message (ReadBatch lever): 2580/942, the logic_error copy expands fully inline (the original calls assign(str,0,npos)); with 10-16 trailing discarded inline calls (probe only) 2382/762 with the copy's assign a call but the temp's _Eos inline (original: _Eos call): CStr/ErrStr kept. Left: first EDGE (original reloads hi inside the search loop and next at the found-path join, jmp + 3-byte reload = the size gap), `add esi,0x18` before the first Sub, fsub/int-copy scheduling in the filter blocks, triOk cursor store, [a*16+verts] base/index order.
// 2026-12-18 (iteration 264, ~110 compiles): 645 -> 55 differing, 2381 -> 2386 bytes (the original size), raw insdiff 276 -> 44 lines; EH structure unchanged. (1) Filter blocks: `Vec3 d = *p2; d -= *p1; if (d.SquaredLength() > eps)` (Vec3, not the POD S414Vec3: with S414Vec3 d.x is copied too and d gets its own slot, 1791): d shares the Sub temporary's slot at ebp-0x48 and every filter-loop slot (triOk cursor -0x18, iy/iz gone) is the original's (645 -> 471). (2) Edge insert as the inline function EdgeId with `int id = 0;` set only on the match break and `if (id == 0)` after the loop: the empty-slot exit threads into the insert, `next` is reloaded on both paths, hi reloaded inside the loop (the size gap; 471 -> 59). Insert order `id = next; e->id = id; next++; e->lo; e->hi` fixes the third edge's store order (59 -> 55, the old order 59). Identical bytes (kept, readability): ColTri-typed `tris[i].v[k] = &wverts[x]`, Vec3* pa/pb/pc (no casts in X87Cross/SetTriple), EdgeEnt* table, `tris[i].c` centre source. Not kept: `float* n = tr->n;` before X87Cross (the sibling 0x41a890's spelling; 55 -> 26, the `add esi,0x18` hunk; a one-use temp in a NONMATCHING function). No threading (tried, 2381-2406 B): `id = e->id; if (id == 0)` with `if (!e->id) break` / `||` / for(;;e++) / while(e->id) loops, `if ((id = e->id) == 0)`, `int id = e->id; if (e->id == 0)`, if/else id arms, id assigned at the loop top (threads but id in ecx: 571), `TR.e[K] = e->id` after an e->id-only insert (threads, 2386 B, 570-574: the join reloads e->id), return-based EdgeId/FindEdge splits (467-552), ternary with a NewEdge helper (2400). No change: 1-8 file-scope and 1-5 block-scope typedefs (not a symbol-count tie), `&wverts[a]` / `a * 0x10 + wverts`, centre copy as a Vec3 / ColLocal / ScenePoint assignment (589-605), z-first copy (27), PlaneD(*pa) (854). Left (55): lea base/index order at wverts[a], pa/pb/pc and the PlaneD vertex ([a*16 + verts] in the original), the centre copy (original: centers in eax, two loads ahead of the stores), the `add esi,0x18` n pointer.
// 2026-12-18 (iteration 265, ~90 compiles): 55 -> 18 differing (2386 B, the original size). ColSrcMesh::verts is Vec3*
// (`&vb[ib]`, no `(Vec3*)(vb + i * 3)` casts: identical); the weld copies are Vec3 assignments from VM->verts[i] (with a
// `Vec3* s` local in between 55 -> 59: the PlaneD x-term operand tie flips; without it identical); the named normal pointer
// before X87Cross as the sibling 0x41a890 writes it (55 -> 22, the `add esi,0x18` hunk); wverts / verts through loop-body
// pointers wv / vv as the sibling's `ColVert* wv = wverts;` (22 -> 18: the wverts[a] and pa/pb/pc leas; wv alone 25, vv alone
// 23; `wv + a` / `vv + b` spellings identical). Not kept: a shared inline TriNormal(n, p0, p1, p2) helper for both
// constructors (cross hunk fixed in both, but the PlaneD x-term tie flips in both: 0x419f30 26, sibling 0 -> 6; plain or
// __forceinline, reference or pointer parameters); wv / vv declared together at the top (854 / 1362); PlaneD through vv
// (848, vv lives across the calls) or a fresh `ColVert* vs = verts;` (18, identical), `verts + a` (identical); centre copy as
// a Vec3 assignment (604 / 810), through tr->center (780), through a ColLocal* cs = centers (41: indexed stores) or
// &centers[i] (598), a ColLocal struct copy (586, +1 B). Tie probes: file-scope typedefs and unused locals change nothing;
// renames of a/b/c, pa/pb/pc, n, tr change nothing; ANY dead statement in this function (`int dead = a * 3;`, probe only)
// flips the sibling's PlaneD x-term (0 -> 6 for 1..64 statements) and moves this one 22-44: the commutative ties follow the
// code compiled before them, not the symbol count. Left (18): the PlaneD vertex lea ([verts + a*16], original [a*16 + verts])
// and the centre copy (original: centers in eax plus the offset, then a 12-byte block copy two loads ahead; ours the offset
// in eax and one load ahead: the original's shape is a compiler-generated struct copy, but no typed source for it found).
// 2026-12-18 (iteration 266, 2 compiles, nothing kept): centre copy as `centers[i] = *(ColLocal*)tr->center;` (a struct copy from the
// record's own centre): 2401 B / 811 (the cast also moves the frame); budget went to the shadow-context typing. Left (18) as above.
// 2026-12-21 (iteration 286, ~12 compiles, nothing kept: 18): the centre copy as the exact sibling 0x41a890 writes it, Vec3::operator=
// (`*(Vec3*)&centers[i] = *(const Vec3*)tris[i].c`, probe with the casts): the copy takes the original's shape (x and y loaded ahead
// of the first store), but with ecx / edx swapped, and `this` reaches the normalise join in ecx (radius branch `mov ecx,[ebp-0x10];
// xor eax,eax`, the normalise branch's `mov eax,ecx` gone): 2383 B / 600. The same ecx / edx swap as MeshSet::Load 0x401cf0's Vec3
// copy (iteration 286): the original's centre copy is that assignment, what is left is a register preference, not the copy form.
// Also measured: a ColLocal struct copy `centers[i] = *(const ColLocal*)tris[i].c` (2387 / 586: VC6's block copy copies the source
// pointer, `mov eax,esi`, and loads nothing ahead), `ColLocal* cs = centers; cs[i].x = ...` (41: centers loaded into eax first as
// in the original, but indexed stores), `ColLocal& cs = centers[i]` (598), the centre copy before PlaneD (599), the copy first in
// the loop body (737), PlaneD over a `const ColVert&` overload (`PlaneD(verts[a], n)`, no VP cast: 624, lea still [verts + a*16]),
// PlaneD's line removed (probe: the copy stays unhoisted, 843).
// 2026-12-22 (iteration 287, ~40 compiles, 18 unchanged): kept (same bytes): the normalisation as the sibling 0x41a890's
// `ColVec& m = tris[i].n; m *= ...` (old lines in #if 0). The centre copy: every form that names the destination (Vec3::operator=,
// a free __forceinline SetV / SetC with reference or pointer parameters, `ColLocal& ce = centers[i]`, `ColLocal* cs = centers`
// anywhere in the body plus the copy, `centers + i` / `i + centers`) flips `this` at the radius / normalise join to ecx (radius
// branch `mov ecx,[ebp-0x10]; xor eax,eax`): 598-604. Only the component stores keep the join in eax. `ColLocal* cs = centers;
// cs[i].x = ...` gives the original's in-place `mov eax,[eax+0x1c]` (41: indexed stores, one load ahead), as MeshSet::Load's named
// deref does (iteration 287 there); the original's `add eax,edx` (centers + offset into centers' register) and the two-ahead copy
// need a named destination, so the original must also have something that keeps the join in eax (not found). Same 600 with a
// source pointer variable, a `vs = verts` PlaneD variable or both; a POD struct copy is a block copy (586, `mov eax,esi`);
// tr->center as the source 808.
// 2026-12-22 (iteration 289, ~45 compiles, 18 unchanged): kept (same bytes, readability): `ColTri* tr = &tris[i]` (the record's own
// type, as the sibling's `ColTri* t`) instead of the ColTriRaw view (old lines in #if 0). Where the named-destination forms differ
// (Vec3::operator= as the sibling writes it, 604): after the join the original has this, centers and the destination in eax
// (centers loaded in place, `add eax,edx` adds the i*12 offset in edx), verts in ecx; with operator= the destination coalesces with
// the OFFSET instead (offset / verts / destination eax, this ecx, centers edx), so `this` leaves eax. The exact sibling 0x41a890 also
// adds offset-first (`mov eax,esi; add eax,ebx`). Probe without `pad24 = 0` (this reloaded after the join): still ecx (755), so the
// post-join code decides, not the branches. operator= also flips the weld loop's [eax+edi-0xc] stores to [edi+eax-0xc] (a tie in
// earlier code). Same 604 (not a tie): 1-6 dead int statements at the function top, before SetTriple, PlaneD or the edge table; 1-4
// extra no-op inline calls; a separate class with its own operator= (user, `{ Vec3 p; }`, `: Vec3`); `centers + i` / `i + centers`;
// `Vec3* cs = (Vec3*)centers` named at the copy, before PlaneD or declared at the function top; the radius branch through tris[i]
// (610); n via &tris[i].n.x; ColTri* tr; `pa = &VP(&verts[a])` before PlaneD (36 component / 604). Component forms: `(centers + i)->x`
// and a `(const Vec3*)` source 18; `tr->center[k]` 782; `vv = verts` before PlaneD 18; weld copies component-wise 1274 / 1279.
// A __forceinline helper taking the base, the index and the source (`*(Vec3*)&c[k] = v`: 604; component stores through the named
// base c: 45, centers in place but indexed stores, as the named `cs` of iteration 287).
// Corpus: a register-to-register copy loading two ahead occurs in 2 of 1508 exact functions, both member copies (Pair::Assign
// 0x424300 `a = o->a; b = o->b;`, StageConstructPair 0x40c4a0 `new (p) StagePair(v)`): the centre copy is a member operator= / copy.
// Lead: a source form where the strength-reduced i*12 offset is the SECOND operand of the destination add.
// 2026-12-22 (iteration 290, ~25 compiles, 18 unchanged): kept (same bytes in all seven ColModel functions and in the ten other
// TUs that include unk_419f00.h): ColModel::centers is Vec3* (every user: eh vector ctor / delete[] with the folded empty Vec3
// ctor 0x490ad0 / dtor 0x402c90 and element size 0xc, Vec3::operator= in the sibling 0x41a890, a 3-float point in Transform
// 0x41b270); `new Vec3[n]` replaces `(ColLocal*)new LL[n]`, the sibling's copy loses its destination cast. The component
// copy stays (18). Not the add order (all 604 with Vec3::operator=, offset still the add's first operand): a ColModel
// accessor `Vec3& Center(int)`, a vector-like `Vec3* Begin()` + `*(Begin() + (unsigned)k)`, a 4-byte wrapper member with
// operator[] (int, or unsigned through begin()), `(*&centers)[i]`, `centers[(unsigned)i]`, a byte-offset form, operator=
// returning void (scratch vec3.h). Worse: `Vec3(tr->c[0], ..)` temp (824, 2413 B), `Vec3(*(const Vec3*)tris[i].c)` (634),
// `((SceneSphere*)tr)->center` (812), a FinishTri(ColTri&, Vec3& centre, const ScenePoint&) helper for PlaneD + copy (645).
// Corpus: base-first `add` of a member base and a strength-reduced offset in memory appears only under std::vector::operator[]
// (T_56b0b4::ReleaseDevices / CreateEffects); raw member pointers give offset-first (CarRain::Render `&drops[i]`).
// 2026-12-22 (iteration 296, ~20 compiles, 18 unchanged, nothing kept): integer analogue of the refined naming rule (NOTES iteration
// 295) for the two reversed adds (PlaneD's `[verts + a*16]`, original `[a*16 + verts]`; the centre add offset-first, original
// centers-first). Both reversed adds pair a this-member pointer with an optimizer temp (the a*16 CSE in edi, the strength-reduced
// i*12 in [ebp-0x24]), and in both listings the two sites run opposite to each other, so a single rank flip would explain both.
// No naming moves either: the edge loop's `i` as one function-scope counter first named in the filter loop (older than centers;
// identical bytes, frame included); centers reached only through an inline accessor `CentresOf(this)` at the allocation and the
// copy (inline-only leaf, identical); typedef counts 9, 12, 15, 19, 23, 27, 31, 36, 41, 46, 51, 56, 60, 63 before the marker (all 18,
// 0x41a890 stays exact: no symbol-count tie). Rule 4 would predict the original's PlaneD order from `a` named after verts, but the
// operand there is the CSE temp, not `a` (the rule excludes optimizer temps, NOTES iteration 293). Re-measured: the sibling's
// operator= copy (`centers[i] = *(ScenePoint*)tris[i].c`, probe) 2383 / 604 (this to ecx at the join, add still offset-first).
```

## 0x419f30 `ColModel::ColModel(MeshModel*, int)`: retired fakematch tag

Moved from the source on 2026-12-25 (iteration 358).

```
// fakematch: 2026-12-22 (iteration 302): EdgeLengthSq is Vec3::SquaredLength with an explicit float conversion of the sum (as Vec3::Length
// has). The original probably has it in the class; there it changes no other function except StageConfigLoader::LoadConfig 0x411600
// (exact -> 3 bytes, a register tie), so it is a file-local helper here.
static inline float EdgeLengthSq(const Vec3& v) { return (float)(v.x * v.x + v.y * v.y + v.z * v.z); }
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
        TVert* wv = wverts;
        tris[i].v[0] = &wv[a];
        tris[i].v[1] = &wv[b];
        tris[i].v[2] = &wv[c];
        TVert* vv = verts;
        Vec3* pb = &vv[b].position;
        Vec3* pc = &vv[c].position;
        Vec3* pa = &vv[a].position;
// ----
        m *= 1.0f / (float)sqrt(m.z * m.z + m.y * m.y + m.x * m.x);
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline float PlaneD(const Vec3& a, const Vec3& n) { return a.z * n.z + a.y * n.y + a.x * n.x; }
```

## 2026-12-28 (fakematch tags replaced)

Both constructors (0x419f30, 0x41a890): `CrossInto(*pb - *pa, *pc - *pa, tris[i].n)` instead of `float* n = &tris[i].n.x; X87Cross(n, &((const Vec3&)(..)).x, ..)` (two tags gone).
Cause: the result is the last parameter, so its address is evaluated first; with the result first, references or pointers alike, 33 bytes differ; as a member function 850.
ColCross of Transform 0x41b270 was the same function with pointers; the one definition is CrossInto in include/x87_cross.h.

## 2026-12-28 (audit of the replaced tags)

Both constructors: `tris[i].n *= 1.0f / tris[i].n.Length()` without the reference; Transform 0x41b270: the same for `tr->n` in place of the written-out sqrt, and no block round the vertex step; exact.

## Notes moved from the source (2027-01-01)

### EdgeId 0x419f30

```text
Edge-table lookup/insert for one triangle edge (lo < hi), returns the edge id (1-based). `id` is set only on the
match path (0 otherwise) and the insert tests `id`: VC6 then threads the search loop's empty-slot exit straight into
the insert (the original's `je` past the found-path test) and reloads `next` on both paths.
```

### ColModel::ColModel 0x419f30

```text
Builds the model from a mesh: keeps the triangles with a surface number below 17 and three sides longer than 0, and the vertices they use, then makes
planes, bounding circles and the table of shared edges. A triangle without a circle gets surface 0x13 and makes `valid` 0.
Throws std::runtime_error for an empty mesh. The second argument is not used.
Exact. The two address adds (the vertex of DotZYX, the centre) are ordered by the numbers of their temps, which count the
distinct expressions before them. What matters: the squared length's float conversion, V and W read back from the
members after the allocations, and `tris[i].` reads in the edge and edge-pointer loops. The centre is copied whole,
as in the sibling 0x41a890.
History: analysis/history/col_model.md
```

### ColModel::ColModel 0x419f30

```text
The edge vectors are one Vec3 d (copy, -=, SquaredLength): d shares the first Sub temporary's 12-byte slot
(ebp-0x48), VC6 forwards d.x from p2 and copies y/z with integer moves.
```

### ColModel::ColModel 0x41a890

```text
`CrossInto(p1 - p0, p2 - p0, tris[i].n)`: the right argument runs first and lives across the second operator call
(state 8 at the e2 slot), the left one has no state.
Builds the model from the box of a mesh: with b = 0 a box (8 vertices, 12 triangles), else a roof shape whose two upper vertices are in the
middle of the length (6 vertices, 8 triangles). `a` is not used.
Why it matches: after the SetTriple call every access goes through tris[i] (not t), so t dies and VC6 reuses esi for the address of n; the SetTriple args read tris[i].v[k]; p1 is declared before p0 (load order); e2 is declared before p1 and the Sub temporaries sit in a {} block (e1 destructor state ends before the normalisation); this puts e2/e1 in the original frame slots.
History: analysis/history/unk_41a890.md
```

### ColModel::ComputeSel 0x41b590

```text
Notes for each triangle which of its vertices have the smallest and the largest x, y and z (four bits per axis, `sel`).
Counted `for (int i = nTris; i != 0; i--)` with `t++`; read vertices as t->v[k] at each use; `maxy << 2`, not `maxy
* 4`. In AXIS clear mini/maxi before the loads (spills minz to the stack like the original).
History: analysis/history/col_model.md
```
