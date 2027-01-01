// Helpers that unlock bonus cars.
#ifndef BONUS_CARS_H
#define BONUS_CARS_H

class Player;


int MarkCarUnlocked(int model);                      // 0x452410: sets the unlock bit of the car's pair; 1 = it was new
// The two bonus checks are Game::UnlockArcadeCars / UnlockChampionshipCars (include/game.h).

#endif
