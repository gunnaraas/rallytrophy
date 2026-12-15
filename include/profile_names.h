#ifndef PROFILE_NAMES_H
#define PROFILE_NAMES_H
// The player profile global DAT_00501300 (rallytrophy.h declares it as int[0x41]) as the menus see it: the six player
// names are 30-byte slots at +0x38 (0x501338). Shared by unk_420490.cpp (StageScreen) and unk_43d770.cpp
// (PlayerNameMenu); include after windows.h.
struct ProfileNamesView {
    BYTE unk0[0x38];
    char name[6][30];                  // 0x38: the six player names
};
#endif
