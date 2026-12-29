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
