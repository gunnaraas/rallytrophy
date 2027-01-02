# Attempt history: src/service_menu.cpp (formerly src/unk_445e80.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x445e80 `ServiceMenu::ServiceMenu()`

Matched 2026-11-16: colour quads written through float pointers, constant store order found by tools/reorder.py.
Same size (1603), 1 instruction differs (7 bytes): the store of tuneSelectors.unk98 (0x3e4) lands two slots before the
original's. original: FUN_00445e80
2026-11-16: the two colour quads written through float pointers (SMA_C/SMA_D: `float* c = s.unk60; c[0..3]`) instead of
s.unk60[i] took 69 -> 7 insns (the strength-reduced loop base became sprite+0x68 like the original's, and the straight
stores stopped being hoisted); a hill-climb over the statement order of the straight sprites (any order is neutral, the
scheduler places the stores) then reached 1. The sprite order damageIcons, damageBar, tuneSelectors, repair, tune, info,
startRace, load is right. Moving tuneSelectors.unk98 anywhere in the sequence leaves the 1-insn difference.

## 0x448f80 `void ServiceMenu::DrawInfo()`

2026-12-04 rung 0: fixed 1 relocation target (the 0x72 caption row is at 200.0f * scale, not 22.0f)
Matched 2026-11-12: string table reached as ((Rally*)(game + 0x39a4))[rally1].a[stage1] (keeps 0x39a4 out of the lea); SMF_Str dtor re-reads ptr[-1] per use.
original: FUN_00448f80 (page 0 of ServiceMenu::Slot3)

## 0x449860 `void ServiceMenu::DrawTune()`

Was: NONMATCHING, 3004 = 3004 bytes, 182 differing (row spill position before itoa, eax/ecx/edx rotated from there on).
2026-11-17: frame now exact (0x90, 3004 bytes); insdiff 206 -> 145 lines. Levers: the two x-width forms were swapped
(`right` branch: single expression DAT*985 - GetWidth; timeLeft: x=DAT*985; x = x - GetWidth), buf[32], scaleX/scaleY as
direct member stores instead of SetScale (inline arg temps hoisted the second fld). Left: orig spills row to [esp+0x1c]
right after the scaleY fld (ours after the scaleY fstp), then eax/ecx/edx roles in the itoa/Print arg setup and the
-1/edi/esi/eax pairs in the tuneSprite else branch; the older notes (frame 0x98, buf[40]) are obsolete.
Tried: row at function scope, row==i, cost via unk28, SetScale/cost/color statement orders: no change.
Tried 2026-10-31: buf[16]->buf[40] matches the original frame size 0x90 (279->229); 720 decl-order permutations of uv/pos/color/buf/i/unused, x/y swap, separate j counter, color.value=-1, volatile z did not beat it; still differs: uv/pos/color/i slot order (original: i low, uv/pos above, Color above them) and -1 held in ebp.
Tried 2026-11-01 re-pass: ~20 variants (tune loop as do-while over int* tp with volatile k=5 like DrawRepair, k/row/i merged into one local, y/x and k/row/dummy decl orders, buf[32]/[40]); the code already equals the original apart from stack offsets (loops, -1 in ebp, calls identical) and decl order never moves scalar slots; original frame has x/y at 0x18/0x14 with a hole at 0x10 and row/k shared at 0x1c below uv/pos, ours puts x/y at 0x10/0x14 and the counter above pos (229 insns differ, all slot offsets); no behaviour bug found (per-entry tune[i] vs tuneOrig[i] already correct).
2026-11-12: the two selector markers as `x = (...) * DAT; y = DAT * 551; stores` (x kept on the FPU stack like the original) and `int row = unk28;` hoisted above the second marker: 229 -> 63 insns differ (3000 vs 3004 bytes). Left: frame 0x98 vs 0x90 (original spills (float)tune[row] into a slot at 0x6c, ours adds slots) and the uv store order in the changed-tune quad.
2026-11-15 round 14: 511 -> 203 differing bytes, size 3000 -> 3004 (exact): x(604) as its own statement before the Print, x(985) - width in one expression, damageBar uv stores after the pos stores. Left: SetScale/color-store interleave and row-spill position near itoa, edx/eax in the tuneSprite else branch.
2026-12-04 rung 7: raw offsets gone (bigText via MenuGame::rankText, +0x130/0x134/0x138 via file-local WrapTextView); 182 bytes unchanged; cost/scale statement-order variants (5) no change.
2026-12-05 rung 10: exact. The two plain `lil->color = DAT_00508c04` stores (before the cost itoa and after the final SetScale) are `lil->SetColorObj(Color(DAT_00508c04))` like the rest of the function: the Color temporary takes a scratch register, which moves the row spill up and shifts the eax/ecx/edx rotation of every later temp. Found through DrawRepair, where the same swap moved whole blocks.
original: FUN_00449860 (page 1, the Tune tab)

## 0x44b510 `void ServiceMenu::Slot3(int skipPresent)`

Matched 2026-11-12: inline SetColorObj(Color(...)) for both title colours, `rally + 0xb5` written twice, inline
SetScale for the 0.75 block, and ONE x variable for the rally title and the item list (its lifetime decides
which stack slot the title temporaries share; see NOTES on slot order).
Tried 2026-10-31 re-pass: the three tab guards merged into the original's `if (D464 || D454) {i==3; D454&&i==2&&!D45c; D464==2|3&&i==2}` shape and D464 read once at loop top (`int f464 = DAT_00501464;`) so eax=D464/ecx=D454 as in the original: 65->57 insns, loop guards now match; ~45 variants more (colour/scale store order, rid/width locals, x/y decl order, print arg locals) fail to fix: title block picks edx for the colour and the rally-title width/rid load order, 1008 vs 983 bytes.
original: FUN_0044b510 (vtable slot 3, Draw; the jump table 0x44b8e8 is its switch)

## 0x44a420 `void ServiceMenu::DrawRepair()`

// Now 2256 = 2256 bytes, 70 differing: see the 2026-12-05 line; the notes above it describe older states (register swap, volatile k) that are fixed.
// Same structure and constants (built 2206 vs 2256 bytes). VC6 hoists the zero constant into ebx for the entry block
// (the loop index reuses it) where the original keeps -1 in ebx and the loop index in ebp, so registers and frame slots
// differ (the original also has a separate memory loop counter for the damage loop).
// Tried 2026-10-30 night: 277->176 via damage loop on a separate int j with float* dp walking damage[] (repair read as dp[-14], same data), x/y decl swap, bool selected; still differs: original keeps -1 in ebx (or ebx,-1 / push ebx) where we push imm, and first-loop index/pointer regs (ebp/ebx) are swapped; z=-1 volatile store, white locals, Color/int variants did not move it.
// Tried 2026-11-01 re-pass: 176->168 insns (1105->925 bytes): damage loop as a do-while over `float* dp` with a volatile down-counter k=7 (the original has dp walking in ebp, the count in a [esp+0x24] slot, no guard), y(248) assigned before x(601) so the slot stores follow the original; ~25 variants (decl order of i/dp/k, loop forms, -1 via int/white temp, ptr walk of SMH_PartText, i==unk2c, unsigned i, if/else colour) did not change the remaining diff: first loop has i/ptr in ebx/ebp swapped vs the original's ebp/ebx and -1 lands in ebp not ebx after the loop (so DrawQuad pushes ebp), loop x/y slots 0x14/0x18 swapped; the original has no EH states in the loop so empty-dtor colour structs do not apply.
// 2026-11-12: 30 more variants (loop tp pointer, if/else and SetColorObj colour, direct text->color, x/y decl swap, k/dp declaration placement): unchanged 165 insns; i/tp and -1/dp register pairs stay swapped.
// 2026-11-13 round 2: 65->63 insns (x(339) computed before y(262)); ~45 more variants on the -1/dp ebx/ebp swap (white int/Color locals, separate white for the loop, col set inside loop, dp/k/col order, loop forms, repair[7-k], float dv=*dp) all 65 or worse.
// 2026-11-15 round 15: 63->62 insns (u and v both initialised before the level tests); k-- order, y+=, dp++ order, SetColorObj/scale/x/y reorders, non-volatile k all no gain.
// 2026-11-17: an extra col.value=-1 store inside the damage loop (before its DrawQuad) fixes the ebx/ebp swap (insdiff 150->131) but adds 7 bytes (or ebx + spill); no zero-code way found to raise the -1 weight. Loop-tail/dp++/k order, Color(-1) temp, text->color direct, dv local: no gain.
// 2026-12-05 rung 10: 1066 -> 70 differing bytes, size 2255 -> 2256 (exact), volatile counter gone. The one-byte gap was three `fld [ebp+0]` (dp in ebp, +3) against two `push ebx` for -1 (-2). Levers: (1) the two damage-bar quads go through DrawQuad with `col` by value like the first one (not vf66 with col.value), so -1 stays in ebx; (2) the damage loop is a plain `for (i = 0; i < 7; i++)` over damage[i]/repair[i] (VC6 makes the walking pointer and the down-counter in memory itself); (3) `col.value = 0xff000000` before the font lookup and `x = DAT * 607` as its own statement fix the three black Prints; (4) colour set with SetColorObj(Color(..)) after x/y in the 0.75 block, final scale as SetScale: Color temporaries and their position rotate eax/ecx/edx for all later temps (a plain `text->color =` there costs 70 more bytes). Left (13 insns, same instructions, int/x87 interleave only): the vf35(&damageBar) push and one pos.y store in the first bar quad, the 1.0f pushes and y copy in the second, and the colour load one slot late in the 0.75 block (original: fld x; mov eax,colour; fmul). Statement-order sweeps of both quad blocks (280 orders), split y stores, named Color/DWORD colour locals, a hoisted string local: no change.
// 2026-12-08 (iteration 75 agent): 70 -> 17 differing, size 2256: the bar width as `DAT_0056aea8 * (d * 402.0f) + x` (product of d*402 first, then the scale) fixed three of four hunks; left is the first bar quad (damageBar vf35 push and one ecx reload one slot early). Temps for x/y/w, vf35 moved (breaks size), pos/uv/dev locals, chain order, 0.75-block colour/scale locals, 22 random statement orders of the bar quad: no gain.
// 2026-12-08 (rung-2 agent): still 17. ~30 more compiles on the first bar quad: split/reversed pos y stores around the uv[1].x/uv[2].x pair, uv temps and swapped uv pair, x/y/uv statement moves, vf35 placed after d/x/y/uv (size 2225 or 2260), `Sprite* bar` local before/at the call (47), cast receiver: no gain. Original puts `mov [esp+2c],ecx` after `fst [58]` and the vf35 ecx reload/lea/push after `fstp [50]`; ours schedules the int stores and call setup one slot earlier.
// 2026-12-08 (rung 9 agent): 1.00 witness (v100.py maps only the tail, 'changed' ratio 0.52; real 1.00 start is 0x446980): 1.00 has the SAME first-bar-quad hunk as the 1.01 original (mov [34],eax; fst; mov [2c],ecx; fstp; mov ecx,ds; lea; fmul; push) in a different frame, so the original's source shape there is stable across builds; the only 1.00/1.01 edit is an extra non-inline-ctor object (Color-like, EH state 3, ctor call with 0) at entry, unrelated to the hunk. ~55 compiles, still 17: statement orders/splits of the pos/uv group, uv[2].x-first, d forms (ternary/zero-first), vf35 position, uv width temp/const, x/y/uv decl-order moves, 22 random orders of the whole block: no gain.
// 2026-12-09 (rung 6, context): not a symbol-table reactor. 0..30 unused typedefs at the file top and after the last include, 0..30 forward struct decls after the last include, and 0..30 dummy static functions right before this function: all 124 compiles leave 17 differing bytes (ServiceMenu::Init stays 25 too).
// 2026-12-13 (iteration 124, rung 3b, ~41 compiles): still 17. In the original the first bar quad interleaves pos[1].y [34] / fst uv[2].x / pos[0].y [2c] / fstp uv[1].x, then ecx,ds / lea / push after the fstp; ours stores both pos y first. Tried: d as double (19), ternary d (28), d via if(!repair) (34), uv/pos[1].x order (20), pos y/uv chain splits, reversed chains, copy-from-member stores (17-19, or size 2254 when pos x is split), local for d*402 (size 2264), uv width local, mul/add operand order, d declared at top: no gain.
// 2026-12-13 (iteration 127, rung 3b, ~12 compiles): EXACT (17 -> 0). Lever (k): volatile store of pos[0].y after the uv[2].x store holds it behind the fst; pos[1].y, uv[2].x, uv[1].x stay plain stores. Also the bar width is (d * DAT_0056aea8) * 402.0f: the old DAT * (d * 402) matched bytes but had the two fmul constants swapped (reloccheck).
// Merge review 2026-12-13 (iteration 127): the bar width is now `(d * DAT_0056aea8) * 402.0f + x`: the old
// `DAT_0056aea8 * (d * 402.0f)` spelling matched the bytes but swapped the two fmul constants' relocation targets.

## ServiceMenu::Init 0x4470a0 (exact since 2026-12-23, iteration 321)

Moved unchanged from the comment above the function.

```
// Was: 2806 vs 2806 bytes; 65 differing bytes. The code and every std::string inline/out-of-line decision match; left: the
// loop prologue schedule (the original keeps the induction start in eax, mine in esi) and the frame slots of the
// double d / float f temporaries (original -0x1c/-0x14 above the 5-byte text array at -0x24, mine 8 bytes lower).
// 2806 vs 2806 bytes; 25 differing bytes (was 65, then 61). Code, std::string inline decisions and every frame slot
// match; left: the loop prologue schedule (the original computes the induction start stageNo + 1 into eax and stores
// it first, then reloads esi at the loop top; ours computes it into esi after the rallyNo*5 lea and skips the reload).
// Tried 2026-10-30 night: ~30 variants (decl order of d/f/text/whole/tenth, function-scope vs loop-scope, text[6]/[8], struct text, hoisting text init); slot order never moved (mine d,f,text low-to-high vs original text,d,f) and the eax-vs-esi stageNo+1 prologue is untouched.
// Tried 2026-10-31 re-pass: 17 more variants (text declared first/function-top/nested block, d/f function-scope/nested/no named d/volatile d, 8-byte text holder struct); layout of d,f,text is invariant (the named d is folded to a temp, p.cpp == base) so slots stay 8 low, 40 insns differ; permute skipped (>10 insns).
// Tried 2026-11-12: an inline FloatToInt-style helper for the two roundings moves d/f/text and whole/tenth (177 bytes,
// worse); text declared first with a late int/struct/memcpy init: unchanged. Probes: extra stores to text do not move
// it, one reference fewer on d moves d above f. So the original has fewer counted references on d and f than ours.
// 2026-11-12: 15 more variants (separate f/g, double fr via qword asm, no d, text first/last with explicit stores, stage1 local, loop-counter forms): unchanged 40 insns.
// 2026-11-16 (r20): ~55 more variants (stageNo++ before the loop with shifted uses, 45 operand-order forms of n/b3/==5, hoisted s1/base2 locals, rallyNo*10+0xbe): none below 40 insns; sizegap now shows only the hoisted stageNo+1 temp in esi vs the original's eax (3 hunks, +-6 bytes).
// 2026-11-16 (helper lever): inline free helpers (Inc1/Setv/Adv/Digits) for stageNo+1, leading member stores, stageNo++ and the text digit stores: 40 insns unchanged or much worse (150-1800 bytes); nothing kept.
// 2026-11-18: LEVER10 pass (~25 compiles). KEPT: `double fr = d - floor(d); f = (float)(fr * 10.0);` 65 -> 61 bytes (fixes the eax/esi reload order in the loop head; text/d/f slots unchanged). Failed: SM_F2I float/double/int& inline helpers (177-1779 bytes, helper param takes the lowest slot, n locals leave -0x8c/-0x7c), len as double (+12 bytes), two floats f/g (177), text declared first (103), stageNo++ forms (+-12..1777), extra/redundant text stores (folded, no slot change).
// 2026-12-04 (rung 9, 1.00 witness): 61 -> 25. One `type` variable reused for both surfaces (not type1/type2): the
// slot packing of every loop temporary flips to the original's (text -0x24, d -0x1c, f -0x14; type shares f's slot as
// in 1.00 and 1.01). The roundings now use the house FloatToInt helper (same bytes, no __asm in the body). A 1.00
// reconstruction of this body (bench: no 4.8 hack/b2/b3, `- 0.5`, char appends, `if (arcade) _itoa(n - firstArcade)`
// else `_itoa(n)`) matches 1.00 except the same prologue (lea esi) and a swapped dead-param slot (IV +8 vs +0xc), so
// the prologue is a source-shape problem present in both builds. ~200 compiles + permute.py 25 min: 30 n/loop/for/
// do-while/s-counter/++stageNo/prologue-decrement forms, arcade forms, float spellings, nested C_Str assigns,
// weight probes (extra b/type/t uses): the prologue never moved.
// 2026-12-04 (rung 10, ~150 compiles, nothing kept): the residual is register allocation, not schedule. Ours computes
// the IV start stageNo+1 straight into esi (the loop-top register of n, rallyNo dead after the R lea); the original
// (1.00 and 1.01) computes it into eax while esi still holds rallyNo, so its IV init precedes the R=(rallyNo*5+0x5f)*2
// hoist. Canonicalised away (preheader unchanged): 16 spellings of R, n/b3/hack operand forms, inline helpers for the
// name id and the itoa pair, R/rallyNo/stage locals inside or before the loop, b1-b3 decl orders, reference locals,
// unsigned n, prologue forms. Only CFG changes flip the order (no arcade branch, or the branch moved before n's itoa
// uses: IV init first, but R then takes esi and the body changes, 1650+ bytes); `R + stageNo + 1 + i` written in the
// call gives the 1.00-style IV-first preheader with an explicit esi reload but folds R into a second IV (1724).
// Explicit guard / stageNo++ / separate first-stage counters break i elimination (1750+).
// 2026-12-05 (math.h f-wrapper sweep): floorf: 25 -> 1440 bytes (size 2810); not kept.
// 2026-12-08 (iteration 65-71 levers, ~30 compiles, nothing kept): compare operands as locals (cur/rn/stage0/firstRally), earlier-branch named locals (NumberOfStages, rid, rallyDisp, arcade), own temps for nameBase/r5/nid, stageBase/slot copies, decrement order, ++i, operand swaps: prologue unchanged at 25 (3 insns); several (a1/a4/a8/a9/c5) 100-1900 worse.
// 2026-12-08 (c4, ~45 compiles, nothing kept): stageNo (the [ebp+0xc] home) as the loop variable (for-increment, top ++stageNo, pre-loop ++, copy n0): i elimination breaks, 1758-1963 bytes; per-iteration pointer locals at the loop top (all five string arrays / names only / captions only): 148 / 25 / 1777; rallyNo/stageNo/count re-stored after the loop to keep esi live: +25..+1989 bytes worse; `first = stageNo + 1` local before Config / before the loop / as loop bound, do-while, n-driven loop: 1775-2061; R as local, `1 + stageNo + i`, `n + R`: 49 / 25. The 3-insn prologue stays at 25.
// 2026-12-08 (rung 7, types, ~62 compiles, nothing kept): unsigned n/i/firstArcade/count/stageNo/rallyNo params and rally/stage/stageCount members, short/long i, i declared outside the loop, n written as i+stageNo+1 / 1+i+stageNo / stageNo+i+1, members (stage, rally) read instead of the params, --rallyNo/-= 1 forms, cached cur/firstStage/nStages locals, rallyNo*10+0xbe, i != count / i <= count-1 (25 / 27 / 31 bytes, or 1600-1970 when the IV changes); the 3-insn prologue (IV in esi vs eax) stays at 25.
// 2026-12-08 (rank.txt lever, ~40 compiles, nothing kept): stageNo copies (pre-decrement `first`, post-decrement s at function top / after Config / after path / in loop, `first` after firstArcade), stageNo left unmutated with members stage=stageNo-1 (2786-2789 bytes, 1965 worse), rallyNo copies rn/r0 for the ==0 test and the name id, loop copies k=i / m=n / cnt=count, n declared outside the loop, member-store orders (stage/rally/stageCount/decrement positions: 29-53 or 1683-1986), --x in the member stores: all canonicalise to the same 25 bytes or worse; the IV start stays in esi.
// 2026-12-13 (iteration 126, rung 3b, ~46 compiles, nothing kept): levers (i)/(j): folded second reads `(x ? x : x)` on stageNo/rallyNo/count/firstArcade/i at each use site and member store (n, b3, ==5, R, ==0, name id, itoa, rally/stage/stageCount stores): the preheader stays at 25 bytes / 3 insns when the fold is on a store or an unused site, and 1744-2010 bytes worse when it hits a loop use (IV changes); reference locals for rallyNo/stageNo, member reads (rally/stage/stageCount), hoisted `zero` bool (1981), firstArcade moved to the loop head, dead nn/sn temps: all 25 or much worse.
// 2026-12-13 (iteration 140, rung 3b, ~54 compiles, nothing kept): levers (s)/(t)/(p)/(q): extra initialised locals (zz/z1/pz), temp-reuse n forms (n+=i, i+1+stageNo, stageNo+(i+1), n=stageNo+i;n++), separate nn for b3, hoisted first/base/sn1 locals (1727-1812 worse), hoisted rallyNo==0 test and nested ifs, rn const copy, decrement/member-store order (29-53), count>i, do-while, section declared late, early return on count<=0: all 25 bytes / 3 insns or far worse; IV start stays in esi.
// 2026-12-14 (iteration 164, rung 3b, ~13 compiles, nothing kept): fresh angles: key declared per use (81 insns off), stageNames before/after the section string (137), stage/rally/stageCount members read instead of params (128/4/46), i declared outside the for, const n0 copy, firstArcade decrement split, rallyName after the GetInt calls (10), float len split decl, n = i + 1 + stageNo operand order: all 4 insns (the IV start stageNo+1 in esi instead of eax) or far worse. Original stores the IV to the stageNo home slot [ebp+0xc] from eax before the R lea; still a register-allocation difference.
// 2026-12-17 (iteration 250, ~6 compiles, nothing kept): the original stores the IV start stageNo+1 into the stageNo home slot [ebp+0xc] from eax (so the original's loop variable may share the parameter's slot); pre-loop `stageNo = first` with the loop using stageNo + i (2793 bytes, 1759 diff), a pointer-walked `std::string* pn = stageNames; ... pn++` (2827, 1795): worse; prologue stays at 25 bytes. The typed-container lever that fixed RasteriseObject (raw view -> typed members) has no counterpart here: the members already are std::string[3].
// 2026-12-22 (iteration 297, ~6 compiles, nothing kept): scheduling-window lever (NOTES iteration 296): commuted spellings before the loop (`GetText(rallyNo + 0xb5)`, `_itoa(1 + rallyNo, ..)`, `n = i + stageNo + 1`) and `firstArcade--` as its own statement: 25, preheader unchanged. Probes (removed): 1-6 extra global stores at the function top shift every later instruction by 1-6, yet the preheader keeps R first and the IV start in esi, so no instruction-count window reaches it: R-before-IV is fixed before scheduling (register allocation already sees rallyNo dead at the IV start).
// 2026-12-22 (iteration 306, traced, 212 variants, nothing kept): the loop pass puts every hoisted expression before every start value it makes, so the original has
// stageNo + 1 evaluated between the guard and the loop (live into it), or R not hoisted by that pass, while i is still replaced by number + (-1 - stageNo). No form found.
```

## ServiceMenu::BuildRects 0x44afd0 (2026-12-28, tag kept)

Cause found: `m_items.push_back(rect)` needs 1076 to 1201 caller nodes for the original's expansion, the source has 940, and 1.00 has no
dropped log call here. `__forceinline Vec2(const Vec2&)` makes this function exact with push_back but breaks 18 others, among them
HighScoreMenu::Frame, SlotMenu::Frame and TrackSelectMenu::Run.

## ServiceMenu::DrawRepair 0x44a420 (2026-12-28, tag kept)

28 natural statement orders without the volatile store: all differ, by 40 lines or more.

## ServiceMenu::Init 0x4470a0 (2026-12-28, tag kept)

The window is 1425 to 1447 caller nodes; the source has 1446, the fully braced form with `rallyNo == 0` has 1456.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4466b0: "firstindex: %i", "loaded image: %s"

## 2026-12-28 (iteration 369)

BuildRects: `m_items.push_back(rect)` for the reference with insert (tag gone; Vec2's free copy, analysis/history/headers.md).
Init 0x4470a0 (tag kept): fully braced it has 1456 nodes, 1447 is the most. `rally = --rallyNo` 1450 (8 lines differ), one GetText with the condition inside 1423 (141),
the digits without locals 1446 (216), whole and tenth without locals 1446 (14).

## Notes moved from the source (2027-01-01)

ServiceMenu::ServiceMenu 0x445e80

Colour quads are written through float pointers (SMA_C/SMA_D); the sprite order damageIcons ... load is required.

ServiceMenu::Init 0x4470a0

Reads the names, lengths, times and surfaces of `count` stages from the info.ini of the rally.
Two oddities of the original: the last digit of the seconds is `t & 1`, so it is only ever 0 or 1, and the length
of stage 6 of rally 1 is fixed at 4.8 km.
What makes it match: the 0-based stage index `k` and the text id `rallyNo * 10 + k + 0xbf`, as in
TrackSelectMenu::Setup (0x4418d0), the number being k + 1 everywhere, and no named fraction.

ServiceMenu::Init 0x4470a0 (stageSurfaces)

fakematch: 2026-12-24 (iteration 343): _Eos stays a call in this assignment (share 45, it needs 46): the three unbraced statements and
`!rallyNo` above keep the function 10 nodes smaller than the braced form with `rallyNo == 0`.
2026-12-24 (iteration 344): with IsArcadeMode and UseImperialUnits (include/game_state.h) again exact; any one pair of braces is still too much.

ServiceMenu::Frame 0x447e50

The mouse warps build an inline-constructed temporary (Vec2). The first arcade-tab test reads g_race.networkGame directly
while the later ones use the hoisted local copy (a local there lets the compiler thread the hidden-tab jump, the
original does not).

ServiceMenu::DrawTune 0x449860

Page 1, the Tune tab. All colour stores use `lil->SetColorObj(Color(...))`: the Color temporary takes a scratch
register, which moves the row spill and the later eax/ecx/edx rotation. buf[32]; scaleX/scaleY are direct member
stores.

ServiceMenu::Draw 0x44b510

Inline SetColorObj(Color(...)) for both title colours, `rally + 0xb5` written twice, inline SetScale for the 0.75
block. ONE x variable for the rally title and the item list (its lifetime decides which stack slot the title
temporaries share). The jump table 0x44b8e8 is its switch.
MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1).

ServiceMenu::Init 0x4470a0 (2027-01-01)

Tag retired (unbraced statements and `!rallyNo`, to keep the function small enough for _Eos to stay a call). With `std::string full = path;`,
`std::string path = "data/tracks/track";` and `std::string section = "Stage";` in place of the constructor form, the braced statements and
`rallyNo == 0` are exact: the initialisation with `=` counts fewer inline nodes than `std::string s("...")` and gives the same code. With two of the
three the function is exact when `!rallyNo` stands in place of `rallyNo == 0`, or when that one statement has no braces.

## ServiceMenu::DrawRepair 0x44a420, 2027-01-01

Search from the plain form: 6,280 forms, none exact, 17 bytes at best.

## 0x44a420 `ServiceMenu::DrawRepair`: compared with the 1.00 build

2027-01-02: The instructions around the volatile store are in 1.00; those of the plain store are not.

## DrawRepair 0x44a420, 2027-01-02: nothing replaced

About 1,100 forms with chained stores: 17 bytes at best. Traced: in the original the store of pos[0].y waits for the store of uv[2].x, in ours it is free earlier.
