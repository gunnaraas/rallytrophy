// ReplayMenu (0x44b930-0x44d25f): the replay-list screen. Map: analysis/range-44b930.md; classes in
// include/unk_44b930.h.
// Work groups: FA-1 (lifecycle, Setup, Run, BuildRects, RefreshRecords, Draw: prefix FA1_), FA-2 (Frame),
// FA-3 (DrawField).
#include <string>
#include <stddef.h>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_44b930.h"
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
#include "unk_441370.h"
#include "unk_45e480.h"
#include "hud_prims.h"
#include "unk_4303e0.h"

// ---- Group FA-1 ----
// A 2D point whose copy constructor is out of line (0x424300).
#include "hud_pair.h"
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct FA1_Point {
    FA1_Point() {}
    FA1_Point(const FA1_Point& other); // 0x424300
    ~FA1_Point() {}
    float x, y;
};
#endif
// The HUD rectangle as BuildRects calls it: constructor 0x4390a0 out of line.
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class FA1_Rect {
public:
    FA1_Rect(FA1_Point topLeft, HudPoint bottomRight); // 0x4390a0
    float f[5];
};
#endif

// Layout constants of the 1024x768 design space (kept as named constants: the original does not fold them).
static const float FA1_LEFT = 54.0f;     // title and back text x
static const float FA1_TITLEX = 54.0f;    // Slot3 header text x (its own constant at 0x4e19a8)
static const float FA1_TITLEY = 142.0f;   // Slot3 header text y
static const float FA1_TOP = 262.0f;     // first row
static const float FA1_PITCH = 42.0f;    // row pitch
static const float FA1_BACKY = 610.0f;   // back text y
static const float FA1_COLX = 485.0f;    // replay column x
static const float FA1_ROWY = 260.0f;    // replay rows y
// FA1_MARGIN (20.0f) is the pooled literal 0x4e1654 in the original: written as the literal (iteration 188).
// FA1_TITLEW (420.0f) is the pooled literal 0x4e16a0 in the original: written as the literal (iteration 188).
// FA1_BACKW (200.0f) is the pooled literal 0x4e1648 in the original: written as the literal (iteration 187).
// FA1_SLOTW (430.0f) is the pooled literal 0x4e169c in the original: written as the literal (iteration 188).
// FA1_BACKMARGIN (10.0f) is the pooled literal 0x4e1330 in the original: written as the literal (iteration 188).
static const float FA3_RIGHT = 908.0f;    // DrawField: right-aligned value x

// ---- Group FA-2: Frame ----
struct FA2_Point {
    FA2_Point(float px, float py)
    {
        x = px;
        y = py;
    }
    ~FA2_Point() {}
    float x, y;
};
// File-local view of the Game object: the replay store at +0x2dd0 (Game::replayStore in unk_4303e0.h is an untyped
// GameReplays).
// 2026-12-15: the view is gone; MenuGame::replayStore (include/unk_450ee0.h) is the ReplayStore* at +0x2dd0.
typedef char AssertReplayMenuGameStore[offsetof(MenuGame, replayStore) == 0x2dd0 ? 1 : -1];
#define FA2_STORE (m_game->replayStore)


// ---- Group FA-3: DrawField ----
// A VC6 std::string seen through its layout (allocator, pointer, length, reserve). DrawField's string operations are
// expanded to different depths (the inline budget runs out part way through the function), so each site is pinned:
// out-of-line assign/append (0x404ba0/0x403ba0) and the expansions that end in _Eos (0x402960) or set the terminator
// inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct FA3_Str {
    int alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
    void AssignCall(const char* s, unsigned int n);   // 0x404ba0
    void AppendCall(const char* s, unsigned int n);   // 0x403ba0
    bool Grow(unsigned int n, bool trim);              // 0x402980
    void Eos(unsigned int n);                         // 0x402960
    static void Xlen();                                // 0x4bd00b
    void AssignA(const char* s) { AssignCall(s, strlen(s)); }
    void AppendA(const char* s) { AppendCall(s, strlen(s)); }
    void AssignB(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    void AssignC(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            len = n;
            ptr[n] = 0;
        }
    }
    void AppendD(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            Xlen();
        }
        if (n > 0) {
            unsigned int total = len + n;
            if (Grow(total, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                Eos(total);
            }
        }
    }
    void AppendC(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            Xlen();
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
};
#define FA3_L (*(FA3_Str*)&left)
#define FA3_R (*(FA3_Str*)&right)

// FUNCTION: RALLYTROPHY 0x44b930
ReplayMenu::ReplayMenu()
{
    m_selected = 0;
    m_state = 0;
}

// FUNCTION: RALLYTROPHY 0x44b9a0
// SYMBOL: ??_GReplayMenu@@UAEPAXI@Z
typedef void Generated_44b9a0();

// FUNCTION: RALLYTROPHY 0x44b9c0
ReplayMenu::~ReplayMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x44ba30
// original: FUN_0044ba30 (slot 1). y is declared after m_state = 1 and reused for label 1, which swaps the
// y is declared after m_state = 1 and reused for label 1: this orders the shared y temporary and the pointer slots.
// History: analysis/history/unk_44b930.md
void ReplayMenu::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    float x = FA1_LEFT * g_screenScaleX;
    m_game = game;
    m_state = 1;
    float y = FA1_TOP * g_screenScaleY;
    labels[0].text = GetText(0x19f);
    labels[0].x = x;
    labels[0].y = y;
    y = FA1_BACKY * g_screenScaleY;
    labels[1].text = GetText(0x18);
    labels[1].x = x;
    labels[1].y = y;
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x44bc00
int ReplayMenu::Run(MenuGame* game)
{
    Setup(game);
    m_selected = 0;
    return Frame();
}

// FUNCTION: RALLYTROPHY 0x44bc30
// original: FUN_0044bc30. The mouse warp builds a temporary with an inline constructor and destructor (FA2_Point).
// The unused local std::string is only there for the frame layout and its inline constructor.
int ReplayMenu::Frame()
{
    HudPoint mouse;
    int done = 0;
    std::string unused;
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->vf42(8);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int picked = 0;
    g_keyboardInput->ClearKeys();
    int first = 1;
    RefreshRecords();
    int wait = 0;
    while (PumpMessages(wait) && !done && !picked) {
        int hit;
        m_game->Update();
        mouse = *(HudPoint*)&g_mouseX;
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
                g_mouseInput->SetPosition((Vec2*)&FA2_Point(cx * sx, cy * sy));
            } else if (m_selected >= 2 && m_selected <= 9) {
                if (FA2_STORE->Load(m_selected - 2)) {
                    m_game->Play(1);
                    picked = 1;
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
            g_mouseInput->SetPosition((Vec2*)&FA2_Point(cx * sx, cy * sy));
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
                g_mouseInput->SetPosition((Vec2*)&FA2_Point(cx * sx, cy * sy));
            }
            hit = HitTest(mouse, 2, 9);
            if (hit != -1) {
                if (FA2_STORE->Load(hit - 2)) {
                    m_game->Play(1);
                    picked = 1;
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

// 2026-12-14 (iteration 187, reloccheck): right edges are width + left (the original's fld/fadd operand order).
// 2026-12-14 (iteration 187, reloccheck): the back rect's right edge is left + the pooled literal 200.0 (0x4e1648), not
// FA1_BACKW (now unused).
// FUNCTION: RALLYTROPHY 0x44c320
void ReplayMenu::BuildRects()
{
    float top;
    UIRect* rect;
    Pair a;
    HudPoint b;
    top = FA1_TOP - 20.0f;
    b.x = 420.0f + FA1_LEFT;
    a.x = FA1_LEFT;
    a.y = top;
    b.y = FA1_PITCH + top;
    rect = (UIRect*)new A_Rect(a, b);
    m_items.push_back(rect);
    b.x = FA1_LEFT + 200.0f;
    a.x = FA1_LEFT;
    a.y = FA1_BACKY - 10.0f;
    b.y = FA1_BACKY + FA1_PITCH;
    rect = (UIRect*)new A_Rect(a, b);
    m_items.push_back(rect);
    for (int i = 0; i < 8; i++) {
        b.x = 430.0f + FA1_COLX;
        a.x = FA1_COLX;
        a.y = i * FA1_PITCH + top;
        b.y = (i + 1) * FA1_PITCH + top;
        rect = (UIRect*)new A_Rect(a, b);
        m_items.push_back(rect);
    }
}

// FUNCTION: RALLYTROPHY 0x44c580
// original: FUN_0044c580
// The two rec->rally reads must stay CSE partners; append the flagE label in each arm (not `s = flag ? .. : ..`) so
// rally takes edx. 908 is a static const FA3_RIGHT (const loaded first).
// History: analysis/history/unk_44b930.md
void ReplayMenu::DrawField(int k)
{
    WrappedGlyphFont* text = m_game->rankText;
    std::string left;
    std::string right;
    Color color(g_menuItemColor);
    ReplayRecord* rec = &records[k];
    char buf[0x20];
    char dateBuf[0x20];
    if (rec->empty) {
        return;
    }
    float x = g_screenScaleX * 485.0f;
    float y = g_screenScaleY * 598.0f;
    FA3_L.AssignA(GetText(0x9a));
    FA3_L.AppendA(": ");
    text->color.value = color.value;
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    x = FA3_RIGHT * g_screenScaleX - text->GetWidth(rec->driver, 0);
    text->Print(g_renderDevice, x, y, rec->driver, 0, 1.0f, 1.0f);
    y = g_screenScaleY * 18.0f + y;
    x = g_screenScaleX * 485.0f;
    FA3_L.AssignA(GetText(0x61));
    FA3_L.AppendA(": ");
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    FA3_L.AssignA(GetText(0x138 + rec->carClass));
    x = FA3_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    y = g_screenScaleY * 18.0f + y;
    x = g_screenScaleX * 485.0f;
    FA3_L.AssignA(GetText(0xf9));
    FA3_L.AppendA(": ");
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    FA3_L.AssignB(GetText(0xb4 + rec->rally));
    FA3_L.AppendA(" ");
    BYTE flag = rec->unk6e;
    if (flag) {
        FA3_L.AppendA(GetText(0x2a));
    } else {
        FA3_L.AppendA(GetText(0x1b));
    }
    FA3_L.AppendA(" ");
    int v = rec->value;
    if (flag) {
        v -= *(int*)((BYTE*)m_game + rec->rally * 1512 + 0x3680);
    }
    itoa(v, buf, 10);
    FA3_L.AppendA(buf);
    x = FA3_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    y = g_screenScaleY * 18.0f + y;
    x = g_screenScaleX * 485.0f;
    FA3_L.AssignB(GetText(0x1a0));
    FA3_L.AppendD(": ");
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    if (rec->unk6d) {
        FA3_L.AssignC(GetText(0x1a2));
    } else {
        FA3_L.AssignC(GetText(0x1a1));
    }
    x = FA3_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    y = g_screenScaleY * 18.0f + y;
    x = g_screenScaleX * 485.0f;
    FA3_L.AssignC(GetText(0x171));
    FA3_L.AppendD(": ");
    text->color.value = color.value;
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    GetDateFormatA(0x400, 0, &rec->date, NULL, dateBuf, 0x20);
    FA3_R.AssignC(dateBuf);
    GetTimeFormatA(0x400, 0, &rec->date, NULL, dateBuf, 0x20);
    FA3_R.AppendC(" / ");
    FA3_R.AppendC(dateBuf);
    x = FA3_RIGHT * g_screenScaleX - text->GetWidth(right.c_str(), 0);
    text->Print(g_renderDevice, x, y, right.c_str(), 0, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x44cf80
void ReplayMenu::RefreshRecords()
{
    for (int i = 0; i < 8; i++) {
        FA2_STORE->Load(i, &records[i]);
    }
}

// 2026-12-14 (iteration 187, reloccheck): the title x is its own 54.0 constant (FA1_TITLEX, 0x4e19a8), not FA1_LEFT.
// FUNCTION: RALLYTROPHY 0x44cfb0
// original: FUN_0044cfb0 (vtable slot 3, Draw)
// Two Print calls (if/else on the record name, not a ternary argument), y loaded before x. `int sel = (i ==
// m_selected)` is computed before `Color col` is constructed; constants scaled const * scale. Vtable slot 3 (Draw).
// History: analysis/history/unk_44b930.md
// 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1) (previous line `void ReplayMenu::Slot3(int skipPresent)`: commit bf7c959).
void ReplayMenu::Draw(int skipPresent)
{
    MenuGame* game = m_game;
    WrappedGlyphFont* text = game->smallText;
    game->UpdateVideo();
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->vf38(0);
        game->DrawVideo(0);
        text->SetColorObj(Color(g_menuTitleColor));
        text->scaleX = g_screenScaleX * 2.0f;
        text->scaleY = g_screenScaleY * 2.0f;
        text->Print(g_renderDevice, FA1_TITLEX * g_screenScaleX, FA1_TITLEY * g_screenScaleY, GetText(0x19e), 0, 1.0f, 1.0f);
        text->SetScale(g_screenScaleX, g_screenScaleY);
        game->DrawLineBox(480.0f, 240.0f);
        game->DrawLineLoadSave(480.0f, 590.0f);
        for (int i = 0; i < 10; i++) {
            int sel = (i == m_selected);
            Color col;
            col.value = sel ? g_menuSelectedColor : g_menuItemColor;
            text->color.value = col.value;
            float x, y;
            if (i < 2) {
                y = labels[i].y;
                x = labels[i].x;
                text->Print(g_renderDevice, x, y, labels[i].text.c_str(), 0, 1.0f, 1.0f);
            } else {
                x = FA1_COLX * g_screenScaleX;
                y = ((i - 2) * FA1_PITCH + FA1_ROWY) * g_screenScaleY;
                if (records[i - 2].empty)
                    text->Print(g_renderDevice, x, y, GetText(0x27), 0, 1.0f, 1.0f);
                else
                    text->Print(g_renderDevice, x, y, records[i - 2].label, 0, 1.0f, 1.0f);
            }
        }
        if (m_selected > 1) {
            DrawField(m_selected - 2);
        }
        g_game->DrawMenuFrame(1, 1, 1, 1, 1, -1.0f);
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        if (skipPresent != 1) {
            g_renderDevice->Present();
        }
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x44d230
// SYMBOL: _$E23
typedef void Generated_44d230();

// FUNCTION: RALLYTROPHY 0x44d250
// SYMBOL: _$E22
typedef void Generated_44d250();
