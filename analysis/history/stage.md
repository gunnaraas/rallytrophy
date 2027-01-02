# Attempt history: src/stage.cpp (formerly src/unk_40c790.cpp)

## 0x410720 (exact 2026-12-22, iteration 310)

```
// 2026-12-05 (rung 10, dead-log pass): DEBUG_LOG("loading lake textures") at the top of the water-texture block (1.00 position): no byte changes (2112/895), not kept.
// Merge review 2026-12-09: merged the waterfall-first arm order only (else-if chain kept, plain return kept): 2101 bytes, insdiff 472 -> 305. NOT merged: plain ifs for the name tests (95 lines with the field-pointer read, 126 without) run compares the original skips (it jumps to the join after a match), and the `const char** pn` field-pointer read in MatName is a one-use pun (steering; 259 with the else-if chain).
// Tried 2026-10-30 night: p reads via volatile pointer (PV) + kindv re-read in waterfall block gave 167->126; kind still not in edi (any non-volatile kind folds the cascade), 2-3 block store order/ push 0x30 placement and Vec2 copy order differ.
// Tried 2026-11-01 re-pass: kind re-read as local in waterfall cmp, shared goto STORE tail for the 3 TexScroller blocks (126->106); address-taken/volatile-ptr kind, volatile-store kind, water-block tail variants no help; still differs: kind not in edi in prologue/cascade, 2/3-river store order (zero stores sit before ds loads in original), water block own store tail merges here, name-string ctor Vec2 copy order.
// 2026-11-16 r26: water loop `int lo = i % 10;` first + `slot[i] =` (idiom: remainder before quotient, no slot++) 106->89 insns, loop now exact; reorder.py found nothing; river2 local texture loads, kind0/kindv init orders (3+3 variants) worse.
// 2026-11-17 (89 insns, unchanged): hunks are a consequence of kind not in edi (ours puts const 5 in edi in river2); no lever: store-group helpers (Z4/F2/Z2/T/O4), early t0/t1 loads, kind re-read/reassign/merged with kind0, m[] group reorders, (kind^5)==0 all 89-104.
// 2026-11-18: H2/H1 retried: `register int kind`, split decl/assign, `kind = kindv; kindv = kind`, switch(kind) all 192/192/193/499 vs baseline 192 (no gain); H3 not reached.
// 2026-11-18 round 2: S1/S2/S4 __forceinline store-group helpers (1.0 x4, 0xf x2, zero x4, zero x2; water 3 groups; waterfall left flat, helpers there +2) 192 -> 166 (raw 172); source order of independent stores is ignored by VC6 (all 120 permutations equal); remaining = kind-in-edi, m[0]/m[1] load + 0xf reg (ecx vs eax), water/waterfall tail merge.
// 2026-11-18 water-tail pass (30 compiles): the two tails are not identical in the original (A: reload,store; B: reload,xor,store) so VC6 cannot merge them; ours merges the water store into the shared STORE tail. Direct PV[5]=new, p[5]=, typed/volatile store casts, StageAnimator* w, MkW forceinline helper, return/goto END in arm, explicit if(w)/else store 0 (+11..+33 bytes, epilogue duplicated), hand-expanded operator new, own PV[5]=new per scroller site (+33): all 172 raw/-17 or worse. Gap unchanged.
// 2026-11-18 LEVER8: one variable `kind` (init m[0x2f], stored to kindv, re-assigned `kind = kindv` inside each waterfall/water arm and again after the waterfall load block) puts kind in edi like the original; PV = plain p (param is already a stack slot). 2111/911 -> 2112/895 bytes (2110/890 with `kind==2` at the sx select but gap 18).
// 2026-12-08 (iteration 81, j6, ~45 compiles): call and store counts equal the original (46 calls, 83 [esi] stores), so no missing statement; the 16-byte gap is the water block's private tail pair (A: reload,store,jmp END; B: reload,xor,store,jmp END) which ours merges into the shared STORE tail: cross-jump runs after register allocation and merges when regs match (ours ecx, original water ecx / shared edx), and the shared reg flips with the register rotation after the river/waterfall texture loads (original loads tex1/tex2 late into eax/ecx with 0xf in ecx; ours hoists tex2 into edx and 0xf into eax). No effect: return/volatile/typed store on the water arm, kind in an int[1] or ref-helper (threads the cascade, +55), kind==2 at the sx select (2110/890, kept), kind reassign moved/removed (+45), tex-load source positions, sx/vx order in the arms, ternary cascade.
// 2026-12-08 steering cleanup: removed volatile `namep` (raw 0xa8 pointer, now m[0x2a] re-read like the other m[] fields) and `volatile int kindv` (plain `kind = 2/3/6`): 2110/890 differing -> 2101/1281. The kindv spill bought the cascade-join reload and ~390 bytes; restore if the rest ever matches.
// 2026-12-08 natural-form pass (4 compiles): MatName(m) forceinline helper for the name-or-default read + else-if cascade: 1281 -> 1278; a break-out cascade gave the same; kind stays unspilled (cascade still threaded).
// 2026-12-08 (iteration 85, n5, ~20 compiles): waterfall block moved last under `if (kind != 2 && kind != 3) { 4/5/6 chain } else { waterfall }` (the original lays the river/water blocks out first, waterfall last, with cmp 2/3 je W): 2101/1278 -> 2107/1260. Kind still threaded through the cascade (arm kind=2 falls straight into the waterfall block) where the original joins and reloads edi from [esp+0x10]; no effect: forceinline EffectKind() helper with single or multiple returns (2098..2143), goto KIND join, struct/int[1]/unsigned/long kind, copy `k2 = kind`. Only volatile blocks the threading.
// 2026-12-09 (iteration 102, w6, ~80 compiles): insdiff --norm 472 -> 95 (2107 -> 2155 bytes, 1260 -> 1261 differing). Two levers: (1) MatName reads the name through a field pointer (`const char** pn`, `*pn ? *pn : default`): VC6 no longer keeps m[0x2a] in edi across the three compares and reloads it per arm like the original (alone 472 -> 313 with else-if); (2) the cascade as three plain ifs and the waterfall block first in source (`if (kind == 2 || kind == 3)`): the layout now matches the original (waterfall block physically last, EH states waterfall 0/1, river1 2/3, river2 4/5, water 6/7). Left: arm 1/2 fall through into the next test (original jmps to the join, but any else-if/goto/do-while/ternary/forceinline-cascade threads the compare away again, 313-318), water arm A/B tails duplicate the epilogue instead of `jmp END` (return/goto END in the arm: no effect), zero-store group scheduling in the river/waterfall blocks. `(unsigned)(kind - 2) > 1` in the else-if form gives 87 but changes the compare shape and the EH state order: not kept. Switch forms 388-497.
// 2026-12-14 (iteration 146, rung 3b, ~42 compiles): insdiff --norm 305 -> 97 (2101 -> 2155 bytes, 1278 -> 1261 differing): cascade back to plain ifs (waterfall-first layout) and MatName reads the name twice through a file-local typed view (MatNameView, no local: VC6 reloads it per compare like the original); GetVector2 results copied by typed fields instead of the EffectUV pun (same code). No effect: else-if with the view (261), flat or reordered river store groups (97-117), tex loads before/after stores, water arm goto END/return variants (A/B tails still clone the epilogue, the +27 bytes), y-before-x or by-value Vec2 copies. Left: arms 1/2 fall into the next compare instead of jmp to the join, river tex-load/0xf register rotation, water tail epilogue clones.
// Merge review 2026-12-14 (iteration 146): kept only the typed ConfigVector2 field copies (de-pun of *(EffectUV*)&): 2101 -> 2107 bytes, 1278 -> 1246 differing, 306 lines. NOT merged again: plain ifs for the name tests (the original jumps to the join after a match; see the 2026-12-09 review) and the MatNameView double read (2167 bytes / 1077 / 259 lines with the else-if chain; a pun view, steering while not exact); the water-arm `return;` is kept.
// 2026-12-14 (iteration 154, rung 3b, ~42 compiles): MatName as `n = name; if (!n) n = default; return n;` and river1 texture loads moved after the tail stores: insdiff --norm 431 -> 412 lines, 1246 -> 1245 differing (2107 bytes unchanged). No effect or worse: C-style `else kind = m[0x2f]` (2098/1298), `!call` tests, double-read MatName via m[] (same as base), field-pointer volatile read (2167/1097/348, steering), river/waterfall TexScroller args read directly (2046..2095, +20 lines), river2 loads late (1253), reversed river tail stores (1239 bytes but 429 lines), waterfall loads late/mid (2159 / same), water m[1] moves, kind==3 selector, unsigned kind. Left: kind not in edi (name reload per compare), arms 1/2 fall into the next compare, water tail epilogue clones.
// 2026-12-22 (iteration 309): the mesh and its material are the real DynamicMesh and Sprite (was int* words: m[0x18] = 0x3f800000 ...): the colours through
// Sprite::SetColor, the name through std::string::c_str(), which re-reads it at each compare as in the original. 2107 -> 2129 B (original 2128), insdiff 366 -> 281 lines.
// The waterfall branch is first in the source (its EH state is 0). Open: the original's first two arms jump to the join before the `kind == 2 || kind == 3` test; VC6
// threads our first arm into the waterfall block, which moves that block up (about 170 of the 281 lines). 120 forms of the kind test (helpers, copies, enum, switch,
// predicates): none stops it. Plain ifs for the three name tests do, but run compares the original skips. Previous lines: commit 2a5c8915.
```

## 0x40f390 StageGrid::FillCells (exact 2026-12-23, iteration 318)

```
// reason: built 2370 vs 2340 bytes, frame 0x80 vs 0x78, 411 insns differ (844 insdiff lines); regalloc: orig keeps gx/gy in eax/edx and cell in ebx, ours gx in edi.
// 2026-12-08: removed the five `*(volatile float*)&diag` reads (plain diag): 2370 bytes / 2150 differing, identical to the volatile version (steering bought nothing).
// Tried 2026-10/11: decl order, this-> direct, pointer-walk/count-down loops, volatile g, cols/rows locals, rd at function scope, cell at function scope, diag sqrt operand orders (no effect).
// Residual: gx/cell slots swapped (orig gx -0x1c, cell -0x2c), diag prologue fld order, loop-2 obj spilled to its own slot (frame +8).
// 2026-11-17: `Vec3Slot p` declared at the top of the type-list loop body (before obj), not inside the != 2 arm: 521 -> 411 insns, invW/invH slots match.
// 2026-12-05 (math.h f-wrapper sweep): no gain: sqrtf at all three sites gives 674 -> 670 insdiff lines but 2148 -> 2149 bytes (size gap +30 unchanged); not kept.
// 2026-12-06 (vector sweep, not kept): the cell is a StageLoader (0xb0 bytes, std::vector<int> w0..w4 at 0x60..0xa0; the raw size/index forms match the original's size() shape). Any std::vector inline in this function (w0.size() in the loop heads only, or operator[] only) stops VC6 strength-reducing the inner x/y loops that the original strength-reduces: 2370 -> 2110..2145 bytes (orig 2340), 411 -> 606..624 insns. So the original did not call vector inlines here.
// 2026-12-06 (rung 10, Sonnet, ~60 compiles): 674 -> 628 insdiff --norm lines (bytes still 2370 vs 2340). Levers kept: `x1 > g->cols` / `y1 > g->rows` operand order (-30 lines) and `float dx = FV(c, 0); dx -= FV(obj, ..);` split subtraction in all five loops (-16; gives the original's fld c / fsub obj). Findings: the header-vector conversion does not apply here (FillCells touches no records48/records2c; GridPtrVec is Build-only); typed StageLoader/GridCell vectors (all five lists or loop 1 only) again lose the inner-loop strength reduction (2109..2142 bytes, 960-1050 lines) because VC6 then enregisters cell/obj/this instead of the original's cell(ebx)/x0(edi)/cell-ptr(esi): the real gap is register priority (orig keeps cell in ebx and gx in eax/[ebp-0x1c]; ours gx in edi, cell spilled). No effect: register/const BYTE* cell, address-taken gx, hoisted/reordered gx/gy/i decls, int i, alias cell copies, CellAt forceinline helper, obj/lim as function-scope variables, operand-swapped radius+obj sums, ch/cw diag forms. A `#define obj <elem->node expr>` in loop 2 (no named obj) gives 619 lines/2367 bytes but is a re-read hack, not kept.
// 2026-12-09 (rung 2, ~200 compiles): loop 2 d2 as `dx = FV(c,0)-p.x; dy = FV(c,8)-p.z; dx*dx+dy*dy` (the original's fld c/fsub p order) and loop-2 bounds order x0,y1,x1,y0 (24 orders tried per loop): 518 -> 504 insdiff --norm lines, 2150 -> 2091 differing, size 2370 -> 2367. No effect: cw/ch/diag operand forms, gx/cell/gy declaration forms and positions, struct {y,x} for gx/gy, volatile/address-taken gx, extra cell reads, p position (arm/function/cell scope: 627-666 lines). Cause left: the original keeps cell in ebx and gx in memory/eax, ours puts gx in edi (frame 0x80 vs 0x78; loop-2 obj in ebx then spilled).
// 2026-12-09 (iteration 120, rung 3b, ~75 compiles): diag as `float s = ch * ch; s += cw * cw; sqrt(s)` (accumulated form) fixes the diag prologue hunk: 504 -> 502 insdiff --norm lines, 2091 -> 2090 differing, size unchanged 2367 (kept, natural). Also with `lim = diag; lim *= K; lim += r;` in all five loops: 484 lines (diag-first fld order) but not kept (steering, no byte gain). Found: `x1 = x0 + nx * 2` (fewer gx refs) flips cell into ebx and g into edi/ecx (all x: 651 lines, subsets 482-733, best mask loops {2,3,5} 482 at 2371), so the cell/gx priority is count-sensitive, but g then leaves esi and the prologue differs; same for y1 = y0 + ny*2 (742-792). No effect: (void)cell refs, duplicated head tests (folded), gx/gy decl forms (in-loop, for-init), cell index operand order, volatile gx/gy/cell (610-750 worse), i++ once after if/else (616), lim operand order/double/after-loop square/volatile square, double ch/cw. Left: cell(ebx)/gx register choice with g kept in esi at entry; loop-2 lim fp block scheduled around the XformT arg setup (orig contiguous); else-arm i++ tail.
// 2026-12-14 (iteration 147, rung 3b, ~100 compiles): 771 -> 644 insdiff --norm lines, 2090 -> 1694 differing, size 2367 -> 2349 (gap +27 -> +9). Kept (natural): ch declared before cw (diag prologue fld order); 0.5f/1.0f/100.0f/25.0f literals for DAT_004e138c/1348/13d4/13d0 (exe values; lim's fld diag; fmul const); loop 1/2 obj typed SceneNode* (boundsA.c/.d, type, local.m, position: g->radius now loaded first); the five lists read as StageIntVec Size()/first[i] through the CellLists view (gx/cell slots -0x1c/-0x2c and esi=g at entry now as original); loop-2 `Vec3Slot p` declared right before X87XformT inside the != 2 arm (frame and the else arm's missing EH store as original, state-0 store placement). No gain: separate loop counters, one i++ after the if/else, int i, x0/x1/y0/y1 orders in loops 1/3, else-arm c forms (c + 0xc in loop, k index, CellLists step), RoundF as one __asm block/inline, margin as a plain float copy (+1 byte), this vs g, cell index forms, diag from g-> directly; real std::vector size() (StageLoader w0..w4) still loses the strength reduction (2142 bytes); retyping StageLoader::w0..w4 as StageIntVec breaks a matched ctor/dtor in unk_40c280.cpp. Left: register names in the list loops (orig cell ebx, i ecx, list begin esi, x0 edi; ours cell edi, i esi, begin ecx, x0 ebx), frame 0x7c vs 0x78, else-arm c init before the n test and n in a register.
// Merge review 2026-12-14 (iteration 147): merged as reported. CellLists is a second view of the StageLoader cell layout (pad[0x60] + StageIntVec list[5]); it replaces ten raw IV(cell, 0x64..0xa8) offsets. The clean fix (StageLoader::w0..w4 as StageIntVec) breaks a matched ctor/dtor in unk_40c280.cpp.
// 2026-12-14 (iteration 156, rung 3b, ~16 compiles): loop-2 arms written `if (obj->type == 2) { all-cells arm } else { transform arm }` (arm order swapped, same behaviour): size 2349 -> 2342 (gap +9 -> +2), differing 1694 -> 1682, insdiff --norm 644 -> 661 (arm layout now differs from the original, which has the != 2 arm first). Kept (natural). No gain: for-header i++ with no per-arm i++ (+20..+30 bytes), else loop as if(n>0)+do/while (+21), else loop with c in the for header (identical), named dist temp before InsertA (+12), `int ent = list[1].first[i]` local (626 lines but 2128 differing, not kept), cols*rows operand order. Left: i/cell/n register assignment in the list-2 loop (orig i edi, cell ebx, n spilled), InsertA arg evaluation order (orig loads obj then entry before the fsub).
// 2026-12-14 merge review: NOT kept: the swapped arms invert the original's block layout (the original lays out the != 2 arm first) and insdiff rose 644 -> 661; size alone does not justify it.
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at all three sites: no change.
// 2026-12-22 (iteration 312, colouring traced; code unchanged, 2349 / 1693): the loop-1 x0 web (priority 880) is coloured before the piece of the cell web (1112,
// which exists only after the loop 3-5 inner pointer webs, 832 / 800, are coloured) and takes ebx, so the cell is left with edi. The original needs x0 unable to
// take ebx, or below 800. Test: y0 / y1 declared before x0 / x1 in loop 1 puts x0 in ecx and the cell in ebx, but 2359 / 1988 (x0 is edi in the original).
// No gain: ~440 forms (continue, typed cell / c, counter per loop, x0..y1 / clamp orders per loop, clamp forms, shared locals, else-arm loop forms).
// 2026-12-23 (iteration 318): exact. The cell is one GridCell with std::vector lists (size() / operator[]), the list objects are
// their real classes, loop 2 declares x0, x1, y0, y1 like the others and steps i in the for header, and `this` is used directly
// (no `g` alias). The older findings above about vector inlines and the loop 2 order belong to the view types. Previous lines:
// commit 66df2da8. TimedLists takes `int`, hence the pointer casts; its 5th vector is pushed through StageVecs5 (0x40c280).
```

## StageGrid::Build 0x40fcc0 (exact since 2026-12-23, iteration 324)

Moved unchanged from the comment above the function.

```
// 1720 vs 1716 bytes: logic, calls and x87 blocks match; inline-asm helper argument stack slots and the loop-invariant ebx=0 register differ.
// Tried 2026-10-30 night: 292->187 via `float r2 = rr*rr; if (len < r2)` and local GridPtrVec* r/a for the two Ins calls; loop forms/goto/declaration order/pragma flags (a,g,w,t,y,s) no effect; still differs: original loops are unrotated (head test once, i/ebx=0 in regs) and GridInsert block layout/slots.
// Tried 2026-11-01 re-pass: ~25 variants (while/for-header/goto loop heads, volatile zero local for the ebx=0 compare, i/made/attached/ScenePoint/r,a declaration order, self pointer, ++i in progress expr, volatile flags, len-after-r2); none below 187 insns differ; still differs: loop-head layout (original unrotated, i in ecx, ebx=0 live) and GridInsert block layout.
// 2026-11-13 pass: 187 -> 87 insns differ (1722 -> 1709 bytes): loops as `while (1)` + break (unrotated), `++k` in progress expr, GridInsert std::max(1,s) order, e/P!=f/last=e+1 forms, per-loop v=&c->records..; left: ecx/eax regs for nodeFirst[k]->node, branch-3 `mov ecx,eax; add eax,-4` vs lea.
// 2026-11-17: 92 -> 84 insns (1709 -> 1710 bytes): k shares i (one loop var), allRefs.Ins direct, GridInsert f=last;--f. Left: i/made slot swap (made outranks i), orig `mov ebx,eax` nodeFirst copy, `add eax,-4` vs lea/sub (VC6 normalizes += -1 forms), j*0x48 operand order.
// 2026-11-18: 21 -> 19 insdiff --norm lines: first-loop body wrapped in { } with `i++` after the closing brace (store lands after the ScenePoint dtor state reset, fixes H3). Failed: add -4 vs sub -4 (f-1, f+=-1, char/unsigned casts, M param, helper Adv, lea forms: VC6 always emits sub/lea), nodeFirst copy ebx (local nf, helper Front, g/n locals), Slot3 element reg (n/g locals), allRefs.Ins via local a/e (worse), made declared inside block (no change norm, raw worse).
// 2026-11-18 round 2: real std::vector<int>::insert(end(),1,x) / push_back / std::copy_backward(P, last-M, last) / CB() helper / M param / static const 1: all keep `lea eax,[ecx-4]` or `sub eax,4` (real insert: 501 lines, push_back 316). `add eax,-4` appears in matched RecPool::Grow only for the Ucopy(last-M,..) call argument.
// 2026-12-06 (rung 10, Sonnet): 19 -> 2 insdiff --norm hunks (1714 -> 1716 bytes = original size, 1200 -> 29 differing bytes). Levers: the three hand twin pairs (objFirst/objLast, cell and grid nodeFirst/nodeLast) are real std::vector members (header), so `i >= objs.size()`, `!cell->nodes.empty()`, `nodes.front()->node` give the original's size()/empty() shapes and the `mov ebx,eax` copy; refs/allRefs are a GridRefVec (std::vector<GridRef*> + out-of-line Ins 0x4bc680) used as `GridRefVec* r = &cell->refs; r->Ins(r->end(), 1, made)` and the same through a local `a` for allRefs (local this pointers give the original's lea-ecx-before-push-1 order); second loop `unsigned int n = nodes.size();` before `++i` in the progress expression. Only left: both GridInsert `last - 1` sites emit `sub eax,4` where the original has `add eax,-4` (re-tried f--, f -= 1, &f[-1], f + (-1), char/int casts, d - 1, real std::copy_backward: no change).
// 2026-12-06 rung 10 corpus pass (~45 compiles, still 29 bytes): every in-place form of `f = last - 1` (f += -1, f + -1, unsigned/int M variables, GridInsert taking `unsigned M` like the real insert(P, M, X), char* arithmetic, own copy_backward template, forceinline Minus/Back helpers) compiles to `sub eax,4`; forms that name the source separately (d - 1, last - 1 into a new variable) give `lea eax,[ecx-4]` (478 differing bytes). The corpus shows `add reg,-4` only as the pushed ARGUMENT `last - 1` of the _Ucopy call (RecSlot/HashPool/TimedLists vectors), never for a loop-entry pointer; real vector<int> copy_backward (TimedLists::PushC 0x40b560) emits lea. VC6 insert reads _Last directly: `_Ucopy(_Last - _M, _Last, _Last); copy_backward(_P, _Last - _M, _Last); fill(_P, _P + _M, _X); _Last += _M;`.
// 2026-12-08 (z1, ~55 compiles, 29 -> 12 differing bytes at 1716): loop 1 var i, loop 2 reuses i (store to home), loops 3/4 share ONE other var `k` (i/k split fixes loops 3-4 register style and i/made/rec slot sharing); made declared in its block; GridFrac inline helper (no effect). Left: fild temp slot (orig [ebp-0x14], ours -0x34 / i home -0x10), `push ecx` vs fidiv order in loop 2, two `add eax,-4` vs `sub eax,4`. Failed: loop-2 own var q/k (loops 3-4 register style flips, 360+), int done locals, j/m ints (39). (Merge 2026-12-08: the no-effect GridFrac helper was dropped, still 12.)
// 2026-12-08 (a2, ~12 compiles, still 12 at 1716): function-scope int temp t/u for the fild value (t = i + 1 / t = ++i, one or two vars), function-scope n, `++i;` before the division (34), (float)(int)n / int n / inline nodes.size() / (i + 1) in loop 2 (773-826, size drops): no change in the fild slot or push ecx order.
// 2026-12-08 (q5, rung 7, ~5 compiles, still 12 at 1716): LoadSpan-typed forceinline Frac(int done, int total, const LoadSpan&) for both progress expressions (size 1704, 1168 differing: inlined param slots reshuffle registers); named int d1/d2 for the fild value (no change). fild temp [ebp-0x14] vs ours and `push ecx` order and two `add eax,-4` remain.
// 2026-12-08 (q5 pass 2, ~60 more compiles, still 12 at 1716): findings: original fild temp [ebp-0x14] shares the slot of the XformT/Slot3 argument temps and loop-3 x; ours is a late compiler temp (-0x34; loop 2 uses the i home). Progress expression forms (start-first, span-first, reciprocal, parenthesised, (int)n, implicit n, const n, int n, i+1 then i++): same 12 or 350-900 worse. Scopes: made at body/function scope (35/51), temp/done int locals at function/block scope (folded away by VC6), blocks around loop 1/2/both, k inside loops, i/k declaration order: no change. `add eax,-4`: negative int variable, static const -1, unsigned M, (int)f - 4, f--, &last[-1], last-1 first (467): no change; GridPtrVec/GridInsert retyped to BYTE** elements (records are BYTE* addresses): still 12.
// 2026-12-09 (slot pass, ~14 compiles, still 12 at 1716): the original's loop 2 var is a pure register (esi, no home store) so its fild temp is [ebp-0x14]; a separate `q` for loop 2 fixes both loop-2 hunks (fild slot and push ecx order) but loop 4 then loads the records2c base straight into eax (orig: via esi), 362+ bytes and size 1714, for any k/i/q/m mix in loops 3-4. SetProgress after the block's closing brace: EH-state store moves (worse).
// 2026-12-09 (rung 5, brute force, ~330 compiles, still 12 at 1716): permute.py 2 seeds x 40 rounds, declorder.py (nothing to permute), reorder.py (source order already best), 11 hand variants (Slot3 temp, loop-4 while form, unsigned/int loop compares, 0x2c*k operand order, len term order, bool attached, record decl order, nodes.size() inline): none below 12.
// 2026-12-09 (rung 6, context, ~105 compiles, still 12 at 1716, FillCells unchanged 2091): not a symbol-table reactor: 0..30 unused typedefs at file top, after the last include, and 0..30 external dummy functions before Build change no byte. Also no effect: pragma optimize a/w/on/removed, GridInsert inline/extern forceinline/template, naked function before Build or before FillCells, extra function after Build; only `static` (non-inline) GridInsert changes it (1562 bytes, size 1015).
// 2026-12-13 (iteration 126, rung 3b, ~80 compiles, still 12 at 1716, FillCells unchanged 2090): `add eax,-4` occurs in the whole exe only at these two sites plus 22 `push eax; push eax; add eax,-4; push eax` Ucopy(last - M) arguments; every other insert's loop entry is `mov edx,[esi+8]; lea eax,[edx-4]; mov ecx,edx` (temp in edx, d copied after). With unsigned M: `d = last; f = last - M` / for-init / std::copy_backward / own CopyBack(F,X,L) arg orders / retyped d / register / (void) refs / split --d;--f all give `mov ecx,[esi+8]; lea eax,[ecx-4]` (load lands in d, 467); `f = last - M; d = f + M` and CopyBack(P, last - M, M) put the load in f but emit `sub eax,4; lea ecx,[eax+4]` (368); in-place f -= M / f += -M / f = f + (0 - M) / (unsigned)-1: sub. Fild slot: loop-2 q (block or function scope, any i/q/k decl order) puts q's home with cell at -0x34 and loop 1's temp follows it (orig: both at -0x14 with x); q + i for loops 3-4 fixes all slots except the fild temps but moves the register base from loop 4 to loop 3 (371); records2c base spellings (i lever) do not move it; a function-scope address-taken int x shared by the fild and loops 3-4 grows the frame (789+).
// original: FUN_0040fcc0
// 2026-12-13 (iteration 131, rung 3b, ~50 compiles + probes, 12 -> 8 at 1716, insdiff --norm 6 -> 4, FillCells unchanged 2090): kept (natural): a function-scope `done` count used as the loop-1 progress value (`done = i + 1;` before SetProgress) and as the loop-2 counter, with i back for loops 3-4 (drops k). This fixes loop 2's push ecx order and keeps loop 4's register records base (the lead's q-only form moved it to loop 3, 371; `done + 1` then `done++` in loop 2 brings that back, 371). Left: both filds at -0x34 (done's home and loop 1's codegen temp share the cell/new-temp slot; orig -0x14 with f/x), two `sub eax,4`. Probes (scratch/probe): a fild home or int->float codegen temp (count 2) joins the LAST-created compatible slot in simple functions, but in an EH loop it gets a new slot; here only the cell slot is compatible, so the loop-1 memory locals in -0x30..-0x14 block it. No effect on the slot: done int/unsigned, declared before/after i or in one declarator, statement vs in-expression `done = i + 1`, SetProgress outside the block (EH store moves, 62), for-form loop 2, `++done;` statement, cell function-scope and reused in loops 3-4, new via inline helper; done shared with loop-3 x grows the frame (1745). add -4: probes show `add eax,-4` is VC6's `lea eax,[eax-4]` peephole (pushed Ucopy argument: CSE temp dies into the new value); the original needs the reloaded last in an anonymous temp copied to d BEFORE f = temp - 1; every form tried (named t, char*/unsigned t, const ref, VecEnd() inline returns, (d = last) - 1, f = d - 1, d = last; f = last - 1) puts the load in d (lea, 463-467) or keeps f in place (sub).
// original: FUN_0040fcc0
// Merge review 2026-12-13: the shared `unsigned int done` (progress value in loop 1 via `done = i + 1`, loop-2 counter)
// is a reuse chosen for the slot (the loop-1 assignment is a one-use temp): steering in a non-exact function, NOT
// merged; saved as a lead (8 bytes). Source unchanged (12 bytes).
// 2026-12-14 (iteration 148, rung 3b, ~60 compiles, still 12 at 1716, FillCells unchanged 2349): FillCells-style typing does not apply: records48/2c as StageIntVec (CellLists list[3]/[4] or cast) changes Size() semantics, 1782 bytes. add -4: original loads last into eax, copies to ecx, then `add eax,-4` (anonymous temp as f base); tried GridInsert with unsigned M (f -= M, f - M, f + (0 - M), char* M*4, (int)M), integer-add form (unsigned)f + 0xfffffffc (VC6 canonicalises to sub), inline copy_backward helper GCB(F,L,X) in all 6 parameter orders / by-pointer getters GLast()/GLastM() / std::copy_backward / const ref to last (all load into ecx + lea, 465-467). Left: two `add eax,-4`, fild/push ecx order (done lead, 8 bytes, unchanged).
// 2026-12-14 (iteration 187, Stage TU, re-measure only): still 12 bytes at 1716, insdiff --norm 3 hunks (two `add eax,-4`, loop-2 `push ecx` before fidiv). Build was in this TU before the 175/183 merges, and the rung-6 context probes (typedefs, dummy functions, pragmas) changed no byte, so the merge angle does not apply; no form left untried in the recorded history.
// 2026-12-15 (iteration 228, rung 1, ~10 compiles): still 12 at 1716. A separate register-only loop-2 counter `q` plus `i` for loops 3-4 fixes BOTH fild slots and the loop-2 push ecx order, but swaps the loop-3/4 base forms (loop 3 gets `mov ebx,[a08]; mov eax,[iv]; add eax,ebx`, loop 4 the folded add): 1716/371, 26 insns; q + k for loops 3-4: only loop 4's `mov esi,[0x24c8]; mov eax,[iv]; add eax,esi` folds (1714/362, 3 hunks with the two add -4). In both: base/offset operand order and real element types (loop 3 Checkpoint* = Stage::arra08 with Cell(&cp->position.x); loop 4 an NpfRec-shaped 0x2c record, pointA at 0x14) change nothing. Header note: StageGrid is a Stage view (count48/records48 = checkpointCount/arra08, records2c/count2c = the .npf NpfRec array at 0x24c8/0x24cc).
// 2026-12-16 (iteration 249, ~45 compiles): still 12 at 1716 (same four hunks). Kept (neutral, same bytes): plain for loops for loops 1 and 2 (no while(1)/break,
// no inner block with i++ after it: the for form keeps the unrotated head and the EH-state store order) and `int i` / `int k` with uncast `(float)(i + 1)` /
// `(float)++i` / `k < count48` (the old body is in `#if 0` below the function). Tried: the natural four-loop form with its own loop-2 counter (`int j`, for
// loop, `(float)(j + 1)`) is the iteration-228 q variant, 371 (loop-2 push order right, both filds at -0x34, loop-3/4 base forms swapped); j/k for loops 3-4
// 381, j declared at the top 371, loop-2 `++j` in the expression 397; loop-variable names (j/q/a/m, k/i/b) change no byte; the TU's own inline
// Progress(label, done, total, phase) (Stage::Stage's helper) for both draws: 817 (float args) / 471 (int args); f or cell declared at the loop-body top: no change,
// d there: 1693. StageGrid -> Stage member conversion not attempted: Build reads Stage's preloadObjs (StVecD<int>), gridEntries/objs144, loadingLabel (int) and
// npfRecs, which need retyping first, and declaring Build in stage.h moves LoadConfig's symbol count (unk_411170.cpp includes stage.h).
// 2026-12-22 (iteration 297, ~30 compiles, nothing kept: 12): NEW, the loop-3 / loop-4 base forms (folded `mov eax,[base]; add
// eax,[iv]` vs `mov reg,[base]; mov eax,[iv]; add eax,reg`) are a COUNT TIE on redundant float parentheses, period 4 and
// independent of where the pairs sit: this source + 1 or 3 pairs (the Draw fraction `((float)++i / (float)n) * span`, the len sum)
// folds loop 4 (1714 B / 356), + 4 pairs is 12 again. The iteration-228 loop-2 counter (`int q; for (q = 0; q < nodes.size(); )
// { nodes[q]..; (float)++q .. }`, loops 3-4 on i) fixes loop 2's `push ecx` but flips both loops (371); q + 3 pairs (Draw
// fractions, nested, or `(d.z * d.z) + (d.y * d.y) + (d.x * d.x)`, the parenthesised-product style of exact CarEmitterB::Render
// 0x479530; also 7, 11 .. 31 pairs) gives 8 (1716 B, raw insdiff 12 lines, x87check 0 differing): only the two fild temps
// (-0x34 vs -0x14) and the two `sub eax,4` are left. Not kept: parentheses picked for a count residue are steering in a
// non-exact function (lead: w1-scratch/leads/stagegrid_q_parens_8bytes.cpp of the iteration-297 session). Do not move the
// count: declarations (`for (int q ..)`, `int i, q;`), `!x` / `== 0`, `d.x = d.x - p.x`, a paren around a leaf. GridInsert
// `int* d = v->last; int* f = d - 1;` at residues 0-3: 463-603 (load lands in d). Residues 3 .. 31: fild slots and sub unchanged.
// 2026-12-22 (iteration 302, c2 slot rule, NOTES): the first loop's fild temp has 2 references and is placed last (-0x34); the original's
// -0x14 is the slot right after the 3-reference group (made, this), so it needs 3 counted references. No natural source found.
// 2026-12-23 (iteration 317): 12 -> 6 differing (1716): real types (records48 / records2c are std::vector<Checkpoint*> and std::vector<NpfRec*>, the arrays Checkpoint* and
// NpfRec*), four plain push_back calls, Progress() for the two progress lines, no optimize pragma. Left: one slot swap, traced: the original has i at -0x10 and made at -0x18,
// ours the other way round (references: k 6, two temporaries 5 each, i 4, made 3): i needs 6 references, or 5 and the first place in the tie. One `i` for all four loops
// gives every slot, but loop 4 then adds in the other order (1714 bytes, 346). Previous lines: commit ee7ce195.
```

## Stage::Stage 0x40c9b0 (exact since 2026-12-23, iteration 325)

Moved unchanged from the comment above the function.

```
// 8451 vs 8656 bytes; the call sequence is identical to the original (217 calls, four string flavours, the
// logger and the format helper at the error sites). Open: the 21 start-position stores are scheduled
// differently, the two sign branches' shared tail is kept in the checkpoint copy (the original keeps the sign_
// copy and jumps back), the plain-object push_back sits before the checkpoint block, and the frame layout.
// Tried 2026-10-30 night: idx/p in dead param slot a, StBody sized 0x284 (header), int copies of sign pos, dead c[] kept via volatile stores (2957->2656 diff lines); still differs: frame 0x250 vs 0x258 (lodMask is a byte at [ebp-0x44] in the original), start-store scheduling, body->pos copy addressing, sign tail merge.
// Tried 2026-11-01 re-pass: now 8636 vs 8656 bytes, 1115 insns differ; swapping idx/p scratch slot a->c (alloc byte stays at [ebp+0xb], original [ebp+0x13]) and moving/reordering the i/n/num declarations (10 variants) change nothing or worsen; original has i at [ebp-0x3c] below num[8] (-0x28) and the colModel string (-0x38) while ours puts i/n at -0x20/-0x24 above them, and num at -0x3c - slot assignment is not driven by declaration position; Bal sweeps pointless (call sequence already identical).
// Pass 2026-11-13: 1034 -> 972 insns differ, 8616 -> 8644 bytes (orig 8656): StVirt::Prepare takes 1 (push 1 at all three sites), PushBack args copied to a local, mf1.v38 loop as i++ then progress with repeated VEC(0x38)[i], net->stage read before idx*0x5e8 and idx = a, S414Vec3 struct copies for bounds[0..5] and s->body->pos; open: s/body reloaded from memory in the original (ours caches in esi/edi), label reloaded from this+0x1364 each time (using it helps bytes, not insns), p in edi in the v48/mf3.v28 loops, frame 0x258 vs 0x250.
// Pass 2026-11-16 (inline-budget check): 972 -> 967 insns differ, 8644 -> 8648 bytes. Not an inlining difference: the original has no inline push_back here (17 insert calls, ours 18; the missing one is the checkpoint tail, which the original cross-jumps into the sign_ tail via `jmp 0x40dc02`). Checkpoint test now `== 0` with the plain-object block as else (original layout: checkpoint falls through, plain is out of line). Shared-s single push (-67 bytes, 1000 insns) and (void*&)s pushes (s in memory like the original, 1033 insns) were worse; open: sign_ s at [ebp+0xc] with new-temp at [ebp-0x3c], cross-jump of the two sign tails.
// 2026-12-08: removed the volatile stores/pun on the dead sign copy c (now a typed StMix {int,float,int} local): 5252 -> 5245 differing, size 8649 unchanged.
// 2026-11-18 (kept: state B): float ext[3]/int c[3] -> StF3/StI3 locals with empty ctor/dtor (the original's EH states 63/64/67) and the cell array as `new StCell[cells]` (EH state 69): 8648 -> 8649 bytes (orig 8656), K 5273 -> 5263. Measured, NOT kept: C = B + colModel appends via real std::string::append through a cast (struct StAppender : std::string, LEVER15; lea order now as original) 8652 bytes, K 5276; D = C + ai-path appends the same way 8655, K 5286; E = D with plain c stores (no volatile) 8655, K 5279, EH sequence `...62,64,65,64,66,67,68,67,59,69,59,70,59,71,72,73,72,78,72,74,75,74,76,77,76,79,72,80,72,71,59` (only two 59 stores differ from the original; saved as scratch/stateE.cpp in the workspace). Failed: StPathLate as a real std::string subclass (extra base EH state + inline dtor, 8689 bytes = +34 gap; Bal(N) no effect), end Bal(1) sweep 0..10 (8655..8694), BYTE lodMask (K +8). Open: frame 0x258 vs 0x250, sign/checkpoint tail cross-jump direction.
// original: FUN_0040c9b0
// 2026-12-04 (merge): the FPU control-word pair is 16-bit (`unsigned short`, as defined at 0x4a7d90/0x4a7da0): 5263 -> 5252.
// 2026-12-06 (vector sweep, not kept): collision-block loop as `n < VEC(0x58).size()` and `total = VEC(0x58).size()` (std::vector view instead of the raw 0x5c/0x60 size): 5252 -> 5252 differing, 947 -> 933 insns, but 8649 -> 8643 bytes; total alone 5269. The original keeps the guard ahead of the loop (no rotation), which the raw form gives.
// 2026-12-05 (rung 10, debug-log lever: dead here): the 1.00 twin is at 0x40b330..0x40d338 (v100.py/v100log.py start at 0x40c120 is mid-function, so v100log lists 14 of 19 sites). 19 logger calls in 1.00; 3 survive in 1.01 as StageLog calls (the collision-mesh errors, already here); the 16 dropped ones are restored with DEBUG_LOG at their 1.00 positions and arguments. Result: 8649 vs 8656 bytes unchanged, 5252 -> 5253 differing bytes, insdiff output identical with and without the logs (2459 lines); single sites 1-5 give 5253, 6-19 give 5252. Macro spellings `if (0)`, `1 ? (void)0 :`, dead StageLog: same code (5252/5253); a live-looking guard: 9021 bytes. 1.00 has frame 0x22c and no SetProgress calls, so the 1.01 edit added the progress updates; frame 0x258 vs 0x250 stays open.
// 2026-12-05 (merge): kept the eleven size-neutral restored logs; the five that cost 1 byte ("- Loading track: %s", "Store Objects", "imp obj: %s", "Track blocks", "Name check") are left out until the extra byte is understood.
// 2026-12-09 (structure pass): insdiff 1249 -> 750 lines, 5245 -> 5250 differing bytes, 8649 -> 8628 bytes (orig 8656). BEHAVIOUR FIXES: the sky/sun loop walks mf2.v48 (was v28), the parts loop adds a start only when the name starts with "start" (`== 0`; was inverted), the mesh material slots are pointers to material pointers (double load at [ecx]; was single). Levers: Progress(label, done, total, phase) helper (the original computes size before ++i: inline argument order), label reloaded from this+0x1364 per call, StModelFile padded to 0x80 (frame spacing), p as a block-local void* (was a pun on the parameter slot), race index as its own local, unsigned sky-loop counter (-71 lines), collision-blocks loop as `n < VEC(0x58).size()` with n++ in the header and `void* m = new StColModel` (no conversion temp), StMeshMats typed vector for the material slots, StMsg(first,last) iterator-range ctor for the throw messages, ScenePoint grid copies, int light colour copies, Normalize helper for the light frame. Not kept: unsigned counters in the other five loops (+8..+98 lines), lodMask `<= 2` (same as `< 3`). Open: frame/slot layout (this at -0xec vs -0xe4), objects-loop i in memory in the original, track-blocks entry pointer in [ebp+0x10], throw reloads [p+0x118], sign/checkpoint tail cross-jump and EH order 64,59,66.
// 2026-12-13 (iteration 132, rung 3b, ~45 compiles): sign/checkpoint objects held as `void* s` (PushBack takes it by reference, as the original passes &s at [ebp+0xc] / [ebp-0x20]; typed StSign* made s a register-cached local and the body pointer was forwarded instead of reloaded): 8628 -> 8640 bytes, 5250 -> 5042 differing, insdiff --norm 1404 -> 1290 lines. Not kept: one shared tail after the sign/checkpoint branches (8574-8576 bytes, no line gain), parts loop on its own block-scoped index (1278 lines but p/index frame slots swap, 0 real bytes gained, saved as scratch/var_j1.cpp), function-scope p (+70..230 lines), signed sky-loop index (+68), p-as-StSceneObj* temp at the split push, kind 5/7 start test split (+53 bytes, no tail merge), start-store source order (12 permutations: same code, scheduling is fixed by the compiler). Open: i (index) is cached in edi across calls where the original keeps edi for p and reloads i from [ebp+0x10]; frame 0x25c vs 0x258 (ours has an extra 4-byte slot at -0x24 and the new-temp at -0x34 instead of -0x3c); sign->checkpoint tail jump direction; start-store scheduling.
// Merge review 2026-12-13: the `void* s` form casts to StSign* at every use (a pun that only makes s address-taken):
// steering in a non-exact function, NOT merged (lead saved); source unchanged (8628 bytes, 5250 differing).
// 2026-12-14 (iteration 151, rung 3b, ~70 compiles): insdiff --norm 1404 -> 908 lines, 5250 -> 5199 differing, 8628 -> 8636 bytes (orig 8656). Kept (natural): loops counted as `for (...; i++)` with Progress(..., i + 1, ...) (objects, mf1.v38, mf3.v38, mf3.v28: the original's lea edi,[i+1] / store-after-call shape, mf1.v38 loop now identical); the sign/checkpoint/plain arms share one trailing i++ (sign tail kept, checkpoint jumps back into it as in the original); typed pointer-vector views (StSignVec/StObjVec/StEntryVec, same folded insert) so s, part and e are pushed by reference from their own slots; track-block and release loops as `n < VEC(0x38).size()` (unrotated, as original); objects-loop light pushed through VEC(0x68) (StageLightVector alias removed); lodMask test on SceneNode::flags (byte test); StPathFull copy uses x.c_str() as VC6 assign does; `StAiPath* path` local (stored at [ebp+8], Load through it); `float* f` declared before k (no p copy); unk0/stageCount member stores. Not kept: parts loop with one header/trailing i++ (1031 lines, 8666 bytes), sky loop `for (int obj...; obj++)` (994 lines but 4950 differing bytes, 8645 bytes: only the head's ecx copy differs), own index per loop (no effect / worse), _itoa(unk0) (+5 lines), Progress(const int&) (+40), SceneTransform view for the light frame (+63), struct copy for the sign matrix. Open: p in edi in the objects/parts loops (ours in eax, reloads), kind-2 ==1 push cross-jumped with the light push instead of the lodMask push, start-store scheduling, frame 0x25c vs 0x258 (string slot order, part slot), collision-loop n/m param slots swapped.
// 2026-12-14 (iteration 152, rung 3b, ~80 compiles): insdiff --norm 908 -> 617 lines, 5199 -> 5131 differing, 8636 -> 8650 bytes (orig 8656), frame now 0x258 as original. Kept (natural): SetStart(start, x, y, z) helper for the seven start positions (stores now in the original order but for one 5.0 store and the 0x130 fstp); StPathLate _Tidy stores as res/len/ptr; sign/checkpoint position copies as ScenePoint assignments (pos copies identical); StMix built by a constructor from the extent fields (EH state after the copies, as original); grid block on the typed members vec164/vec170/vec188/unk194/unk198 (fild/fmul and address CSE now exact; the cell loop on typed members was worse, left as AT); StPathLate/StPathFull appends through std::char_traits<char>::length/copy/assign as <xstring> does (-150 lines in the appends and the ai-path tail; the extra inline locals also fixed the second Normalize x87 order). Not kept: sky loop as signed/header-increment/continue forms (8640 bytes, +20..+40 lines), parts loop with kind-2 (and split) folded into the trailing i++ (8651 bytes, 4583 differing but +53 lines: i becomes a loop register in edi) or a single header i++ (8661, +58), void* light (+86), per-site Normalize sum forms and alias locals (worse), block-scoped num (frame 0x250), light colour fields as a struct copy (+19). Open: p in edi in the objects/parts loops (ours eax; light takes edi), kind-2 ==1 push cross-jumped into the light push instead of the lodMask push, colModel ctor/first append registers (npos/len load order), num above colModel in the frame (-0x28 vs ours -0x40), track-block loop register rotation (eax vs ecx), sky loop counter in ecx.
// 2026-12-14 (iteration 153, rung 3b, ~85 compiles): insdiff --norm 617 -> 374 lines, 5131 -> 4901 differing, 8650 -> 8633 bytes (orig 8656; the gap grew because wrong extra reloads/temp stores were removed, see below). Kept (natural): `char num[6]` (an 8-byte array is 8-aligned and left a hole: frame layout now identical to the original, -245 bytes); objects and parts loops read the element as `SceneNode* node` with `void* p = node` as the pushed handle (the original keeps the node in edi across new/ctor/Show and reloads the address-taken p only after stores/calls; an address-taken p is always reloaded after a call, probe-checked), light ctor/Show take node, so light loses edi as in the original (objects-loop head, `mov eax,edx` copy and light code now identical); `float* f = (float*)p` taken right after the id store and used for the colour stores (one reload instead of three, as original); parts loop with one trailing i++, the == 1 push written first and the light branch ending in `i++; continue;` (no call sinking into the light push: the == 1 push is now cross-jumped into the plain-object push, the whole parts loop is identical); collision-object model as `void* m` like the collision-block loop (pushed from its own slot, no conversion temps: loop identical but the throw sites); StPathLate _Tidy stores back to ptr/len/res (bytes now match with the original frame). Not kept: signed sky counter in any form (for/while/header increment + continue/function i/int Count helper: never carries the counter in ecx, and the extra diamond temp shifts the scratch rotation of everything after: +63..+94 lines), StNodeVec view for the p pushes (+19 bytes, no cross-jump), node for the else-branch type test too (it follows a store, the original reloads p: +23), hoisted `int st` before the caption branch (+334), _itoa(net->stage - ...) without st (+338), real std::string::append / xstring-shaped append(s, length(s)) + _Eos for colModel (identical code), templated StPathLate, num[5] (same as 6), num[7..16]. Steered lead (not kept, one-use temp): `int st = net->stage; _itoa(st, num, 10);` in the first caption branch too: 374 -> 359 lines, 4896. Open (size -23): sky loop -15 (original: signed counter, `xor ecx,ecx` init and `mov ecx,eax` after both increments, i.e. the head's counter load hoisted into the predecessors; ours unsigned, `inc [mem]`), throw sites -12 (the original reloads [p+0x118] after StageLog; VC6 /Oa CSEs it across the call in ours and in probes), start-store scheduling, colModel ctor/first append and track-block loop scratch registers one step off (rotation), ai-path/colModel append lea operand order.
// Merge review 2026-12-14 (iteration 153): merged without the collision-object `void* m` (a void* with a cast at every use is a pun; StColModel* m gives 8647 bytes / 4909 differing, closer in size than the agent's 8633 / 4901), and the parts-loop 0x124 tests read through node like the rest of the typed reads (byte-identical). Kept `float* f = (float*)p` (the raw view taken from the untyped handle; from node it is 51 insdiff lines worse).
// 2026-12-14 (iteration 187, Stage TU, ~4 compiles, still 8647 bytes / 4909 differing, insdiff --norm 420 lines): no change from: StPathLate `len + m` and StPathFull `m + len` in the append Grow argument (the colModel/ai-path `lea [edi+ecx]` and `mov byte [eax+ecx],0` operand order is register-driven, not source order: identical code); NameOf reading a `const char*` field instead of IV (throw sites still CSE [p+0x118] across StageLog); StQuery `: mode(0x11)` initialiser (the 0x13e8 store still lands after the state-44 store). This function's TU context is unchanged by the 175/183 merges (it was always in this file).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at both sites: no change.
// 2026-12-22 (iteration 311): 8644 -> 8642 bytes (orig 8656), 4880 -> 4874 differing. Kept: the sky loop counter is signed (the original's jge); the sign box's
// 0.2f / 0.8f and the grid's 0.5f are literals (DAT_004e13c4 / 1390 / 138c: the original's fld member, fmul constant order). Previous lines: commit 80d23ce6.
// Lead (not kept, larger elsewhere): `ModelObject*& block = blockObjs.first[i];` for the four uses in the mf1.v38 loop gives the original's element pointer
// (lea edi, mov ecx,[edi] after each call) but moves the loop's push_back registers: 8653 bytes, 4914 differing.
// 2026-12-23 (iteration 319): the constructor on real types, 8642 -> 8664 bytes (orig 8656), 4874 -> 4870 differing; the raw instruction diff is LONGER, 221 -> 318 lines (mostly the AI path).
// The four string flavours (StPath, StPathLate, StPathFull, StMsg / StLogicError) are one std::string: the inline / call gradient comes from the
// back end's budget (c2trace: 2 x the caller's size, shared by the sites left; every site is refused once the total passes 35000).
// ModelFile, CityLight, ShadowObject, ColHolder, MeshNode, NetRace and typed push_backs replace the void* / int views; groundTrace (0x13b8) is one
// object, so its mode store (0x11) stands before the next cleanup state as in the original. Previous lines: commit 73a3db46.
// Open: the AI path's appends call max_size where the original expands it (the total is already 35167 at ai.c_str(), which the original still
// inlines: the text before it has to get smaller, but dropping the SetStart sites or both Bits groups expands root's first append instead);
// the sky loop's counter lives in ecx beside its slot in the original.
// Previous spelling of the sky loop was `for (int obj = 0; ...; )` with an obj++ in each arm: now obj++ in the header (same steps, +1 insn as the original).
// 2026-12-23 (iteration 322): five DEBUG_LOG calls added ("- Loading track: %s", "Store Objects", "imp obj: %s", "Track blocks", "Name check"): the 1.00
// build logs them at these places (0x40b330..0x40d338). Raw insdiff 698 -> 688, bytes unchanged (8664 / 4870).
// Lead, not merged: with real std::vector / std::string members in include/stage.h, starts[] as Vec3, SpanAt for Progress and the light colour as one class
// assignment, raw is 636 (8661 bytes) and ~Stage stays exact. Held back: the colour assignment needs casts until ShadowObject::q128 and StageScene::m3c share a
// class (without it raw is 787), and Stage::Load, Stage::Reset and LoadSoundFiles then differ, and LoadConfig flips (6 bytes). With __forceinline on
// Length3, Scale, SetStart (chosen by a scan, so steering) the vector / string call set is right and raw is 543; NameOf and node accessors: 504.
// Still open there: sky loop counter in ecx beside its slot, colour registers, order of the start stores, name pointer read again at the throw sites.
// 2026-12-23 (iteration 323): that lead is merged, without the steering: real std::vector / std::string members in include/stage.h, starts[] as Vec3, the light
// colour as one Vec3 assignment (ShadowObject::color, StageScene::lightColor), names read with std::string::c_str(), plain Vec3 / list-node spellings.
// 8664 / 4870 differing -> 8682 / 4702, raw insdiff 688 -> 558. All 19 log calls of the 1.00 build stand here in its order with its texts.
// The replayed vector / string call set is stable for this caller size only in a small window: 7254 nodes here, and 7230 (`delete p;` without the
// `if (p)`) already flips one push_back. The inline total before the last c_str is 35715; the original inlines that c_str, so it has to be at most 35000.
// Progress() instead of SpanAt gives 35057 but calls max_size inside three push_backs; a SpanAt-free spelling with the same call set is not found.
// Open besides: sky loop counter in ecx beside its slot, order of the start stores, light colour stored through its address (component copies: +222 lines),
// name pointer read again at the throw sites. Previous lines: commit 1a3dffb7.
// 2026-12-23 (iteration 324): the log calls (iterations 322, 323; 16 in this function) are out again and the light colour is copied by component. Their empty statements count
// for the inliner: with them the total before the last c_str was 35715, with both changes it is 34987, inside the window (34964, 35000], and that c_str is inlined as
// in the original. The call set is then right but for one max_size, in the first append `ai += "data/stage"`: its nested budget is 39 there and has to be 41.
// The 1.00 log texts, in order: "- Loading track: %s", "Store Objects", "imp obj: %s", "Track blocks", "Name check", "Create track blocks", "Import collision data",
// "Create collision blocks", "Create collision objects", "Load resetpoints", "Build objects", "Build pvs", "Add objects to buffer", "init environment", "load aidata: %s", "aidata ok".
// The component copy gives the original's direct displacements. That 1.01 has no trace of the logs is inferred from the inline total, not proved.
// Lead, not merged (a local used once): `SceneNode* node = e->node;` before Cell() in the loop over blockObjs gives the original's registers from there on.
// 8682 / 4702 differing -> 8668 / 839, raw insdiff 560 -> 202. Previous lines: commit 56a4a7e1.
```

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

std::string stand-ins (all retired since):

```
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
```

SetEnableAlpha, a free helper used by Stage::Stage:

```
// fakematch: 2026-12-23 (iteration 325): one use. The store has to go through the cache's own pointer: its alias edges put the stores before it ahead of
// `push a` of the first _itoa in Stage::Stage, as in the original. Belongs into TextureCacheState (include/texture_cache.h) beside SetDetail.
static inline void SetEnableAlpha(TextureCacheState& cache, int on) { cache.enableAlpha = on; }
```

Stage::Stage, the node of a grid entry:

```
        // fakematch: 2026-12-23 (iteration 325): a local used once. The original's scratch registers from here on need e->node as a value of its own.
        SceneNode* node = e->node;
        StageCell* cell = Cell(&node->ownBounds.center.x);
```

Stage::Stage, the bar of the collision models:

```
        // fakematch: 2026-12-24 (iteration 343): without SpanAt here the constructor's inline total is 34986 before the last c_str() (the limit is
        // 35000; name.length() above, now of a real std::string, brought it to 35015).
```

Stage::~Stage 0x40ebc0:

```
    // fakematch: 2026-12-24 (iteration 343): the two tests supply inline-budget nodes (List::DeleteAll costs 14 nodes more than the old view); any 2 to 4 of the deletes do.
    if (particleSprites[1]) {
        delete particleSprites[1];
    }
    if (particleSprites[0]) {
        delete particleSprites[0];
    }
```

Stage::FillCells 0x40f390:

```
    // fakematch: 2026-12-23 (iteration 318): the original copies the margin as a word; a plain float copy (`float margin = DAT_004e13b4;`) means the same and differs in 1 byte.
    int mbits = *(int*)&kCellMargin;
    float margin = *(float*)&mbits;
```

Stage::FillCells 0x40f390, the diagonal:

```
    float ch = cellSize.z;
    float cw = cellSize.x;
    float s = ch * ch;
    s += cw * cw;
```

Stage::RenderSky, the projection getters:

```
// fakematch: 2026-12-15 (iteration 234): the original reads the projection through float-returning accessors (the retired S6View's
// Get124 / Get128 / Get12c: fld/fstp onto the argument slots); MirrorView (unk_481390.h) declares none, a header change there moves
// the symbol-count reactors. Delete these when MirrorView gets its accessors.
```

include/stage.h, StRecord24 (retired):

```
// fakematch: 2026-12-19 (iteration 277): StRecord24 is unused (its only user, recs13a8, is std::vector<StageProp> since iteration 272;
// the 0x4147a0 records are TrackPoint): retired; with StageScene::elasticity and Stage::bodyFriction / roughness / sparks typed it settles
// the LoadConfig 0x411600 symbol-count tie (see NOTES iteration 277). Old line:
```

include/stage.h, StHitVec (retired in 323):

```
// (include/unk_40b560.h), whose own type as the member makes ~Stage inexact (74 insdiff lines). fakematch: StHitVec, which keeps ~Stage 0x40ebc0 exact.
```

Stage::Stage 0x40c9b0, two helpers that had a member of Vec3 (needed for both accessors above to fit the inline total of 35000):

```
static inline float SquaredLength3(const Vec3& v)
{
    float c = v.z, b = v.y, a = v.x;
    return a * a + b * b + c * c;
}
static inline void Scale(Vec3& v, float k)
{
    v.x = k * v.x;
    v.y = k * v.y;
    v.z = k * v.z;
}
SquaredLength3(sunPosition) > 0.1f
Scale(right, 1.0f / Length3(right));
Scale(up, 1.0f / Length3(up));
```

Stage::~Stage 0x40ebc0, the helper of the ambient track:

```
static inline void ReleaseSample(const SoundSource* source)
{
    if (source) {
        Sample* sample = source->sample;
        g_soundSystem->ReleaseSample(sample);
    }
}
```

## 0x40ebc0 `Stage::~Stage()`, 2026-12-25 (iteration 361)

Until iteration 361, for the ambient track and for each ambient event:

```
        // fakematch: 2026-12-25 (iteration 357): a local used once (`ambientTrack->sample` in the call is 4 bytes off). The helper ReleaseSample that held it
        // is written out: without its call the function has the inline budget that two extra tests of particleSprites had to supply.
        Sample* sample = ambientTrack->sample;
        g_soundSystem->ReleaseSample(sample);
static inline void ReleaseEvent(const AmbientSound& event) { g_soundSystem->ReleaseSample(event.eventSample); }
```

SoundSource::GetSample() in place of the local makes both unnecessary: the call `ReleaseSample(ambientTrack->GetSample())` is exact, and then so is
`ReleaseSample(ambient[k].eventSample)`. Not exact (insdiff lines): the member in both calls 8; the local with the plain event call 24; an accessor for eventSample 182;
the event through a named reference or pointer 24.

## Stage::LoadConfig 0x411600: the tie after the accessors of 2026-12-25 (iteration 361)

The accessors GetSample (SoundSource), Length, SetThrottle, SetHandbrake and SetSteering (Car) moved the first literal of LoadConfig to residue 50 (exact at 31 and 36).
Settled by cleanup, no declaration added:

- the views TrackObj and TrackBody were the Car and its CarBody (Stage::trackObj, AddPoint 0x4149d0): 24 symbols less;
- LightColor4 (include/light.h) and SceneColor (include/stage_scene.h) are one class: 15 less;
- stage.cpp included <string> before race.h, which includes it, and stage_grid.h, of which nothing is left in use: 41 and 1 less;
- the second names CarModelCache and CarTextureCache are gone from include/car.h: 1 less each. SetupDlgProc 0x4a2440 needed the second one.

XformT of stage.cpp is a copy of X87XformT (include/x87_xform.h); using that one takes 6 symbols, for a later round.

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
 // DAT_004e13cc: the pooled literal 1.42, on the right keeps the original's fld DAT_005012f8 first
// ----
        d.x -= holder->box.center.x;
        d.y -= holder->box.center.y;
        d.z -= holder->box.center.z;
        float dist2 = d.z * d.z + d.x * d.x;
// ----
    float d2 = d.x * d.x + d.y * d.y + d.z * d.z;
// ----
            float len = d.z * d.z + d.y * d.y + d.x * d.x;
```

## 2026-12-28 (fakematch tags replaced)

XformT is X87XformT (include/x87_xform.h); race_scene.h and stage_water.h are not included; kTreeMinTriangles (a name of ours) is the value 16 at its two uses.

## Stage::Stage 0x40c9b0, 2026-12-28: the plain form and the 16 logs, traced

Plain form: Vec3::Set for the starts, `sunPosition = p->position`, MatrixRow::Normalize or Vec3::Length for the light's rows, `light->color = scene.lightColor`. All combinations, each replayed with other
caller sizes. Without logs every combination needs 8 to 440 nodes more than it has for the last three appends; the 16 empty log statements give 365 (7142 nodes for the whole plain form). Two decisions stay wrong
at every size: `root = "data/tracks/track"` is expanded one level too far (share 73, it has to be below 69), and the total before the last c_str() is over 35000 (35016 in the whole plain form with logs,
which is 16 too many, 35682 with logs alone). So the original has more inline calls of at most 40 nodes in the body, which lower the early shares without using the budget. SetStart has 40 nodes, Vec3::Set
44, which is why SetStart fits. An accessor for the node names (GetName, 12 uses) is not enough: the same two decisions, 71 lines without logs.

## 0x411600 LoadConfig: symbol count, 2026-12-28

- The number of the first string literal's symbol, mod 64, must be 27, 38 or 43 with the present body (tools/shiftall-style scan: exact at 0, 5 and 53 more
  declarations). These values change with the body and with what stands before it: measure them again, never trust an old list.
- Settled by header cleanup only: globals that several files use are declared once in the header of their owner; reset times in car_checkpoints.h, the two
  globals of the tree walk in bounds_tree.h.

## Stage::Stage 0x40c9b0, 2026-12-28: an exact plain form with the logs, not adopted

The plain body with 16 log statements of the 1.00 build is exact (8656 bytes) when small members of Vec3 are `__forceinline`. A forced site costs nothing in the inliner's budget or total but still counts
as a site, which gives both decisions the section above leaves open.

Header set S2, all `__forceinline`: `Vec3()`, `Vec3(float, float, float)`, `Vec3(const Vec3&)`, `~Vec3()`, `Vec3::Length`, `Vec3::SquaredLength`, the non-const `SceneTransform::Row(int)`.
`Vec3::operator=` stays plain, and FloatToInt becomes plain `inline`.

Body, against the present text:
- `starts[i] = Vec3(x, y, z);` and `sunPosition = Vec3(0.0f, 1000.0f, 0.0f);` for SetStart; `sunPosition = p->position;` for the three Bits lines; `1.0f / right.Length()` and `1.0f / up.Length()` for Length3.
- logs, in order: "- Loading track: %s" (stageModel.c_str()) after `texDir += "textures/";`, "Store Objects", "imp obj: %s" (p->name.c_str()), "Track blocks", "Name check", "Create track blocks",
  "Import collision data", "Create collision blocks", "Create collision objects", "Load resetpoints", "Build objects", "Build pvs", "Add objects to buffer", "init environment", "load aidata: %s" (ai.c_str()), "aidata ok".
- still written out: the light's colour, its row 1 (`m[4..6]`) and `ext`.

The set is not unique, so it is no proof of what the original headers said: `operator=`, `Vec3()`, `Length` and `SquaredLength` forced (S1) is exact here too.

Why it is not in the source: over all files S2 breaks four other functions. Car::Car 0x45e480 (13744 bytes, 13705), ModelFile::ReadMesh 0x4b0e90 (1330, 1328), LoadConfig 0x411600 (3 bytes, a symbol-number tie:
exact at 8, 13 and 61 more declarations when Vec3::Clear is forced as well) and char_traits::copy 0x461a10, which car.cpp no longer emits. S1 breaks LoadConfig by 1341 bytes and four functions of model_file.cpp / model_cache.cpp.

Car::Car, how near it is: with S2, Vec3::Clear and SpringFollower::Set forced, the 29 logs, plain `dir += "/"` instead of AddText and three CarLight setters instead of PassFloat, it has the right size and 4 differing
bytes (operand order in three string appends) if SetGlassSprite, or Set2f and Set3f, are forced too. Those two are helpers of ours, so this is a lead and no solution. 32 symbol counts (0 to 1984, step 64) leave the 4 bytes.



Later on 2026-12-28: with the wider rule of NOTES-log.md, "The header rule", the same plain body is exact too, with one more change:
`float k = 1.0f - light->local.Row(2).y * light->local.Row(2).y;` for `m[9]` (one byte differs otherwise). SetTint in InitEnvironment has to be plain inline there.

## Stage::InitEnvironment 0x4137c0 (exact since 2027-01-01)

The attempts before it was exact, as they stood above the function.

2026-11-17: sprite int stores via SetI (pins them in source order against the fstp copies; only works for
pointer-reloaded bases, `this`-based SetI is a no-op and adding many SetI sites changes unrelated codegen): 9 hunks left.
Round 2: `lp = ptr; if (lp == 0) lp = ""` + loc floats in locals: size 2910, 132 insns. `this`-based SetI via self ptr, tail const order: no effect.
2942 vs 2914 bytes; frame is 0x24 larger (original shares stack slots between the ini-scope locals and the
CarBodyEnv number buffer) and the ring-key array initialisation order differs; flow, calls and strings match
Tried 2026-10-30 night: msg path c_str in a local, SetV3 forceinline (fld c,b,a order), re-lea loader; 342->314; still 0x24 bigger frame (num[32] not sharing slots with ini-scope arrays: block/hoist/int[8]/volatile pad all failed), key-array init order and EH-state placement differ.
Re-pass 2026-11-01: 13 variants (num[32] in nested block/top/mid scope, key arrays reordered/resized, skid block, Vector2/3 order, volatile sky, layer decl order): none below 314 insns differ (base); VC6 does not overlap num with the if-scope arrays, frame stays 0x24 larger; too far (724 diff lines) for permute.
2026-11-10 (after /YX: built 2878 vs 2914, now 36 bytes short): ring digits via char/int locals or separate stores, path c_str hoisted/removed/hand-written, c_str as `ptr == 0 ? "" : ptr`: no real change. Original keeps the divisor 10 in edi and pushes AssignTmp's npos/0 between the two digit stores; its c_str stores "" first and overwrites when ptr is set.
2026-11-13 pass: 251 -> 198 insns differ (2878 -> 2879 bytes): ring digits via t/o char locals, c_str as `lp = ""; if (ptr) lp = ptr` locals (path, layer), Add() `n > 0` (jbe), `if (x != 0) switch`, sprite rect floats via SetF (fld/fstp). Open: fstp/int-store interleave (SetV3, sprites), EH state-store placement, tail register roles.
2026-11-16 pass: 198 -> 147 insns differ (2879 -> 2899 bytes): skid is FlareStringInl (both string dtors inline as the original), sprite a addressed through the member (reloaded, as 0x9dc), Load result stored after the skid-state block, FlareStringBase::Add copies into a `char* d = ptr + len` local.
2026-12-06 (rung 10, Sonnet): `FlareString msg("Invalid storage file: ")` via a __forceinline const char* ctor (and __forceinline Assign) puts the EH state store after the inlined Assign as in the original: frame/key arrays/first 200 insns now equal; AddRing's loc floats passed as loc.values[i] directly (no l0/l1/l2 float locals): int pushes like the original. 108 -> 100 diff lines, still 2910 vs 2914. Tried and no gain: ctor-with-TmpString form of skid (plain and xstring-style default-arg allocator), skid in its own block, interleaved plain float stores instead of SetV3 (worse), size/loc as declare-then-assign (worse), Sky* local for AddRing (much worse). Open: skid's state-7 store is after MissingText2 in the original and its allocator temp byte is read from [esp+0x28] (dead layer slot) not [esp+0x13]; size copy keeps size.x in edi in ours; skid-field int stores interleave with the fstp copies in the original.
2026-12-08 (rung 8, /Op check): the original is NOT /Op. It has 10 fstp / 9 fld, all plain copies (GetFloat result, SetV3, sprite rect) with no fstp-temp + mov-int round trips, same counts as the normal build; `#pragma optimize("p", on)` builds 2914 bytes but turns the float copies into fstp [temp]/mov reg pairs (4 fstp / 3 fld) and raises the --norm instruction diff 102 -> 219 lines (the 1267-byte figure was a size-alignment artifact). Pragma not kept.
2026-12-09 (rung 2, size gap): size now EXACT (2892 -> 2914), insdiff --norm 66 -> 38, differing 1800 -> 254. Levers: local ConfigCopy2/ConfigCopy3 (inline copy constructor) for the size/loc copies, so the five AddRing arguments are reloaded from the stack as in the original instead of kept in edi/edx/ecx (a copy ctor on the shared ConfigVector types gets the same code but breaks SnowFall::SnowFall and 0x4a2440); `char num[20]` (any size 17-20 or 5-8 gives the original frame, 32 broke the slot reuse); `FlareString layer(path)` via an inline ctor puts layer's EH state store after the assign. Tried, no gain: float locals for the AddRing args (fld/fstp pushes), forceinline ini block, layer/rings/glowSize/key-array/i declaration moves, SetV3/plain/interleaved skid stores. Open: skid-field int stores interleave with the fstp copies, sprite fstp/int store order, tail register roles (ecx/edx).
Merge review 2026-12-09: merged char num[20] and the FlareString(const TmpString&) ctor (2901 bytes, insdiff 66 -> 64). NOT merged: the file-local ConfigCopy2/ConfigCopy3 types with an inline copy ctor (2914 = size, 254 differing, 38 lines) are types invented to steer. Lead: the original's config vector copies behave as if the class had an inline copy ctor, but giving the shared ConfigVector2/3 one breaks SnowFall::SnowFall and FUN_004a2440 (exact): find the original's real type split (ScenePoint for loc is worse: 118).
2026-12-13 (iteration 124, rung 3b, ~45 compiles): ring-key digit stores as separate map/size/loc statements (the chained size=loc=map form stored in the wrong order: 1442 -> 1438 differing, insdiff 66 unchanged). Steered variant (scratch/steered_inl2d.cpp, not kept): file-local V2n/V3n with ~dtor and an inline copy ctor from ConfigVector2/3 for size/loc = size EXACT 2914, 250 differing, 40 lines (invented types). Tried, no gain: skid int/V3 store order (first/mid/last/plain, 958-964 first, 908 first: scheduler gives the same or worse), key-array chain permutations, layer/config/path declaration orders, layer.Assign form, rings/glowSize/sky hoisted to function top (slot allocation unchanged), env declared before the skid stores, sprite b 0x68 store position. Open: rings slot is 0x48 in ours vs 0x38 in the original (temps shared at 0x3c/0x40 there), skid fstp/int store interleave, 76c/840 -1 stores hoisted above 714-720, 74c/820 via edx not eax.
2026-12-13 (iteration 128, rung 3b, ~66 compiles): lead V2n/V3n re-applied: 2914, 250 differing, 38 lines (kept out: invented types). On top of it, volatile stores as scheduling barriers (lever k) cut it to 204 differing / 34 lines at best (scratch/best_steered_v2n_vol.cpp: volatile 0x730 and 0x820 stores keep 714-720/76c/840 order, volatile sprite-b 0x64 store); skid fstp/int interleave (volatile 964/974/etc, plain interleaved stores: 261+), 0xb kept in edx for 74c/820 (it is hoisted via eax above the skid dtor test) and sprite a's push 0xd4 position (volatile sprite ints: no effect) are still open, as are the env/num slot order (num above the AssignTmp temp in the original; num at function scope: size 2905) and rings/glowSize slots. Env/sprite as ctor-built objects not tried beyond V2n/V3n. Not exact.
2026-12-14 (iteration 146, rung 3b, ~40 compiles): size/loc copied field-wise from the GetVector2/3 references (`ConfigVector2 size = { s2.values[0], s2.values[1] }`, plain aggregate init, natural): size now EXACT 2914 (was 2901), differing 1438 -> 250, insdiff --norm 64 -> 38; the AddRing args are reloaded from the stack as in the original without invented copy-ctor types. Tried, no gain: const-reference/pointer/memcpy/block/declaration-order/reverse-order copies, forceinline Cp2/Cp3 helpers (49 lines), tail store groups in a forceinline helper or permuted (-1 and 0xb stores), skid/sprite int store moves. Open: skid fstp/int interleave and push ebx/lea placement, sprite push 0xd4 and fstp positions, 76c/840 and 74c/820 (0xb in edx) tail scheduling.
2026-12-14 (iteration 147, rung 3b, ~120 compiles): tail store-order search (random moves of the 76c/840 -1 and 74c/820 0xb stores among the tail stores, plain independent stores, natural): insdiff --norm 38 -> 32, differing 250 -> 213 (size stays EXACT 2914). Tried, no gain: skid ints/SetF/plain/SetI interleave orders (A-D: 261+), sprite a 70..24 plain/after new b (p1-p4: worse), rc field-wise/3-field/direct/double (much worse), unsigned ~0u -1 stores, 0xb copied from 74c. Open: skid fstp/int interleave and push ebx/lea placement, sprite b push 0xd4 and fstp 0x60-0x68 positions.
2026-12-14 (iteration 187, Stage TU, ~2 compiles): re-measured in the merged TU (here since iteration 175): 213 differing, insdiff --norm 86 lines, same as before the merge. Plain skid stores instead of SetV3: 224 (worse, as pre-merge). Left (unchanged by the merge): frame slots (rings [esp+0x38] in the original vs ours 0x48; new-temp/glowSize/size copy 0x3c vs 0x38; num 0x5c vs 0x4c; the original packs rings below the shared temps), skid/sprite fstp/int interleave, tail -1/0xb scheduling.
2026-12-15 (iteration 234): Stage member (was SceneSetup::FUN_004137c0 with `Stage& st = *(Stage*)this`; Stage::Stage calls it after its
"init environment" log line, the StStageRaw::SetTextures view is retired): flares / sky, weather, skid sprite, car environment map.
2026-12-17 (iteration 252, ~55 compiles): frame layout now equal to the original: `char num[4]` at function scope (was `char num[20]`
in its own block) and `FlareString layer(path)` through a FlareString copy constructor (copies path's allocator byte, as the original
does at [esp+0x28]; include/unk_4137c0.h): 213 -> 183 differing, raw insdiff 94 -> 34 lines (--norm 86 -> 32), every [esp+N] operand and EH frame
offset equal (ehcheck --nonmatching: same structure, no frame hints). Probes: num[4] in its own block joins the rings slot group
(2896 B), num[8] joins it too (227), num[8]/[20] at function scope 2905 B; renaming rings/glowSize/size changes nothing (no name tie).
Tried, no gain (scheduling only): skid colour through a 4-float SetV4 helper with the w = 0 store, typed scene.skidMarkColor
(955: shares this+0x1a0 with the Live(scene) view), sprite9dc unk60[3]/unk70 as plain stores (183 / 199), b->texture through a
reference helper (no change), tail stores in the original's emitted order (220) and chained `= -1` / `= 0xb` stores (220-232).
Open (4 hunks, all scheduling): skid fstp 968/96c/970 placed right after the flds (original interleaves them with the 974/978/984/97c
int stores; `mov esi,2` and env's `push ebx; lea ecx` come later there), sprite9dc `push 0xd4` before the unk70 stores, b->texture
store before the first fstp, tail -1 stores 76c/840 and the env.ptr test after the 714..720 stores.
2026-12-17 (iteration 254, 4 compiles): NullStr fallbacks (lead from MeshSet::Load): the ring layer name as `layer.c_str()` (the ternary;
was a one-use lp with an if-form fallback): identical bytes, kept. The error-path pp as a ternary 183 -> 186, as `path.c_str()` in the
MissingText2 call 1939 (2902 B): the original stores _Nullstr first and overwrites it (the kept default-first form). Still 183.
2026-12-17 (iteration 262, ~12 compiles): the throw's message as a real std::string (`std::string msg(...); throw std::logic_error(msg + pp)`,
no `*(std::string*)&MissingText2(...)` cast): 2867 B / 1971 differing; the real constructor calls assign(s, n) where the original
expands it (around _Grow / _Eos calls) and the logic_error copy is called out of line. Inline budget: with the function cut after
the throw the assign expands (and _Eos too), so the code after the throw spends more expansions in ours. Whole function on real
std::string (dir / path / layer / skid / env, flarePath typed std::string, `"..." + flarePath`, `dir + "SkidMark1.tga"`, `+=`,
`throw std::logic_error(std::string("Invalid storage file: ") + path.c_str())`, the right-to-left argument order gives the
original's c_str-before-msg order): 2489 B / 2068, the original's call list except where ours calls and the original expands
(the throw's assign and logic_error string copy, the `path = "..."` assign, the late `env += ...` appends);
the same with the SetI / SetF / Bits sprite helpers as plain stores: 3361 B / 2388 (now everything expands, appends included);
with Sprite's SpriteColor members (SPRITE_EH_LAYOUT, inline operator float*) 2581 B / 2063. Ballast probe (Bal(1) x K at the
end, not kept): K = 20 gives the original's calls through the throw and the loop (2910 B / 802), the late appends then call
_Eos where the original expands it. So the original spends about 20 inline expansions after the throw that our sprite / scene
helpers do not reproduce; the lead is the original's real per-field accessors (Sprite colour members, scene fields), after
which the real strings can replace the FlareString stand-ins here. Stand-ins kept (183).
2026-12-18 (iteration 263, ~95 compiles): 183 -> 63 differing (2914 B), raw insdiff 88 -> 72 lines, call list unchanged. Every
sprite colour goes through one inline four-float setter (SetColor4, the Sprite::InitDefaults / ParallelShadow::Create shape) and
the int fields are plain stores, per sprite texture -> ints (0x98, 0x9c, 0x18, 0x1c) -> colours; the two glow sprites (0x6b4 /
0x788) get the same sequence (colour 0x60, 0xb8 = -1, 0x18, 0x1c, 0x98, colour 0x70, 0x9c, 0x3c). That fixes the env `push ebx;
lea ecx` placement, particles a's whole block and the tail store order. Inline budget: these are real expansions too; the 26
SetI / SetF sites and SetV3 cost more than the 12 setters (the setter with the old SetI sites kept: 2875 B, the logic_error
string copy becomes an out-of-line copy-ctor call). Not kept: skid colour from a typed scene member (scene.skidMarkColor.x 947,
an StSceneState float[3] view 1013: VC6 copies x as an int, mov edx), unk60[3] = 0 + SetV3 (70-107), other skid / particles-b
/ glow orders (63-174), the glow sequence through an inline InitGlow(Sprite&) (2920 B / 275), sky->direction through
Vec3::operator= (only measured with the budget broken). Left (63): skid fstp 968/96c/970 one int store apart (original: two,
974 first), particles b's 0x6c (w) store hoisted above 0x98 / 0x9c, the glow constants 0xb / 1 in ecx / edx (original edx / ecx,
0xb loaded before the 0x724 stores).
2026-12-18 (iteration 264, ~25 compiles): the colour setter is the shared Sprite::SetColor (include/sprite.h; same bytes). With the
budget spent by the 12 setters, the iteration-262 real-string retry now holds: the throw's message is a real std::string
(`std::string msg("Invalid storage file: "); throw std::logic_error(msg + pp);`, the MissingText2 cast gone), and the flare block is
real std::string (flarePath typed std::string in the StSceneState view, `path = "data/global/flares/" + flarePath`, `path = "..."`,
`std::string layer(path)`, `layer += glow / map`, `layer = path`, pp = path.c_str(); FlarePath and FlareString's Assign / Eos /
Append / const char* and copy ctors retired): identical bytes, 63, the original's call list (previous lines: commit 26f2d14). Not
kept: skid / env on std::string too (dir `const std::string&` in stage.h, `skid = dir + "SkidMark1.tga"`, `env += num`): 2911 B /
799; with env.append(...) 2913 / 763: the first env append calls _Eos where the original expands it, and every lever that frees
budget (one setter fewer, Live() as casts, Sprite::SetColor __forceinline) expands the CarBodyEnv temporary's _Tidy (0x742) first
(2912 / 888, 2936 / 900, 2939 / 916); `=` vs `assign`, `+=` vs `append` at any of the sites: no change. So skid / env stay
FlareStringInl + MissingText2 for now. Scheduling: particles b colour before the ints, or 0x1c after it: no change (63).
2026-12-21 (iteration 286, ~8 compiles, nothing kept: 63): glow constants: `sprite6b4.unk3c = 1;` first in its block gives the
original's registers (0xb in edx, 1 in ecx) but loads 1 first and stores 0x6f0 before 0x74c (90); unk3c at the other positions of
sprite6b4 / sprite788 (after the colour 161, 2-4: 90-93, before unk9c 68, sprite788 first 79, both first 161). x87check --sym
--resolve --locals and relocset: no difference. The texDir cast at the call in Stage::Stage needs include/: stage.h declares the
parameter as FlareString. Header prototype (scratch copy): `InitEnvironment(const struct StPath& dir)` in stage.h,
`MissingText2(const struct StPath& prefix, const char* name)` in unk_4137c0.h, `InitEnvironment(texDir)` and this definition
on `const StPath&`: all 42 functions of this file (relocation counts too) and the 110 of the twelve other stage.h TUs identical
(NOTES iteration 286). A real std::string parameter needs texDir, i.e. Stage::name, as std::string (iteration 262: ~Stage breaks).
2026-12-21 (iteration 286): parameter was `const FlareString& dir` (commit b870862); StPath is the caller's texDir type.
2026-12-22 (iteration 297, ~13 compiles, nothing kept: 63): all three hunks are scheduling / register ties, so the window lever
(iteration 296) and the paren count tie (StageGrid::Build) were probed: `path.assign(..)`, `layer.append(glow)`, `layer.assign(path)`,
`layer.append(map)`, the sky direction through a `Vec3&`, the skid Load through the written-out loader cast, the snow case without
its break: 63 each; 1-3 paren pairs around a colour argument: 63 (no float arithmetic in the function, so no paren count);
`ConfigVector2 size = { (s2.values[0]), (s2.values[1]) }` copies through fld / fstp (86); the switch without its `weather != 0`
guard 1310, digits as `'0' + i / 10` 1607 (code changes). Observation: the skid hunk and the particles-b hunk are the same
w-store question in opposite directions (the original hoists unk70.w 0x984 above y / z, ours hoists b->unk60.w 0x6c above
unk98..unk1c).
2026-12-22 (iteration 305, scheduler replay, not kept, still 63): particles b's unk70 as four plain stores alone gives 44: with SetColor on both of b's
arrays unk60[i] and unk70[i] count as the same c[i], so b+0x6c gets an edge to b+0x7c, one more level of height, and is hoisted above 0x98 / 0x9c.
Every consistent choice is worse (insdiff lines, base 30: b 34, all pointers' unk70 44, non-zero colours 46, all unk60 667, all 982), so the original's
colour setter probably has another form. Also open: the skid w stores (hoisted in the original), the glow constants 0xb / 1 (1 coloured first).
2026-12-22 (iteration 306, ~55 header variants of Sprite::SetColor, none kept: 63): every setter that writes through a pointer
or reference to the colour (float*, float(&)[4], a four-float struct with a Set member, fields r g b a, sub-setters) compiles to
the same 63; the alias key is the offset inside the pointee. A Sprite member per colour (this->unk60[3]) removes all the edges
(238: the skid block needs them). Constructor / temporary forms are not inlined away (1990-2434), const float& arguments 163,
other store orders in the setter 94-1116 (r, g, b, a is right). Scheduler model: no grouping of same-offset edges gives the
original's skid order (974, 968, 978, 984, 96c, ...), so there are edges or nodes there that this source does not produce.
2026-12-23 (iteration 316, nothing kept: 63): traced first (hooks 10725b42, 107330fd). The constant webs -1 (eax), 0xb (ecx), 1 (edx) all
have priority 18 (9 webs in the tail block x 2 references) and second key 0; a full tie is coloured in the order of first use. No third
reference of 1 exists (same instruction set as the original), so 1 must be USED before 0xb. All 3360 orders of the glow fields with
-1, 1, 0xb first used in that sequence (same order in both sprites): registers as the original, best 24 differing lines against 30 but
105 differing bytes against 63 (e.g. both `unk98 = 0xb` after `unk3c = 1`: the 0xb stores then come after the stores of 1). Not kept.
2026-12-23 (iteration 325, 15 variants, nothing kept: 63): the colours as three floats plus a separate alpha (alpha after or before, float* or Vec3&) or alpha first inside
the setter, for all colours, only unk60 or only unk70: 32 to 50 differing lines against 30 (closest: rgb then alpha for unk60, 32, which puts particles b's 0x6c in place but
moves the skid's 0x974 and the glow sprites' 0x720).
2026-12-23 (iteration 329, 55 variants): 63 -> 27: the second particle sprite through sprite9e0 instead of a local. Open, both traced:
(1) Skid colour. Replaying the scheduler without the three x87 copy entries (op 162) of the colour arguments gives exactly the original's
order (974 968 978 984 96c 97c esi 970 980). The entries come from forwarding a parameter with one definition and one use. scene.skidMarkColor
loads y and z without them, but x becomes an int copy unless another store stands between its load and its store. A setter that writes alpha
first, for unk60 of the skid only, gives the original's bytes here (12 differing lines left, all from (2)); used for both particle sprites too it
moves sprite9dc's 0x6c. Not kept: one use, and the function is not exact.
(2) Registers of 0xb / 1. This corrects iteration 316: a full tie goes to the highest web NUMBER, not to the first use. The numbers are reused
from freed webs, last in first out. Condition: number(-1) > number(1) > number(0xb); ours are 96, 60, 95 (-1, 1, 0xb). They depend on the webs
of the code before, not on the order of the glow fields. 20 neutral spellings upstream shift all three but never swap the last two.
2026-12-23 (iteration 330, 48 variants): 27 -> 18 (18 raw lines, 22 before). skid and env are real std::string (`skid = dir + "SkidMark1.tga"`,
`env += num`; FlareStringInl / MissingText2 before, which iteration 264 could not replace), the skid colour is read from scene.skidMarkColor, weather and
the flare path are read from StageScene, and every unk60 goes through SetTint. Previous lines: commit 5ddc1e21. With Sprite::SetColor for the
skid the real strings give 82 raw lines. LEAD: SetTint for the skid's unk60 only: 12 raw lines, all from the 0xb / 1 registers; the other four
unk60 have alpha last in the original (0x6c, 0x720, 0x7f4: the other 6 lines).
Registers of 0xb / 1, replayed from the trace (all 304 new / free events right): the trio takes its numbers in the order -1, 0xb, 1 from one batch
of webs freed together, highest first, so 1 gets the lowest. The original's 1 > 0xb needs that batch to END at 0xb, so that 1 takes the top of the batch
freed before. No single added or removed web does that; the smallest changes found need three. Field orders and locals cannot do it.
2026-12-23 (iteration 330, merge review): 27 -> 6. Merged: SetTint for the skid's unk60 only (the LEAD above), not for all five. The original stores alpha
first there and last at the other four, so this is the order its instructions show. Four plain assignments in that order give 150 raw lines.
2026-12-23 (iteration 331, 443 forms, nothing kept: 6): the trio's web numbers are 103, 102, 99 (-1, 0xb, 1; traced). Sixteen neutral forms before the glow
block (named or inlined results, member or local sky, a digits pointer, a reference to the skid colour, locals for the effects and textures) give the
same bytes one by one; 14 traced: each moves all three numbers together or not at all. 384 random mixes of the 14: 12 raw lines (as now), 72 or 130.
The other 43 forms tried singly (field and declaration order, references, loader as a local) are 14 to 607.
2026-12-23 (iteration 333, 22 compiles, code unchanged: 6): traced: the tail block's pieces of the constants -1 / 0xb / 1 tie (priority 18) and get their web numbers in
the order of first use in the block (103 / 102 / 97); the original needs 1 used before 0xb. sprite6b4.unk3c = 1 before unk98 = 0xb gives the original's registers but moves
the load of 1 and the 0x6f0 store up (6 raw lines, now 12). Sprite's int fields as unsigned / long: same bytes. Glow helper, Sprite& and loop: 80 raw lines or more.
2026-12-23 (iteration 335, 24 forms, code unchanged: 6), traced (scheduler graph and web numbers). (1) Order: every int store of the two glow sprites has one successor (the
branch) and priority 3072, so they are issued in source order: 0x18, 0x1c, 0x98, 0x9c, 0x3c is the original's source order, and 1 is first used after 0xb. The earlier lead
(1 used first) is closed. (2) Registers: the numbers of -1 / 0xb / 1 (103 / 102 / 97) come from the webs freed by the second region split (rings, 10, -1, _Nullstr, 1, &texCache).
Replayed (a model, not compiled): 1 to 15 extra webs made with the locals and freed before that split or after the block, or 1 to 6 neighbouring webs or any one symbol removed, never
give 1 a number between the other two. Two of those six not split there would, and so would some sets of 2 or more webs freed there. No source for either found.
Setters for the ints (blend pair, 0x98 / 0x9c, depth = 1, all five) shift the inline budget: 108 to 630 lines (now 12); chained 0x3c / 0x98: 24.
2026-12-24 (iteration 336, still 6), traced and replayed. The third region split pops -1 / 0xb / 1 as the 4th, 5th and 6th of the seven web numbers that the second split
freed; a batch is popped in descending order, so 1 always gets the lowest, whatever the numbers are (64 file symbol counts moved the numbers, never the order).
The original's order needs 0xb on the LOWEST number of that batch. The smallest way found: `rings` has no register web (it lives in memory) and the web of 10 reuses a low
number (23). Checked with a diagnostic (the address of `rings` stored in a global, 20 or 33 file typedefs, chained digit stores): -1 / 0xb / 1 = 97 / 23 / 36 and the
original's registers. No natural source for it found: `rings` through an inlined int& or int*, a const int&, an array of one, long, declared outside, while / break loops: a web.
Neutral: the real type TextureCacheState for the loader.
2026-12-24 (iteration 336, follow-up, still 6): inline budget computed (inlsim.py): with these 55 inline sites the original's calls need a body of 1943 to 1973 nodes; this one has
1945, so `glow`, `map`, `msg`, `pp` and `sk` could go (before the direct digits the body was too small: _Eos of `env += num` became a call). The skid colour through
Sprite::SetColor gives another store order also inside its window (1967 to 1997). One helper for both glow sprites: 20 raw lines, one for both particle sprites: 32, both with
the original's calls. None of 24 mixes of string and glow forms changes the six webs of the second split, so 0xb and 1 keep the wrong registers.
2026-12-24 (iteration 337, code unchanged): second witness. The 1.00 build has this function at 0x411f00 (2911 bytes; tools/v100.py did not find it). It differs from 1.01 only in
three places: Config::Load takes two arguments, RainEffect is 0x5c bytes, and the first append of env calls _Eos instead of expanding it. The ring loop, the limit in memory and
edx = 0xb / ecx = 1 are the same. This text with the two-argument Load gives the 1.00 code too, except for the same 6 bytes (0xb / 1). Inline budget: that text has 1941 nodes, this
one 1945, and the _Eos call flips between 1942 and 1943 (inlsim.py), so with the same 55 inline sites the original has 1943 to 1946 nodes here: a filter for new spellings.
2026-12-24 (iteration 338, code unchanged: 6). CORRECTION to iteration 336, whose "`rings` lives in memory" is not the original's cause. Its slot [esp+0x38] is shared with the throw's const char*
temporary. Compiled: a `rings` whose address is taken (dead `if (0) f(&rings)`) gets a slot of its own ([esp+0x58]) and other slots move; in a block of its own the frame is 8 bytes smaller;
volatile is compared in memory (`cmp esi,[esp+0x38]`); in a struct with the glow or ring size 393 lines or more. None of these is the original.
The condition, counted again: the third split leaves seven numbers, taken from the top (39, 113, 109, 100, 99, 97, 23); -1 / 0xb / 1 get the 4th to 6th. The original needs 0xb on the last one:
two numbers fewer, or two more pieces taken before -1. The 33 forms traced here with otherwise equal code all keep seven and three (loader through a local or an inline getter, `rings` as
a class, union, const or reference, do-while, sky / size / digit locals). The loop or one ring in an inline helper with Stage* changes both counts, but also the frame (379 / 275 lines).
2026-12-24 (iteration 340, still 6): real types (SetTint and the ConfigVector copies stay). The loader is Stage::texCache with its real type (TextureLoader is a typedef of TextureCacheState), the scene fields are
StageScene's own members (particleColor, lensFlare, lensFlareSettings; the StSceneState view, FlareRect and Live() are retired) and the ring digits are a const table (kDigits).
These forms alone are too small for VC6's inline budget (1930 nodes): the original needs two more call sites (one before the strings, one between env's last append and its
c_str) and 1943 to 1946 nodes, which the getters HasLensFlare, GetWeatherEffect and GetParticleColor give (1946). With the two-argument Config::Load of 1.00 the same text has
1942 nodes and gives the 1.00 code (0x411f00) except for the same registers of 0xb / 1 and the size of RainEffect: _Eos is a call there, as in the original.
Open: the web numbers (traced: seven freed, three pieces before -1, as in iteration 338). The real types and the other forms traced here with equal code keep seven and three.
With a copy constructor in the config vectors the loop is the same code, but 69 nodes are missing. `num` as a local of an inlined append helper: frame 4 bytes smaller.
`for (n < 1)` over sprites908 (a real array of one: Stage::Stage builds it with the vector iterator) is removed by the compiler but leaves block borders: 48 lines or more.
The skid colour through (const Vec3&, float) copies ints: 30 lines.
2026-12-24 (iteration 342, code unchanged: 6), traced with the inline budget forced (analysis/leads/initenvironment_342_model/), so a form is judged by its code alone:
(1) With Config::GetVector3 returning the real Vec3 (`Vec3 loc = config.GetVector3(locKey);`, one more inline call, its copy constructor) the function needs none of the three getters
(HasLensFlare, GetWeatherEffect, GetParticleColor): 1895 nodes, inside the 1893 to 1896 that both builds need. Same 6 bytes. Lead: initenvironment_342_config_vec3.patch;
not merged: three other functions flip (LoadConfig, SetupDlgProc, operator+ 0x408fd0). `ConfigVector2 size = config.GetVector2(..)` needs a copy constructor too, but is then about 45 nodes short.
(2) The registers: the split when `i` gets esi always frees 10, -1, _Nullstr, 1, &texCache and `rings` (plus one dead piece of `rings`); 1 takes the number just below 0xb's from that batch. By
the number rules (worked out by hand, not compiled) the original's order follows if the piece of `rings` made by the first split dies at once (fewer than 2 references; here it has 3). In all 33 traced forms
with otherwise equal code `rings` is still in that batch.
(3) Ruled out with the budget forced: digit, texture cache and local-variable forms and 26 mixes (6 bytes at best); one glow helper 20 lines, a blend pair setter 28; the skid block as a loop over
sprites908 48 (its block border moves the Load call and the skid stores); the ring loop or one ring in an inline helper (no size gives the original's calls); region numbering as in functions of 100 blocks: 146.
2026-12-24 (iteration 344, still 6): (1) above is merged: Config::GetVector2 / GetVector3 return Vec2 / Vec3 and the three getters are gone. operator+, SetupDlgProc and LoadConfig are exact.
2026-12-24 (iteration 344, code unchanged): the 6 bytes do not depend on the amount of code in front (the wrap of temporaries' numbers at 1024, NOTES 344): 0 to 1016 more temporaries and
0 to 129 more own symbols, with the node count held, give the same 6 bytes. Only the number of webs freed by the second split counts, as in (2).
2026-12-24 (iteration 345, code unchanged: 6): the body was written again from the machine code of both builds without looking at this text; it came out as the same function (same 6 bytes with the
inline budget forced). Diagnosis with a patched compiler, no source form known: with this text, changing the priority of one web gives the original only if 0xb's last web drops below 18.
LEAD: `surfaceId = -1` of the two glow sprites after materialSources (or after flags) is 57 (68) bytes off, but then the original comes out exactly when the constant 2 gets priority 60 or 65
instead of 69, or the new Sky pointer 72 instead of 66 (two webs that compete at 69 / 66). So look for a form with that order that takes 4 off the 2 or adds 6 to the pointer; about 25 forms tried.
2026-12-24 (iteration 348, about 100 forms, code unchanged: 6), traced with the inline budget forced. surfaceId = -1 directly behind materialSources, or behind the ambient colour, gives the original
byte for byte as soon as the web of the new Sky is coloured before the web of the constant 2 (diagnosis: a patched priority, 72 for 66); surfaceId first never does. The flare sprites of
Car::LoadTextures (exact) set surfaceId behind materialSources too, but behind the flags and the emissive colour: that order leaves 9 bytes here. Priorities: 2 = 69 = 133 - 64, Sky = 66 = 74 - 8;
a block adds (webs in it) x (weights), a block the web only passes through takes its number of webs off. Enough, by that rule (not compiled): one more web in the block of `sky->direction` (74), or three
more in the blocks between the skid sprite and the second particle sprite. A texture kept in a local is such a web: carEnvTex 68 (one step), the skid texture 70 (wrong way). Not a web: Sky or its
direction through a local, reference, chained assignment or inline setter, rings copied to a second local, const rings. Lead: analysis/leads/initenvironment_348_surfaceid_after_sources.patch.
2026-12-24 (iteration 348, second part, 57 more forms, nearly all on that lead, code unchanged: 6). The rule holds: with the flare folder's name in a pointer variable the block of `sky->direction` gets one more web, Sky
is 74 and -1 / 1 / 0xb take eax / ecx / edx as in the original; but the pointer is then loaded from memory (306 lines), which the original does not do. The same code with other priorities came only from
carEnvTex through an inline setter or a named texture (2 = 68, two short). All else with equal code keeps 69 / 66: one shared texture cache reference or pointer at all uses, inline members of Sky
(reference, chained, accessor), five forms of Vec3::operator=, the folder as array or local, path.assign, long rings, `i` declared outside, wrappers of GetInt, Load and `new`, one-trip loops.
2026-12-25 (iteration 355, code unchanged: 6): class changes on the lead of iteration 348, about 75 forms and some 440 pairs of them, inline budget forced: colour members with constructor / destructor,
member or reference setters, setters and getters of Stage, StageScene, Sky, Sprite and Vec3, inline Load and SetGlow wrappers. None reaches Sky >= 2 (a tie is enough: Sky wins it); with equal code
the best is 68 / 66, from a Stage setter for carEnvTex alone. As far as traced, a setter's parameter adds a web only where it takes the result of Load, and only the Load of carEnvTex lies in the blocks that count for 2.
Why Sky is 66 and not 70: in a function of fewer than 100 blocks c2 (0x107223d5) walks each web from its first definition; the null path of `new Sky` is a second definition that joins a region
already walked, so its piece is always split off and does not count. With the rule for 100 blocks or more it counts (70), but the code of this source is then 2087 bytes off (patched compiler), so the original very likely had fewer than 100 blocks too.
2026-12-31 (still 6): each ring digit is read once into a local (`tens`, `ones`). Same code for 1.01, 1894 inline nodes instead of 1916. Built as 1.00 (Config::Load with two arguments) the text
gives the 1.00 code except for the size of SnowFall and the registers of 0xb / 1 (14 lines); with six direct reads of kDigits 30 lines. So a new form has two tests: both builds, and 1893 to 1896 nodes.
Two more searches (log, 2026-12-31), no form found. On the lead's order one of three changes of priority gives the original: Sky up to the constant 2, the constant 2 down, or particleSprites[0] down.

## Stage::Stage 0x40c9b0, 2027-01-01: the plain body

Since 2027-01-01 the constructor has its plain body with the 16 log statements of the 1.00 build, on top of the header rule.
Length3, SetStart and Bits are gone. `light->local.Row(0).Normalize()` or the up row as one Vec3 still differ (1 to 20 bytes).

The comment that stood above the constructor before:

// Exact (8656 bytes). What makes it match, each computed from a trace:
// - texCache.enableAlpha = 1 through a reference (SetEnableAlpha): the scheduler then ranks the member stores before it above `push a` of _itoa(a, ...);
// - sunPosition through SetStart, as the seven start positions;
// - the light's rows: m[8], m[10], then m[4..6], by element (five Row() sites less);
// - Length3 forced inline: 128 nodes less from the budget. The total before `ai += "data/stage"` is then 28471 (it has to be in
//   (28463, 28499] with the three appends expanding max_size), root's share 67 (below 69), and the total before the last c_str 34972 (in (34964, 35000]).
// The `node` local in the loop over blockObjs is part of it.

## Notes moved from the source (2027-01-01)

### File: translation unit (0x40c280..0x411110)

```
// The classes from here on are outside the precompiled part: StageScene::~StageScene 0x40eb80 stands behind the first
// function that needs it, as in the original, not behind the ctype guard.
// The Stage module (0x40c280..0x411110) is one translation unit: its pieces (0x40c830.., 0x40eb80, 0x410380..0x4110c0) surround
// Stage::Stage, Stage::~Stage, Stage::FillCells and Stage::LoadEffect in address order, and the loading-bar LoadSpan globals
// 0x508460..0x508494 (dynamically initialised by the _$E stubs 0x40c790..0x40c990, 7 objects) are read only from Stage::Stage and
// Stage::Build: file statics. The Stage body 0x40c790..0x4110c0 has no ctype<wchar_t>::id initialiser pair.
```

### Stage::Stage 0x40c9b0

```
            // the == 1 block sits out of line after the loop (VC6: if (!x) A else B)
            // (written == 1 first; its push is cross-jumped into the plain-object push below)
```

### Stage::Build 0x40fcc0

```
// One counter for all four loops, SpanAt() as in Stage::Stage for the bar, and the two progress values that the 1.00 build still
// uses (see the fakematch line). Traced: the `paceNotes` read of loop 4 needs a number 0 mod 4 and that of loop 3 must not be 0 mod 4;
// the inline sites settle that together with the budget.
    // fakematch: 2026-12-23 (iteration 324): `total` and `first` are unused here. The 1.00 build (0x40e4b0) computes both at these two places
    // and draws one bar over both loops: (i + 1) / total, then (i + 1 + first) / total. 1.01 has a phase per loop; without the leftovers the
    // inline budget is larger and one size() that the original calls is expanded in the last push_back.
```

### Stage::ScanEffects 0x410380

```
// Holding sceneObjs[i] in a reference keeps the original's dead lea.
```

### Globals 0x5083e8..0x50843f

```
// These eleven own the eleven empty initialisers (0x5083e8..0x50843f holds exactly eleven objects). Order: with a precompiled header
// the compiler lays .bss out from the last to the first.
```

### Stage::LoadEffect 0x410720

```
// The name tests read the material through the mesh (`mesh->material->name`) and the local `m` is taken after them. That load
// stands in front of `kind == 2` while VC6 threads jumps (c2 0x10708fa7: only a target block whose first instruction is the compare is threaded) and is dropped later as
// a repeated load; so the arms jump to the join. Each branch stores its own animator into mesh->animator (no shared STORE label), one order of the material fields in all four
// branches (effect last, as for the lake), lakeLoaded set before the strlen.
```

### Stage::LoadConfig 0x411600

```
// times of the intermediate level. The split times are indexed off this, buf is char[8], v is declared once per branch.
// Symbol-count tie: c2 keeps the constant webs (here nearly all of them string literals) in 64 buckets keyed by symbol number
// mod 64 (0x10727f41), and the bucket order decides which of t.n / t.p of each appended string gets its register first. The original
// sits on a tie: p first in "data/stagetimes" and buf but n first in ".ini". Three equal expansions with different results mean the
//    original sat on the same tie, so no spelling of the append can fix it: a form with a fixed order would treat all three alike.
// So any change of the number of symbols in front can bring it back; this body is exact at first-literal residues 24, 35 and 40.
// History: analysis/history/unk_411170.md
// All six gap products are the plain `v.x * gap * 1000.0f`. Which operand is loaded first follows from the inline budget: the
// function has 7437 nodes with the plain products and needs 7455 to 7582.
// fakematch: 2026-12-25 (iteration 357): the braced case and if blocks and the loop variable per loop were chosen because they supply those nodes
// (`time *= gap` did before); the trace shows that nodes are missing, not that they come from here.
```

### Stage::InitEnvironment 0x4137c0

```
// What makes it match: the local `cache` of the flare block. It changes the order in which registers are given out, down to those of 0xb and 1 in the last two sprites.
// Inline budget: 1893 to 1925 nodes give the calls of 1.01. The 1.00 build passes two arguments fewer to Config::Load (4 nodes) and has two more calls, so it allows 1896 at most. The body has 1895.
        // fakematch: 2027-01-01: the local was found by its effect on the registers; the 1.00 build is exact with it too, but nothing else shows that it was there.
```

### Vec3::operator- 0x414330

```
// Vec3::operator- (twin of operator+ at 0x419f00): the dead zero store is VC6's return-value flag for an
// object with a dtor.
```

### Stage::Build 0x40fcc0 and Stage::InitEnvironment 0x4137c0 (2027-01-01, both tags stay)

```text
Build without `total` and `first`: with `d -= p;` for the subtraction by component the inline choices are all right (748 nodes). What is left is one
folded load in the loop over the reset points (1714 of 1716 bytes). A second index for the last two loops gives 1716 bytes with 6 differing: the
stack slots of the first index and of `made` are swapped. About 1,800 forms, none exact.
InitEnvironment without `cache`: 57 differing bytes, all in the setup of cityGlowSprite and cityFlareSprite at the end, where the constants -1, 0xb
and 1 stand in other registers. With cityGlowSprite.surfaceId set before materialSources 6 bytes are left (0xb and 1 swapped). About 900 forms, none exact.
```

## 0x4137c0 `Stage::InitEnvironment`, 2027-01-01: SetTint

SetTint is a plain inline function instead of a __forceinline one. Sprite::SetColor in its place gives 2912 bytes with 943 differing (it stores
alpha last); a SetTint that takes the Vec3 gives 67 to 804 differing bytes.
## Stage::~Stage 0x40ebc0, 2027-01-01

With `ambientTrack->sample` 4 bytes differ; a random search from there: 1,240 forms, none exact.

## Stage::~Stage 0x40ebc0, 2027-01-01: GetSample

SoundSystem::Play, Play3D and Update3D, Car::UpdateSounds and the four ReleaseSample calls of Game are exact with SoundSource::GetSample() and with the member.
~Stage alone needs the accessor, so the tag stays.

## Stage::Build 0x40fcc0, 2027-01-01: the last loop

Without `total` and `first`, one index: 1714 bytes, and the only difference in kind is the folded load of `paceNotes` in the last loop. No effect there:
a declared-then-assigned pointer, a reference to the record, a named cell or vector, `while`, `++i`, a reversed condition, `return;` after the loop, no float casts.
All 15 ways to share or split the index over the four loops, declared at the top or in the loops: (i, i, j, j) is the best with 6 bytes.

## Stage::InitEnvironment 0x4137c0, 2027-01-01: SetTint

`cache`: a search from the 6 byte form (surfaceId first), 1,320 forms, none exact.
Four plain stores (alpha first or last), a reference or a copy of skidMarkColor: 2936 to 2941 bytes instead of 2914, 995 to 1143 differing. A ColorF: 2943.

## 0x4137c0 `Stage::InitEnvironment`: compared with the 1.00 build

2027-01-02: The 1.00 source is ours with Config::Load of two arguments. Counted on the 1.01 text, 1.00 needs fewer than 1893 inline nodes (1893 leaves 9 lines, 1889 none), while 1.01 accepts 1889 to 1919; the former text had 1919 and left 9 lines of 1.00. Dropped since: the locals glowMap and map, the six separate key digit stores (now two chains), `layer(path)`, the separate blend stores of the city sprites (now chains). This text has 1889 nodes, is exact in 1.01 and gives the 1.00 code. Without `cache` 57 to 740 bytes of 1.01 and 10 lines of 1.00 differ; Sprite::SetColor for SetTint is 125 lines off, four stores 59.

## 0x40fcc0 `Stage::Build`: compared with the 1.00 build

2027-01-02: 1.00 uses both locals: the sum of the two sizes divides the progress of the one bar, and the size of preloadObjs is converted to float.

## 0x4137c0 `Stage::InitEnvironment`, 2027-01-02 (both tags stay)

ColorF::Set for the skid color gives 943 differing bytes. A forced Set that stores alpha first is exact (1.00: 9 lines off, 0 with SetTint), but LoadConfig (4522 bytes) and
BuildFrontEnd (56) need alpha last, so it would be a second setter with one user. A three-float Set with a separate store to the alpha: 952 to 984; a Set that takes the Vec3: 66 at best
(it copies the three floats as integers, the original loads them with fld). Without `cache` every one of these is 57 bytes or more off.

`rc.v[i]` has to stay: `rc.r` and so on take nodes from the function (737 bytes).

## 0x40fcc0 `Stage::Build`, 2027-01-02 (tag stays)

1.00 (0x40e4b0) also builds the text of the loading label in front of the first loop and divides by `total`; 1.01 moved that text away. Nothing new for the two locals.

## Stage::InitEnvironment 0x4137c0, 2027-01-02

Exact with ColorF::Set, `rc.r`, `rc.g`, `rc.b` for `rc.v[i]`, and the members `sparkSprite` and `particleSprite` in place of `particleSprites[2]`.
With Config::Load of two arguments the text gives the code of 1.00. An array member with a constant index costs 2 more inline nodes at each use than a
named member, and with the array the function was too large. `skidSprites->` in place of `skidSprites[0].` brings 1.01 to exact as well, with the array, but is
9 lines from 1.00. skidSprites is an array of one: the constructor and destructor of Stage use the vector iterators with a count of 1.
SetTint (tag kept): twelve forms, among them Set with a Vec3, accessors, a ColorF assignment and plain stores, copy x as an integer or worse; the
original loads x, y and z with fld and stores alpha first.
