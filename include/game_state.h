// The mode of the running game as the race screens read it. Include after rallytrophy.h. The accessors are inferred and
// their names are ours; they must stay inline calls for the match.
// History: analysis/history/headers.md
#ifndef GAME_STATE_H
#define GAME_STATE_H


inline int GetGameMode() { return g_race.gameMode; }
inline int IsArcadeMode() { return g_race.arcadeMode; }
inline int GetPlayerCount() { return g_options.playerCount; }
inline int IsNetworkGame() { return g_race.networkGame; }
inline bool UseImperialUnits() { return g_options.imperialUnits != 0; } // ServiceMenu::Init (0x4470a0); bool, for LoadRallyData (0x442b20)

#endif
