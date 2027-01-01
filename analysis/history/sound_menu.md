# Attempt history: src/sound_menu.cpp (formerly src/unk_450ee0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x451460 `int SoundMenu::Frame()`

2026-12-04 rung 0: fixed 3 relocation targets (520.0f, 42.0f, 142.0f are plain floats at 0x4e1a68/6c/70, loaded first)
Matched 2026-11-11: title colour through the inline SetColorObj(Color(...)) setter; the item (1, 1) scale object is
assigned in both arms of the selected test (reference-count slot rule, see NOTES).
400.0f is the plain float DAT_004e1a74; `selected` is declared before the colour and scale objects.

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

Setup, the row loop:

```
    float x = SMA_SetupListX * xs;
    float step = SMA_SetupStep * ys;
    for (int i = 0; i < 7; i++) {
        items[i].SetPos(x, y);
        y += step;
    }
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x451040: "trying to load soundmenu resources", "resources already available!", "Loading Soundmenu resources", "Soundmenu resources loaded"
- 0x451c10: "Starting soundmenu selection"

Setup 0x451040: the four logs gave 999 bytes instead of 998, 220 differ, while the title was a MenuLabel. With the title as a string and single members, as in
GraphicsMenu, MenuManager and RaceOptionsMenu, exact with and without logs. That adds members to menu_screen.h. SetupDlgProc (winmain.cpp) with all its file's logs
then failed (1973 bytes); the two unused words of these titles are one array `unk30[2]` / `unk78[2]` in all four classes, as one class had it already.

## Notes moved from the source (2027-01-01)

### SoundMenu::Frame (0x451460)

Title colour goes through the inline SetColorObj(Color(...)) setter; the (1, 1) scale object is set in both arms.
400.0f is the plain float kToggleWidth; `selected` is declared before the colour and scale objects.
