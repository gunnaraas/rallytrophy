# Attempt history: src/race_mode.cpp (formerly src/unk_4856e0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x488aa0 `void RaceMode::DrawSetup(int a, ViewPoint* view)`

Per-car setup pass; also fades the ghost car with its distance to the view.
Matched 2026-11-10: one FUN_00468c70 call after the if/else (VC6 duplicates it into both arms itself); writing it in each arm gave the wrong registers. The volatile reads and the volatile store of r are still needed.

## 0x48e4c0 `void RaceMode::FUN_0048e4c0(HudPoint mouse)`

Draws the 32x32 quad (uv inset 0.01) of the sprite at +0x250.
Matched 2026-11-12: SetQuad first, then the point-view position block, colour last (as 0x48eb20).

## 0x48e840 `void RaceMode::FUN_0048e840(float x, float y, float w, float h, Color color, int flag)`

Draws one 1/8-wide glyph cell of the HUD texture (flag selects the right half).
Matched 2026-11-10 by reading the x, y arguments as one Vec2 (struct copy into position[0]); ~100 earlier scalar-store variants did not.

## 0x48eb20 `void RaceMode::FUN_0048eb20(float x, float y, float w, float h, int n)`

Matched 2026-11-12: SetQuad first, then the point-view position block (struct copy of x, y), colour last.
Draws the bar: full strip, then the part scaled by n.

## 0x486be0 `void FormatSessionTime(int time, char* text)`

Was: Built 320 / original 320 bytes: the original computes minutes / 10 right after minutes and keeps it in ebx, ours
does the ones-digit division first (same family as FormatTimeDelta 0x4822b0; tried reorderings, minutes - q * 10).
Also tried: ones/tens declaration order, q hoisted via comma/tens %= 10/char temps/register/array, minutes %= 10 (all
36 or worse; tens-first gives the magic multiply first but then idiv(tens) before idiv(ones)).
2026-12-04 overnight (rung 3): ~22 more variants of the FormatTimeDelta chain order (q/tens/ones, q first then ones moved
below the digits, block-scoped q, minutes - q*10, unsigned q, digit order reversed, dummy uses of q): q, ones, tens stays
at 36 differing; q, tens, ones is 323 bytes / 249; nothing beat 36.
2026-12-04 rung 10: exact. Every q/ones/tens spelling gives the same DAG; the original keeps q = minutes / 10 in a
register ahead of the ones idiv only when q has a second use that dies later (a dead conditional on q; dead plain
assignments are dropped too early). A two-digit clamp placed after its only use reproduces it.

## 0x4884e0 `void __stdcall DrawSplitDelta(int delta)`

2026-12-04 rung 0: fixed 4 relocation targets (operand order of the two scale multiplies)
Draws a split difference ("+MM:SS:hh"), coloured by its sign.

## 0x487e00 `void RaceMode::FUN_00487e00()`

2026-12-04 rung 0: 1 wrong relocation target remains: original loads 16.0f first (fld 16.0; fmul DAT_0056aea8) for x1, VC6 always emits DAT_0056aea8 first; tried 16.0f*g, g*16.0f, x1=16.0f; x1*=g
2026-12-04 rung 0 (merge): fixed with a named `static const float kRecordLeft = 16.0f`: VC6 loads a named constant first, a literal second. Exact, 0 relocation findings.
Draws the result rows: record, this run, last lap, lap times and best lap.

## 0x48bd10 `int RaceMode::NameMenu(int reset)`

Was: NONMATCHING, 2761 vs 2766 bytes, 91% of the instruction stream aligns. Same control flow; the register allocation
differs (original: this in ebx, zero in esi; here ebp/edi, one extra frame slot) and the string
pieces (erase with _Split/_Grow/_Eos called, append(1, c) with _Grow called) are hand-expanded in LapString.
Name menu: two buttons and eight name slots; a slot is chosen with the mouse or the keys, a
filled slot opens a confirmation dialog (game+0x437770) and an empty one is edited with the
Tried 2026-10-31: 360->333 insns with a volatile-stored dead `int z` (frame slot) passed to Draw; z/self-volatile for other stores, loop var hoisted as shared zero, const this copy, volatile local: no better (z folds to 0). Still differs: this lands in ebp and zero in edi (original ebx/esi, zero shared with loop counter).
Tried 2026-11-01: shared zero `int k=0` as Draw arg + reset-loop counter (puts zero in esi like the original, 333->335 insns, this still ebp); m_editing volatile reads, step/switch/click tests against k, inline profiles, declaration swaps: no better. Still differs: this in ebp not ebx (m_editing CSE'd into bl takes ebx) and the later zeros (step, clickSel) share esi where the original has separate edi/ebp.
Pass 2026-11-13: dropped the volatile z slot (Draw gets shared zero k = reset-loop counter), clicked/clickSel declared before mouse, m_editing copied once for the first test: 1628 -> 1494 differing bytes (333 insns differ unchanged, 2768 vs 2766 bytes). Still: this in ebp not ebx (m_editing CSE'd into bl), step zero shares edi with unk24c=0 where the original uses esi.
Pass 2 2026-11-13: real std::string resize()/append(1,c) instead of the hand twins, with five dead `(void)M_TEXT.size();` calls at the end spending the inline budget (exactly 5: 4 or 6 blow the size up) so _Split/_Grow/_Eos stay calls like the original; literal Draw zero, editing copy dropped, unk240/result stores before ClearKeys, low/high branch flipped: 333 -> 125 insns differ, 1494 -> 960 differing bytes, 2762 vs 2766 bytes. Left: block scheduling of the Print/GetWidth argument pushes, one inline _Eos in append(1,c) (original calls it), prologue load order, step zero position.
Pass 3 2026-11-13: six dead size() calls (not five; with the first Print/GetWidth y as a named float, the name ternary inline in Print's arguments and `step = 0` assigned at `keys:` the budget needs 6) make the backspace _Eos a call: 125 -> 20 insns differ, 960 -> 74 differing bytes, 2766 = original size. Left: x/y temp frame slots in the label Print branches (orig shares (DAT_0056aea8 * 500.0f)'s slot), prologue mouse-load order, textInput store order after profiles load, Print name-ternary arg order.
Pass 4 2026-11-13: `edge` removed (the repeated DAT_0056aea8 * 500.0f is now a compiler CSE temp, which puts the label-branch x spill in its slot like the original), name ternary written `!empty ? name : FUN_00405380(0x27)`: 20 -> 19 insns differ, 74 -> 77 bytes. Left: the ternary's push/branch order in the slot-name Print, inline _Eos operand order in resize(0x15), prologue mouse-load order, textInput store order, `cmp eax,esi` for if (unk240).
Pass 5 2026-11-14: ~20 variants (mouse = *(Vec2*)&DAT_0057ba00, clicked/clickSel/mouse order, name ternary forms incl. if/else and named temp, textInput/m_editing store order, `unk240 != zz` zero in esi): none beats 77 bytes / 19 insns; no source change kept.
2026-11-18: LEVER10 forms all failed, source unchanged (77 bytes): return-branch store order / profiles hoist (no change / 733 bytes); mouse declared before clicked/clickSel and ReadMouse helper (+0..3 pad) caches unk240 in eax, 2766-2768 bytes, 87+ bytes; ResizeInline/own _Eos order 2737-2763 bytes; SlotName helper (+0..3 pad) 2757 bytes; empty-first ternary/casts 78 bytes; unk240 test spellings no change. Original has no dead parameter-slot store (no mov [esp+N],0 on the original side).
2026-11-18: no AppendN in this function (it already uses the real resize/append(1,c)/assign on LapString); budget padding N=0..12 exact only at 6-7 (77 bytes); erase(length)/erase(0x15)/both/erase(size()-1) in place of resize: 2795-2831 bytes, 727+ bytes at best N; resize(length, 0) and += ch identical (77). Unchanged.
2026-12-04 (rung 7): the three raw offsets (+0x2dd0 twice, +0x2008) are now members of the file-local NameMenuGame view; 77 bytes unchanged. Also no change: m_slots+i, unk240 != 0, position as HudPoint*; worse: result declared after Draw (84), caret via local pointer (2751 bytes), textInput store before m_editing in the Enter branch (2770 bytes).
2026-12-05 (rung 10): exact, 77 -> 0. Three source-shape fixes, each read off one insdiff hunk: (1) the mouse is a HudPoint copy-constructed from the global (`HudPoint mouse = *(HudPoint*)&DAT_0057ba00;`, as the sibling menus have it) instead of a Vec2 with two member stores: both loads move ahead of the clicked/clickSel stores, the EH state store follows the finished copy, and the backspace _Eos operand order comes right too (77 -> 51); (2) the slot name is an if/else with two Print calls, empty arm first (as FA1 in unk_44b930.cpp), not a ternary argument: VC6 merges the tails and pushes the three constants before the branch, and the dialog test becomes `xor esi,esi; cmp eax,esi` (51 -> 18); (3) in the Enter branch m_editing and textInput are cleared BEFORE the profile list is fetched (18 -> 0). Not better: Vec2/RM_Pt (x, y) constructors, mouse declared before clicked, the mirrored if/else (33), a name/slot local in the Enter branch (1600+).
keyboard into m_text. Returns 1 when the menu is left.

## 0x4866b0 `void RaceMode::SubmitRecords(BYTE finished)`

2026-12-04 rung 0: fixed 1 relocation target (GetSystemTime, not GetLocalTime)
Enters the finished stage in the record tables (the local table and, with /s, the remote one at
game+0x139074) and fills the results block (this run against the record, per stage). `finished` is
set for the local player; with the multiplayer option and !finished, the other human players are
entered instead. A new record saves the ghost replay (SaveReplay). Ends by flushing the tables
(0x4309b0) and saving data/highscores/sessionscores.hs (0x490820).

## 0x486d20 `void RaceMode::SubmitRally()`

2026-12-04 rung 0: fixed 1 relocation target (GetSystemTime, not GetLocalTime)
At the end of a rally (the last stage, single player) enters the total time in the record tables
(the other human players too with the multiplayer option), then flushes them like SubmitRecords.

## 0x48cca0 `int RaceMode::FUN_0048cca0(int unused, int variant)`

Draws a titled message screen over the in-game image and returns 1 (and clears the key states) once Return or
the mouse button was pressed.
Matched 2026-11-11: (1) the id is a ternary over a bool-returning inline (OddVariant) -> `and al,1 / neg al / sbb /
neg`; (2) the first Print's y is its own variable (y0) with `float y = y2;` declared after it (slot order by
reference count, see NOTES); (3) text is loaded before Draw; (4) the colour goes through the inline
SetColorObj(Color(...)) setter.

## 0x48d7f0 `int RaceMode::FUN_0048d7f0(bool init)`

The race options menu: five entries (four volume sliders with +/- arrows, and "back"), driven by the keyboard
and the mouse. `init` re-selects the entry under the mouse. Returns -1 when the menu is closed, otherwise 1.
Matched 2026-11-12: (1) title colour through the inline SetColorObj(Color(...)); (2) the item (1, 1) scale is
assigned in both arms of the selected test; (3) the cursor position is an RM_Pt(x, y) temporary passed to
SetPosition, which lets it share the scale floats' stack slots (the frame was 4-8 bytes too large before).

## 0x489300 `int RaceMode::FUN_00489300(int reset)`

Was: NONMATCHING, 1684/1684 bytes, 549 differing (frame slots, zero/activate registers, title scheduling).
1644 vs 1636 bytes (+ switch tables). Control flow, EH states (HudPoint at state 0, Color at state 1),
jump tables, the mouse-cursor call (by-value HudPoint) and the 4895ec shared tail all match. Left: stack slot
numbering (the original has no frame slot for y or x: y lives in the dead parameter slot [esp+0x3c], mine
puts y/x in their own slots, shifting result/flag by 4) and the scheduling of the first title print.
Tried 2026-10-30 night: y aliased onto the dead `reset` slot (128->123 insns, kept); x at top/position.x, result/color/step decl reorders, SetScale/color swap, volatile step/x all no better; the temp slot for fild still lands below the locals (0x10) instead of above them (0x1c), shifting result/flag by 4.
Tried 2026-11-01 re-pass: y in dead reset slot, `int activate = 0;` hoisted before the loop-free code, title SetScale split into scaleX / color / scaleY stores (128->97 insns); ~30 variants of x/step/result/flag/activate declaration order, inline x, int color all leave the fild/x temp slot lowest (0x10) instead of above color (0x1c), and the original keeps result=0 in ebx where we re-xor eax.
The pause menu: four entries (resume, options, restart, quit), with the
options screen (0x48d7f0) and a quit confirmation (GameView::FUN_00437220)
as sub-states in unk244/unk240. `reset` selects the first entry and moves
the mouse onto it. Returns 1 to resume, -1 to restart, -2 to quit, else 0.
Tried 2026-11-12 (size 1640 vs 1684): the three cursor-position sites as RM_Pt temporaries / block-local objects in
Tried 2026-11-13 round 2: x as block-scope `const float x` initialised per case before its Print (was function-scope assigned) gives size 1684 = original, insns 97 -> 75. Left: register allocation (original ebx = zero/unk244 cache and edi = loop counter i; ours swapped, eax re-xored) and first-Print device load hoist. Round 1 (no gain): shared Print tail, int w local, decl orders, result-compare tricks, first-Print arg orders.
all 12 combinations give 1628..1708 bytes, never 1684, and more differing bytes; setter title is worse too.
2026-12-05 (rung 10): exact, 549 -> 0 (75 insns). Four source-shape fixes, each read off one insdiff hunk:
(1) the entry colour is a default-constructed Color assigned from the ternary (as the options menu above), not
constructed from it: the EH state store moves ahead of the branch and the colour / fild temp / step frame slots take
the original order (75 -> 41); (2) `int activate = 0;` after the showRestart test: zero stays in ebx until unk244
takes it, activate gets edi after smallText dies; (3) the title colour through the inline SetColorObj(Color(...))
between the two scale stores: its temps move the scratch-register rotation (colour eax, device ecx); (4) y is a
plain float local: VC6 itself puts it in the dead `reset` slot and loads step first in `y += step`, so the
`*(float*)&reset` alias is gone. Not better: SetScale for the title, step folded into `y += aeac * 42`, activate
inside the block or at the top.

## 0x48b620 `int RaceMode::FUN_0048b620(int reset)`

Was: NONMATCHING, 1772/1772 bytes, 359 differing (register rotation in the text block).
2026-11-17: 0.625 and the closing text scales as member stores (not SetScale): 42 -> 29 insns differ, size exact 1772.
1768 (incl. 28-byte jump table) vs 1772. Same control flow, EH states (mouse 0, colour 1, position 2, uv 3),
switch table and cursor call (HudPoint by value) as the original. Differences: the original keeps 0 in edi and
never CSEs -1, reads the Color back from its stack slot in the button loop (this build folds it to an
immediate and swaps the color/result slots), and orders a few register loads differently.
Tried 2026-10-30 night: unk238 as a byte (cast), result declared just before the RETURN test (108 -> 67 insns); Color/position declaration orders and split init worsened it; still differs in the SetQuad store interleave and the Color slot (original [esp+0x28], ours [esp+0x14]).
Re-pass 2026-11-01: SetQuad replaced by hand stores in the original order (right x, top y, bottom y, left x=0) matched the position-store block, 67 -> 61 insns. ~20 more variants (Color declared after/between the position stores or SetTexture, volatile/int-temp colour, split second colour) 61-131; the original sinks `mov edi,0x80000000` and its [esp+0x28] store after `lea edx,[esp+0x48]`, ours hoists them above the array-ctor pushes, and the register rotation (ecx vs eax/edx) then spreads through the text section.
Replay control bar: seven buttons below the picture (hit-tested against the mouse, moved with the
left/right keys) and the driver's name, time and position. Sets unk23c to the chosen action (0-4);
returns -1 for "leave", 1 for "continue". With `reset` set the selection is cleared first.
2026-11-12: exact size (1772) with the 1.5625 and the last text scale written as two member stores and the other two
through the inline SetScale; the original's Printf block shows the separate stores. 410 bytes still differ (was
320 at 1764): the device pointer for Printf is loaded early here. Colour-setter forms change nothing. A default-
constructed Color assigned 0x80000000 puts its store after the array-ctor pushes as in the original (410 -> 390).
2026-11-12: tried SetScale for the 1.5625 pair, SetColorObj, colour store after the if, rank in a local: 390 -> 389 at best, no gain.
2026-11-16 (round 23): rank read into a local before the Printf: 49 -> 42 insns differ, 329 bytes, size 1764 (8 short). tools/reorder.py moves were unsound here (SetScale above a Print, colour store above DrawRect) and rejected; Printf/scale-store order, player/color order, FormatTime temp: no gain.
2026-11-17 loop 8: SetScale(DAT_0056aea8, DAT_0056aeac) for both reset scales (after Printf and at the end) gives 21 insns but size 1776 (+4: `mov ecx,ds:0` instead of A1 `mov eax,ds:0` for the dev load in the two 0.625 Prints; original loads dev early into eax). Not kept. Dev-in-local, PrintAt helper, operand swaps, Color/uv decl order, 0.625 as SetScale/locals: no gain.
2026-12-05 (rung 10): exact, 359 -> 0. VC6 hands out eax/ecx/edx to expression temps in rotation, so a register that is
one or two steps off from a point onward means the original allocated more (or fewer) temps there. Three fixes:
(1) both scale resets through the inline SetScale (fld/fstp copies; frees edx for the device load); (2) the class-name
string through a one-argument inline helper: its parameter and return temps advance the rotation by two, which puts the
device pointer of the two 0.625 Prints in eax (hoisted) instead of ecx; (3) the car icon index in a named local: it
takes over edi from the dying `player` (`mov edi,[edi+0x20]`) and leaves the rotation alone for the uv array ctor.
Not better: device in a local or an inline getter (spilled across the call), a (Player*) helper, label local.

## 0x48c7e0 `int RaceMode::FUN_0048c7e0(int unused, BYTE flags)`

Help screen of the replay/race menu: a title, then lines chosen by `flags` (1/2/4/8 = one of four texts,
0x10 = extra line, 0x20, 0x40 = more lines) and the "press a key" footer. Returns 1 when a key or the mouse
button was pressed.
Matched 2026-11-11: own variable for the title's y (yt) with `float y = y0;` after it, and the colour through the
inline SetColorObj(Color(...)) setter.
## 0x48cf80 `int RaceMode::PauseMenu(int reset, int noRestart)`

2026-12-08 (rung 10, o1): EXACT. `enter` is a real local `int enter = 0;` set before `if (unk240 == 0)` and `if (DAT_0057ba28[VK_RETURN]) enter = 1;` (VC6 packs it, and later `y`, into the dead `reset` slot; the allocator/$T temps then land in noRestart's slot), so the `float& y` alias is gone; with that the natural 1-first chain `if (delta == 1) unk24c = 1; else if (delta == -1) unk24c = 2; else {delta = 1; unk24c = 1;}` keeps ecx=1 local and cross-jumps. y is a block local, step is `y += step`.
2026-12-08 (rung 10, o2): the missing byte is the original's `mov ecx,1` constant register (cmp/mov/store 3 bytes shorter, mov 5 longer). Any chain-1 shape whose `ecx=1` def dominates the -1 arm (goto tail `if (delta != 1) {if (delta == -1) {..; goto} delta = 1; unk24c = 1; goto} unk24c = 1;`, unsigned switch, 3-arm if) makes VC6 extend the register into the second chain (`mov ecx,1` at the join, 2150 bytes); the 1.00 build (0x487da0) shows exactly that 3-arm shape. Only a -1-first test keeps it local: this 3-arm form (and a signed switch, 27) gives 2145 bytes, 1254 -> 24 differing. Left: the original tests 1 before -1 with the def on top, plus the allocator/$T temps in noRestart's slot (ours reset's). ~105 forms: inline helper, `int one`, do/while(0), flags, dead arm stores, 1u/char casts change nothing.
2026-12-06 (rung 10, t1): the 1.00 log `curstage/numstages %i/%i` (time, best) restored in the case-0 label branch (byte-neutral); delta tail now `if (delta == 1 || delta != -1) { unk24c = delta = 1; } else { unk24c = 2; }` (same compare order as the original, no goto): 2148 -> 2144 bytes (orig 2145), 7 norm insdiff lines. Left: the original loads the constant 1 into ecx before the compare (`mov ecx,1; cmp eax,ecx; ... mov eax,ecx; mov [24c],ecx`), ours keeps imm and stores from eax. Also no change: `delta = unk24c = 1` order, `delta = 1; unk24c = delta`, ternary (125), reversed arms.
2026-11-18: 35 more forms on the hidden-first delta chain, none beats 7 norm / 187 raw (raw is mostly a 1-byte jump shift): nested-if `if (delta != -1) {if (delta != 1) delta = 1; unk24c = delta;} else unk24c = 2` 15, `delta == -1 ? ... : else {if (delta != 1) delta = 1; unk24c = delta;}` 9 (stores eax, order of compares swapped), ternary/if-else after `if (delta != 1 && delta != -1) delta = 1` 127/21, switch fallthrough 15, goto tail storing delta 7 (stores eax, const stays immediate), `int one = 1` temps (cmp/assign/store) 7-12, extra 4th use of 1 7-9. The constant never leaves immediates; the value in eax is shared instead of ecx.
2026-11-18: `float& y = *(float*)&reset;` at function top and the dead store written `y = 0.0f;` (was `reset = 0;`) keeps the zero in the parameter slot and `enter` reads it back: 23 -> 7 insdiff lines, 2134 -> 2148 bytes (orig 2145). Left: the delta chain keeps the constant 1 in ecx (orig `mov ecx,1; cmp eax,ecx; ... mov eax,ecx; mov [24c],ecx`); ~28 forms (separate arms 12, switch 8, `unk24c = delta` tails 7-12, ternary 130) either lose the shared tail or get no register.
Tried 2026-11-01 re-pass: result declared first (fixes prologue + EH state stores), delta chain as goto-shared tail, y step through two temps (fixes fld order) cut the diff from about 216 to 21 diff lines (about 10 insns). Still differs: dead reset=0 store plus enter read from that slot (any volatile access of reset blows regalloc, folded otherwise), mov ecx,1 constant register in the delta chain, the byte copy of noRestart / EH temp in the noRestart slot (ours uses reset slot). permute -r 40: no match.
Tried 2026-10-30 night: reading the second stage array via [unk28] instead of [stage] defeats CSE (121 -> 91 insns); volatile reset store/read made it worse (400+ lines diff); still differs in the dead reset=0 store, the setne enter ternary and cross-jumped sel=1 tails.
2121 vs 2145 bytes, 96% of the instruction stream aligns. Open: the original keeps a never-folded zero in
the dead `reset` slot ([esp+0x5c] = 0, read back as `enter`), indexes the two stage-record arrays twice
without CSE, and cross-jumps the `sel = 1` tails of the delta chain. LapString (not std::string) gives the
out-of-line _Tidy call; the row text copies are the inlined assign (`_Grow` out of line).

## 0x48a070 `int RaceMode::DrawStageResults(int recompute)` (was FUN_0048a070)

2187 vs 2203 bytes, instruction stream nearly identical (633 vs 636 instructions), registers as in the
original (this=esi, zero=ebx, count=edi). Open: copies of x184/x510 into new slots before the row loop,
the original frame is 0xa0 (this build 0x8c; the number buffer is padded to the original's 32 bytes),
and the 0x117/0x11d label selection, which the original lays out after the string destructor.
Tried 2026-10-30 night: volatile store of DAT_00565490=0 (keeps the original's early dead store, 183->171) and volatile-read copies of x184/x510 before the row loop (->165); plain/int copies, decl-order swaps, buffer size gave no gain; original frame 0xa0 vs 0xbc-ish still differs in float slot order (sx at +0x1c, sy +0x18).
Tried 2026-11-01 re-pass: 25 variants, none below 165 insns differ (result in the dead recompute slot at esp+0xb8 as the original does with mov [esp+0xb8],ebx early: 174-186; count/unfinished decl order, volatile stageCount, int copies of x184/x510, sx/sy order, scaleX/scaleY split, pressed/result first, volatile-copied x234/x894/y: 165-209); original frame is 0x14 larger (extra dword copies before the loop), too far for permute.
Pass 2026-11-16 (r19): x184/x510 volatile copies moved next to y/x234 and Slot32 after x894 (154 -> 117 insns differ); 36 statement orders tried, 1Y2XZS best.
2026-12-06 (rung 10, t1): 52 -> 13 norm insdiff lines, 2207 -> 2205 bytes (orig 2203), no volatile row copies any more. Levers (as in 0x48a920): header Prints take `sx * 184.0f` / `sx * 510.0f` directly and x184/x234/x510/x894 are plain locals declared after y (the volatile cx184/cx510 copies are gone); `color.value = X` per tint branch; `int result = 0;` before the DAT_0057ba35 test (moved the zero load ahead of it); `text->scaleX = sx; Color color; color.value = -1; text->scaleY = sy; text->color = color.value;` instead of SetScale + Color(ctor) (reproduces the original's scaleX / state / color / scaleY / text->color store order). Left: the early `mov [DAT_00565490],edi` (original stores count's register, ours the shared zero ebx, which makes `test eax,eax` a `cmp eax,ebx` and costs two re-zeroing xors; plain stores are dead-eliminated, volatile/chain/order forms tried all give ebx), and the numbering loop emits `add edx,4` after `inc eax` (original before; index/pointer/while/place-local forms no change).
2026-12-08 (rung 2, u2, ~50 compiles): EXACT, no fakematch. The early `mov [DAT_00565490],edi` was not a dead store but the enregistered global: the original counts straight into the global (`DAT_00565490 = 0; ... DAT_00565494[DAT_00565490++] = player;`), VC6 keeps it in edi across the loop (initial store, write-back after) and the zero web ends before the loop (`test eax,eax`, no re-zero xors; 2205 -> 2203). `DAT_00565490 = 0` is written before `int unfinished = 0` for the store order. The numbering loop's add/inc order came from a `Player* p` local with two separate stores (`p->unk1a5c = i + 1; p->unk1a58 = i + 1;`), not the chained assignment. Renamed DrawStageResults -> DrawStageResults.
2026-12-05: car type name through the inline CarTypeName helper (the lever that made 0x48b620 exact): 1089 -> 1079 differing bytes, size unchanged.

## 0x48a920 `int RaceMode::DrawTotalResults(int sort)` (was FUN_0048a920)

1788 vs 1839 bytes, instruction stream nearly identical (509 vs 512 instructions). Open: register
assignment (original zero=ebx, n=edi), copies of x184/x510 before the row loop, scale/state store order.
Tried 2026-10-30 night: timeText/rank and float locals hoisted to function top, block-scoped/int copies of x184/x510, pressed/best decl order (all 124-125 insns; frame stays 0x58 vs original 0x6c, the original has ~5 more dword slots and 8 dwords above the title that no declaration order reproduced).
Tried 2026-11-01 re-pass: 15 variants (result/pressed declared first or before LapText, volatile zero, text pointer after first draw, Color late, one-use floats x234/x894/y76 inline, scale local hoisted, volatile sx); all 124-134 insns differ, none better than 124; far from permuter range. Original frame is 0x14 larger (extra int copies of x184/x510 via esp+0x1c/0x20 before the loop) with zero held in ebx and n in edi.
Tried 2026-11-01 re-pass 2: 19 variants of the FUN_0048c7e0 idiom (split scaleX/color/scaleY, volatile int colour copy at both colour stores, Color declared first, volatile/plain int and float copies of x184/x510 before or inside the row loop, volatile zero, x184/x510 declared late, inline x184/x510 in the header Prints, padding array); none better than 124 insns (best other: 131-138 or worse); the original Color object lives at esp+0x14 (lowest slot) and the x184/x510 copies at esp+0x1c/0x30 are not reproduced; too far for permute.
Tried 2026-11-16 (round 24): 40 variants, none below 85 insns differ (1827 vs 1839): float/int/union/Vec2 copies of x184/x510 (optimised away or 114-200 insns), local decl order of y/x234/x894/best/pressed, n hoisted/while/do forms of the sort loop, scaleX/static guard/Color/scaleY interleavings.
2026-12-05: car type name through the inline CarTypeName helper (the lever that made 0x48b620 exact): 605 -> 602 differing bytes, size unchanged.
2026-12-06 (rung 10, t2): 602 -> 25 differing bytes, size now exact 1839. Two levers: (1) the header Prints use the
expressions `sx * 184.0f` / `sx * 510.0f` and the named x184/x510 are declared AFTER them (order y, x184, x234, x510, x894):
VC6 CSEs the header products into temps and the later locals are copies of those temps, which is the original's
`mov eax,[slot]; mov [new],eax` pair before the row loop (and the missing 12 bytes); (2) `color.value = X;` written in
each tint branch instead of through a `tint` temp raises the Color's reference count so its slot is the lowest after sy
([esp+0x14]). Left: the original keeps the shared zero in ebx and n in edi in the sort block (ours zero edi, n edx) and
stores the Color after the EH-state byte. Tried without effect: loop forms of the sort block (ptr, while, for-init, unsigned),
pressed/result/best/i/Color hoisted, Color/SetScale orders, PrintRight/PrintAt inline helpers.
2026-12-06 (rung 10, t1, ~75 variants, all 25 or worse): named zero/const zero/early `int i = 0` at function top, n/i declared at
function scope or in for-init, sort loop as do-while/while/classic i-then-store, sort block as a __forceinline helper (with and
without the count passed), extra uses of n in the loop (n && i<n, dead compares) to raise its allocation priority, pressed/best
declared before LapText, all 11 orders of scaleY/Color decl/text->color/static titlePos after scaleX (best 32 bytes). Reading: the
original gives n the first callee-saved pick (edi) so the zero web falls to ebx; in ours n is not allocated globally (edx).
2026-12-08 (rung 1, t3, ~45 variants, all 25 or worse): diagnosis of the register split: ours zero=edi, loaded Player*=ebx, n=edx; original n=edi, zero=ebx (the -1 Color web reuses ebx), Player*=edx. Tried register int n/i, n at function scope (init 0 / uninit), `if (n > 0)` guard plus do-while, `Player* p` / `Player** p++` / `i <= n` / `DAT_00565494[i - 1]` loop forms, reload of DAT_00565490 per iteration (same code), dead store `DAT_00565490 = n`, n taken before qsort, pressed declared late / assigned from a ternary, and all 12 orders of scaleY/Color/text->color/static titlePos after `scaleX = sx` (CBDS 32 bytes: only the `mov ecx,[sy]` slot differs; the guard-before-Color-store order of the original, i.e. Color/scaleY stores scheduled between the guard test and jne, was not reproduced by any order).
2026-12-08 (rung 10, fresh eyes, ~30 variants): EXACT, no steering. (1) `Color color;` then `color.value = 0xffffffff;` before the
scaleX/scaleY stores (EH state 1 before the value store, as in 0x48a070): 25 -> 11; (2) place loop `i < DAT_00565490` with a
`Player* p` local (the 0x48a070 form; a local n or no Player* local keeps 11): n=edi, zero=ebx. Renamed from FUN_0048a920.

## 0x48b080 (exact 2026-12-22, iteration 314)

```
// 2026-11-17 (~25 compiles, 143 insns unchanged): sx/sy/z order and placement, room/local in or before the loop, accumulate room. The original keeps a zero in ebp (`xor ebp,ebp`, `push ebp` for every flags argument, EH and z slot stores from it); every non-volatile zero form folds to `push 0`, so the volatile z stays.
// Tried 2026-10-31: 188->152 insns with `RaceMode* volatile self = this` (this reloaded from its slot) and a volatile-stored zero `z` used for every flags argument (the original keeps 0 in ebp); volatile/int copies of xRank/xCar/xPoints, count/min forms, decl-order swaps and plain z (constant-folded) gave nothing more; still differs in frame size (0x48 vs 0x58) and the float local slots.
// Tried 2026-11-01 re-pass: ~35 variants (no volatile self, plain z, result-first/result as flag arg, volatile award/count, point-loop forms, scored/count forms, iw/ih int locals, sy split, z placement); only iw/ih int locals before sx/sy helped (152->150 insns). Still differs: original keeps count/min in ebx/ebp (ours ebx/edi), spills this after push edi, and has 0x58 frame with xRank/xCar/xPoints copied through int regs at loop entry.
// Pass 2026-11-13: 145->143 insns (807->750 differing bytes): xName declared before y, volatile z store moved after the iw/ih reads (just before Draw). Tried and rejected: done/result/loop counter as the shared zero (ebp), `volatile int done` (139 insns but new volatile), reordered done tests, sx/sy/iw/ih/color order swaps, ternary min.
// 1390 vs 1422 bytes. Logic and all call sequences match; the original spills `this` to [esp+0x28] from entry,
// keeps count/min in ebx/ebp, keeps 0 in ebp for every flags argument, and has a 0x58 frame (this build 0x48). It
// also copies several float locals (xRank/xCar/xPoints) through integer registers at the loop entry and places
// the points string at [esp+0x78] (the dead argument slot); none of that was reproduced.
// Draws the championship points table after a race. With `award` set, the first six players of
// DAT_00565494 are scored (DAT_004ff054 = 10, 6, 4, 3, 2, 1) and ranked first. Returns 1 when a key
// press ends the screen.
// 2026-12-06 (rung 10, t2), NOT applied (bytes worse, 774-834 vs 750): the 0x48a920 levers (header Prints with `sx * 184.0f`
// expressions and xRank/xCar/xPoints declared after them; `color.value` written per branch) reproduce the original's
// float temp copies before the row loop, and an `int i = 0` declared before the first Draw makes VC6 hold the zero in ebp and
// push it as the flags argument (it reuses a register that already holds 0), as in 1.00. A row loop of
// `Player** pp = DAT_00565494; do { ... i++; _itoa(i, rank, 10); ... pp++; } while (i < DAT_00565490);` gives the original's
// edi cursor and `inc ebp; push ebp`. Still open: the original does not promote `this` (spilled at entry, count ebx,
// min ebp, cursor edi); without `volatile self` ours puts `this` in a callee-saved register and shifts count/min.
// Reusing one variable for min and the row counter changes nothing.
// 2026-12-08 (iteration 73, ~22 compiles, NOT applied): 0x48a070/0x48a920 idioms again. Header Prints as `sx * 184.0f` expressions with xRank/xCar/xPoints after them: 750 -> 785 (volatile self kept) / 848 (no volatile). Without `volatile self` and with `int z = 0` as flags AND row counter (`z++`, do-while): sizes 1392-1416, row loop and `inc ebp; push ebp` match, but flags pushes fold to `push 0` after the first Draw and `this` stays in ebx (copy kept at [esp] too); z at function top = 1424/847. Default-constructed `Color color; color.value = X;` = identical (750). do-while `int i` row counter with volatile self = 768. The unmatched core is the same: unfoldable zero in ebp, `this` spilled only, and a never-read zero store at [esp+0x38] next to the ih slot.
// 2026-12-08 (steering cleanup): removed `RaceMode* volatile self = this` and volatile z (now plain `int z = 0`). Steering bought: 1410 built/750 differing -> 1405/828 plain. Plain retries (i=z, done=z) identical, 828.
// 2026-12-08 (rung 7, ~60 compiles, partial): named `int bonus = DAT_004ff054[i]` in the award loop (its extra local takes the callee-saved register, so `this` is spilled at entry like the original): 1405/828 -> 1405/757 and 315 -> 223 differing insns. Header Prints as `sx * 184.0f` expressions with xRank/xName/xCar/xPoints declared after them, plus a do-while row loop over a `Player**` cursor with `int row` and a `Player* p` local: 1426 built/757 differing (194 insns). Not reproduced: count/min stay in ebp/ebx (original ebx/ebp; ternary, decl order, extra count uses, commuted add all unchanged), and the zero held in ebp for every header flags argument (all non-volatile zero forms still fold to `push 0` after the first Draw; z as row counter keeps only the first). (Merge review 2026-12-08: the single-use `int bonus = DAT_004ff054[i]` copy is temp-copy steering in a non-exact function and was NOT merged: without it 1427/829 (the cursor loop, inline header x expressions and dropped z kept for readability and the 17 -> 5 size gap). Restore it, tagged fakematch, only if the rest goes exact.)
// 2026-12-08 (iteration 90, ~300 compiles, rank sweep, NOT applied): copies/splits of count (`int n = count`, `lim = scored`, ternary/if2 min forms) and `RaceMode* self = this` change nothing (all 757 with the bonus copy). The lever is the zero's declaration position: `int z = 0;` declared AFTER the award block (just before iw/ih; at function top it is worse, 818) and reused as the row counter (do-while `z++`, `_itoa(z, ...)`, Draw/header Prints with `z` as flags) with the bonus copy gives count=ebx, min=ebp like the original (min and z share ebp, disjoint lifetimes), 1421 built / 743 differing / 116 insns, but is steering and not exact: header flags pushes still fold to `push 0` after the first Draw (z reset, z as k/i loop counter, split decl/init, GetWidth flags all unchanged), `mov [esp+N],ebp` slot store missing, and the award/k loops keep different scratch registers (p,old,bonus = ecx,edx,edi vs original edx,edi,ecx; k-loop limit edx vs original edi; `int n` limit local, do-while, `Player* q`, `+=`, commuted add, bonus-first order all unchanged or worse).
// 2026-12-09 (rung 2, ~60 compiles): size 1427 -> 1422, differing 829 -> 660, insdiff --norm lines 274 -> 96. Levers: inline one-argument `SetPoints(p, old + bonus)` setter in the award loop (its argument temp takes the register, so `this` is spilled at entry like the original: 274 -> 112 lines) and `int row = 0` declared at function scope before `Color color` (size becomes exact; plain declaration, no steering). Row cursor read as `(*pp)->` instead of a `p` local: size 1417-1421 but more lines (132-141); count/min forms, z/flags as row, row at other positions unchanged or worse. Still open: zero in ebp for flags pushes, count/min registers (ebx/ebp), loop scratch registers.
// Merge review 2026-12-09: NOT merged. The one-use __forceinline SetPoints setter is steering (unk1a54 is written directly in unk_44d260/unk_490950), and the row move alone is worse (1420 bytes, 292 lines vs base 274). Setter + row = 1422/660, 96 lines: a lead only if the function can go exact (then tag // fakematch:).
// 2026-12-09 (iteration 116, rung 2b, ~45 compiles, NOT applied): on top of setter + `int row` at scope, three more levers reach 84 insdiff lines / 1420 bytes / 6 differing hunks (from 274 / 1427): (1) `Player* p = DAT_00565494[k]; p->unk1a60 = k + 1;` in the rank loop, which makes VC6 hold the zero in ebp (`xor ebp,ebp`, `push ebp` for Draw, title GetWidth/Print and header Print 1); (2) the row loop reads `(*pp)->` instead of a `p` local (cursor in edi like the original); (3) `int done = 0;` declared between sx and sy (done is spilled to the stack as in the original, its zero stored from ebp). Setter and k-loop `p` are both needed (without the setter 174 lines, without the k-loop p 108). Left: header Prints 2 and 3 still fold the flags to `push 0` (using `row` there changes nothing), loop scratch registers (unk2c temp edx vs eax; device global loaded before the x argument instead of after), final tail device load order. Volatile done, volatile-free xCar/yHead variants, decl orders, itoa order, named car-name temp: no gain.
// 2026-12-13 (iteration 127, rung 3b, ~50 compiles, NOT applied): rebuilt the iteration-116 variant (setter + row at scope + k-loop p + (*pp)-> + done between sx and sy): 1420 bytes, 86 insdiff +/- lines (base 1427, 276). New: a named `int carIdx = (*pp)->unk2c + 0x138;` passed to FUN_00405380 in the row loop makes the whole row loop match (86 -> 12 lines, 1418 bytes; saved variant in the iteration's scratch, steering only). Left: (1) `or eax,-1; mov [color],eax` scheduled before the sx/sy loads (orig after), (2) title.y store before the fmul (orig after), (3) header Prints 2 and 3 push 0 instead of ebp (every variable/temp form folds; str/x temps, row/done as flags, row/done/sy/sx decl placement unchanged), (4) frame 0x5c vs 0x58: iw/ih fild temp sits in the dead award slot and sy shares it (orig: temp at 0x2c, sy at 0x10, sx at 0x14). No-iw/ih form: 1423 bytes, same lines. Natural-only row/done moves on the base are worse (294/265/283 lines).
// 2026-12-13 (iteration 128, rung 3b, ~65 compiles, NOT applied): from the iteration-127 steered lead (1418 bytes, 706 differing, 10 insdiff --norm lines). New finding on hunk (4): the original's dead `award` slot holds only the title fild temp, the header `sx * 184` CSE temp, the `points` _itoa buffer (lea [award]: a 12-byte buffer at the 4-byte arg slot) and the tail title temp; no named local. Ours lets `iw` take the slot and sy share it. `_itoa(..., (char*)&award, 10)` (pun, frame 0x58, sx/sy at the original 0x14/0x10, 1400 bytes, 688 differing, 10 lines; temps then stay out of the slot) is the only form that moved it; points as char[4]/char[8]/int/function-scope/other declaration spots, sx/sy/iw/ih declared at top, iw/ih in a block, one reused int, no iw/ih (1421 bytes, same 10 lines), award reused as done (sy/sx order right, done takes the slot) or result: no fix. (1) color store first: direct scaleX/scaleY stores, color before Draw, row after color, scale-first order unchanged or worse. (2) title.y: a `half` float split, `title.x -=`, double half, title.y after title.x unchanged or worse. (3) not re-tried beyond the notes.
// 2026-12-14 (iteration 144, rung 3b, ~42 compiles): natural-only rework, 1427/829/274 insdiff lines -> 1422/772/175: ternary `scored = count < 6 ? count : 6`, row loop reads `(*pp)->` (no p local; cursor in edi), `int done = 0;` declared between sx and sy (done spilled like the original), `int row = 0` inside the if block as before. Steered p-local in the rank loop (1422/795/266) and `+=`/commuted award add (worse, 288) not kept. No effect: count/room/yHead/local/row placement, `++row` in _itoa, iw/ih dropped (181 lines, 1416). Still open: `this` is promoted to ebp (original spills it, count ebx, min ebp, award scratch edx/edi/ecx), header Prints 2/3 flags (xor ebp,ebp zero), color store order, tail device load order.
// Merge review 2026-12-14 (iteration 144): the agent's file also had a one-use `Player* p = DAT_00565494[k];` in the rank loop (not in its report); removed: 1422/1422 bytes, 772 differing, 185 insdiff --norm lines (175 with it).
// 2026-12-19 (iteration 274, ~12 compiles): KEPT the original's buffer sizes: `char points[4]` (was 12) and `char rank[32]` (was 28, the size of the exact siblings DrawStageResults 0x48a070 / DrawTotalResults 0x48a920): frame `sub esp,0x58` like the original (was 0x5c), 772 -> 766 differing at 1422 bytes, raw insdiff 375 -> 323 -/+ lines (--norm 185, unchanged); ehcheck: Color's state-0 offset -0x60 -> -0x5c (original -0x58). Frame map now (ebp-relative): original sy -100, sx -96, y -92, color -88, xCar -84, xPoints -80, this/local -76, iw-ih temp/yHead/xName -72, done -68, xRank -64, room -60, sxs -56, sy*6 -52, sy*28 -48, rank -44; points and the title / sx*184 / tail temps in the dead `award` slot. Ours: sy and iw in the award slot, everything below shifted one slot, points at -68. Left: why VC6 gives the dead argument slot to sy (ours) and not to points (original): points declared at function top, iw/ih dropped (sibling `float sx = GetWidth() * k` form: the two fild temps share one slot as in the original, but both temps and sy go to the award slot, 1425 / 849), done before sx (identical), `int row = 0` at function scope after sy (ebp = row/zero as the original, `this` then in ebx, 1420 / 838, header Prints 2 / 3 still `push 0`): not kept.
// 2026-12-22 (iteration 291, ~12 compiles): no kept change (1422 / 766, raw insdiff 323). The first hunk is `this`: the original
// never gives it a register (stored at entry, read back for m_image and m_localPlayer, then its slot holds `local`); ours keeps it in
// ebp outside the award loop. That choice is NOT a symbol-count tie: 1, 2 or 3 unused int locals (diagnostic only) leave every byte
// identical. Tried: no `count` local (qsort reads DAT_00565490; /Oa CSEs it into ebx: identical); p and old declared before the award
// loop (identical); `DAT_00565494[i]->unk1a54 += DAT_004ff054[i]` without p / old (1416 / 816, `this` then in ebx); `*pp ==
// m_localPlayer` read in the row loop without `local` (771, `this` in ebx); an inline `(Player*, int points) { p->unk1a54 += points; }`
// probe for a Player member taking the points (1406 / 839: VC6 folds it into `add [ecx+0x1a54],edx`, so the original's three
// registers p / old / sum are not an inline += member either). Left as before: `this` promotion, count / min (ebx / ebp in the
// original), the ebp zero for the header flags, sy in the dead `award` slot.
```

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

std::string stand-ins (all retired since):

```
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
                        Vec3& src = other->body->position;
                        delta.x = src.x; delta.y = src.y; delta.z = src.z;
                        Vec3& e = m_stage->GetResetPoint(otherNext)->position;
                        delta.x -= e.x;
                        delta.y -= e.y;
                        float z = delta.z - e.z;
                        delta.z = z;
                        if (delta.x * delta.x + delta.y * delta.y + z * z < distance) {
// ----
float distance = delta.x * delta.x + delta.z * delta.z + delta.y * delta.y;
// ----
        pos.x = MouseState::cursor.x;
        pos.y = MouseState::cursor.y;
// ----
            Vec3* pos = &car->body->position;
            d -= *pos;
// ----
                float sq = d.Length();
// ----
mouse.x > (g_screenScale.x * 500.0f)
// ----
mouse.x <= (g_screenScale.x * 500.0f)
// ----
                Vec3& p = positions[count]; // 2026-12-22 (iteration 288): was `Vec3Slot& p = positions[count];` (commit 616d4ef)
                p.x = world.x;
                p.y = world.y;
                p.z = world.z;
// ----
// bool-returning inline: its ternary gives the original's byte-wide `and al,1 / neg al / sbb / neg`.
static inline bool OddVariant(char c) { return c & 1; }
// ----
// Id is a ternary over a bool inline (OddVariant); first Print's y
// ----
OddVariant((char)variant) ? 0x162 : 0x161
// ----
        Player* player = m_players[i];
        if (player->kind != 3 && IsPlayerActive(m_players[i])) {
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
static inline void RM_Quad(float* v, float f)
{
    v[0] = f;
    v[1] = f;
    v[2] = f;
    v[3] = f;
}   // 8 uses, now Sprite::SetColor
// ----
    float x = g_renderDevice->GetWidth() * 0.5f;
    x -= text->GetWidth(GetText(0x118), 0) * 0.5f;
```

## FormatSessionTime 0x486be0 (2026-12-28)

The dead clamp `if (tensOfMinutes > 9) tensOfMinutes = 9;` and the locals `tensOfMinutes` / `ones` are gone. The plain form is
`tens = minutes / 10; minutes %= 10; tens %= 10;`, with `minutes` itself used as the ones digit. A third variable for the
ones digit (`ones = minutes % 10`, or `ones = minutes` afterwards) is what recomputed the quotient.

## RaceMode::DrawLapCounter 0x487b50 (2026-12-28)

The one-user helper `LimitTo(float&, float)` is gone; the two clamps are plain `if`s. The helper only supplied two inline
call sites behind the string appends (without them the appends get a larger budget share and are expanded: 748 bytes for
674). The last statement restores the scale with `SetScaleX` / `SetScaleY`, the pair the lobby screen uses for the same
restore, which gives the same two sites. Not exact: `_cpp_min` (702), a Vec2 for the two factors (687 to 691).

## RaceMode::DrawSetup 0x488aa0, DrawSetupExcept 0x488c70 (2026-12-28)

`double range` (a tagged trick) is now `float range = g_renderOptions.drawDistance * 1.5;` with the test `S < range * range`:
a float local with a double constant, which is the original's `fmul qword`. With `1.5f` exactly one opcode byte differs, and
with `range * range > S` 14 bytes differ.

## RaceMode::DrawSetup 0x488aa0, DrawSetupExcept 0x488c70: the alpha (2026-12-28, tags kept)

11 more forms without the reference (S, range or expiry reused, in one to three statements, an int distance): ten push the float straight
from the x87 stack (21 lines), `sqrtf(S)` is further off.

2026-12-29: the tags on `drawDistance * 1.5` (0x488aa0 and its sibling) are gone, the code is unchanged. The original multiplies by a double there (`fmul qword`), which `1.5f` cannot give, so the
double literal is what the source had and no trick.

## Notes moved from the source (2027-01-01)

RaceMode::LoadOverlays 0x486240

Loads the cursor, the on-screen bar sprites, the replay buttons and the in-game image.
The colours go through the inline Sprite::SetColor; that is what hoists the next `push` of the allocation size.

RaceMode::DrawLapTimes 0x487e00

kRecordLeft is a named `static const float` (VC6 loads a named constant before a literal). Draws the lap record and the current lap,
after the first finished lap also the last and the best lap of this race.

RaceMode::DrawPosition 0x4880f0

The second distance copies the vector field by field and subtracts z through a local (stored back to delta).
Draws the local player's standing "N/6" with its label.

FormatSplitTime 0x4885a0

Formats a split difference as "+MM:SS:hh". Written with a running index: with constant offsets the compiler hoists
the ':' and terminator stores to the top (the original stores them in place between the divisions).

RaceMode::DrawPlayerStatus 0x488690

Builds the table of active players (m_entries) and draws "name: status" lines.
The collect loop indexes the table with the running count (m_entries[count].player = p; count++), not a walking
entry pointer: that keeps the element in eax and its active flag in ebp.

RaceMode::InGameMenu 0x489300

The pause menu: resume, options, restart, quit; sub-states in m_confirming/m_optionsOpen. Returns 1 resume, -1 restart, -2
quit, else 0.
Entry colour is a default-constructed Color assigned from the ternary; y is a plain float local; `int activate =
0;` after the showRestart test.
Title colour via the inline SetColorObj(Color(...)) between the two scale stores.

RaceMode::DrawStageResults 0x48a070

Stage results table: collects the players whose resultCount is the number of the stage, sorts them by
Player::GetStageTime, writes stagePlace and place, and draws title, rows (rank, flag, name, car, time) and the prompt.
Returns 1 when the continue key was pressed and the results are final.
The player count is the global itself (`g_sortedPlayers[g_sortedPlayerCount++] = player`), which VC6 keeps in a register
across the loop; the place numbers are two separate stores through a Player* local.

RaceMode::DrawTotalResults 0x48a920

Same idioms as DrawStageResults: the place loop counts against the global itself through a Player* local,
and the Color is default-constructed (EH state) before its value store.
Totals table: sorts the players collected by DrawStageResults by their summed stage times, writes
Player::place and draws title, rows (rank, flag, name, car, total time; from the second row on the time behind the leader) and the prompt.
Returns 1 when a key was pressed (the keys are cleared).

RaceMode::PointsScreen 0x48b080

Exact through register colouring and stack slots: `row` is declared before the `if`, `points` is below 4 bytes (it takes the
dead `award` slot), there are no iw / ih locals and `done` is declared before sx. CarTypeName (above) gives the row loop's
scratch registers.
Draws the championship points table after a race. With `award` set, the first six players of
g_sortedPlayers are scored (g_championshipPoints = 10, 6, 4, 3, 2, 1) and ranked first. Returns 1 when a key
press ends the screen.

RaceMode::ReplayBar 0x48b620

Replay control bar: seven buttons, driver name/time/position; sets m_replayCommand (0-4). Returns -1 to save the
replay (button 5) and 1 to go on.
Both scale resets use inline SetScale; class name goes through a one-argument inline helper (temp rotation).
The car icon index is a named local (takes over edi from `player`).

RaceMode::SaveReplayMenu 0x48bd10

Screen for saving the replay: two buttons and eight name slots, chosen by mouse or keys; a filled slot asks before it is
overwritten. Returns 1 on Back.
mouse is a Vec2 copy-constructed from the global; slot name is an if/else of two Print calls, empty arm first.
Enter branch clears m_editing/textInput BEFORE fetching the replay list (ReplayFiles).

RaceMode::DrawGameOver 0x48cca0

The game over screen over the in-game image. `variant` != 0 adds a line of text: 0x162 when bit 0 is set, else 0x161.
Returns 1 once Return or the mouse button was pressed.
First Print's y is its own variable (y0), `float y = y2;` after.

RaceMode::StageEndMenu 0x48cf80

The menu after a stage, with three entries (go on with the next stage, rally or player; restart; quit), chosen with the
arrow keys or the mouse. Returns 1 for the first entry, -1 for the second, -2 when the quit dialog was confirmed.
`enter` and `y` are real locals that VC6 packs into the dead `reset` parameter slot (no pun on `reset`); the
delta chain tests 1 before -1.

RaceMode::OptionsMenu 0x48d7f0

The race options menu: five entries (four volume sliders with +/- arrows, and "back"), driven by the keyboard
and the mouse. `init` re-selects the entry under the mouse. Returns -1 when the menu is closed, otherwise 1.
Title colour via inline SetColorObj(Color(...)); item (1, 1) scale assigned in both arms; cursor is a Vec2
temporary.

## 2027-01-02 (RaceMode::DrawSetup 0x488aa0, nothing replaced)

About 80 forms. Only a local whose address is taken (a reference or a pointer) gives the alpha its place in memory; inline functions with a `const float&`
parameter do not. Every plain form is 5 bytes short. The ghost block as an inline function is not expanded.

## RaceMode::DrawSetup 0x488aa0, 2027-01-02 (tags stay)

130 forms with the alpha in an inline function (by value, eight shapes) or behind an inline setter: none exact, 5 bytes short at best.

## 2027-01-02: DrawSetup 0x488aa0 and DrawSetupExcept 0x488c70, the ghost car's alpha

The reference is gone; both tags stay, now for the flag `visible`, which was found by search. Before, inside `if (S < range * range && S > 100.0f)`:

```cpp
const float& r = ((float)(int)d.Length() - 10.0f) * 0.02f;
car->SetBodyAlpha(r);
```

Now that block only works out `alpha` and sets `visible`; the drawing stands under `if (visible)`. A float whose value crosses the border of a basic block gets a place in
memory, also when the compiler removes the flag and the second test later. That is the store the reference stood for. With a plain float in one block 49 bytes differ.
