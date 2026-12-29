#ifndef PROFILE_NAMES_H
#define PROFILE_NAMES_H
// g_options (0x501300, struct GameOptions in rallytrophy.h) as the menus see it: the six player
// names are 30-byte slots at +0x38 (0x501338). Shared by car_select_menu.cpp (CarSelectMenu) and player_name_menu.cpp
// (PlayerNameMenu); include after windows.h.
struct ProfileNamesView {
    BYTE unk0[0x38];
    char name[6][30];                  // 0x38: the six player names
};
#endif
