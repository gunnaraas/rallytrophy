#ifndef GAME_OPTIONS_H
#define GAME_OPTIONS_H
// The values of two menu choices, named after the menu texts (the enumerator names are ours).
enum Difficulty { // g_options.difficulty (0x50132c)
    DIFFICULTY_NOVICE,
    DIFFICULTY_INTERMEDIATE,
    DIFFICULTY_EXPERT
};
enum GameMode { // g_race.gameMode (0x501464)
    MODE_CHAMPIONSHIP,
    MODE_SINGLE_RALLY,
    MODE_SINGLE_STAGE,
    MODE_TIME_TRIAL
};
#endif
