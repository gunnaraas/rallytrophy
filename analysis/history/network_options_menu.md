# Attempt history: src/network_options_menu.cpp (formerly src/unk_439170.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4398e0 `int MenuScreenA48::Frame()`

2026-12-04 rung 0: fixed relocation targets (1 site: B2_listX * scale)
Matched 2026-11-11: title colour through the inline SetColorObj(Color(...)) setter; the item (1, 1) scale object is
assigned in both arms of the selected test (reference-count slot rule, see NOTES).
original: FUN_004398e0 (thiscall; MenuScreenA48::Frame)

## Notes moved from the source (2027-01-01)

### NetworkOptionsMenu::Setup (0x439310)

The rows: damage, ghost mode, available cars, kick-out time, "Back". The first four string assigns remain calls.

### NetworkOptionsMenu::Frame (0x4398e0)

Title colour through the inline SetColorObj(Color(...)); the item (1, 1) scale object is assigned in both arms of the
selected test (reference-count slot rule, see NOTES).
