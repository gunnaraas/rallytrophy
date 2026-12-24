// SlotMenu (0x44ea60-0x450edf): the eight-slot list screen. Map: analysis/range-44ea60.md; classes in
// include/unk_44ea60.h.
// Work groups: A (lifecycle, Setup, Run, BuildRects: prefix A_), B (RefreshSlots, DrawCaret, Draw), C (Frame: prefix C_),
// D (DrawField: prefix SMD_).
#include <string>
#include <stddef.h>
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
#include "unk_4303e0.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// ---- Group A ----
// A 2D point whose copy constructor is out of line (0x424300).
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct A_Point {
    A_Point() {}
    A_Point(const A_Point& other);     // 0x424300
    ~A_Point() {}
    float x, y;
};
#endif
// The HUD rectangle as BuildRects calls it: constructor 0x4390a0 out of line.
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class A_Rect {
public:
    A_Rect(A_Point topLeft, HudPoint bottomRight);   // 0x4390a0
    float f[5];
};
#endif

// Layout constants of the 1024x768 design space (kept as named constants: the original does not fold them).
static const float A_LEFT = 54.0f;       // title and back text x
static const float A_TOP = 262.0f;       // first row
static const float A_TITLEY = 142.0f;    // Slot3 header text y
static const float DF_RIGHT = 908.0f;    // right-aligned record text x
static const float A_PITCH = 42.0f;      // row pitch
static const float A_BACKY = 610.0f;     // back text y
static const float A_TITLEX = 54.0f;     // Slot3 header text x (its own constant at 0x4e19dc)
static const float A_COLX = 485.0f;      // slot column x
static const float A_ROWY = 260.0f;      // slot rows y
// A_MARGIN (20.0f) is the pooled literal 0x4e1654 in the original: written as the literal (iteration 188).
// A_TITLEW (420.0f) is the pooled literal 0x4e16a0 in the original: written as the literal (iteration 188).
// A_BACKW (200.0f) is the pooled literal 0x4e1648 in the original: written as the literal (iteration 187).
// A_SLOTW (430.0f) is the pooled literal 0x4e169c in the original: written as the literal (iteration 188).
// A_BACKMARGIN (10.0f) is the pooled literal 0x4e1330 in the original: written as the literal (iteration 188).

// FUNCTION: RALLYTROPHY 0x44ea60
SlotMenu::SlotMenu()
{
    m_selected = 0;
    m_state = 0;
}

// FUNCTION: RALLYTROPHY 0x44ead0
// SYMBOL: ??_GSlotMenu@@UAEPAXI@Z
typedef void Generated_44ead0();

// FUNCTION: RALLYTROPHY 0x44eaf0
SlotMenu::~SlotMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x44eb60
// Evidence: ev_94392a4f4c7f0f32c6614794aa714c68ec62939dfe64d102fd817b4a11bb08d1.
// Store the game pointer before float setup and reuse y for target stack slots.
void SlotMenu::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    m_game = game;
    m_state = 1;
    float x = A_LEFT * g_screenScaleX;
    float y = A_TOP * g_screenScaleY;
    labels[0].text = GetText(0x170);
    labels[0].x = x;
    labels[0].y = y;
    y = A_BACKY * g_screenScaleY;
    labels[1].text = GetText(0x18);
    labels[1].x = x;
    labels[1].y = y;
    float sx = A_COLX * g_screenScaleX;
    float sy = g_screenScaleY * 260.0f; // literal preserves target global/constant operand order
    float step = A_PITCH * g_screenScaleY;
    for (int i = 2; i < 10; i++) {
        labels[i].x = sx;
        labels[i].y = sy;
        sy += step;
    }
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x44ed70
int SlotMenu::Run(MenuGame* game)
{
    Setup(game);
    return Frame();
}

// ---- Group C: Frame ----
// The renderer's two extra fields the screen loop uses.
class C_Device : public RenderDevice {
public:
    int busy;                          // 0x2c
    BYTE unk30[0x5c - 0x30];
    int pending;                       // 0x5c: typed characters waiting
};
// The game object's confirmation dialog (0x436250), and the profile object at +0x2dcc.
// 2026-12-15 (iteration 204): C_Game is gone: Game::FUN_00436250 (include/unk_4303e0.h); the old text follows.
// class C_Game : public MenuGame {
// public:
//     int FUN_00436250(MenuScreen* screen);
// };
class C_Profile : public Player {
public:
    void SaveSlot(int slot);
};
// std::string operations the original keeps out of line at some call sites and expands inline at others (VC6 spends
// a small inline budget per function). The view has the layout of std::string (allocator, _Ptr, _Len, _Res);
// Tidy 0x402700, Grow 0x402980, Eos 0x402960, Split 0x402bd0, assign(const char*, n) 0x404ba0, assign(x, pos, n)
// 0x4024f0, erase 0x408de0.
// The mouse-warp temporary: inline constructor and empty destructor (see FA2_Point in unk_44b930.cpp).
struct C_WarpPoint {
    C_WarpPoint(float px, float py)
    {
        x = px;
        y = py;
    }
    ~C_WarpPoint() {}
    float x, y;
};

// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct C_Str {
    BYTE alloc[4];
    char* ptr;
    unsigned int len;
    unsigned int res;
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    void Split();                      // 0x402bd0
    void AssignN(const char* s, unsigned int n); // 0x404ba0
    void Assign(const std::string& x, unsigned int pos, unsigned int n); // 0x4024f0
    void Erase(unsigned int pos, unsigned int n); // 0x408de0
    const char* CStr() const { return ptr ? ptr : NullStr::Get(); }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    // assign(x, 0, npos) expanded; the nested erase calls and _Eos stay calls
    void AssignInline(const C_Str* x)
    {
        unsigned int m = x->len;
        unsigned int n;
        unsigned int lim = std::string::npos;
        if (lim < m) {
            m = lim;
        }
        if (this == x) {
            Erase(m, std::string::npos);
            Erase(0, 0);
        } else if (0 < m && m == x->len && Refcnt(x->CStr()) < 254) {
            Tidy(true);
            ptr = (char*)x->CStr();
            len = x->len;
            res = x->res;
            ++Refcnt(ptr);
        } else if (Grow(n = m, true)) {
            std::char_traits<char>::copy(ptr, x->CStr(), n);
            Eos(n);
        }
    }
    // erase(0, npos) expanded: _Split as a call, _Eos expanded
    void EraseAll()
    {
        unsigned int m = std::string::npos;
        Split();
        if (len < m) {
            m = len;
        }
        if (0 < m) {
            std::char_traits<char>::move(ptr, ptr + m, len - m);
            unsigned int n = len - m;
            if (Grow(n, false)) {
                EosInline(n);
            }
        }
    }
    // erase(pos) expanded: _Split as a call, _Eos expanded
    void EraseFromA(unsigned int pos)
    {
        unsigned int m = std::string::npos;
        if (len < pos) {
            std::_Xran();
        }
        Split();
        if (len - pos < m) {
            m = len - pos;
        }
        if (0 < m) {
            std::char_traits<char>::move(ptr + pos, ptr + pos + m, len - pos - m);
            unsigned int n = len - m;
            if (Grow(n, false)) {
                EosInline(n);
            }
        }
    }
    // erase(pos) expanded: _Split expanded, _Eos as a call
    void EraseFromB(unsigned int pos)
    {
        unsigned int m = std::string::npos;
        if (len < pos) {
            std::_Xran();
        }
        if (ptr != 0 && Refcnt(ptr) != 0 && Refcnt(ptr) != 255) {
            const char* temp = ptr;
            Tidy(true);
            AssignN(temp, strlen(temp));
        }
        if (len - pos < m) {
            m = len - pos;
        }
        if (0 < m) {
            std::char_traits<char>::move(ptr + pos, ptr + pos + m, len - pos - m);
            unsigned int n = len - m;
            if (Grow(n, false)) {
                Eos(n);
            }
        }
    }
    // append(count, ch): _Grow and _Eos as calls
    void AppendFill(unsigned int count, char ch)
    {
        if (std::string::npos - len <= count) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < count && Grow(n = count + len, false)) {
            std::char_traits<char>::assign(ptr + len, count, ch);
            Eos(n);
        }
    }
    // resize(n) with the variants above
    void ResizeA(unsigned int n)
    {
        n <= len ? EraseFromA(n) : AppendFill(n - len, '\0');
    }
    void ResizeB(unsigned int n)
    {
        n <= len ? EraseFromB(n) : AppendFill(n - len, '\0');
    }
    // operator+=(char): _Grow as a call, _Eos expanded
    // 2026-12-15 (iteration 242): as the header's append(1, ch) (two levels; the count parameter gives the original's
    // len-before-ptr load of `ptr + len`).
    void AppendN(unsigned int count, char ch)
    {
        if (std::string::npos - len <= count) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < count && Grow(n = len + count, false)) {
            std::char_traits<char>::assign(ptr + len, count, ch);
            EosInline(n);
        }
    }
    // _Eos expanded (through char_traits::assign as the header: puts the movsx of ch before the len/ptr loads)
    void EosInline(unsigned int n)
    {
        // fakematch: 2026-12-22 (iteration 302): xstring's _Eos is `assign(_Ptr[_Len = _N], _E(0))` (the old line here:
        // `std::char_traits<char>::assign(ptr[len = n], char(0));`). Reading the new length back from the member is the same
        // store and puts the operands of SlotMenu::Frame's three `ptr + len` adds in the original's order (1 byte -> exact).
        len = n;
        std::char_traits<char>::assign(ptr[len], char(0));
    }
    void AppendChar(char ch)
    {
        AppendN(1, ch);
    }
};
#define C_STR(s) ((C_Str*)&(s))
#define C_ASSIGN(dst, src) C_STR(dst)->Assign(src, 0, std::string::npos)
#define C_ERASE(dst) C_STR(dst)->Erase(0, std::string::npos)
// File-local view of the Game object (DAT_0056b0c8) at the heap object pointer +0x2dcc (Game::save in unk_4303e0.h
// is an untyped GameSave there; this module sees it as the profile / slot store).
// The pointer at Game+0x2dcc (MenuGame::save, a SaveGame in the header) is the profile / slot store here.
typedef char AssertMenuGameSave[offsetof(MenuGame, save) == 0x2dcc ? 1 : -1];
static __forceinline C_Profile* ProfileOf(void* game) { return (C_Profile*)((MenuGame*)game)->save; }
#define C_PROFILE ProfileOf(m_game)

// FUNCTION: RALLYTROPHY 0x44ed90
// 2026-12-22 (iteration 302): exact with `len = n; ptr[len]` in EosInline (see there).
// original: FUN_0044ed90
// History: analysis/history/unk_44ea60.md
int SlotMenu::Frame()
{
    HudPoint mouse;
    int done = 0;
    std::string saved;
    std::string unused;
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->vf42(8);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    clock = timeGetTime();
    editing = 0;
    g_keyboardInput->ClearKeys();
    int first = 1;
    m_selected = 0;
    RefreshSlots();
    ((C_Device*)g_renderDevice)->busy = 1;
    g_renderDevice->vf09();
    int wait = 0;
    while (PumpMessages(wait) && !done) {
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
            if (editing == 0) {
                m_selected = 0;
                dir = 1;
            } else {
                editing = 0;
                C_Str* lt = C_STR(labels[m_selected].text);
                lt->Assign(saved, 0, std::string::npos);
            }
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
                g_mouseInput->SetPosition((Vec2*)&C_WarpPoint(cx * sx, cy * sy));
            } else if (m_selected >= 2 && m_selected <= 9) {
                if (editing) {
                    if (labels[m_selected].text.length() > 0) {
                        int ok = 0;
                        if (records[m_selected - 2].kind > 0) {
                            ok = m_game->RunConfirmDialog(this);
                        } else {
                            ok = 1;
                        }
                        if (ok) {
                            strcpy(records[m_selected - 2].name, labels[m_selected].text.c_str());
                            C_PROFILE->SetName(records[m_selected - 2].name);
                            C_PROFILE->SaveSlot(m_selected - 2);
                            RefreshSlots();
                            editing = 0;
                        } else {
                            editing = 0;
                            C_Str* lt = C_STR(labels[m_selected].text);
                            lt->Assign(saved, 0, std::string::npos);
                        }
                    }
                } else {
                    editing = 1;
                    const std::string& src = labels[m_selected].text;
                    C_STR(saved)->Assign(src, 0, std::string::npos);
                    if (records[m_selected - 2].kind == 0) {
                        C_Str* le = C_STR(labels[m_selected].text);
                        le->Erase(0, std::string::npos);
                    }
                }
            }
        }
        if (g_keyPressed[VK_DOWN]) {
            dir++;
        } else if (g_keyPressed[VK_UP]) {
            dir--;
        }
        hit = HitTest(mouse, 0, 9);
        if (hit != -1 && dir == 0 && editing == 0) {
            if (m_selected != hit) {
                m_game->Play(0);
            }
            m_selected = hit;
        }
        if (editing == 0) {
            m_selected += dir;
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
        if (dir != 0 && editing == 0) {
            m_game->Play(0);
            float cx = m_items[m_selected]->GetTopLeft().x +
                       (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f;
            float cy = m_items[m_selected]->GetTopLeft().y +
                       (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition((Vec2*)&C_WarpPoint(cx * sx, cy * sy));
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
                g_mouseInput->SetPosition((Vec2*)&C_WarpPoint(cx * sx, cy * sy));
            }
            hit = HitTest(mouse, 2, 9);
            if (hit != -1) {
                if (editing) {
                    if (labels[m_selected].text.length() > 0) {
                        int ok = 0;
                        if (records[m_selected - 2].kind > 0) {
                            ok = m_game->RunConfirmDialog(this);
                        } else {
                            ok = 1;
                        }
                        if (ok) {
                            strcpy(records[m_selected - 2].name, labels[m_selected].text.c_str());
                            C_PROFILE->SaveSlot(hit - 2);
                            RefreshSlots();
                            editing = 0;
                        } else {
                            editing = 0;
                            C_ASSIGN(labels[m_selected].text, saved);
                        }
                    }
                } else {
                    editing = 1;
                    C_Str* lab = C_STR(labels[m_selected].text);
                    C_STR(saved)->AssignInline(lab);
                    if (records[m_selected - 2].kind == 0) {
                        lab->EraseAll();
                    }
                }
            }
        }
        if (editing && ((C_Device*)g_renderDevice)->pending > 0) {
            char c = g_renderDevice->ReadChar();
            if (c == 8) {
                int n = (int)labels[m_selected].text.length() - 1;
                if (n >= 0) {
                    C_STR(labels[m_selected].text)->ResizeA(n);
                }
            }
            for (unsigned i = 0; i < strlen("ABCDEFGHIJKLMNOPQRSTUVWXYZ\305\304\326abcdefghijklmnopqrstuvwxyz\345\344\366\334\374"
                                            "0123456789!%&/()=-+* ");
                 i++) {
                if ("ABCDEFGHIJKLMNOPQRSTUVWXYZ\305\304\326abcdefghijklmnopqrstuvwxyz\345\344\366\334\374"
                    "0123456789!%&/()=-+* "[i] == c) {
                    if (labels[m_selected].text.length() == 0x16) {
                        C_STR(labels[m_selected].text)->ResizeB(0x15);
                    }
                    C_STR(labels[m_selected].text)->AppendChar(c);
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
    ((C_Device*)g_renderDevice)->busy = 0;
    int r = m_selected;
    if (done || g_quitRequested) {
        r = -1;
        m_game->Play(2);
    }
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
    g_keyboardInput->ClearKeys();
    return r;
}

// original: FUN_0044fad0 (thiscall; creates the ten hit rectangles)
// 2026-12-14 (iteration 187, reloccheck): right edges are width + left (the original's fld/fadd operand order); the back
// rect uses the pooled literal 200.0 (0x4e1648), so A_BACKW is unused.
// FUNCTION: RALLYTROPHY 0x44fad0
void SlotMenu::BuildRects()
{
    float top;
    UIRect* rect;
    Pair a;
    HudPoint b;
    top = A_TOP - 20.0f;
    b.x = 420.0f + A_LEFT;
    a.x = A_LEFT;
    a.y = top;
    b.y = A_PITCH + top;
    rect = (UIRect*)new A_Rect(a, b);
    m_items.push_back(rect);
    b.x = A_LEFT + 200.0f;
    a.x = A_LEFT;
    a.y = A_BACKY - 10.0f;
    b.y = A_BACKY + A_PITCH;
    rect = (UIRect*)new A_Rect(a, b);
    m_items.push_back(rect);
    for (int i = 0; i < 8; i++) {
        b.x = 430.0f + A_COLX;
        a.x = A_COLX;
        a.y = i * A_PITCH + top;
        b.y = (i + 1) * A_PITCH + top;
        rect = (UIRect*)new A_Rect(a, b);
        m_items.push_back(rect);
    }
}

// A VC6 std::string seen through its layout (allocator at +0, pointer, length, reserve). DrawField's string
// operations are expanded to different depths (the inline budget runs out part way through the function), so
// each site is pinned: out-of-line assign/append (0x404ba0/0x403ba0), expansions that call _Eos (0x402960) or set
// the terminator inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct SMD_Str {
    int alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
    void AssignCall(const char* s, unsigned int n);   // 0x404ba0
    void AppendCall(const char* s, unsigned int n);   // 0x403ba0
    bool Grow(unsigned int n, bool trim);              // 0x402980
    void Eos(unsigned int n);                         // 0x402960
    static void Xlen();                                      // 0x4bd00b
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
#define SMD_L (*(SMD_Str*)&left)
#define SMD_R (*(SMD_Str*)&right)

// original: FUN_0044fd30
// FUNCTION: RALLYTROPHY 0x44fd30
// History: analysis/history/unk_44ea60.md
void SlotMenu::DrawField(int k)
{
    WrappedGlyphFont* text = m_game->rankText;
    std::string left;
    std::string right;
    Color color(g_menuItemColor);
    float x = g_screenScaleX * 485.0f;
    float y = g_screenScaleY * 598.0f;
    char buf[0x20];
    char dateBuf[0x20];
    if (records[k].kind == 1) {
        SMD_L.AssignA(GetText(0x9a));
        SMD_L.AppendA(": ");
        text->color.value = color.value;
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        x = DF_RIGHT * g_screenScaleX - text->GetWidth(records[k].text, 0);
        text->Print(g_renderDevice, x, y, records[k].text, 0, 1.0f, 1.0f);
    } else if (records[k].kind == 0) {
        return;
    } else {
        SMD_L.AssignA(GetText(0x96));
        SMD_L.AppendA(": ");
        text->color.value = color.value;
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        itoa(records[k].kind, buf, 10);
        SMD_L.AssignA(buf);
        x = DF_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = g_screenScaleY * 18.0f + y;
    x = g_screenScaleX * 485.0f;
    SMD_L.AssignA(GetText(0x9f));
    SMD_L.AppendA(": ");
    text->color.value = color.value;
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    SMD_L.AssignB(GetText(0xb4 + records[k].index));
    SMD_L.AppendA(" ");
    SMD_L.AppendA(GetText(0x1b));
    SMD_L.AppendA(" ");
    int v = records[k].value;
    if (g_arcadeMode) {
        v -= *(int*)((BYTE*)m_game + records[k].index * 1512 + 0x3680);
    }
    itoa(v, buf, 10);
    SMD_L.AppendA(buf);
    x = DF_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    if (records[k].kind == 1) {
        y = g_screenScaleY * 18.0f + y;
        x = g_screenScaleX * 485.0f;
        SMD_L.AssignB(GetText(0xa0));
        SMD_L.AppendA(": ");
        text->color.value = color.value;
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        if (records[k].count1 > 0) {
            itoa(records[k].count1, buf, 10);
            SMD_L.AssignB(buf);
        } else {
            SMD_L.AssignB("-");
        }
        x = DF_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        y = g_screenScaleY * 18.0f + y;
        x = g_screenScaleX * 485.0f;
        SMD_L.AssignC(GetText(0xa1));
        SMD_L.AppendD(": ");
        text->color.value = color.value;
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        if (records[k].count2 > 0) {
            itoa(records[k].count2, buf, 10);
            SMD_L.AssignC(buf);
        } else {
            SMD_L.AssignC("-");
        }
        x = DF_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = g_screenScaleY * 18.0f + y;
    x = g_screenScaleX * 485.0f;
    SMD_L.AssignC(GetText(0x171));
    SMD_L.AppendC(": ");
    text->color.value = color.value;
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    GetDateFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    SMD_R.AssignC(dateBuf);
    GetTimeFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    SMD_R.AppendC(" / ");
    SMD_R.AppendC(dateBuf);
    x = DF_RIGHT * g_screenScaleX - text->GetWidth(right.c_str(), 0);
    text->Print(g_renderDevice, x, y, right.c_str(), 0, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x450920
void SlotMenu::RefreshSlots()
{
    for (int i = 0; i < 8; i++) {
        m_game->save->GetSlotInfo(i, &records[i]); // 2026-12-15 (iteration 239): SaveGame::GetSlotInfo (was through the SlotStore view)
        if (records[i].kind) {
            labels[i + 2].text = records[i].name;
        } else {
            labels[i + 2].text = GetText(0x27);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x450a70
// original: FUN_00450a70 (thiscall that never reads this; the by-value Color parameter gives EH state 0)
void SlotMenu::DrawCaret(RenderDevice* device, float x, float y, Color color)
{
    void* material = g_game->GetMenuItems();
    HudPoint uv[4];
    HudPoint pos[4];
    uv[0].x = uv[3].x = 0.25f;
    uv[0].y = uv[1].y = 0.296875f;
    uv[1].x = uv[2].x = 0.2890625f;
    uv[2].y = uv[3].y = 0.375f;
    pos[0].x = x;
    pos[0].y = y;
    pos[2].x = pos[1].x = g_screenScaleX * 12.0f + x;
    pos[1].y = y;
    pos[3].y = pos[2].y = g_screenScaleY * 24.0f + y;
    pos[3].x = x;
    device->vf35((Sprite*)material);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)device)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    device->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
}

// 2026-12-14 (iteration 187, reloccheck): the title x is its own 54.0 constant (A_TITLEX, 0x4e19dc), not A_LEFT.
// FUNCTION: RALLYTROPHY 0x450be0
// original: FUN_00450be0 (vtable slot 3, Draw)
// The caret's skip is `goto next` (label at body end), not `continue`: keeps i in ebp; caret uses the `ly` local.
// Title position goes through named constants (A_LEFT, A_TITLEY): the original loads the constant before the scale.
// History: analysis/history/unk_44ea60.md
// 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1) (previous line `void SlotMenu::Slot3(int skipPresent)`: commit bf7c959).
void SlotMenu::Draw(int skipPresent)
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
        text->Print(g_renderDevice, A_TITLEX * g_screenScaleX, A_TITLEY * g_screenScaleY, GetText(0x16f), 0, 1.0f, 1.0f);
        text->SetScale(g_screenScaleX, g_screenScaleY);
        game->DrawLineBox(480.0f, 240.0f);
        game->DrawLineLoadSave(480.0f, 590.0f);
        for (int i = 0; i < 10; i++) {
            int sel = m_selected;
            int selected = (i == sel);
            Color col;
            col.value = selected ? g_menuSelectedColor : g_menuItemColor;
            float ly = labels[i].y;
            float lx = labels[i].x;
            text->color.value = col.value;
            text->Print(g_renderDevice, lx, ly, labels[i].text.c_str(), 0, 1.0f, 1.0f);
            if (i == sel && editing) {
                int elapsed = timeGetTime() - clock;
                if (elapsed >= 80 && !caretOn) {
                    clock = timeGetTime();
                    caretOn = 1;
                } else if (elapsed >= 120) {
                    if (!caretOn) {
                        goto next;
                    }
                    clock = timeGetTime();
                    caretOn = 0;
                }
                if (caretOn) {
                    lx = text->GetWidth(labels[i].text.c_str(), 0) + lx;
                    col.value = 0xffffff;
                    DrawCaret(g_renderDevice, lx, ly, col);
                }
            }
        next:;
        }
        if (m_selected > 1) {
            DrawField(m_selected - 2);
        }
        // 2026-12-15 (iteration 241): was `((MenuGame*)DAT_0056b0c8)->DrawMenuFrame(1, 1, 1, 1, 1, -1.0f);` (DAT_0056b0c8 is the Game; the view cast is gone).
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

// FUNCTION: RALLYTROPHY 0x450eb0
// SYMBOL: _$E23
typedef void Generated_450eb0();

// FUNCTION: RALLYTROPHY 0x450ed0
// SYMBOL: _$E22
typedef void Generated_450ed0();
