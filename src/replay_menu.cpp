// ReplayMenu (0x44b930-0x44d25f): the replay-list screen. Map: analysis/range-44b930.md; classes in
// include/replay_menu.h.
// Formerly src/unk_44b930.cpp.
// Work groups: FA-1 (lifecycle, Setup, Run, BuildRects, RefreshRecords, Draw: prefix FA1_), FA-2 (Frame),
// FA-3 (DrawField).
#include <string>
#include <stddef.h>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "replay_menu.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "service_menu.h"
#include "slot_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "hud_prims.h"
#include "game.h"

// ---- Group FA-1 ----
// A 2D point whose copy constructor is out of line (0x424300).
#include "hud_pair.h"
#include "mouse_cursor.h"
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct FA1_Point {
    FA1_Point() {}
    FA1_Point(const FA1_Point& other); // 0x424300
    ~FA1_Point() {}
    float x, y;
};
#endif
// The HUD rectangle as BuildRects calls it: constructor 0x4390a0 out of line.
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class FA1_Rect {
public:
    FA1_Rect(FA1_Point topLeft, HudPoint bottomRight); // 0x4390a0
    float f[5];
};
#endif

// Layout constants of the 1024x768 design space (kept as named constants: the original does not fold them).
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e19a0..0x4e19c4). Previous lines: commit e4b59d99.
static const float FA1_TOP = 262.0f;     // first row (0x4e19a0)
static const float FA1_PITCH = 42.0f;    // row pitch (0x4e19a4)
static const float FA1_TITLEX = 54.0f;    // Slot3 header text x (its own constant at 0x4e19a8)
static const float FA1_TITLEY = 142.0f;   // Slot3 header text y (0x4e19ac)
static const float FA1_BACKY = 610.0f;   // back text y (0x4e19b0)
static const float FA1_LEFT = 54.0f;     // title and back text x (0x4e19b4)
static const float FA1_COLX = 485.0f;    // replay column x (0x4e19b8)
static const float FA3_COLX = 485.0f;    // the record text's column x, a constant of its own beside the slots' (iteration 345) (0x4e19bc)
static const float FA3_RIGHT = 908.0f;    // DrawField: right-aligned value x (0x4e19c0)
#define FA1_ROWY 260.0f    // replay rows y
// FA1_MARGIN (20.0f) is the pooled literal 0x4e1654 in the original: written as the literal (iteration 188).
// FA1_TITLEW (420.0f) is the pooled literal 0x4e16a0 in the original: written as the literal (iteration 188).
// FA1_BACKW (200.0f) is the pooled literal 0x4e1648 in the original: written as the literal (iteration 187).
// FA1_SLOTW (430.0f) is the pooled literal 0x4e169c in the original: written as the literal (iteration 188).
// FA1_BACKMARGIN (10.0f) is the pooled literal 0x4e1330 in the original: written as the literal (iteration 188).

// ---- Group FA-2: Frame ----
struct FA2_Point {
    FA2_Point(float px, float py)
    {
        x = px;
        y = py;
    }
    ~FA2_Point() {}
    float x, y;
};
// File-local view of the Game object: the replay store at +0x2dd0 (Game::replayStore in game.h is an untyped
// GameReplays).
// 2026-12-15: the view is gone; MenuGame::replayStore (include/unk_450ee0.h) is the ReplayStore* at +0x2dd0.
#ifdef RT_LAYOUT_CHECKS
typedef char AssertReplayMenuGameStore[offsetof(Game, replayStore) == 0x2dd0 ? 1 : -1];
#endif
#define FA2_STORE (m_game->replayStore)


// ---- Group FA-3: DrawField ----
// 2026-12-24 (iteration 340): FA3_Str (a std::string stand-in) is retired: std::string, exact with the accessors of the record and SetColorObj as inline sites. Previous lines: commit 1a8123d8.

// FUNCTION: RALLYTROPHY 0x44b930
ReplayMenu::ReplayMenu()
{
    m_selected = 0;
    m_state = 0;
}

// FUNCTION: RALLYTROPHY 0x44b9a0
// SYMBOL: ??_GReplayMenu@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x44b9c0
ReplayMenu::~ReplayMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x44ba30
// original: FUN_0044ba30 (slot 1). y is declared after m_state = 1 and reused for label 1, which swaps the
// y is declared after m_state = 1 and reused for label 1: this orders the shared y temporary and the pointer slots.
// History: analysis/history/replay_menu.md
void ReplayMenu::Setup(Game* game)
{
    if (m_state) {
        return;
    }
    float x = FA1_LEFT * g_screenScale.x;
    m_game = game;
    m_state = 1;
    float y = FA1_TOP * g_screenScale.y;
    labels[0].text = GetText(0x19f);
    labels[0].x = x;
    labels[0].y = y;
    y = FA1_BACKY * g_screenScale.y;
    labels[1].text = GetText(0x18);
    labels[1].x = x;
    labels[1].y = y;
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x44bc00
int ReplayMenu::Run(Game* game)
{
    Setup(game);
    m_selected = 0;
    return Frame();
}

// FUNCTION: RALLYTROPHY 0x44bc30
// original: FUN_0044bc30. The mouse warp builds a temporary with an inline constructor and destructor (FA2_Point).
// The unused local std::string is only there for the frame layout and its inline constructor.
int ReplayMenu::Frame()
{
    Vec2 mouse;
    int done = 0;
    std::string unused;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int picked = 0;
    g_keyboardInput->ClearKeys();
    int first = 1;
    RefreshRecords();
    int wait = 0;
    while (PumpMessages(wait) && !done && !picked) {
        int hit;
        m_game->Update();
        mouse = MouseState::cursor;
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            hit = HitTest(mouse, 0, 9);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        int dir = 0;
        if (g_keyPressed[VK_ESCAPE]) {
            if (m_selected <= 1) {
                done = 1;
                continue;
            }
            m_selected = 0;
            dir = 1;
        } else if (g_keyPressed[VK_RETURN]) {
            if (m_selected == 1) {
                done = 1;
                continue;
            }
            if (m_selected == 0) {
                m_game->Play(1);
                m_selected = 2;
                float cx = m_items[2]->GetTopLeft().x +
                           (m_items[2]->GetBottomRight().x - m_items[2]->GetTopLeft().x) * 0.5f;
                float cy = m_items[2]->GetTopLeft().y +
                           (m_items[2]->GetBottomRight().y - m_items[2]->GetTopLeft().y) * 0.5f;
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                g_mouseInput->SetPosition((Vec2*)&FA2_Point(cx * sx, cy * sy));
            } else if (m_selected >= 2 && m_selected <= 9) {
                if (FA2_STORE->Load(m_selected - 2)) {
                    m_game->Play(1);
                    picked = 1;
                    continue;
                }
            }
        }
        if (g_keyPressed[VK_DOWN]) {
            dir++;
        } else if (g_keyPressed[VK_UP]) {
            dir--;
        }
        hit = HitTest(mouse, 0, 9);
        if (hit != -1 && dir == 0) {
            if (hit != m_selected) {
                m_game->Play(0);
            }
            m_selected = hit;
        }
        m_selected += dir;
        if (dir != 0) {
            m_game->Play(0);
        }
        if (m_selected < 0) {
            m_selected = 0;
        } else if (dir == 1 && m_selected == 2) {
            m_selected = dir;
        } else if (dir == -1 && m_selected == 1) {
            m_selected = 2;
        } else if (m_selected > 9) {
            m_selected = 9;
        }
        if (dir != 0) {
            float cx = m_items[m_selected]->GetTopLeft().x +
                       (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f;
            float cy = m_items[m_selected]->GetTopLeft().y +
                       (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition((Vec2*)&FA2_Point(cx * sx, cy * sy));
        }
        if (g_leftButtonPressed) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[1]->Contains(*g_mouseInput->GetPosition())) {
                done = 1;
                continue;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[0]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                m_selected = 2;
                float cx = m_items[2]->GetTopLeft().x +
                           (m_items[2]->GetBottomRight().x - m_items[2]->GetTopLeft().x) * 0.5f;
                float cy = m_items[2]->GetTopLeft().y +
                           (m_items[2]->GetBottomRight().y - m_items[2]->GetTopLeft().y) * 0.5f;
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                g_mouseInput->SetPosition((Vec2*)&FA2_Point(cx * sx, cy * sy));
            }
            hit = HitTest(mouse, 2, 9);
            if (hit != -1) {
                if (FA2_STORE->Load(hit - 2)) {
                    m_game->Play(1);
                    picked = 1;
                    continue;
                }
            }
        }
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
        Slot3(0);
#endif
        Draw(0);
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
    }
    int r = m_selected;
    if (done || g_quitRequested) {
        r = -1;
        m_game->Play(2);
    }
    return r;
}

// 2026-12-14 (iteration 187, reloccheck): right edges are width + left (the original's fld/fadd operand order).
// 2026-12-14 (iteration 187, reloccheck): the back rect's right edge is left + the pooled literal 200.0 (0x4e1648), not
// FA1_BACKW (now unused).
// FUNCTION: RALLYTROPHY 0x44c320
void ReplayMenu::BuildRects()
{
    float top;
    UIRect* rect;
    Vec2 a;
    Vec2 b;
    top = FA1_TOP - 20.0f;
    b.x = 420.0f + FA1_LEFT;
    a.x = FA1_LEFT;
    a.y = top;
    b.y = FA1_PITCH + top;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    b.x = FA1_LEFT + 200.0f;
    a.x = FA1_LEFT;
    a.y = FA1_BACKY - 10.0f;
    b.y = FA1_BACKY + FA1_PITCH;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    for (int i = 0; i < 8; i++) {
        b.x = 430.0f + FA1_COLX;
        a.x = FA1_COLX;
        a.y = i * FA1_PITCH + top;
        b.y = (i + 1) * FA1_PITCH + top;
        rect = new UIRect(a, b);
        m_items.push_back(rect);
    }
}

// FUNCTION: RALLYTROPHY 0x44c580
// original: FUN_0044c580
// The two rec->GetRally() reads must stay CSE partners; append the flagE label in each arm (not `s = flag ? .. : ..`) so
// rally takes edx. 908 is a static const FA3_RIGHT (const loaded first).
// History: analysis/history/replay_menu.md
void ReplayMenu::DrawField(int k)
{
    WrappedGlyphFont* text = m_game->rankText;
    std::string left;
    std::string right;
    Color color(TextColors::item.value);
    ReplayRecord* rec = &records[k];
    char buf[0x20];
    char dateBuf[0x20];
    if (rec->empty) {
        return;
    }
    float x = FA3_COLX * g_screenScale.x;
    float y = g_screenScale.y * 598.0f;
    left = GetText(0x9a);
    left += ": ";
    text->SetColorObj(color);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    x = FA3_RIGHT * g_screenScale.x - text->GetWidth(rec->driver, 0);
    text->Print(g_renderDevice, x, y, rec->driver, 0, 1.0f, 1.0f);
    y = g_screenScale.y * 18.0f + y;
    x = FA3_COLX * g_screenScale.x;
    left = GetText(0x61);
    left += ": ";
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    left = GetText(0x138 + rec->GetCarModel());
    x = FA3_RIGHT * g_screenScale.x - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    y = g_screenScale.y * 18.0f + y;
    x = FA3_COLX * g_screenScale.x;
    left = GetText(0xf9);
    left += ": ";
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    left = GetText(0xb4 + rec->GetRally());
    left += " ";
    BYTE flag = rec->IsArcadeMode();
    if (flag) {
        left += GetText(0x2a);
    } else {
        left += GetText(0x1b);
    }
    left += " ";
    int v = rec->GetStage();
    if (flag) {
        v -= m_game->trackSelect.GetFirstArcadeStage(rec->GetRally());
    }
    itoa(v, buf, 10);
    left += buf;
    x = FA3_RIGHT * g_screenScale.x - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    y = g_screenScale.y * 18.0f + y;
    x = FA3_COLX * g_screenScale.x;
    left = GetText(0x1a0);
    left += ": ";
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    if (rec->IsNetworkGame()) {
        left = GetText(0x1a2);
    } else {
        left = GetText(0x1a1);
    }
    x = FA3_RIGHT * g_screenScale.x - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    y = g_screenScale.y * 18.0f + y;
    x = FA3_COLX * g_screenScale.x;
    left = GetText(0x171);
    left += ": ";
    text->SetColorObj(color);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    GetDateFormatA(0x400, 0, &rec->date, NULL, dateBuf, 0x20);
    right = dateBuf;
    GetTimeFormatA(0x400, 0, &rec->date, NULL, dateBuf, 0x20);
    right += " / ";
    right += dateBuf;
    x = FA3_RIGHT * g_screenScale.x - text->GetWidth(right.c_str(), 0);
    text->Print(g_renderDevice, x, y, right.c_str(), 0, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x44cf80
void ReplayMenu::RefreshRecords()
{
    for (int i = 0; i < 8; i++) {
        FA2_STORE->Load(i, &records[i]);
    }
}

// 2026-12-14 (iteration 187, reloccheck): the title x is its own 54.0 constant (FA1_TITLEX, 0x4e19a8), not FA1_LEFT.
// FUNCTION: RALLYTROPHY 0x44cfb0
// original: FUN_0044cfb0 (vtable slot 3, Draw)
// Two Print calls (if/else on the record name, not a ternary argument), y loaded before x. `int sel = (i ==
// m_selected)` is computed before `Color col` is constructed; constants scaled const * scale. Vtable slot 3 (Draw).
// History: analysis/history/replay_menu.md
// 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1) (previous line `void ReplayMenu::Slot3(int skipPresent)`: commit bf7c959).
void ReplayMenu::Draw(int skipPresent)
{
    Game* game = m_game;
    WrappedGlyphFont* text = game->smallText;
    game->UpdateVideo();
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->EnableLights(0);
        game->DrawVideo(0);
        text->SetColorObj(Color(TextColors::title.value));
        text->scaleX = g_screenScale.x * 2.0f;
        text->scaleY = g_screenScale.y * 2.0f;
        text->Print(g_renderDevice, FA1_TITLEX * g_screenScale.x, FA1_TITLEY * g_screenScale.y, GetText(0x19e), 0, 1.0f, 1.0f);
        text->SetScale(g_screenScale.x, g_screenScale.y);
        game->DrawLineBox(480.0f, 240.0f);
        game->DrawLineLoadSave(480.0f, 590.0f);
        for (int i = 0; i < 10; i++) {
            int sel = (i == m_selected);
            Color col;
            col.value = sel ? TextColors::selected.value : TextColors::item.value;
            text->color.value = col.value;
            float x, y;
            if (i < 2) {
                y = labels[i].y;
                x = labels[i].x;
                text->Print(g_renderDevice, x, y, labels[i].text.c_str(), 0, 1.0f, 1.0f);
            } else {
                x = FA1_COLX * g_screenScale.x;
                y = ((i - 2) * FA1_PITCH + FA1_ROWY) * g_screenScale.y;
                if (records[i - 2].empty)
                    text->Print(g_renderDevice, x, y, GetText(0x27), 0, 1.0f, 1.0f);
                else
                    text->Print(g_renderDevice, x, y, records[i - 2].label, 0, 1.0f, 1.0f);
            }
        }
        if (m_selected > 1) {
            DrawField(m_selected - 2);
        }
        g_game->DrawMenuFrame(1, 1, 1, 1, 1, -1.0f);
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        if (skipPresent != 1) {
            g_renderDevice->Present();
        }
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x44d230
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x44d250
// SYMBOL: _$E33

// The linker folded this copy with RaceOptionsMenu::Release 0x43ff80 (2026-12-24, iteration 340).
void ReplayMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}
