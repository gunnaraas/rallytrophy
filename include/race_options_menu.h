/* RaceOptionsMenu (0x43f9e0-0x44136f): the "RACE OPTIONS" screen (Units / Ghost Car / Wildlife / Pace Notes / Back),
 * a MenuScreen subclass embedded in the menu manager (vtable 0x4e17c8 object, ctor 0x43c590) at +0x11c, size 0x18c,
 * vtable 0x4e183c. Map: analysis/range-43d770.md section 2. Include after race.h, rallytrophy.h and
 * menu_screen.h (MenuScreen, MenuLabel, MenuGame). */
// Formerly include/unk_43f9e0.h.
#ifndef RACE_OPTIONS_MENU_H
#define RACE_OPTIONS_MENU_H

// 2026-12-24 (iteration 343): g_raceMenuKeys is declared in its only user, src/unk_43f9e0.cpp.

class RaceOptionsMenu : public MenuScreen {
public:
    RaceOptionsMenu();                 // 0x43f9e0
    virtual ~RaceOptionsMenu();        // 0x43fac0 (deleting form 0x43faa0)
    virtual void Setup(MenuGame* game); // 0x43fba0
    virtual void Release();            // 0x43ff80 (surviving copy of the Release every screen folds onto)
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);    // 0x4414c0 (empty, folded with the other screens' copies)
#endif
    virtual void Draw(int unused) {}    // 0x4414c0 (empty, folded with the other screens' copies)
    int Run(MenuGame* game, NetRace* net); // 0x43ffa0
    int Frame();                       // 0x43ffd0
    void LoadLayout();                 // 0x440890
// 2026-12-15 (iteration 232): the phantom declaration of MenuScreen::DeleteItemRects removed; calls resolve to MenuScreen (include/unk_450ee0.h). Removing every MenuScreen-method phantom of the
// screen headers winmain.cpp includes (-61 symbols) keeps FUN_004a2440 0x4a2440 exact (NOTES iteration 232). Old lines:
#if 0
    void DeleteItemRects();               // 0x438d00 (MenuScreen: clear the item-rect vector)
#endif

    std::string title;                 // 0x20: text 0x46 "RACE OPTIONS"
    int unk30;                         // 0x30
    int unk34;                         // 0x34
    float textScaleX;                  // 0x38: screen width / 1024 * 32
    float textScaleY;                  // 0x3c: screen height / 768 * 16
    int unk40;                         // 0x40: -1 after Setup
    MenuLabel items[5];                // 0x44: texts 0x48 "Units", 0x49 "Ghost Car", 0x4c "Wildlife", 0x19a, 0x18 "Back"
    MenuLabel units[2];                // 0xf8: texts 0x1f "Metric", 0x20 "Imperial"
    MenuLabel onOff[2];                // 0x140: texts 2 "Disabled", 1 "Enabled"
    NetRace* net;                      // 0x188: network session serviced every frame (may be null)
};

#endif
