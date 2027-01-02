# Attempt history: src/game.cpp (formerly src/unk_4303e0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4309d0 `void Game::FUN_004309d0() {`

Matched 2026-11-16: while(1){if(DAT_0057b9f4) goto cleanup;..} loop with the audio tail written out in each of cases 0-2 (no goto); a goto-shared tail never matched.
2026-12-04 rung 0: fixed 7 relocation targets (case labels 2/4/5/6 relabelled to the original jump table; FUN_004a4870 gets "data/options.cfg", not game.ini).

## 0x430f60 `void Game::FUN_00430f60()`

Was: NONMATCHING, 3301 vs 3300 bytes; every string expansion, call and EH state matches. VC6 swaps ebx/ebp from 0x43133d on (`this` in
ebx, the original ebp), costing the bl store in .bik's _Eos(0), and the four line sprites' field stores don't interleave.
Tried 2026-10-30 night: ys/uiBuilt order, Style reordered/interleaved with Upload, Style via this->line* fields, chained field-major style stores, deferred field assignment; all 182 or worse (original pushes edi early and interleaves the four sprites' style stores field-major across eax/ebx/ebp/edi; no source shape reproduced it).
Tried 2026-10-31 second pass: 25 more variants (field-major FM macro/chained/reversed Style = 273 worse, if-wrapped body, volatile -1/self idiom early = worse, declared-first sprites, const locals); stuck at 182: original keeps `push edi` in the first block (we sink it past the new/null branch to the join), which shifts stack offsets by 4 and changes how VC6 interleaves the Style stores.
Tried 2026-10-31 third pass: 23 volatile/early-use variants for the early `push edi` (volatile uiBuilt read/store, volatile dummy locals, volatile xs/ys, volatile background/lineMain pre-stores, volatile self, bg local, ys before uiBuilt, int h, hoisted -1/6 consts); all 182 or worse (269-275 when a volatile is added before the new), push edi never leaves the join.
Tried 2026-11-01 re-pass: 11 more (Style order reversed/rotated 212/200, Style interleaved with Upload 430, volatile uiBuilt store 184, split sprite decls, int one/m1 locals, bg local, uiBuilt before xs); nothing under 182.
Tried 2026-11-15 round 14: 12 more (xs/ys split decl+assign, uiBuilt moved, Style via line* fields / array loop / before Upload, sprite locals after stores, texture chained assign, int w local); all 182 or worse, no change kept.
2026-12-05 (rung 10, eax/cl string lead): not this shape; every G3_String site already has the original's al/cl and eax/edx registers. The 1-byte gap is the ebx/ebp swap: the original's .bik _Eos(0) stores `bl` (n == 0 in ebx), ours has n in ebp (no byte register) and stores imm 0. Style as a macro, Sprite& parameter, __forceinline: identical code; quads via a G3_Quad(float*, float) helper: 3297 bytes, worse.
2026-12-05 (rung 10, last mile): MATCH 3300/3300. Lever: plain std::string code (labels[i].text = ..., name += ...) replaces the G3_String hand twins, style stores go through this->sprite->field with the colour quads via a float* helper (line sprites in order 9c,98,60,18,1c,40,24), and the inline budget is set by which quads/Setup calls use inline helpers (grid scratch/e33.py: 8 open-coded quads + 1 wrapped Setup + SetX is exact).
Builds the front-end once: background image, line sprites, cursor, the seven main-menu labels, the embedded
screens' Setup, and a random background video data/video/menu<1..11>.bik.

## 0x432aa0 `void __fastcall G5_beginFrame(GameView* self)`

2026-12-04 rung 0: fixed 1 relocation target (fade clock through DAT_0059b2f8, not a hard-coded 0x4e11d8).

## 0x432e10 `int Game::FUN_00432e10()`

2026-11-16 pass (round 19): 11 more variants (UIRect** array + index, plain/all-volatile/partial-volatile receivers, float temps, named receiver pointer); none beat 10 insns (54 bytes), same size 1031.
Tried 2026-10-30 night: while-loop + goto-six, Get() returns UIRect*&, volatile rect reloads (mask search of 64), x*width/y*height fix, permute -r 20; 10 insns left: ecx load/push/EH-state store order around the six rect calls (original loads are plain but not CSE'd).
Tried 2026-10-31 re-pass: 30+ variants (volatile/plain mask on the six rect loads, volatile/plain local receiver pointers, sequential float temps, HudPoint temps, rv/off decl order, one-expression forms) plus permute -r 40; none beat 10 insns (all-volatile 14); original orders ecx load, lea, push, EH store per rect call while VC6 sinks the ecx load past the EH-state store.
Current candidate: 1011 bytes vs 1031, 554 differing bytes. PE disassembly restores the six rectangle reads for the
mouse-warp center and scaled SetCursorPos call, plus the independent escape/transition, confirm and loop-exit paths;
substantial control-flow and stack-layout differences remain. Plain objdump observation; SetCursorPos is mapped at
this callsite in analysis/api_callsites.csv. Timer calls and loop poll state follow REA Evidence
ev_45a6a4b044b0093cd2df5d0b94cb1e8e47df7009a969ffc39945fd2d35a3833b.

## 0x436250 `int GameObj::FUN_00436250(MenuScreen* screen)`

Was: NONMATCHING, 1605/1605 with 4 bytes (prologue wait/choice store order against the back-edge 1/0 reload order).
Tried 2026-10-30 night: G14-style draw block (Color + shared x,y declared first), String::Append with a named grow-size
local and char_traits::copy, ClearKeys before the final stores, local declaration orders, permute -r 20; only the
`mov edi,1 / xor ebx,0` order after the string dtor at the loop back-edge still differs (2 insns, no source cause found).
Tried 2026-10-31: 100+ variants (all 48 orders of wait/choice/first/color/x,y declarations, Refcnt-style dtor, c_str via std::string cast,
volatile stores, separate init statements, permute -r 20): declaring choice first fixes the back-edge `mov edi,1 / xor ebx,ebx` order but then the
prologue stores [esp+10]/[esp+1c] swap; the original has wait,choice order in the prologue and edi,ebx at the back-edge, which no single declaration order gives.
Tried 2026-11-01 re-pass: volatile init of wait/choice/first, volatile wait store-back, volatile first read, extra int local, result via temp, permute -r 40 (best 1 insn, no MATCH); still only the back-edge `mov edi,1 / xor ebx,ebx` order differs (VC6 re-materialises the two constants after the inlined G13_String dtor).
2026-11-18: full decl-order x init-statement-order sweep (36 combos): prologue order follows the INIT STATEMENT order only (declaration order irrelevant); init order wait,choice,first gives the right prologue but always 6 bytes (back-edge xor/mov swapped), any other init order 4/5/8. Also 6 or worse: for(;;)/while(cond) loop (931), wait=0 moved after first block (15) or before the active test (20), bool first (925), first declared late (19), dtor zero stores seq/rev/mid (6/8/8). No form tried reaches both orderings.
Tried 2026-11-14: wait=0 moved to loop end (+first=1/choice=choice), trailing continue, for(;cond;) head, BeginScene if-wrap, string in inner block, first/choice/wait reorder: none beat 1 insn (back-edge swap).
Pass 2026-11-16 (agent, ~45 variants): the true diff is the two top stores [esp+1c]/[esp+10] (wait/choice) swapped; decl order wait,choice,first fixes it but flips the back-edge mov edi,1/xor ebx,ebx. Also no change: pointer/unsigned/bool types for wait/first/choice, init-from-another-local (!wait, first=choice, one=1), x/y/color decl moves, for(;;), extra locals, return !choice. Slots (slotmap) already equal.
Pass 2026-11-16 (inline-helper lever, ~200 compiles): Set0/Set1/Init helpers for wait/choice/first in all declaration x helper-order combos (147) plus in-loop helper stores: only three outcomes, prologue swap (4B), first store hoisted (5B), back-edge swap (6B); never combined, no gain over 1 insn.
2026-11-18: real std::string members (class derived from std::string for the whole line: dtor becomes an out-of-line _Tidy(true) call, 1594 bytes/606 diff; cast view with real append() for the '/' and/or text(0x23) sites + Bal(1) padding N=8..10: exact size, same 4 differing bytes, N<=6 1608, N=14 1529): the string twins are not the cause of the prologue store swap.
2026-12-03: volatile stores of wait/choice/first after the declarations (6 variants): 18-19 bytes or 622 (size 1589); no gain.
2026-12-03 (agent, 12 compiles): chained choice=first=1, first=choice / choice=first inits, all-in-one decl, do/while, first!=0, duplicate wait=0 / ClearKeys-before-wait, 4 more decl orders: all keep the same 4 bytes.
2026-12-04 (rung 5, ~45 compiles + permute 12-wide ~180 rounds, best stayed 1 insn): 24 more init/decl spellings (comma/chained/derived-from-other-local, wait!=choice-1, for-init, register, unsigned, extra TextRenderer*/c_str locals declared early or late) all keep 4 bytes (prologue wait/choice store swap) or 5-8; back-edge reload order and prologue store order both follow the init-statement order, so no spelling decouples them.
2026-12-04 rung 7 (agent, 17 compiles): wait/choice/first as a local struct (ctor, aggregate init, member stores, decl orders) or int[2]/int[4] view: 61-119 bytes (aggregates leave registers, slots no longer match); first=choice / choice=first inits and 7 more decl/ClearKeys placements: 6-35 bytes. Best stays 4.
Modal "question / Yes / No" dialog: Left/Right or the mouse pick the answer, Enter or a click confirms, Esc cancels.
Returns 1 for Yes (class Game in the merged header). original: FUN_00436250
2026-12-04 rung 6 (agent, 50 compiles): placement (end of file, after G14, trivial predecessor), class/string-class layout, forceinline string members, x both init orders: no change. The file has no naked function; twin 0x4368a0 uses an out-of-line string ctor, so its form does not port.
2026-12-04 rung 9 (agent, ~300 compiles): rule pinned down. The back-edge reload order follows whichever constant (1 or 0) first appears in the entry block's SURVIVING code: a real 1-use before `wait = 0` (`DAT_0057ba20 = 1;` or `Color color(1);` first) gives the original's `mov edi,1 / xor ebx,ebx` with wait,choice,first stores; the same use after wait, after ClearKeys, anywhere in the loop or after it does not. Uses the optimiser removes do not count: dead/overwritten stores, unused or const-propagated locals (`int one = 1`, `bool loop = true; while (loop)`), forceinline value params, inline 1-1 folds, temporaries (`Color(1);`), __assume. Also no change: 120 init x Color x ClearKeys orders, wait as RenderDevice*/void*/DWORD/long in all 6 orders, ref/ptr aliases for the inits, draw block as a forceinline helper, return/loop spellings, VC6 RTM. 1.00 is identical (numbers only). The original must have a surviving 1 before wait=0 that emits no instruction; not found.
2026-12-04 rung 10 (agent, ~330 compiles): still 4 bytes (choice-first; wait-first gives the right prologue and a swapped back-edge, 6). Fixed a masked bug: the exit stores are ba20 then ba24 in the original (relocation targets, which match.py does not compare); warp points now use the twin's (x, y) shape through wx/wy locals, same bytes. Rule refined: the 0/1 register temps are created in order of first occurrence in the entry block's final IL (dword/byte store, call arg, ==1/>=1 compare, &1, EH state store count; +1/-1/<<1/!x and anything after `wait = 0` or in the loop do not) and everything instruction-less is removed before that walk: dead/overwritten/partial-overlap stores, constant conditions, identical-arm branches, empty inline ctors/calls taking 1, late-folding zero expressions, struct/union/array/static forms, dead loop counters. Placement after 0x4360c0, original function order and loop spelling (un-rotated family only) change nothing; no third witness of this reload pair in the binary. Open: a source form that creates the 1 before `wait = 0` without an instruction.
2026-12-04 rung 10 (agent, ~125 compiles): tree-shape lead does not transfer: for the 0/1 temps the order follows EVALUATION order, not tree shape (`wait = (choice = 1, 0)`, Pick(choice = 1, 0) -> choice store first, 4; `choice = (wait = 0, 1)`, Locals(choice = 1, wait = 0) (args run right to left) -> wait first, back-edge swapped, 6). Prologue stores always follow IL order (all 6 orders checked). Also removed before the walk (6 bytes): inline Zero()/Dec(1)/Not(1)/Ret() returns, At(&wait, 1) / Fill / memset-loop helpers, x&0 / x-x / (x|1)&0 inits, overwritten one-member struct and Color(1) member stores, a running flag cleared at the breaks (threaded away), for/if/switch-wrapped inits; real 1-stores anywhere in the loop or after it never flip the back-edge, and an entry-block EH state store (Color declared first) counts as a 0. Body probe: the twin's Enter branch (no ba20/ba24 clears) plus its string swaps the 0/1 registers to the twin's (ebx=1, edi=0), and the twin keeps wait-first + 0-first back-edge, so the target's extra first-occurrence 1 is something the twin lacks; G14_Str-style ctor (`str() = s`) gives the same 1605/4-6 bytes.
2026-12-05 rung 10 (agent, 0 new compiles): still 4 bytes; analysis only, budget went to 0x430f60. Untested lead: twin 0x4368a0 keeps the string ctor's assign out of line where this one inlines it, so the inline-budget lever that closed 0x430f60 (which helpers are inline vs open-coded) may apply here too.
2026-12-05 rung 10 (agent, ~95 compiles): exact. Real std::string (ctor, += twice, c_str) replaces the G13_String hand twin (class deleted), the five text colours go through the house inline TextRenderer::SetColorObj, and the last two colour assignments are Color temporaries; with that inline mix VC6 expands the string members as the original does AND reloads 1 before 0 at the back-edge with the natural wait, choice, first order. So the "surviving 1 before wait = 0" was never in the entry block: the reload order also depends on which inline expansions the body contains (the hand twin bypassed that). Found by a 6x6 grid (SetColorObj at the last k sites x Color temporaries at the last j assignments): k >= 4, j = 2 is the only 1605-byte cell. Real std::string plus 9-14 discarded size() calls gives the old twin's bytes exactly, so padding alone does not do it.

## 0x437220 `int Game::FUN_00437220(int a)`

2026-11-20: twin of 0x437770 (tools/twins.py); the originals differ only in the title id and the EH table,
so this is the same body on the same class. Earlier attempts (on Game, through a view alias) kept below.
2026-11-17 (16 tail shapes): the original duplicates the inline string release per branch (closed: mov eax,esi; jmp epi / else: or eax,-1) but shares ONE epilogue; every form gives either one shared cleanup (1309-1311 bytes) or fully cloned epilogues (1384). Also sel/this registers swapped (orig sel=esi, this=ebx).
Tried 2026-11-16 (r21, sibling 0x4309d0 pattern): early `if (closed) return v->confirmSel/sel; return -1;` plus the inline SetColorObj(Color(DAT_00508c04)) final store (as matched 0x437770) cuts it to 25 insns but still 1384 bytes: both returns get a full epilogue and `or eax,-1` is scheduled between pops (original shares one epilogue, `or` before it); also no v alias, no sel local, color/x order, !closed, ?: (1309 bytes, 23), if/else, goto, `r` var: no gain over 23 insns/1311.
Tried 2026-10-31 re-pass: 18 more tail shapes (ternary, switch, do/break, goto, nested-block returns, bit-mask select, volatile-free sel reuse); all 23 (single cleanup, 1309-1326 bytes) or 29-43 (duplicated epilogue); original shares one epilogue yet duplicates the string cleanup per return, still unreproduced.
Tried 2026-10-30 night: 14 return-shape variants (goto/result var/ternary/braced string scope); `int r = -1; if (closed) r = sel; return r;` gives 34->23 (single cleanup, 1311 vs 1346 bytes); original duplicates the string cleanup per return yet shares one epilogue, which no source shape reproduced. Retried with the twin's shape (early `if (closed) return sel/v->confirmSel; return -1;`, `!closed` form, ternary, no sel local, color/x order, decl order): 30-43 insns and 1384 bytes (cleanup and epilogue both duplicated), worse than 23.
original: FUN_00437220 (fastcall; confirmation dialog, -1 while open, else the chosen answer)

## 0x437770 `int Game::FUN_00437770(int unused)`

Matched 2026-11-11: the colour store goes through the inline SetColorObj(Color(...)) setter (see NOTES).
Second modal confirmation (two answers "first/second" drawn as `a/b` under a title; text 0x19d, 0x22, 0x23): the
arrow keys 0x57ba4d/0x57ba4f move the selection and warp the mouse, the rectangles at +0x139470/+0x139474 select by
hover, 0x57ba35/left click or 0x57ba43 confirm. Returns the answer, or -1 while the dialog stays open.

## 0x433220 `int GameG7::StartRace()`

2456 vs 2435 bytes; control flow, calls, EH states and stack arrays match. Register allocation differs (the
original keeps &trackSelect in ebp/[esp+0x38] across the rally loop and this in ebp in the stage loop; frame 8 bytes larger).
Tried 2026-10-30 night: 20 variants (local declaration/order incl. per-rally locals and limit/rallies, tracks alias/reference/none/early, this-volatile/const alias, MenuGame* alias, for-loop, stage=rally init); none beat 380 insns (limit-first gave 377 by breaking the loop shape); VC6 keeps this=edi/state=esi/1=ebx where the original has esi/ebp/edi plus two more frame dwords.
Tried 2026-11-01 re-pass: 22 more variants (decl order of state/stage/rally/resumed/limit, volatile/self limit, for/while forms, per-rally locals hoisted/reordered, carClass order, batch ternary, rallies/DAT_00501468 order); all 377-386 insns, nothing closer (ternary batch 379, limit inlined into while-body 377 but shape differs); main-loop regalloc (this=esi/state=ebp/1=edi, +8 frame) still unexplained.
Round 16 (2026-11-15): ~45 more variants, nothing kept (381 insns / 2432 bytes unchanged). Decl scope/order of i, stages, rallies, tracks, state and limit change nothing (VC6 shares slots by liveness); case-order permutations 375 insns but +9 bytes and a new epilogue hunk; tracks assigned twice / conditionally kept in a register but added dead code (397). Root is the main-loop permutation: original state=ebp, loop vars i/cars/P=esi/edi/ebx; ours state=esi.
Rung 10 (2026-12-06, Sonnet): restored the 3 dropped 1.00 debug logs ('SetChampionshipUpdate' before race.unk248 = 1, 'set sound track' / 'ok' around the result == -2 exit; bytes and EH map unchanged, 2432 / 1823). Register map of the diff: original this=esi, 1=edi, state=ebp, case-3 i/cars/P=esi/edi/ebx (priority i > cars > P > state); ours state=esi, i=edi, P=ebx, cars=ebp (state outranks them). Not sensitive to state reference count (state = 1 in case 2), a later use of state, limit used after the loop, do-while vs while. 1.00 also keeps state=ebp with this spilled, so it is not a 1.01 edit.
Rung 2 (2026-12-06, Sonnet, ~50 compiles): nothing kept. Instruction streams match once registers are masked except that the original stores &trackSelect in a frame slot (lea ebp,[this+N]; mov [esp+N],ebp before LoadRallyData) and reloads it, while ours rematerializes this+N; tracks live from the top / direct trackSelect. / ref / forceinline GetStageCount+LoadRallyData helpers / loop-scoped alias all compile the same or +12 bytes. Also neutral: register keyword, hoisting i/cars/p/j/batch/a/b/result/session, unsigned/long state, for(;;), do-while, limit first. state as short gives 1676 differing but 2448 bytes; signed char 2420 bytes.
Rung 3 (2026-12-08, Sonnet, ~12 compiles): nothing kept. Frame gap (original 0x8bc, ours 0x8b4) is the batch-loop counter j: the original keeps j in a slot ([esp+0x40], load/inc/store with batch at [esp+0x20]) and `this` in ebp for the whole stage loop, ours gives ebp to j and reloads this from its slot. Neutral: j hoisted to function scope, unsigned j, ++j, while-form j, decl/init reorder of state/resumed/stage/rally, `(next = state) < limit`.
Size gap (2026-12-08, Opus, ~110 compiles): 1823 -> 1563 differing, insdiff --norm 654 -> 78 lines, frame and register map now the original's. Structural, not regalloc: case 0 sets state, then limit by `r != 0` (VC6 no longer threads the limit=5 jumps); case 3 reads the selection through inline SelectedClass/SelectedValue accessors (one more use of the &screen59e4 temp: this=esi, 1=edi, state=ebp, cars=edi as in the original); savedStages/savedFirst stored after the player loops, `first = 1` before GetStageCount, `savedFirst = 1` before `stages += 1 - first`; SetIcon/SetCarClass/SetCarValue inline setters serialise the new-player stores. Left: case 4 computes the stage into esi in the original (eax here, so case 1's tail merges, -4 bytes, everything after shifts); a single-use `int s = trackSelect.curStage; stage = s + 1;` gives it and 40 bytes (eax/ecx/edx scratch choices in the stage loop) but is steering, not merged. Aliasing probe: taking carClass/carValue's address serialises the same stores. No effect: this-use probes, j=i reuse, tracks forms, rally/stage accessors, named local/chained m_localPlayer, SetStage helper. (Merge review 2026-12-08: the one-use SetIcon/SetCarClass/SetCarValue setters are steering in a non-exact function and were NOT merged (80 -> 88 insdiff lines without them; restore, tagged fakematch, only if exact); the SelectedClass/SelectedValue screen accessors are kept as the screen's natural interface: without them 689 lines.)
Exact (2026-12-08, Opus, ~30 compiles): insdiff --norm 88 -> 0 lines. Natural: `Car* car = race.m_localPlayer->car;` before service.Run (the car temp takes eax as in the original), the SaveRelay(first + 1) check nested under `DAT_00501472 && !(first & 1)` with a named `Player* lead = race.m_localPlayers[0]` (arg load before `mov ecx,slots`, eax). Steering kept, tagged fakematch: case 4's single-use `int picked = trackSelect.curStage` (esi; no natural form found: stage = curStage then ++, ternary, TrackSelectMenu* alias, inverted Open test), and the G7_Player SetIcon/SetCarClass/SetCarValue setters (16 bytes without). A local SlotStore* for the second SaveRelay gave 16 bytes; char-typed real SlotStore::SaveRelay breaks the first+1 induction slot.

## Game::RunArcade 0x433bc0 (exact since 2026-12-23, iteration 321)

Moved unchanged from the comment above the function.

```
// 2026-11-17: EH lead was a misread (the trailing 'state 1' stores are lastA/lastB bytes). Roles: orig this=edi, zero=ebx, 1=ebp; ours this=ebp, zero=edi, 1=ebx. Forceinline free-function body cannot inline (EH object); zero-store probes do not flip roles.
// Championship / career continuation: front-end state machine (network screen, 0x11a4 screen, name entry, career data,
// track select), then the player setup and the per-rally service-area + race loop. Same flow and instruction stream
// (register-blind diff ratio 0.963, 1836 vs 1826+table bytes); VC6 gives `this` ebp/zero edi/rally ebx where the
// original has edi/ebx/ebp (and different frame-slot order), so most bytes differ. Tried: init/declaration order,
// `this` alias, zero as a variable, volatile locals, fastcall free function: none flips the allocation.
// Tried 2026-10-30 night: ~30 variants (declaration order permutations, init order/chained inits, do-while vs for(;;), ternary vs if, lastA/lastB decl swap, volatile info, reordered career stores): declaration order has no effect at all; original keeps carClass at [esp+0x20] and info at [esp+0x24] (ours swapped), lastA above lastB, 12 bytes longer; still 191 insns differ.
// Tried 2026-11-01 re-pass: 17 more variants (volatile self/this alias, local g for this, init order/chains, zero-store tweaks, decl moves of mode/limit/arcade, load order); none beats 191 insns; diff is the edi/ebx/ebp priority swap (orig this=edi zero=ebx one=ebp; ours zero=edi one=ebx this=ebp), not within permuter range.
// Tried 2026-11-15 (round 18, ~45 compiles): inline vs local menu/career alias, d/e temp folding, rally-1 local, lastA/lastB store forms and orders, `1 == n`/`n-1 == 0`/one-variable compares, init/zero-store order, dropping constant stores to probe weights (this/zero/one allocation never flips; this stays lowest). Best stays 186 insns; no kept change.
// Tried 2026-12-06 (rung 10, ~85 compiles, Sonnet): 1.00 witness has this=edi/one=ebx/rally=ebp (no DAT_00508f60 store; 1.01 added it, which only moves `xor ebx,ebx` first). Truncation probes: roles match the original (this=edi, zero=ebx, one=ebp) while `this` is dead in the AI-player loop (return before `trackSelect.LoadRallyData()`), and flip to this=ebp once `this` is live through it. `this` loses the allocation to the CSE'd `&service` temp (volatile `menu` flips it: 186 -> 159 insns) and the k+1 temp; ONE extra live `this` use at loop depth (`DAT_00508f60 = (int)this;` in the AI loop, inner t loop or while(n>0)) gives this=edi, 807 -> ~740 bytes, 186 -> 130 insns, size 1848 (not a legit statement; dead uses do not count). No natural statement found: r2->r merge, menu as reference/inner-scope/direct service., k loop as do-while/slot var/idx local, statement reorders in the AI loop, m ternary, `return -1` for goto done, local via mode.m_localPlayer: all neutral or worse.
// 2026-12-08 (Opus, ~45 compiles + one reorder.py run): insdiff --norm 374 -> 395 lines (807 -> 1329 differing, size 1840 -> 1848 = original) because of a BEHAVIOUR FIX: the original jumps from the victory test straight to the `mode` destructor (0x4342b2) and calls FUN_00432b30 only after the victory video or on quit (tail-merged at 0x4342a7); the old `quit:` label ran it on every exit (the minimal label-in-if fix alone is 497 lines). Now the quit sites call FUN_00432b30 then `goto done`, as StartRace does. StartRace lessons applied: lastA/lastB as two separate ifs (`mode == 0` sets unk248 and lastB on the last rally, then `mode <= 1` sets lastA; VC6 threads the jumps like the original's block order; the else-if chain is +3 lines, +4 bytes); CareerData gets SelectedClass/SelectedValue (unk22c replaces GameG8::unk5c10), `menu`/`info`/`fa`/`c` aliases dropped for direct `service.`/`trackSelect.rally[rally - 1].firstArcade/numArcade` (neutral or -4 lines). Register map is still this=ebp/zero=edi/limit=ebx (original this=edi/zero=ebx/rally=ebp, limit in memory); the `goto done` tail form decides which webs win: `goto done` after the victory block gives zero=ebx and limit in memory but this/rally swapped (426 lines). No effect or worse: do-while state loop (+4 bytes), named AI index/opponent pointer (removes the original's recompute after the call), TrackSelectMenu* tracks alias (467), reorder.py (s/n stores, 1 byte).
// 2026-12-09 (Sonnet, ~95 compiles): insdiff --norm 393 -> 180 lines (size 1848 -> 1852, 1329 -> 1350 differing bytes) with a member GameG8::RunService (Init/Setup/Run/Release, implicitly inlined): the extra `this` use at rally-loop depth flips this=ebp -> edi and zero=ebx like the original (a dead `DAT_00508f60 = (int)this;` there does the same). Left: the original keeps `limit` in [esp+0x28] and rally in ebp across the state loop; ours puts limit in ebp (rally in memory), +4 bytes. A volatile limit gives 314 -> (with RunService) 158 but is illegitimate; a dead `DAT_00508f60 = rally;` in the state loop gives 107 total. No effect: loop forms (while/do-while/for-step), declaration orders, local scopes of r/r2/k/t, r2->r merge, case-0 limit forms, chained/aliased initial stores, a separate state-loop rally variable (456), CountRallies helper (185).
// Merge review 2026-12-09: the RunService member was NOT merged (one-use helper = steering for a partial gain; GameG7::StartRace runs a different service sequence, so it cannot be a shared helper). Lead kept: one more use of `this` at rally-loop depth gives the original's this=edi / zero=ebx map, so the original probably reads a member there that we don't.
// 2026-12-09 (rung 3, Sonnet, ~80 compiles, no kept change; insdiff --norm 247 -> 247): rally is a register-resident web in the original from its init (`mov ebp,1` feeds the three stores of 1, `mov [esp+0x10],ebp` after the state loop is only the spill, `sub edx,ebp` in the count code still reads ebp), limit stays in memory. With a dead `this` use (`DAT_00508f60 = (int)this;` at while(n>0)) roles flip to this=edi/zero=ebx and insdiff drops 247 -> 99, left is limit=ebp vs rally in memory; a dead `DAT_005014b0[0] = rally;` at the state-loop bottom gives 76 (size +24). Removing the `limit = 4` init (unsafe: state 99 test reads it) drops limit out of the register (size 1836, 205), so limit's ref count decides it; rally gets no natural extra read. No effect: chained init in all 6 orders, case-1 statement orders (7), case-4 `rally = curRally; rally++`, limit as bool `wide` (4 + wide: size -4), while-test-top, if/else limit, ternary limit, unsigned limit, `&limit` taken (119), global re-read as limit (153-270), declaration order of limit/rally.
// 2026-12-13 (iteration 136, rung 3b, ~45 compiles): insdiff --norm 470 -> 426 lines (size 1848 -> 1840, 1329 -> 1355 differing bytes) by writing `state = 4;` after `carClass = career.SelectedClass();` in case 3 (zero=ebx now like the original; this=ebp, limit=edi, loop-top xor/jmp pair missing). No effect: limit merged with count, AI-loop temps/references/store order (size -12), inline m_localPlayer (-8 bytes, 463), state-store order in cases 0/1/2/4, end-of-loop/s++ n-- orders; dead `this` use at while(n>0) plus dead `rally` ref in the state loop still gives 259 on this base (160 on the old base), so the allocation (this>zero>rally>limit in the original) is still unreachable naturally.
// 2026-12-14 (iteration 147, rung 3b, ~8 compiles): state loop as `while (state < limit)` (test at top, no trailing if/break) gives insdiff --norm 426 -> 421 lines, size 1840 -> 1844, 1355 -> 1297 differing bytes (natural). No effect: `limit = r ? 5 : 4`, case 0 `continue` -> `break`. Worse (460): `goto done` from case 0 (drops the state-99 test), `state != 99` in the loop test, a `cur` copy of state for the switch. Register map still this=ebp/zero=edi/limit in edi vs the original's this=edi/zero=ebx/rally=ebp.
// 2026-12-15 (iteration 245, ~35 compiles): state loop back to `for (;;) { switch (state) {...} if (state >= limit) break; }`, on control-flow evidence: the original's case 0 success path jumps straight to the switch dispatch (`jmp 0x433c20`), skipping the loop test; a `continue` in `while (state < limit)` jumps to the test (VC6 does not thread 1 < limit), only a loop whose top is the switch gives the original's edge. Undoes iteration 147's metric gain (1844 -> 1840 bytes, 1297 -> 1355 differing, insdiff --norm 421 -> 426 lines); the register map is unchanged. Lead (probe, not kept): with all three case-3 screen accesses through a local `GameScreen59E4* cars = &screen59e4;` the loop gets the original's whole skeleton (entry `jmp` over a back-edge `xor zero,zero`, `push 0; push 0` immediates in case 3, case 1's stage store no longer tail-merged) and the exact size 1848, but SelectedValue is then read as [cars+0x22c] where the original reads [this+0x5c10]; with only Run/SelectedClass through it VC6 folds it back (identical bytes). So in the original the &screen59e4 temp outranks the pooled zero in case 3 because esi (state) is not free there; no source form found that keeps state live across that call. No effect: names of limit/rally (maxState, stateLimit, lastState, curRally, rallyNo: identical bytes, no name tie), limit in a block scope around the loop, `state++` in case 3 (VC6 knows state == 3 in the case and folds it), index forms `s + e - d` / `e + s - d` / `e + (s - d)` / `s - (d - e)` (canonicalised; the original's (s - d) + e order is a register effect), Run(game) with defaulted player/net (header prototype in a scratch copy, identical). Probes: dead `this` use at while(n>0) on this base gives this=edi but zero=ebp, limit=ebx (insdiff changed lines 208 -> 161); plus a dead rally use at the loop bottom rally=ebx, limit=ebp (121).
// 2026-12-17 (iteration 255, ~30 compiles, 1848 / 1091 differing, 165 insns, no byte change): kept the case-4 `rally = trackSelect.curRally + 1` (the one-use cr temp gone, identical). Case-3 lead (measured, not kept): `carClass = screen59e4.SelectedCar();` (StageScreen's inline accessor, as StartRace uses it) reproduces the original's case-3 code shape exactly: `lea reg,[this+0x59e4]` shared by the Start call's ecx and the carSel / list reads ([reg+0x124], [reg+edx*8+0x12c]) while pairIndex is read through this ([this+0x5c10]), and the zero pool goes to ebx as in the original; but limit takes edi, this ebp, rally stays in memory (1840 B, 1355 differing, 204 insns, --norm 208 vs 159). On that form: renaming limit (4 names), limit declared first, SelectedPair() for unk1c: identical (no name / declaration tie: limit outweighs rally for a reason in the counts). A local `StageScreen* cars` for all three accesses gives 1848 B but reads pairIndex through cars and puts this in ebp (1328, 224 insns). No effect on the current form: `limit <= state` / `!(state < limit)` loop tests, `4 + (r != 0)`, limit stored before DAT_00501464, `for (limit = 4;;)`, `while (1)`, rally / stage init order, case-1 store order (1844 B), unk1c before state in case 3. Left: the original's ranks in the state loop are zero (ebx) > state (esi) > this (edi) > rally (ebp) > limit (memory); every form here ranks limit above rally.
// 2026-12-18 (iteration 269, ~40 compiles, 1848 / 1091 unchanged, raw insdiff 329 -/+ lines; previous body: commit 403cd46): kept, identical bytes:
// the screen result `r` is block-scoped per case (the exact sibling StartRace 0x433220 spells `case 0: { int r = screen2dd4.Run(this); ...`), and
// its other three meanings get their own names (`stages` = an unlocked rally's arcade stage count, `reached` = stages reached in the resumed rally,
// `status` = the service area's result); the rally loop is `for (; count > 0; count--, rally++)` with its locals (s, n, s0, n0, m, t, lastA,
// lastB, d, e, r2) declared in the loop as in StartRace; `arcade` is `resumed` (StartRace's name: set when screen24fc loads a save, it skips the
// player setup and unlocks the reached stages once) and `unk1c` is `carValue` (the car screen's pairIndex, StartRace's carValue). Not kept:
// case 2 without r (`state = (playerName.Open(this, 0) == -1) ? 1 : 3;` or if/else): 1832 B / 1316; SelectedCar() / SelectedPair() in case 3
// on this base 1840 / 1355 (as iteration 255); `RaceSession* rs = &session` (StartRace's form) for the session calls: identical; stage / rally /
// carValue initialised from rally (`rally = 1; stage = rally; carValue = rally;`, `stage = rally = carValue = 1`, `carValue = stage = rally = 1`):
// copy-propagated, 1093 (one store moves). Probes (not kept): `(void)&limit` is dropped (identical); a dead `DAT_00508f60 = rally;` at the
// loop bottom gives rally ebx, limit ebp and no zero register (1328, 319 lines); `volatile int limit` gives the original's zero = ebx, the
// original's slots for limit [0x28] and resumed [0x2c] and the IV slots of the rally loop follow (raw insdiff 329 -> 259, 1840 B / 1324),
// but ebp becomes a pooled constant 1 (the 1.00 build's one = ebx role) instead of rally. So the whole frame difference is downstream of
// limit holding a register: the original ranks rally above both limit and the constant 1 in the state loop. Copy-propagated references
// do not count, so the missing rally weight must be a reference that survives into the code.
// 2026-12-18 (iteration 270, ~8 compiles, 1848 / 1091 unchanged): read the original's state loop and count block for a rally use ours lacks.
// There is none in the final code: rally is ebp from `mov ebp,1` (whose value also feeds the stage / carValue init stores and rally's own home
// store [esp+0x10]), defined in case 1 (`mov ebp,[esp+0x78]`) and case 4 (`lea ebp,[eax+1]`), spilled at the loop exit and read once by the
// count block (`sub edx,ebp`); every other state-loop instruction matches ours. The rest of the function (player setup, rally loop) is the same
// code with ebp / ebx and the rally-loop IV slots renamed, so the whole difference is the state-loop allocation. Probes: without the 1.01
// `DAT_00508f60 = 0;` store the allocation is unchanged (zero ebp, limit ebx; 1840 / 1332), so the 1.01 store is not what ranks limit over rally.
// No effect: case 1 stage stored before rally (loads unk2c first as the original: 1093, registers unchanged); `count -= rally - 1;` and
// `count = count - rally + 1;` (identical). Worse: `return -1;` for the state-99 exit (1828 / 1348).
```

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

include/race.h, GameView (in `#if 0`):

```
    // 2026-12-15 (iteration 199): fakematch: this member set is exact for LoadConfig 0x411600, whose register tie follows the symbol count
    // before it modulo 64 (analysis/NOTES.md, iteration 199): a header edit before it has about a 1 in 4 chance to keep it.
    // 2026-12-15 (iteration 200): fakematch: rallytrophy.h lost the opaque Game (one Game definition, include/unk_4303e0.h), 15 symbols
    // before LoadConfig 0x411600, SnowFall 0x474c50 and SaveGame::LoadSlot 0x44d6a0 (all three flipped). The two member blocks added here
    // (menuItems..sureBox 0x1390d4, read by GetMenuItems; fadeState..defaultMusicVolume 0x13920c, used by SwitchMusic) are 15 real Game
    // members chosen for their count: net residue 0 of the iteration-199 table, all three exact.
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
                RaceSession* s = &session;
                s->EmptyStub();
                int result = s->Run(&race, 0, a, b);
                s->Shutdown();
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
static inline void G4_Quad(float* v, float f)
{
    v[0] = f;
    v[1] = f;
    v[2] = f;
    v[3] = f;
}   // 14 uses, now Sprite::SetColor
```

## Game::RunArcade 0x433bc0 (2026-12-28)

The one-user helper `ArcadeTyres(rally, leg)` is gone: a plain local `int tyres = g_arcadeTyreDynamics[rally - 1].leg[leg];`
in front of the `SetTyreDynamics` call gives the same code. Only the table read written as the argument itself differs (12 bytes).

## Game::StartRace 0x433220, Game::RunArcade 0x433bc0 (2026-12-28)

The file-local accessors `SelectedRally` / `SelectedStage` are gone. The menu's choice is copied into a local first
(`int chosenRally = trackSelect.curRally; rally = chosenRally + 1;`, the same for the stage), which gives the same value of its
own. The member used directly in `rally = trackSelect.curRally + 1` (or `++` afterwards) makes StartRace 2452 bytes long for
2435 and differs in 1096 bytes of RunArcade.

## Game::DrawBarStep 0x437cc0, Game::BuildFrontEnd 0x430f60 (2026-12-28, tags kept)

- DrawBarStep: `float width = size;` with `width + x` is exact too: what matters is that the sum loads a local copy of `size`.
  Every form that reads both parameters directly differs.
- BuildFrontEnd: with `Sprite::SetColor` for all 14 quads the function is 3122 bytes for 3300; for only the first four it is
  3302. No plain mix found.

The locals `chosenRally`, `chosenStage` and `tyres` are used once and are there for the bytes, so they keep a tag each.

## Game::StartRace 0x433220, Game::RunArcade 0x433bc0: chosen rally and stage (2026-12-28, second pass)

Two tags retired. The locals `chosenRally` and `chosenStage` are replaced by the accessors `TrackSelectMenu::SelectedRally()` and
`SelectedStage()` (names ours), the counterpart of `CarSelectMenu::SelectedCar()` that both functions already use. A member read through
an inline accessor is a register web of its own; the member read directly is not. `tyres` in RunArcade keeps its tag: about 20 forms
tried, the table read written as the argument differs only in the register turn.

## Game::BuildFrontEnd 0x430f60 (2026-12-28, second pass, one tag left)

Replaced: `G3_Quad`, the macro `G3_QUADM`, `G3_Setup`, `SetX` on the labels, and both direct `g_race.networkGame` tests. Present form: one
__forceinline quad helper for all 14 quads (tagged), plain `Setup` call, `labels[i].x = ...`, `IsNetworkGame()`, and `DEBUG_LOG("load ok")`,
which 1.00 has at this place. Without the log statement the form is not exact. With `Sprite::SetColor` (49 nodes, charged) the caller
would need 2574 to 2607 nodes and has 2237. A __forceinline `Sprite::SetColor` breaks Game::CreateUiResources 0x431f40,
Car::LoadTextures 0x463940 and ModelFile::ReadMaterial 0x4b0180, none of which has a dropped 1.00 log call.

## Game::RunConfirmDialog 0x436250 (2026-12-28, tag kept)

With `color = TextColors::item.value;` for the last colour only one `xor ebx, ebx` stands elsewhere; the string calls are the same. The
same two lines differ with whole Color objects assigned (all five or the last), with `x += ...`, and with one log statement more.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4309d0: "unload caches", "caches unloaded", "exit mainmenu loop"
- 0x433bc0: "countries left: %i"
- 0x434300: "bugijahti: get modes", "track selected by host: %i", "stage selected by host: %i", "ArcadeMode", "RallyMode", "bugijahti: champ loop", "numStages: %i", "disconnect", "disconnect ok", "Connection failed"
- 0x437220: "return selected", "return unselected"

RunNetworkGame 0x434300: 1.00 logs "ArcadeMode" / "RallyMode" in an if / else on arcadeMode that sets lapCount 3 / 1; this replaces `n->m_rallyInfo[2] ? 3 : 1`.
"get modes" stands in front of the reads from the session; 1.00 has other statements around it, so this place is within one statement only.
ConfirmDialog 0x437220: both logs with the old text: 1348 bytes instead of 1346, 462 differ; `color = TextColors::item` instead of `color.value = ...value` for the slash
makes it exact (the same change at the second `selected` instead does too). All three colour lines plain: 1346 bytes, 9 differ, one register pair (text pointer
and choice); nine orders and locals tried, no gain. FrameConfirmDialog 0x437770 has no partner in 1.00, so nothing is known about logs in it.
RunArcade 0x433bc0 with its log: without the local `tyres` still 12 bytes differ, the tag stays.

## 2026-12-28 (iteration 369): Vec2's free copy (analysis/history/headers.md)

- LoadMainMenuLayout: the local `const char* name` for the file name is gone (tag gone).
- ConfirmDialog 0x437220 and FrameConfirmDialog 0x437770: the struct GameWarpPoint (parameters y, x) is gone: `Vec2(wx, wy)` from two locals; whole Color
  objects assigned instead of `.value`. `x += ...` in the three dialogs.
- RunConfirmDialog 0x436250 (tag kept): with `color = TextColors::x` in all five places one `xor ebx, ebx` stands elsewhere. A Color temporary in any one of the
  last four makes it exact, in two of them not: one symbol short. Tried for that symbol, all 2 lines or more: a Vec2 local for the mouse position, no local p,
  `std::string line = ..`, a local for a text or the result, other orders of the first locals, `while (PumpMessages(wait))`, choice tests written otherwise.
- RunArcade 0x433bc0 `tyres` (tag kept): nine forms with and without first, leg and tyres: 12 to 313 lines.
- BuildFrontEnd (tag kept): Sprite::SetColor for all 14 needs a caller of 2574 to 2607 nodes, it has 2237; a plain inline
  `FillColor(float* c, float v) { c[3] = c[2] = c[1] = c[0] = v; }` (37 nodes, exact in CreateUiResources) needs 2231 to 2264 and has 2153.

## Notes moved from the source (2027-01-01)

Game::Play (inline, include/game.h)

Plays menu sound index: 0 soundMove, 1 soundSelect, 2 soundBack, 3 soundLimit (consecutive members, 0x70 apart).
Not an array: Game::Game's unwind map (ehmap.py 0x4303e0) gives the four sounds their own states
16..19 (SoundSource::~SoundSource at 0x139224/0x139294/0x139304/0x139374), while the real member arrays labels[7] and sfx[32] are
one state each through the eh vector destructor iterator, so `SoundSource sounds[4]` would change the constructor. The callers'
bytes do show indexed address arithmetic: Play(0) sites are `mov eax,game; lea ecx,[eax+0x139224]`, Play(1..3) sites
`mov ecx,game; add ecx,0x139294` (GameModeMenu::Frame 0x4267a0); direct `soundMove.Play()` calls give `add` at the 0 sites and a
switch over the four members gives `lea` at the 1..3 sites (both DIFF), so the original helper indexed from the first member.

Game::Run 0x4309d0

The game from start to exit: reads game.ini, builds the front end, then runs the choice of the main menu again and again.
The three Clear() calls are written out in each of cases 0, 1 and 4, and the exits are gotos.

Game::CreateTextRenderers 0x430cf0

The original's unwind table has maxState 11 (states 0-4 are the five `new` expressions, 5-10 have no cleanup and no state store in the code) against 5
here, so its EH table is not reproduced (the code is exact). In the whole binary only this function and Config::Validate 0x4079c0 have no-cleanup unwind
entries outside try blocks. VC6 makes such entries from EH constructs in code it removes as dead: in a scratch compile `if (0) { G = new T(1); }` (T with an
out-of-line constructor) or a `new` after a `return` gives one entry, and an `if (0)` block with six `new WrappedGlyphFont(...)` after the `if (!bigText)`
block gives the original's maxState 11 and parents, all bytes exact. It is not in the source: what the six dead statements were is unknown (no extra font
name in the exe, but a literal used only in dead code is not written to the object file). The 1.00 build (0x42ee90) has maxState 5, exactly this source:
the dead states came with 1.01. Value classes with empty constructors and destructors as arguments or temporaries and inline helpers do not make such
states; an empty `try` does (two each) but changes the code, and three dead `try` blocks move the frame slot in all five cleanups. In the linked program
these 48 bytes (0x4e7a98) are what .rdata is short of.

SetFrontEndColor (used by Game::BuildFrontEnd 0x430f60)

fakematch: 2026-12-28: Sprite::SetColor under another name, __forceinline, ours and used by BuildFrontEnd only: its 14 calls must take nothing from the
inline budget. With Sprite::SetColor itself (49 nodes a call) the caller would need 2574 nodes and has 2237; a __forceinline Sprite::SetColor breaks
CreateUiResources, Car::LoadTextures and ModelFile::ReadMaterial.

Game::BuildFrontEnd 0x430f60

Builds the front-end once: background image, line sprites, cursor, the seven main-menu labels, the embedded screens' Setup, and a random background
video data/video/menu<1..11>.bik.
What makes it match: exactly two inline calls without cost (IsNetworkGame) between the label loop and `name`, and the log statement of the 1.00 build at
the end: without its nodes the string calls expand differently.

Game::StartRace 0x433220

Matches with: case 0 sets state, then limit from `r != 0` in its own if/else; the selection read through the screens' accessors; saved
stages/first stored after the player loops; the car local before service.Run and the split SaveRelay test.
Front-end race start: runs the mode / career / name / car / track screens as a state machine, creates the
players and runs every stage of the selected rallies (service area before each pair of stages).

Game::RunArcade 0x433bc0

What makes it match:
- Case 3 sets `state = 4` first and reads the choice through SelectedCar() / SelectedAutomaticGears(), as StartRace does: state is then live while the screen's
  address is held, so the address takes ebx, the zero is reloaded on the back edge and the state loop has the original's shape.
- `this` has to outrank r2 (a tie goes to r2): the accessor SelectedRally() adds one web in a block with `this`.
- The four exits are `return -1;` as in StartRace, not `goto done`: with the gotos every definition of rally was stored to memory at once, now the state
  loop keeps rally in ebp.
- The opponents go through Player's setters; first, leg and tyres are values of their own.
The two-dimensional opponent and tyre tables are for reading only (no byte depends on them).
The arcade mode (entry 1 of the main menu; Game::Run sets g_race.arcadeMode and clears g_race.damageEnabled before it). The player races five computer
cars (data/AI/ai1.ini; names, nationalities and cars by difficulty from g_opponents and g_opponentCarModels) over the arcade stages of each rally
(TrackSelectMenu::rally[].firstArcade, numArcade). A resumed save unlocks the arcade stages and rallies it has reached. StartRace 0x433220 is
entry 0, the rally mode.

Vec2::Vec2 0x490ad0

The shared empty constructor (every class with an empty ctor folds into it): returns this.
Vec2's own inline constructor. The out-of-line empty constructors (ReplayFiles, SaveGame) are the other copy, 0x403c90: the linker does not fold the
two kinds.

Game::RunConfirmDialog 0x436250

Modal "question / Yes / No" dialog: Left/Right or the mouse pick the answer, Enter or a click confirms, Esc
cancels.
Returns 1 for Yes. Real std::string (ctor, += twice, c_str) and the house inline TextRenderer::SetColorObj for
the five
text colours; the last colour assignment is a Color temporary (sets the back-edge 1-before-0 reload order).

Game::RunConfirmDialog 0x436250 (colour copy)

fakematch: the last colour is copied through a Color temporary: with `color = TextColors::item` in all five places one `xor ebx, ebx` stands elsewhere
(6 bytes). The function lacks one symbol there: the temporary in any one of the last four assignments gives it.

Game::ConfirmDialog 0x437220

One frame of a Yes / No dialog drawn into the running scene (question: text 0x21). Returns -1 while it is open, else 0 for Yes, 1 for No.
Twin of 0x437770 (tools/twins.py): same body on the same class; originals differ only in title id and EH table.

Game::DrawBarStep 0x437cc0

---- Group G17 (draft GH, continued) ----
Draws a size x 32 slice (u 0.2-0.3 of the full height) of lineMain at (x, y): one step of a bar.
VC6 emits `fld x; fadd size` for `size + x` in any operand order; computing the right edge as
`right = size; right += x` gives the original `fld size; fadd x`.

## 0x430f60 and 0x436250, 2027-01-01: colors

BuildFrontEnd: Sprite::SetColor instead of SetFrontEndColor gives 3133 bytes instead of 3300. CreateUiResources needs the charged setter for the same text
(table in headers.md).
RunConfirmDialog, last color: `color = TextColors::item` 6 differing bytes, `SetColorObj(TextColors::item)` 1556 bytes, `SetColorObj(Color(...))` 1604,
`SetColor(...)` 1555 instead of 1605.

## Game::DrawBarStep 0x437cc0, 2027-01-01

With `float h = g_screenScale.y * 32.0f;` declared in front of `color`, `size + x` has 11 differing bytes instead of 42, and only the order of the two operands
is left (`fld x; fadd size`; the original has `fld size; fadd x`). Orders of the four position stores, `x + size`, `size + positions[0].x`: 11 to 57 bytes.
The position as one Vec2 parameter by value: 357 bytes instead of 351, and DrawBarSteps 80 instead of 66.

## Game::GetSfx, 2027-01-01

See stage_sounds.md, 0x416260.

## Searches, 2027-01-01 (tools/search.py, none exact)

RunConfirmDialog 0x436250: 17,240 forms, 6 bytes at best. RunArcade 0x433bc0: 4,480, 12 bytes. ShowCountryVideo 0x4526e0: 20,720, 21 bytes.
DrawBarStep 0x437cc0: 2,840 from the form with `h` in front of `color`, 11 bytes.

## Game::BuildFrontEnd 0x430f60, 2027-01-02: tag gone

`lineMain->emissive.Set(1.0f, 1.0f, 1.0f, 1.0f)` and so on (ColorF::Set, which Stage::LoadConfig needs too) replaces our helper SetFrontEndColor. Same bytes; distance to 1.00 unchanged.

## Game::GetTrackSelect, 2027-01-02

An accessor for `Game::trackSelect` (name ours). HighScoreMenu::Setup needs its two inline calls. The eleven other functions that read `trackSelect` through `g_game` or `m_game`
are exact with it as well and use it now; the macro STAGES of race_mode.cpp is gone. Stage::Stage alone differs with it and reads the member.

## Game::CreateUiResources 0x431f40, 2027-01-02

Exact with ColorF::Set after the text lost nodes: SfxRecord::attenuation is a Vec2 copied with CopyVector, the digits of the keys are stored without intermediate names, and the four menu sounds are used
directly (the local `SoundSource* source` is gone). 2235 nodes, window 2080 to 2464. The distance to 1.00 is the extra arguments of Config::Load only.

## Game::DrawBarStep 0x437cc0, 2027-01-02 (tag stays)

Four searches, 6,700 forms (orders, Vec2 sums and locals, a quad helper with values or references). Exact only with the sum in two statements that start from `size`; the
best plain form has 11 differing bytes. RunConfirmDialog 0x436250: 126 forms more, 6 bytes at best.
