# Attempt history: src/race_options_menu.cpp (formerly src/unk_43f9e0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x43ffd0 `int RaceOptionsMenu::Frame()`

2026-12-04 rung 0: fixed relocation targets (3 sites: B1_titleX/B1_titleY/B1_listX * scale)
Matched 2026-11-11: title colour through the inline SetColorObj(Color(...)) setter; the item (1, 1) scale object is
assigned in both arms of the selected test (reference-count slot rule, see NOTES).

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

MenuLabel::SetPos (include/menu_screen.h), used by RaceOptionsMenu::Setup 0x43fba0 and SoundMenu::Setup 0x451040:

```
    // fakematch: 2026-12-24 (iteration 341): the two references keep the -1 store ahead of x's load, as in RaceOptionsMenu::Setup and
    // SoundMenu::Setup (0x451040); plain `unk20 = -1; SetX(px); SetY(py);` swaps these two instructions (7 bytes).
    void SetPos(float px, float py)
    {
        int& state = unk20;
        float& left = x;
        state = -1;
        left = px;
        SetY(py);
    }
```

Setup, the row loop:

```
    float x = kTextX * xs;
    float step = kRowStep * ys;
    for (int i = 0; i < 5; i++) {
        items[i].SetPos(x, y);
        y += step;
    }
```

RaceOptionsMenu::Setup 0x43fba0:

```
// A volatile sentinel store preserves the target order before the x-coordinate load.
// 2026-12-24 (iteration 341): MenuLabel::SetPos (was a file-local copy with that volatile store). Previous lines: commit a8c87605.
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x43fba0: "Loading Racemenu resources"

## Notes moved from the source (2027-01-01)

### RaceOptionsMenu::Frame (0x43ffd0)

Title colour through the inline SetColorObj(Color(...)) setter; the (1, 1) scale object is assigned in both arms of
the test.
