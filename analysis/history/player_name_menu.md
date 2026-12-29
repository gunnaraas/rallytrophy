# Attempt history: src/player_name_menu.cpp (formerly src/unk_43d770.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x43df70 `int PlayerNameMenu::Run()`

2026-12-06 (rung 10): exact. `int rows = rowCount + 1;` as a named local before the FUN_00435b60 call (the product is used first as a call argument and named) fixed the eax/edx choice and the loop-pointer setup order (826 -> 0 differing bytes).
Old history:
Was: NONMATCHING (826 differing bytes at 3832).
2026-11-12: final name scale restore as SetScale (fld/fstp copy as in the original): 52 -> 48 insns. Left: the loop's three cursor pointers (name, icon, labels) are set up in a different order (ours keeps labels in ecx: extra `mov ecx,edx`); SetScale on the in-loop pairs and colour forms do not move it.
The temporary selected index reduces the original candidate's 1,691 differences to 1,669 at the target's 3,832-byte
size. The target stores after the first increment and uses an unconditional loop back edge; this form emits a body
compare and conditional back edge. The title Print device load and draw-loop induction-pointer order also differ.
Tried 2026-10-31 re-pass: selection-skip loop as `int s=m_selected+vert; m_selected=s; int lim=rowCount-1; while(1) with a single if (s<=lim||s>=6) break at its top` (single || break) fixed that loop and cut 83->53 insns differ (3836 vs 3832 bytes); remaining: title Print loads the device before the second fmul (original after, pushed last; named float/string locals for its args made it worse, 62-69), the draw-loop labels/positions/name lea-hoist order (970,218,24 vs ours 218,24,970; first-use reorders did nothing), and edi,edi vs lea ecx,[ecx+0] padding.
original: FUN_0043df70

## 0x43f570 `void PlayerNameMenu::SetupLabels()`

2026-12-04 rung 0: fixed relocation targets (1 site: A3_BACKY * scale)

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

include/player_name_menu.h, MenuScreen::HitTest (in `#if 0` since):

```
// fakematch: 2026-12-15 (iteration 227): phantom (MenuScreen::HitTest 0x438f90) kept (to be replaced by a real residue): removing it flips FUN_004a2440 (declaration-count effect, winmain.cpp includes this header); SlotMenu\'s is gone.
```

## PlayerNameMenu::BuildRects 0x43ee70 (2026-12-28, tag kept)

Cause found: `m_items.push_back(rect)` needs 1153 to 1278 caller nodes for the original's expansion, the source has 1037, and 1.00 has no
dropped log call here. `__forceinline Vec2(const Vec2&)` makes this function exact with push_back but breaks 18 others, among them
HighScoreMenu::Frame, SlotMenu::Frame and TrackSelectMenu::Run.

## 2026-12-28 (iteration 369)

BuildRects: `m_items.push_back(rect)` for the reference with insert (tag gone; Vec2's free copy, analysis/history/headers.md).
