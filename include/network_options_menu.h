/* NetworkOptionsMenu: the MenuManager embedded menu at +0xa48 (0x2ac bytes). */
#ifndef NETWORK_OPTIONS_MENU_H
#define NETWORK_OPTIONS_MENU_H

#include "menu_screen.h"

// Available cars, kickout time, ghost mode and damage of a network race (sent with HostSendSettings).
class NetworkOptionsMenu : public MenuScreen {
public:
    NetworkOptionsMenu();
    virtual ~NetworkOptionsMenu();
    virtual void Setup(Game* game);
    virtual void Release();
    virtual void Draw(int unused) {}
    int Run(Game* game, NetRace* net);
    int Frame();                  // 0x4398e0
    void BuildRects();            // 0x43a080
    void DrawSetup();

    MenuLabel items[5];        // +0x20
    MenuLabel onOff[2];        // +0xd4
    MenuLabel availableCarsTexts[4]; // +0x11c
    MenuLabel kickoutTimeTexts[7]; // +0x1ac
    NetRace* net;                 // +0x2a8: network session serviced every frame (may be null)
};

#endif
