# Attempt history: src/high_score_menu.cpp (formerly src/unk_42c2b0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x42c8e0 `int GameScreen1E9C::Frame()`

Matched 2026-11-11: the title colour goes through the inline SetColorObj(Color(...)) setter (see NOTES).
original: Frame (thiscall; GameScreen1E9C::Frame)

## 0x42d710 `void GameScreen1E9C::BuildRects()`

Matched 2026-11-15 by the H4c_Vec twin (first three pushes) plus the `items` reference taken after the first new.

## 0x42ddc0 `void GameScreen1E9C::DrawRanking()`

2026-12-04 rung 0: fixed 12 relocation targets (K * DAT_0056aea8/c scale used extern DAT_004e15xx constants, so the constant loads first)

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

HighScoreMenu::Frame 0x42c8e0:

```
// 2026-12-24 (iteration 345): the first of the three clamps stays written out: with LimitTo there as well 17 lines differ. fakematch: 2026-12-24 (that choice).
// 2026-12-24 (iteration 348): superseded: all three clamps are written out.
```
