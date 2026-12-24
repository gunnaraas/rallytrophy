// 2026-12-04: rung 4 readability: unk130 -> carClass (item 3 "class" selector, 0 = all, 1..22 = car class filter); DrawRanking reads the record table and text renderer through the shared GameView (include/unk_481390.h) instead of a local H4d_Game view.
// GameScreen1E9C (0x42c2b0-0x42e92f): the screen embedded in the Game object at +0x1e9c. Map: analysis/range-4266c0.md
// module 4; class in include/unk_42c2b0.h.
// Work groups: H4a (lifecycle, Setup, Release, Run, DrawFlag, module-end stubs; prefix H4a_), H4b (0x42c8e0),
// H4c (0x42d710), H4d (0x42ddc0).
#include <string>
#include "nullstr.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44ea60.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "hud_prims.h"
#include "unk_42c2b0.h"
#include "unk_4303e0.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// ---- Group H4a ----
// The Game object as Setup reads it: the TrackSelectMenu (+0x3aec) count blocks (+0x148, 0x5e8 bytes each) and the
// flag sheet.
// 2026-12-15 (iteration 203): H4a_Rally/H4a_Game are gone: the Game object is include/unk_4303e0.h (flags, trackSelect.rally[i].numExpert/numArcade).
// struct H4a_Rally {
//     BYTE unk0[0x2c];
//     int limitA;                     // 0x2c
//     int limitB;                     // 0x30
//     BYTE unk34[0x5e8 - 0x34];
// };
// struct H4a_Game {
//     BYTE unk0[0x3aec + 0x148];
//     H4a_Rally count[5];                // 0x3c34
//     BYTE unk5ccc[0x1390f8 - (0x3aec + 0x148 + 5 * 0x5e8)];
//     Sprite* flags;                     // 0x1390f8
// };
// std::string::assign(const char*) expanded by hand (VC6 spends a small inline budget per function): the first four
// label assigns of Setup call _Eos (0x402960), the last three write the terminator inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct H4a_Str {
    BYTE alloc[4];
    char* ptr;
    unsigned int len;
    unsigned int res;
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    void AssignOut(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    void AssignInline(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            ptr[len = n] = 0;
        }
    }
};
#define H4a_OUT(label, id) ((H4a_Str*)&(label).text)->AssignOut(GetText(id))
#define H4a_IN(label, id) ((H4a_Str*)&(label).text)->AssignInline(GetText(id))
// Layout constants (the original reads each as a separate .rdata object: fld const; fmul scale).
static float H4a_step = 42.0f;         // 0x4e15cc
static float H4a_backY = 684.0f;       // 0x4e15d4


// ---- from group draft H4b ----
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class H4b_String {
public:
    H4b_String(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    ~H4b_String() { Free(true); }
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
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim = false); // 0x402980
    unsigned int max_size() const;     // 0x402aa0
    void Copy(unsigned int n);         // 0x402ab0
    void Eos(unsigned int n) { ptr[len = n] = 0; }
    bool GrowInline(unsigned int n, bool trim)
    {
        if (max_size() < n) {
            std::_Xlen();
        }
        if (ptr != 0 && Refcnt(ptr) != 0 && Refcnt(ptr) != 255) {
            if (n == 0) {
                --Refcnt(ptr), Tidy(false);
                return false;
            } else {
                Copy(n);
                return true;
            }
        }
        if (n == 0) {
            if (trim) {
                Tidy(true);
            } else if (ptr != 0) {
                Eos(0);
            }
            return false;
        } else {
            if (trim && (31 < reserve || reserve < n)) {
                Tidy(true);
                Copy(n);
            } else if (!trim && reserve < n) {
                Copy(n);
            }
            return true;
        }
    }
    // assign(const char*) with _Grow out of line
    void AssignCall(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    // assign(const char*) with _Grow expanded
    void Assign(const char* s)
    {
        unsigned int n = strlen(s);
        if (GrowInline(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    void Append(const char* s) { Append(s, strlen(s)); }
    void Append(const char* s, unsigned int m)
    {
        if (std::string::npos - len <= m) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < m && Grow(n = len + m)) {
            std::char_traits<char>::copy(ptr + len, s, m);
            Eos(n);
        }
    }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};

// 2026-12-15 (iteration 203): H4b_Game is gone: Game::DrawMenuFrameLong (include/unk_4303e0.h).
// class H4b_Game {
// public:
//     void DrawMenuFrameLong(int a, int b, int c, int d, int e, float f); // 0x435ca0
// };

extern int g_rowValueTextIds[];             // text ids of the value row's first three entries (index stage - 1) [0x4f7548]
extern unsigned char g_keyPressedReturn, g_keyPressedEscape, g_keyPressedLeft, g_keyPressedUp, g_keyPressedRight, g_keyPressedDown;  // 0x57ba35, 0x57ba43, 0x57ba4d, 0x57ba4e, 0x57ba4f, 0x57ba50

// Layout constants (the original multiplies const * scale: fld const; fmul mem).
static float H4b_titleX = 54.0f;       // 0x4e15d8
static float H4b_titleY = 136.0f;      // 0x4e15dc
static float H4b_toggleX = 250.0f;     // 0x4e160c
static float H4b_toggleW = 320.0f;     // 0x4e162c
static float H4b_valueX = 300.0f;      // 0x4e1608
static float H4b_valueW = 270.0f;      // 0x4e1628


// ---- from group draft H4d ----
extern int DAT_004f7550[];             // per-class row count table

// A std::string through its layout (allocator, pointer, length, reserve): the original keeps _Tidy (0x402700), _Grow
// (0x402980) and _Xlen (0x4bd00b) out of line and expands assign/append/the destructor inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct H4D_Str {
    H4D_Str(const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { Tidy(false); }
    ~H4D_Str()
    {
        if (ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, res + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, res = 0;
    }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Assign(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            len = n;
            ptr[n] = 0;
        }
    }
    void Append(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            std::_Xlen();
        }
        if (n > 0) {
            unsigned int total = len + n;
            if (Grow(total, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                len = total;
                ptr[total] = 0;
            }
        }
    }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

// The layout constants stay variables (the original does not fold sums like 212 + 1024).
// Screen-layout constants the original reads from .rdata (not literals), scaled by the screen size.
static const float H4D_ROWSTEP = 32.0f;   // 0x004e15d0
static const float H4D_COLRANK = 227.0f;   // 0x004e15e8
static const float H4D_COLFLAG = 243.0f;   // 0x004e15ec
static const float H4D_HEADX = 247.0f;   // 0x004e15f0
static const float H4D_TITLEX = 613.0f;   // 0x004e15f8
static const float H4D_ROWY = 366.0f;   // 0x004e1618
static const float H4D_HEADY = 333.0f;   // 0x004e161c
static const float H4D_RALLYY = 261.0f;   // 0x004e1620
static const float H4D_STAGEY = 293.0f;   // 0x004e1624
// 2026-12-24 (iteration 339): constants of this file (0x4e15e4, 0x4e1614); the size 1024 x 512 reads the program's shared literals. Previous line: commit 49036c08.
static const float H4D_X0 = 212.0f, H4D_Y0 = 251.0f;
// H4D_TIMEOFS (73.0f, 0x4e165c) and H4D_DATEOFS (64.0f, 0x4e1658) are pooled float literals in the original: written as the literals (iteration 188).
static float H4D_COLNAME = 277.0f, H4D_COLCLASS = 516.0f, H4D_COLTIME = 723.0f, H4D_COLDATE = 875.0f;

// FUNCTION: RALLYTROPHY 0x42c2b0
GameScreen1E9C::GameScreen1E9C()
{
    m_selected = 0;
    m_state = 0;
    unk124 = 0;
    carClass = 0;
    rally = 1;
    value0 = 1;
    value1 = 1;
    stage = 1;
}

// FUNCTION: RALLYTROPHY 0x42c360
// SYMBOL: ??_GGameScreen1E9C@@UAEPAXI@Z
typedef void Generated_42c360();

// FUNCTION: RALLYTROPHY 0x42c380
GameScreen1E9C::~GameScreen1E9C()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x42c400
void GameScreen1E9C::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    mode = 0;
    m_game = game;
    m_state = 1;
    float x = g_screenScaleX * 54.0f;
    float y = g_screenScaleY * 166.0f;
    H4a_OUT(items[0], 0xb1);
    items[0].x = x;
    items[0].y = y;
    x = g_screenScaleX * 54.0f;
    y += H4a_step * g_screenScaleY;
    H4a_OUT(items[1], 0x29);
    items[1].x = x;
    items[1].y = y;
    y += H4a_step * g_screenScaleY;
    H4a_OUT(items[2], 0x1b);
    items[2].x = x;
    items[2].y = y;
    y += H4a_step * g_screenScaleY;
    H4a_OUT(items[3], 0x61);
    items[3].x = x;
    items[3].y = y;
    y = H4a_backY * g_screenScaleY;
    H4a_IN(items[4], 0x18);
    items[4].x = x;
    items[4].y = y;
    H4a_IN(toggle[0], 0x35);
    H4a_IN(toggle[1], 0x2a);
    box = new Sprite();
    box->texture = new Texture("data/menu/highscorebox.tga", 0x841, 0);
    box->texture->Upload(g_renderDevice);
    box->flags = 2;
    box->materialSources = 0xf;
    box->emissive[0] = 1.0f;
    box->emissive[1] = 1.0f;
    box->emissive[2] = 1.0f;
    box->emissive[3] = 1.0f;
    box->srcBlend = 5;
    box->diffuse[0] = 1.0f;
    box->diffuse[1] = 1.0f;
    box->diffuse[2] = 1.0f;
    box->diffuse[3] = 1.0f;
    box->destBlend = 6;
    box->alphaOp = 2;
    flags = m_game->flags;
    for (int i = 0; i < 5; i++) {
        limitA[i] = m_game->trackSelect.rally[i].numExpert;
        limitB[i] = m_game->trackSelect.rally[i].numArcade;
    }
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x42c860
void GameScreen1E9C::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        if (box) {
            delete box->texture;
            delete box;
        }
        box = 0;
        DeleteItemRects();
    }
}

// FUNCTION: RALLYTROPHY 0x42c8c0
void GameScreen1E9C::Run(MenuGame* game)
{
    Setup(game);
    Frame();
}

// FUNCTION: RALLYTROPHY 0x42c8e0
// original: Frame (thiscall; GameScreen1E9C::Frame)
// Title colour goes through the inline SetColorObj(Color(...)) setter (see NOTES).
// History: analysis/history/unk_42c2b0.md
int GameScreen1E9C::Frame()
{
    HudPoint mouse;
    int done = 0;
    H4b_String str;
    char buf[32];
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->SetDepthFunc(8);
    float s = g_renderDevice->GetWidth() * 0.0009765625f;
    g_keyboardInput->ClearKeys();
    WrappedGlyphFont* text = m_game->smallText;
    int first = 1;
    int wait = 0;
    while (PumpMessages(wait) && !done) {
        m_game->Update();
        mouse = *(HudPoint*)&g_mouseX;
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            int hit = HitTest(mouse, 0, 3);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        int dx = 0;
        int dy = 0;
        if (g_keyPressedEscape) {
            done = 1;
            continue;
        }
        if (g_keyPressedReturn && m_selected == 4) {
            done = 1;
            continue;
        }
        if (g_keyPressedDown) {
            dy = 1;
        } else if (g_keyPressedUp) {
            dy = -1;
        }
        if (g_keyPressedRight) {
            dx = 1;
        } else if (g_keyPressedLeft) {
            dx = -1;
        }
        m_selected += dy;
        int sel = m_selected;
        if (dy) {
            m_game->Play(0);
        }
        if (sel < 0) {
            m_selected = 4;
        } else if (sel >= 5) {
            m_selected = 0;
        }
        if (dy) {
            float cx = m_items[m_selected]->GetTopLeft().x +
                       (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f;
            float cy = m_items[m_selected]->GetTopLeft().y +
                       (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f;
            SetCursorPos((int)(cx * g_screenScaleX), (int)(cy * g_screenScaleY));
        }
        int hit = HitTest(mouse, 0, 4);
        if (hit != -1 && !dy) {
            if (m_selected != hit) {
                m_game->Play(0);
            }
            m_selected = hit;
        }
        if (g_leftButtonPressed) {
            HudPoint click = *(HudPoint*)&g_mouseX;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            m_items[6]->Contains(*g_mouseInput->GetPosition());
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            m_items[7]->Contains(*g_mouseInput->GetPosition());
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[4]->Contains(*g_mouseInput->GetPosition())) {
                done = 1;
                continue;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[5]->Contains(*g_mouseInput->GetPosition())) {
                dx++;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[6]->Contains(*g_mouseInput->GetPosition()) ||
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                m_items[7]->Contains(*g_mouseInput->GetPosition())) {
                dx--;
            }
        }
        if (dx) {
            switch (m_selected) {
            case 0:
                if (mode) {
                    value1 = stage;
                } else {
                    value0 = stage;
                }
                AdjustValue(&mode, dx, 0, 1);
                if (mode) {
                    stage = value1;
                    if (limitA[rally - 1] + 3 < stage) {
                        stage = limitA[rally - 1] + 3;
                    }
                } else {
                    stage = value0;
                }
                break;
            case 1:
                AdjustValue(&rally, dx, 1, 5);
                if (!mode) {
                    if (limitA[rally - 1] + 3 < stage) {
                        stage = limitA[rally - 1] + 3;
                    }
                } else {
                    if (limitB[rally - 1] < stage) {
                        stage = limitB[rally - 1];
                    }
                }
                break;
            case 2:
                if (!mode) {
                    AdjustValue(&stage, dx, 1, limitA[rally - 1] + 3);
                } else {
                    AdjustValue(&stage, dx, 1, limitB[rally - 1]);
                }
                break;
            case 3:
                AdjustValue(&carClass, dx, 0, 22);
                break;
            }
        }
        MenuGame* game = m_game;
        game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->EnableLights(0);
            game->DrawVideo(0);
            text->SetColorObj(Color(g_menuTitleColor));
            text->scaleX = g_screenScaleX * 2.0f;
            text->scaleY = g_screenScaleY * 2.0f;
            text->Print(g_renderDevice, H4b_titleX * g_screenScaleX, H4b_titleY * g_screenScaleY, GetText(0x2d), 0,
                        1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
            DrawRanking();
            for (int i = 0; i < 5; i++) {
                int selected = (i == m_selected);
                Color col;
                col.value = selected ? g_menuSelectedColor : g_menuItemColor;
                float y = items[i].y;
                float x = items[i].x;
                text->color.value = col.value;
                text->Print(g_renderDevice, x, y, items[i].text.c_str(), 0, 1.0f, 1.0f);
                switch (i) {
                case 0:
                    x = H4b_toggleX * s;
                    DrawToggle(text, toggle, x, y, H4b_toggleW * g_screenScaleX, selected, mode, 0, 1);
                    break;
                case 1:
                    x = H4b_valueX * s;
                    _itoa(rally, buf, 10);
                    str.AssignCall(buf);
                    str.Append("/");
                    _itoa(5, buf, 10);
                    str.Append(buf);
                    DrawSelector(text, (std::string*)&str, x, y, H4b_valueW * g_screenScaleX, selected, rally, 1, 5);
                    break;
                case 2:
                    x = H4b_valueX * s;
                    if (!mode) {
                        if (stage <= 3) {
                            str.Assign(GetText(g_rowValueTextIds[stage - 1]));
                        } else {
                            _itoa(stage - 3, buf, 10);
                            str.Assign(buf);
                        }
                    } else {
                        _itoa(stage, buf, 10);
                        str.Assign(buf);
                    }
                    DrawSelector(text, (std::string*)&str, x, y, H4b_valueW * g_screenScaleX, selected, stage, 1,
                                 !mode ? limitA[rally - 1] + 3 : limitB[rally - 1]);
                    break;
                case 3:
                    x = H4b_valueX * s;
                    if (!carClass) {
                        str.Assign(GetText(0x26));
                    } else {
                        _itoa(carClass, buf, 10);
                        str.Assign(buf);
                    }
                    DrawSelector(text, (std::string*)&str, x, y, H4b_valueW * g_screenScaleX, selected, carClass, 0, 22);
                    break;
                }
            }
            // 2026-12-15 (iteration 241): was `((Game*)DAT_0056b0c8)->DrawMenuFrameLong(-1, 4, 0, 1, 1, 678.0f);` (DAT_0056b0c8 is the Game; the view cast is gone).
            g_game->DrawMenuFrameLong(-1, 4, 0, 1, 1, 678.0f);
            DrawCursor(mouse);
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
    }
    int r = m_selected;
    if (mode) {
        value1 = stage;
    } else {
        value0 = stage;
    }
    if (done || g_quitRequested) {
        r = -1;
        m_game->Play(2);
    }
    return r;
}

// ---- Group H4c ----
// 2026-12-15 (iteration 203): H4c_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): H4c_Rect is HudRectNew in include/hud_prims.h.
static float H4c_x = 54.0f;        // 0x4e15e0
static float H4c_w = 720.0f;       // 0x4e1650
// H4c_mid (300.0f, 0x4e1608) is H4b_valueX: one static serves both functions (iteration 188).
// H4c_gap (8.0f) is the pooled literal 0x4e1644 in the original: written as the literal (iteration 188).
static float H4c_btn = 42.0f;      // 0x4e1640
// H4c_back (200.0f, 0x4e1648) is a pooled float literal in the original: written as the literal (iteration 187).
// H4c_margin (10.0f) is the pooled literal 0x4e1330 in the original: written as the literal (iteration 188).
// H4c_three (3.0f, 0x4e13dc) is a pooled float literal in the original: written as the literal (iteration 187).
// H4c_four (4.0f, 0x4e164c) is a pooled float literal in the original: written as the literal (iteration 187).
static float H4c_base = 166.0f;    // 0x4e1610
// H4c_trim (20.0f) is the pooled literal 0x4e1654 in the original: written as the literal (iteration 188).

// std::vector<UIRect*> (same layout) whose insert(pos, 1, x) stays an out-of-line call: VC6 spends its inline budget
// per push_back site, so pinning the first three sites leaves the original's expansion (one size() call before the
// growth arm, size() CSE-d in max()) for the last five. See study/FINDINGS.md.
class H4c_Vec {
public:
    void insert(UIRect** pos, unsigned n, UIRect* const& x);
    UIRect** end() { return last; }
    std::allocator<UIRect*> alloc;
    UIRect** first;
    UIRect** last;
    UIRect** unk;
};
// original: FUN_0042d710 (creates the hit rectangles)
// 2026-12-14 (iteration 187, reloccheck): x+w, x+back and step*3 / step*4 operand order flipped to the original's fld/fadd
// and fld/fmul operands (same bytes, the constants were read from the wrong addresses before); step*3, step*4 and
// x+200 use the pooled float literals (0x4e13dc, 0x4e164c, 0x4e1648), so H4c_back/H4c_three/H4c_four are now unused.
// FUNCTION: RALLYTROPHY 0x42d710
// Uses the H4c_Vec twin for the first three pushes; the `items` reference is taken after the first new.
// History: analysis/history/unk_42c2b0.md
void GameScreen1E9C::BuildRects()
{
    Pair a;
    HudPoint b;
    UIRect* rect;
    float top = H4c_base - 20.0f;
    b.x = H4c_w + H4c_x;
    a.x = H4c_x;
    a.y = top;
    b.y = H4a_step + top;
    rect = (UIRect*)new A_Rect(a, b);
    std::vector<UIRect*>& items = m_items;
    ((H4c_Vec&)items).insert(((H4c_Vec&)items).end(), 1, rect);
    b.x = H4c_w + H4c_x;
    a.x = H4c_x;
    a.y = H4a_step + top;
    b.y = H4a_step + H4a_step + top;
    rect = (UIRect*)new A_Rect(a, b);
    ((H4c_Vec&)items).insert(((H4c_Vec&)items).end(), 1, rect);
    b.x = H4c_w + H4c_x;
    a.x = H4c_x;
    a.y = H4a_step + H4a_step + top;
    b.y = H4a_step * 3.0f + top;
    rect = (UIRect*)new A_Rect(a, b);
    ((H4c_Vec&)items).insert(((H4c_Vec&)items).end(), 1, rect);
    b.x = H4c_w + H4c_x;
    a.x = H4c_x;
    a.y = H4a_step * 3.0f + top;
    b.y = H4a_step * 4.0f + top;
    rect = (UIRect*)new A_Rect(a, b);
    items.push_back(rect);
    b.x = H4c_x + 200.0f;
    a.x = H4c_x;
    a.y = H4a_backY - 10.0f;
    b.y = H4a_backY + H4a_step;
    rect = (UIRect*)new A_Rect(a, b);
    items.push_back(rect);
    a.x = 554.0f;
    b.x = 596.0f;
    a.y = 150.0f;
    b.y = 329.0f;
    rect = (UIRect*)new A_Rect(a, b);
    items.push_back(rect);
    b.x = (a.x = H4b_valueX - 8.0f) + H4c_btn;
    a.y = H4a_step + top;
    b.y = H4a_step * 4.0f + top;
    rect = (UIRect*)new A_Rect(a, b);
    items.push_back(rect);
    b.y = H4a_step + top;
    a.x = 242.0f;
    b.x = 284.0f;
    a.y = top;
    rect = (UIRect*)new A_Rect(a, b);
    items.push_back(rect);
}

// original: FUN_0042ddc0
// FUNCTION: RALLYTROPHY 0x42ddc0
// History: analysis/history/unk_42c2b0.md
void GameScreen1E9C::DrawRanking()
{
    H4D_Str line;
    Vec2 uv[4];
    Vec2 pos[4];
    Color color;
    char timeBuf[0x20];
    char buf[0x20];
    WrappedGlyphFont* text = m_game->rankText; // 2026-12-15 (iteration 241): was `((GameView*)m_game)->rankText` (MenuGame names 0x1390bc too)
    pos[0].x = pos[3].x = H4D_X0 * g_screenScaleX;
    uv[0].x = uv[3].x = 0.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].y = pos[1].y = H4D_Y0 * g_screenScaleY;
    // 2026-12-24 (tools/linkcheck.py): operands in the original's order (its first load is the constant named second before). Previous lines: commit acb60c81.
    pos[1].x = pos[2].x = (H4D_X0 + 1024.0f) * g_screenScaleX;
    pos[2].y = pos[3].y = (H4D_Y0 + 512.0f) * g_screenScaleY;
    color.value = 0xffffffff;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(box);`: commit f85f30c).
    g_renderDevice->SetMaterial(box);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(pos, uv, color, 1.0f, 1.0f);
    text->color.value = color.value;
    float y = H4D_HEADY * g_screenScaleY;
    float x = H4D_HEADX * g_screenScaleX;
    text->Printf(g_renderDevice, x, y, GetText(0x95));
    x = H4D_COLCLASS * g_screenScaleX;
    text->Printf(g_renderDevice, x, y, GetText(0x61));
    x = H4D_COLTIME * g_screenScaleX;
    if (mode == 0) {
        text->Printf(g_renderDevice, x, y, GetText(0xb2));
    } else {
        text->Printf(g_renderDevice, x, y, GetText(0xb3));
    }
    x = H4D_COLDATE * g_screenScaleX;
    text->Printf(g_renderDevice, x, y, GetText(0xb4));
    x = H4D_TITLEX * g_screenScaleX;
    y = H4D_RALLYY * g_screenScaleY;
    line.Assign(GetText(0x19));
    line.Append(": ");
    line.Append(GetText(0xb4 + rally));
    text->Printf(g_renderDevice, x, y, line.c_str());
    x = H4D_TITLEX * g_screenScaleX;
    y = H4D_STAGEY * g_screenScaleY;
    line.Assign(GetText(0xf9));
    line.Append(": ");
    if (mode == 0) {
        if (stage > 3) {
            line.Append(GetText(0xb1 + rally * 10 + stage));
        }
    } else {
        line.Append(GetText(limitA[rally - 1] + (rally * 5 + 0x5a) * 2 + stage));
    }
    text->Printf(g_renderDevice, x, y, line.c_str());
    int n = carClass;
    if (n) {
        n = DAT_004f7550[n] + 1;
    }
    color.value = g_menuItemColor;
    text->color.value = color.value;
    y = H4D_ROWY * g_screenScaleY;
    // 2026-12-15 (iteration 241): the three record reads go through `((Game*)m_game)` (interim view cast: MenuGame (m_game) is a view of the Game; was `(GameView*)`).
    // 2026-12-16 (iteration 248): MenuGame is Game: the interim view cast is gone (`m_game->records`).
    for (int i = 0; i < 10; i++) {
        RecordEntry* rec;
        if (mode == 0) {
            if (stage <= 3) {
                rec = m_game->records.GetRecord(rally - 1, stage - 1, i, n);
            } else {
                rec = m_game->records.GetRecordSkip3(rally - 1, stage - 4, i, n);
            }
        } else {
            rec = m_game->records.GetRecordSkip3(rally - 1, limitA[rally - 1] + stage - 1, i, n);
        }
        x = H4D_COLRANK * g_screenScaleX;
        itoa(i + 1, buf, 10);
        text->Printf(g_renderDevice, x - text->GetWidth(buf, 0) * 0.5f, y, buf);
        DrawFlag(H4D_COLFLAG * g_screenScaleX, y, (char)rec->nationality);
        text->SetScaleX(1.0f);
        float w = text->GetWidth(rec->name, 0);
        float k = (H4D_COLCLASS - H4D_COLNAME - 10.0f) / w;
        if (k > 1.0f) {
            k = 1.0f;
        }
        text->SetScaleX(k * g_screenScaleX);
        text->Printf(g_renderDevice, H4D_COLNAME * g_screenScaleX, y, rec->name);
        text->SetScaleX(g_screenScaleX);
        x = H4D_COLCLASS * g_screenScaleX;
        text->Printf(g_renderDevice, x, y, GetText(rec->carModel + 0x138));
        x = (H4D_COLTIME + 73.0f) * g_screenScaleX;
        FormatTime((mode != 1 && stage > 3) ? rec->splits[10] : rec->time, timeBuf);
        text->Printf(g_renderDevice, x - text->GetWidth(timeBuf, 0) * g_screenScaleX * 0.5f, y, timeBuf);
        x = (H4D_COLDATE + 64.0f) * g_screenScaleX;
        GetDateFormatA(0x400, 0, (SYSTEMTIME*)rec->date, NULL, timeBuf, 0x20);
        text->Printf(g_renderDevice, x - text->GetWidth(timeBuf, 0) * g_screenScaleX * 0.5f, y, timeBuf);
        y += H4D_ROWSTEP * g_screenScaleY;
    }
}

// FUNCTION: RALLYTROPHY 0x42e760
void GameScreen1E9C::DrawFlag(float x, float y, int flag)
{
    Vec2 uv[4];
    Vec2 pos[4];
    Color color;
    color.value = 0xffffffff;
    int col = flag & 3;
    int row = flag >> 2;
    uv[0].x = uv[3].x = col * 0.25f;
    uv[0].y = uv[1].y = row * 0.0625f;
    uv[2].x = uv[1].x = (col + 1.0f) * 0.25f;
    uv[2].y = uv[3].y = (row + 1.0f) * 0.0625f;
    pos[0].x = pos[3].x = x;
    pos[0].y = pos[1].y = y;
    pos[2].x = pos[1].x = g_screenScaleX * 32.0f + x;
    pos[2].y = pos[3].y = g_screenScaleY * 16.0f + y;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(flags);`: commit f85f30c).
    g_renderDevice->SetMaterial(flags);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(pos, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x42e900
// SYMBOL: _$E23
typedef void Generated_42e900();

// FUNCTION: RALLYTROPHY 0x42e920
// SYMBOL: _$E22
typedef void Generated_42e920();

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
void GameScreen1E9C::Draw(int) {}
