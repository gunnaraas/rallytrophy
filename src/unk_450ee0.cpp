// SoundMenu (0x450ee0-0x45237f): the options screen. Map: analysis/range-450ee0.md section 1; classes in
// include/unk_450ee0.h.
// Work groups: A (SoundMenu lifecycle: 0x450ee0-0x451430) and B (Frame, 0x451460), prefix SMA_/SMB_.
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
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
#pragma comment(linker, "/alternatename:?Tidy@C_String@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Grow@C_String@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@C_String@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#if 0
#pragma comment(linker, "/alternatename:??0C_Point@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0C_Rect@@QAE@UC_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
#endif
// VC6 vector layout with each call/inline boundary pinned to the target loader.
struct C_RectVector {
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
            CopyInline(pos, last, out + 1);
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
};
#pragma comment(linker, "/alternatename:?Insert@C_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?SizeCall@C_RectVector@@QBEIXZ=?size@?$vector@PAXV?$allocator@PAX@std@@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?Ucopy@C_RectVector@@QAEPAPAVUIRect@@PBQAV2@0PAPAV2@@Z=?_Ucopy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEPAPAXPBQAX0PAPAX@Z")
#pragma comment(linker, "/alternatename:?Ufill@C_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?_Ufill@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?Destroy@C_RectVector@@QAEXPAPAVUIRect@@0@Z=?_Destroy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAX0@Z")
#pragma comment(linker, "/alternatename:?Construct@C_RectVector@@SAXPAPAVUIRect@@ABQAV2@@Z=?_Construct@std@@YAXPAPAXABQAX@Z")
typedef char C_RectVectorLayoutCheck[sizeof(C_RectVector) == sizeof(std::vector<UIRect*>) ? 1 : -1];
#define C_ADD(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((C_RectVector*)&m_items)->PushBack(rect); \
    } while (0)
#define C_ADD_LAST(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((C_RectVector*)&m_items)->PushBackExpanded(rect); \
    } while (0)
extern ConfigKey g_soundMenuKeys[];   // soundmenu.ini key table (34 keys) [0x4fa330]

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

extern float DAT_004e1a74; // 400.0f, a plain float in the original (loaded first in `DAT * sx`)
extern float DAT_004e1a68, DAT_004e1a6c, DAT_004e1a70; // 520.0f, 42.0f, 142.0f: plain floats too
// FUNCTION: RALLYTROPHY 0x451460
// Title colour goes through the inline SetColorObj(Color(...)) setter; the (1, 1) scale object is set in both arms.
// 400.0f is the plain float DAT_004e1a74; `selected` is declared before the colour and scale objects.
// History: analysis/history/unk_450ee0.md
int SoundMenu::Frame()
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
            HudPoint mouse = *(HudPoint*)&g_mouseX;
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
                AdjustVolume(&g_soundVolumes[0], dir * 10);
                break;
            case 1:
                AdjustVolume(&g_soundVolumes[1], dir * 10);
                break;
            case 2:
                AdjustVolume(&g_soundVolumes[2], dir * 10);
                break;
            case 3:
                AdjustVolume(&g_soundVolumes[3], dir * 10);
                break;
            case 4:
                AdjustVolume(&g_soundVolumes[4], dir * 10);
                break;
            case 5:
                Toggle(&g_speechEnabled, dir);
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
            text->Print(g_renderDevice, DAT_004e1a6c * g_screenScaleX, DAT_004e1a70 * g_screenScaleY, GetText(0x3d), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
            game->DrawLineBox(517.0f, 243.0f);
            HudPoint scale = *game->GetScale();
            for (int i = 0; i < 7; i++) {
                int selected = (i == m_selected);
                Color col;
                HudPoint one;
                if (selected) { col.value = g_menuSelectedColor; one.x = 1.0f; one.y = 1.0f; }
                else { col.value = g_menuItemColor; one.x = 1.0f; one.y = 1.0f; }
                text->color.value = col.value;
                text->Print(g_renderDevice, items[i].x, items[i].y, items[i].text.c_str(), 0, one.x, one.y);
                HudPoint pos;
                pos.x = DAT_004e1a68 * g_screenScaleX;
                pos.y = items[i].y;
                switch (i) {
                case 0:
                    DrawSlider(pos.x, pos.y, g_soundVolumes[0], selected);
                    break;
                case 1:
                    DrawSlider(pos.x, pos.y, g_soundVolumes[1], selected);
                    break;
                case 2:
                    DrawSlider(pos.x, pos.y, g_soundVolumes[2], selected);
                    break;
                case 3:
                    DrawSlider(pos.x, pos.y, g_soundVolumes[3], selected);
                    break;
                case 4:
                    DrawSlider(pos.x, pos.y, g_soundVolumes[4], selected);
                    break;
                case 5:
                    DrawToggle(text, labels, pos.x, pos.y, DAT_004e1a74 * sx, selected, g_speechEnabled, 0, 1);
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
void SoundMenu::LoadLayout()
{
    Config config;
    UIRect* rect;
    config.Define(g_soundMenuKeys, 0x22);
    C_String path("data/extras/soundmenu.ini");
    config.Load(path.c_str(), true, false, 0);
    C_ADD("EngineText_UpperLeft", "EngineText_LowerRight");
    C_ADD("SoundEffectsText_UpperLeft", "SoundEffectsText_LowerRight");
    C_ADD("SpeechText_UpperLeft", "SpeechText_LowerRight");
    C_ADD("MusicText_UpperLeft", "MusicText_LowerRight");
    C_ADD("MenuMusicText_UpperLeft", "MenuMusicText_LowerRight");
    C_ADD("CommentsText_UpperLeft", "CommentsText_LowerRight");
    C_ADD("BackText_UpperLeft", "BackText_LowerRight");
    C_ADD("EngineArrow1_UpperLeft", "EngineArrow1_LowerRight");
    C_ADD_LAST("EngineArrow2_UpperLeft", "EngineArrow2_LowerRight");
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x452350
// SYMBOL: _$E23
typedef void Generated_452350();

// FUNCTION: RALLYTROPHY 0x452370
// SYMBOL: _$E22
typedef void Generated_452370();
