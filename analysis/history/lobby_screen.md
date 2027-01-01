# Attempt history: src/lobby_screen.cpp (formerly src/unk_43a390.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x43a490 `void Screen1378::Setup(MenuGame* game)`

Was: NONMATCHING (432 bytes, 92 differing): VC6 EH-state, field-store order and register allocation differed.
2026-11-18 (not kept; merged in iteration 3 by mistake and reverted the same day): G4 four-store helper for the 60/40 groups + second->9c right after first->9c + stores in the original's emission order was reported as 24 -> 22 raw at 432 bytes, but actually builds 426 bytes with 124 differing bytes (was 97). ~40 other helper/chain/two-object forms: 28-35 raw lines. Without the volatile casts on first->18/1c/24 every helper form is worse.
2026-11-18 (iter 8): volatile on first->unk18/unk1c removed (97 -> 92 diff bytes, 432 B); volatile on unk24 kept (removing: 108). All-chained pair stores, 24-helpers, T40/P24 helpers, late second: 107-159 bytes, chained forms shrink to 426 B.
Setup resource initialization and the two Sprite layouts are reconstructed; VC6 EH-state, field-store order,
and register allocation remain different (432 bytes, same as original; 12 insns differ).
Tried 2026-10-30 night: ~300 store-order/volatile-cast variants; size now matches, but original interleaves the 0xe/0xf/5/6 immediate stores with the second sprite early and VC6 sinks them.
Tried 2026-10-31 re-pass: interleaved first/second 9c/98/60/18/1c store order (16 insns, size 426); permute.py -r 40 best stayed at 12 insns, no MATCH; orig emits second->9c right after first->9c and spills ebp to [esp+1c] between, which VC6 scheduling keeps sinking.
Tried 2026-11-16 (round 20): ~17 more order/volatile/alias variants (original store order incl. s->9c early, member-cast second, local-from-new aliases): none below 12 insns / 97 bytes; the EH state=-1 store (ebp spill) is what VC6 hoists above first->9c, orig keeps it after.
2026-12-05 (rung 10): EXACT. Style stores through the members (`unk24->...`) instead of local copies keep each
sprite's stores in source order (locals let VC6 sink the successor-less ones), and the colours through an inline
four-store helper; per sprite 9c, 98, colour 60, (18, colour 40 | colour 40, 18), 1c, 24. Found on a 40-line bench.

## 0x43a6e0 `int Screen1378::Frame()`

Was: NONMATCHING (1685 bytes, 118 differing): this/zero esi/edi swap.
2026-11-18: ~40 more (decl swaps, chained zero stores =/F11, dir -= 1, this-> uses, self/const copies, dummy this tests, hit-test fold, zero-store removals as probes); all stay 118 bytes, pure esi/edi swap. No title block exists here, siblings forms do not apply.
Same size (1685) and identical except register allocation: the original keeps `this` in esi and the shared zero
constant in edi, mine the reverse (118 bytes differ, all esi/edi swaps). Tried: declaration order, dummy `this` uses.
original: FUN_0043a6e0 (Screen1378::Frame: modal loop; returns -1 (back), 1 or 2)
Tried 2026-10-30 night: ~25 variants (local declaration orders, for-loop form, wait=finished/zero local, self pointer, unk2c store hoist, loop test order); all stay 114 insns differ, pure esi/edi swap (orig this=esi, shared zero CSE=edi; ours zero first-use grabs esi).
Tried 2026-11-01 re-pass: ~34 more (volatile zero local for wait/quit/finished, step-while loop with one combined break, quit|finished guard, mouse declared after first call, early Layout, dir if/else, volatile unk2c store, local this copy, early-return tail, decl-order sweeps); all stay 114 insns differ (esi/edi swap only), the structural ones worse; too far for permute.py.
Tried 2026-11-16 (round 23): ~34 more on the weight/define-order rule (extra net-> reads, n reuse, dir as expression, zero-store and loop-test reorders, flag decl order); all 114 insns differ, none better.
2026-12-04 (rung 7): the two `(BYTE*)DAT_0056b0c8 + 0x2df4` MenuManager casts became a typed Z6_MenuView::menu member (118 bytes unchanged); 10 more variants (menu as local/ref, decl order, loop-test order) none better.
2026-12-05 (rung 10): EXACT. The click-on-Start branch had been written with `goto skip` past one shared
`unk2c = 1`; the original sets `unk2c = 1` in each arm as in the keyboard case (VC6 tail-merges the two stores, so
the bytes are the same, but the second `this` use tips the allocator: this -> esi, zero -> edi). Probes: two extra
prologue `this` uses flip it, extra/removed zero uses never do. Plus a wrong sound: hover change plays Play(0).

## LobbyScreen::Draw 0x43b1d0 (exact since 2026-12-23, iteration 321)

Moved unchanged from the comment above the function.

```
// Tried 2026-10-30 night: dropped the sx/sy locals (original reads DAT_0056aea8/ac fresh for each of the 12 products and stores scaleX/Y first, before loading text), net-> reloads instead of a race local (size 4949->5002 vs 5003, but VC6 then adds a push ebp/and esp,-8 frame the original lacks), z=0 volatile register, this volatile, Bal(1) sweeps, volatile net reloads; still differs: original keeps this in ebp, 0 in ebx, frame 0xb8 vs our 0xac, and ~900 insns differ by alignment drift so no variant scored better.
// Tried 2026-11-01 re-pass: sx/sy products read the globals directly in original slot order (54 first), scale stores via locals (fld/fstp as original), `Screen1378* volatile self = this` used for net (lobby race), m_selected and DrawCursor only: 908->696 insns differ (built 5029 vs 5003); still differs: this kept in ebp by the original, frame 0xb8 vs ours, x0 slot shared with colD in the original, ~700 insns drift.
// Pass 2026-11-13: lobby snapshot loop indexed (entries[i], state in a local), session fields reread via DAT_0056b0b8->, status width in a float temp, per-case Print in the button switch, SetScale for the two scale restores (Color white kept): 912 -> 880 insns differ, 4960 -> 5033 bytes (orig 5003); still differs: this in ebp and zero pooled in ebx before the line ctor (original j lives in memory), frame 0xb8 vs 0xa8.
// Pass 2026-12-08 (rung 3): `net->` reloads in the lobby snapshot (no race local: its spill slot is gone), per-element uv/pos stores in source order instead of chained `a.x = b.x = v` (the original copies floats as dword moves and rereads icon fields), sx/sy locals kept: 5033 -> 5019 bytes, 3423 -> 3343 differing, frame 0xac -> 0xa8 (orig 0xb8). Cause of the rest: the original pools zero in ebx (`xor ebx,ebx` before the line ctor, 19 `push ebx`, count/i/EH state stores), keeps text in edi and this in ebp, so it needs 3 more spill slots; ours pushes 32 immediate zeros (about 20 bytes) and spills text. A zero-valued loop counter declared at the top (`int k = 0; ... for (; k < count; ...)`) does pool zero but into edi (text is spilled, size 5009 but 3384 differing, frame 0xac), so not adopted; z=0 locals fold to immediates, `volatile` adds reloads, text via game->text, m_game-> and status-at-top did not move it either.
// Pass 2026-12-08 (probe method, no change): Probe() sweeps (2-25 discarded inline calls at the start, before Lock, before the session rows, before the status switch/buttons, at the end) leave 5019/3343 unchanged (25 before status/buttons only 5015/3319), so the function is not short of inline expansions: the gap is register allocation only. Top-declared `int j = 0` (button loop) pools zero into edi as well (5023/3402; declaration position, char/short type irrelevant), a second `big` local in the lobby block 5028/3371, `big` re-read at the end 5041/3469.
// The session rows follow target-observed order (including the separate 0x133 row), both first-row append calls,
// and all 21 _Grow / 13 _Eos boundaries; register/frame scheduling remains. Evidence:
// ev_d0320ad31102fdbe186138a6333006379715eb281e74b440e51f34d3f4d12b57.
// Pass 2026-12-09 (rung 2, ~40 compiles, no change kept): non-volatile `self = this` alias (folds, byte-identical), text declared inside the BeginScene block / after vf38 (5016/3362, insdiff 1446 -> 1401), game/text/big re-reads per phase, text via game->text, n-local for count, net local, sel/unk2c locals, count=0 at the top, no sx/sy locals, swapped big/text loads: none reaches 5003. `std::string line` moved into the lobby block drops insdiff to 1143 (5011) but removes the original's unconditional ctor/_Tidy at the top, so it is rejected as a structure change. Allocation order in the original is esi=game, edi=text, ebx=pooled zero, ebp=this with this/text/big also stored to home slots; ours spills text and this whenever zero is pooled. Follow-up (~80 compiles total): kept `text` declared inside the BeginScene block (5016/3364, insdiff 1401) and the lobby loop counter `i` declared first in the function and used by `for (; i < count; i++)` (5009/3354, insdiff 1394; the loop now keeps its counter in memory like the original). Raw insdiff hunks past the prologue are mostly zero pooling (original cmp/mov with ebx, ours test/immediate) and this-in-ebp vs ebx; the string append region has the original's call sequence. Still open: ebx zero + ebp this.
// 2026-12-09 (rung 2 continued, ~80 compiles total, merged): text declared inside the BeginScene block, and the lobby loop counter `int i = 0` declared first in the function (the loop is `for (; i < count; i++)`; i lives at [esp+0x20] as in the original loop): 5019 -> 5009 bytes (orig 5003), insdiff 1446 -> 1394, differing 3343 -> 3354. Left: the original keeps a pooled zero in ebx through the first rows (cmp ecx,ebx / push ebx) and this in ebp (ours ebx); the string-append hunks already have the original call sequence.
// 2026-12-09 (iteration 117, rung 2b, ~50 compiles, kept): (1) lobby row message id merged into one Print (`int msg = 0x12f; if (state == 2) { Print(colB); msg = 0x130; } Print(colC, FUN(msg))`: the original has one shared FUN call, size 5009 -> 4972, insdiff 1394 -> 1074); (2) the button switch's last arm is `case 2:` not `default:` (the original tests all three values, 1074 -> 907); (3) `int sel = (j == m_selected)` (original does sete), host test as `!= 0` first; (4) the `int i = 0` top-declared counter dropped again (loop-local `i`: ebx pools zero and ebp holds this as in the original, differing bytes 3172 -> 2895) and `text` loaded right after `big` instead of inside the BeginScene block (2895 -> 2807, prologue now matches the original up to frame size); (5) `Color white(0xffffffff)` (white-store schedule now as original). Result: built 4962 vs 5003, 2806 differing, insdiff --norm 1394 -> 878. No volatile/fence lever needed: m_joined is already volatile and only read once. Tried without gain: ping/pointer-walking forms of the lobby draw loop (e pointer, entries[k].x, int* ping), uv store source order (compiler reschedules), `int j = 0` top-declared, permutations of i/game/big/text declaration order, status int local. Left: frame 0xa4 vs 0xb8 (5 slots), two per-branch tails in case 1 are merged by VC6 here but not in the original, uv/pos store schedule in the draw loop, string rows' ebp/ebx swap.
// 2026-12-13 (iteration 136, rung 3b, ~38 compiles, no change kept): lobby msg as `const char* msg` assigned FUN(0x130)/FUN(0x12f) per arm gives the original's `push imm; jmp shared call` shape and drops the msg hunk (size 4955 -> 4967, gap -48 -> -36) but raises differing bytes 2805 -> 2858 and insdiff 885 -> 933 (frame/alignment drift), so not adopted; per-arm temps in case 1 (host/else Print) unmerge the two tails (4991, gap -12) but push the 1.0 args after FUN unlike the original (original keeps them before FUN yet does not merge the arms: A reads DAT before by, B by before DAT; case 0/2 share their call FUN tail in the original); arm order, case order, by+=0, `(unk2c?..:0)+k`, comma-ternary msg, msg in both arms as int, AppendEos tweaks (Eos(s.len+length) 815 insdiff but 5033 bytes; memcpy for copy 4940/837 but 3130 bytes), uv store reorder (rescheduled): no gain. Left: orig keeps AppendEos text spilled to a home slot with length in esi, total in ebp (ours: text esi, length ebp, total ebx), case 1 arm tails.
// 2026-12-14 (iteration 151, rung 3b, ~22 compiles, no change kept): C4_AppendEos with `total = s.len + length` hoisted above the Xlen check (or above `if (length > 0)`) gives insdiff 885 -> 706 (size 4913, gap -90, differing 3114; above the guard only: 2798 bytes, insdiff 959), because VC6 then drops the text spill and hoists the lea before the compare, which the original does not; `Grow(total = ...)` in the condition and `length != 0` / `length` guards are byte-identical or worse (jbe vs je); Eos(s.len+length) 5008/787/3088; Grow(total)+Eos(s.len+length) 5018/787/3108; `Color col` moved after the pos stores 2796 differing but insdiff 897; col before vf35 4971/3075; pos declared before uv 4967/3085; loop counter k declared outside and icon pointer arithmetic: byte-identical. Left: original ranks length(esi) > total(ebp) > text(spilled) in the string rows while ours gives text esi, length ebp, total ebx (global ebx/ebp allocation); lobby loop keeps big in ebx in the original, ours spills it; case 1 arms differ in DAT/by load order so VC6 does not merge them in the original.
// 2026-12-14 (iteration 161, rung 3b, ~32 compiles): C4_AppendEos without the `total` local (`Grow(s.len + length, false)` and `Eos(s.len + length)`, like std::string::append): built 4955 -> 5008 bytes (orig 5003, gap -48 -> +5), insdiff --norm 885 -> 787, differing bytes 2805 -> 3088 (alignment drift). Tried without gain: swapped host arms, folded id forms in case 1 (VC6 canonicalises), per-arm `const char* msg` (4967/933 again), title-print operand commutes (folded), `length != 0`/`>=`/`npos - length` guards, memcpy copy, AppendInline without total (5009/855), colD inline (5021/918). Left: ours holds colD in ebx across the lobby draw loop and spills big (orig big in ebx, colD read per use); case 1 arms merge their FUN tail (orig: host arm shares it with case 2, other arm and case 0 keep own).
// 2026-12-15 (iteration 245, ~40 compiles): (1) `char buf[32]` (was 16): the original's itoa buffer starts at bottom+0x98 and the 16 bytes above it (0xa8..0xb8) are never addressed, so it is one 32-byte buffer: frame 0xa4 -> 0xb4 (orig 0xb8), EH states 1-3 (white, uv, pos) now at the original's frame offsets (-0x30 / -0x70 / -0x50); bytes unchanged (5008 / 3088). (2) Button loop in the sibling screens' idiom (`int selected = (j == m_selected); Color col; if (selected) ... else ...`, as in the exact menus of unk_43c590 / unk_43f9e0 / unk_4266c0 / unk_43d770 / unk_427600 / unk_4295c0): the sel/col block is now the original instruction for instruction (xor/sete/cmp eax,ebx, state 5 store between): 5008 -> 5015 bytes, insdiff --norm changed lines 787 -> 778, differing 3088 -> 3101. Left: the last 4 frame bytes come from slot sharing: the original's lobby `Color col` has its own slot (bottom+0x50) and hh shares rowTop's (0x30), ours col shares rowTop and hh colD (0x34), because ours keeps colD in ebx through the lobby loop where the original keeps big in ebx (loaded once after Unlock, through the loop and the session rows). Probes: without the trailing big->SetScale big gets a register in the loop (its function-long live range is what loses); with colD inlined ebx takes the pooled 0xffffffff instead, not big. Not kept: two-level append as <xstring> (`C4_AppendN(line, text, length(text))` with `if (0 < length && Grow(total = len + length, false)) { copy; Eos(total); }`): the original's lea/push-total shape but 4955 B / 885 / 2805 (= the 12-13 total form; total takes ebx and big is spilled, where the original spills text with length esi, total ebp, big ebx); per-arm `const char* msg` on this base 5024 / 897; case 1 as one Print with a `?:` of the two GetText calls 5036 / 802 (merges the call); ly before SetColor / scale stores before ly 3120 / 3104; m_game-> for game (identical).
// 2026-12-17 (iteration 253, ~30 compiles): 5015 -> 5017 B (orig 5003), insdiff --norm 778 -> 757, differing 3101 -> 3097. Kept: (1) the uv stores in the original's order uv[0], uv[2], uv[1], uv[3] (its dword moves go to +0x54/+0x58, +0x64/+0x68, +0x5c/+0x60, +0x6c/+0x70 in that order); (2) the pos corners as chained assignments (`pos[0].x = pos[3].x = x0; pos[0].y = pos[1].y = ly; pos[1].x = pos[2].x = x1 + x0; pos[2].y = pos[3].y = hh + ly;`): the original stores pos[3].x before pos[0].x, pos[1].y before pos[0].y and uses fst/fstp pairs for the sums; with (1) the whole uv/pos/DrawQuad block is the original's instruction for instruction (only the col slot offset differs). Measured, not kept: per-arm `const char* state` for the lobby status column (`state = GetText(0x130)` / `GetText(0x12f)`, Print after the if): the lobby loop is then the original's shape (push imm; jmp; shared GetText call before the 1.0 pushes) except ebx = big, but the button loop then keeps j in ebx with no pooled zero (5034 B, 3378 differing, --norm 790); `int msg` + a separate `const char* state = GetText(msg)` (5017 / 3098 / 755, byte-neutral); text->SetColorObj(Color(DAT_00508bfc)) for the title colour (sibling idiom; rotates esi/edi/ebp from the prologue: 5021 / 3005 / 804); <xstring> two-level append (C4_AppendN with `Grow(total = len + length)` / `Eos(total)`, the original's lea/push-total rows) on this base 4962 / 2804 / 876 (total takes ebx); dropping the trailing big->SetScale 5025 / 3443; scale stores through game->rankText with big declared later (identical). Frame map (bottom-relative): orig line 0x00, colE/ly/i 0x10, colF 0x14, colD 0x18 (row text/total later), x0 0x1c, rowH 0x20, rowBot/button col 0x24, this 0x28, text 0x2c, rowTop/hh 0x30, string allocator temp 0x34, big 0x38, colC 0x3c, lineH 0x40, colA 0x44, colB 0x48, rowY 0x4c, lobby col 0x50, uv 0x54, pos 0x74, white 0x94, buf 0x98; ours this 0x14, big 0x18, colF 0x20, rowTop/lobby col 0x2c, colD/hh 0x34, text 0x4c, uv 0x50. The one decision left is still ebx in the lobby loop and the rows (orig big, ours colD / the row totals).
// 2026-12-19 (iteration 274, ~6 compiles, nothing kept): sizegap: the +14 is not one block. The big hunks are re-alignments (the
// second session row's `": "` append, -136 / +116 / +19, the original's `lea ebp,[len+length]` total pushed to both _Grow and _Eos), the
// button case-1 tails (-51 / +16 / +9: the original keeps the two arms' Print tails apart) and the title Print's argument block (+12: the
// two coordinate products and the device load scheduled in another order). The extra 4-byte local is still the slot sharing
// of iteration 253 (frame 0xb4 vs 0xb8). Status case 1 as `if (m_joined) { if (host == 0) 0x11e else 0x11d } else 0x122` gives the
// original's arm layout (0x11e, 0x11d, 0x122 push/jmp blocks; raw insdiff 1767 -> 1765, 5017 / 3097 unchanged): an arm-order change
// without an exact sibling, not kept.
// 2026-12-22 (iteration 304): the status text centred through one local x: insdiff --norm output 1212 -> 1178 lines. Traced, not kept: c2 merges the ends of two
// jumps to one label only from 21 bytes on; with the text id in a local before each case 1 Print call the host arm and case 2 share 21 bytes and the client
// arm stays apart, as in the original (now host and client merge at 22). That is a one-use local, and with it, or with the status arms in the
// original's order (iteration 274), the output is longer (1192 / 1189 lines). The larger size gap comes from code before the status switch.
// 2026-12-23 (iteration 314): 5026 / 3104 -> 4973 / 2932 (original 5003), raw insdiff 1768 -> 1362 lines, --norm
// 738 -> 836 (register names only: with registers masked the changed lines go 308 -> 306; `total` takes ebx where the
// original has ebp and big in ebx). Block table: rows +6 x8 gone; left is the button case 1, where our host / client
// Print tails merge (-36) and the original's do not. With `int id = 0x7d + (unk2c ? 0xb2 : 0);` / `int id = 0x17 +
// (unk2c ? 0x118 : 0);` before the two Print calls the switch is the original's (5007 / 2946, raw 1367); not kept,
// one-use locals (the exact spelling `int id = ?:` in unk_4856e0 has two uses). Real std::string in place of the C4_*
// stand-ins needs a caller size of 1895-1917 (ours 2603) for the original's call set (inlsim): 5144, not viable.
// 2026-12-23 (iteration 318): 4973 / 2932 -> 4985 / 2422 (original 5003), raw insdiff 1360 -> 782 changed lines. (1) The lobby
// state text is chosen per arm (`const char* state`): loop setup and the lobby loop now have the original's size (they were
// +6 / +17). (2) The title and the third button use the screen's named constants (LL_TitleX / LL_TitleY / LL_BackY).
// Blocks, built - original bytes: session rows +1 -2 +3 +3 +3 +4 +11 (register choice), status -7, button loop -34 (the host /
// client Print tails still merge; the `int id` lead above gives 5019 / 2434 on this file, not exact, not kept), all else 0.
// Previous lines of the replaced code: commit 66df2da8.
// x87check --sym: 13 events differ, all from the tool's esp tracking; the float operations are the original's.
```

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

std::string stand-ins (all retired since):

```
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
```

include/lobby_screen.h, MenuScreen::HitTest (in `#if 0` since):

```
// fakematch: 2026-12-15 (iteration 227): phantom (MenuScreen::HitTest 0x438f90) kept (to be replaced by a real residue): removing it flips FUN_004a2440 (declaration-count effect, winmain.cpp includes this header); SlotMenu\'s is gone.
```

## Notes moved from the source (2027-01-01)

### g_menuTitleColor 0x508bfc

```text
These three are TextColors::title / item / selected (include/text_colors.h). LobbyScreen::Draw stands on the limit of
VC6's inline budget: read as `.value` of the class members its caller size is 2629 instead of 2623 nodes and one _Eos
is expanded too many.
```

### LobbyScreen::Frame 0x43a6e0

```text
The lobby loop. Rows: 0 options, 1 start (host) / ready (client), 2 leave. Returns -1 when the player left or the session is
gone, 1 when the race starts, 2 when the session does not allow the player's current car.
readySent = 1 stands in each arm of the click-on-Start branch (no shared `goto skip`): the extra `this` use keeps this
in esi, zero in edi.
History: analysis/history/lobby_screen.md
```

### LobbyScreen::Draw 0x43b1d0

```text
The members LobbyScreen::Draw reads through accessors. A member read through an inlined accessor is a register web of
its own and takes no turn of the eax / ecx / edx rotor; the original's scratch registers behind each of these reads
show it. They also count as call sites for the inliner, which decides where std::string's _Eos is expanded (see the
comment of Draw).
The start button's text id: 0x12f once the start / ready message was sent.
```

### LobbyScreen::Draw 0x43b1d0

```text
What makes it match: the accessors above, std::string itself, the status switch reading GetStatus() into a local
before `status = 0`, ReadyText(), SetColorObj with `selected ? :` for the title and button colours, and m_game read
each time. The inliner's budget is 2 x the caller's nodes: this many call sites need 2610 to 2623 nodes and the
function has 2623 (one more and the cars row's `": "` expands _Eos).
Draws the joined players (a snapshot of NetRace::m_players taken under the lock: name, flag, car once the player's state
is 2, ping), the session settings of g_netSession, the connection status (GetStatus -1 / 0 / 1; for 1: host, client or not
joined) and the three buttons. Game::ConfirmExit calls it with 1 to draw the lobby under its question box; only then is Present left out.
History: analysis/history/lobby_screen.md
```
