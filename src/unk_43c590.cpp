// MenuManager (0x43c590-0x43d76f): the top-level menu screen. Map: analysis/range-43c590.md; class in
// include/unk_43c590.h.
// Work groups: M1 (lifecycle, Setup, module-end stubs; prefix M1_), M2 (Release, dispatch), M3 (Frame), M4 (BuildRects).
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "hud_prims.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "unk_445e80.h"
#include "unk_44ea60.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "unk_4303e0.h"

// ---- Group M1 ----
// Layout constants of Setup (the original reads each from .rdata as a separate object: fld const; fmul scale).
static float M1_firstY = 262.0f;         // 0x4e17b0
static float M1_textX = 54.0f;          // 0x4e17b8
static float M1_step = 42.0f;           // 0x4e17b4
static float M1_backY = 610.0f;          // 0x4e17c4


// ---- from group draft Y2 ----
// 2026-12-15 (iteration 203): M2_Screen2 / M2_Screen5 are gone: MenuScreen2A8::Run / MenuScreenA48::Run.
// class M2_Screen2 { public: int Run(MenuGame*, NetRace*); };
class M2_Screen4 { public: int Run(MenuGame*, NetRace*); };
// class M2_Screen5 { public: int Run(MenuGame*, NetRace*); };
extern "C" int __stdcall FUN_0042a210(int);


// ---- from group draft Y3 ----
static float M3_titleX = 54.0f;    // 0x4e17bc (plain static: the original multiplies const * scale)
static float M3_titleY = 142.0f;   // 0x4e17c0


// ---- from group draft Y4 ----
// 2026-12-15 (iteration 203): M4_Point is HudPointOut in include/hud_prims.h.

// 2026-12-15 (iteration 203): M4_Rect is HudRectNew in include/hud_prims.h.

// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class M4_String {
public:
    M4_String(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    M4_String(const char* s) : alloc(std::allocator<char>())
    {
        Tidy(false);
        Assign(s);
    }
    ~M4_String() { Free(true); }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free(bool built)
    {
        if (!built || ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, reserve = 0;
    }
    void Tidy(bool built);               // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);            // 0x402960
    void Assign(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};

extern ConfigKey g_optionsMenuKeys[];  // 0x4f8da0

#define M4_ADD(upper, lower) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(upper), \
                                    *(const HudPoint*)&config.GetVector2(lower)); \
        std::vector<UIRect*>& v = m_items; \
        v.insert(v.end(), rect); \
    } while (0)

// FUNCTION: RALLYTROPHY 0x43c590
MenuManager::MenuManager()
{
    m_state = 0;
    m_game = 0;
    m_selected = 0;
}

// FUNCTION: RALLYTROPHY 0x43c660
// SYMBOL: ??_GMenuManager@@UAEPAXI@Z
typedef void Generated_43c660();

// FUNCTION: RALLYTROPHY 0x43c680
MenuManager::~MenuManager()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x43c770
// The label loop spends VC6's inline budget through SetX (an inline call), which leaves exactly the first four string
// assigns' _Eos calls out of line; SetY or plain stores for both move the cut.
void MenuManager::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    float xs = g_renderDevice->GetWidth() * 0.0009765625f;
    float ys = g_renderDevice->GetHeight() * 0.0013020834f;
    title = GetText(0x3a);
    textScaleX = xs * 32.0f;
    unk40 = -1;
    textScaleY = ys * 16.0f;
    items[0].text = GetText(0x3b);
    items[1].text = GetText(0x3c);
    items[2].text = GetText(0x3d);
    items[3].text = GetText(0x3e);
    items[4].text = GetText(0x3f);
    items[5].text = GetText(0x18);
    WrappedGlyphFont* text = game->smallText;
    float y = M1_firstY * ys;
    for (int i = 0; i < 6; i++) {
        items[i].unk20 = -1;
        items[i].height = (float)text->lineHeight;
        items[i].width = text->GetWidth(items[i].text.c_str(), 1);
        items[i].SetX(M1_textX * xs);
        items[i].y = y;
        y += M1_step * ys;
    }
    items[5].y = M1_backY * ys;
    Begin(game);
    sound.Setup(game);
    raceOptions.Setup(game);
    screen2a8.Setup(game);
    screen8dc.Setup(game);
    screena48.Setup(game);
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x43cae0
void MenuManager::Release()
{
    if (m_state) {
        ((MenuScreen*)&raceOptions)->Release();
        ((MenuScreen*)&screen2a8)->Release();
        ((MenuScreen*)&sound)->Release();
        ((MenuScreen*)&screen8dc)->Release();
        ((MenuScreen*)&screena48)->Release();
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}

// FUNCTION: RALLYTROPHY 0x43cb50
void MenuManager::ApplyDetailSettings(int arg)
{
    screen2a8.ApplyDetailSettings(arg);
}

// FUNCTION: RALLYTROPHY 0x43cb70
int MenuManager::Run(MenuGame* game, NetRace* session)
{
    net = session;
    Setup(game);
    for (;;) {
        int index = Frame() + 1;
        if ((unsigned int)index > 5)
            continue;
        switch (index) {
        case 0: SaveProgressFile("data/options.cfg"); return -1;
        case 1: raceOptions.Run(m_game, net); break;
        case 2: screen2a8.Run(m_game, net); break;
        case 3: sound.Run(m_game, net); break;
        case 4: ((M2_Screen4*)&screen8dc)->Run(m_game, net); break;
        case 5: screena48.Run(m_game, net); break;
        }
    }
}

// Item scale of MenuManager::Frame: assigned in both arms of the selected test (see the function's notes).
struct M3_Sc { float x, y; M3_Sc() {} ~M3_Sc() {} };
// FUNCTION: RALLYTROPHY 0x43cc50
// original: FUN_0043cc50 (thiscall; MenuManager::Frame)
// Item scale is an empty-ctor object assigned (1, 1) in BOTH arms of the selected test (refcount slot rule, NOTES).
// Title colour goes through the inline SetColorObj setter; keep `!= 0` in the second Contains loop.
// History: analysis/history/unk_43c590.md
int MenuManager::Frame()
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
            for (int i = 0; i < 6; i++) {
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
        if (g_keyPressed[VK_RETURN] || g_leftButtonPressed) {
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
            int sel = m_selected + dir;
            m_selected = sel;
            if (sel < 0) {
                m_selected = 5;
            } else if (sel >= 6) {
                m_selected = 0;
            }
            int cx = (int)(m_items[m_selected]->GetTopLeft().x +
                           (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y +
                           (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            SetCursorPos((int)(cx * sx), (int)(cy * sy));
        }
        for (int i = 0; i < 6; i++) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_selected != i && m_items[i]->Contains(*g_mouseInput->GetPosition()) != 0) {
                m_selected = i;
                m_game->Play(0);
            }
        }
        MenuGame* game = m_game;
        HudPoint scale = *game->GetScale();
        game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->vf38(0);
            game->RenderVideo();
            game->DrawVideo(1);
            text->SetColorObj(Color(g_menuTitleColor));
            text->scaleX = g_screenScaleX * 2.0f;
            text->scaleY = g_screenScaleY * 2.0f;
            text->Print(g_renderDevice, M3_titleX * g_screenScaleX, M3_titleY * g_screenScaleY, GetText(0x2c), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
            for (int i = 0; i < 6; i++) {
                int selected = (i == m_selected);
                Color col;
                M3_Sc one;
                if (selected) { col.value = g_menuSelectedColor; one.x = 1.0f; one.y = 1.0f; }
                else { col.value = g_menuItemColor; one.x = 1.0f; one.y = 1.0f; }
                text->color.value = col.value;
                text->Print(g_renderDevice, items[i].x, items[i].y, items[i].text.c_str(), 0, one.x, one.y);
            }
            g_game->DrawMenuFrame(1, 5, 1, 1, 1, -1.0f);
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

// 2026-12-14 (iteration 190, relocset): the config path was the raw address (const char*)0x4f8efc; it is the pooled string literal "data/menu/optionsmenu.ini" (the original relocates there).
// FUNCTION: RALLYTROPHY 0x43d1b0
// Config-driven creation of the six top-level menu hit rectangles.
void MenuManager::BuildRects()
{
    Config config;
    UIRect* rect;
    config.Define(g_optionsMenuKeys, 12);
    M4_String path("data/menu/optionsmenu.ini");
    config.Load(path.c_str(), true, false, 0);
    M4_ADD("RaceText_UpperLeft", "RaceText_LowerRight");
    M4_ADD("GraphicsText_UpperLeft", "GraphicsText_LowerRight");
    M4_ADD("SoundAndMusicText_UpperLeft", "SoundAndMusicText_LowerRight");
    M4_ADD("ControlsText_UpperLeft", "ControlsText_LowerRight");
    M4_ADD("MultiplayerText_UpperLeft", "MultiplayerText_LowerRight");
    M4_ADD("BackText_UpperLeft", "BackText_LowerRight");
}

// FUNCTION: RALLYTROPHY 0x43d740
// SYMBOL: _$E23
typedef void Generated_43d740();

// FUNCTION: RALLYTROPHY 0x43d760
// SYMBOL: _$E22
typedef void Generated_43d760();
