// SoundMenu (0x450ee0-0x45237f): the options screen. Map: analysis/range-450ee0.md section 1; classes in
// include/unk_450ee0.h.
// Work groups: A (SoundMenu lifecycle: 0x450ee0-0x451430) and B (Frame, 0x451460), prefix SMA_/SMB_.
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "unk_450ee0.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "unk_445e80.h"
#include "unk_44ea60.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "hud_prims.h"
#include "unk_4303e0.h"

// ---- layout loader (0x451c10) helpers ----
// SoundMenu file (0x450ee0-0x45237f, module end 0x452350). Map: analysis/range-450ee0.md section 1.
// Group C: the soundmenu.ini layout loader (0x451c10) and the module-end stub (0x452350).
// ---- Group C ----
// The HUD rectangle constructor (0x4390a0) as this loader calls it: the lower right corner is copied inline from the
// config vector.
// 2026-12-15 (iteration 227): C_Point / C_Rect retired: include/hud_prims.h has the shared HudPointOut / HudRectNew pair (same 0x424300 / 0x4390a0 pins).
#include "hud_prims.h"
// 2026-12-15 (iteration 227 merge): HudPointOut / HudRectNew were retired the same round; the rects are built with the real Pair / A_Rect (include/hud_pair.h).
#include "hud_pair.h"
#if 0
// A 2D point whose copy constructor is out of line (0x424300) and whose destructor is empty.
struct C_Point {
    C_Point(const C_Point& other);     // 0x424300
    ~C_Point() {}
    float x, y;
};
class C_Rect {
public:
    C_Rect(C_Point topLeft, HudPoint bottomRight);   // 0x4390a0
    float f[5];
};
#endif
// A std::string (same layout) whose _Grow (0x402980) and _Eos (0x402960) stay out of line, as in the original.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-24 (iteration 336): C_String is retired: the real std::string (include/hit_rects.h). Previous lines: commit f36ec135.
#if 0
#pragma comment(linker, "/alternatename:??0C_Point@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0C_Rect@@QAE@UC_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
#endif
// VC6 vector layout with each call/inline boundary pinned to the target loader.
// 2026-12-24 (iteration 336): C_RectVector is retired: the real std::vector (include/hit_rects.h). Previous lines: commit f36ec135.
#include "hit_rects.h"
#include "config_type.h"
#include "mouse_cursor.h"
ConfigKey g_soundMenuKeys[34] = {   // 0x4fa330
    { "EngineText_UpperLeft", CONFIG_VECTOR2 },
    { "EngineText_LowerRight", CONFIG_VECTOR2 },
    { "SoundEffectsText_UpperLeft", CONFIG_VECTOR2 },
    { "SoundEffectsText_LowerRight", CONFIG_VECTOR2 },
    { "SpeechText_UpperLeft", CONFIG_VECTOR2 },
    { "SpeechText_LowerRight", CONFIG_VECTOR2 },
    { "MusicText_UpperLeft", CONFIG_VECTOR2 },
    { "MusicText_LowerRight", CONFIG_VECTOR2 },
    { "MenuMusicText_UpperLeft", CONFIG_VECTOR2 },
    { "MenuMusicText_LowerRight", CONFIG_VECTOR2 },
    { "CommentsText_UpperLeft", CONFIG_VECTOR2 },
    { "CommentsText_LowerRight", CONFIG_VECTOR2 },
    { "BackText_UpperLeft", CONFIG_VECTOR2 },
    { "BackText_LowerRight", CONFIG_VECTOR2 },
    { "EngineArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "EngineArrow1_LowerRight", CONFIG_VECTOR2 },
    { "EngineArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "EngineArrow2_LowerRight", CONFIG_VECTOR2 },
    { "SoundEffectsArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "SoundEffectsArrow1_LowerRight", CONFIG_VECTOR2 },
    { "SoundEffectsArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "SoundEffectsArrow2_LowerRight", CONFIG_VECTOR2 },
    { "SpeechArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "SpeechArrow1_LowerRight", CONFIG_VECTOR2 },
    { "SpeechArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "SpeechArrow2_LowerRight", CONFIG_VECTOR2 },
    { "MusicArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "MusicArrow1_LowerRight", CONFIG_VECTOR2 },
    { "MusicArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "MusicArrow2_LowerRight", CONFIG_VECTOR2 },
    { "MenuMusicArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "MenuMusicArrow1_LowerRight", CONFIG_VECTOR2 },
    { "MenuMusicArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "MenuMusicArrow2_LowerRight", CONFIG_VECTOR2 },
};

// FUNCTION: RALLYTROPHY 0x450ee0
SoundMenu::SoundMenu()
{
}

// FUNCTION: RALLYTROPHY 0x450f70
// SYMBOL: ??_GSoundMenu@@UAEPAXI@Z
typedef void Generated_450f70();

// FUNCTION: RALLYTROPHY 0x450f90
SoundMenu::~SoundMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x451040
// Mutable statics preserve the target's literal-first x87 loads for the row scale products. The ten NOPs after
// the target ret 4 are alignment padding, outside the 998-byte function body.
static float SMA_SetupListY = 262.0f;
static float SMA_SetupListX = 54.0f;
static float SMA_SetupStep = 42.0f;
static float SMA_SetupBackY = 610.0f;
void SoundMenu::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    float xs = g_renderDevice->GetWidth() * 0.0009765625f;
    float ys = g_renderDevice->GetHeight() * 0.0013020834f;
    head.text = GetText(0x5b);
    head.x = xs * 32.0f;
    head.y = ys * 16.0f;
    head.unk20 = -1;
    items[0].text = GetText(0x5c);
    items[1].text = GetText(0x5d);
    items[2].text = GetText(0x5e);
    items[3].text = GetText(0x5f);
    items[4].text = GetText(0x60);
    items[5].text = GetText(0x19b);
    items[6].text = GetText(0x18);
    labels[0].text = GetText(2);
    labels[1].text = GetText(1);
    float y = SMA_SetupListY * ys;
    float x = SMA_SetupListX * xs;
    float step = SMA_SetupStep * ys;
    for (int i = 0; i < 7; i++) {
        items[i].SetPos(x, y);
        y += step;
    }
    Begin(game);
    items[6].y = SMA_SetupBackY * ys;
    LoadLayout();
}

// FUNCTION: RALLYTROPHY 0x451430
int SoundMenu::Run(MenuGame* game, NetRace* net_)
{
    net = net_;
    Setup(game);
    int r;
    do {
        r = Frame();
    } while (r != -1);
    return r;
}

static const float kToggleX = 520.0f;   // 0x004e1a68
static const float kTitleX = 42.0f;   // 0x004e1a6c
static const float kTitleY = 142.0f;   // 0x004e1a70
static const float kToggleWidth = 400.0f;   // 0x004e1a74
// FUNCTION: RALLYTROPHY 0x451460
// Title colour goes through the inline SetColorObj(Color(...)) setter; the (1, 1) scale object is set in both arms.
// 400.0f is the plain float DAT_004e1a74; `selected` is declared before the colour and scale objects.
// History: analysis/history/unk_450ee0.md
int SoundMenu::Frame()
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
            for (int i = 0; i < 7; i++) {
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
            if (m_selected == 6) {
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
                m_selected = 6;
            } else if (sel >= 7) {
                m_selected = 0;
            }
            int cx = (int)(m_items[m_selected]->GetTopLeft().x +
                           (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y +
                           (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            SetCursorPos((int)(cx * sx), (int)(cy * sy));
        }
        for (int i = 0; i < 7; i++) {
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
            HudPoint mouse = MouseState::cursor;
            if (m_items[7]->Contains(mouse)) {
                dir--;
            }
            if (m_items[8]->Contains(mouse)) {
                dir++;
            }
            if (m_selected == 6) {
                done = 1;
                continue;
            }
        }
        if (dir != 0 && (unsigned)m_selected <= 5) {
            switch (m_selected) {
            case 0:
                AdjustVolume(&g_volumes.engine, dir * 10);
                break;
            case 1:
                AdjustVolume(&g_volumes.effects, dir * 10);
                break;
            case 2:
                AdjustVolume(&g_volumes.speech, dir * 10);
                break;
            case 3:
                AdjustVolume(&g_volumes.ingameMusic, dir * 10);
                break;
            case 4:
                AdjustVolume(&g_volumes.menuMusic, dir * 10);
                break;
            case 5:
                Toggle(&g_assists.speechEnabled, dir);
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
            text->Print(g_renderDevice, kTitleX * g_screenScaleX, kTitleY * g_screenScaleY, GetText(0x3d), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
            game->DrawLineBox(517.0f, 243.0f);
            HudPoint scale = *game->GetScale();
            for (int i = 0; i < 7; i++) {
                int selected = (i == m_selected);
                Color col;
                HudPoint one;
                if (selected) { col.value = TextColors::selected.value; one.x = 1.0f; one.y = 1.0f; }
                else { col.value = TextColors::item.value; one.x = 1.0f; one.y = 1.0f; }
                text->color.value = col.value;
                text->Print(g_renderDevice, items[i].x, items[i].y, items[i].text.c_str(), 0, one.x, one.y);
                HudPoint pos;
                pos.x = kToggleX * g_screenScaleX;
                pos.y = items[i].y;
                switch (i) {
                case 0:
                    DrawSlider(pos.x, pos.y, g_volumes.engine, selected);
                    break;
                case 1:
                    DrawSlider(pos.x, pos.y, g_volumes.effects, selected);
                    break;
                case 2:
                    DrawSlider(pos.x, pos.y, g_volumes.speech, selected);
                    break;
                case 3:
                    DrawSlider(pos.x, pos.y, g_volumes.ingameMusic, selected);
                    break;
                case 4:
                    DrawSlider(pos.x, pos.y, g_volumes.menuMusic, selected);
                    break;
                case 5:
                    DrawToggle(text, labels, pos.x, pos.y, kToggleWidth * sx, selected, g_assists.speechEnabled, 0, 1);
                    break;
                }
            }
            g_game->DrawMenuFrame(1, 6, 0, 1, 1, -1.0f);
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

/* FUNCTION: RALLYTROPHY 0x451c10 */
// Exact 1848-byte match with 97 relocations.
// C_RectVector pins the first eight insertions out of line and expands the ninth with the target's helper-call policy.
// Local objcmp observations and measured alternatives: docs/analysis/sound-menu-layout.md.
// original: FUN_00451c10 (thiscall; SoundMenu layout loader)
// 2026-12-24 (iteration 336): real std::string, std::vector push_back and UIRect (include/hit_rects.h). Previous lines: commit f36ec135.
void SoundMenu::LoadLayout()
{
    Config config;
    UIRect* rect;
    config.Define(g_soundMenuKeys, 0x22);
    std::string filename("data/extras/soundmenu.ini");
    config.Load(filename.c_str(), true, false, 0);
    ADD_HIT_RECT(rect, m_items, "EngineText");
    ADD_HIT_RECT(rect, m_items, "SoundEffectsText");
    ADD_HIT_RECT(rect, m_items, "SpeechText");
    ADD_HIT_RECT(rect, m_items, "MusicText");
    ADD_HIT_RECT(rect, m_items, "MenuMusicText");
    ADD_HIT_RECT(rect, m_items, "CommentsText");
    ADD_HIT_RECT(rect, m_items, "BackText");
    ADD_HIT_RECT(rect, m_items, "EngineArrow1");
    ADD_HIT_RECT(rect, m_items, "EngineArrow2");
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x452350
// SYMBOL: _$E34
typedef void Generated_452350();

// FUNCTION: RALLYTROPHY 0x452370
// SYMBOL: _$E33
typedef void Generated_452370();

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
// 2026-12-24 (iteration 343): SoundMenu::Draw is defined in the class (0x4414c0 is the inline copy, tools/link.py --list folds).

// The linker folded this copy with RaceOptionsMenu::Release 0x43ff80 (2026-12-24, iteration 340).
void SoundMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}
