// Bonus-unlock helpers (0x452380-0x45252f): mark cars unlocked in the global masks at the end of a race.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "bonus_cars.h"
// The two bonus checks are Game members: the Game class and its prerequisite headers.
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
// Unlocks the player's car for place 1 (novice), 1-2 (intermediate) or 1-3 (expert), and arcade expert on intermediate, whatever the
// place. Returns bit 0 = the car is new, bit 1 = expert is new.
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
// Sets the unlock bit of a car model, 1 if it was not set before. Models 2n - 1 and 2n share bit 2n - 1.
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
// The same with places 1, 1-3 and 1-6, and the career's expert level, which also needs p->place <= 6 on intermediate.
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
