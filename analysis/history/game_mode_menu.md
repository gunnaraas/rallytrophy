# Attempt history: src/game_mode_menu.cpp (formerly src/unk_4266c0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4267a0 `int GameScreen2DD4::Frame()`

Matched 2026-11-11: title colour through the inline SetColorObj(Color(...)) setter; where the item loop has a
(1, 1) scale object it is assigned in both arms of the selected test (reference-count slot rule, see NOTES).
original: FUN_004267a0.

## Notes moved from the source (2027-01-01)

### GameModeMenu::LoadLayout (0x4270c0)

Exact 1286-byte match / 67 relocations. Five insertions use explicit helper boundaries.
