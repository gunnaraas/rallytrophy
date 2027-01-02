// The players of a race, sorted by stage time (src/race_mode.cpp).
#ifndef STANDINGS_H
#define STANDINGS_H

class Player;

extern int g_sortedPlayerCount;               // number of entries in g_sortedPlayers [0x565490]
extern Player* g_sortedPlayers[];  // 0x565494

#endif
