# Attempt history: src/car_select_menu.cpp (formerly src/unk_420490.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4242a0 `int StageScreen::Fun_004242a0(int car)`

2026-12-04: exact once tools/objcmp.py accepted a pointer table followed by a byte index table. Before: body identical (35 bytes); match.py could not compare the 21-byte index table + 2-entry jump table that follow (not a pure pointer table)
2026-12-03 size-gap check: insdiff --norm shows all 35 body bytes identical; the 30-byte surplus is only the switch index/jump tables the compiler emits after the function (original has them too, outside its 35), so no source change can close it.

## 0x4204f0 `ScenePoint BodyAxis::PointVel(const ScenePoint& point)`

2026-12-03: exact once CrossAsm takes the result pointer first (inline params get slots in declaration order; the
first one reuses the dead `point` arg slot [ebp+0xc]). Before: 163/163 with those two arg-slot stores swapped.
2026-12-03: returns ScenePoint by value (dtor class -> dead [ebp-8]=0 flag), rel = point; rel -= pos; 161/163 -> 163/163, 161 -> 4 bytes; ~25 variants of declaration/pointer-local order for the CrossAsm args did not swap the two arg-slot stores.

## 0x421d00 `void StageScreen::Free()`

Was: NONMATCHING, built 284 vs orig 298 bytes: original keeps a zero in ebp for every null compare/store (cmp reg,ebp) and the loop count on the stack; tried cached/uncached entries pointer, slot-pointer walk
2026-12-06 (rung 10): exact. The "redundant inner check" is the null check of a plain `delete holder` (the holder
destructor 0x4a86d0 is out of line), and a null h0 skips the whole entry: h1 is freed inside the `if (e->h0)` block
(the je targeted the loop increment). Each holder member is read through e->/the member, not cached.
Old history:
2026-12-04: indexed for (i < count) loop with Holder2** s = &entries[i].h0 (s[0], s[1]) gives the zero in ebp + stack count: kept at 294 bytes / 170 differing (was 284 / 245). Left: the original keeps the redundant inner `h != 0` check (je after `h == 0` goes to the redundant check instead of straight to the Holder1 part). Delete-and-null helpers, `int zero`/`none` locals (constant-folded), extra zero stores, split/goto/h2 copies of the second `if (h != 0)` all left it at 170 bytes (check folded) or worse. An `s[0] != 0` re-read for the inner check reaches 298 bytes / 1 differing but is steering only (not kept); an inline FreeHolder(Holder2*/Holder2*&) helper also folds the check. ~45 compiles.

## 0x421e30 `void StageScreen::Start(DWORD mask, int a, int b)`

Was: NONMATCHING (364/364, 36 differing).
2026-12-04 rung 10: exact. The shift loop is a counted `for (k = 0; k < car; k++)` (VC6 makes the down-counter, k=car only inside the guard, so sel stays in edx); the head reads the globals directly with an else-if chain (mode != 3 first).
2026-11-18: LEVER10 F8/F9/F10 (~30 compiles): inline d reads (head order g,sel,d then matches but 368 bytes), g==0?d=..:{d=..;test} head (363 bytes, head insns match, sel still ecx), m temp at join (spills sel, 374-384 bytes), goto/else-if forms: none beat 364 bytes/39.
365 vs 364 bytes, 230 differing bytes. Target assembly Evidence ev_a3f0f27b75ef6e88dbce2684f5a3cd4d41bc5620d3f3edfe7926bc80f165d91f
loads 0x501458 before 0x5014cc and keeps the mask in edx; volatile sequencing, a register sel hint, and their combination
did not improve it.
Tried 2026-10-30 night: cached DAT_00501454 in a local, d==0-first branch order, flipped final compare (42->22); still differs: sel lands in ecx not edx (g loaded into edx, d hoisted above the g test) and the m-path and-tail is not shared; ~25 variants (volatile reads, ternary, load orders, m temp) did not move it.
Tried 2026-10-31 re-pass: ~38 more variants (goto-structured head matching the original's g/d/common/dpath CFG, m-temp for the shared `and`, direct DAT reads, volatile sel/d/mask, re-reading *p in the loop to free eax for the list[n].flag index reload, bit<<=1/+=); all 22 insns or worse (goto forms 40+); head still differs by sel in ecx and the unshared and-tail, loop by edx vs eax reload.
Tried 2026-11-16 (r32): goto/else-if CFG heads, t-local, direct DAT reads, inner-k scope, --k, <<=1, n-temp, reorder.py (exhausted, no change); none beat 22 insns/39 bytes. No string or push_back sites in this function, so those levers do not apply.
2026-12-03: reference local / pointer alias / nested-if head for sel: identical codegen (364/39), no change.
2026-12-04 (rung 6): ~33 compiles: no naked/asm predecessor exists (Free precedes, compiled); Start moved to file end: same 39; g,sel,d vs sel,g,d order, ternary, direct DAT reads, unsigned/!d, loop forms (for/while/<<1/1u<<k): no gain. Nested-if (no goto) form for the char test: 39 -> 36 bytes, 23 insns, 364 bytes. Left: head loads d/sel into edx/ecx not eax/edx, and-tail unshared.

## 0x420db0 `void StageScreen::LoadCars()`

Was: NONMATCHING 3273/3273, 1 differing byte (Weight append `lea eax,[edi+esi]` vs orig `[esi+edi]`).
StagePathText preserves the observed inline/out-of-line boundaries for the directory and info paths; other sites
and the function's full frame/EH schedule still differ.
Tried 2026-10-30 night: fixed itoa/Year/EngineCC/Load/0xd4+0x68 sizes, StagePathText assign/append, per-texture temp strings (412 insns differ); still differs: this/count regs (ebx/edi vs edi/esi), ctor-time EH state placement for dir/path, and the texture-name temp lifetimes.
Tried 2026-11-01 re-pass: Bal(1) x1..8 at start, x1..30 at end, x1/x3 mid (17 variants): start/mid no change; end 10+ only drops 412->363 by suppressing inlines (built 2872 vs orig 3273 bytes, wrong direction); gap is whole-function regalloc (ebx=this/ebp=entry vs edi/esi), not budget.
2026-11-17: e declared up front and set as `e = entries;` just before the main loop (makes e stack-resident like the original; first loop untouched), num[32] (was 36), wire f[] chains split into ascending stores: 165 -> ~80 insns, 3250 -> 3265 bytes (orig 3273). Open: `push 0xd4` for the next new hoisted above the wire stores (InitWireF forceinline helper no help), e/temp slots 0x1c/0x18 vs 0x18/0x14, i=0 / new-pointer reg (ebp vs esi).
2026-12-04 (rung 9, ~330 compiles): 2333 -> 1 byte, size exact (3265 -> 3273). (1) Prologue: `int i = 0; if (i < n) { StageEntry* e = entries; do {...} while (e++, ++i < n); }` after the clearing loop (the original's `cmp n,esi` guard, i=0 rematerialised after new, e stored after the guard and kept on the stack beside the ebp IV); a for loop gives `test` + e merged or the new temp in ebp. (2) path as a real std::string copy of dir (StagePathText(const StagePathText&), allocator from dir as in RefreshUnits): byte temp slots now match. (3) Sprite colour quads written as floats (SetQuad4): VC6 hoists the next `new`'s `push 0xd4` above DWORD stores but not above float stores; SetItem order unk9c, unk98 before the quads. (4) Weight append with std::char_traits<char>::copy (AppendCopy, as LoadScreen::Init's PathText) fixes the ptr+len regs. Left: Weight append `lea eax,[edi+esi]` vs orig `[esi+edi]` (the RefreshUnits/global string-append lea; len+n/n+len, cached len, in-condition _N, npos-check forms, length() all unchanged; real std::string append breaks the size).
2026-12-04 (rung 10, ~1900 compiles for both functions): exact. Every string here is the real std::string (dir/path locals, entry fields through a std::string cast, `=`, `+=`, `dir + "lit"`): no hand twin. VC6's own inline budget then gives the original's mix by itself (assign(const char*, n) expanded with _Grow/_Eos calls, appends as append(s, n) calls except the last one (Weight) expanded, first two operator+ temporaries destroyed by a _Tidy call and the third inline). The unit strings are literals (" Kg", " mm", " ", "Name"; were DAT externs). The one residual byte (operand order of the expanded Weight append's `_Len + _M`) follows the number of c_str() expansions in the function: one more c_str() that emits no code flips it (any string, anywhere before the Weight statements). Not moved by: helper/derived-class wrappers at any site, ballast before the site, literal vs extern, local/reference spellings, append/assign spellings; any inline call AFTER the site changes which members expand (budget is spent from the end of the function backwards).
2026-12-20 (iteration 278, ~45 compiles): the items typed as the real Sprite (UiItem retired: `Sprite* wire = new Sprite`, texture / texture2, unk40.. / unk38 / unk9c.. stores): the inline budget moves (3234 B, the first assign is called); with the quads through Sprite::SetColor (the engine's setter) in the wire block the budget is the original's (3273 B) but the Weight append's `lea [esi+edi]` operand byte flips (1 differing), whatever the SetItem spelling (SetColor / SetQuad4 / with or without the copy local / UiItem body), the ballast c_str()'s position or string (Year / Length / Weight; dir / s0 / size() / length()), unsigned constants, DWORD stores, typedefs before the function (1-3); a second ballast or none moves the budget (3278 / 3242 B); the wire stores in a helper 3166-3317 B. Kept: built through the UiItem view, the members cast to Sprite* (h0 / h1 / carBookNo / carNo are Sprite*).
2026-12-20 (iteration 279, ~50 compiles, nothing kept): the items as the real Sprite again (`Sprite* wire = new Sprite`, texture / texture2, unk38 / unk9c / unk18 / unk1c / unk98, SetItem(Sprite*)). Measured per wire-block colour spelling (Sprite::SetColor vs a float* SetQuad4, one bit per colour): 0 or 1 SetColor 3234 B, 2 -> 3205, 3 -> 3242, 4 -> 3273 / 1 byte (the Weight lea); the SetItem body (SetColor or SetQuad4 for either colour) does not move it; a `float* q = quad` copy in SetQuad4 neither. With the four SetColors: the ballast removed 3242, doubled 3278; two ballasts with three SetColors 3234; typedef probes before the function (1-32) and unused locals in it (1-3): the 1 byte stays (so the lea tie is not the global symbol count); path.data() for the ballast or for any of the three Texture names: 1 byte; `Sprite* wire = e->h0 = new Sprite` (or book) alone 1 byte, both 3242. In the UiItem form the ballast is a pure lea switch (without it 3273 / 1 byte; moved after the Weight block 3242): the Sprite form needs it for the budget and then lacks the lea switch. Lead: a budget-neutral lea switch (something before the Weight site the size of a c_str() expansion that does not spend budget).

## 0x423b90 `void StageScreen::RefreshUnits()`

Was: NONMATCHING 1800/1800, 2 differing bytes (Weight assign _Eos `[eax+edx]` vs orig `[edx+eax]`, Weight " " append `lea [esi+edi]` vs `[edi+esi]`); inline std::string append/assign expansions were approximated with hand twins.
Tried 2026-10-31: Load(path,1,0,0) was already right; dir/path as StagePathText, 2nd char buf[32], pointer loop, if/else per unit (tail-merged), Length/Width AppendCall + Height/Weight std append, float factors (228->132); still differs: local layout (orig order num,path,buf,ini,dir; ours num,buf,ini,path,dir, decl order has no effect) and Weight's inline-vs-call _Eos split.
Tried 2026-11-01: the 8th push_back is the StageInsert template (out-of-line Ucopy/Destroy/SizeCall, StageConstruct for the inlined Ufill with M=1; helper above C_ADD) on a StageIntVec view of m_items: 62->31 insns; still differs: ours spills the first-loop cursor and keeps s in a different slot (ebx taken by end), end/last stores order; volatile-read ra, r=&vec and begin-reload idioms alone did not help.
Tried 2026-11-01 re-pass: 16 more variants (all Append* combos per unit, num/buf order, e=entries+i, volatile count/entries, hoisted unit flag, v fp temp); none beat 132 insns; still differs: ebp/entries load placement in the prologue, EH-state stores (0x1/0x2) one call early, and inline _Eos/Append split in Height/Weight.
2026-11-15: Weight unit as std::string::assign(buf) (inline _Eos, was AssignGrow) + AppendInl for its first append (keeps the later appends' _Eos as calls): 49 -> 16 insns differ, 1799 -> 1800 bytes. Open: ebp/entries load before the n>0 test, lea [n+len] operand order at 3 append sites, [ptr+len] order in the Weight assign.
2026-11-18: entry strings through StageStr (class derived from the real std::string, Grow/Eos/Append out of line, raw len/ptr view; mirrors StagePathText): the AppendStd site after the merged FUN append flips to the original's [esi+edi] order (42 -> 41 bytes, size exact). Not flipped: Height DAT-append site (still [edi+esi]), Weight AppendInl (ours [esi+edi], orig [edi+esi]) and Weight assign eos ([eax+edx] vs [edx+eax]); a combined member (Height or Weight unit inside one inline member, also __forceinline) collapses the function (1488-1518 bytes); AppendInl with len/n order swapped or len cached: no change / +383 bytes; `if (n > 0) { e = entries; ...}` 1808 bytes.
2026-11-18 (sweep 480+ compiles): Height + Weight DAT sites both real append(s) (StageStr::AppendStd) with one trailing Bal(1): 41 -> 35 bytes, size exact (1800). hand AppendInl at either site 41; N=0 or N>=2 breaks size; Weight AppendInl hand + real Height also 41. Entries-after-guard forms (if(n>0) e=entries; ternary init; for-init; nested block) never size-exact (1790/1808, +N steps of 70-100 bytes). Open: ebp/entries load before test, Weight assign eos [eax+edx] vs [edx+eax], Weight DAT lea [esi+edi] vs orig [edi+esi].
2026-11-18 (iter 17, ~110 compiles): Weight assign already real; assign(buf,n)/stdcast same 35, assign(std::string)/assign(str,0,npos) 1677-1880 bytes, hand AssignGrow+inline Eos forms (ptr[len=n], ptr read first, len first) 1802-1803 bytes and flip other hunks; Weight DAT hand twins (AppendInl, len+n/n+len, cached len, cast twin StageTw, AppendCall) with Height real: 40-41 best (AI3 with cached len fixes the Weight lea but flips the Height lea [esi+edi] and adds a ecx/edx reload hunk); both hand 45-46; N=0..4 swept. No form beats 35. Prologue (C) untouched.
2026-12-04 (rung 7, ~20 compiles): the `*(StageStr*)&e->f` casts as members of a file-local StageEntryView (typed a..d after a 0x60 pad; per-iteration view pointer): 35 bytes, unchanged (not kept: it swaps one cast for a padded view). Whole-entry view pointer 36; StageStr as the real StageEntry members (header) breaks StageEntry::StageEntry (251 vs 247); c_str()/size() for the raw len/ptr view 1833 bytes (_Ptr/_Len are private).
2026-12-04 (rung 9, ~1300 compiles incl. 250 permute.py): 35 -> 2 bytes. Prologue: the original loads count before the guard and entries only after it, i.e. `int i = 0; int n = count; if (n <= 0) return; StageEntry* list = entries; do { StageEntry* e = &list[i]; ... } while (++i < n);` (a for loop over list[i] loads list before the test; the 1.00 build has the same code, its only change is Load's two extra arguments). path is a std::string copy of dir (allocator read from dir, not a default-argument temp: StagePathOut(const StagePathText&)), one `int v` shared by the four units (Weight's spill slot). Left: Weight assign eos `[eax+edx]` vs orig `[edx+eax]` and Weight DAT append `lea [esi+edi]` vs `[edi+esi]` (the same STL code gives the orig order at Height); not moved by +=/append/operator= spellings, std::string& locals, hand append/assign twins (cached len, len+n/n+len, 6-14 bytes), decl orders/positions, own vs shared v, dummy locals/temps, loop forms (do/for/goto/if-block), Bal(1) positions (only after the Weight block keeps the size), list[i].d or std::string casts at the Weight/Height sites. idiom.py: the original order also comes from `labels[i].text += ...` in the matched PlayerNameMenu ctor (real std::string member).
2026-12-04 (loop, iteration 27): LoadCars' traits-copy append (StageStr::AppendCopy, len+n and n+len) at the Weight DAT site: same 2 bytes, identical hunks; at both DAT sites: 1801 bytes, 389 differ.
2026-12-04 (rung 10): exact. All four units are the same real std::string code (dir/path real locals too): written plainly (`e->a = buf; e->a += ...`) VC6 already produces the original's progression by itself (Length/Width appends as append(s, n) calls, Height/Weight appends expanded, _Eos expanded only in the Weight assign); the hand twins (StageStr, StagePathText/StagePathOut) were hiding that and caused both residual bytes (a twin for dir/path or for Length/Width flips the Weight operand orders). Plain statements + 1 trailing ballast call expand _Eos in the Height assign too, + 2 in neither; routing assign/append through the two one-line helpers below (any unit, all units, or a derived-class wrapper) with 1 ballast call gives exactly the original. Ballast with an argument (Bal(1)) and without (void E0()) are not equivalent when there are two of them; c_str() discards, literal vs extern " ", `.assign/.append` vs `=`/`+=` make no difference here.

## 0x422fc0 `void StageScreen::LoadLayout()`

Matched 2026-11-20 with the vector view of its twin TrackSelectMenu::BuildRects 0x4451c0 (found by tools/twins.py):
PushBack for sites 1-7, PushBackExpanded for the 8th, three rect locals. Earlier attempts kept below.
2026-11-18: F9/lever10 pass (~35 compiles, all 11 B / 1700 or worse): direct sv->end = s + n / &s[n] / n+s / s+=n / (int)n / n cached again / e named twice / (char*) arith / m_items.end path / store through (int**) alias: n still lands in ecx (31 B when no named e). End-first-then-last reorders 26..324 B.
original: FUN_00422fc0. Loads the 8 hit-test rectangles from data/menu/carmenu.ini.
Tried 2026-10-30 night: three UIRect* locals (sites 5 and 6 use their own, as in the original) cut 158->62 insns; still differs: the 8th push_back is an inlined insert(end(),1,x) whose end() load is scheduled before the rect spill in the original, ours after (std::vector inline expansion; insert/end()/volatile/temp variants did not help).
2026-11-12: 8th site grow arm hand-expanded in the function body, end stored before last (62 -> 3 insns differ, 1700 bytes; only an eax/ecx swap around the end store remains).
2026-11-16 inline-budget pass: twin-class (declared-only insert) for every subset of sites 1-7 with a real 8th push_back: best 33 insns (m096), never < the hand-expanded 8th site (3 insns); the original expands Ucopy/Destroy out of line with no size() before new, a shape no R gives. end-store variants (&s[n], (int)n, cast store) keep 3.
Tried 2026-10-31: one or two discarded Bal(1) at every statement position (no change at 5..19, worse 78/155 after the last site; only the 8th push_back inlines in both, so the count is already right); 8th site as block temp / push_back(ra = new) / own rb or rc local all worse (62 -> 70..84).
2026-11-16 inline-helper pass (18 variants): SetEnd/SetLast/SetFirst static inline helpers (void, returning, by-value-pointer, in every order) for the end/last/first stores: the end store still sinks past mov ecx,this (3 insns, unchanged); helpers that compute s+n inside or on last/first worsen to 4..45 insns.

## 0x423670 `void StageScreen::DrawPhoto(StageEntry* e, int flag)`

Was: NONMATCHING: bytes match, but the quad right/bottom sums load the wrong global first (built fld 14e4; fadd 1488 (and 14e0 vs 148c), original the reverse). 2026-12-04 rung 0: fixed the 56aea8/56aeac operand swaps (x*scale); sums: source order, temps, distribution, double casts, extern order do not change the operand order; local + += does (0 findings) but shifts the schedule of the second sum (DIFF: fmul before the lea/push), tried compound *=, hoisting, reusing one local.
2026-12-04 rung 10: exact, 0 reloccheck findings: the widths/heights (0x4e14e0 256.0, 0x4e14e4 417.0, 0x4e14e8 512.0) are float literals, pooled __real constants shared with unk_4303e0; a literal is loaded second, so `left + 417.0f`.
original: FUN_00423670 (thiscall, ret 8). Draws the car photo: the placeholder (+0x234) when flag is 0, else the
entry's wire photo (+0xa0) faded in over 800 ms starting 500 ms after the selection time stamp (+0x244).
Each branch has its own FColor and quad, as in the original. The time call must be the real timeGetTime import
(an extern "C" import is nothrow, so no EH state is stored for it).

## 0x4239c0 `void StageScreen::DrawBook(StageEntry* e, int flag)`

Was: NONMATCHING: bytes match, but the quad right/bottom sums load the wrong global first (built fld 14e8; fadd 1490 (and 14e0 vs 1494), original the reverse). 2026-12-04 rung 0: fixed the 56aea8/56aeac operand swaps (x*scale); sums: source order, temps, distribution, double casts, extern order do not change the operand order; local + += does (0 findings) but shifts the schedule of the second sum (DIFF: fmul before the lea/push), tried compound *=, hoisting, reusing one local.
2026-12-04 rung 10: exact, 0 reloccheck findings: the widths/heights (0x4e14e0 256.0, 0x4e14e4 417.0, 0x4e14e8 512.0) are float literals, pooled __real constants shared with unk_4303e0; a literal is loaded second, so `left + 417.0f`.

## 0x421fa0 `int StageScreen::Layout()`

// 2026-11-15 r16: row string as StagePathText (assign inline + AppendStd("/") + AppendInl(buf): out-of-line _Eos as original), SetScale after entry, Vec2 one before rc: 449 -> 418 insns, 4124 -> 4128 bytes (size now exact); open: frame 4 bytes larger (0xd0 vs 0xcc), EH state of rc 0xb vs 0xc (orig has one more state before the row loop), sa/sb/K-temps in k loop.
// 2026-11-13: StrT s0 (out-of-line ctor) for the row string, Fun_004242a0 as StageScreen member, direct m_selected in Enter/click blocks, int selected, per-slot K* static const floats (literal*sx/sy order), SetScale for the second scale pair: 573 -> 396 insns differ.
// 2026-11-13 round 2: text uses in the DAT_00501334 and avail0/scale blocks read m_game->text (lower weight: fixes the ebx/edi text vs m_items-lea swap), shared `float x` temp for tail Prints and row-loop 54*sx, named Color + Vec2(1,1) per row (EH states 11/12/13 as original), tail K576/K424/K450: try_variants 449 insns (hunks 77 -> 70, orig insns in hunks 137 -> 86, built 4124 vs 4128); open: row-loop float temps/selected byte, K48/K15, tail temps.
// 2026-11-12: every text->color = X as text->SetColorObj(Color(X)): 677 -> 578 insns differ (built 4272 -> 4036 bytes; orig 4128); SetScale(x, y) for the adjacent scale pairs is neutral (+-2 insns); notFirst/first-late/wait-first zero-register variants worse or neutral.
// Tried 2026-10-31: rewrote from the disassembly (local sx/sy, DrawPhoto/DrawBook(entry, avail), second text renderer at game+0x1390bc, per-iteration std::string, k-switch for the entry fields, avail0 colour/0x71 block) 842->683 insns; tried ~35 variants (decl order of scalars has no effect, bool/int selected, volatile/addressed first/avail0, m_game vs cached game, float vs int scale copies); still differs: original keeps 0 in esi/ebx as one shared constant register and the frame is 0xc bytes smaller (locals sx 0x1c, sy 0x28, y 0x18, x tmp 0x14), register allocation drifts the whole body.
// Tried 2026-11-01 re-pass: 11 more variants (shared zero for exitFlag/done/wait, zero arg to Print, first, done/text decl order, per-iteration std::string s, y/r4/sa/sb/ia/ib placement, sx/sy split decl); none below 683 insns differ (best equal to base; built 4320 vs orig 4128 bytes, frame 0xd8 vs 0xcc); still differs: whole-body regalloc drift (orig keeps 0 in esi, ours edi/ebx) and 0xc bytes extra frame, not within permuter range.
// 2026-12-06 (rung 10, ~85 compiles): 2408 -> ~1396 differing bytes, insn-diff lines 767 -> 359, but size 4128 -> 4156 (bool selected adds EH byte stores). Evidence-based changes: `m_selected += dir; int sel = m_selected;` (store before the copy); case 0 range test as `delta + unk124[0] < cnt && delta + unk124[0] >= 0` (whole case-0 block now identical); `bool selected` (orig stores a byte and masks `and edx,0xff`); Color rc then Vec2 one; case 0 reads unk124[0] in place (no `cur` local, orig CSEs it into a slot) with `float xs = K350 * sx` declared before the first FUN call; row string "/" via AppendInl (real AppendStd expands _Eos inline, orig calls it); case 1 `float xa = K250 * sx` as a named local before the avail test (K230*sx stays an argument; orig loads 230 twice, 250 once); case 3 re-computes `x = K54 * sx` after `y = K610 * sy` (orig reloads pool 0x4e145c there). Tried and worse: real std::string row string (2657), if/else colour select, ib/ia through `text->` (441 lines), int selected, Bal(1) after the appends, AppendStd for both appends (1319 bytes but 4152 and more lines). Open: ia/ib block wants `text` (edi) but hoists ib above stores, case 3 Print arg order (y loaded after the pushes), two extra EH byte-state stores, frame 0xd4 vs 0xcc, AppendInl len preload at the buf site.
// 2026-12-09 (rung 2, ~90 compiles): 4156 -> 4116 bytes (orig 4128), insdiff --norm 261 -> 115. Levers: `int ret = 1; if (...) { ret = -1; Play(2); } return ret;` (tail shape as original: eax=1 before the branch, esi=-1); `K15 * sy` / `K48 * sy` constants in the tail loop (the literals were hoisted out of the loop as 15*sy/48*sy, the original recomputes them per pass; this was the size gap); ia/ib block and the 0.75 scale block read the cached `text` (edi, as original) instead of m_game->text (the avail Print and 0x71 block stay on m_game->text: `text` there gives 422 lines). Tried, no gain: drop xs/xa named floats (+70/+28 lines), Vec2 one before/after rc/SetColorObj, if/else colour select in case 2 (457), literal K575/K798 Print args, float or DWORD ia/ib, ib read via other renderer. Open: case 1 spinner passes `Color c` (extra EH state 0xe, orig has none; `*(Color*)&DAT_00508c08` removes it: 103 lines but pun, size 4104), ib is read before the text2 colour store (orig after), row-loop head (rc/one stores, y/x slots 0x18/0x14 vs 0x14/0x10), frame 0xd4 vs 0xcc.
// 2026-12-09 (rung 3b, iteration 119, ~80 compiles): insdiff --norm 115 -> 46, size 4116 -> 4128 (exact). Kept: row-string appends via AppendCopy (the char_traits::copy form: whole two-append hunk identical), `Color rc; Vec2 one; rc = Color(...)` (default-then-override: state 0xc and rc store as original), case 2 tail as if (!selected) / else with one SetColorObj per arm (the original's duplicated store+jmp tails), DAT_00508c08 declared as a Color object so the spinner argument is passed without a temporary (no extra EH state 0xe; Color(DAT_00508c08.value) for SetColorObj), SetScale for the 0.75 pair (tail block identical). Open: `one` stores are hoisted above the colour select (orig: after the rc store), ia/ib are loaded into esi/ebx early (orig: edx then eax after the colour stores; volatile ia/ib and reordering the reads do not move them), avail Print wants `text` (edi) but `text` there flips text/zero registers (ranking: every text reference added flips edi/ebx; removing one elsewhere costs a load), case 3 Print arg order. Tried, no gain: x/xs/xa reuse of the shared x, r4/y/x declaration scope and order, if/else with Color temporaries, ternary of Color temporaries (+72 bytes), zero-store padding (exitFlag = 0; done = 0), SetScale pairs elsewhere to cut `text` references.
// 2026-12-13 (iteration 134, rung 3b, ~20 compiles): EXACT. Levers: duplicated `one.x/one.y` stores in both arms of an if/else colour select (with `Color rc; Vec2 one;` default-constructed: state 0xc before the branch; the single-tail form was loop-invariant and hoisted to the preheader), float ia/ib with the two colour stores before the reads (ia/ib block and avail Print identical), avail Print through `text` (edi), text2 = m_game->rankText (no raw offset), one `r4` counter for both row loops (lever o: slot order delta/r4, x, y, sx, sa as original; 60 -> 0 bytes). reloccheck: the title Print reads KTitleX/KTitleY static consts (literals swap the fld/fmul operands and the pool has a second 54.0f). Tried: `one = Vec2(1,1)` (541 lines), chained `one.x = one.y` (y stored first), volatile one stores (stores move above the s0 ctor), one.x/one.y as Print scales or through a reference (no change), ib read after the scaleX store / plain DWORD colour stores (ib still hoisted).

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

CarSelectMenu::DrawPhoto 0x423670:

```
// fakematch: 2026-12-24 (iteration 341): pos[2].x and pos[3].y are stored as the dword of a float variable. Best natural form: plain floats,
// `pos[2].x = pos[1].x = right;` (812 of 836 bytes, 323 differ); reference parameters, Vec2 corners and a corner helper are no closer.
```

CarSelectMenu::DrawBook 0x4239c0:

```
// fakematch: 2026-12-24 (iteration 341): pos[2].x and pos[3].y are stored as the dword of a float variable. Best natural form: plain floats,
// `pos[2].x = pos[1].x = right;` (442 of 454 bytes, 137 differ); reference parameters, Vec2 corners and a corner helper are no closer.
```

DrawPhoto, the corners:

```
        pos[0].x = x = kPhotoX * g_screenScale.x;
        pos[0].y = y = kPhotoY * g_screenScale.y;
        c = (kPhotoX + 417.0f) * g_screenScale.x;
        ic = *(int*)&c;
        pos[1].x = c; *(int*)&pos[2].x = ic;
        pos[1].y = y;
        d = (kPhotoY + 256.0f) * g_screenScale.y;
        id = *(int*)&d;
        pos[2].y = d; *(int*)&pos[3].y = id;
        pos[3].x = x;
```

DrawBook, the corners:

```
    float x, y;
    pos[0].x = x = kBookX * g_screenScale.x;
    pos[0].y = y = kBookY * g_screenScale.y;
    float c = (kBookX + 512.0f) * g_screenScale.x;
    int ic = *(int*)&c;
    pos[1].x = c; *(int*)&pos[2].x = ic;
    pos[1].y = y;
    float d = (kBookY + 256.0f) * g_screenScale.y;
    int id = *(int*)&d;
    pos[2].y = d; *(int*)&pos[3].y = id;
    pos[3].x = x;
```

std::string stand-ins (all retired since):

```
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
```

CarSelectMenu::Frame 0x421fa0, the text scale:

```
                // fakematch: the (1, 1) stores are written in both arms so VC6 does not hoist them out of the loop
```

std::string stand-ins (all retired since):

```
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
```

## include/car_select_menu.h, SelectedCar() and SelectedAutomaticGears(), 2026-12-25 (iteration 361)

The tag until iteration 361. It knew one user; 0x433bc0 (src/game.cpp) needs the accessors as well, so they are no longer a spelling for one place.

```
    // fakematch: 2026-12-16 (iteration 246 merge): inline accessors kept because Game::StartRace (exact) goes 2456 -> 2444 B with direct member access; no out-of-line copy exists in the binary.
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    float* o = &angVel.x;
    CrossAsm(&r.x, &rel.x, o);
```

## 2026-12-28 (iteration 364): spellings replaced

`RefreshUnits` 0x423b90: the helpers SetText / AddText, the unit macro, the do / while and the accessor GetCount are gone. The cause was the inline budget: the plain loop is exact
when the body stays small enough (`v *= 0.0393701f`, no `!= 0`, no braces round single statements, `path = dir`).

`Frame` 0x421fa0: one counter `i` declared at the top serves all loops.

## Notes moved from the source (2027-01-01)

CarBody::SpinVelocityAt 0x4204f0

CarBody::SpinVelocityAt, the rotational part of the velocity of a world point: (point - centre) x angVel, as X87Cross(r, rel, angVel)
computes it. The callers add the velocity of the body themselves.
Callers: the contact code of CarBody (CarBody::Respond 0x41ef60), the wheels (0x46c2c0), the particles (0x47c460).

CarSelectMenu::Release 0x421d00

A plain `delete` of the sprites (Sprite destructor 0x4a86d0 out of line): a null photo skips the whole entry.
book is freed inside the `if (e->photo)` block; each member is read through e->, not cached.

CarSelectMenu::Run 0x421e30

Shift loop is a counted `for (k = 0; k < car; k++)` so sel stays in edx; the head reads the globals directly.
Head is an else-if chain with mode != 3 first.
Lists the cars the player may choose, then runs the screen. Cars that are not unlocked are listed as unavailable when their index is even
and left out when it is odd. Returns Frame()'s result (the original's tail is `call 0x421fa0; pop esi; pop ebp; ret 0xc`).

CarSelectMenu::Frame 0x421fa0

The loop of the screen: input, drawing, until a car is chosen (1) or the player goes back or quits (-1).
Matches because: the `one` stores sit in both arms of the colour select (cross-jumped back into one tail, so VC6
cannot hoist them out of the row loop), the colour stores come before the ia/ib float reads, and all loops
share the counter i (its references lead those of delta, so y/sx/sa take the original's frame slots).

CarSelectMenu::LoadLayout 0x422fc0

Loads the 8 hit-test rectangles from data/menu/carmenu.ini.
Same shape as its twin TrackSelectMenu::BuildRects 0x4451c0: seven out-of-line push_back calls, the eighth expanded; three
rect locals.

CarSelectMenu::DrawPhoto 0x423670

Draws the car photo: the placeholder (carNo) when flag is 0, else the entry's photo, where the wire drawing
fades to the full picture over 800 ms, starting 500 ms after the car was selected (photoFadeStart).
Each branch has its own FColor and quad; the time call must be the real timeGetTime import (nothrow, no EH state).
Widths/heights are pooled float literals shared with game; a literal is loaded second (`left + 417.0f`).
Every corner has its own products, as in TrackSelectMenu::DrawTrackBook and DrawRally: the compiler shares them itself
(named copies made it need the word stores).

CarSelectMenu::DrawBook 0x4239c0

Draws the page of the car book: of this car, or the one for a car that is not available when flag is 0.
The widths/heights are float literals (pooled constants shared with game); a literal loads second, so
`left + 417.0f`.
Every corner has its own products, as in TrackSelectMenu::DrawTrackBook and DrawRally: the compiler shares them itself
(named copies made it need the word stores).

CarSelectMenu::IsOddCar 0x4242a0

1 for a car with an odd index (menu text 0x71 is then shown), else 0.
The switch index/jump tables after the function are emitted by the compiler (the original has them too).
