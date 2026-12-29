// Bonus-unlock helpers (0x452380-0x4524ff). Layout notes: analysis/range-450ee0.md section 2.
#ifndef BONUS_CARS_H
#define BONUS_CARS_H

class Player;


int MarkCarUnlocked(int model);                      // 0x452410 (cdecl): sets the unlock bit of the car's pair; 1 = it was new
// The two bonus checks are Game::UnlockCarsForRank / UnlockCarsForRankEach (include/game.h).

#endif
