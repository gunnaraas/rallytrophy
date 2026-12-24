// MenuScreen2A8 (0x4295c0-0x42c2af): the graphics/detail options screen at MenuManager+0x2a8. Map:
// analysis/range-4266c0.md module 3; class in include/unk_4295c0.h.
// Work groups: H3a (UIRect setters, lifecycle, Setup, detail apply, Run, module-end stubs; prefix H3a_).
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "hud_prims.h"
#include "unk_4295c0.h"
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
#include "unk_4303e0.h"

// ---- Group H3a ----
// UIRect's corner setters (called by GameScreen11A4's layout code 0x4286d0). The points are passed as POD pairs: the
// original has no EH frame for a by-value HudPoint (empty dtor).
struct H3a_Point {
    float x, y;
};
class H3a_Rect {
public:
    void SetTopLeft(H3a_Point p);       // 0x4295c0
    void SetBottomRight(H3a_Point p);   // 0x4295d0
    float left, top, right, bottom;
    int enabled;
};


// ---- from group draft H3b ----

// ---- from group draft H3c ----
// 2026-12-15 (iteration 203): H3c_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): H3c_Rect is HudRectNew in include/hud_prims.h.
// A std::string (same layout) whose _Grow (0x402980) and _Eos (0x402960) stay out of line, as in the original.
// 2026-12-15 (iteration 203): H3c_String is PinnedString in include/hud_prims.h.

#pragma comment(linker, "/alternatename:??0H3c_Point@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0H3c_Rect@@QAE@UH3c_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
// VC6 vector layout with each call/inline boundary pinned to the target loader.
struct H3c_RectVector {
    std::allocator<UIRect*> alloc;
    UIRect** first;
    UIRect** last;
    UIRect** end;
    void Insert(UIRect** pos, unsigned int n, UIRect* const& value); // 0x4bc680
    void InsertOne(UIRect** pos, UIRect* const& value) { Insert(pos, 1, value); }
    void PushBack(UIRect* const& value) { InsertOne(last, value); }
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    unsigned int SizeCall() const; // 0x414460
    UIRect** Ucopy(UIRect* const* f, UIRect* const* l, UIRect** d); // 0x424320
    void Ufill(UIRect** d, unsigned int n, UIRect* const& value); // 0x424350
    void Destroy(UIRect** f, UIRect** l); // 0x403130
    static void Construct(UIRect** p, UIRect* const& value); // 0x403140
    UIRect** CopyInline(UIRect* const* from, UIRect* const* finish, UIRect** out)
    {
        for (; from != finish; ++out, ++from)
            Construct(out, *from);
        return out;
    }
    void FillInline(UIRect** out, unsigned int count, UIRect* const& value)
    {
        for (; 0 < count; --count, ++out)
            Construct(out, value);
    }
    void PushBackExpanded(UIRect* const& value)
    {
        UIRect** pos = last;
        if ((unsigned int)(end - last) < 1) {
            unsigned int count = Size() + (1 < Size() ? Size() : 1);
            UIRect** storage = alloc.allocate(count, (void*)0);
            UIRect** out = CopyInline(first, pos, storage);
            FillInline(out, 1, value);
            Ucopy(pos, last, out + 1);
            Destroy(first, last);
            alloc.deallocate(first, end - first);
            end = storage + count;
            last = storage + SizeCall() + 1;
            first = storage;
        } else if ((unsigned int)(last - pos) < 1) {
            Ucopy(pos, last, pos + 1);
            Ufill(last, 1 - (last - pos), value);
            for (UIRect** from = pos; from != last; ++from)
                *from = value;
            last += 1;
        } else {
            Ucopy(last - 1, last, last);
            UIRect** to = last;
            UIRect** from = last - 1;
            while (pos != from)
                *--to = *--from;
            for (from = pos; from != pos + 1; ++from)
                *from = value;
            last += 1;
        }
    }
    UIRect** CopyDeep(UIRect* const* from, UIRect* const* finish, UIRect** out)
    {
        for (; from != finish; ++out, ++from)
            alloc.construct(out, *from);
        return out;
    }
    void FillDeep(UIRect** out, unsigned int count, UIRect* const& value)
    {
        for (; 0 < count; --count, ++out)
            alloc.construct(out, value);
    }
    void DestroyInline(UIRect** from, UIRect** finish)
    {
        for (; from != finish; ++from)
            alloc.destroy(from);
    }
    // Keep the range operation separate, as std::fill is in the original header.
    static void AssignRange(UIRect** from, UIRect** finish, UIRect* const& value)
    {
        for (; from != finish; ++from)
            *from = value;
    }
    void PushBackFinal(UIRect* const& value)
    {
        UIRect** pos = last;
        if ((unsigned int)(end - last) < 1) {
            unsigned int count = Size() + (1 < Size() ? Size() : 1);
            UIRect** storage = alloc.allocate(count, (void*)0);
            UIRect** out = CopyDeep(first, pos, storage);
            FillDeep(out, 1, value);
            CopyInline(pos, last, out + 1);
            DestroyInline(first, last);
            alloc.deallocate(first, end - first);
            end = storage + count;
            last = storage + Size() + 1;
            first = storage;
        } else if ((unsigned int)(last - pos) < 1) {
            CopyDeep(pos, last, pos + 1);
            FillInline(last, 1 - (last - pos), value);
            AssignRange(pos, last, value);
            last += 1;
        } else {
            CopyInline(last - 1, last, last);
            UIRect** to = last;
            UIRect** from = last - 1;
            while (pos != from)
                *--to = *--from;
            AssignRange(pos, pos + 1, value);
            last += 1;
        }
    }
};
#pragma comment(linker, "/alternatename:?Insert@H3c_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?SizeCall@H3c_RectVector@@QBEIXZ=?size@?$vector@PAXV?$allocator@PAX@std@@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?Ucopy@H3c_RectVector@@QAEPAPAVUIRect@@PBQAV2@0PAPAV2@@Z=?_Ucopy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEPAPAXPBQAX0PAPAX@Z")
#pragma comment(linker, "/alternatename:?Ufill@H3c_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?_Ufill@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?Destroy@H3c_RectVector@@QAEXPAPAVUIRect@@0@Z=?_Destroy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAX0@Z")
#pragma comment(linker, "/alternatename:?Construct@H3c_RectVector@@SAXPAPAVUIRect@@ABQAV2@@Z=?_Construct@std@@YAXPAPAXABQAX@Z")
typedef char H3c_RectVectorLayoutCheck[sizeof(H3c_RectVector) == sizeof(std::vector<UIRect*>) ? 1 : -1];

extern ConfigKey g_graphicsMenuKeys[];  // 0x4f6e18

// Inline-budget ballast (as B3_Nop in unk_43f9e0.cpp): VC6 spends its inline budget from the last call site
// backwards, so these shift which push_back sites expand and how deeply.
static inline int H3c_Nop(int a) { return a + 1; }
#define H3c_ADD(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), \
                                     *(const HudPoint*)&config.GetVector2(lr)); \
        m_items.push_back(rect); \
    } while (0)

#define H3c_ADD_PENULTIMATE(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((H3c_RectVector*)&m_items)->PushBackExpanded(rect); \
    } while (0)

#define H3c_ADD_FINAL(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((H3c_RectVector*)&m_items)->PushBackFinal(rect); \
    } while (0)

// FUNCTION: RALLYTROPHY 0x4295c0
void H3a_Rect::SetTopLeft(H3a_Point p)
{
    left = p.x;
    top = p.y;
}

// FUNCTION: RALLYTROPHY 0x4295d0
void H3a_Rect::SetBottomRight(H3a_Point p)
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
typedef void Generated_429740();

// FUNCTION: RALLYTROPHY 0x429760
MenuScreen2A8::~MenuScreen2A8()
{
    Release();
}

// Layout constants the original reads from .rdata as separate objects (literal * scale: fld const; fmul var).
static float H3a_firstY = 262.0f;      // 0x4e1594
static float H3a_step = 42.0f;         // 0x4e1598
static float H3a_textX = 54.0f;        // 0x4e159c
static float H3a_backY = 610.0f;       // 0x4e15b0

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

extern int g_renderToTexture;               // nonzero: the device can render into textures [0x5012e4]
extern int DAT_005012f0;
extern int g_alphaBlendingOff;               // render state 0xb (set when detail [6] is off) [0x5012f4]
// Screen-layout constants the original reads from .rdata (not literals), scaled by the screen size.
extern float DAT_004e15a8;   // 54.0f
extern float DAT_004e15ac;   // 142.0f
extern float DAT_004e15a0;   // 520.0f
extern float g_drawDistance;             // draw distance [0x5012f8]

// original: FUN_0042a210
// FUNCTION: RALLYTROPHY 0x42a210
// Applies the detail options of the graphics menu to the renderer and to the global drawing settings.
// 2026-12-23 (iteration 332): EXACT with if / else. Traced (hooks 10728587, 107285f0, 10728ee5, 1072906a, 1072930f): any `>> 2 & 1` or `?:` form is one shift tree
// before the unused-bits pass 0x1072865c, which drops a mask whose upper 24 bits nobody reads. With if / else that pass sees only a branch: it loads
// the dword and narrows the test to its low byte; the branch becomes ((byte) >> 2) & 1 one pass later, and the byte's widening is the `and ecx,0xff`.
// History: analysis/history/unk_4295c0.md
void MenuScreen2A8::ApplyDetailSettings(int arg)
{
    // 2026-12-23 (iteration 322): the dword is loaded and masked as in the original (was `((BYTE)*DAT_0056b0ac->GetCaps() >> 2) & 1`, a byte load).
    // 2026-12-23 (iteration 332): if / else. Previous line (commit b86f1ed4): `DAT_005012e4 = ((*DAT_0056b0ac->GetCaps() & 0xff) >> 2) & 1;`.
    if (*g_renderDevice->GetCaps() & 4) { // bit 2: render-to-texture support
        g_renderToTexture = 1;
    } else {
        g_renderToTexture = 0;
    }
    g_alphaBlendingOff = g_detailSettings[6] == 0;
    g_renderDevice->SetRenderState(0xb, g_alphaBlendingOff);
    DAT_005012f0 = 0;
    float distance = g_detailSettings[0] * 0.01f;
    g_drawDistance = distance * 400.0f + 100.0f;
    if (!g_standardReflections && g_detailSettings[5] >= 1) {
        g_detailSettings[5] = 0;
    }
    if (!g_cubeReflections && g_detailSettings[5] >= 2) {
        g_detailSettings[5] = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x42a2c0
int MenuScreen2A8::Run(MenuGame* game, NetRace* net_)
{
    net = net_;
    Setup(game);
    if (g_cubeReflections) {
        unk4a4 = 2;
    } else if (g_standardReflections) {
        unk4a4 = 1;
    } else {
        unk4a4 = 0;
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
static float MS2A8_COLW = 400.0f; // value column width (non-const so the original fld K; fmul sx order is kept)

struct LoopSclQ { float x, y; LoopSclQ() {} ~LoopSclQ() {} };
// FUNCTION: RALLYTROPHY 0x42a330
// Title colour through inline SetColorObj(Color(...)); the (1, 1) scale object is assigned in both arms of the
// selected test. Frame of the 9-row options screen (rows 0-7 sliders/selectors, row 8 Back; 16 arrow rects at
// m_items[9..24]). Draw cases 7 and 6 are separate in source (VC6 tail-merges them); 400.0 is a plain static float.
// History: analysis/history/unk_4295c0.md
int MenuScreen2A8::Frame()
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
            HudPoint mouse = *(HudPoint*)&g_mouseX;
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
                AdjustVolume(&g_detailSettings[0], dir * 10);
                break;
            case 1:
                AdjustValue(&g_detailSettings[1], dir, 0, 3);
                break;
            case 7:
                AdjustValue(&g_detailSettings[2], dir, 0, 4);
                break;
            case 6:
                AdjustValue(&g_detailSettings[3], dir, 0, 4);
                break;
            case 5:
                AdjustValue(&g_detailSettings[4], dir, 0, 2);
                break;
            case 2:
                Toggle(&g_detailSettings[6], dir);
                break;
            case 3:
                Toggle(&g_detailSettings[7], dir);
                break;
            case 4:
                AdjustValue(&g_detailSettings[5], dir, 0, unk4a4);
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
            text->Print(g_renderDevice, DAT_004e15a8 * g_screenScaleX, DAT_004e15ac * g_screenScaleY, GetText(0x3c), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
            game->DrawLineBox(517.0f, 243.0f);
            HudPoint scale = *game->GetScale();
            for (int i = 0; i < 9; i++) {
                int selected = (i == m_selected);
                // 2026-12-15 (iteration 219, EH findings C): col before sc (the original's unwind map has the 4-byte object in the lower slot, state 16, then the 8-byte one); same bytes.
                LoopCol0 col;
                LoopSclQ sc;
                if (selected) { col.v = g_menuSelectedColor; sc.x = 1.0f; sc.y = 1.0f; }
                else { col.v = g_menuItemColor; sc.x = 1.0f; sc.y = 1.0f; }
                text->color.value = col.v;
                text->Print(g_renderDevice, items[i].x, items[i].y, items[i].text.c_str(), 0, sc.x, sc.y);
                HudPoint pos;
                pos.x = DAT_004e15a0 * g_screenScaleX;
                pos.y = items[i].y;
                switch (i) {
                case 0:
                    DrawSlider(pos.x, pos.y, g_detailSettings[0], m_selected == 0);
                    break;
                case 1:
                    DrawToggle(text, values1f4, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 1, g_detailSettings[1], 0, 3);
                    break;
                case 7:
                    DrawToggle(text, values284, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 7, g_detailSettings[2], 0, 4);
                    break;
                case 6:
                    DrawToggle(text, values284, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 6, g_detailSettings[3], 0, 4);
                    break;
                case 5:
                    DrawToggle(text, values3c8, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 5, g_detailSettings[4], 0, 2);
                    break;
                case 2:
                    DrawToggle(text, values380, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 2, g_detailSettings[6], 0, 1);
                    break;
                case 3:
                    DrawToggle(text, onOff, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 3, g_detailSettings[7], 0, 1);
                    break;
                case 4:
                    DrawToggle(text, values434, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 4, g_detailSettings[5], 0, unk4a4);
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
void MenuScreen2A8::LoadLayout()
{
    Config config;
    UIRect* rect;
    config.Define(g_graphicsMenuKeys, 0x32);
    PinnedString path("data/menu/graphicsmenu.ini");
    config.Load(path.c_str(), true, false, 0);
    H3c_ADD("ViewDistanceText_UpperLeft", "ViewDistanceText_LowerRight");
    H3c_ADD("TrackDetailText_UpperLeft", "TrackDetailText_LowerRight");
    H3c_ADD("AlphaBlendingText_UpperLeft", "AlphaBlendingText_LowerRight");
    H3c_ADD("FogText_UpperLeft", "FogText_LowerRight");
    H3c_ADD("ReflectionsText_UpperLeft", "ReflectionsText_LowerRight");
    H3c_ADD("EffectDetailText_UpperLeft", "EffectDetailText_LowerRight");
    H3c_ADD("ShadowDetailText_UpperLeft", "ShadowDetailText_LowerRight");
    H3c_ADD("OpponentDetailText_UpperLeft", "OpponentDetailText_LowerRight");
    H3c_ADD("BackText_UpperLeft", "BackText_LowerRight");
    H3c_ADD("ViewDistanceArrow1_UpperLeft", "ViewDistanceArrow1_LowerRight");
    H3c_ADD("ViewDistanceArrow2_UpperLeft", "ViewDistanceArrow2_LowerRight");
    H3c_ADD("TrackDetailArrow1_UpperLeft", "TrackDetailArrow1_LowerRight");
    H3c_ADD("TrackDetailArrow2_UpperLeft", "TrackDetailArrow2_LowerRight");
    H3c_ADD("AlphaBlendingArrow1_UpperLeft", "AlphaBlendingArrow1_LowerRight");
    H3c_ADD("AlphaBlendingArrow2_UpperLeft", "AlphaBlendingArrow2_LowerRight");
    H3c_ADD("FogArrow1_UpperLeft", "FogArrow1_LowerRight");
    H3c_ADD("FogArrow2_UpperLeft", "FogArrow2_LowerRight");
    H3c_ADD("ReflectionsArrow1_UpperLeft", "ReflectionsArrow1_LowerRight");
    H3c_ADD("ReflectionsArrow2_UpperLeft", "ReflectionsArrow2_LowerRight");
    H3c_ADD("EffectDetailArrow1_UpperLeft", "EffectDetailArrow1_LowerRight");
    H3c_ADD("EffectDetailArrow2_UpperLeft", "EffectDetailArrow2_LowerRight");
    H3c_ADD("ShadowDetailArrow1_UpperLeft", "ShadowDetailArrow1_LowerRight");
    H3c_Nop(1);
    H3c_ADD("ShadowDetailArrow2_UpperLeft", "ShadowDetailArrow2_LowerRight");
    H3c_Nop(1);
    H3c_ADD_PENULTIMATE("OpponentDetailArrow1_UpperLeft", "OpponentDetailArrow1_LowerRight");
    H3c_ADD_FINAL("OpponentDetailArrow2_UpperLeft", "OpponentDetailArrow2_LowerRight");
}

// FUNCTION: RALLYTROPHY 0x42c280
// SYMBOL: _$E23
typedef void Generated_42c280();

// FUNCTION: RALLYTROPHY 0x42c2a0
// SYMBOL: _$E22
typedef void Generated_42c2a0();
