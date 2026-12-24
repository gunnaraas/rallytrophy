// RaceOptionsMenu (0x43f9e0-0x44136f): the race options screen. Map: analysis/range-43d770.md section 2; class in
// include/unk_43f9e0.h. Work group B1 (lifecycle, Setup, Run, module end), prefix B1_.
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "hud_prims.h"
#include "unk_43f9e0.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "unk_445e80.h"
#include "unk_44ea60.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "unk_4303e0.h"


static float B2_COLW = 400.0f;   // value column width (0x4e1834; plain static: the original multiplies const * scale)

// ---- from group draft X7 ----

// ---- from group draft X7 (helpers) ----

// ---- layout loader (0x440890) helpers ----
// A 2D point whose copy constructor is out of line (0x424300) and whose destructor is empty.
// 2026-12-15 (iteration 203): B3_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): B3_Rect is HudRectNew in include/hud_prims.h.
// A std::string (same layout) whose _Grow (0x402980) and _Eos (0x402960) stay out of line, as in the original.
// 2026-12-15 (iteration 203): B3_String is PinnedString in include/hud_prims.h.
#pragma comment(linker, "/alternatename:??0B3_Point@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0B3_Rect@@QAE@UB3_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
// VC6 vector layout with each call/inline boundary pinned to the target loader.
struct B3_RectVector {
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
    void DestroyInline(UIRect** from, UIRect** finish)
    {
        for (; from != finish; ++from)
            alloc.destroy(from);
    }
    void PushBackExpanded(UIRect* const& value)
    {
        UIRect** pos = last;
        if ((unsigned int)(end - last) < 1) {
            unsigned int count = Size() + (1 < Size() ? Size() : 1);
            UIRect** storage = alloc.allocate(count, (void*)0);
            UIRect** out = CopyInline(first, pos, storage);
            FillInline(out, 1, value);
            CopyInline(pos, last, out + 1);
            DestroyInline(first, last);
            alloc.deallocate(first, end - first);
            end = storage + count;
            last = storage + Size() + 1;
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
};
#pragma comment(linker, "/alternatename:?Insert@B3_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?SizeCall@B3_RectVector@@QBEIXZ=?size@?$vector@PAXV?$allocator@PAX@std@@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?Ucopy@B3_RectVector@@QAEPAPAVUIRect@@PBQAV2@0PAPAV2@@Z=?_Ucopy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEPAPAXPBQAX0PAPAX@Z")
#pragma comment(linker, "/alternatename:?Ufill@B3_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?_Ufill@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?Destroy@B3_RectVector@@QAEXPAPAVUIRect@@0@Z=?_Destroy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAX0@Z")
#pragma comment(linker, "/alternatename:?Construct@B3_RectVector@@SAXPAPAVUIRect@@ABQAV2@@Z=?_Construct@std@@YAXPAPAXABQAX@Z")
typedef char B3_RectVectorLayoutCheck[sizeof(B3_RectVector) == sizeof(std::vector<UIRect*>) ? 1 : -1];
#define B3_ADD(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        m_items.push_back(rect); \
    } while (0)

#define B3_ADD_LAST(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((B3_RectVector*)&m_items)->PushBackExpanded(rect); \
    } while (0)

// Retain the existing inline-budget balance for the matching first twelve blocks;
// the final insertion's helper boundaries are controlled explicitly above.
static inline int B3_Nop(int a) { return a + 1; }

// FUNCTION: RALLYTROPHY 0x43f9e0
RaceOptionsMenu::RaceOptionsMenu()
{
    m_selected = 0;
}

// FUNCTION: RALLYTROPHY 0x43faa0
// SYMBOL: ??_GRaceOptionsMenu@@UAEPAXI@Z
typedef void Generated_43faa0();

// FUNCTION: RALLYTROPHY 0x43fac0
RaceOptionsMenu::~RaceOptionsMenu()
{
    Release();
}

// Layout constants the original reads from .rdata as separate objects (literal * scale: fld const; fmul var).
static float B1_firstY = 262.0f;       // 0x4e181c
static float B1_step = 42.0f;          // 0x4e1820
static float B1_textX = 54.0f;         // 0x4e1824
static const float B1_titleX = 54.0f;   // 0x4e182c
static const float B1_titleY = 142.0f;  // 0x4e1830
static const float B1_listX = 520.0f;   // 0x4e1828
static float B1_backY = 610.0f;        // 0x4e1838

static inline void SetRaceOptionPos(MenuLabel& item, float x, float y)
{
    *(volatile int*)&item.unk20 = -1;
    item.SetX(x);
    item.SetY(y);
}

// FUNCTION: RALLYTROPHY 0x43fba0
// Evidence: ev_661facc1a875ec8b1093b9b1f68ce6eea90333c45f5b7b898d8fc7b7becb3766.
// A volatile sentinel store preserves the target order before the x-coordinate load.
void RaceOptionsMenu::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    float xs = g_renderDevice->GetWidth() * 0.0009765625f;
    float ys = g_renderDevice->GetHeight() * 0.0013020834f;
    title = GetText(0x46);
    textScaleX = xs * 32.0f;
    unk40 = -1;
    textScaleY = ys * 16.0f;
    items[0].text = GetText(0x48);
    items[1].text = GetText(0x49);
    items[2].text = GetText(0x4c);
    items[3].text = GetText(0x19a);
    items[4].text = GetText(0x18);
    onOff[0].text = GetText(2);
    onOff[1].text = GetText(1);
    units[0].text = GetText(0x1f);
    units[1].text = GetText(0x20);
    float y = B1_firstY * ys;
    float x = B1_textX * xs;
    float step = B1_step * ys;
    for (int i = 0; i < 5; i++) {
        SetRaceOptionPos(items[i], x, y);
        y += step;
    }
    Begin(game);
    items[4].y = B1_backY * ys;
    LoadLayout();
}

// FUNCTION: RALLYTROPHY 0x43ff80
void RaceOptionsMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}

// FUNCTION: RALLYTROPHY 0x43ffa0
int RaceOptionsMenu::Run(MenuGame* game, NetRace* net_)
{
    net = net_;
    Setup(game);
    int r;
    do {
        r = Frame();
    } while (r != -1);
    return r;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x43ffd0
// Title colour through the inline SetColorObj(Color(...)) setter; the (1, 1) scale object is assigned in both arms of
// the test.
// History: analysis/history/unk_43f9e0.md
int RaceOptionsMenu::Frame()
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
            if (m_selected == 4) {
                done = 1;
            } else {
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
            } else if (m_items[7]->Contains(mouse)) {
                dir--;
            } else if (m_items[9]->Contains(mouse)) {
                dir--;
            } else if (m_items[11]->Contains(mouse)) {
                dir--;
            } else if (m_items[6]->Contains(mouse) || m_items[8]->Contains(mouse) || m_items[10]->Contains(mouse) ||
                       m_items[12]->Contains(mouse)) {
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
                Toggle(&g_playerProfile[0], dir);
                break;
            case 1:
                Toggle(&g_ghostCarEnabled, dir);
                break;
            case 2:
                Toggle(&g_playerProfile[7], dir);
                break;
            case 3:
                Toggle(&g_paceNotesEnabled, dir);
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
            text->Print(g_renderDevice, B1_titleX * g_screenScaleX, B1_titleY * g_screenScaleY, GetText(0x3b), 0, 1.0f, 1.0f);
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
                pos.x = B1_listX * g_screenScaleX;
                pos.y = items[i].y;
                switch (i) {
                case 0:
                    DrawToggle(text, units, pos.x, pos.y, B2_COLW * sx, selected, g_playerProfile[0], 0, 1);
                    break;
                case 1:
                    DrawToggle(text, onOff, pos.x, pos.y, B2_COLW * sx, selected, g_ghostCarEnabled, 0, 1);
                    break;
                case 2:
                    DrawToggle(text, onOff, pos.x, pos.y, B2_COLW * sx, selected, g_playerProfile[7], 0, 1);
                    break;
                case 3:
                    DrawToggle(text, onOff, pos.x, pos.y, B2_COLW * sx, selected, g_paceNotesEnabled, 0, 1);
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

/* FUNCTION: RALLYTROPHY 0x440890 */
// Exact 2722-byte match / 138 relocations. Final insertion uses inline size and pointer destruction.
// Local comparison and operand audit: docs/analysis/race-options-layout.md.
// original: FUN_00440890 (thiscall; RaceOptionsMenu layout loader)
void RaceOptionsMenu::LoadLayout()
{
    Config config;
    UIRect* rect;
    config.Define(g_raceMenuKeys, 0x1a);
    PinnedString path("data/extras/racemenu.ini");
    config.Load(path.c_str(), true, false, 0);
    B3_ADD("UnitsText_UpperLeft", "UnitsText_LowerRight");
    B3_ADD("GhostCarText_UpperLeft", "GhostCarText_LowerRight");
    B3_ADD("WildlifeText_UpperLeft", "WildlifeText_LowerRight");
    B3_ADD("PaceNotesText_UpperLeft", "PaceNotesText_LowerRight");
    B3_ADD("BackText_UpperLeft", "BackText_LowerRight");
    B3_ADD("UnitsArrow1_UpperLeft", "UnitsArrow1_LowerRight");
    B3_ADD("UnitsArrow2_UpperLeft", "UnitsArrow2_LowerRight");
    B3_ADD("GhostCarArrow1_UpperLeft", "GhostCarArrow1_LowerRight");
    B3_ADD("GhostCarArrow2_UpperLeft", "GhostCarArrow2_LowerRight");
    B3_ADD("WildlifeArrow1_UpperLeft", "WildlifeArrow1_LowerRight");
    B3_ADD("WildlifeArrow2_UpperLeft", "WildlifeArrow2_LowerRight");
    B3_ADD("PaceNotesArrow1_UpperLeft", "PaceNotesArrow1_LowerRight");
    B3_Nop(1);
    B3_ADD_LAST("PaceNotesArrow2_UpperLeft", "PaceNotesArrow2_LowerRight");
}

// FUNCTION: RALLYTROPHY 0x441340
// SYMBOL: _$E23
typedef void Generated_441340();

// FUNCTION: RALLYTROPHY 0x441360
// SYMBOL: _$E22
typedef void Generated_441360();
