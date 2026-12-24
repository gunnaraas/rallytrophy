// Bonus-unlock helpers (0x452380-0x4524ff). Layout notes: analysis/range-450ee0.md section 2.
#ifndef UNK_452380_H
#define UNK_452380_H

class Player;


int MarkCarUnlocked(int model);                      // original: FUN_00452410 (cdecl)
// The two bonus checks are GameView::FUN_00452380 / FUN_00452470 (include/unk_481390.h).
// 2026-12-15 (iteration 241): they are Game::UnlockCarsForRank / UnlockCarsForRankEach (include/unk_4303e0.h; GameView is Game).

#endif
