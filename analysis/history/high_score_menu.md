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

## HighScoreMenu::Setup 0x42c400 (2026-12-28, tag kept)

- The first row reads `kFirstRowY * g_screenScale.y`, as the other rows do. The literal 166.0f that stood there kept its own constant.
- Tag: with both helpers the original's SetText expansion holds from 656 to 678 caller nodes, the source has 672. Without them it needs 541 to
  563 and has 675. An accessor for `Game::trackSelect` instead of the two helpers needs 656 to 678 and has 681 (79 lines); reading through
  the parameter `game` gives 672 to 678 but takes another register (89 to 123 lines). In other files that accessor breaks Stage::Stage.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x42c8e0: "loadmenu"

## 2026-12-28 (iteration 369): Vec2's free copy (analysis/history/headers.md)

- BuildRects 0x42d710: `m_items.push_back(rect)` for the reference `items` with insert.
- Frame 0x42c8e0: exact at 2676 to about 2790 caller nodes, 2876 with the limits written out: LimitRallyStage (tagged) gives 2788 (written out: 317 lines). With a second function for the
  arcade limit 2748, 211 lines; a free LimitTo(int&, int) 351; one member for the limit value 211 or more; the centre of the selected item as members 374.
- Setup 0x42c400 (tag kept): without UploadTexture or GetFlagSprite 219 lines, without both 471.

## Notes moved from the source (2027-01-01)

### HighScoreMenu::Setup, 0x42c400, the two helpers

`text = GetText(id)` has the original's calls (the first four _Eos out of line, the last three inline) with six inline calls after
the last text: the two Sprite::SetColor, the two TrackSelectMenu accessors and these two (inferred, the names are ours).

### HighScoreMenu::LimitRallyStage

fakematch: 2026-12-28 (iteration 369): ours, two uses, both in Frame: written out there, the function has 88 nodes too many for the original's inline choices.
Beside the bytes: the arcade mode uses this limit too, a slip that fits a shared function.

## HighScoreMenu::Setup 0x42c400, 2027-01-01

- `m_game->GetFlags()` (an accessor in Game) in place of GetFlagSprite is exact; PlayerNameMenu is exact with it and with the member. Not applied: the tag would
  stay for UploadTexture.
- Exact without both helpers: `box->GetTexture()->Upload(g_renderDevice)` with a Sprite::GetTexture(), GetFlags(), `if (m_state) return;` and `int i;` at the top
  (678 nodes; the window is 656 to 678). GetTexture() at the other Upload calls breaks seven functions, so it would be an accessor with one user.

## HighScoreMenu::Frame 0x42c8e0 and the other menus, 2027-01-01

Members for the center of a selected item (ItemCenterX, ItemCenterY in MenuScreen), used by all 17 menu loops: none of the 17 is exact.

## HighScoreMenu::Setup 0x42c400, 2027-01-02: tag gone

Exact without UploadTexture and GetFlagSprite: `m_game->GetTrackSelect()->GetNumExpert(i + 1)` (see game.md) gives the two inline calls behind the last text, and the function stays
in its window of 656 to 678 nodes (678) with ColorF::Set for at least one of the two colors and `int i;` in front of the loop. With Sprite::SetColor twice, or `for (int i`, it has 681 or more: 506 bytes.
Distance to 1.00 unchanged (47 lines; 1.00 has one row less).

## HighScoreMenu::Frame 0x42c8e0, 2027-01-02 (tag kept)

The limit written out has 2876 nodes; it needs 2672 to 2758. None of 11 plain changes saves more than 36.

## HighScoreMenu::Frame 0x42c8e0, 2027-01-02 (tag stays)

Inline nodes of the caller: 2784 with LimitRallyStage, 2876 with it written out; the original's choices need 2672 to about 2758. Plain changes and what they save: no
braces on 22 single statements 48, a local for the limit 20, the label by reference 9. Changes that save more (Contains once per row 36, the color object of the title 25,
GetMouseCursor 24) give other code. No combination that keeps the code reaches the window.

## HighScoreMenu::Frame 0x42c8e0, 2027-01-02: the tag now names the choice of members

LimitRallyStage (a member of ours, tagged) is written out at both uses. The window of caller nodes in which the original's inline decisions come out moves with every small call site behind the critical
one, by about 57 nodes per site. So existing small members are called at later places: SetLeftPressed(0) and SetRightPressed(0) at both clears, SetScaleX and SetScaleY for SetScale after the title; and
`g_quitRequested` is read directly. Exact.
HighScoreMenu::Setup 0x42c400 with `m_game->trackSelect` directly (GetTrackSelect, tagged in include/game.h): window 541 to 563 nodes, the function has 672. It needs exactly two more sites behind the fifth
text (656 to 678); 108 forms with the existing members, 36 lines differ at best. Tag kept.
