/* SoundMenu (0x450ee0-0x45237f): the options screen "Engine / SoundEffects / Speech / Music / MenuMusic / Comments /
 * Back" and its MenuScreen base view. Map: analysis/range-450ee0.md section 1. Include after race.h and
 * rallytrophy.h. */
// Formerly include/unk_450ee0.h.
#ifndef MENU_SCREEN_H
#define MENU_SCREEN_H

// A HUD rectangle (0x14 bytes): corners and an enabled flag. Same class as the one race_mode.cpp declares locally.
class UIRect {
public:
    UIRect(Vec2 topLeft, Vec2 bottomRight);  // 0x4390a0 (out of line, 2026-12-24, iteration 343: src/unk_439080.cpp)
    ~UIRect();                                     // 0x48e660 (empty, called out of line)
    Vec2 GetTopLeft() { return topLeft; }         // 0x4243d0 (returns through a hidden pointer)
    Vec2 GetBottomRight() { return bottomRight; } // 0x4243f0
    int Contains(Vec2 point);                  // 0x4390d0: point in screen pixels
    void SetTopLeft(Vec2 point);               // 0x4295c0
    void SetBottomRight(Vec2 point);           // 0x4295d0
    void Disable() { enabled = 0; } // 2026-12-24 (iteration 346): name ours; was SetEnabled(int on), only called with 0. Previous line: commit 0a468f49.
    // 2026-12-24 (iteration 348): two corners, and the getters are inline members (four floats and out-of-line getters before): the budget they take in the
    // menus' Frame functions is the original's. Previous lines: commit 136fa465.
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
    void SetY(float py) { y = py; }
    void SetX(float px) { x = px; }
    // 2026-12-24 (iteration 348): name ours; inferred from GameScreen1E9C::Setup, whose five label rows need one inline call each. It replaces GetText
    // (iteration 340; nothing needs it with the inline getters of UIRect). Previous lines: commit 136fa465.
    void SetText(const char* label) { text = label; }
    // fakematch: 2026-12-24 (iteration 341): the two references keep the -1 store ahead of x's load, as in RaceOptionsMenu::Setup and
    // SoundMenu::Setup (0x451040); plain `unk20 = -1; SetX(px); SetY(py);` swaps these two instructions (7 bytes).
    void SetPos(float px, float py)
    {
        int& state = unk20;
        float& left = x;
        state = -1;
        left = px;
        SetY(py);
    }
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
// 2026-12-15 (iteration 206): was `class ReplayStore;                     // include/unk_44b930.h` (one replay store class now).
// The game object (DAT_0056b0c8) as the menu screens use it (module-local view; methods of other modules).
// 2026-12-16 (iteration 248): MenuGame is Game (include/unk_4303e0.h): GetScale / UpdateVideo / RenderVideo / DrawVideo (0x4329e0..0x432a60)
// read Game members (scale, unk139890, video, background), and every member of the view sits at Game's offset (slots 0x2008, save
// 0x2dcc, replayStore 0x2dd0, rankText 0x1390bc, text 0x1390c4 = Game::smallText, flags 0x1390f8, the four SoundSource members from
// 0x139224 0x70 apart); its other methods were already declared on Game. The screens keep the MenuGame name for the game they are
// set up with; the TUs that read its members include unk_4303e0.h. The view follows in `#if 0`.
// 2026-12-24 (iteration 348): the screens say Game now; the typedef MenuGame is gone. Previous lines: commit 136fa465.
#if 0
class MenuGame {
public:
    void Update();                     // 0x432c00: per-frame update
    void UpdateVideo();                // 0x432a10: advance the background video
    void RenderVideo();               // 0x432a40: draw the background video frame (if one is loaded)
    void DrawVideo(int flag);          // 0x432a60
    HudPoint* GetScale();              // 0x4329e0: sets and returns the (1, 1) pair at +0x1390cc
    void DrawLineBox(float a, float b); // 0x435de0
    void DrawLineLoadSave(float a, float b); // 0x435f50
    void DrawMenuFrame(int a, int b, int c, int d, int e, float f); // 0x435b60 (on DAT_0056b0c8)
    void DrawCursor(HudPoint position); // 0x435430: draw the cursor at a point
    // 2026-12-15 (iteration 206 merge): stand-in: the body is Game::FUN_00437770; this MenuGame declaration (carried over from the old
    // file-local MenuGame in unk_4856e0.cpp) names no function of its own. Lead: call it through Game once unk_4856e0.cpp includes unk_4303e0.h.
    // 2026-12-15 (iteration 241): its one caller (src/unk_4856e0.cpp) calls Game::FUN_00437770 now (that TU includes unk_4303e0.h). Old line:
#if 0
    int FUN_00437770(int a);           // 0x437770: second confirmation dialog (Game::FUN_00437770; ConfirmDialog 0x437220 is on GameView)
#endif
    SlotMenu* GetSlotMenu() { return (SlotMenu*)slotMenu; }
    BYTE unk0[0x2008];
    BYTE slotMenu[0x2dcc - 0x2008];    // 0x2008: SlotMenu (Game::slots)
    SaveGame* save;                    // 0x2dcc: the 0x614-byte save object
    // 2026-12-15 (iteration 206): was `ReplayStore* replayStore;          // 0x2dd0: the 0x70-byte replay store`
    ReplayFiles* replayStore;          // 0x2dd0: the 0x70-byte replay store
    BYTE unk2dd4[0x1390bc - 0x2dd4];
    // 2026-12-15 (iteration 235): the font members here and the Draw* text parameters below were TextRenderer* (the same class,
    // WrappedGlyphFont, include/glyph_font.h).
    WrappedGlyphFont* rankText;        // 0x1390bc: ranking / name text
    BYTE unk1390c0[4];
    // 2026-12-15: the Game ctor (0x430cf0) creates 0x1390c4 from fonts/mpFont32 (GameView / Game call it smallText) and
    // 0x1390c8 from mpfont32ariel; the menu screens' `text` is the mpFont32 one. A union with smallText and a named
    // 0x1390c8 member flipped SaveGame::LoadSlot (0x44d6a0), so the name stays `text` here.
    WrappedGlyphFont* text;            // 0x1390c4
    BYTE unk1390c8[0x1390f8 - 0x1390c8];
    Sprite* flags;                     // 0x1390f8: the flag sheet
    // The sound sources start at +0x139224 with a stride of 0x70: [0] move, [1] select, [2] back, [3] limit.
    void Play(int index) { ((GameSound*)((BYTE*)this + 0x139224 + index * 0x70))->FUN_0049b730(); }
};
#endif

class SpriteCell;                      // include/player_name_menu.h

// 2026-12-15 (iteration 227): HitPoint is Pair (0x424300) of include/hud_pair.h.
#include "hud_pair.h"
#if 0
#ifndef HITPOINT_DEFINED
#define HITPOINT_DEFINED
class HitPoint {
public:
    HitPoint(const HudPoint& other);   // 0x424300
    float x, y;
};
#endif
#endif

// Menu screen base class (0x20 bytes; ctor 0x4381c0, dtor 0x438210, vtable 0x4e16dc, 17 derived screens). Only the
// members and helpers the SoundMenu reads are named.
class MenuScreen {
public:
    MenuScreen();                      // 0x4381c0
    virtual ~MenuScreen();             // 0x438210 (deleting form 0x4381f0)
    virtual void Setup(Game* game) = 0;  // slot 1
    virtual void Release() = 0;        // slot 2
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused) = 0; // slot 3 (ret 4)
#endif
    virtual void Draw(int unused) = 0; // slot 3 (ret 4)
    void AdjustVolume(int* value, int delta); // 0x438be0: add delta, clamp to 0..100, play a sound
    void Toggle(int* value, int delta); // 0x438ca0
    void DrawSlider(float x, float y, int value, int selected); // 0x438700
    void DrawToggle(WrappedGlyphFont* text, MenuLabel* labels, float x, float y, float w, int selected, int value,
                    int a, int b);     // 0x438d80 (ret 0x24)
    void DrawCursor(Vec2 position); // 0x438f40
    // Drawing and input helpers (src/menu_screen.cpp)
    void DrawCellA(float x, float y, float w, float h, Color color, int flag); // 0x438240 (ret 0x18): left arrow cell
    void DrawCellB(float x, float y, float w, float h, Color color, int flag); // 0x4383b0 (ret 0x18): right arrow cell
    void DrawBar(float x, float y, float w, float h, int value); // 0x438520 (ret 0x14): slider bar
    void DrawSpinner(WrappedGlyphFont* text, std::string* label, float x, float y, float w, int enabled, Color color,
                     int value, int lo, int hi); // 0x438810: arrows around a centred label
    void DrawIconCell(WrappedGlyphFont* text, SpriteCell* cell, float x, float y, int selected, int icon, int a, int b); // 0x438990 (ret 0x20)
    void AdjustValue(int* value, int delta, int lo, int hi); // 0x438c40
    void DeleteItemRects();               // 0x438d00: clear and delete the item rectangles
    void DrawSelector(WrappedGlyphFont* text, std::string* value, float x, float y, float w, int selected, int current,
                      int lo, int hi); // 0x438dc0 (ret 0x24): value centred between the two arrows
#if 0
    int HitTest(HitPoint position, int first, int last); // 0x438f90
#endif
    int HitTest(Vec2 position, int first, int last); // 0x438f90
    void Begin(Game* game) { m_state = 1; m_game = game; }
    // 2026-12-24 (iteration 348): name ours; inferred from GameScreen11A4::LoadLayout: ten calls of a member around UIRect::Disable, with no other accessor in
    // the function, give the original's inline choice and load order. It replaces GetItems (iteration 346). Previous lines: commit 136fa465.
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
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);    // 0x4414c0 (folded)
#endif
    virtual void Draw(int unused) {}    // 0x4414c0 (folded)
    int Run(Game* game, NetRace* net); // 0x451430
    int Frame();                       // 0x451460
    void LoadLayout();                 // 0x451c10

    MenuLabel labels[2];               // 0x20: texts 2 and 1 ("off"/"on")
    MenuLabel head;                    // 0x68: text 0x5b
    MenuLabel items[7];                // 0x8c: texts 0x5c .. 0x18
    NetRace* net;                      // 0x188: network session serviced every frame (may be null)
};

class MouseInput;

#endif
