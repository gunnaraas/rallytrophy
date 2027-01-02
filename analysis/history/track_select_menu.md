# Attempt history: src/track_select_menu.cpp (formerly src/unk_441370.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x442b20 `void TrackSelectMenu::LoadRallyData()`

Was: Typed C++ (replaces the PE transcription): built 2395 = original, 2 differing bytes. Left: the two inline AssignC
terminator stores (TD_Str, recordSpeed else-branch and recordTopSpeed) are `[eax+ebx*1]` where the original has
`[ebx+eax*1]` (base/index swap, a register-class effect; source operand order never changes it).
2026-12-04 (loop, rung 3): the speed division is now `float speed = info->length[k]; speed /= time * TD_MsPerHour;`
(plain-copy float local then `/=`: original's fld length / fild / fmul / fdivp; 2393 -> 2395, 2 bytes differ).
2026-12-04 (loop, rung 5): permute.py ~65 min (6 seeds, ~240 rounds x ~30 variants), reorder.py on the body (exhausted) and ~24 AssignC body forms (int/size_t/const n, early return, ok bool, local p, AssignN(s, n) helper plain/forceinline/swapped, `len + ptr`, `n + ptr` end pointer, `i = len = n`): all still 2 bytes, nothing better.
2026-12-04 (rung 6): real std::string::assign for both sites (calls _Eos out of line: 2392 bytes, 366 differ); ~15 more terminator forms (`(len = n)[ptr]`, `*((len = n) + ptr)`, unsigned/int pointer arithmetic, `&ptr[n]`, `ptr += n`): still the same 2 bytes.
Also tried: len local, ms local, double promotion, `TD_MsPerHour * time`, `(float)` casts, `* 1.0f` (same 2 bytes or
worse), and ~20 terminator forms (`len = n; ptr[n]`, `n[ptr]`, `*(ptr+len)`, local `d`/`e` pointers, `ptr[e]`; and `traits::assign(ptr[len = n], char())`, `len = n; ptr[len]`, `*(n + ptr)`, `(n + ptr)[0]`, `end[n]`): no change. Per rally: re-reads data/tracks/track<n>/data/info.ini and fills
the per-stage texts (length "N.N", record time with " (speed unit)", speed, top speed text, record car class).
2026-12-04 (loop rung 7): ~18 more AssignC/call-site forms (statement order, pointer/cast forms, len views, reference locals) plus VC6's own `char_traits<char>::assign(ptr[len = n], char())` terminator: all stay at 2 (n in ebx, ptr in eax; the original encodes [ebx+eax], we get [eax+ebx]).
2026-12-04 (rung 10): exact. The NOTES "Base/index order" rule (base = the value defined later) applies: the original's `[n+ptr]` needs the pointer defined BEFORE the strlen. Diagnostic `char* p = ptr;` ahead of the strlen flipped the order; a dead `char* dst = 0;` ahead of `n`, then `dst = ptr` after Grow, gives the original bytes with no extra code (TD_Str::AssignC). Declaration order alone (`char* p; unsigned n = ...`) does not. Ruled out on the way: copy()'s return value as the pointer (load goes to edi first, 12 lines), direct memcpy (no CSE, 114), the real std::string::assign with _Eos expanded (same [eax+ebx] as the twin), a shared function-level n (64), nested Eos/AssignN helpers, integer-typed address forms.

## 0x443790 `int TrackSelectMenu::Run()`

2026-12-04 (rung 6): EXACT via a float* pair over scaleX/scaleY (fakematch in the name-print block); earlier history below.
2026-12-04 (rung 5, ~45 compiles + 20 permuter rounds): oldY-first loads give ecx=X/eax=Y (stack slots 0x64/0x68 swap too: 4 insns); declared-then-assigned, ny-first, colour store at 5 positions, restore order swapped, in-place `x * 0.85f` forms: none below the current 4 bytes; permuter stayed at (1, 4).
2026-12-03: float& aliases for scaleX/scaleY (37 bytes), oldY-first with grouped stores (8), mixed-order products (19), ny declared before oldY read (4): no gain.
2026-11-18 iteration 16: (a) all six buf sites + TSE_StrCp as REAL std::string members on a derived class, trailing Bal(1) 5..14: exact size, same 4 bytes (partial conversions 8). (b) `TSE_Scale old = *(TSE_Scale*)&text->scaleX` (one 8-byte struct copy) gives the original y-then-x load pair only with plain `old.x * 0.85f` products (fmul placement then wrong) and always 5292 bytes (struct takes another slot; declaration position irrelevant): 206-243 bytes. (c) forceinline helpers taking (text->scaleX, text->scaleY) as float args: loads stay x-then-y (4 bytes; 69 with Print folded in), float& out-params 3000+. The saved pair is two scalar floats.
2026-11-18 r3: ~18 more on the scaleX/scaleY load order (ny-before-nx, grouped/swapped stores, double oldX/oldY/products, int copy for restore, oldY-first): none below the current 4 bytes; int-copy restore and double oldY change size.
2026-11-18 r2: `double yd = TSE_LISTY * sy; float y = (float)yd;` fixes the esi/ebp reload hunk (raw 6 -> 2). Remaining: scaleX/scaleY load order; double/accumulator/const-first forms of nx/ny all worse (4-10).
2026-11-18: ~25 more compiles, none below 6 raw lines (3 insns): int-typed oldX/oldY views (+560 lines, size shifts), HudPoint struct copy (+300), oldY-first (12), y init commuted/split/temp, sel-before-x, i hoist, text/this touch after DrawRallyV: no change on the esi/ebp reload order or eax/ecx order.
2026-11-16 round 11: inline getters for scaleX/scaleY, earlier oldY reads, a refetch of text through a helper after DrawRallyV and accumulator/commuted y forms: none below 3 insns.
2026-11-16 (F8, ~140 variants): `float ny = 0.85f; ny *= oldY;` (accumulator, constant first) 4 -> 3 insns (10 -> 8 bytes; fixes the lea-after-fmul hunk). No gain: accumulator/const-first forms of nx, LISTY y, NAMEX/NAMEY (b1-b3 add 4 bytes), read-both-first orders, y hoisted before DrawRallyV/DrawTrackBook. Left: esi/ebp reload order after DrawRallyV, eax/ecx order of scaleX/scaleY loads.
2026-11-16 (F2): still 4 insns / 10 bytes. Tried oldY-first/oldX-first read orders (7-27 insns), colour-first/last, m_selected cached, y/i hoists, cond swap, text alias after DrawRallyV, tools/reorder.py (49 orders): none beat 4 insns.
2026-11-15 (reg_D, ~100 compiles): colour store hoisted above the scale reads and nx/ny written as `float nx = oldX; nx *= 0.85f;` (oldX block first, then oldY): 8 -> 4 insns (36 -> 10 bytes). Left: scaleX/scaleY load order, one lea slot, and the esi/ebp reload order after the DrawRallyV call; loop-head forms (y order, i forms, cond order) do not move it.
2026-11-14 (r11): 19 more orderings of the name-print colour/scaleX/scaleY block (local col, nx/ny order, *=, 0.85f*x): none beat 8 insns / 36 bytes; compiler hoists the colour store regardless of source position.
2026-11-13 (idiom/calls/sizegap): 95 -> 8 insns differ, size gap closed (5296/5296). inline_depth(2) lets the by-value copy's
name/description expand (TSE_StrCp: hand copy ctor = alloc byte, Tidy(false), Assign(o, 0, npos)); DrawSelector's `selected`
param is int (the `and edx,0xff` promote). Left: lea operand order in the five TSE_Str::Append sites ([len+n] vs [n+len],
no source form flips it) and the name-print block (original stores text->color after the scaleX store; we hoist it).
2026-11-12 (sizegap.py): item colour and (1, 1) scale assigned in both arms of `if (selected)` (plain bool),
colour stored, then `std::string buf` declared: 387 -> 95 insns differ. Whole remaining size gap (-45 bytes) is the
DrawRally copy below.
2026-11-12 (calls.py): the real gap is the by-value DrawRally copy. The original expands the name and description
copies inline (_Tidy + assign each) and calls the out-of-line copy ctor for the seven arrays; ours calls the copy
ctor out of line for all nine. A std::string subclass with an inline (even __forceinline) assign-copy ctor stays out
of line, so the inline budget is spent; sx/sy slot order (slotmap.py) is unaffected by declaration or reference probes.
Tried 2026-10-30 night: 17 declaration-order/placement variants of text/sx/sy/hi/lo/first/wait/picked, volatile text, dead volatile pad local; none changed the 432 differing insns (text/tmp slots 0x38/0x3c stay swapped, frame 4 bytes short); cause still unfound.
Tried 2026-11-01: 20 more variants (selected as volatile bool: 432->410 insns, kept since the original spills it as a byte via sete; no change from address-taken/byte-store forms, `one` at function/loop scope or before the for, named int iw/ih, text declared earlier/later/volatile); `one` still lands at 0xd4 not 0x74, slots 0x38/0x3c and frame 0x100 vs 0x104 still differ, so everything after shifts.
Same instruction sequence in all parts (5268 vs 5277 bytes) except register/frame-slot choices: the original keeps
sx/sy/hi/`one` in other frame slots (frame 0x104, mine 0x100) and holds the constant 0 in edi only from the row loop
on, while mine hoists `xor edi,edi` to the start of the draw block. Inline budget reproduced with TSE_Str (hand-expanded
assign/append) and TSE_RallyInfo (out-of-line string-array copies). original: FUN_00443790 (Run; the 4 rows go
through the jump table at 0x444c30, the rally goes to DrawRally by value).

## 0x445870 `void TrackSelectMenu::DrawRally(RallyInfo info)`

2026-12-04 rung 0: fixed relocation targets (2 sites: const * scale order)
original: FUN_00445870 (RallyInfo by value, destroyed by the callee: ret 0x5e8)

## 0x445c90 `void TrackSelectMenu::DrawTrackBook()`

2026-12-04 rung 0: fixed relocation targets (2 sites: const * scale order)
Exact 434-byte match / 26 relocations. The separate right/bottom temporaries and GPR bit copies preserve the target's
shared-coordinate stores; the UV assignments follow the target's store sequence (Evidence: ev_d75f1466e03adee2022eecff0abdd168bae0f3e3d71c762a1d5c090fe91daef3).
original: FUN_00445c90 (the track-book background quad)

## 0x4418d0 `TrackSelectMenu::Setup`

4714 vs 4683 bytes; the call sequence, EH state numbering and frame size (0x150) match. Left: the original keeps the
rally index in ebp and the RallyInfo pointer in esi (mine swaps them, so ebp is pushed lazily), and some frame slots
and store schedules follow from that. original: FUN_004418d0 (vtable slot 1, ret 4)
Tried 2026-10-30 night: 26 variants (info/r declaration order and position, while/pointer/hoisted-count loops, r1 and r10 temps, volatile start value, const pointers); none moved r into ebp/esi swap (best stays 306 insns); the allocator ranks r above info and the original also pushes ebp function-wide, cause unknown.
Tried 2026-11-01 re-pass: 24 more (register keyword, all info-> as rally[r]. in whole/k-loop/tail, info decl position, r1 temp, count local, while loop, volatile zero start, ip++ cursor, ++r); all 306-534 insns, none flips the r/info ebp/esi assignment (r also lives in the original in ebp from the xor before the loop).
Pass 2 2026-11-13: TC_ASSIGN_PLUS passes the TC_Plus temporary straight to AssignT (original reuses the returned eax, no extra lea): 4716 -> 4672 bytes, 3062 -> 2932 differing, normalised diff 500 -> 86; left: r spill/head reload (frame 0x14c vs 0x150) and k in ebx/pointer in ebp instead of k in memory/pointer in ebx.
Pass 1 2026-11-13: `r == 0` in the k loop became `info == rally` (r no longer outranks info, so ebp=r/esi=info as in the original; differing bytes 3415 -> 3062, normalised insn diff 977 -> 500); left: r is not spilled/reloaded at the loop head, k loop keeps k in ebx not memory, frame 0x14c vs 0x150. ~50 variants incl. bool first, r10 hoists, k/ns locals: none better.
Iteration 80 (2026-12-08): size gap closed, 4672 -> 4683: the counter step is `r1 = r + 1` (shared with the _itoa argument, kept in a slot) and `r = r1` at the end of the body instead of r++; 2932 -> 2468 differing bytes. Left: original has r in ebp (xor ebp,ebp before the loop, reloaded at the top) and info in esi, mine swaps them (r1 adds weight to r); frame 0x14c vs 0x150, ebp pushed lazily. ~58 variants: info/r/r1 declaration order and position, while/do-while, ri copy, r1 in name/desc/k-loop (all three flip r to ebp but r1 then takes esi), stageBase hoist, rally[r] forms, r=r1 placement: none better. NOT MERGED (merge review 2026-12-08): `r = r1` at the loop end is a duplicate-variable step, steering in a non-exact function; recorded as a lead for when the rest matches.
Iteration 99 rung 2 (2026-12-09): size gap closed 4672 -> 4683 and insdiff --norm 72 -> 0 (differing bytes 2932 -> 48, all [esp+X] slot numbers): the time text digits as named locals `int d = t / 10 % 10; int cs = t & 1;` (t then lands in ebp and the string pointer in ebx like the original, which also frees the `r == 0` test: the k==5 check is back to `r == 0`). Left: the original keeps t/d digit temps in slots 0x20/0x24 (below k), mine puts d and cs in the shared slot area; ~100 compiles + 2026-12-09 /FAs pass (~25 more: own `{}` block around the appends, cs in its own block, cs/d order and declaration before t, unsigned types, t = cs): /FAs shows cs shares slot -308 with the inline string-length temp n$62957 and amount1 while the original has two separate slots at -332/-328 above k (k at -324, ours -328); d is register-only. No variant moves cs; scopes of d/cs (function, r loop, k loop), order, char/const types, t &= 1, r1 forms, reference to the time string (worse).
Iteration 100 (2026-12-09): EXACT (48 -> 0 differing bytes, 1 compile). A per-slot access list (original vs ours, by esp depth) showed the cs slot also holds type1/type2 in the original but amount1 in ours; one type/amount pair for both surfaces swaps them and the whole frame falls into place.

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

std::string stand-ins (all retired since):

```
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
```

TrackSelectMenu::DrawTrackBook 0x445c90:

```
// The separate right/bottom temporaries and GPR bit copies preserve the target's shared-coordinate stores; the UV
// assignments follow the target's store sequence.
```

DrawTrackBook:

```
// fakematch: 2026-12-24 (iteration 341): pos[2].x and pos[3].y are stored as the dword of a float variable. Best natural form: plain floats,
// `pos[2].x = pos[1].x = right;` (422 of 434 bytes, 140 differ); reference parameters, Vec2 corners and a corner helper are no closer.
```

DrawTrackBook, the corners:

```
    float right = (kBookX + 512.0f) * g_screenScale.x;
    pos[1].x = right;
    *(DWORD*)&pos[2].x = *(DWORD*)&right;
    pos[1].y = g_screenScale.y * kBookY;
    float bottom = (kBookY + 256.0f) * g_screenScale.y;
    pos[2].y = bottom;
    *(DWORD*)&pos[3].y = *(DWORD*)&bottom;
    pos[3].x = g_screenScale.x * kBookX;
```

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
// The records table inside the game object (Game+0x5c30).
// 2026-12-15 (iteration 241): was `inline RecordTable* TD_Records(MenuGame* game) { return &((GameView*)game)->records; } // GameView (unk_481390.h) names the record table`
// (interim view cast: MenuGame is a view of the Game; Game::records).
// 2026-12-16 (iteration 248): MenuGame is Game: the interim view cast is gone (was `&((Game*)game)->records`).
inline RecordTable* TD_Records(Game* game) { return &game->records; }
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
            double d = km;
// ----
            double yd = kFirstRowY * sy;
```

## 2026-12-28 (iteration 369): Vec2's free copy (analysis/history/headers.md)

Run 0x443790: the macro TSE_WARP (do / while (0)) is gone, `y` is computed without a second local. Exact at about 3450 to 3785 caller nodes, 3839 plain (520 lines). StartSlide (tagged, three uses)
gives 3764. Also exact: the same without slideDir set in it, and the centre of the selected item as two MenuScreen members. Not: a free function for the slide
(520, 771), a clamp function (538), whole Color / Vec2 locals per row (679 to 1015).

## Notes moved from the source (2027-01-01)

TrackSelectMenu::Setup 0x4418d0

Loads the texts, the ini file and the pictures of every rally. The length of stage 6 of rally 1 is fixed at 4.8 km. The last
digit of the time is t & 1, not t % 10: a slip of the original.
Matches with one `type`/`amount` pair reused for both surfaces: VC6 packs frame slots per variable, and separate
type2/amount2 locals put type in the $T-temp slot and amount next to the time digit (original: the reverse).
Original: vtable slot 1, ret 4.

TrackSelectMenu::LoadRallyData 0x442b20

Exact with std::string: the unit option is read through UseImperialUnits (as in ServiceMenu::Init), whose three inline results give the symbols that
the operand order of the last two terminator stores needs.
Per rally: re-reads
data/tracks/track<n>/data/info.ini and fills the per-stage texts (length, record time, speeds, car class).

TrackSelectMenu::StartSlide

Turns the running slide round: the time that is left becomes the time that has passed.
fakematch: 2026-12-28 (iteration 369): ours, three uses, all in Run: written out there, the function has 70 nodes too many for the original's inline choices.

TrackSelectMenu::Run 0x443790 (scale)

Through the font's accessors. scaleX/scaleY are adjacent floats: reading them through a pointer pair also gave the
original's scaleY-then-scaleX load order and slot layout (member reads in either order do not).

## TrackSelectMenu::Run 0x443790, 2027-01-01

StartSlide written out: 1815 differing bytes, the same with all single statements without braces (3775 nodes). Without `one`, or with one
assignment of it: 1404 to 3570, with StartSlide and without.

## TrackSelectMenu::Run 0x443790, 2027-01-02 (tag kept)

StartSlide written out has 3833 nodes; it needs 3739 or less. Of 23 plain changes the title color without a temporary saves most (25) but is other code; four together give 3785.

## TrackSelectMenu::Run 0x443790, 2027-01-02: tag gone

StartSlide (a member of ours, tagged) is written out at its three uses. Exact with SetScaleX(oldX * 0.85f) and SetScaleY(oldY * 0.85f) in place of SetScale(..): one more small call site at the end moves the
window of the inline decisions over the node count of the function. The later lines set oldX and oldY with the same two members.
