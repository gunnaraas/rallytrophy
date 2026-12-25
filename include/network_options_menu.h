/* MenuScreenA48: the MenuManager embedded menu at +0xa48 (0x2ac bytes). */
// Formerly include/unk_439170.h.
#ifndef NETWORK_OPTIONS_MENU_H
#define NETWORK_OPTIONS_MENU_H

#include "menu_screen.h"

// 2026-12-24 (iteration 348): was MenuScreenA48 (available cars, kickout time, ghost mode, damage of a network race; sent with HostSendSettings). Previous lines: commit 136fa465.
class NetworkOptionsMenu : public MenuScreen {
public:
    NetworkOptionsMenu();
    virtual ~NetworkOptionsMenu();
    virtual void Setup(Game* game);
    virtual void Release();
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);
#endif
    virtual void Draw(int unused) {}
    int Run(Game* game, NetRace* net);
    int Frame();                  // 0x4398e0
    void BuildRects();            // 0x43a080
// 2026-12-15 (iteration 232): the phantom declaration of MenuScreen::AdjustValue (FUN_00438c40) removed; calls resolve to MenuScreen (include/unk_450ee0.h). Removing every MenuScreen-method phantom of the
// screen headers winmain.cpp includes (-61 symbols) keeps FUN_004a2440 0x4a2440 exact (NOTES iteration 232). Old lines:
#if 0
    void FUN_00438c40(int* value, int delta, int lo, int hi); // 0x438c40 (MenuScreen method)
#endif
    void DrawSetup();

    MenuLabel items[5];        // +0x20
    MenuLabel onOff[2];        // +0xd4
    MenuLabel availableCarsTexts[4]; // +0x11c
    MenuLabel kickoutTimeTexts[7]; // +0x1ac
    NetRace* net;                 // +0x2a8: network session serviced every frame (may be null)
};

#endif
