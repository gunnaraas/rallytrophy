/* GameSettingsMenu (0x427600-0x4295bf): the menu screen embedded in the Game object at +0x11a4 (0x1d4 bytes,
 * vtable 0x4e157c = {deleting dtor 0x427a50, Setup 0x427b10, Release 0x427b30, Slot3 0x4414c0}).
 * Map: analysis/range-4266c0.md module 2. Members from the ctor 0x427630 and its unwind table: three MenuLabel arrays
 * (eh vector ctor 0x4c11f4 with MenuLabel ctor/dtor 0x430700/0x430720). Include after race.h, net_session.h,
 * rallytrophy.h and menu_screen.h (MenuScreen, MenuLabel, Game). */
#ifndef GAME_SETTINGS_MENU_H
#define GAME_SETTINGS_MENU_H

// data/menu/gamesettingsmenu.ini.
class GameSettingsMenu : public MenuScreen {
public:
    GameSettingsMenu();                  // 0x427630
    virtual ~GameSettingsMenu();         // 0x427a70 (deleting form 0x427a50)
    virtual void Setup(Game* game); // 0x427b10: Begin once
    virtual void Release();            // 0x427b30
    virtual void Draw(int unused) {}    // 0x4414c0 (empty, folded with the other screens' copies)
    int Run(Game* game);           // 0x427b40
    int Frame();                       // 0x427c10
    void LoadLayout();                 // 0x4286d0: data/menu/gamesettingsmenu.ini hit rectangles

    MenuLabel playerCountTexts[6];     // 0x20: "1".."6"
    MenuLabel lapCountTexts[3];        // 0xf8: "3", "6", "9"
    MenuLabel difficultyTexts[3];      // 0x164: language texts 9, 10, 11
    int maxDifficulty;                 // 0x1d0: 1, or 2 once g_unlocks.arcadeExpert (arcade) or g_unlocks.expert (rally) is set
};

#endif
