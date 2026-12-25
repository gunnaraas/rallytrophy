// MenuScreenA48 (0x439170-0x43a38f): embedded in MenuManager at +0xa48.
// Formerly src/unk_439170.cpp.
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "network_options_menu.h"
#include <string.h>
#include <vector>
#include <math.h>
#include <stdlib.h>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "service_menu.h"
#include "slot_menu.h"
#include "race_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "hud_prims.h"
#include "game.h"


// ---- from group draft Z3 ----
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e1704..0x4e1724). Previous lines: commit e4b59d99.
static const float kFirstRowY = 262.0f;  // 0x4e1704
static const float kRowStep = 42.0f;  // 0x4e1708
static const float kTextX = 54.0f;  // 0x4e170c
static const float kListX = 520.0f;    // 0x4e1710
static const float kTitleX = 54.0f;    // 0x4e1714 (.rdata in the original: a read-only constant, still loaded first: fld const; fmul scale)
static const float kTitleY = 142.0f;   // 0x4e1718
static const float kListWidth = 400.0f;     // 0x4e171c
static const float kBackY = 610.0f;  // 0x4e1720


// ---- from group draft Z4 ----



#include "hud_pair.h"
#include "mouse_cursor.h"
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct NR_Point {
    NR_Point() {}
    NR_Point(const NR_Point& other);
    ~NR_Point() {}
    float x, y;
};
#endif
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class NR_Rect {
public:
    NR_Rect(NR_Point upper, HudPoint lower);
    float fields[5];
};
#endif
// NR_Margin (10.0f) is the pooled literal 0x4e1330 in the original: written as the literal (iteration 188).

// FUNCTION: RALLYTROPHY 0x439170
NetworkOptionsMenu::NetworkOptionsMenu()
{
    m_selected = 0;
}

// FUNCTION: RALLYTROPHY 0x439230
// SYMBOL: ??_GNetworkOptionsMenu@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x439250
NetworkOptionsMenu::~NetworkOptionsMenu()
{
    Release();
}


// 2026-12-24 (iteration 340): NS_String (a std::string stand-in) is retired: std::string with MenuLabel::SetX/SetY gives the same code. Previous lines: commit 1a8123d8.
// NS_X is NR_X: one static serves both menus (the original has one literal, iteration 188).
// NS_Y is NR_Y: one static serves both menus (the original has one literal, iteration 188).
// NS_Step is NR_Step: one static serves both menus (the original has one literal, iteration 188).

/* FUNCTION: RALLYTROPHY 0x439310 */
// Exact 1401-byte match / 64 relocations. First four assigns remain calls.
// Operand audit: docs/analysis/network-options-setup.md.
void NetworkOptionsMenu::Setup(Game* game)
{
    if (m_state) return;
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    items[0].text = GetText(0x119);
    items[1].text = GetText(0x11a);
    items[2].text = GetText(0x11c);
    items[3].text = GetText(0x11b);
    items[4].text = GetText(0x18);
    onOff[0].text = GetText(2);
    onOff[1].text = GetText(1);
    availableCarsTexts[0].text = GetText(9);
    availableCarsTexts[1].text = GetText(10);
    availableCarsTexts[2].text = GetText(11);
    availableCarsTexts[3].text = GetText(0x26);
    kickoutTimeTexts[0].text = GetText(0x28);
    kickoutTimeTexts[1].text = "0.5s";
    kickoutTimeTexts[2].text = "1.0s";
    kickoutTimeTexts[3].text = "1.5s";
    kickoutTimeTexts[4].text = "2.0s";
    kickoutTimeTexts[5].text = "2.5s";
    kickoutTimeTexts[6].text = "3.0s";
    float y = kFirstRowY * sy;
    float x = kTextX * sx;
    float step = kRowStep * sy;
    for (int i = 0; i < 5; ++i) {
        items[i].unk20 = -1;
        items[i].SetX(x);
        items[i].y = y;
        y += step;
    }
    Begin(game);
    items[4].y = kBackY * sy;
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x439890
int NetworkOptionsMenu::Run(Game* game, NetRace* session)
{
    net = session;
    Setup(game);
    int result;
    do {
        result = Frame();
    } while (result != -1);
    if (g_race.networkGame && g_netSession) g_netSession->HostSendSettings();
    return -1;
}

// FUNCTION: RALLYTROPHY 0x4398e0
// original: FUN_004398e0 (thiscall; MenuScreenA48::Frame)
// Title colour through the inline SetColorObj(Color(...)); the item (1, 1) scale object is assigned in both arms
// of the
// selected test (reference-count slot rule, see NOTES).
// History: analysis/history/network_options_menu.md
int NetworkOptionsMenu::Frame()
{
    int done = 0;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    int clicked = 0;
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    g_keyboardInput->ClearKeys();
    WrappedGlyphFont* text = m_game->smallText;
    int first = 1;
    int wait = 0;
    while (PumpMessages(wait) && !done && !clicked) {
        if (net) {
            net->ServiceNetwork();
        }
        m_game->Update();
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            for (int i = 0; i < 5; i++) {
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                if (m_selected != i && m_items[i]->Contains(*g_mouseInput->GetPosition())) {
                    m_selected = i;
                }
            }
        }
        if (g_keyPressed[VK_ESCAPE]) {
            done = 1;
        }
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        if (g_keyPressed[VK_RETURN]) {
            if (m_selected == 4) {
                done = 1;
            } else {
                m_game->Play(1);
                clicked = 1;
            }
            continue;
        }
        int dir = 0;
        if (g_keyPressed[VK_DOWN]) {
            dir = 1;
        }
        if (g_keyPressed[VK_UP]) {
            dir--;
        }
        if (dir != 0) {
            m_game->Play(0);
            int sel = m_selected + dir;
            m_selected = sel;
            if (sel < 0) {
                m_selected = 4;
            } else if (sel >= 5) {
                m_selected = 0;
            }
            int cx = (int)(m_items[m_selected]->GetTopLeft().x +
                           (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y +
                           (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            SetCursorPos((int)(cx * sx), (int)(cy * sy));
        }
        for (int i = 0; i < 5; i++) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_selected != i && m_items[i]->Contains(*g_mouseInput->GetPosition())) {
                m_selected = i;
                m_game->Play(0);
            }
        }
        dir = 0;
        if (g_keyPressed[VK_LEFT]) {
            dir = -1;
        }
        if (g_keyPressed[VK_RIGHT]) {
            dir++;
        }
        if (g_leftButtonPressed) {
            Vec2 mouse = MouseState::cursor;
            if (m_items[5]->Contains(mouse)) {
                dir--;
            } else if (m_items[6]->Contains(mouse)) {
                dir++;
            }
            if (m_selected == 4) {
                done = 1;
                continue;
            }
        }
        if (dir != 0 && (unsigned)m_selected <= 3) {
            switch (m_selected) {
            case 0:
                Toggle(&g_options.damageEffects, dir);
                break;
            case 1:
                Toggle(&g_options.ghostMode, dir);
                break;
            case 2:
                AdjustValue(&g_options.availableCars, dir, 0, 3);
                break;
            case 3:
                AdjustValue(&g_options.kickoutTime, dir, 0, 6);
                break;
            }
        }
        Game* game = m_game;
        game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->EnableLights(0);
            game->DrawVideo(0);
            text->SetColorObj(Color(TextColors::title.value));
            text->scaleX = g_screenScale.x * 2.0f;
            text->scaleY = g_screenScale.y * 2.0f;
            text->Print(g_renderDevice, kTitleX * g_screenScale.x, kTitleY * g_screenScale.y, GetText(0x3f), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScale.x, g_screenScale.y);
            game->DrawLineBox(517.0f, 243.0f);
            Vec2 scale = *game->GetScale();
            for (int i = 0; i < 5; i++) {
                int selected = (i == m_selected);
                Color col;
                Vec2 one;
                if (selected) { col.value = TextColors::selected.value; one.x = 1.0f; one.y = 1.0f; }
                else { col.value = TextColors::item.value; one.x = 1.0f; one.y = 1.0f; }
                text->color.value = col.value;
                text->Print(g_renderDevice, items[i].x, items[i].y, items[i].text.c_str(), 0, one.x, one.y);
                Vec2 pos;
                pos.x = kListX * g_screenScale.x;
                pos.y = items[i].y;
                switch (i) {
                case 0:
                    DrawToggle(text, onOff, pos.x, pos.y, kListWidth * sx, selected, g_options.damageEffects, 0, 1);
                    break;
                case 1:
                    DrawToggle(text, onOff, pos.x, pos.y, kListWidth * sx, selected, g_options.ghostMode, 0, 1);
                    break;
                case 2:
                    DrawToggle(text, availableCarsTexts, pos.x, pos.y, kListWidth * sx, selected, g_options.availableCars, 0, 3);
                    break;
                case 3:
                    DrawToggle(text, kickoutTimeTexts, pos.x, pos.y, kListWidth * sx, selected, g_options.kickoutTime, 0, 6);
                    break;
                }
            }
            g_game->DrawMenuFrame(1, 4, 0, 1, 1, -1.0f);
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DrawCursor(*g_mouseInput->GetPosition());
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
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

/* FUNCTION: RALLYTROPHY 0x43a080 */
// Exact 727-byte match / 38 relocations; all 16 calls and 18 float operands audited.
// Evidence: docs/analysis/network-options-rects.md.
void NetworkOptionsMenu::BuildRects()
{
    Vec2 top, bottom;
    float y = kFirstRowY - 10.0f;
    UIRect* r;
    for (int i = 0; i < 4; ++i) {
        top.x = kTextX;
        bottom.x = kTextX + 960.0f;
        top.y = y + (float)i * kRowStep;
        bottom.y = y + (float)(i + 1) * kRowStep;
        r = new UIRect(top, bottom);
        m_items.push_back(r);
    }
    top.x = kTextX;
    top.y = 607.0f;
    bottom.x = kTextX + 420.0f;
    bottom.y = kRowStep * 607.0f;
    r = new UIRect(top, bottom);
    m_items.push_back(r);
    top.x = 500.0f;
    bottom.x = 550.0f;
    top.y = kFirstRowY;
    bottom.y = kFirstRowY + 221.0f;
    r = new UIRect(top, bottom);
    m_items.push_back(r);
    top.x = 900.0f;
    bottom.x = 950.0f;
    top.y = kFirstRowY;
    bottom.y = kFirstRowY + 221.0f;
    r = new UIRect(top, bottom);
    m_items.push_back(r);
}

// FUNCTION: RALLYTROPHY 0x43a360
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x43a380
// SYMBOL: _$E33

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
// 2026-12-24 (iteration 343): MenuScreenA48::Draw is defined in the class (0x4414c0 is the inline copy, tools/link.py --list folds).

// The linker folded this copy with RaceOptionsMenu::Release 0x43ff80 (2026-12-24, iteration 340).
void NetworkOptionsMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}
