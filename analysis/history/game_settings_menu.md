# Attempt history: src/game_settings_menu.cpp (formerly src/unk_427600.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x427c10 `int GameScreen11A4::Frame()`

2026-12-04 rung 0: fixed 8 relocation targets (K * DAT_0056aea8/c scale used extern DAT_004e15xx constants, so the constant loads first)
Matched 2026-11-11: title colour through the inline SetColorObj(Color(...)) setter; where the item loop has a
(1, 1) scale object it is assigned in both arms of the selected test (reference-count slot rule, see NOTES).
The mouse test is two ifs, each with its own `clicked = 1` (VC6 merges them); that extra reference orders the
clicked/sy slots.
original: FUN_00427c10 (thiscall; one frame loop of the screen)
