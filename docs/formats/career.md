# Career: points, unlocking, progress

Not a file but the tables behind [savegame.md](savegame.md), [settings.md](settings.md) and [network.md](network.md). They are in the program.

- Championship points for places 1 to 6: 10, 6, 4, 3, 2, 1 (`g_championshipPoints`, 0x4ff054; `RaceMode::PointsScreen` 0x48b080).
- A rally has 20 competitors: the local players and computer opponents for the rest (`data/settings/cpu<01-19>.ini`). Their times are invented (`Player::SimulateStageTimes`).
- Which stages belong to a level: `NumberOf...Stages` in `info.ini` ([config-keys.md](config-keys.md)).

## unlockState (0x501498, 22 dwords in options.cfg)

| Index | Meaning |
|---|---|
| 0, 1 | highest rally reached: career, arcade |
| 2..6 | highest stage reached in rally 1..5 |
| 7..11 | the same for the arcade stages, counted from `firstArcade` |
| 12 | bytes `g_expertUnlocked`, `g_arcadeExpertUnlocked`, two unused |
| 13, 14 | masks of the unlocked cars: career, arcade |
| 15..17 | car masks by difficulty |
| 18..21 | masks for `availableCars` 0..3; the loader always overwrites them with 0x55, 0x15155, 0x155555, 0x3fffff |

`RaceSession::RecordStageProgress` 0x494c80 raises 0..11, never in a network game.

Car bit (`MarkCarUnlocked` 0x452410): `(1 << ((model - 1) & ~1)) << 1`. Models come in pairs; the even one is the FTC version, and only its bit is set.

| Function | Novice | Intermediate | Expert | Also |
|---|---|---|---|---|
| `UnlockCarsForRank` 0x452380 | place 1 | 1..2 | 1..3 | intermediate at any place opens the arcade expert level |
| `UnlockCarsForRankEach` 0x452470 | place 1 | 1..3 | 1..6 | intermediate with `place` 1..6 opens the expert level |

Some player names are cheats (`PlayerNameMenu::CheckCheatName` 0x43f8b0): one opens everything, another switches `qualifyRequired`, the rule that a bad
place ends the rally or the arcade cup.

## Network rallies

`g_rallyTable` (0x4fe7c0): 54 entries of 0x14 bytes {name, rally, stage, arcade, mode}; mode 0 championship, 1 rally, 2 single stage. The index travels in
the network settings and is not checked. All stages count from 1:

| Index | Entry |
|---|---|
| 0, 1 | championship: rally, arcade (rally 1, stage 1) |
| 2..6 | rally 1..5 |
| 7..11 | the arcade stages of rally 1..5 |
| 12..19, 20..21 | Russia: rally stages 1..8, arcade stages 1..2 |
| 22..27, 28..29 | Kenya: 1..6, arcade 1..2 |
| 30..35, 36..37 | Finland, the same |
| 38..43, 44..45 | Sweden, the same |
| 46..51, 52..53 | Switzerland, the same |
