// GameScreen2DD4 (0x4266c0-0x4275ff): the 0x20-byte menu screen at Game+0x2dd4. Map: analysis/range-4266c0.md;
// Formerly src/unk_4266c0.cpp.
// class in include/game_mode_menu.h. Work group H1a (lifecycle, Run, module end).
#include "nullstr.h"
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "hud_prims.h"
#include "hit_rects.h"
#include "game_mode_menu.h"
#include <vector>
#include <math.h>
#include <stdlib.h>
#include <string.h>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "service_menu.h"
#include "slot_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"
#include "config_type.h"



// ---- from group draft H1b ----
int g_gameMenuTextIds[5] = {53, 54, 55, 56, 24};            // text ids of the five items (0x35 .. 0x38, 0x18) [0x4f6998]

// ---- Group H1b ----
// Layout constants of Frame (the original reads each from .rdata as a separate object: fld const; fmul scale).
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e1534..0x4e1548). Previous lines: commit e4b59d99.
static const float H1b_firstY = 262.0f;      // 0x4e1534
static const float H1b_step = 42.0f;         // 0x4e1538
static const float H1b_backY = 610.0f;       // 0x4e153c
static const float H1b_titleX = 54.0f;       // 0x4e1540
static const float H1b_titleY = 142.0f;      // 0x4e1544


// ---- from group draft H1c ----
// 2026-12-15 (iteration 203): H1c_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): H1c_Rect is HudRectNew in include/hud_prims.h.

// 2026-12-15 (iteration 203): H1c_String is PinnedString in include/hud_prims.h.

// 2026-12-24 (iteration 340): the linker alias of the retired H1c_Point copy constructor is gone. Previous line: commit a8c87605.
#pragma comment(linker, "/alternatename:??0H1c_Rect@@QAE@UH1c_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")

// 2026-12-24 (iteration 336): H1c_RectVector is retired: the real std::vector (include/hit_rects.h). Previous lines: commit f36ec135.

ConfigKey g_gameMenuKeys[10] = {   // 0x4f69b0
    { "ChampionshipText_UpperLeft", CONFIG_VECTOR2 },
    { "ChampionshipText_LowerRight", CONFIG_VECTOR2 },
    { "SingleRaceText_UpperLeft", CONFIG_VECTOR2 },
    { "SingleRaceText_LowerRight", CONFIG_VECTOR2 },
    { "SingleStageText_UpperLeft", CONFIG_VECTOR2 },
    { "SingleStageText_LowerRight", CONFIG_VECTOR2 },
    { "TimeTrialText_UpperLeft", CONFIG_VECTOR2 },
    { "TimeTrialText_LowerRight", CONFIG_VECTOR2 },
    { "BackText_UpperLeft", CONFIG_VECTOR2 },
    { "BackText_LowerRight", CONFIG_VECTOR2 },
};

// FUNCTION: RALLYTROPHY 0x4266c0
GameScreen2DD4::GameScreen2DD4()
{
    m_selected = 0;
    m_state = 0;
}

// FUNCTION: RALLYTROPHY 0x4266e0
// SYMBOL: ??_GGameScreen2DD4@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x426700
GameScreen2DD4::~GameScreen2DD4()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x426750
void GameScreen2DD4::Setup(MenuGame* game)
{
    if (m_state == 0) {
        m_game = game;
        m_state = 1;
        LoadLayout();
    }
}

// FUNCTION: RALLYTROPHY 0x426770
int GameScreen2DD4::Run(MenuGame* game)
{
    Setup(game);
    if (g_race.arcadeMode && m_selected == 3) {
        m_selected = 2;
    }
    return Frame();
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x4267a0
// original: FUN_004267a0.
// Title colour goes through the inline SetColorObj(Color(...)) setter.
// The item (1, 1) scale object is assigned in both arms of the selected test (reference-count slot rule, see NOTES).
// History: analysis/history/game_mode_menu.md
int GameScreen2DD4::Frame()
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
    while (PumpMessages(wait)) {
        if (done || clicked) {
            break;
        }
        m_game->Update();
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[0]->Contains(*g_mouseInput->GetPosition()) && m_selected != 0) {
                m_selected = 0;
                m_game->Play(0);
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[1]->Contains(*g_mouseInput->GetPosition()) && m_selected != 1) {
                m_selected = 1;
                m_game->Play(0);
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[2]->Contains(*g_mouseInput->GetPosition()) && m_selected != 2) {
                m_selected = 2;
                m_game->Play(0);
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
            m_selected += dir;
            if (m_selected < 0) {
                m_selected = 4;
            } else if (m_selected > 4) {
                m_selected = 0;
            }
            if (m_selected == 3 && g_race.arcadeMode) {
                m_selected = dir > 0 ? 4 : 2;
            }
            int cx = (int)(m_items[m_selected]->GetTopLeft().x +
                           (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y +
                           (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            SetCursorPos((int)(cx * sx), (int)(cy * sy));
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (m_items[0]->Contains(*g_mouseInput->GetPosition()) && m_selected != 0) {
            m_selected = 0;
            m_game->Play(0);
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (m_items[1]->Contains(*g_mouseInput->GetPosition()) && m_selected != 1) {
            m_selected = 1;
            m_game->Play(0);
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (m_items[2]->Contains(*g_mouseInput->GetPosition()) && m_selected != 2) {
            m_selected = 2;
            m_game->Play(0);
        }
        if (g_race.arcadeMode == 0) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[3]->Contains(*g_mouseInput->GetPosition()) && m_selected != 3) {
                m_selected = 3;
                m_game->Play(0);
            }
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (m_items[4]->Contains(*g_mouseInput->GetPosition()) && m_selected != 4) {
            m_selected = 4;
            m_game->Play(0);
        }
        if (g_leftButtonPressed) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[4]->Contains(*g_mouseInput->GetPosition())) {
                done = 1;
                continue;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[0]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                clicked = 1;
                continue;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[1]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                clicked = 1;
                continue;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[2]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                clicked = 1;
                continue;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[3]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                clicked = 1;
                continue;
            }
        }
        MenuGame* game = m_game;
        game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->EnableLights(0);
            game->RenderVideo();
            game->DrawVideo(1);
            text->SetColorObj(Color(TextColors::title.value));
            text->scaleX = g_screenScaleX * 2.0f;
            text->scaleY = g_screenScaleY * 2.0f;
            if (g_race.arcadeMode == 0) {
                text->Print(g_renderDevice, H1b_titleX * g_screenScaleX, H1b_titleY * g_screenScaleY, GetText(0x32), 0, 1.0f, 1.0f);
            } else {
                text->Print(g_renderDevice, H1b_titleX * g_screenScaleX, H1b_titleY * g_screenScaleY, GetText(0x33), 0, 1.0f, 1.0f);
            }
            text->SetScale(g_screenScaleX, g_screenScaleY);
            float y = H1b_firstY * sy;
            float x = sx * 54.0f;
            for (int i = 0; i < 5; i++) {
                if (g_race.arcadeMode == 0 || i != 3) {
                    int selected = (i == m_selected);
                    Color col;
                    col.value = selected ? TextColors::selected.value : TextColors::item.value;
                    if (i == 4) {
                        y = H1b_backY * sy;
                    }
                    text->color.value = col.value;
                    text->Print(g_renderDevice, x, y, GetText(g_gameMenuTextIds[i]), 0, 1.0f, 1.0f);
                    y += H1b_step * sy;
                }
            }
            g_game->DrawMenuFrame(1, g_race.arcadeMode ? 3 : 4, 1, 1, 1, -1.0f);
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

/* FUNCTION: RALLYTROPHY 0x4270c0 */
// Exact 1286-byte match / 67 relocations. Five insertions use explicit helper boundaries.
// Local comparison and call audit: docs/analysis/game-mode-layout.md.
// 2026-12-24 (iteration 336): real std::string, std::vector push_back and UIRect (include/hit_rects.h). Previous lines: commit f36ec135.
void GameScreen2DD4::LoadLayout()
{
    Config config;
    UIRect* rect;
    config.Define(g_gameMenuKeys, 10);
    std::string filename("data/menu/gamemodemenu.ini");
    config.Load(filename.c_str(), true, false, 0);
    ADD_HIT_RECT(rect, m_items, "ChampionshipText");
    ADD_HIT_RECT(rect, m_items, "SingleRaceText");
    ADD_HIT_RECT(rect, m_items, "SingleStageText");
    ADD_HIT_RECT(rect, m_items, "TimeTrialText");
    ADD_HIT_RECT(rect, m_items, "BackText");
}

// FUNCTION: RALLYTROPHY 0x4275d0
// SYMBOL: _$E33

// FUNCTION: RALLYTROPHY 0x4275f0
// SYMBOL: _$E32

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
// 2026-12-24 (iteration 343): GameScreen2DD4::Draw is defined in the class (0x4414c0 is the inline copy, tools/link.py --list folds).

// The linker folded this copy with RaceOptionsMenu::Release 0x43ff80 (2026-12-24, iteration 340).
void GameScreen2DD4::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}
