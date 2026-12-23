#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_43a390.h"
#include <stdlib.h>
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43d770.h"
#include "unk_445e80.h"
#include "unk_44ea60.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "unk_4303e0.h"
#include <math.h>
#include <string.h>
#include <vector>

// ---- Group C1 ----


// ---- from group draft Z6 ----
// 2026-12-15 (iteration 203): Z6_Game is gone: Game::ConfirmExit (include/unk_4303e0.h).
// class Z6_Game : public MenuGame {
// public:
//     int ConfirmExit(MenuScreen* screen);
// };
struct Z6_Mouse {
    float x, y;
};
struct Z6_Entry {
    int value, unk4;
};
class Z6_GameData {
public:
    BYTE unk0[0x5b08];
    int index;                         // 0x5b08
    int unk5b0c;
    Z6_Entry table[32];                // 0x5b10
    int unk5c10;                       // 0x5c10
};
#define Z6_DATA ((Z6_GameData*)DAT_0056b0c8)
// 2026-12-15 (iteration 203): Z6_MenuView is gone: Game::menu (0x2df4).
// struct Z6_MenuView {
//     BYTE unk0[0x2df4];
//     MenuManager menu;                  // 0x2df4
// };
// #define Z6_MENU ((Z6_MenuView*)DAT_0056b0c8)


// ---- from group draft Z7 ----

// ---- from group draft Z8 ----
// 2026-12-19 (iteration 273): C4_Icon was a view of SpriteCell (include/unk_43d770.h; LobbyScreen::Draw reads Game::playerName.cells). Old text:
#if 0
struct C4_Icon {
    Sprite* sprite;                    // 0x00
    float left, top, right, bottom;    // 0x04: texture rectangle
    float width, height;               // 0x14: size in 1024x768 pixels
};
#endif

extern int DAT_004f8d14[];             // text ids by m_rallyInfo[3]
extern int DAT_004f8d24[];             // by m_ghostMode
extern int DAT_004f8d2c[];             // by m_damage
extern int DAT_004f8d34[];             // by m_cars
extern const char* DAT_004f8d44[];     // by m_option4 (filled by the ctor, 0x43a3c0)
// ": " (": ", 0x4f75c8) and " " (" ", 0x4f2e40) are pooled string literals in the original: written as the literals (iteration 188).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class C4_LineCall {
public:
    void Append(const char* text, unsigned int length); // std::string::append(const char*, size_t), target call 0x403ba0
};
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class C4_LineLayout {
public:
    bool Grow(unsigned int length, bool trim); // std::string::_Grow, target call 0x402980
    void Eos(unsigned int length);             // std::string::_Eos, target call 0x402960
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};
static __forceinline void C4_AssignEos(std::string& line, const char* text)
{
    C4_LineLayout& s = (C4_LineLayout&)line;
    unsigned int length = strlen(text);
    if (s.Grow(length, true)) {
        memcpy(s.ptr, text, length);
        s.Eos(length);
    }
}
static __forceinline void C4_AssignInline(std::string& line, const char* text)
{
    C4_LineLayout& s = (C4_LineLayout&)line;
    unsigned int length = strlen(text);
    if (s.Grow(length, true)) {
        memcpy(s.ptr, text, length);
        s.len = length;
        s.ptr[length] = 0;
    }
}
// 2026-12-23 (iteration 314): `total` as in C4_AppendInline and <xstring>'s append(s, n) (_N = _Len + n, passed to
// _Grow and _Eos): the eight string rows of LobbyScreen::Draw lose their 6 extra bytes each. Previous lines: commit e92556f4.
static __forceinline void C4_AppendEos(std::string& line, const char* text)
{
    C4_LineLayout& s = (C4_LineLayout&)line;
    unsigned int length = strlen(text);
    if (std::string::npos - s.len <= length) {
        std::_Xlen();
    }
    if (length > 0) {
        unsigned int total = s.len + length;
        if (s.Grow(total, false)) {
            std::char_traits<char>::copy(s.ptr + s.len, text, length);
            s.Eos(total);
        }
    }
}
static __forceinline void C4_AppendInline(std::string& line, const char* text)
{
    C4_LineLayout& s = (C4_LineLayout&)line;
    unsigned int length = strlen(text);
    if (std::string::npos - s.len <= length) {
        std::_Xlen();
    }
    if (length > 0) {
        unsigned int total = s.len + length;
        if (s.Grow(total, false)) {
            std::char_traits<char>::copy(s.ptr + s.len, text, length);
            s.len = total;
            s.ptr[total] = 0;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x43a3c0
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `Screen1378::Screen1378()`: commit bf7c959).
LobbyScreen::LobbyScreen()
{
    unk24 = 0;
    unk28 = 0;
    m_selected = 1;
    DAT_004f8d44[0] = GetText(0x28);
}

// FUNCTION: RALLYTROPHY 0x43a420
// SYMBOL: ??_GScreen1378@@UAEPAXI@Z
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen; the symbol is now
// SYMBOL: ??_GLobbyScreen@@UAEPAXI@Z
typedef void Generated_43a420();

// FUNCTION: RALLYTROPHY 0x43a440
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `Screen1378::~Screen1378()`: commit bf7c959).
LobbyScreen::~LobbyScreen()
{
    Release();
}

// Fills a four-float colour of a sprite (as RM_Quad in unk_4856e0.cpp).
static inline void L_Quad(float* v, float f)
{
    v[0] = f;
    v[1] = f;
    v[2] = f;
    v[3] = f;
}

// FUNCTION: RALLYTROPHY 0x43a490
// Setup resource initialization and the two Sprite layouts. Store through the members (`unk24->...`), not local
// copies,
// so each sprite's stores keep source order; the colours go through an inline four-store helper.
// History: analysis/history/unk_43a390.md
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `void Screen1378::Setup(MenuGame* game)`: commit bf7c959).
void LobbyScreen::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    unk24 = new Sprite;
    unk28 = new Sprite;
    unk24->texture = new Texture("data/menu/network_box1.tga", 0x841, 1);
    unk28->texture = new Texture("data/menu/network_box2.tga", 0x841, 1);
    unk24->unk9c = 0xe;
    unk24->unk98 = 0xf;
    L_Quad(unk24->unk60, 1.0f);
    unk24->unk18 = 5;
    L_Quad(unk24->unk40, 1.0f);
    unk24->unk1c = 6;
    unk24->unk24 = 2;
    unk28->unk9c = 0xe;
    unk28->unk98 = 0xf;
    L_Quad(unk28->unk60, 1.0f);
    L_Quad(unk28->unk40, 1.0f);
    unk28->unk18 = 5;
    unk28->unk1c = 6;
    unk28->unk24 = 2;
    unk24->texture->Upload(DAT_0056b0ac);
    unk28->texture->Upload(DAT_0056b0ac);
    Begin(game);
}

// FUNCTION: RALLYTROPHY 0x43a640
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `void Screen1378::Release()`: commit bf7c959).
void LobbyScreen::Release()
{
    if (!m_state) {
        return;
    }
    if (unk24) {
        delete unk24->texture;
        delete unk24;
    }
    if (unk28) {
        delete unk28->texture;
        delete unk28;
    }
    unk24 = 0;
    unk28 = 0;
    m_state = 0;
    m_game = 0;
}

// FUNCTION: RALLYTROPHY 0x43a6b0
// Entry dispatch is reconstructed; modal frame body is implemented by the parallel group.
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `int Screen1378::Open(MenuGame* game, NetRace* net)`: commit bf7c959).
int LobbyScreen::Open(MenuGame* game, NetRace* net)
{
    Setup(game);
    this->net = net;
    m_selected = 1;
    return Frame();
}

// FUNCTION: RALLYTROPHY 0x43a6e0
// original: FUN_0043a6e0 (Screen1378::Frame: modal loop; returns -1 (back), 1 or 2)
// Screen1378::Frame: modal loop; returns -1 (back), 1 or 2.
// Set unk2c = 1 in each arm of the click-on-Start branch (no shared `goto skip`): the extra `this` use keeps this
// in esi, zero in edi.
// History: analysis/history/unk_43a390.md
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `int Screen1378::Frame()`: commit bf7c959).
int LobbyScreen::Frame()
{
    int wait = 0;
    int quit = 0;
    HudPoint mouse;
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    Layout();
    int finished = 0;
    DAT_0056b0bc->ClearKeys();
    int first = 1;
    unk2c = 0;
    int entered = 0;
    int joined = 0;
    while (PumpMessages(wait) && !quit && !finished) {
        m_game->Update();
        NetRace* n = net;
        n->ServiceNetwork();
        mouse = *(HudPoint*)&DAT_0057ba00;
        if (!entered && DAT_0056b0b8->GetStatus() == 1) {
            Player* player = n->m_localPlayer;
            entered = 1;
            player->Lock();
            int cls = Z6_DATA->table[Z6_DATA->index].value;
            int unk = Z6_DATA->unk5c10;
            player->carModel = cls + 1;
            player->unk24 = unk;
            player->SetName(DAT_00501338[0]);
            player->unk20 = DAT_005013ec[0];
            player->Unlock();
            n->SendPlayerInfo();
            if (n->m_host) {
                n->SendState(2);
            } else {
                n->SendState(1);
            }
        }
        if (DAT_0056b0b8->GetStatus() == 1) {
            int cls = Z6_DATA->table[Z6_DATA->index].value;
            int bit = 1 << cls;
            int cars = DAT_0056b0b8->m_cars;
            if (!(DAT_005014e0[cars] & bit)) {
                n->SendState(1);
                n->ServiceNetwork();
                joined = 1;
                finished = 1;
                continue;
            }
        }
        if (first) {
            first = 0;
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            int hit = HitTest(mouse, 0, 2);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (DAT_0057ba43) {
            if (m_game->ConfirmExit(this)) {
                quit = 1;
            }
        }
        if (!DAT_0056b0ac->m_active) {
            wait = (int)DAT_0056b0ac;
            continue;
        }
        wait = 0;
        if (DAT_0057ba35) {
            switch (m_selected) {
            case 0:
                if (unk2c == 0) {
                    // 2026-12-15 (iteration 241): was `((Game*)DAT_0056b0c8)->menu.Run((MenuGame*)DAT_0056b0c8, net);` (DAT_0056b0c8 is the Game; the `(Game*)` cast is gone, the argument stays the MenuGame view).
                    DAT_0056b0c8->menu.Run((MenuGame*)DAT_0056b0c8, net);
                    DAT_0056b0bc->ClearKeys();
                }
                break;
            case 1:
                if (unk2c == 0) {
                    NetRace* m = net;
                    if (m->m_host) {
                        if (count > 1) {
                            m->CloseLobbyAndSendGrid();
                            m->SendState(3);
                            unk2c = 1;
                        } else {
                            m_game->Play(3);
                        }
                    } else if (DAT_0056b0b8->GetStatus() == 1 && entered) {
                        m->SendState(2);
                        unk2c = 1;
                    }
                }
                break;
            case 2:
                if (m_game->ConfirmExit(this)) {
                    quit = 1;
                }
                break;
            }
        }
        NetRace* m = net;
        if ((unsigned)m->GetUnk844() > 2) {
            if (!m->m_host) {
                m->SendState(3);
            }
            m->ServiceNetwork();
            m_selected = 1;
            m_game->Play(1);
            finished = 1;
            continue;
        }
        int dir = 0;
        if (DAT_0057ba50) {
            dir = 1;
        }
        if (DAT_0057ba4e) {
            dir--;
        }
        if (dir != 0) {
            m_game->Play(0);
            m_selected += dir;
            if (m_selected < 0) {
                m_selected = 2;
            } else if (m_selected >= 3) {
                m_selected = 0;
            }
            float cx = m_items[m_selected]->GetTopLeft().x +
                       (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f;
            float cy = m_items[m_selected]->GetTopLeft().y +
                       (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f;
            SetCursorPos((int)(cx * DAT_0056aea8), (int)(cy * DAT_0056aeac));
        }
        int hit = HitTest(mouse, 0, 2);
        if (hit != -1 && dir == 0) {
            if (m_selected != hit) {
                m_game->Play(0);
            }
            m_selected = hit;
        }
        if (DAT_0057ba20) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[2]->Contains(*DAT_0056b0c0->GetPosition())) {
                m_game->Play(1);
                if (m_game->ConfirmExit(this)) {
                    quit = 1;
                }
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[0]->Contains(*DAT_0056b0c0->GetPosition())) {
                m_game->Play(1);
                if (unk2c == 0) {
                    // 2026-12-15 (iteration 241): was `((Game*)DAT_0056b0c8)->menu.Run((MenuGame*)DAT_0056b0c8, net);` (DAT_0056b0c8 is the Game; the `(Game*)` cast is gone, the argument stays the MenuGame view).
                    DAT_0056b0c8->menu.Run((MenuGame*)DAT_0056b0c8, net);
                }
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[1]->Contains(*DAT_0056b0c0->GetPosition())) {
                m_game->Play(1);
                if (unk2c == 0) {
                    NetRace* m2 = net;
                    if (m2->m_host) {
                        if (count > 1) {
                            m2->CloseLobbyAndSendGrid();
                            m2->SendState(3);
                            unk2c = 1;
                        } else {
                            m_game->Play(3);
                        }
                    } else if (DAT_0056b0b8->GetStatus() == 1 && entered) {
                        m2->SendState(2);
                        unk2c = 1;
                    }
                }
            }
        }
        DAT_0056b0bc->ClearKeys();
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
        Slot3(0);
#endif
        Draw(0);
    }
    DeleteItemRects();
    int r;
    if (!quit && net->IsJoined()) {
        r = (joined != 0) + 1;
    } else {
        r = -1;
        m_game->Play(2);
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x43ad80
// w and h are accumulated (w = scale; w *= 512.0f): a single product stores the two scaled sizes in another order.
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `void Screen1378::BuildRects()`: commit bf7c959).
void LobbyScreen::BuildRects()
{
    HudPoint uv[4];
    HudPoint pos[4];
    Color white;
    float x = DAT_0056aea8 * 47.0f;
    float y = DAT_0056aeac * 355.0f;
    uv[0].x = uv[3].x = 0.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].x = pos[3].x = x;
    pos[0].y = pos[1].y = y;
    pos[1].x = pos[2].x = DAT_0056aea8 * 896.0f + x;
    pos[2].y = pos[3].y = DAT_0056aeac * 256.0f + y;
    white.value = -1;
    DAT_0056b0ac->vf35(unk24);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);
    float w = DAT_0056aea8; w *= 512.0f;
    float h = DAT_0056aeac; h *= 256.0f;
    float x2 = DAT_0056aea8 * 432.0f;
    float y2 = DAT_0056aeac * 205.0f;
    pos[0].x = pos[3].x = x2;
    pos[0].y = pos[1].y = y2;
    pos[1].x = pos[2].x = w + x2;
    pos[2].y = pos[3].y = h + y2;
    DAT_0056b0ac->vf35(unk28);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);
}

#include "hud_pair.h"
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct LL_Point {
    LL_Point() {}
    LL_Point(const LL_Point& other);
    ~LL_Point() {}
    float x, y;
};
#endif
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class LL_Rect {
public:
    LL_Rect(LL_Point upper, HudPoint lower);
    float fields[5];
};
#endif
struct LL_Vec {
    std::allocator<UIRect*> alloc;
    UIRect** first;
    UIRect** last;
    UIRect** end;
    void Insert(UIRect** pos, unsigned int n, UIRect* const& value);
    void InsertOne(UIRect** pos, UIRect* const& value) { Insert(pos, 1, value); }
    void PushBack(UIRect* const& value) { InsertOne(last, value); }
};
#pragma comment(linker, "/alternatename:??0LL_Point@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0LL_Rect@@QAE@ULL_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
#pragma comment(linker, "/alternatename:?Insert@LL_Vec@@QAEXPAPAVUIRect@@IABQAV2@@Z=?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z")
typedef char LL_VectorLayoutCheck[sizeof(LL_Vec) == sizeof(std::vector<UIRect*>) ? 1 : -1];
// 2026-12-23 (iteration 318): Draw's title position, 0x4e1740 / 0x4e1744, directly before LL_Y (0x4e1748), LL_Step and LL_BackY
// (0x4e1750); Draw loads them from memory with the constant first, as it does LL_BackY for the third button.
static float LL_TitleX = 54.0f;
static float LL_TitleY = 142.0f;
static float LL_Y = 262.0f;
static float LL_Margin = 20.0f;
static float LL_X = 54.0f;
static float LL_Step = 42.0f;
static float LL_BackY = 610.0f;
static float LL_BackMargin = 10.0f;

/* FUNCTION: RALLYTROPHY 0x43afa0 */
// Exact 557-byte match / 34 relocations; 12 calls and 18 float operands audited.
// Evidence: docs/analysis/lobby-hit-boxes.md.
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `void Screen1378::Layout()`: commit bf7c959).
void LobbyScreen::Layout()
{
    Pair top, bottom;
    float y = LL_Y - LL_Margin;
    top.x = LL_X;
    top.y = y;
    bottom.x = LL_X + 420.0f;
    bottom.y = LL_Step + y;
    UIRect* r = (UIRect*)new A_Rect(top, *(HudPoint*)&bottom);
    ((LL_Vec*)&m_items)->PushBack(r);
    top.x = LL_X;
    bottom.x = LL_X + 420.0f;
    top.y = LL_Step + y;
    bottom.y = (LL_Step + LL_Step) + y;
    r = (UIRect*)new A_Rect(top, *(HudPoint*)&bottom);
    ((LL_Vec*)&m_items)->PushBack(r);
    top.x = LL_X;
    bottom.x = LL_X + 200.0f;
    top.y = LL_BackY - LL_BackMargin;
    bottom.y = LL_BackY + 42.0f;
    r = (UIRect*)new A_Rect(top, *(HudPoint*)&bottom);
    ((LL_Vec*)&m_items)->PushBack(r);
}

// NONMATCHING: RALLYTROPHY 0x43b1d0
// Tried 2026-10-30 night: dropped the sx/sy locals (original reads DAT_0056aea8/ac fresh for each of the 12 products and stores scaleX/Y first, before loading text), net-> reloads instead of a race local (size 4949->5002 vs 5003, but VC6 then adds a push ebp/and esp,-8 frame the original lacks), z=0 volatile register, this volatile, Bal(1) sweeps, volatile net reloads; still differs: original keeps this in ebp, 0 in ebx, frame 0xb8 vs our 0xac, and ~900 insns differ by alignment drift so no variant scored better.
// Tried 2026-11-01 re-pass: sx/sy products read the globals directly in original slot order (54 first), scale stores via locals (fld/fstp as original), `Screen1378* volatile self = this` used for net (lobby race), m_selected and DrawCursor only: 908->696 insns differ (built 5029 vs 5003); still differs: this kept in ebp by the original, frame 0xb8 vs ours, x0 slot shared with colD in the original, ~700 insns drift.
// Pass 2026-11-13: lobby snapshot loop indexed (entries[i], state in a local), session fields reread via DAT_0056b0b8->, status width in a float temp, per-case Print in the button switch, SetScale for the two scale restores (Color white kept): 912 -> 880 insns differ, 4960 -> 5033 bytes (orig 5003); still differs: this in ebp and zero pooled in ebx before the line ctor (original j lives in memory), frame 0xb8 vs 0xa8.
// Pass 2026-12-08 (rung 3): `net->` reloads in the lobby snapshot (no race local: its spill slot is gone), per-element uv/pos stores in source order instead of chained `a.x = b.x = v` (the original copies floats as dword moves and rereads icon fields), sx/sy locals kept: 5033 -> 5019 bytes, 3423 -> 3343 differing, frame 0xac -> 0xa8 (orig 0xb8). Cause of the rest: the original pools zero in ebx (`xor ebx,ebx` before the line ctor, 19 `push ebx`, count/i/EH state stores), keeps text in edi and this in ebp, so it needs 3 more spill slots; ours pushes 32 immediate zeros (about 20 bytes) and spills text. A zero-valued loop counter declared at the top (`int k = 0; ... for (; k < count; ...)`) does pool zero but into edi (text is spilled, size 5009 but 3384 differing, frame 0xac), so not adopted; z=0 locals fold to immediates, `volatile` adds reloads, text via game->text, m_game-> and status-at-top did not move it either.
// Pass 2026-12-08 (probe method, no change): Probe() sweeps (2-25 discarded inline calls at the start, before Lock, before the session rows, before the status switch/buttons, at the end) leave 5019/3343 unchanged (25 before status/buttons only 5015/3319), so the function is not short of inline expansions: the gap is register allocation only. Top-declared `int j = 0` (button loop) pools zero into edi as well (5023/3402; declaration position, char/short type irrelevant), a second `big` local in the lobby block 5028/3371, `big` re-read at the end 5041/3469.
// The session rows follow target-observed order (including the separate 0x133 row), both first-row append calls,
// and all 21 _Grow / 13 _Eos boundaries; register/frame scheduling remains. Evidence:
// ev_d0320ad31102fdbe186138a6333006379715eb281e74b440e51f34d3f4d12b57.
// Pass 2026-12-09 (rung 2, ~40 compiles, no change kept): non-volatile `self = this` alias (folds, byte-identical), text declared inside the BeginScene block / after vf38 (5016/3362, insdiff 1446 -> 1401), game/text/big re-reads per phase, text via game->text, n-local for count, net local, sel/unk2c locals, count=0 at the top, no sx/sy locals, swapped big/text loads: none reaches 5003. `std::string line` moved into the lobby block drops insdiff to 1143 (5011) but removes the original's unconditional ctor/_Tidy at the top, so it is rejected as a structure change. Allocation order in the original is esi=game, edi=text, ebx=pooled zero, ebp=this with this/text/big also stored to home slots; ours spills text and this whenever zero is pooled. Follow-up (~80 compiles total): kept `text` declared inside the BeginScene block (5016/3364, insdiff 1401) and the lobby loop counter `i` declared first in the function and used by `for (; i < count; i++)` (5009/3354, insdiff 1394; the loop now keeps its counter in memory like the original). Raw insdiff hunks past the prologue are mostly zero pooling (original cmp/mov with ebx, ours test/immediate) and this-in-ebp vs ebx; the string append region has the original's call sequence. Still open: ebx zero + ebp this.
// 2026-12-09 (rung 2 continued, ~80 compiles total, merged): text declared inside the BeginScene block, and the lobby loop counter `int i = 0` declared first in the function (the loop is `for (; i < count; i++)`; i lives at [esp+0x20] as in the original loop): 5019 -> 5009 bytes (orig 5003), insdiff 1446 -> 1394, differing 3343 -> 3354. Left: the original keeps a pooled zero in ebx through the first rows (cmp ecx,ebx / push ebx) and this in ebp (ours ebx); the string-append hunks already have the original call sequence.
// 2026-12-09 (iteration 117, rung 2b, ~50 compiles, kept): (1) lobby row message id merged into one Print (`int msg = 0x12f; if (state == 2) { Print(colB); msg = 0x130; } Print(colC, FUN(msg))`: the original has one shared FUN call, size 5009 -> 4972, insdiff 1394 -> 1074); (2) the button switch's last arm is `case 2:` not `default:` (the original tests all three values, 1074 -> 907); (3) `int sel = (j == m_selected)` (original does sete), host test as `!= 0` first; (4) the `int i = 0` top-declared counter dropped again (loop-local `i`: ebx pools zero and ebp holds this as in the original, differing bytes 3172 -> 2895) and `text` loaded right after `big` instead of inside the BeginScene block (2895 -> 2807, prologue now matches the original up to frame size); (5) `Color white(0xffffffff)` (white-store schedule now as original). Result: built 4962 vs 5003, 2806 differing, insdiff --norm 1394 -> 878. No volatile/fence lever needed: m_joined is already volatile and only read once. Tried without gain: ping/pointer-walking forms of the lobby draw loop (e pointer, entries[k].x, int* ping), uv store source order (compiler reschedules), `int j = 0` top-declared, permutations of i/game/big/text declaration order, status int local. Left: frame 0xa4 vs 0xb8 (5 slots), two per-branch tails in case 1 are merged by VC6 here but not in the original, uv/pos store schedule in the draw loop, string rows' ebp/ebx swap.
// 2026-12-13 (iteration 136, rung 3b, ~38 compiles, no change kept): lobby msg as `const char* msg` assigned FUN(0x130)/FUN(0x12f) per arm gives the original's `push imm; jmp shared call` shape and drops the msg hunk (size 4955 -> 4967, gap -48 -> -36) but raises differing bytes 2805 -> 2858 and insdiff 885 -> 933 (frame/alignment drift), so not adopted; per-arm temps in case 1 (host/else Print) unmerge the two tails (4991, gap -12) but push the 1.0 args after FUN unlike the original (original keeps them before FUN yet does not merge the arms: A reads DAT before by, B by before DAT; case 0/2 share their call FUN tail in the original); arm order, case order, by+=0, `(unk2c?..:0)+k`, comma-ternary msg, msg in both arms as int, AppendEos tweaks (Eos(s.len+length) 815 insdiff but 5033 bytes; memcpy for copy 4940/837 but 3130 bytes), uv store reorder (rescheduled): no gain. Left: orig keeps AppendEos text spilled to a home slot with length in esi, total in ebp (ours: text esi, length ebp, total ebx), case 1 arm tails.
// 2026-12-14 (iteration 151, rung 3b, ~22 compiles, no change kept): C4_AppendEos with `total = s.len + length` hoisted above the Xlen check (or above `if (length > 0)`) gives insdiff 885 -> 706 (size 4913, gap -90, differing 3114; above the guard only: 2798 bytes, insdiff 959), because VC6 then drops the text spill and hoists the lea before the compare, which the original does not; `Grow(total = ...)` in the condition and `length != 0` / `length` guards are byte-identical or worse (jbe vs je); Eos(s.len+length) 5008/787/3088; Grow(total)+Eos(s.len+length) 5018/787/3108; `Color col` moved after the pos stores 2796 differing but insdiff 897; col before vf35 4971/3075; pos declared before uv 4967/3085; loop counter k declared outside and icon pointer arithmetic: byte-identical. Left: original ranks length(esi) > total(ebp) > text(spilled) in the string rows while ours gives text esi, length ebp, total ebx (global ebx/ebp allocation); lobby loop keeps big in ebx in the original, ours spills it; case 1 arms differ in DAT/by load order so VC6 does not merge them in the original.
// 2026-12-14 (iteration 161, rung 3b, ~32 compiles): C4_AppendEos without the `total` local (`Grow(s.len + length, false)` and `Eos(s.len + length)`, like std::string::append): built 4955 -> 5008 bytes (orig 5003, gap -48 -> +5), insdiff --norm 885 -> 787, differing bytes 2805 -> 3088 (alignment drift). Tried without gain: swapped host arms, folded id forms in case 1 (VC6 canonicalises), per-arm `const char* msg` (4967/933 again), title-print operand commutes (folded), `length != 0`/`>=`/`npos - length` guards, memcpy copy, AppendInline without total (5009/855), colD inline (5021/918). Left: ours holds colD in ebx across the lobby draw loop and spills big (orig big in ebx, colD read per use); case 1 arms merge their FUN tail (orig: host arm shares it with case 2, other arm and case 0 keep own).
// 2026-12-15 (iteration 245, ~40 compiles): (1) `char buf[32]` (was 16): the original's itoa buffer starts at bottom+0x98 and the 16 bytes above it (0xa8..0xb8) are never addressed, so it is one 32-byte buffer: frame 0xa4 -> 0xb4 (orig 0xb8), EH states 1-3 (white, uv, pos) now at the original's frame offsets (-0x30 / -0x70 / -0x50); bytes unchanged (5008 / 3088). (2) Button loop in the sibling screens' idiom (`int selected = (j == m_selected); Color col; if (selected) ... else ...`, as in the exact menus of unk_43c590 / unk_43f9e0 / unk_4266c0 / unk_43d770 / unk_427600 / unk_4295c0): the sel/col block is now the original instruction for instruction (xor/sete/cmp eax,ebx, state 5 store between): 5008 -> 5015 bytes, insdiff --norm changed lines 787 -> 778, differing 3088 -> 3101. Left: the last 4 frame bytes come from slot sharing: the original's lobby `Color col` has its own slot (bottom+0x50) and hh shares rowTop's (0x30), ours col shares rowTop and hh colD (0x34), because ours keeps colD in ebx through the lobby loop where the original keeps big in ebx (loaded once after Unlock, through the loop and the session rows). Probes: without the trailing big->SetScale big gets a register in the loop (its function-long live range is what loses); with colD inlined ebx takes the pooled 0xffffffff instead, not big. Not kept: two-level append as <xstring> (`C4_AppendN(line, text, length(text))` with `if (0 < length && Grow(total = len + length, false)) { copy; Eos(total); }`): the original's lea/push-total shape but 4955 B / 885 / 2805 (= the 12-13 total form; total takes ebx and big is spilled, where the original spills text with length esi, total ebp, big ebx); per-arm `const char* msg` on this base 5024 / 897; case 1 as one Print with a `?:` of the two GetText calls 5036 / 802 (merges the call); ly before SetColor / scale stores before ly 3120 / 3104; m_game-> for game (identical).
// 2026-12-17 (iteration 253, ~30 compiles): 5015 -> 5017 B (orig 5003), insdiff --norm 778 -> 757, differing 3101 -> 3097. Kept: (1) the uv stores in the original's order uv[0], uv[2], uv[1], uv[3] (its dword moves go to +0x54/+0x58, +0x64/+0x68, +0x5c/+0x60, +0x6c/+0x70 in that order); (2) the pos corners as chained assignments (`pos[0].x = pos[3].x = x0; pos[0].y = pos[1].y = ly; pos[1].x = pos[2].x = x1 + x0; pos[2].y = pos[3].y = hh + ly;`): the original stores pos[3].x before pos[0].x, pos[1].y before pos[0].y and uses fst/fstp pairs for the sums; with (1) the whole uv/pos/DrawQuad block is the original's instruction for instruction (only the col slot offset differs). Measured, not kept: per-arm `const char* state` for the lobby status column (`state = GetText(0x130)` / `GetText(0x12f)`, Print after the if): the lobby loop is then the original's shape (push imm; jmp; shared GetText call before the 1.0 pushes) except ebx = big, but the button loop then keeps j in ebx with no pooled zero (5034 B, 3378 differing, --norm 790); `int msg` + a separate `const char* state = GetText(msg)` (5017 / 3098 / 755, byte-neutral); text->SetColorObj(Color(DAT_00508bfc)) for the title colour (sibling idiom; rotates esi/edi/ebp from the prologue: 5021 / 3005 / 804); <xstring> two-level append (C4_AppendN with `Grow(total = len + length)` / `Eos(total)`, the original's lea/push-total rows) on this base 4962 / 2804 / 876 (total takes ebx); dropping the trailing big->SetScale 5025 / 3443; scale stores through game->rankText with big declared later (identical). Frame map (bottom-relative): orig line 0x00, colE/ly/i 0x10, colF 0x14, colD 0x18 (row text/total later), x0 0x1c, rowH 0x20, rowBot/button col 0x24, this 0x28, text 0x2c, rowTop/hh 0x30, string allocator temp 0x34, big 0x38, colC 0x3c, lineH 0x40, colA 0x44, colB 0x48, rowY 0x4c, lobby col 0x50, uv 0x54, pos 0x74, white 0x94, buf 0x98; ours this 0x14, big 0x18, colF 0x20, rowTop/lobby col 0x2c, colD/hh 0x34, text 0x4c, uv 0x50. The one decision left is still ebx in the lobby loop and the rows (orig big, ours colD / the row totals).
// 2026-12-19 (iteration 274, ~6 compiles, nothing kept): sizegap: the +14 is not one block. The big hunks are re-alignments (the
// second session row's `": "` append, -136 / +116 / +19, the original's `lea ebp,[len+length]` total pushed to both _Grow and _Eos), the
// button case-1 tails (-51 / +16 / +9: the original keeps the two arms' Print tails apart) and the title Print's argument block (+12: the
// two coordinate products and the device load scheduled in another order). The extra 4-byte local is still the slot sharing
// of iteration 253 (frame 0xb4 vs 0xb8). Status case 1 as `if (m_joined) { if (host == 0) 0x11e else 0x11d } else 0x122` gives the
// original's arm layout (0x11e, 0x11d, 0x122 push/jmp blocks; raw insdiff 1767 -> 1765, 5017 / 3097 unchanged): an arm-order change
// without an exact sibling, not kept.
// 2026-12-22 (iteration 304): the status text centred through one local x: insdiff --norm output 1212 -> 1178 lines. Traced, not kept: c2 merges the ends of two
// jumps to one label only from 21 bytes on; with the text id in a local before each case 1 Print call the host arm and case 2 share 21 bytes and the client
// arm stays apart, as in the original (now host and client merge at 22). That is a one-use local, and with it, or with the status arms in the
// original's order (iteration 274), the output is longer (1192 / 1189 lines). The larger size gap comes from code before the status switch.
// 2026-12-23 (iteration 314): 5026 / 3104 -> 4973 / 2932 (original 5003), raw insdiff 1768 -> 1362 lines, --norm
// 738 -> 836 (register names only: with registers masked the changed lines go 308 -> 306; `total` takes ebx where the
// original has ebp and big in ebx). Block table: rows +6 x8 gone; left is the button case 1, where our host / client
// Print tails merge (-36) and the original's do not. With `int id = 0x7d + (unk2c ? 0xb2 : 0);` / `int id = 0x17 +
// (unk2c ? 0x118 : 0);` before the two Print calls the switch is the original's (5007 / 2946, raw 1367); not kept,
// one-use locals (the exact spelling `int id = ?:` in unk_4856e0 has two uses). Real std::string in place of the C4_*
// stand-ins needs a caller size of 1895-1917 (ours 2603) for the original's call set (inlsim): 5144, not viable.
// 2026-12-23 (iteration 318): 4973 / 2932 -> 4985 / 2422 (original 5003), raw insdiff 1360 -> 782 changed lines. (1) The lobby
// state text is chosen per arm (`const char* state`): loop setup and the lobby loop now have the original's size (they were
// +6 / +17). (2) The title and the third button use the screen's named constants (LL_TitleX / LL_TitleY / LL_BackY).
// Blocks, built - original bytes: session rows +1 -2 +3 +3 +3 +4 +11 (register choice), status -7, button loop -34 (the host /
// client Print tails still merge; the `int id` lead above gives 5019 / 2434 on this file, not exact, not kept), all else 0.
// Previous lines of the replaced code: commit 66df2da8.
// x87check --sym: 13 events differ, all from the tool's esp tracking; the float operations are the original's.
// original: FUN_0043b1d0 (vtable slot 3, Draw)
// 2026-12-19 (iteration 273): named LobbyScreen::Draw (previous line `void Screen1378::Slot3(int noPresent)`: commit bf7c959). Evidence:
// - the screen: Game::lobby (Game + 0x1378), opened by the front-end state machine's state 2 = lobby (Game::RunNetworkGame, src/unk_4303e0.cpp:
//   `lobby.Open(this, &net)`) with the NetRace; Setup loads data/menu/network_box1.tga / network_box2.tga; this function draws the joined
//   players (snapshot of NetRace::m_players under the session lock: name, car icon, the car's name once the player's state is 2, ping from
//   GetLatency), the session settings of the DirectPlay session object DAT_0056b0b8 (rally, stage count, ghost mode, damage, cars, option 4),
//   the connection status (GetStatus -1 / 0 / 1, joined, host or client) and three buttons (button 1 reads host / client texts) -- the
//   network lobby, so the class is LobbyScreen;
// - the slot: MenuScreen vtable slot 3 is the screen's Draw(int noPresent): Frame calls Draw(0) once per frame after the input, and
//   Game::ConfirmExit draws the current screen under its confirmation box with Draw(1) (the same pattern as its DrawMainMenu(1)); Draw skips
//   Present only for 1. Most screens draw inside Frame and leave slot 3 as the shared empty 0x4414c0.
void LobbyScreen::Draw(int noPresent)
{
    MenuGame* game = m_game;
    WrappedGlyphFont* big = game->rankText;
    WrappedGlyphFont* text = game->smallText;
    float sx = DAT_0056aea8;
    big->scaleX = sx;
    float sy = DAT_0056aeac;
    big->scaleY = sy;
    float x0 = DAT_0056aea8 * 54.0f; // original: hoisted, rounded to float before x1 = half-width + x0
    float colA = DAT_0056aea8 * 88.0f, colB = DAT_0056aea8 * 345.0f, colC = DAT_0056aea8 * 630.0f, colD = DAT_0056aea8 * 880.0f, colE = DAT_0056aea8 * 920.0f;
    float rowTop = DAT_0056aeac * 362.0f, lineH = DAT_0056aeac * 32.0f, rowH = DAT_0056aeac * 20.0f, rowBot = DAT_0056aeac * 585.0f;
    float colF = DAT_0056aea8 * 450.0f;
    float rowY = DAT_0056aeac * 210.0f;
    std::string line;
    game->UpdateVideo();
    if (DAT_0056b0ac->BeginScene()) {
        DAT_0056b0ac->vf38(0);
        game->DrawVideo(0);
        text->scaleX = DAT_0056aea8 * 2.0f;
        text->scaleY = DAT_0056aeac * 2.0f;
        text->color.value = DAT_00508bfc;
        text->Print(DAT_0056b0ac, LL_TitleX * DAT_0056aea8, LL_TitleY * DAT_0056aeac, GetText(0x12d), 0, 1.0f, 1.0f);
        text->SetScale(DAT_0056aea8, DAT_0056aeac);
        BuildRects();
        Color white(0xffffffff);
        text->color.value = white.value;
        text->Print(DAT_0056b0ac, colA, rowTop, GetText(0x94), 0, 1.0f, 1.0f);
        text->Print(DAT_0056b0ac, colB, rowTop, GetText(0x61), 0, 1.0f, 1.0f);
        text->Print(DAT_0056b0ac, colC, rowTop, GetText(0x132), 0, 1.0f, 1.0f);
        text->Print(DAT_0056b0ac, colE - text->GetWidth(GetText(0x131), 0), rowTop, GetText(0x131), 0, 1.0f,
                    1.0f);
        count = 0;
        if (DAT_0056b0b8->GetStatus() == 1) {
            // Snapshot the players under the session lock.
            net->Lock();
            count = net->m_players.size();
            for (int i = 0; i < count; i++) {
                Player* p = net->m_players[i];
                LobbyEntry* out = &entries[i];
                strcpy(out->name, p->name);
                out->unk20 = p->unk20;
                int st = p->state;
                out->state = st;
                out->ping = net->GetLatency(p);
                if (st == 2) {
                    out->unk28 = p->carModel;
                }
            }
            net->Unlock();
            big->SetColor(ColorArg(0xff000000));
            float ly = rowTop + lineH;
            big->scaleX = DAT_0056aea8 * 1.5f;
            big->scaleY = DAT_0056aeac * 1.5f;
            for (int k = 0; k < count; k++) {
                LobbyEntry* e = &entries[k];
#if 0 // 2026-12-19 (iteration 273): the icon is the player-name screen's cell (Game::playerName.cells at Game + 0x14cc + 0x248 = 0x1714 =
      // 0xd3 * 0x1c; C4_Icon was a view of SpriteCell: sprite = texture, left / top / right / bottom = uv[0] / uv[1]). Old lines:
                C4_Icon* icon = &((C4_Icon*)DAT_0056b0c8)[e->unk20 + 0xd3];
                DAT_0056b0ac->vf35(icon->sprite);
#endif
                SpriteCell* icon = &DAT_0056b0c8->playerName.cells[e->unk20];
                DAT_0056b0ac->vf35(icon->texture);
                HudPoint uv[4];
                HudPoint pos[4];
                Color col(0xffffffff);
#if 0 // 2026-12-19 (iteration 273): SpriteCell's uv corners (see above). Old lines:
                uv[0].x = icon->left;
                uv[0].y = icon->top;
                uv[2].x = icon->right;
                uv[2].y = icon->bottom;
                uv[1].x = icon->right;
                uv[1].y = icon->top;
                uv[3].x = icon->left;
                uv[3].y = icon->bottom;
#endif
                uv[0].x = icon->uv[0].x;
                uv[0].y = icon->uv[0].y;
                uv[2].x = icon->uv[1].x;
                uv[2].y = icon->uv[1].y;
                uv[1].x = icon->uv[1].x;
                uv[1].y = icon->uv[0].y;
                uv[3].x = icon->uv[0].x;
                uv[3].y = icon->uv[1].y;
                float x1 = DAT_0056aea8 * icon->width * 0.5f;
                float hh = DAT_0056aeac * icon->height * 0.5f; // original: rounded to a float slot before + ly
                pos[0].x = pos[3].x = x0;
                pos[0].y = pos[1].y = ly;
                pos[1].x = pos[2].x = x1 + x0;
                pos[2].y = pos[3].y = hh + ly;
                // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
                DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
                big->Print(DAT_0056b0ac, colA, ly, e->name, 0, 1.0f, 1.0f);
                big->Printf(DAT_0056b0ac, colD, ly, "%i", e->ping);
                // 2026-12-23 (iteration 318): the state text chosen per arm, as in the exact RaceMode::DrawPlayerStatus 0x488690
                // (`const char* s; if (...) s = GetText(..); else s = GetText(..);`): the original's push id / shared GetText
                // before the 1.0 arguments. Previous lines: commit 66df2da8.
                const char* state;
                if (e->state == 2) {
                    big->Print(DAT_0056b0ac, colB, ly, GetText(e->unk28 + 0x138), 0, 1.0f, 1.0f);
                    state = GetText(0x130);
                } else {
                    state = GetText(0x12f);
                }
                big->Print(DAT_0056b0ac, colC, ly, state, 0, 1.0f, 1.0f);
                ly += lineH;
            }
            big->SetScale(DAT_0056aea8, DAT_0056aeac);
        // Session description, one "label: value" line per row.
        float y = rowY;
        C4_AssignEos(line, GetText(0x19));
        ((C4_LineCall*)&line)->Append(": ", strlen(": "));
        const char* rallyName = GetText(DAT_0056b0b8->m_rallyInfo[0] + 0xb4);
        ((C4_LineCall*)&line)->Append(rallyName, strlen(rallyName));
        big->Print(DAT_0056b0ac, colF, y, line.c_str(), 0, 1.0f, 1.0f);
        y = rowY + rowH;
        C4_AssignEos(line, GetText(0x133));
        C4_AppendEos(line, ": ");
        if (DAT_0056b0b8->m_rallyInfo[2]) {
            C4_AppendEos(line, GetText(0x2a));
            C4_AppendEos(line, " ");
        }
        C4_AppendEos(line, GetText(DAT_004f8d14[DAT_0056b0b8->m_rallyInfo[3]]));
        big->Print(DAT_0056b0ac, colF, y, line.c_str(), 0, 1.0f, 1.0f);
        y += rowH;
        line = GetText(0x1a);
        C4_AppendEos(line, ": ");
        char buf[32];
        itoa(DAT_0056b0b8->m_rallyInfo[1], buf, 10);
        C4_AppendEos(line, buf);
        big->Print(DAT_0056b0ac, colF, y, line.c_str(), 0, 1.0f, 1.0f);
        y += rowH;
        line = GetText(0x11a);
        C4_AppendEos(line, ": ");
        C4_AppendEos(line, GetText(DAT_004f8d24[DAT_0056b0b8->m_ghostMode]));
        big->Print(DAT_0056b0ac, colF, y, line.c_str(), 0, 1.0f, 1.0f);
        y += rowH;
        line = GetText(0x119);
        C4_AppendEos(line, ": ");
        C4_AppendEos(line, GetText(DAT_004f8d2c[DAT_0056b0b8->m_damage]));
        big->Print(DAT_0056b0ac, colF, y, line.c_str(), 0, 1.0f, 1.0f);
        y += rowH;
        line = GetText(0x11c);
        C4_AppendEos(line, ": ");
        line += GetText(DAT_004f8d34[DAT_0056b0b8->m_cars]);
        big->Print(DAT_0056b0ac, colF, y, line.c_str(), 0, 1.0f, 1.0f);
        y += rowH;
        C4_AssignInline(line, GetText(0x11b));
        C4_AppendInline(line, ": ");
        C4_AppendInline(line, DAT_004f8d44[DAT_0056b0b8->m_option4]);
        big->Print(DAT_0056b0ac, colF, y, line.c_str(), 0, 1.0f, 1.0f);
        }

        // Connection status, centred.
        const char* status = 0;
        switch (DAT_0056b0b8->GetStatus()) {
        case -1:
            status = GetText(0x121);
            break;
        case 0:
            status = GetText(0x120);
            break;
        case 1:
            if (!DAT_0056b0b8->m_joined) {
                status = GetText(0x122);
            } else if (net->m_host == 0) {
                status = GetText(0x11e);
            } else {
                status = GetText(0x11d);
            }
            break;
        }
        // 2026-12-22 (iteration 304): one local, updated in place, as in the original (previous lines: commit 9fb7134f).
        float x = DAT_0056aea8 * 512.0f;
        x -= text->GetWidth(status, 0) * 0.5f;
        text->Print(DAT_0056b0ac, x, rowBot, status, 0, 1.0f, 1.0f);

        // The three buttons.
        float bx = DAT_0056aea8 * 54.0f; // original: both read before FUN_00435b60, bx kept for all three rows
        float by = DAT_0056aeac * 262.0f;
        // 2026-12-15 (iteration 241): was `((MenuGame*)DAT_0056b0c8)->DrawMenuFrame(1, 2, 1, 1, 0, -1.0f);` (DAT_0056b0c8 is the Game; the view cast is gone).
        DAT_0056b0c8->DrawMenuFrame(1, 2, 1, 1, 0, -1.0f);
        for (int j = 0; j < 3; j++) {
            int selected = (j == m_selected);
            Color col;
            if (selected) {
                col.value = DAT_00508c0c;
            } else {
                col.value = DAT_00508c04;
            }
            text->color.value = col.value;
            switch (j) {
            case 0:
                text->Print(DAT_0056b0ac, bx, by, GetText(0x2c), 0, 1.0f, 1.0f);
                break;
            case 1:
                if (net->m_host != 0) {
                    text->Print(DAT_0056b0ac, bx, by, GetText(0x7d + (unk2c ? 0xb2 : 0)), 0, 1.0f, 1.0f);
                } else {
                    text->Print(DAT_0056b0ac, bx, by, GetText(0x17 + (unk2c ? 0x118 : 0)), 0, 1.0f, 1.0f);
                }
                break;
            case 2:
                by = LL_BackY * DAT_0056aeac;
                text->Print(DAT_0056b0ac, bx, by, GetText(0x30), 0, 1.0f, 1.0f);
                break;
            }
            by += DAT_0056aeac * 42.0f;
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*DAT_0056b0c0->GetPosition());
        DAT_0056b0ac->EndScene();
        if (noPresent != 1) {
            DAT_0056b0ac->Present();
        }
    }
    big->SetScale(DAT_0056aea8, DAT_0056aeac);
}

// FUNCTION: RALLYTROPHY 0x43c560
// SYMBOL: _$E23
typedef void Generated_43c560();

// FUNCTION: RALLYTROPHY 0x43c580
// SYMBOL: _$E22
typedef void Generated_43c580();
