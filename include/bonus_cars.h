// Bonus-unlock helpers (0x452380-0x4524ff). Layout notes: analysis/range-450ee0.md section 2.
#ifndef BONUS_CARS_H
#define BONUS_CARS_H

class Player;


int MarkCarUnlocked(int model);                      // original: FUN_00452410 (cdecl)
// The two bonus checks are Game::UnlockCarsForRank / UnlockCarsForRankEach (include/game.h).

#endif
