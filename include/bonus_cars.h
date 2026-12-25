// Bonus-unlock helpers (0x452380-0x4524ff). Layout notes: analysis/range-450ee0.md section 2.
// Formerly include/unk_452380.h.
#ifndef BONUS_CARS_H
#define BONUS_CARS_H

class Player;


int MarkCarUnlocked(int model);                      // original: FUN_00452410 (cdecl)
// The two bonus checks are GameView::FUN_00452380 / FUN_00452470 (include/race.h).
// 2026-12-15 (iteration 241): they are Game::UnlockCarsForRank / UnlockCarsForRankEach (include/unk_4303e0.h; GameView is Game).

#endif
