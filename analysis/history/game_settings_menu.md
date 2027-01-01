# Attempt history: src/game_settings_menu.cpp (formerly src/unk_427600.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x427c10 `int GameScreen11A4::Frame()`

2026-12-04 rung 0: fixed 8 relocation targets (K * DAT_0056aea8/c scale used extern DAT_004e15xx constants, so the constant loads first)
Matched 2026-11-11: title colour through the inline SetColorObj(Color(...)) setter; where the item loop has a
(1, 1) scale object it is assigned in both arms of the selected test (reference-count slot rule, see NOTES).
The mouse test is two ifs, each with its own `clicked = 1` (VC6 merges them); that extra reference orders the
clicked/sy slots.
original: FUN_00427c10 (thiscall; one frame loop of the screen)

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

std::string stand-ins (all retired since):

```
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
```

## 2026-12-28 (iteration 369)

LoadLayout 0x4286d0: `m_items[n]->Disable()` for MenuScreen::DisableItem(n), and kRowStep for 42.0f in RAISE_ITEM (Vec2's free copy, analysis/history/headers.md).

## Notes moved from the source (2027-01-01)

### GameSettingsMenu::Frame, 0x427c10

The mouse test is two ifs, each with its own `clicked = 1` (VC6 merges them); that orders the clicked/sy slots.
