# Attempt history: src/slot_menu.cpp (formerly src/unk_44ea60.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x44fd30 `void SlotMenu::DrawField(int k)`

2026-12-04 rung 0: fixed relocation targets (6 sites: const first via static const DF_RIGHT)

## 0x450be0 `void SlotMenu::Slot3(int skipPresent)`

Was: NONMATCHING (203 bytes differ). Capturing the title device before Print reduces the bounded object diff 358→272 bytes and moves its global load
ahead of the float arguments; it currently uses ebp instead of the target's eax. The loop still allocates the
label cursor to ebp and index to a stack slot, opposite the target.
Tried 2026-10-30 night: 22 variants (no title-device local, pointer cursor with i,p++ in several forms, register/volatile, x/y load order, while loop, arg temps); base stays best at 37 insns; target keeps index in ebp and cursor spilled to [esp+0x14], VC6 always picks the opposite allocation.
Tried 2026-10-31 re-pass: 15 more (volatile/byte/MenuLabel*/string* cursors, i outside loop, sel-before-xy order, titleDevice assigned late or dropped, selected inlined, vy temp); none beat 37 insns (cursor variants 45-58, dropping titleDevice 41).
Round 22 (2026-11-16): ReplayMenu levers (sel before Color, y before x, if/else Color, no-local Print, pointer cursor
forms, arg temps) 24 variants, all worse (40-56 insns vs 37); base stays best.
2026-11-20 (twin 0x44cfb0 via tools/twins.py, ~45 compiles): the twin's title form (SetColorObj first, no device
local) makes the title block exact; with sel/Color/colour/y/x in the twin's order and the caret re-reading
labels[i].y the size is exact and 272 -> 203 bytes differ. Left: index/cursor roles (original index in ebp, cursor
spilled at [esp+0x14]; ours the reverse). With `ly` at the caret (what the original's slot read says) VC6 caches
ly in ebp across Print and spills both index and cursor (723 bytes). Not moved by: explicit MenuLabel* cursors,
i/x/y at outer scope, if/else colour, caret temp forms, permute -r 12.
2026-12-05 rung 10 (~250 compiles): EXACT. The index/cursor swap was the caret's skip written as `continue`: with
`goto next` (label at the end of the body, same branches) VC6 keeps i in ebp and spills the cursor; the caret then
uses the `ly` local (as the original's slot read says), and ly/lx are read before the text->color store. Title
position through named constants (A_LEFT, A_TITLEY): the original loads the constant before the scale (reloccheck).
original: FUN_00450be0 (vtable slot 3, Draw)

## 0x44ed90 (exact 2026-12-22, iteration 302)

```
// 3386 vs 3386 bytes (2026-11-13 pass: 155 -> 135 insns differ); frame layout, EH states, call sequence and the hand-expanded std::string sites match. Left: the
// Esc/Enter cancel paths are not tail-merged (the mouse warps now use the C_WarpPoint argument temporary, which
// fixed their store order).
// Tried 2026-10-30 night: local C_Str* + volatile editing store at the Esc cancel site 161->155; tail-merge with the Enter-reject site only happens with the same form at both (then survivor/stub layout is reversed vs original, 163).
// Tried 2026-11-01: goto cancel label (Esc block as target from Enter-reject and vice versa; with/without lt+volatile; if/else forms): Esc block then matches but VC6 still duplicates the Enter-reject inline and any goto moves sx/sy/saved/c stack slots (sx 0x34->0x24, saved +8), 314->396 diff lines; sx/sy/string decl reorders did not undo the shift.
// Tried 2026-11-13: shared C_Profile* pr for the two Enter-save calls (size 3391->3386, -17 insns), AssignInline min() as lim<m (-3); no gain: ptr-form/goto-with-lt (frame +8, regalloc shift), if/else swaps, bad/ok flag forms, AppendChar store forms, n=len-1 forms. Remaining: Esc/reject head+tail split (orig has a real join: head 'lea;mov editing;lea' then shared tail), reject blocks laid out after success (je stub).
// Tried 2026-12-06 (rung 10, Sonnet): C_PROFILE as a forceinline ProfileOf(m_game) helper evaluates the object before the arguments like the original (drops the shared `pr`, which had only offset the size); backspace length read through the typed labels[m_selected].text.length() (original reads len via the label base, then adds 0x20: dec/js). Instruction-diff lines 108 -> 73 but size 3386 -> 3394 (cancel blocks). No gain: `!= done/wait` (test, folded), `== 0` with swapped if/else (same code), AppendChar ptr+len spellings (orig loads len first), plain/lt/volatile Esc x reject forms: any `lt` local in the two reject sites merges Esc fully into reject 1 (3362 bytes); orig merges only the push/call tail (Esc head uses ecx as temp, reject heads eax).
// Tried 2026-12-08 (rung 3): a flag (`int ok = 1; if (kind > 0 && F(this) == 0) ok = 0; if (ok) {save} else {reject}`) lays the reject blocks out AFTER the save (je stub, the original's order; any if/else/goto/&&/|| spelling gives reject-first), which lets reject 1 jump into the Esc tail like the original; reject forms `editing = 0; C_Str* lt = ...; lt->Assign(...)` (this first, store first) and the same for Esc, no volatile; `C_Str* le = ...; le->Erase(0, npos)` for the empty-slot erase. 3394 -> 3384 bytes, differing bytes 1950 -> 237 (insdiff lines 71 -> 21). Left: `cmp eax,ebx` vs `test eax,eax` after FUN_00436250 (== done / == wait change nothing), register swap (edx/ecx) in the editing=1 saved assign, byte-store operand order [eax+esi] in AppendChar/ResizeA, one x87-free AppendChar load order.
// Tried 2026-12-08 (rung 1, j1): `int ok = 0; if (kind > 0) ok = F(this); else ok = 1;` at the first Enter site gives `cmp eax,ebx` (a `== 0` test inside the flag condition, a zero local, done/wait/dir all fold to `test`; `== first` compares to a stack slot); `const std::string& src = labels[m_selected].text; C_STR(saved)->Assign(src, 0, npos)` fixes the edx/ecx swap and the [eax+esi] store orders (237 -> 223). Left: AppendChar `ptr + len` (orig: mov eax,len; mov edx,ptr; add edx,eax; ours folds the ptr load into the add, -2 bytes); ptr+(int)len, len+ptr, &ptr[len], local copies, End()/Size() helpers, n-len count (+36 bytes), ptr+(n-1) all no gain.
// Tried 2026-12-08 (rung 2, u1): ~20 more AppendChar forms for the last hunk (direct ptr[len]=ch, assign(ptr[len],ch), memset, ptr[len++], hand loops, Eos(n) tail, local len/ptr copies, p+=l); all either keep 13 insdiff lines/3384 or move to 3379-3382 with 16-53 lines; no gain, 3384 vs 3386 and 223 differing bytes unchanged.
// Tried 2026-12-09 (rung 7, types): the last hunk (orig: movsx ch; mov eax,len; mov edx,ptr; add edx,eax; built loads ptr before the movsx and folds len into the add) is untouched by C_Str.len as int, a const char& parameter, n = len + 1 / separate n init, len+ptr, &*(ptr+len), &ptr[len], ptr+len*1u, ptr+(len&~0u), len/ptr locals (all fold back, 5 insdiff lines, 3384 bytes, 223 differing), *(ptr+len)=ch (8); the orig's asm shows the count-1 fill expanded to a byte store, so no n-len count is involved; no type hypothesis moves it.
// Tried 2026-12-09 (rung 9, 1.00 witness at 0x449290, ratio 0.69, RefreshSlots inlined there): the AppendChar hunk is the same shape in 1.00 (movsx edx,ch; mov ecx,len; mov eax,ptr; add eax,ecx; mov [eax],dl; mov dh,dl), so the source did not change and len is loaded before ptr in both builds; only regs differ. New forms (len copy e, (unsigned)ptr+len, ptr+(n-1), n-len count, ptr copy d) all keep 5 insdiff lines or worse (11/29/23); no gain.
// 2026-12-13 (iteration 141, rung 3b, ~45 compiles): AppendChar load order again: forceinline Size()/Ptr()/At()/Fill() helpers in every argument order (arg eval order moves nothing), `Myptr()` with null test (+11), fill_n/hand fill loops, n-len count loops, `ptr[len+0u]`, len/ptr locals, store-before-len=n orders: all 5 insdiff lines/3384 bytes or worse (direct byte store forms 8 lines/3382). No gain; unchanged.
// 2026-12-15 (iteration 242, ~85 compiles): 3384 -> 3386 B (original size), 223 -> 1 differing byte. Lever: AppendChar as the
// header's two levels, operator+=(c) -> append(1, c) (C_Str::AppendN with a count parameter, `0 < count &&` kept: without it
// 3384 B; a literal 1 in the memset also 3384 B) and _Eos as an inline helper through char_traits::assign (EosInline; the plain
// `ptr[len = n] = 0` leaves the movsx after the len load, 9 B). Left: the _Eos store `mov [edi+ecx],0` (n base, ptr index) is
// built `[ecx+edi]`; the literal-1 forms (3384 B) and the Erase sites give n base, every count-parameter form gives ptr base.
// No change from: char() / 0 / *(n + ptr) / (len = n)[ptr] / `len = n; ptr[n]` / p local (9 B) Eos forms, EosInline before
// AppendN, C_Str& returns, size_t types, const char& ch, (unsigned)1 / a local `one`, AppendN(1, c) called directly, nested
// ifs / `if (0 < count) { unsigned n = len + count; ... }` / n declared first, `len + 1` / `count + len` / `len + ptr`,
// __forceinline on any of the three, a C_Str* local at the site, `C_Str* lt` at the second reject site; real
// `text += c` inlines _Grow (3448 B). Not a symbol-count tie: 0-8, 12..60 typedefs before Frame and 1-8 unused locals: no flip.
// 2026-12-15 (iteration 243, ~25 compiles): the stand-in is already VC6's own <xstring> shape (operator+=(_E) -> append(1, _C) ->
// _Eos(_N) = `_Tr::assign(_Ptr[_Len = _N], _E(0))`, _Ptr/_Len/_Res unsigned, _Grow's default `_Trim = false`). The real header does
// not give the n base either: `labels[m_selected].text += c` with 8 trailing inline calls (probe only) calls _Grow like the original
// and still stores `[ecx+edi]` (3390 B, 94 differing from the probe calls). Standalone probes: the operand order of both `ptr + len`
// (fill) and `ptr + n` (_Eos) flips per FUNCTION, not per site (a std::string local plus two `c_str()` calls before the loop flips
// both to len/n base, a local with only a destructor or a char buffer does not); in Frame the fill keeps ptr base and only _Eos is
// n base in the original. No change from: plain `ptr[len = n] = 0` in EosInline (9 B), ResizeB as the header's resize(n) ->
// resize(n, char()) with EraseFromB(pos, m = npos), 1-16 nested inline calls in an unused local at the top of Frame.
// 2026-12-18 (iteration 268, ~5 compiles, levers of iterations 264-267): still 1 byte (the _Eos store `[ecx+edi]`, original
// `[edi+ecx]`). Lever (b) (a CSE temp ranks unlike a named local): n unnamed, `Grow(len + count, false)` ... `EosInline(len + count)`,
// reloads len after the fill store (3390 B / 201) and the store is still ptr base (`inc eax; mov [esi+8],eax; mov [ecx+eax],0`);
// `const unsigned int&` parameters on EosInline(n) and on AppendN(count), the _Eos body written directly in AppendN, `this->EosInline(n)`,
// a parameter copy `unsigned int n = count;` inside EosInline: identical. Levers (a) / (c) / (d) have no candidate (no
// slot hunk; n block-scoped was tried 2026-12-15; no second quantity). Exe scan: Frame's three _Eos stores (0x44f745, 0x44f7f3,
// 0x44f9b5) are all n base in the original (ours: the two Erase sites are, this one is not); the other expanded append(1, c) in the
// exe (0x48c4b0) is ptr base, with ptr loaded before len.
// 2026-12-22 (iteration 300, ~250 compiles, c2.dll read and traced): the store order is a sort on symbol-number hashes: the ptr
// address temp is number 1787 (mod 4 = 3) and must be 0, 1 or 2 mod 4, so the original has a different count of expressions that
// survive to the shared-expression pass before it (NOTES "Iteration 300"; tools/c2trace). EraseAll / EraseFromA now use EosInline.
```

## 2026-12-28 (iteration 369): Vec2's free copy (analysis/history/headers.md)

Frame 0x44ed90: exact at 2956 to 2972 caller nodes; `int ok = playerCount > 0 ? RunConfirmDialog(this) : 1` (twice) gives 2964, the if / else with `ok = 0` before it 3002 (396 lines).

## Notes moved from the source (2027-01-01)

### SlotMenu::Draw, 0x450be0

The caret's skip is `goto next` (label at body end), not `continue`: keeps i in ebp; caret uses the `ly` local.
Title position goes through named constants (the title x has its own, kTitleX at 0x4e19dc): the original loads the
constant before the scale.
