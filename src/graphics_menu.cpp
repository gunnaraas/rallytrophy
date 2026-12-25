// MenuScreen2A8 (0x4295c0-0x42c2af): the graphics/detail options screen at MenuManager+0x2a8. Map:
// Formerly src/unk_4295c0.cpp.
// analysis/range-4266c0.md module 3; class in include/graphics_menu.h.
// Work groups: H3a (UIRect setters, lifecycle, Setup, detail apply, Run, module-end stubs; prefix H3a_).
#include "nullstr.h"
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "hud_prims.h"
#include "graphics_menu.h"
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
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"
#include "config_type.h"

// ---- Group H3a ----
// UIRect's corner setters (called by GameScreen11A4's layout code 0x4286d0). The points are passed as POD pairs: the
// original has no EH frame for a by-value HudPoint (empty dtor).
// 2026-12-24 (iteration 343): H3a_Point is retired (nothing uses it; it was a partial copy of Vec2). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 336): H3a_Rect was the UIRect (include/unk_450ee0.h). Previous lines: commit f36ec135.


// ---- from group draft H3b ----

// ---- from group draft H3c ----
// 2026-12-15 (iteration 203): H3c_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): H3c_Rect is HudRectNew in include/hud_prims.h.
// A std::string (same layout) whose _Grow (0x402980) and _Eos (0x402960) stay out of line, as in the original.
// 2026-12-15 (iteration 203): H3c_String is PinnedString in include/hud_prims.h.

// 2026-12-24 (iteration 340): the linker alias of the retired H3c_Point copy constructor is gone. Previous line: commit a8c87605.
#pragma comment(linker, "/alternatename:??0H3c_Rect@@QAE@UH3c_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
// VC6 vector layout with each call/inline boundary pinned to the target loader.
// 2026-12-24 (iteration 336): H3c_RectVector is retired: the real std::vector (include/hit_rects.h). Previous lines: commit f36ec135.
    // Keep the range operation separate, as std::fill is in the original header.

ConfigKey g_graphicsMenuKeys[50] = {   // 0x4f6e18
    { "ViewDistanceText_UpperLeft", CONFIG_VECTOR2 },
    { "ViewDistanceText_LowerRight", CONFIG_VECTOR2 },
    { "TrackDetailText_UpperLeft", CONFIG_VECTOR2 },
    { "TrackDetailText_LowerRight", CONFIG_VECTOR2 },
    { "AlphaBlendingText_UpperLeft", CONFIG_VECTOR2 },
    { "AlphaBlendingText_LowerRight", CONFIG_VECTOR2 },
    { "FogText_UpperLeft", CONFIG_VECTOR2 },
    { "FogText_LowerRight", CONFIG_VECTOR2 },
    { "ReflectionsText_UpperLeft", CONFIG_VECTOR2 },
    { "ReflectionsText_LowerRight", CONFIG_VECTOR2 },
    { "EffectDetailText_UpperLeft", CONFIG_VECTOR2 },
    { "EffectDetailText_LowerRight", CONFIG_VECTOR2 },
    { "ShadowDetailText_UpperLeft", CONFIG_VECTOR2 },
    { "ShadowDetailText_LowerRight", CONFIG_VECTOR2 },
    { "OpponentDetailText_UpperLeft", CONFIG_VECTOR2 },
    { "OpponentDetailText_LowerRight", CONFIG_VECTOR2 },
    { "BackText_UpperLeft", CONFIG_VECTOR2 },
    { "BackText_LowerRight", CONFIG_VECTOR2 },
    { "ViewDistanceArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "ViewDistanceArrow1_LowerRight", CONFIG_VECTOR2 },
    { "ViewDistanceArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "ViewDistanceArrow2_LowerRight", CONFIG_VECTOR2 },
    { "TrackDetailArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "TrackDetailArrow1_LowerRight", CONFIG_VECTOR2 },
    { "TrackDetailArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "TrackDetailArrow2_LowerRight", CONFIG_VECTOR2 },
    { "AlphaBlendingArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "AlphaBlendingArrow1_LowerRight", CONFIG_VECTOR2 },
    { "AlphaBlendingArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "AlphaBlendingArrow2_LowerRight", CONFIG_VECTOR2 },
    { "FogArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "FogArrow1_LowerRight", CONFIG_VECTOR2 },
    { "FogArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "FogArrow2_LowerRight", CONFIG_VECTOR2 },
    { "ReflectionsArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "ReflectionsArrow1_LowerRight", CONFIG_VECTOR2 },
    { "ReflectionsArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "ReflectionsArrow2_LowerRight", CONFIG_VECTOR2 },
    { "EffectDetailArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "EffectDetailArrow1_LowerRight", CONFIG_VECTOR2 },
    { "EffectDetailArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "EffectDetailArrow2_LowerRight", CONFIG_VECTOR2 },
    { "ShadowDetailArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "ShadowDetailArrow1_LowerRight", CONFIG_VECTOR2 },
    { "ShadowDetailArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "ShadowDetailArrow2_LowerRight", CONFIG_VECTOR2 },
    { "OpponentDetailArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "OpponentDetailArrow1_LowerRight", CONFIG_VECTOR2 },
    { "OpponentDetailArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "OpponentDetailArrow2_LowerRight", CONFIG_VECTOR2 },
};

// Inline-budget ballast (as B3_Nop in race_options_menu.cpp): VC6 spends its inline budget from the last call site
// backwards, so these shift which push_back sites expand and how deeply.
#include "hit_rects.h"
#include "mouse_cursor.h"



// FUNCTION: RALLYTROPHY 0x4295c0
void UIRect::SetTopLeft(Vec2 p)
{
    left = p.x;
    top = p.y;
}

// FUNCTION: RALLYTROPHY 0x4295d0
void UIRect::SetBottomRight(Vec2 p)
{
    right = p.x;
    bottom = p.y;
}

// FUNCTION: RALLYTROPHY 0x4295f0
MenuScreen2A8::MenuScreen2A8()
{
    m_selected = 0;
}

// FUNCTION: RALLYTROPHY 0x429740
// SYMBOL: ??_GMenuScreen2A8@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x429760
MenuScreen2A8::~MenuScreen2A8()
{
    Release();
}

// Layout constants the original reads from .rdata as separate objects (literal * scale: fld const; fmul var).
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e1594..0x4e15b4). Previous lines: commit e4b59d99.
static const float H3a_firstY = 262.0f;      // 0x4e1594
static const float H3a_step = 42.0f;         // 0x4e1598
static const float H3a_textX = 54.0f;        // 0x4e159c
static const float kListX = 520.0f;   // 0x004e15a0
static const float MS2A8_COLW = 400.0f; // value column width (non-const so the original fld K; fmul sx order is kept) (0x4e15a4)
static const float kTitleX = 54.0f;   // 0x004e15a8
static const float kTitleY = 142.0f;   // 0x004e15ac
static const float H3a_backY = 610.0f;       // 0x4e15b0

// FUNCTION: RALLYTROPHY 0x4298c0
// Plain stores in the label loop (not SetPos: its three inline calls spend VC6's inline budget) leave exactly the
// first eight string assigns out of line, as in the original.
void MenuScreen2A8::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    float xs = g_renderDevice->GetWidth() * 0.0009765625f;
    float ys = g_renderDevice->GetHeight() * 0.0013020834f;
    title = GetText(0x4d);
    textScaleX = xs * 32.0f;
    unk40 = -1;
    textScaleY = ys * 16.0f;
    items[0].text = GetText(0x4e);
    items[1].text = GetText(0x4f);
    items[7].text = GetText(0x50);
    items[6].text = GetText(0x51);
    items[5].text = GetText(0x52);
    items[2].text = GetText(0x53);
    items[3].text = GetText(0x55);
    items[4].text = GetText(0x54);
    items[8].text = GetText(0x18);
    values188[0].text = GetText(4);
    values188[1].text = GetText(5);
    values188[2].text = GetText(6);
    values1f4[0].text = GetText(4);
    values1f4[1].text = GetText(5);
    values1f4[2].text = GetText(6);
    values1f4[3].text = GetText(8);
    values284[0].text = GetText(3);
    values284[1].text = GetText(4);
    values284[2].text = GetText(5);
    values284[3].text = GetText(6);
    values284[4].text = GetText(8);
    onOff[0].text = GetText(2);
    onOff[1].text = GetText(1);
    values380[0].text = GetText(4);
    values380[1].text = GetText(6);
    values3c8[0].text = GetText(2);
    values3c8[1].text = GetText(4);
    values3c8[2].text = GetText(6);
    values434[0].text = GetText(2);
    values434[1].text = GetText(0x58);
    values434[2].text = GetText(0x5a);
    float y = H3a_firstY * ys;
    float x = H3a_textX * xs;
    float step = H3a_step * ys;
    for (int i = 0; i < 9; i++) {
        items[i].unk20 = -1;
        items[i].x = x;
        items[i].y = y;
        y += step;
    }
    Begin(game);
    items[8].y = H3a_backY * ys;
    LoadLayout();
}

// Screen-layout constants the original reads from .rdata (not literals), scaled by the screen size.

// original: FUN_0042a210
// FUNCTION: RALLYTROPHY 0x42a210
// Applies the detail options of the graphics menu to the renderer and to the global drawing settings.
// 2026-12-23 (iteration 332): EXACT with if / else. Traced (hooks 10728587, 107285f0, 10728ee5, 1072906a, 1072930f): any `>> 2 & 1` or `?:` form is one shift tree
// before the unused-bits pass 0x1072865c, which drops a mask whose upper 24 bits nobody reads. With if / else that pass sees only a branch: it loads
// the dword and narrows the test to its low byte; the branch becomes ((byte) >> 2) & 1 one pass later, and the byte's widening is the `and ecx,0xff`.
// History: analysis/history/graphics_menu.md
void MenuScreen2A8::ApplyDetailSettings(int arg)
{
    // 2026-12-23 (iteration 322): the dword is loaded and masked as in the original (was `((BYTE)*DAT_0056b0ac->GetCaps() >> 2) & 1`, a byte load).
    // 2026-12-23 (iteration 332): if / else. Previous line (commit b86f1ed4): `DAT_005012e4 = ((*DAT_0056b0ac->GetCaps() & 0xff) >> 2) & 1;`.
    if (*g_renderDevice->GetCaps() & 4) { // bit 2: render-to-texture support
        g_renderOptions.renderToTexture = 1;
    } else {
        g_renderOptions.renderToTexture = 0;
    }
    g_renderOptions.alphaBlendingOff = g_detail.alphaBlending == 0;
    g_renderDevice->SetRenderState(RS_NO_BLENDING, g_renderOptions.alphaBlendingOff);
    g_renderOptions.loadCarEnvMaps = 0;
    // 2026-12-24 (iteration 345): the original divides (the constant has its own place in .rdata, 0x4e15c8: VC6 names an unrounded reciprocal differently). Previous lines: commit e4b59d99.
    float distance = g_detail.viewDistance / 100.0f;
    g_renderOptions.drawDistance = distance * 400.0f + 100.0f;
    if (!g_renderOptions.standardReflections && g_detail.reflections >= 1) {
        g_detail.reflections = 0;
    }
    if (!g_renderOptions.cubeReflections && g_detail.reflections >= 2) {
        g_detail.reflections = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x42a2c0
int MenuScreen2A8::Run(MenuGame* game, NetRace* net_)
{
    net = net_;
    Setup(game);
    if (g_renderOptions.cubeReflections) {
        maxReflections = 2;
    } else if (g_renderOptions.standardReflections) {
        maxReflections = 1;
    } else {
        maxReflections = 0;
    }
    int r;
    do {
        r = Frame();
    } while (r != -1);
    ApplyDetailSettings(0);
    return -1;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

struct LoopCol0 { int v; LoopCol0() {} ~LoopCol0() {} };

struct LoopSclQ { float x, y; LoopSclQ() {} ~LoopSclQ() {} };
// FUNCTION: RALLYTROPHY 0x42a330
// Title colour through inline SetColorObj(Color(...)); the (1, 1) scale object is assigned in both arms of the
// selected test. Frame of the 9-row options screen (rows 0-7 sliders/selectors, row 8 Back; 16 arrow rects at
// m_items[9..24]). Draw cases 7 and 6 are separate in source (VC6 tail-merges them); 400.0 is a plain static float.
// History: analysis/history/graphics_menu.md
int MenuScreen2A8::Frame()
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
            for (int i = 0; i < 9; i++) {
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
            if (m_selected == 8) {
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
                m_selected = 8;
            } else if (sel >= 9) {
                m_selected = 0;
            }
            int cx = (int)(m_items[m_selected]->GetTopLeft().x +
                           (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y +
                           (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            SetCursorPos((int)(cx * sx), (int)(cy * sy));
        }
        for (int i = 0; i < 9; i++) {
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
            if (m_items[9]->Contains(mouse)) {
                dir--;
            }
            if (m_items[11]->Contains(mouse)) {
                dir--;
            }
            if (m_items[13]->Contains(mouse)) {
                dir--;
            }
            if (m_items[15]->Contains(mouse)) {
                dir--;
            }
            if (m_items[17]->Contains(mouse)) {
                dir--;
            }
            if (m_items[19]->Contains(mouse)) {
                dir--;
            }
            if (m_items[21]->Contains(mouse)) {
                dir--;
            }
            if (m_items[23]->Contains(mouse)) {
                dir--;
            }
            if (m_items[10]->Contains(mouse)) {
                dir++;
            }
            if (m_items[12]->Contains(mouse)) {
                dir++;
            }
            if (m_items[14]->Contains(mouse)) {
                dir++;
            }
            if (m_items[16]->Contains(mouse)) {
                dir++;
            }
            if (m_items[18]->Contains(mouse)) {
                dir++;
            }
            if (m_items[20]->Contains(mouse)) {
                dir++;
            }
            if (m_items[22]->Contains(mouse)) {
                dir++;
            }
            if (m_items[24]->Contains(mouse)) {
                dir++;
            }
            if (m_selected == 8) {
                done = 1;
                continue;
            }
        }
        if (dir != 0 && (unsigned)m_selected <= 7) {
            switch (m_selected) {
            case 0:
                AdjustVolume(&g_detail.viewDistance, dir * 10);
                break;
            case 1:
                AdjustValue(&g_detail.track, dir, 0, 3);
                break;
            case 7:
                AdjustValue(&g_detail.opponents, dir, 0, 4);
                break;
            case 6:
                AdjustValue(&g_detail.player, dir, 0, 4);
                break;
            case 5:
                AdjustValue(&g_detail.effects, dir, 0, 2);
                break;
            case 2:
                Toggle(&g_detail.alphaBlending, dir);
                break;
            case 3:
                Toggle(&g_detail.fog, dir);
                break;
            case 4:
                AdjustValue(&g_detail.reflections, dir, 0, maxReflections);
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
            text->Print(g_renderDevice, kTitleX * g_screenScaleX, kTitleY * g_screenScaleY, GetText(0x3c), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
            game->DrawLineBox(517.0f, 243.0f);
            Vec2 scale = *game->GetScale();
            for (int i = 0; i < 9; i++) {
                int selected = (i == m_selected);
                // 2026-12-15 (iteration 219, EH findings C): col before sc (the original's unwind map has the 4-byte object in the lower slot, state 16, then the 8-byte one); same bytes.
                LoopCol0 col;
                LoopSclQ sc;
                if (selected) { col.v = TextColors::selected.value; sc.x = 1.0f; sc.y = 1.0f; }
                else { col.v = TextColors::item.value; sc.x = 1.0f; sc.y = 1.0f; }
                text->color.value = col.v;
                text->Print(g_renderDevice, items[i].x, items[i].y, items[i].text.c_str(), 0, sc.x, sc.y);
                Vec2 pos;
                pos.x = kListX * g_screenScaleX;
                pos.y = items[i].y;
                switch (i) {
                case 0:
                    DrawSlider(pos.x, pos.y, g_detail.viewDistance, m_selected == 0);
                    break;
                case 1:
                    DrawToggle(text, values1f4, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 1, g_detail.track, 0, 3);
                    break;
                case 7:
                    DrawToggle(text, values284, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 7, g_detail.opponents, 0, 4);
                    break;
                case 6:
                    DrawToggle(text, values284, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 6, g_detail.player, 0, 4);
                    break;
                case 5:
                    DrawToggle(text, values3c8, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 5, g_detail.effects, 0, 2);
                    break;
                case 2:
                    DrawToggle(text, values380, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 2, g_detail.alphaBlending, 0, 1);
                    break;
                case 3:
                    DrawToggle(text, onOff, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 3, g_detail.fog, 0, 1);
                    break;
                case 4:
                    DrawToggle(text, values434, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 4, g_detail.reflections, 0, maxReflections);
                    break;
                }
            }
            g_game->DrawMenuFrame(1, 8, 0, 1, 1, -1.0f);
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

/* FUNCTION: RALLYTROPHY 0x42aee0 */
// Exact 5014-byte match / 251 relocations. Final two insertion helper boundaries are explicit.
// Local comparison and call audit: docs/analysis/graphics-menu-layout.md.
// original: FUN_0042aee0 (thiscall; graphics menu layout loader, called from 0x42a330)
// 2026-12-24 (iteration 336): real std::string, std::vector push_back and UIRect (include/hit_rects.h). Previous lines: commit f36ec135.
void MenuScreen2A8::LoadLayout()
{
    Config config;
    UIRect* rect;
    config.Define(g_graphicsMenuKeys, 0x32);
    std::string filename("data/menu/graphicsmenu.ini");
    config.Load(filename.c_str(), true, false, 0);
    ADD_HIT_RECT(rect, m_items, "ViewDistanceText");
    ADD_HIT_RECT(rect, m_items, "TrackDetailText");
    ADD_HIT_RECT(rect, m_items, "AlphaBlendingText");
    ADD_HIT_RECT(rect, m_items, "FogText");
    ADD_HIT_RECT(rect, m_items, "ReflectionsText");
    ADD_HIT_RECT(rect, m_items, "EffectDetailText");
    ADD_HIT_RECT(rect, m_items, "ShadowDetailText");
    ADD_HIT_RECT(rect, m_items, "OpponentDetailText");
    ADD_HIT_RECT(rect, m_items, "BackText");
    ADD_HIT_RECT(rect, m_items, "ViewDistanceArrow1");
    ADD_HIT_RECT(rect, m_items, "ViewDistanceArrow2");
    ADD_HIT_RECT(rect, m_items, "TrackDetailArrow1");
    ADD_HIT_RECT(rect, m_items, "TrackDetailArrow2");
    ADD_HIT_RECT(rect, m_items, "AlphaBlendingArrow1");
    ADD_HIT_RECT(rect, m_items, "AlphaBlendingArrow2");
    ADD_HIT_RECT(rect, m_items, "FogArrow1");
    ADD_HIT_RECT(rect, m_items, "FogArrow2");
    ADD_HIT_RECT(rect, m_items, "ReflectionsArrow1");
    ADD_HIT_RECT(rect, m_items, "ReflectionsArrow2");
    ADD_HIT_RECT(rect, m_items, "EffectDetailArrow1");
    ADD_HIT_RECT(rect, m_items, "EffectDetailArrow2");
    ADD_HIT_RECT(rect, m_items, "ShadowDetailArrow1");
    ADD_HIT_RECT(rect, m_items, "ShadowDetailArrow2");
    ADD_HIT_RECT(rect, m_items, "OpponentDetailArrow1");
    ADD_HIT_RECT(rect, m_items, "OpponentDetailArrow2");
}

// FUNCTION: RALLYTROPHY 0x42c280
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x42c2a0
// SYMBOL: _$E33

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
// 2026-12-24 (iteration 343): MenuScreen2A8::Draw is defined in the class (0x4414c0 is the inline copy, tools/link.py --list folds).

// The linker folded this copy with RaceOptionsMenu::Release 0x43ff80 (2026-12-24, iteration 340).
void MenuScreen2A8::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}
