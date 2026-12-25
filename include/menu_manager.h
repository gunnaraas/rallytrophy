/* MenuManager (0x43c590-0x43d73f): the top-level menu screen (six root labels), a MenuScreen subclass embedded in the
 * Game object at +0x2df4, size 0xcf8, vtable 0x4e17c8. It embeds five more screens and dispatches to them by the
 * selected index. Map: analysis/range-43c590.md. Include after race.h, rallytrophy.h, menu_screen.h and
 * race_options_menu.h and network_options_menu.h (MenuScreen, MenuLabel, Game, RaceOptionsMenu, MenuScreenA48). SoundMenu is declared
 * in menu_screen.h. */
// Formerly include/unk_43c590.h.
#ifndef MENU_MANAGER_H
#define MENU_MANAGER_H

#include "graphics_menu.h"     // GraphicsMenu (the screen at +0x2a8)

// The embedded screen whose module are not reconstructed yet: only the constructor, destructor and Setup slot
// the manager calls are named; the rest of the object is padding of the right size. Their vtables and members are
// unknown (the Release/Slot3 slots are declared to keep the MenuScreen interface complete).
// 2026-12-24 (iteration 348): was MenuScreen8DC (data/menu/controlmenu.ini). Previous lines: commit 136fa465.
class ControlMenu : public MenuScreen {   // 0x16c bytes at manager+0x8dc
public:
    ControlMenu();                   // 0x424410
    virtual ~ControlMenu();          // 0x4244d0
    virtual void Setup(Game* game);
    virtual void Release();
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);
#endif
    virtual void Draw(int unused) {}
#if 0   // 2026-12-15 (iteration 235): 0x4243b0 is WrappedGlyphFont::SetColor (include/glyph_font.h); no caller used this name
    void SetValue120(int v);           // 0x4243b0
#endif
    int Run(Game* game, NetRace* net);   // 0x424920
    int Frame();                       // 0x424960
    void LoadLayout();                 // 0x425220
    std::string title;                 // 0x20
    int unk30[2];                      // 0x30
    float titleX;                      // 0x38: screen width / 1024 * 32 (as MenuManager)
    float titleY;                      // 0x3c: screen height / 768 * 16
    int unk40;                         // 0x40: -1 after Setup
    MenuLabel onOff[2];                // 0x44
    MenuLabel items[6];                // 0x8c
    int unk164;                        // 0x164
    NetRace* net;                      // 0x168: serviced every frame in Frame (set by Reset)
};
class MenuManager : public MenuScreen {
public:
    MenuManager();                     // 0x43c590 (deleting form 0x43c660)
    virtual ~MenuManager();            // 0x43c680
    virtual void Setup(Game* game); // 0x43c770
    virtual void Release();            // 0x43cae0
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);    // 0x4414c0 (empty, folded with the other screens' copies)
#endif
    virtual void Draw(int unused) {}    // 0x4414c0 (empty, folded with the other screens' copies)
    void ApplyDetailSettings(int arg);        // 0x43cb50: forwards to 0x42a210 with this + 0x2a8 (ret 4)
// 2026-12-15 (iteration 232): the phantom declaration of MenuScreen::DeleteItemRects removed; calls resolve to MenuScreen (include/unk_450ee0.h). Removing every MenuScreen-method phantom of the
// screen headers winmain.cpp includes (-61 symbols) keeps FUN_004a2440 0x4a2440 exact (NOTES iteration 232). Old lines:
#if 0
    void DeleteItemRects();               // 0x438d00 (MenuScreen method)
#endif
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
