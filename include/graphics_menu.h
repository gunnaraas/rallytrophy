/* MenuScreen2A8 (0x4295c0-0x42c2af): the graphics/detail options screen embedded in the menu manager at +0x2a8,
 * size 0x4a8, vtable 0x4e15b4 {0x429740, Setup 0x4298c0, Release 0x43ff80, Slot3 0x4414c0}. Map:
 * analysis/range-4266c0.md module 3. Include after race.h, rallytrophy.h and menu_screen.h (MenuScreen,
 * MenuLabel, Game). Member layout from the constructor/destructor and their unwind tables (FuncInfo 0x4e7090,
 * 0x4e70f8: state 1 = title, states 2-9 = the eight label arrays). */
// Formerly include/unk_4295c0.h.
#ifndef GRAPHICS_MENU_H
#define GRAPHICS_MENU_H

// 2026-12-24 (iteration 348): was MenuScreen2A8 (data/menu/graphicsmenu.ini). Previous lines: commit 136fa465.
class GraphicsMenu : public MenuScreen {
public:
    GraphicsMenu();                   // 0x4295f0
    virtual ~GraphicsMenu();          // 0x429760 (deleting form 0x429740)
    virtual void Setup(Game* game); // 0x4298c0
    virtual void Release();            // 0x43ff80 (folded with the other screens' copies)
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);    // 0x4414c0 (empty, folded)
#endif
    virtual void Draw(int unused) {}    // 0x4414c0 (empty, folded)
    void ApplyDetailSettings(int arg);        // 0x42a210: apply the detail settings (reached through MenuManager 0x43cb50)
    int Run(Game* game, NetRace* net); // 0x42a2c0
    int Frame();                       // 0x42a330
    void LoadLayout();                 // 0x42aee0

    std::string title;                 // 0x20: text 0x4d
    int unk30;                         // 0x30
    int unk34;                         // 0x34
    float titleX;                      // 0x38: screen width / 1024 * 32
    float titleY;                      // 0x3c: screen height / 768 * 16
    int unk40;                         // 0x40: -1 after Setup
    MenuLabel items[9];                // 0x44: texts 0x4e, 0x4f, 0x53, 0x55, 0x54, 0x52, 0x51, 0x50, 0x18 "Back"
    MenuLabel values188[3];            // 0x188: texts 4, 5, 6
    MenuLabel trackDetailTexts[4];     // 0x1f4: texts 4, 5, 6, 8
    MenuLabel carDetailTexts[5];       // 0x284: texts 3, 4, 5, 6, 8
    MenuLabel onOff[2];                // 0x338: texts 2 "Disabled", 1 "Enabled"
    MenuLabel alphaBlendingTexts[2];   // 0x380: texts 4, 6
    MenuLabel effectDetailTexts[3];    // 0x3c8: texts 2, 4, 6
    MenuLabel reflectionTexts[3];      // 0x434: texts 2, 0x58, 0x5a
    NetRace* net;                      // 0x4a0: network session (set by Run)
    int maxReflections;                // 0x4a4: 2 if DAT_005012e8, else 1 if DAT_005012ec, else 0 (set by Run)
};

#endif
