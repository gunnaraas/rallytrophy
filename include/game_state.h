/* The mode of the running game as the race screens read it. Include after rallytrophy.h.
 * The accessors are inferred, as those of include/input_state.h. Each one is an inline call site in VC6's inline budget: with them RaceMode::StageEndMenu
 * (0x48cf80), RaceSession::Run (0x4921d0) and RunAttract (0x492e40) call the std::string members the original calls, without them the members are expanded.
 * The names are ours. */
#ifndef GAME_STATE_H
#define GAME_STATE_H


inline int GetGameMode() { return g_race.gameMode; }
inline int IsArcadeMode() { return g_race.arcadeMode; }
inline int GetPlayerCount() { return g_options.playerCount; }
inline int IsNetworkGame() { return g_race.networkGame; }
inline bool UseImperialUnits() { return g_options.imperialUnits != 0; } // ServiceMenu::Init (0x4470a0); bool, for LoadRallyData (0x442b20)

#endif
