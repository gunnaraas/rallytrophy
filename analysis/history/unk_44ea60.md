# Attempt history: src/unk_44ea60.cpp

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
