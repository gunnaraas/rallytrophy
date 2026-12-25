/* GameScreen11A4 (0x427600-0x4295bf): the menu screen embedded in the Game object at +0x11a4 (0x1d4 bytes,
 * vtable 0x4e157c = {deleting dtor 0x427a50, Setup 0x427b10, Release 0x427b30, Slot3 0x4414c0}).
 * Map: analysis/range-4266c0.md module 2. Members from the ctor 0x427630 and its unwind table: three MenuLabel arrays
 * (eh vector ctor 0x4c11f4 with MenuLabel ctor/dtor 0x430700/0x430720). Include after race.h, net_session.h,
 * rallytrophy.h and menu_screen.h (MenuScreen, MenuLabel, Game). */
// Formerly include/unk_427600.h.
#ifndef GAME_SETTINGS_MENU_H
#define GAME_SETTINGS_MENU_H

// 2026-12-24 (iteration 343): g_arcadeLapCounts is declared in its only user, src/unk_427600.cpp.

// 2026-12-24 (iteration 348): was GameScreen11A4 (data/menu/gamesettingsmenu.ini). Previous lines: commit 136fa465.
class GameSettingsMenu : public MenuScreen {
public:
    GameSettingsMenu();                  // 0x427630
    virtual ~GameSettingsMenu();         // 0x427a70 (deleting form 0x427a50)
    virtual void Setup(Game* game); // 0x427b10: Begin once
    virtual void Release();            // 0x427b30
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);    // 0x4414c0 (empty, folded with the other screens' copies)
#endif
    virtual void Draw(int unused) {}    // 0x4414c0 (empty, folded with the other screens' copies)
    int Run(Game* game);           // 0x427b40
    int Frame();                       // 0x427c10
    void LoadLayout();                 // 0x4286d0: data/menu/gamesettingsmenu.ini hit rectangles

    MenuLabel playerCountTexts[6];     // 0x20: "1".."6"
    MenuLabel lapCountTexts[3];        // 0xf8: "3", "6", "9"
    MenuLabel difficultyTexts[3];      // 0x164: language texts 9, 10, 11
    int maxDifficulty;                 // 0x1d0: 1, or 2 once the one-shot flag 0x5014c9 / 0x5014c8 is set
};

#endif
