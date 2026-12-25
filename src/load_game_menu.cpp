// GameScreen24FC (0x42e930-0x4303df): the second eight-slot list screen embedded in the Game object at +0x24fc.
// Formerly src/unk_42e930.cpp.
// Map: analysis/range-4266c0.md module 5; class in include/load_game_menu.h.
// Work groups: H5a (lifecycle, Setup, Run, module end: prefix H5a_), and the others.
#include <string>
#include <stddef.h>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "hud_prims.h"
#include "slot_menu.h"
#include "load_game_menu.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "save_game.h"
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"
#include "mouse_cursor.h"

// ---- Group H5a ----
// Layout constants of the 1024x768 design space (the same values as SlotMenu's: 0x4e1678, 0x4e1664, 0x4e1674,
// 0x4e167c, 0x4e1698, 0x4e1668).
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e1664..0x4e1688). Previous lines: commit e4b59d99.
static const float H5a_TOP = 262.0f;     // title y (0x4e1664)
static const float H5a_PITCH = 42.0f;    // row pitch (0x4e1668)
static const float H5a_TITLEX = 54.0f;   // Draw's header text x (0x4e166c, a constant of its own beside H5a_LEFT 0x4e1678)
static const float H5a_TITLEY = 142.0f;  // Draw's header text y (0x4e1670)
static const float H5a_BACKY = 610.0f;   // back text y (0x4e1674)
static const float H5a_LEFT = 54.0f;     // title and back text x (0x4e1678)
static const float H5a_COLX = 485.0f;    // slot column x (0x4e167c)
static const float H5d_COLX = 485.0f;    // the record text's column x, a constant of its own beside the slots' (iteration 345) (0x4e1680)
static const float H5d_RIGHT = 908.0f;   // right-aligned record text x (0x4e1684)
static const float H5a_ROWY = 260.0f;    // slot rows y


// ---- from group draft H5b ----
// 2026-12-15 (iteration 203): H5b_WarpPoint is WarpPoint in include/hud_prims.h.
// File-local view of the Game object: the save object at +0x2dcc (Game::save in game.h is an untyped GameSave).
// 2026-12-15: the view is gone; MenuGame::save (include/unk_450ee0.h) is the SaveGame* at +0x2dcc.
#ifdef RT_LAYOUT_CHECKS
typedef char AssertSaveMenuGameSave[offsetof(Game, save) == 0x2dcc ? 1 : -1];
#endif
#define H5B_SAVE (m_game->save)


// ---- from group draft H5c ----

// ---- from group draft H5d ----
// 2026-12-24 (iteration 340): H5d_Str (a std::string stand-in) is retired: std::string, exact with the accessors of the record and SetColorObj as inline sites. Previous lines: commit 1a8123d8.

// FUNCTION: RALLYTROPHY 0x42e930
GameScreen24FC::GameScreen24FC()
{
    m_selected = 0;
    m_state = 0;
}

// FUNCTION: RALLYTROPHY 0x42e9a0
// SYMBOL: ??_GGameScreen24FC@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x42e9c0
GameScreen24FC::~GameScreen24FC()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x42ea30
// Evidence: ev_770eda4b60286cc6c214e118b921ed6fb5aefc20b39f35b4307f40cb67f601e4.
// Store the game pointer before float setup and reuse y for target stack slots.
void GameScreen24FC::Setup(Game* game)
{
    if (m_state) {
        return;
    }
    m_game = game;
    m_state = 1;
    float x = H5a_LEFT * g_screenScale.x;
    float y = H5a_TOP * g_screenScale.y;
    labels[0].text = GetText(0x99);
    labels[0].x = x;
    labels[0].y = y;
    y = H5a_BACKY * g_screenScale.y;
    labels[1].text = GetText(0x18);
    labels[1].x = x;
    labels[1].y = y;
    float sx = H5a_COLX * g_screenScale.x;
    float sy = g_screenScale.y * 260.0f; // literal preserves target global/constant operand order
    float step = H5a_PITCH * g_screenScale.y;
    for (int i = 2; i < 10; i++) {
        labels[i].x = sx;
        labels[i].y = sy;
        sy += step;
    }
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x42ec40
int GameScreen24FC::Run(Game* game)
{
    Setup(game);
    m_selected = 0;
    return Frame();
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// original: FUN_0042ec70
// FUNCTION: RALLYTROPHY 0x42ec70
int GameScreen24FC::Frame()
{
    Vec2 mouse;
    int done = 0;
    std::string unused;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int clicked = 0;
    g_keyboardInput->ClearKeys();
    int first = 1;
    RefreshSlots();
    int wait = 0;
    while (PumpMessages(wait) && !done && !clicked) {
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
                g_mouseInput->SetPosition((Vec2*)&WarpPoint(cx * sx, cy * sy));
            } else if (m_selected >= 2 && m_selected <= 9) {
                if (H5B_SAVE->LoadSlot(m_selected - 2)) {
                    m_game->Play(1);
                    clicked = 1;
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
            g_mouseInput->SetPosition((Vec2*)&WarpPoint(cx * sx, cy * sy));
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
                g_mouseInput->SetPosition((Vec2*)&WarpPoint(cx * sx, cy * sy));
            }
            hit = HitTest(mouse, 2, 9);
            if (hit != -1) {
                if (H5B_SAVE->LoadSlot(hit - 2)) {
                    m_game->Play(1);
                    clicked = 1;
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

// 2026-12-15 (iteration 203): H5f_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): H5f_Rect is HudRectNew in include/hud_prims.h.
// 2026-12-14 (iteration 187, reloccheck): the title rect bottom is pitch + top (was TOP + top), the back rect bottom is
// pitch + backY and the column rect is 430 wide (was PITCH): same bytes, different original constants.
// FUNCTION: RALLYTROPHY 0x42f360
// History: analysis/history/load_game_menu.md
void GameScreen24FC::BuildRects()
{
    float top;
    UIRect* rect;
    Vec2 a;
    Vec2 b;
    top = H5a_TOP - 20.0f;
    b.x = H5a_LEFT + 420.0f;
    a.x = H5a_LEFT;
    a.y = top;
    b.y = H5a_PITCH + top;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    b.x = H5a_LEFT + 200.0f;
    a.x = H5a_LEFT;
    a.y = H5a_BACKY - 10.0f;
    b.y = H5a_PITCH + H5a_BACKY;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    for (int i = 0; i < 8; i++) {
        b.x = H5a_COLX + 430.0f;
        a.x = H5a_COLX;
        a.y = i * H5a_PITCH + top;
        b.y = (i + 1) * H5a_PITCH + top;
        rect = new UIRect(a, b);
        m_items.push_back(rect);
    }
}

// original: FUN_0042f5c0
// FUNCTION: RALLYTROPHY 0x42f5c0
// History: analysis/history/load_game_menu.md
void GameScreen24FC::DrawField(int k)
{
    WrappedGlyphFont* text = m_game->rankText;
    std::string left;
    std::string right;
    Color color(TextColors::item.value);
    float x = H5d_COLX * g_screenScale.x;
    float y = g_screenScale.y * 598.0f;
    char buf[0x20];
    char dateBuf[0x20];
    if (records[k].kind == 1) {
        left = GetText(0x9a);
        left += ": ";
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        x = H5d_RIGHT * g_screenScale.x - text->GetWidth(records[k].text, 0);
        text->Print(g_renderDevice, x, y, records[k].text, 0, 1.0f, 1.0f);
    } else if (records[k].kind == 0) {
        return;
    } else {
        left = GetText(0x96);
        left += ": ";
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        itoa(records[k].kind, buf, 10);
        left = buf;
        x = H5d_RIGHT * g_screenScale.x - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = g_screenScale.y * 18.0f + y;
    x = H5d_COLX * g_screenScale.x;
    left = GetText(0x9f);
    left += ": ";
    text->SetColorObj(color);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    left = GetText(0xb4 + records[k].GetRally());
    left += " ";
    left += GetText(0x1b);
    left += " ";
    int v = records[k].GetStage();
    if (g_race.arcadeMode) {
        v -= m_game->trackSelect.GetFirstArcadeStage(records[k].GetRally());
    }
    itoa(v, buf, 10);
    left += buf;
    x = H5d_RIGHT * g_screenScale.x - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    if (records[k].kind == 1) {
        y = g_screenScale.y * 18.0f + y;
        x = H5d_COLX * g_screenScale.x;
        left = GetText(0xa0);
        left += ": ";
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        if (records[k].GetPlace() > 0) {
            itoa(records[k].GetPlace(), buf, 10);
            left = buf;
        } else {
            left = "-";
        }
        x = H5d_RIGHT * g_screenScale.x - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        y = g_screenScale.y * 18.0f + y;
        x = H5d_COLX * g_screenScale.x;
        left = GetText(0xa1);
        left += ": ";
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        if (records[k].GetRank() > 0) {
            itoa(records[k].GetRank(), buf, 10);
            left = buf;
        } else {
            left = "-";
        }
        x = H5d_RIGHT * g_screenScale.x - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = g_screenScale.y * 18.0f + y;
    x = H5d_COLX * g_screenScale.x;
    left = GetText(0x171);
    left += ": ";
    text->SetColorObj(color);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    GetDateFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    right = dateBuf;
    GetTimeFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    right += " / ";
    right += dateBuf;
    x = H5d_RIGHT * g_screenScale.x - text->GetWidth(right.c_str(), 0);
    text->Print(g_renderDevice, x, y, right.c_str(), 0, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4301b0
// MenuScreen slot 3: the background video, the title and the list, then the selected slot's record. Like SlotMenu::Draw
// without the name entry. Presents unless skipPresent is 1.
void GameScreen24FC::Draw(int skipPresent)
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
        text->Print(g_renderDevice, H5a_TITLEX * g_screenScale.x, H5a_TITLEY * g_screenScale.y, GetText(0x16e), 0, 1.0f, 1.0f);
        text->SetScale(g_screenScale.x, g_screenScale.y);
        game->DrawLineBox(480.0f, 240.0f);
        game->DrawLineLoadSave(480.0f, 590.0f);
        for (int i = 0; i < 10; i++) {
            int selected = (i == m_selected);
            Color col;
            col.value = selected ? TextColors::selected.value : TextColors::item.value;
            float ly = labels[i].y;
            float lx = labels[i].x;
            text->color.value = col.value;
            text->Print(g_renderDevice, lx, ly, labels[i].text.c_str(), 0, 1.0f, 1.0f);
        }
        if (m_selected > 1) {
            DrawField(m_selected - 2);
        }
        g_game->DrawMenuFrame(1, 1, 1, 1, 1, -1.0f);
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        if (skipPresent != 1) {
            g_renderDevice->Present();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4303b0
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x4303d0
// SYMBOL: _$E33

// The linker folded this copy with RaceOptionsMenu::Release 0x43ff80 (2026-12-24, iteration 340).
void GameScreen24FC::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}

// The linker folded this copy with SlotMenu::RefreshSlots 0x450920 (2026-12-24, iteration 340).
void GameScreen24FC::RefreshSlots()
{
    for (int i = 0; i < 8; i++) {
        m_game->save->GetSlotInfo(i, &records[i]);
        if (records[i].kind) {
            labels[i + 2].text = records[i].name;
        } else {
            labels[i + 2].text = GetText(0x27);
        }
    }
}
