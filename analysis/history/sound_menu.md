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
