// MenuScreen8DC (0x4243b0-0x424a?? excluding the big draw routine 0x424960) and small accessors.
#include "nullstr.h"
#include <string>
#include "unk_495640.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "unk_450ee0.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include <string.h>
#include <stddef.h>
#include <vector>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "unk_445e80.h"
#include "unk_44ea60.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "hud_prims.h"
#include "unk_4303e0.h"
#include "config_type.h"
#include "mouse_cursor.h"

// The input object DAT_0056b0b4 (class T_56b0b4 in unk_495640.h, which conflicts with rallytrophy.h).
// 2026-12-18 (iteration 269): T_56b0b4 is now named ControllerInput (the DirectInput 8 game-controller manager).
// 2026-12-24 (iteration 336): InputConfig was the ControllerInput. Previous lines: commit f36ec135.

// 2026-12-15 (iteration 235): 0x4243b0 is the font's colour setter, not a MenuScreen8DC method: every caller passes a font
// (Game's font pointers; its body stores the argb at WrappedGlyphFont::color 0x120) and no code calls SetValue120. The copy
// here is the one the linker kept for the folded SetColor overloads (include/glyph_font.h). Old text:
#if 0
// The int at +0x120 of the screen (inside the label array in the header; its use is not known).
struct MenuScreen8DCValueView {
    BYTE unk0[0x120];
    int value;                         // 0x120
};
typedef char MenuScreen8DCValueView_check[offsetof(MenuScreen8DCValueView, value) == 0x120 ? 1 : -1];

void MenuScreen8DC::SetValue120(int v)
{
    ((MenuScreen8DCValueView*)this)->value = v;
}
#endif

// 0x4243b0, WrappedGlyphFont::SetColor(ColorArg), is an inline member of include/glyph_font.h; its marker is in unk_4856e0.cpp, which emits it.

// FUNCTION: RALLYTROPHY 0x4243c0
// 2026-12-19 (iteration 275): MouseInput::GetPosition (its callers load ecx = DAT_0056b0c0: a thiscall member, declared in
// rallytrophy.h); the cursor 0x57ba00 is MouseInput's static cursor (declared in src/input_mouse.cpp's TU only, see there; its
// first float is DAT_0057ba00). Old text below the function.
// 2026-12-24 (iteration 343): the cursor itself, include/mouse_cursor.h. Previous lines: commit 34835ac4.
Vec2* MouseInput::GetPosition()
{
    return &MouseState::cursor;
}
#if 0
HudPoint* __stdcall GetMousePosition()
{
    return (HudPoint*)&DAT_0057ba00;
}
#endif

// FUNCTION: RALLYTROPHY 0x424410
MenuScreen8DC::MenuScreen8DC()
{
    m_state = 0;
    m_game = 0;
    m_selected = 0;
}

// FUNCTION: RALLYTROPHY 0x4244b0
// SYMBOL: ??_GMenuScreen8DC@@UAEPAXI@Z
typedef void Generated_4244b0();

// FUNCTION: RALLYTROPHY 0x4244d0
MenuScreen8DC::~MenuScreen8DC()
{
    Release();
}

static float M8_firstY = 262.0f;         // 0x4e14f4
static float M8_textX = 54.0f;           // 0x4e14fc
static float M8_step = 42.0f;            // 0x4e14f8
static float M8_backY = 610.0f;          // 0x4e1510

// FUNCTION: RALLYTROPHY 0x424590
void MenuScreen8DC::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    float xs = g_renderDevice->GetWidth() * 0.0009765625f;
    float ys = g_renderDevice->GetHeight() * 0.0013020834f;
    title = GetText(0x40);
    textScaleX = xs * 32.0f;
    unk40 = -1;
    textScaleY = ys * 16.0f;
    six[0].text = GetText(0x41);
    six[1].text = GetText(0x42);
    six[2].text = GetText(0x43);
    six[3].text = GetText(0x44);
    six[4].text = GetText(0x45);
    six[5].text = GetText(0x18);
    two[0].text = GetText(2);
    two[1].text = GetText(1);
    float y = M8_firstY * ys;
    for (int i = 0; i < 6; i++) {
        six[i].unk20 = -1;
        six[i].SetX(M8_textX * xs);      // the accessor, as MenuManager::Setup
        six[i].y = y;
        y += M8_step * ys;
    }
    Begin(game);
    six[5].y = M8_backY * ys;
    LoadLayout();
}

// FUNCTION: RALLYTROPHY 0x424920
int MenuScreen8DC::Reset(MenuGame* game, NetRace* net)
{
    this->net = net;
    Setup(game);
    while (true) {
        int r = Frame();
        if (r == -1) break;
        if (r == 0) g_controllerInput->ConfigureDevices();
    }
    return -1;
}

// ---- 0x424960 / 0x425220 ----
// The HUD rectangle constructor (0x4390a0) as this loader calls it: the lower right corner is copied inline from the
// config vector.
// A 2D point whose copy constructor is out of line (0x424300) and whose destructor is empty.
#include "hud_pair.h"
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct C_Point {
    C_Point(const C_Point& other);     // 0x424300
    ~C_Point() {}
    float x, y;
};
#endif
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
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
// std::vector<UIRect*> (same layout) whose insert(pos, 1, x) stays an out-of-line call for the first four rectangles:
// VC6 spends its inline budget per push_back site, so pinning them leaves the original's expansion of the last two.
// The `items` reference is taken after the first new (C_ADDF). See study/FINDINGS.md.
// 2026-12-24 (iteration 336): C_Vec is retired: the real std::vector (include/hit_rects.h). Previous lines: commit f36ec135.
#include "hit_rects.h"

struct C_Warp {
    C_Warp(float px, float py) { x = px; y = py; }
    ~C_Warp() {}
    float x, y;
};
// 2026-12-24 (iteration 340): C_Item was the UIRect, C_Pt its Vec2. Previous lines: commit a8c87605.
ConfigKey g_controlMenuKeys[28] = {   // 0x4f64c8
    { "ConfigureControllersText_UpperLeft", CONFIG_VECTOR2 },
    { "ConfigureControllersText_LowerRight", CONFIG_VECTOR2 },
    { "ForceFeedbackStateText_UpperLeft", CONFIG_VECTOR2 },
    { "ForceFeedbackStateText_LowerRight", CONFIG_VECTOR2 },
    { "ForceFeedbackLevelText_UpperLeft", CONFIG_VECTOR2 },
    { "ForceFeedbackLevelText_LowerRight", CONFIG_VECTOR2 },
    { "SaturationLevelText_UpperLeft", CONFIG_VECTOR2 },
    { "SaturationLevelText_LowerRight", CONFIG_VECTOR2 },
    { "DeadzoneLevelText_UpperLeft", CONFIG_VECTOR2 },
    { "DeadzoneLevelText_LowerRight", CONFIG_VECTOR2 },
    { "BackText_UpperLeft", CONFIG_VECTOR2 },
    { "BackText_LowerRight", CONFIG_VECTOR2 },
    { "ForceFeedbackStateArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "ForceFeedbackStateArrow1_LowerRight", CONFIG_VECTOR2 },
    { "ForceFeedbackStateArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "ForceFeedbackStateArrow2_LowerRight", CONFIG_VECTOR2 },
    { "ForceFeedbackLevelArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "ForceFeedbackLevelArrow1_LowerRight", CONFIG_VECTOR2 },
    { "ForceFeedbackLevelArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "ForceFeedbackLevelArrow2_LowerRight", CONFIG_VECTOR2 },
    { "SaturationLevelArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "SaturationLevelArrow1_LowerRight", CONFIG_VECTOR2 },
    { "SaturationLevelArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "SaturationLevelArrow2_LowerRight", CONFIG_VECTOR2 },
    { "DeadzoneLevelArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "DeadzoneLevelArrow1_LowerRight", CONFIG_VECTOR2 },
    { "DeadzoneLevelArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "DeadzoneLevelArrow2_LowerRight", CONFIG_VECTOR2 },
};
class MouseInput;

static const float kSelectorX = 520.0f;   // 0x004e1500
static const float kTitleX = 54.0f;   // 0x004e1504
static const float kTitleY = 142.0f;   // 0x004e1508
static const float kSelectorWidth = 400.0f;   // 0x004e150c
// 2026-12-24 (iteration 343): LoopE is retired (nothing uses it). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 343): LoopCol is retired (nothing uses it). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 343): LoopScl is retired (nothing uses it). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 340): plain stores, the volatile casts had no effect. Previous line: commit 2e8ec187.
// 2026-12-24 (iteration 343): LoopSclV is retired (nothing uses it). Previous lines: commit 8124cf5a.
struct LoopCol0 { int v; LoopCol0() {} ~LoopCol0() {} };
struct LoopSclQ { float x, y; LoopSclQ() {} ~LoopSclQ() {} };
// FUNCTION: RALLYTROPHY 0x424960
// original: FUN_00424960 (fastcall, SEH).
// Title colour through the inline SetColorObj(Color(...)) setter; the (1, 1) scale object is assigned in both arms of
// the selected test. Scale constants are named statics so the constant loads first (reloc order).
// History: analysis/history/unk_4243b0.md
int MenuScreen8DC::Frame()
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
            for (int i = 0; i < 6; i++) {
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                if (m_selected != i && m_items[i]->Contains(*g_mouseInput->GetPosition())) {
                    m_selected = i;
                    m_game->Play(0);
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
            if (m_selected == 5) {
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
                m_selected = 5;
            } else if (m_selected >= 6) {
                m_selected = 0;
            }
            int cx = (int)(m_items[m_selected]->GetTopLeft().x +
                           (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y +
                           (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition((Vec2*)&C_Warp(cx * sx, cy * sy));
        }
        for (int i = 0; i < 6; i++) {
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
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[8]->Contains(*g_mouseInput->GetPosition())) dir--;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[6]->Contains(*g_mouseInput->GetPosition())) dir--;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[10]->Contains(*g_mouseInput->GetPosition())) dir--;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[12]->Contains(*g_mouseInput->GetPosition())) dir--;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[9]->Contains(*g_mouseInput->GetPosition())) dir++;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[7]->Contains(*g_mouseInput->GetPosition())) dir++;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[11]->Contains(*g_mouseInput->GetPosition())) dir++;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[13]->Contains(*g_mouseInput->GetPosition())) dir++;
            if (m_selected == 0) {
                m_game->Play(1);
                clicked = 1;
                continue;
            }
            if (m_selected == 5) {
                done = 1;
                continue;
            }
        }
        if (dir != 0) {
            switch (m_selected) {
            case 1:
                Toggle(&g_forceOptions.enabled, dir);
                break;
            case 2:
                AdjustVolume(&g_forceOptions.level, dir * 5);
                break;
            case 3:
                AdjustVolume(&g_forceOptions.sensitivity, dir * 5);
                break;
            case 4:
                AdjustVolume(&g_forceOptions.deadZone, dir * 5);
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
            text->Print(g_renderDevice, kTitleX * g_screenScaleX, kTitleY * g_screenScaleY, GetText(0x3e), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
            game->DrawLineBox(517.0f, 243.0f);
            HudPoint scale = *game->GetScale();
            for (int i = 0; i < 6; i++) {
                int selected = (i == m_selected);
                // 2026-12-15 (iteration 219, EH findings C): col before sc (the original's unwind map has the 4-byte object in the lower slot, state 16, then the 8-byte one); same bytes.
                LoopCol0 col;
                LoopSclQ sc;
                if (selected) { col.v = TextColors::selected.value; sc.x = 1.0f; sc.y = 1.0f; }
                else { col.v = TextColors::item.value; sc.x = 1.0f; sc.y = 1.0f; }
                text->color.value = col.v;
                text->Print(g_renderDevice, six[i].x, six[i].y, six[i].text.c_str(), 0, sc.x, sc.y);
                float x = kSelectorX * g_screenScaleX;
                float y = six[i].y;
                switch (i) {
                case 1:
                    DrawSelector(text, &two[g_forceOptions.enabled].text, x, y, kSelectorWidth * sx, selected, g_forceOptions.enabled, 0, 1);
                    break;
                case 2:
                    DrawSlider(x, y, g_forceOptions.level, selected);
                    break;
                case 3:
                    DrawSlider(x, y, g_forceOptions.sensitivity, selected);
                    break;
                case 4:
                    DrawSlider(x, y, g_forceOptions.deadZone, selected);
                    break;
                }
            }
            g_game->DrawMenuFrame(1, 5, 0, 1, 1, -1.0f);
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

// FUNCTION: RALLYTROPHY 0x425220
// original: FUN_00425220 (SEH). Loads the 14 hit-test rectangles from data/menu/controlmenu.ini.
// Three UIRect* locals (site 1 / 2-13 / 14) plus one discarded Bal(1) before the last site make the last two
// push_backs inline. Loads the 14 hit-test rectangles from data/menu/controlmenu.ini.
// History: analysis/history/unk_4243b0.md
// 2026-12-24 (iteration 336): real std::string, std::vector push_back and UIRect (include/hit_rects.h). Previous lines: commit f36ec135.
void MenuScreen8DC::LoadLayout()
{
    Config config;
    UIRect* rect;
    UIRect* arrow1;
    UIRect* arrow2;
    config.Define(g_controlMenuKeys, 0x1c);
    std::string filename("data/menu/controlmenu.ini");
    config.Load(filename.c_str(), true, false, 0);
    ADD_HIT_RECT(rect, m_items, "ConfigureControllersText");
    ADD_HIT_RECT(rect, m_items, "ForceFeedbackStateText");
    ADD_HIT_RECT(rect, m_items, "ForceFeedbackLevelText");
    ADD_HIT_RECT(rect, m_items, "SaturationLevelText");
    ADD_HIT_RECT(rect, m_items, "DeadzoneLevelText");
    ADD_HIT_RECT(rect, m_items, "BackText");
    ADD_HIT_RECT(arrow1, m_items, "ForceFeedbackStateArrow1");
    ADD_HIT_RECT(arrow2, m_items, "ForceFeedbackStateArrow2");
    ADD_HIT_RECT(rect, m_items, "ForceFeedbackLevelArrow1");
    ADD_HIT_RECT(rect, m_items, "ForceFeedbackLevelArrow2");
    ADD_HIT_RECT(rect, m_items, "SaturationLevelArrow1");
    ADD_HIT_RECT(rect, m_items, "SaturationLevelArrow2");
    ADD_HIT_RECT(rect, m_items, "DeadzoneLevelArrow1");
    ADD_HIT_RECT(rect, m_items, "DeadzoneLevelArrow2");
}

// 2026-12-24 (iteration 340): below Frame, which holds an unwind state around each call: VC6 drops the state when it has already
// compiled the callee and knows it cannot throw.
// FUNCTION: RALLYTROPHY 0x4243d0
HudPoint UIRect::GetTopLeft()
{
    return *(HudPoint*)&left;
}

// FUNCTION: RALLYTROPHY 0x4243f0
HudPoint UIRect::GetBottomRight()
{
    return *(HudPoint*)&right;
}

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
// 2026-12-24 (iteration 343): MenuScreen8DC::Draw is defined in the class (0x4414c0 is the inline copy, tools/link.py --list folds).
// 2026-12-24 (iteration 343): the DWORD overload of WrappedGlyphFont::SetColor takes a Color and is defined in the class (include/glyph_font.h).

// The linker folded this copy with RaceOptionsMenu::Release 0x43ff80 (2026-12-24, iteration 340).
void MenuScreen8DC::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}
