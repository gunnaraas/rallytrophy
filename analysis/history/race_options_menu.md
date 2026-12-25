# Attempt history: src/race_options_menu.cpp (formerly src/unk_43f9e0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x43ffd0 `int RaceOptionsMenu::Frame()`

2026-12-04 rung 0: fixed relocation targets (3 sites: B1_titleX/B1_titleY/B1_listX * scale)
Matched 2026-11-11: title colour through the inline SetColorObj(Color(...)) setter; the item (1, 1) scale object is
assigned in both arms of the selected test (reference-count slot rule, see NOTES).
