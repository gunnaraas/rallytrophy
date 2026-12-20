// MenuScreen8DC (0x4243b0-0x424a?? excluding the big draw routine 0x424960) and small accessors.
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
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

extern float DAT_0057ba00;
// The input object DAT_0056b0b4 (class T_56b0b4 in unk_495640.h, which conflicts with rallytrophy.h).
// 2026-12-18 (iteration 269): T_56b0b4 is now named ControllerInput (the DirectInput 8 game-controller manager).
class InputConfig {
public:
    void ConfigureDevices();           // 0x497d80
};
extern InputConfig* DAT_0056b0b4_;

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

// FUNCTION: RALLYTROPHY 0x4243b0
void WrappedGlyphFont::SetColor(ColorArg c)
{
    color.value = c.value;
}

// FUNCTION: RALLYTROPHY 0x4243c0
// 2026-12-19 (iteration 275): MouseInput::GetPosition (its callers load ecx = DAT_0056b0c0: a thiscall member, declared in
// rallytrophy.h); the cursor 0x57ba00 is MouseInput's static cursor (declared in src/input_mouse.cpp's TU only, see there; its
// first float is DAT_0057ba00). Old text below the function.
Vec2* MouseInput::GetPosition()
{
    return (Vec2*)&DAT_0057ba00;
}
#if 0
HudPoint* __stdcall GetMousePosition()
{
    return (HudPoint*)&DAT_0057ba00;
}
#endif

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

// FUNCTION: RALLYTROPHY 0x424920
int MenuScreen8DC::Reset(MenuGame* game, NetRace* net)
{
    this->net = net;
    Setup(game);
    while (true) {
        int r = Frame();
        if (r == -1) break;
        if (r == 0) DAT_0056b0b4_->ConfigureDevices();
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
class C_String {
public:
    C_String(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    ~C_String() { Free(true); }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free(bool built)              // std::string::_Tidy, expanded inline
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
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};
// std::vector<UIRect*> (same layout) whose insert(pos, 1, x) stays an out-of-line call for the first four rectangles:
// VC6 spends its inline budget per push_back site, so pinning them leaves the original's expansion of the last two.
// The `items` reference is taken after the first new (C_ADDF). See study/FINDINGS.md.
class C_Vec {
public:
    void insert(UIRect** pos, unsigned n, UIRect* const& x);
    UIRect** end() { return last; }
    std::allocator<UIRect*> alloc;
    UIRect** first;
    UIRect** last;
    UIRect** unk;
};
#define C_NEW(rect, ul, lr) rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr))
#define C_ADDI(rect, ul, lr) \
    do { \
        C_NEW(rect, ul, lr); \
        ((C_Vec&)items).insert(((C_Vec&)items).end(), 1, rect); \
    } while (0)
#define C_ADDP(rect, ul, lr) \
    do { \
        C_NEW(rect, ul, lr); \
        items.push_back(rect); \
    } while (0)
#define C_ADDF(rect, ul, lr) \
    C_NEW(rect, ul, lr); \
    std::vector<UIRect*>& items = m_items; \
    ((C_Vec&)items).insert(((C_Vec&)items).end(), 1, rect)
static inline int Bal(int a) { return a + 1; }

struct C_Warp {
    C_Warp(float px, float py) { x = px; y = py; }
    ~C_Warp() {}
    float x, y;
};
struct C_Pt {
    C_Pt(const C_Pt& o) { x = o.x; y = o.y; }
    ~C_Pt() {}
    float x, y;
};
class C_Item {
public:
    C_Pt GetTopLeft();      // 0x4243d0
    C_Pt GetBottomRight();  // 0x4243f0
};
#define CI(i) ((C_Item*)m_items[i])
extern ConfigKey DAT_004f64c8[];   // controlmenu.ini key table (28 keys)
class MouseInput;

extern float DAT_004e150c, DAT_004e1500, DAT_004e1504, DAT_004e1508;   // 1500/1504/1508: 520.0f, 54.0f, 142.0f (screen layout)
struct LoopE { ~LoopE() {} };
struct LoopCol { int v; LoopCol(int c) { v = c; } ~LoopCol() {} };
struct LoopScl { float x, y; LoopScl(float a, float b) { x = a; y = b; } ~LoopScl() {} };
struct LoopSclV { float x, y; LoopSclV(float a, float b) { *(volatile float*)&x = a; *(volatile float*)&y = b; } ~LoopSclV() {} };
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
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    int clicked = 0;
    float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    DAT_0056b0bc->ClearKeys();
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
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            for (int i = 0; i < 6; i++) {
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                if (m_selected != i && m_items[i]->Contains(*DAT_0056b0c0->GetPosition())) {
                    m_selected = i;
                    m_game->Play(0);
                }
            }
        }
        if (DAT_0057ba28[VK_ESCAPE]) {
            done = 1;
        }
        if (!DAT_0056b0ac->m_active) {
            wait = (int)DAT_0056b0ac;
            continue;
        }
        wait = 0;
        if (DAT_0057ba28[VK_RETURN]) {
            if (m_selected == 5) {
                done = 1;
            } else {
                m_game->Play(1);
                clicked = 1;
            }
            continue;
        }
        int dir = 0;
        if (DAT_0057ba28[VK_DOWN]) {
            dir = 1;
        }
        if (DAT_0057ba28[VK_UP]) {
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
            int cx = (int)(CI(m_selected)->GetTopLeft().x +
                           (CI(m_selected)->GetBottomRight().x - CI(m_selected)->GetTopLeft().x) * 0.5f);
            int cy = (int)(CI(m_selected)->GetTopLeft().y +
                           (CI(m_selected)->GetBottomRight().y - CI(m_selected)->GetTopLeft().y) * 0.5f);
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DAT_0056b0c0->SetPosition((Vec2*)&C_Warp(cx * sx, cy * sy));
        }
        for (int i = 0; i < 6; i++) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_selected != i && m_items[i]->Contains(*DAT_0056b0c0->GetPosition())) {
                m_selected = i;
                m_game->Play(0);
            }
        }
        dir = 0;
        if (DAT_0057ba28[VK_LEFT]) {
            dir = -1;
        }
        if (DAT_0057ba28[VK_RIGHT]) {
            dir++;
        }
        if (DAT_0057ba20) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[8]->Contains(*DAT_0056b0c0->GetPosition())) dir--;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[6]->Contains(*DAT_0056b0c0->GetPosition())) dir--;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[10]->Contains(*DAT_0056b0c0->GetPosition())) dir--;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[12]->Contains(*DAT_0056b0c0->GetPosition())) dir--;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[9]->Contains(*DAT_0056b0c0->GetPosition())) dir++;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[7]->Contains(*DAT_0056b0c0->GetPosition())) dir++;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[11]->Contains(*DAT_0056b0c0->GetPosition())) dir++;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[13]->Contains(*DAT_0056b0c0->GetPosition())) dir++;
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
                Toggle(&DAT_00501408, dir);
                break;
            case 2:
                AdjustVolume(&DAT_0050140c, dir * 5);
                break;
            case 3:
                AdjustVolume(&DAT_00501410, dir * 5);
                break;
            case 4:
                AdjustVolume(&DAT_00501414, dir * 5);
                break;
            }
        }
        MenuGame* game = m_game;
        game->UpdateVideo();
        if (DAT_0056b0ac->BeginScene()) {
            DAT_0056b0ac->vf38(0);
            game->DrawVideo(0);
            text->SetColorObj(Color(DAT_00508bfc));
            text->scaleX = DAT_0056aea8 * 2.0f;
            text->scaleY = DAT_0056aeac * 2.0f;
            text->Print(DAT_0056b0ac, DAT_004e1504 * DAT_0056aea8, DAT_004e1508 * DAT_0056aeac, GetText(0x3e), 0, 1.0f, 1.0f);
            text->SetScale(DAT_0056aea8, DAT_0056aeac);
            game->DrawLineBox(517.0f, 243.0f);
            HudPoint scale = *game->GetScale();
            for (int i = 0; i < 6; i++) {
                int selected = (i == m_selected);
                // 2026-12-15 (iteration 219, EH findings C): col before sc (the original's unwind map has the 4-byte object in the lower slot, state 16, then the 8-byte one); same bytes.
                LoopCol0 col;
                LoopSclQ sc;
                if (selected) { col.v = DAT_00508c0c; sc.x = 1.0f; sc.y = 1.0f; }
                else { col.v = DAT_00508c04; sc.x = 1.0f; sc.y = 1.0f; }
                text->color.value = col.v;
                text->Print(DAT_0056b0ac, six[i].x, six[i].y, six[i].text.c_str(), 0, sc.x, sc.y);
                float x = DAT_004e1500 * DAT_0056aea8;
                float y = six[i].y;
                switch (i) {
                case 1:
                    DrawSelector(text, &two[DAT_00501408].text, x, y, DAT_004e150c * sx, selected, DAT_00501408, 0, 1);
                    break;
                case 2:
                    DrawSlider(x, y, DAT_0050140c, selected);
                    break;
                case 3:
                    DrawSlider(x, y, DAT_00501410, selected);
                    break;
                case 4:
                    DrawSlider(x, y, DAT_00501414, selected);
                    break;
                }
            }
            DAT_0056b0c8->DrawMenuFrame(1, 5, 0, 1, 1, -1.0f);
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DrawCursor(*DAT_0056b0c0->GetPosition());
            DAT_0056b0ac->EndScene();
            DAT_0056b0ac->Present();
        }
        DAT_0056b0bc->ClearKeys();
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
    }
    int r = m_selected;
    if (done || DAT_0057b9f4) {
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
void MenuScreen8DC::LoadLayout()
{
    Config config;
    UIRect* rb;
    UIRect* rc;
    UIRect* rd;
    config.Define(DAT_004f64c8, 0x1c);
    C_String path("data/menu/controlmenu.ini");
    config.Load(path.c_str(), true, false, 0);
    C_ADDF(rb, "ConfigureControllersText_UpperLeft", "ConfigureControllersText_LowerRight");
    C_ADDI(rb, "ForceFeedbackStateText_UpperLeft", "ForceFeedbackStateText_LowerRight");
    C_ADDI(rb, "ForceFeedbackLevelText_UpperLeft", "ForceFeedbackLevelText_LowerRight");
    C_ADDI(rb, "SaturationLevelText_UpperLeft", "SaturationLevelText_LowerRight");
    C_ADDP(rb, "DeadzoneLevelText_UpperLeft", "DeadzoneLevelText_LowerRight");
    C_ADDP(rb, "BackText_UpperLeft", "BackText_LowerRight");
    C_ADDP(rc, "ForceFeedbackStateArrow1_UpperLeft", "ForceFeedbackStateArrow1_LowerRight");
    C_ADDP(rd, "ForceFeedbackStateArrow2_UpperLeft", "ForceFeedbackStateArrow2_LowerRight");
    C_ADDP(rb, "ForceFeedbackLevelArrow1_UpperLeft", "ForceFeedbackLevelArrow1_LowerRight");
    C_ADDP(rb, "ForceFeedbackLevelArrow2_UpperLeft", "ForceFeedbackLevelArrow2_LowerRight");
    C_ADDP(rb, "SaturationLevelArrow1_UpperLeft", "SaturationLevelArrow1_LowerRight");
    C_ADDP(rb, "SaturationLevelArrow2_UpperLeft", "SaturationLevelArrow2_LowerRight");
    C_ADDP(rb, "DeadzoneLevelArrow1_UpperLeft", "DeadzoneLevelArrow1_LowerRight");
    Bal(1);
    C_ADDP(rb, "DeadzoneLevelArrow2_UpperLeft", "DeadzoneLevelArrow2_LowerRight");
}
