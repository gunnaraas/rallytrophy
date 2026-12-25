// Bonus-unlock helpers (0x452380-0x45252f): mark cars unlocked in the global masks at the end of a race.
// Formerly src/unk_452380.cpp.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "bonus_cars.h"
// 2026-12-15 (iteration 241): the two bonus checks are Game members (were GameView's): the Game class and its prerequisite headers.
#include "menu_screen.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "slot_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"
#include "game_options.h"

// FUNCTION: RALLYTROPHY 0x452380
// 2026-12-15 (iteration 241): was `int GameView::UnlockCarsForRank(int position, Player* p)` (GameView is Game).
int Game::UnlockCarsForRank(int position, Player* p)
{
    int r = 0;
    switch (g_options.difficulty) {
    case 0:
        if (position == 1 && MarkCarUnlocked(p->carModel)) {
            r = 1;
        }
        break;
    case 1:
        if (position <= 2 && MarkCarUnlocked(p->carModel)) {
            r = 1;
        }
        break;
    case 2:
        if (position <= 3 && MarkCarUnlocked(p->carModel)) {
            r = 1;
        }
        break;
    }
    if (!g_unlocks.arcadeExpert && g_options.difficulty == DIFFICULTY_INTERMEDIATE) {
        r |= 2;
        g_unlocks.arcadeExpert = 1;
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x452410
int MarkCarUnlocked(int model)
{
    int r = 0;
    DWORD bit = (1 << ((model - 1) & 0xfffe)) << 1;
    if (g_race.arcadeMode) {
        if (!(bit & g_unlocks.arcadeCars)) {
            g_unlocks.arcadeCars |= bit;
            r = 1;
        }
    } else {
        if (!(bit & g_unlocks.cars)) {
            g_unlocks.cars |= bit;
            r = 1;
        }
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x452470
// 2026-12-15 (iteration 241): was `int GameView::UnlockCarsForRankEach(int position, Player* p)` (GameView is Game).
int Game::UnlockCarsForRankEach(int position, Player* p)
{
    int r = 0;
    switch (g_options.difficulty) {
    case 0:
        if (position == 1 && MarkCarUnlocked(p->carModel)) {
            r = 1;
        }
        break;
    case 1:
        if (position <= 3 && MarkCarUnlocked(p->carModel)) {
            r = 1;
        }
        break;
    case 2:
        if (position <= 6 && MarkCarUnlocked(p->carModel)) {
            r = 1;
        }
        break;
    }
    if (!g_unlocks.expert && g_options.difficulty == DIFFICULTY_INTERMEDIATE && p->place <= 6) {
        r |= 2;
        g_unlocks.expert = 1;
    }
    return r;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x452500
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x452520
// SYMBOL: _$E22
