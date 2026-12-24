// MenuScreenA48 (0x439170-0x43a38f): embedded in MenuManager at +0xa48.
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_439170.h"
#include <string.h>
#include <vector>
#include <math.h>
#include <stdlib.h>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "unk_445e80.h"
#include "unk_44ea60.h"
#include "unk_43f9e0.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "hud_prims.h"
#include "unk_4303e0.h"

extern "C" void __fastcall HostSendSettings(void* host); // T_56b0b8::FUN_00485400 (thiscall)

// ---- from group draft Z3 ----
static const float B2_titleX = 54.0f;    // 0x4e1714 (.rdata in the original: a read-only constant, still loaded first: fld const; fmul scale)
static const float B2_titleY = 142.0f;   // 0x4e1718
static const float B2_listX = 520.0f;    // 0x4e1710
static const float B2_COLW = 400.0f;     // 0x4e171c


// ---- from group draft Z4 ----



#include "hud_pair.h"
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
struct NR_Vec {
    std::allocator<UIRect*> alloc;
    UIRect** first;
    UIRect** last;
    UIRect** end;
    void Insert(UIRect** pos, unsigned int n, UIRect* const& value);
    void InsertOne(UIRect** pos, UIRect* const& value) { Insert(pos, 1, value); }
    void PushBack(UIRect* const& value) { InsertOne(last, value); }
};
#pragma comment(linker, "/alternatename:??0NR_Point@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0NR_Rect@@QAE@UNR_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
#pragma comment(linker, "/alternatename:?Insert@NR_Vec@@QAEXPAPAVUIRect@@IABQAV2@@Z=?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z")
typedef char NR_VectorLayoutCheck[sizeof(NR_Vec) == sizeof(std::vector<UIRect*>) ? 1 : -1];
static float NR_Y = 262.0f;
// NR_Margin (10.0f) is the pooled literal 0x4e1330 in the original: written as the literal (iteration 188).
static float NR_X = 54.0f;
static float NR_Step = 42.0f;

// FUNCTION: RALLYTROPHY 0x439170
MenuScreenA48::MenuScreenA48()
{
    m_selected = 0;
}

// FUNCTION: RALLYTROPHY 0x439230
// SYMBOL: ??_GMenuScreenA48@@UAEPAXI@Z
typedef void Generated_439230();

// FUNCTION: RALLYTROPHY 0x439250
MenuScreenA48::~MenuScreenA48()
{
    Release();
}


// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct NS_String {
    int alloc;
    char* ptr;
    unsigned int len, res;
    void AssignCall(const char* s, unsigned int n); // 0x404ba0
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n); // 0x402960
    void AssignA(const char* s) { AssignCall(s, strlen(s)); }
    void AssignB(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
};
#pragma comment(linker, "/alternatename:?AssignCall@NS_String@@QAEXPBDI@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z")
#pragma comment(linker, "/alternatename:?Grow@NS_String@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@NS_String@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#define NS_TEXT(text) (*(NS_String*)&(text))
// NS_X is NR_X: one static serves both menus (the original has one literal, iteration 188).
// NS_Y is NR_Y: one static serves both menus (the original has one literal, iteration 188).
// NS_Step is NR_Step: one static serves both menus (the original has one literal, iteration 188).
static float NS_BackY = 610.0f;

/* FUNCTION: RALLYTROPHY 0x439310 */
// Exact 1401-byte match / 64 relocations. First four assigns remain calls.
// Operand audit: docs/analysis/network-options-setup.md.
void MenuScreenA48::Setup(MenuGame* game)
{
    if (m_state) return;
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    NS_TEXT(items[0].text).AssignA(GetText(0x119));
    NS_TEXT(items[1].text).AssignA(GetText(0x11a));
    NS_TEXT(items[2].text).AssignA(GetText(0x11c));
    NS_TEXT(items[3].text).AssignA(GetText(0x11b));
    NS_TEXT(items[4].text).AssignB(GetText(0x18));
    NS_TEXT(onOff[0].text).AssignB(GetText(2));
    NS_TEXT(onOff[1].text).AssignB(GetText(1));
    NS_TEXT(four[0].text).AssignB(GetText(9));
    NS_TEXT(four[1].text).AssignB(GetText(10));
    NS_TEXT(four[2].text).AssignB(GetText(11));
    NS_TEXT(four[3].text).AssignB(GetText(0x26));
    NS_TEXT(seven[0].text).AssignB(GetText(0x28));
    NS_TEXT(seven[1].text).AssignB("0.5s");
    NS_TEXT(seven[2].text).AssignB("1.0s");
    NS_TEXT(seven[3].text).AssignB("1.5s");
    NS_TEXT(seven[4].text).AssignB("2.0s");
    NS_TEXT(seven[5].text).AssignB("2.5s");
    NS_TEXT(seven[6].text).AssignB("3.0s");
    float y = NR_Y * sy;
    float x = NR_X * sx;
    float step = NR_Step * sy;
    for (int i = 0; i < 5; ++i) {
        items[i].unk20 = -1;
        items[i].x = x;
        items[i].y = y;
        y += step;
    }
    Begin(game);
    items[4].y = NS_BackY * sy;
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x439890
int MenuScreenA48::Run(MenuGame* game, NetRace* session)
{
    net = session;
    Setup(game);
    int result;
    do {
        result = Frame();
    } while (result != -1);
    if (g_networkGame && g_netSession) HostSendSettings(g_netSession);
    return -1;
}

// FUNCTION: RALLYTROPHY 0x4398e0
// original: FUN_004398e0 (thiscall; MenuScreenA48::Frame)
// Title colour through the inline SetColorObj(Color(...)); the item (1, 1) scale object is assigned in both arms
// of the
// selected test (reference-count slot rule, see NOTES).
// History: analysis/history/unk_439170.md
int MenuScreenA48::Frame()
{
    int done = 0;
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->vf42(8);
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
            HudPoint mouse = *(HudPoint*)&g_mouseX;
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
                Toggle(&g_damageEffects, dir);
                break;
            case 1:
                Toggle(&g_ghostMode, dir);
                break;
            case 2:
                AdjustValue(&g_availableCars, dir, 0, 3);
                break;
            case 3:
                AdjustValue(&g_kickoutTime, dir, 0, 6);
                break;
            }
        }
        MenuGame* game = m_game;
        game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->vf38(0);
            game->DrawVideo(0);
            text->SetColorObj(Color(g_menuTitleColor));
            text->scaleX = g_screenScaleX * 2.0f;
            text->scaleY = g_screenScaleY * 2.0f;
            text->Print(g_renderDevice, B2_titleX * g_screenScaleX, B2_titleY * g_screenScaleY, GetText(0x3f), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
            game->DrawLineBox(517.0f, 243.0f);
            HudPoint scale = *game->GetScale();
            for (int i = 0; i < 5; i++) {
                int selected = (i == m_selected);
                Color col;
                HudPoint one;
                if (selected) { col.value = g_menuSelectedColor; one.x = 1.0f; one.y = 1.0f; }
                else { col.value = g_menuItemColor; one.x = 1.0f; one.y = 1.0f; }
                text->color.value = col.value;
                text->Print(g_renderDevice, items[i].x, items[i].y, items[i].text.c_str(), 0, one.x, one.y);
                HudPoint pos;
                pos.x = B2_listX * g_screenScaleX;
                pos.y = items[i].y;
                switch (i) {
                case 0:
                    DrawToggle(text, onOff, pos.x, pos.y, B2_COLW * sx, selected, g_damageEffects, 0, 1);
                    break;
                case 1:
                    DrawToggle(text, onOff, pos.x, pos.y, B2_COLW * sx, selected, g_ghostMode, 0, 1);
                    break;
                case 2:
                    DrawToggle(text, four, pos.x, pos.y, B2_COLW * sx, selected, g_availableCars, 0, 3);
                    break;
                case 3:
                    DrawToggle(text, seven, pos.x, pos.y, B2_COLW * sx, selected, g_kickoutTime, 0, 6);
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
void MenuScreenA48::BuildRects()
{
    Pair top, bottom;
    float y = NR_Y - 10.0f;
    UIRect* r;
    for (int i = 0; i < 4; ++i) {
        top.x = NR_X;
        bottom.x = NR_X + 960.0f;
        top.y = y + (float)i * NR_Step;
        bottom.y = y + (float)(i + 1) * NR_Step;
        r = (UIRect*)new A_Rect(top, *(HudPoint*)&bottom);
        ((NR_Vec*)&m_items)->PushBack(r);
    }
    top.x = NR_X;
    top.y = 607.0f;
    bottom.x = NR_X + 420.0f;
    bottom.y = NR_Step * 607.0f;
    r = (UIRect*)new A_Rect(top, *(HudPoint*)&bottom);
    ((NR_Vec*)&m_items)->PushBack(r);
    top.x = 500.0f;
    bottom.x = 550.0f;
    top.y = NR_Y;
    bottom.y = NR_Y + 221.0f;
    r = (UIRect*)new A_Rect(top, *(HudPoint*)&bottom);
    ((NR_Vec*)&m_items)->PushBack(r);
    top.x = 900.0f;
    bottom.x = 950.0f;
    top.y = NR_Y;
    bottom.y = NR_Y + 221.0f;
    r = (UIRect*)new A_Rect(top, *(HudPoint*)&bottom);
    ((NR_Vec*)&m_items)->PushBack(r);
}

// FUNCTION: RALLYTROPHY 0x43a360
// SYMBOL: _$E23
typedef void Generated_43a360();

// FUNCTION: RALLYTROPHY 0x43a380
// SYMBOL: _$E22
typedef void Generated_43a380();
