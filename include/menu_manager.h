/* MenuManager (0x43c590-0x43d73f): the top-level menu screen (six root labels), a MenuScreen subclass embedded in the
 * Game object at +0x2df4, size 0xcf8, vtable 0x4e17c8. It embeds five more screens and dispatches to them by the
 * selected index. Map: analysis/range-43c590.md. Include after race.h, rallytrophy.h, menu_screen.h and
 * race_options_menu.h and network_options_menu.h (MenuScreen, MenuLabel, Game, RaceOptionsMenu, NetworkOptionsMenu). SoundMenu is declared
 * in menu_screen.h. */
#ifndef MENU_MANAGER_H
#define MENU_MANAGER_H

#include "graphics_menu.h"     // GraphicsMenu (the screen at +0x2a8)

// The control-settings screen (data/menu/controlmenu.ini).
class ControlMenu : public MenuScreen {   // 0x16c bytes at manager+0x8dc
public:
    ControlMenu();                   // 0x424410
    virtual ~ControlMenu();          // 0x4244d0
    virtual void Setup(Game* game);
    virtual void Release();
    virtual void Draw(int unused) {}
    int Run(Game* game, NetRace* net);   // 0x424920
    int Frame();                       // 0x424960
    void LoadLayout();                 // 0x425220
    std::string title;                 // 0x20
    int unk30;                         // 0x30
    int unk34;                         // 0x34
    float titleX;                      // 0x38: screen width / 1024 * 32 (as MenuManager)
    float titleY;                      // 0x3c: screen height / 768 * 16
    int unk40;                         // 0x40: -1 after Setup
    MenuLabel onOff[2];                // 0x44
    MenuLabel items[6];                // 0x8c
    int unk164;                        // 0x164: never used
    NetRace* net;                      // 0x168: serviced every frame in Frame (set by Run)
};
class MenuManager : public MenuScreen {
public:
    MenuManager();                     // 0x43c590 (deleting form 0x43c660)
    virtual ~MenuManager();            // 0x43c680
    virtual void Setup(Game* game); // 0x43c770
    virtual void Release();            // 0x43cae0
    virtual void Draw(int unused) {}    // 0x4414c0 (empty, folded with the other screens' copies)
    void ApplyDetailSettings(int arg);        // 0x43cb50: forwards to GraphicsMenu::ApplyDetailSettings 0x42a210
    int Run(Game* game, NetRace* net_); // 0x43cb70
    int Frame();                       // 0x43cc50
    void BuildRects();                 // 0x43d1b0

    std::string title;                 // 0x20: text 0x3a
    int unk30;                         // 0x30
    int unk34;                         // 0x34
    float titleX;                      // 0x38: screen width / 1024 * 32
    float titleY;                      // 0x3c: screen height / 768 * 16
    int unk40;                         // 0x40: -1 after Setup
    MenuLabel items[6];                // 0x44: texts 0x3b .. 0x3f and 0x18 "Back"
    RaceOptionsMenu raceOptions;       // 0x11c
    GraphicsMenu graphics;            // 0x2a8
    SoundMenu sound;                   // 0x750
    ControlMenu controls;            // 0x8dc
    NetworkOptionsMenu networkOptions;      // 0xa48
    NetRace* net;                      // 0xcf4: network session serviced every frame (may be null)
};

#endif
