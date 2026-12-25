// RaceOptionsMenu (0x43f9e0-0x44136f): the race options screen. Map: analysis/range-43d770.md section 2; class in
// include/race_options_menu.h. Work group B1 (lifecycle, Setup, Run, module end), prefix B1_.
// Formerly src/unk_43f9e0.cpp.
#include "nullstr.h"
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "hud_prims.h"
#include "race_options_menu.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "service_menu.h"
#include "slot_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"
#include "config_type.h"


ConfigKey g_raceMenuKeys[26] = {   // 0x4f8f58
    { "UnitsText_UpperLeft", CONFIG_VECTOR2 },
    { "UnitsText_LowerRight", CONFIG_VECTOR2 },
    { "GhostCarText_UpperLeft", CONFIG_VECTOR2 },
    { "GhostCarText_LowerRight", CONFIG_VECTOR2 },
    { "WildlifeText_UpperLeft", CONFIG_VECTOR2 },
    { "WildlifeText_LowerRight", CONFIG_VECTOR2 },
    { "PaceNotesText_UpperLeft", CONFIG_VECTOR2 },
    { "PaceNotesText_LowerRight", CONFIG_VECTOR2 },
    { "BackText_UpperLeft", CONFIG_VECTOR2 },
    { "BackText_LowerRight", CONFIG_VECTOR2 },
    { "UnitsArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "UnitsArrow1_LowerRight", CONFIG_VECTOR2 },
    { "UnitsArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "UnitsArrow2_LowerRight", CONFIG_VECTOR2 },
    { "GhostCarArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "GhostCarArrow1_LowerRight", CONFIG_VECTOR2 },
    { "GhostCarArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "GhostCarArrow2_LowerRight", CONFIG_VECTOR2 },
    { "WildlifeArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "WildlifeArrow1_LowerRight", CONFIG_VECTOR2 },
    { "WildlifeArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "WildlifeArrow2_LowerRight", CONFIG_VECTOR2 },
    { "PaceNotesArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "PaceNotesArrow1_LowerRight", CONFIG_VECTOR2 },
    { "PaceNotesArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "PaceNotesArrow2_LowerRight", CONFIG_VECTOR2 },
};

// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e181c..0x4e183c). Previous lines: commit e4b59d99.
static const float B1_firstY = 262.0f;       // 0x4e181c
static const float B1_step = 42.0f;          // 0x4e1820
static const float B1_textX = 54.0f;         // 0x4e1824
static const float B1_listX = 520.0f;   // 0x4e1828
static const float B1_titleX = 54.0f;   // 0x4e182c
static const float B1_titleY = 142.0f;  // 0x4e1830
static const float B2_COLW = 400.0f;   // value column width (0x4e1834; plain static: the original multiplies const * scale)
static const float B1_backY = 610.0f;        // 0x4e1838

// ---- from group draft X7 ----

// ---- from group draft X7 (helpers) ----

// ---- layout loader (0x440890) helpers ----
// A 2D point whose copy constructor is out of line (0x424300) and whose destructor is empty.
// 2026-12-15 (iteration 203): B3_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): B3_Rect is HudRectNew in include/hud_prims.h.
// A std::string (same layout) whose _Grow (0x402980) and _Eos (0x402960) stay out of line, as in the original.
// 2026-12-15 (iteration 203): B3_String is PinnedString in include/hud_prims.h.
// 2026-12-24 (iteration 340): the linker alias of the retired B3_Point copy constructor is gone. Previous line: commit a8c87605.
#pragma comment(linker, "/alternatename:??0B3_Rect@@QAE@UB3_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
// VC6 vector layout with each call/inline boundary pinned to the target loader.
// 2026-12-24 (iteration 336): B3_RectVector is retired: the real std::vector (include/hit_rects.h). Previous lines: commit f36ec135.
#include "hit_rects.h"
#include "mouse_cursor.h"


// Retain the existing inline-budget balance for the matching first twelve blocks;
// the final insertion's helper boundaries are controlled explicitly above.

// FUNCTION: RALLYTROPHY 0x43f9e0
RaceOptionsMenu::RaceOptionsMenu()
{
    m_selected = 0;
}

// FUNCTION: RALLYTROPHY 0x43faa0
// SYMBOL: ??_GRaceOptionsMenu@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x43fac0
RaceOptionsMenu::~RaceOptionsMenu()
{
    Release();
}

// Layout constants the original reads from .rdata as separate objects (literal * scale: fld const; fmul var).

// FUNCTION: RALLYTROPHY 0x43fba0
// Evidence: ev_661facc1a875ec8b1093b9b1f68ce6eea90333c45f5b7b898d8fc7b7becb3766.
// A volatile sentinel store preserves the target order before the x-coordinate load.
// 2026-12-24 (iteration 341): MenuLabel::SetPos (was a file-local copy with that volatile store). Previous lines: commit a8c87605.
void RaceOptionsMenu::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    float xs = g_renderDevice->GetWidth() * 0.0009765625f;
    float ys = g_renderDevice->GetHeight() * 0.0013020834f;
    title = GetText(0x46);
    textScaleX = xs * 32.0f;
    unk40 = -1;
    textScaleY = ys * 16.0f;
    items[0].text = GetText(0x48);
    items[1].text = GetText(0x49);
    items[2].text = GetText(0x4c);
    items[3].text = GetText(0x19a);
    items[4].text = GetText(0x18);
    onOff[0].text = GetText(2);
    onOff[1].text = GetText(1);
    units[0].text = GetText(0x1f);
    units[1].text = GetText(0x20);
    float y = B1_firstY * ys;
    float x = B1_textX * xs;
    float step = B1_step * ys;
    for (int i = 0; i < 5; i++) {
        items[i].SetPos(x, y);
        y += step;
    }
    Begin(game);
    items[4].y = B1_backY * ys;
    LoadLayout();
}

// FUNCTION: RALLYTROPHY 0x43ff80
void RaceOptionsMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}

// FUNCTION: RALLYTROPHY 0x43ffa0
int RaceOptionsMenu::Run(MenuGame* game, NetRace* net_)
{
    net = net_;
    Setup(game);
    int r;
    do {
        r = Frame();
    } while (r != -1);
    return r;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x43ffd0
// Title colour through the inline SetColorObj(Color(...)) setter; the (1, 1) scale object is assigned in both arms of
// the test.
// History: analysis/history/race_options_menu.md
int RaceOptionsMenu::Frame()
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
                if (m_items[i]->Contains(*g_mouseInput->GetPosition())) {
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
            } else if (m_items[7]->Contains(mouse)) {
                dir--;
            } else if (m_items[9]->Contains(mouse)) {
                dir--;
            } else if (m_items[11]->Contains(mouse)) {
                dir--;
            } else if (m_items[6]->Contains(mouse) || m_items[8]->Contains(mouse) || m_items[10]->Contains(mouse) ||
                       m_items[12]->Contains(mouse)) {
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
                Toggle(&g_options.imperialUnits, dir);
                break;
            case 1:
                Toggle(&g_options.ghostCarEnabled, dir);
                break;
            case 2:
                Toggle(&g_options.wildlifeEnabled, dir);
                break;
            case 3:
                Toggle(&g_assists.paceNotesEnabled, dir);
                break;
            }
        }
        MenuGame* game = m_game;
        game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->EnableLights(0);
            game->DrawVideo(0);
            text->SetColorObj(Color(TextColors::title.value));
            text->scaleX = g_screenScaleX * 2.0f;
            text->scaleY = g_screenScaleY * 2.0f;
            text->Print(g_renderDevice, B1_titleX * g_screenScaleX, B1_titleY * g_screenScaleY, GetText(0x3b), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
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
                pos.x = B1_listX * g_screenScaleX;
                pos.y = items[i].y;
                switch (i) {
                case 0:
                    DrawToggle(text, units, pos.x, pos.y, B2_COLW * sx, selected, g_options.imperialUnits, 0, 1);
                    break;
                case 1:
                    DrawToggle(text, onOff, pos.x, pos.y, B2_COLW * sx, selected, g_options.ghostCarEnabled, 0, 1);
                    break;
                case 2:
                    DrawToggle(text, onOff, pos.x, pos.y, B2_COLW * sx, selected, g_options.wildlifeEnabled, 0, 1);
                    break;
                case 3:
                    DrawToggle(text, onOff, pos.x, pos.y, B2_COLW * sx, selected, g_assists.paceNotesEnabled, 0, 1);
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

/* FUNCTION: RALLYTROPHY 0x440890 */
// Exact 2722-byte match / 138 relocations. Final insertion uses inline size and pointer destruction.
// Local comparison and operand audit: docs/analysis/race-options-layout.md.
// original: FUN_00440890 (thiscall; RaceOptionsMenu layout loader)
// 2026-12-24 (iteration 336): real std::string, std::vector push_back and UIRect (include/hit_rects.h). Previous lines: commit f36ec135.
void RaceOptionsMenu::LoadLayout()
{
    Config config;
    UIRect* rect;
    config.Define(g_raceMenuKeys, 0x1a);
    std::string filename("data/extras/racemenu.ini");
    config.Load(filename.c_str(), true, false, 0);
    ADD_HIT_RECT(rect, m_items, "UnitsText");
    ADD_HIT_RECT(rect, m_items, "GhostCarText");
    ADD_HIT_RECT(rect, m_items, "WildlifeText");
    ADD_HIT_RECT(rect, m_items, "PaceNotesText");
    ADD_HIT_RECT(rect, m_items, "BackText");
    ADD_HIT_RECT(rect, m_items, "UnitsArrow1");
    ADD_HIT_RECT(rect, m_items, "UnitsArrow2");
    ADD_HIT_RECT(rect, m_items, "GhostCarArrow1");
    ADD_HIT_RECT(rect, m_items, "GhostCarArrow2");
    ADD_HIT_RECT(rect, m_items, "WildlifeArrow1");
    ADD_HIT_RECT(rect, m_items, "WildlifeArrow2");
    ADD_HIT_RECT(rect, m_items, "PaceNotesArrow1");
    ADD_HIT_RECT(rect, m_items, "PaceNotesArrow2");
}

// FUNCTION: RALLYTROPHY 0x441340
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x441360
// SYMBOL: _$E33

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
// 2026-12-24 (iteration 343): RaceOptionsMenu::Draw is defined in the class (0x4414c0 is the inline copy, tools/link.py --list folds).
