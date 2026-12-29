/* SoundMenu (0x450ee0-0x45237f): the options screen "Engine / SoundEffects / Speech / Music / MenuMusic / Comments /
 * Back" and its MenuScreen base view. Map: analysis/range-450ee0.md section 1. Include after race.h and
 * rallytrophy.h. */
#ifndef MENU_SCREEN_H
#define MENU_SCREEN_H

// A HUD rectangle (0x14 bytes): corners and an enabled flag. Same class as the one race_mode.cpp declares locally.
class UIRect {
public:
    UIRect(Vec2 topLeft, Vec2 bottomRight);  // 0x4390a0 (out of line, src/ui_rect.cpp)
    ~UIRect();                                     // 0x48e660 (empty, called out of line)
    Vec2 GetTopLeft() { return topLeft; }         // 0x4243d0 (returns through a hidden pointer)
    Vec2 GetBottomRight() { return bottomRight; } // 0x4243f0
    int Contains(Vec2 point);                  // 0x4390d0: point in screen pixels
    void SetTopLeft(Vec2 point);               // 0x4295c0
    void SetBottomRight(Vec2 point);           // 0x4295d0
    void Disable() { enabled = 0; } // name ours; only called with 0
    // Two corners and inline getters: the inline budget they take in the menus' Frame functions is the original's.
    Vec2 topLeft;
    Vec2 bottomRight;
    int enabled;
};

// One text slot of a menu screen (0x24 bytes): the label and its position. Constructor 0x430700 and destructor
// 0x430720 are the std::string ones.
class MenuLabel {
public:
    MenuLabel() {}
    ~MenuLabel() {}
    void SetX(float px) { x = px; }
    // Name ours; inferred from HighScoreMenu::Setup, whose five label rows need one inline call each.
    void SetText(const char* label) { text = label; }
    std::string text;                  // 0x00
    float width;                       // 0x10: text width in pixels (set by the menu manager's Setup)
    float height;                      // 0x14: text line height
    float x;                           // 0x18
    float y;                           // 0x1c
    int unk20;                         // 0x20 (-1 once set up)
};

class SlotMenu;                        // include/slot_menu.h
class SaveGame;                        // include/save_game.h
class ReplayFiles;                     // include/replay_files.h

class SpriteCell;                      // include/player_name_menu.h

#include "hud_pair.h"

// Menu screen base class (0x20 bytes; ctor 0x4381c0, dtor 0x438210, vtable 0x4e16dc, 17 derived screens). Only the
// members and helpers the SoundMenu reads are named.
class MenuScreen {
public:
    MenuScreen();                      // 0x4381c0
    virtual ~MenuScreen();             // 0x438210 (deleting form 0x4381f0)
    virtual void Setup(Game* game) = 0;  // slot 1
    virtual void Release() = 0;        // slot 2
    virtual void Draw(int unused) = 0; // slot 3 (ret 4)
    void AdjustVolume(int* value, int delta); // 0x438be0: add delta, clamp to 0..100, play a sound
    void Toggle(int* value, int delta); // 0x438ca0
    void DrawSlider(float x, float y, int value, int selected); // 0x438700
    void DrawToggle(WrappedGlyphFont* text, MenuLabel* labels, float x, float y, float w, int selected, int value,
                    int a, int b);     // 0x438d80 (ret 0x24)
    void DrawCursor(Vec2 position); // 0x438f40
    // Drawing and input helpers (src/menu_screen.cpp)
    void DrawLeftArrow(float x, float y, float w, float h, Color color, int flag); // 0x438240 (ret 0x18): left arrow cell
    void DrawRightArrow(float x, float y, float w, float h, Color color, int flag); // 0x4383b0 (ret 0x18): right arrow cell
    void DrawBar(float x, float y, float w, float h, int value); // 0x438520 (ret 0x14): slider bar
    void DrawSpinner(WrappedGlyphFont* text, std::string* label, float x, float y, float w, int enabled, Color color,
                     int value, int lo, int hi); // 0x438810: arrows around a centred label
    void DrawIconCell(WrappedGlyphFont* text, SpriteCell* cell, float x, float y, int selected, int icon, int a, int b); // 0x438990 (ret 0x20)
    void AdjustValue(int* value, int delta, int lo, int hi); // 0x438c40
    void DeleteItemRects();               // 0x438d00: clear and delete the item rectangles
    void DrawSelector(WrappedGlyphFont* text, std::string* value, float x, float y, float w, int selected, int current,
                      int lo, int hi); // 0x438dc0 (ret 0x24): value centred between the two arrows
    int HitTest(Vec2 position, int first, int last); // 0x438f90
    void Begin(Game* game) { m_state = 1; m_game = game; }
    // Name ours; inferred from GameSettingsMenu::LoadLayout: ten calls of a member around UIRect::Disable, with no other accessor in
    // the function, give the original's inline choice and load order.
    void DisableItem(int item) { m_items[item]->Disable(); }
    int m_state;                       // 0x04: 1 once Setup has run
    int m_selected;                    // 0x08
    Game* m_game;                  // 0x0c
    std::vector<UIRect*> m_items;      // 0x10
};

// The options screen (0x18c bytes, embedded in the menu manager at +0x750; vtable 0x4e1a7c).
class SoundMenu : public MenuScreen {
public:
    SoundMenu();                       // 0x450ee0
    virtual ~SoundMenu();              // 0x450f90 (deleting form 0x450f70)
    virtual void Setup(Game* game); // 0x451040
    virtual void Release();            // 0x43ff80 (folded with the other screens' copies)
    virtual void Draw(int unused) {}    // 0x4414c0 (folded)
    int Run(Game* game, NetRace* net); // 0x451430
    int Frame();                       // 0x451460
    void LoadLayout();                 // 0x451c10

    MenuLabel labels[2];               // 0x20: texts 2 and 1 ("off"/"on")
    std::string title;                 // 0x68: text 0x5b
    int unk78[2];                      // 0x78
    float titleX;                      // 0x80
    float titleY;                      // 0x84
    int unk88;                         // 0x88: -1 after Setup
    MenuLabel items[7];                // 0x8c: texts 0x5c .. 0x18
    NetRace* net;                      // 0x188: network session serviced every frame (may be null)
};

class MouseInput;

#endif
