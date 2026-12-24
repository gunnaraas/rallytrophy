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

// The layout of this menu, as in src/unk_427600.cpp; nothing reads the sum, in the original either.
static const float kToggleWidth = 64.0f;  // 0x4e1754
static const float kListWidth = 200.0f;   // 0x4e1758
static const float kListX = 200.0f;       // 0x4e1760
static float s_toggleX = kListWidth - kToggleWidth + kListX; // 0x508c10

// FUNCTION: RALLYTROPHY 0x43a390
// SYMBOL: _$E19
typedef void Generated_43a390();

// FUNCTION: RALLYTROPHY 0x43a3a0
// SYMBOL: _$E18
typedef void Generated_43a3a0();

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
#define Z6_DATA ((Z6_GameData*)g_game)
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

int g_rallyOptionTextIds[4] = {53, 54, 55, 56};             // text ids by m_rallyInfo[3] [0x4f8d14]
int g_ghostModeTextIds[2] = {2, 1};             // by m_ghostMode [0x4f8d24]
int g_damageTextIds[2] = {2, 1};             // by m_damage [0x4f8d2c]
int g_carsTextIds[4] = {9, 10, 11, 38};             // by m_cars [0x4f8d34]
const char* g_kickoutTexts[7] = {   // 0x4f8d44
    0,
    "0.5s",
    "1.0s",
    "1.5s",
    "2.0s",
    "2.5s",
    "3.0s",
};
// ": " (": ", 0x4f75c8) and " " (" ", 0x4f2e40) are pooled string literals in the original: written as the literals (iteration 188).
// 2026-12-23 (iteration 321): the std::string stand-ins below are gone: LobbyScreen::Draw uses std::string itself, and VC6 then makes the
// original's inline / call choice at every row. Old text:
#if 0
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
#endif

// FUNCTION: RALLYTROPHY 0x43a3c0
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `Screen1378::Screen1378()`: commit bf7c959).
LobbyScreen::LobbyScreen()
{
    networkBox1 = 0;
    networkBox2 = 0;
    m_selected = 1;
    g_kickoutTexts[0] = GetText(0x28);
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
    networkBox1 = new Sprite;
    networkBox2 = new Sprite;
    networkBox1->texture = new Texture("data/menu/network_box1.tga", 0x841, 1);
    networkBox2->texture = new Texture("data/menu/network_box2.tga", 0x841, 1);
    networkBox1->flags = 0xe;
    networkBox1->materialSources = 0xf;
    L_Quad(networkBox1->emissive, 1.0f);
    networkBox1->srcBlend = 5;
    L_Quad(networkBox1->diffuse, 1.0f);
    networkBox1->destBlend = 6;
    networkBox1->alphaOp = 2;
    networkBox2->flags = 0xe;
    networkBox2->materialSources = 0xf;
    L_Quad(networkBox2->emissive, 1.0f);
    L_Quad(networkBox2->diffuse, 1.0f);
    networkBox2->srcBlend = 5;
    networkBox2->destBlend = 6;
    networkBox2->alphaOp = 2;
    networkBox1->texture->Upload(g_renderDevice);
    networkBox2->texture->Upload(g_renderDevice);
    Begin(game);
}

// FUNCTION: RALLYTROPHY 0x43a640
// 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby) (previous line `void Screen1378::Release()`: commit bf7c959).
void LobbyScreen::Release()
{
    if (!m_state) {
        return;
    }
    if (networkBox1) {
        delete networkBox1->texture;
        delete networkBox1;
    }
    if (networkBox2) {
        delete networkBox2->texture;
        delete networkBox2;
    }
    networkBox1 = 0;
    networkBox2 = 0;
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
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->SetDepthFunc(8);
    Layout();
    int finished = 0;
    g_keyboardInput->ClearKeys();
    int first = 1;
    readySent = 0;
    int entered = 0;
    int joined = 0;
    while (PumpMessages(wait) && !quit && !finished) {
        m_game->Update();
        NetRace* n = net;
        n->ServiceNetwork();
        mouse = *(HudPoint*)&g_mouseX;
        if (!entered && g_netSession->GetStatus() == 1) {
            Player* player = n->m_localPlayer;
            entered = 1;
            player->Lock();
            int cls = Z6_DATA->table[Z6_DATA->index].value;
            int unk = Z6_DATA->unk5c10;
            player->carModel = cls + 1;
            player->automaticGears = unk;
            player->SetName(g_playerNames[0]);
            player->nationality = g_playerIcons[0];
            player->Unlock();
            n->SendPlayerInfo();
            if (n->m_host) {
                n->SendState(2);
            } else {
                n->SendState(1);
            }
        }
        if (g_netSession->GetStatus() == 1) {
            int cls = Z6_DATA->table[Z6_DATA->index].value;
            int bit = 1 << cls;
            int cars = g_netSession->m_cars;
            if (!(g_availableCarMasks[cars] & bit)) {
                n->SendState(1);
                n->ServiceNetwork();
                joined = 1;
                finished = 1;
                continue;
            }
        }
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            int hit = HitTest(mouse, 0, 2);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (g_keyPressedEscape) {
            if (m_game->ConfirmExit(this)) {
                quit = 1;
            }
        }
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        if (g_keyPressedReturn) {
            switch (m_selected) {
            case 0:
                if (readySent == 0) {
                    // 2026-12-15 (iteration 241): was `((Game*)DAT_0056b0c8)->menu.Run((MenuGame*)DAT_0056b0c8, net);` (DAT_0056b0c8 is the Game; the `(Game*)` cast is gone, the argument stays the MenuGame view).
                    g_game->menu.Run((MenuGame*)g_game, net);
                    g_keyboardInput->ClearKeys();
                }
                break;
            case 1:
                if (readySent == 0) {
                    NetRace* m = net;
                    if (m->m_host) {
                        if (count > 1) {
                            m->CloseLobbyAndSendGrid();
                            m->SendState(3);
                            readySent = 1;
                        } else {
                            m_game->Play(3);
                        }
                    } else if (g_netSession->GetStatus() == 1 && entered) {
                        m->SendState(2);
                        readySent = 1;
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
        if ((unsigned)m->GetHostState() > 2) {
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
        if (g_keyPressedDown) {
            dir = 1;
        }
        if (g_keyPressedUp) {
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
            SetCursorPos((int)(cx * g_screenScaleX), (int)(cy * g_screenScaleY));
        }
        int hit = HitTest(mouse, 0, 2);
        if (hit != -1 && dir == 0) {
            if (m_selected != hit) {
                m_game->Play(0);
            }
            m_selected = hit;
        }
        if (g_leftButtonPressed) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[2]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                if (m_game->ConfirmExit(this)) {
                    quit = 1;
                }
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[0]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                if (readySent == 0) {
                    // 2026-12-15 (iteration 241): was `((Game*)DAT_0056b0c8)->menu.Run((MenuGame*)DAT_0056b0c8, net);` (DAT_0056b0c8 is the Game; the `(Game*)` cast is gone, the argument stays the MenuGame view).
                    g_game->menu.Run((MenuGame*)g_game, net);
                }
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[1]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                if (readySent == 0) {
                    NetRace* m2 = net;
                    if (m2->m_host) {
                        if (count > 1) {
                            m2->CloseLobbyAndSendGrid();
                            m2->SendState(3);
                            readySent = 1;
                        } else {
                            m_game->Play(3);
                        }
                    } else if (g_netSession->GetStatus() == 1 && entered) {
                        m2->SendState(2);
                        readySent = 1;
                    }
                }
            }
        }
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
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
    float x = g_screenScaleX * 47.0f;
    float y = g_screenScaleY * 355.0f;
    uv[0].x = uv[3].x = 0.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].x = pos[3].x = x;
    pos[0].y = pos[1].y = y;
    pos[1].x = pos[2].x = g_screenScaleX * 896.0f + x;
    pos[2].y = pos[3].y = g_screenScaleY * 256.0f + y;
    white.value = -1;
    g_renderDevice->SetMaterial(networkBox1);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);
    float w = g_screenScaleX; w *= 512.0f;
    float h = g_screenScaleY; h *= 256.0f;
    float x2 = g_screenScaleX * 432.0f;
    float y2 = g_screenScaleY * 205.0f;
    pos[0].x = pos[3].x = x2;
    pos[0].y = pos[1].y = y2;
    pos[1].x = pos[2].x = w + x2;
    pos[2].y = pos[3].y = h + y2;
    g_renderDevice->SetMaterial(networkBox2);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);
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

// 2026-12-23 (iteration 321): the members LobbyScreen::Draw reads through accessors. A member read through an inlined accessor is a register
// web of its own and takes no turn of the eax / ecx / edx rotor; the original's scratch registers behind each of these reads show it. They
// also give the inliner's count of call sites, which decides where std::string's _Eos is expanded (see the comment of Draw).
inline int RallyInfo(const NetSession* session, int index) { return session->m_rallyInfo[index]; }
inline int IsHost(const NetRace* race) { return race->m_host; }
// The start button's text id: 0x12f once the start / ready message was sent.
inline int ReadyText(const LobbyScreen* screen, int before) { return screen->readySent ? 0x12f : before; }
// fakematch: 2026-12-23 (iteration 321): one use each (they belong in NetSession, Player and MenuScreen; header wish).
inline int GhostMode(const NetSession* session) { return session->m_ghostMode; }
inline int Damage(const NetSession* session) { return session->m_damage; }
inline int Cars(const NetSession* session) { return session->m_cars; }
inline int Option4(const NetSession* session) { return session->m_option4; }
inline int IsJoined(const NetSession* session) { return session->m_joined; }
inline int CarIcon(const Player* player) { return player->nationality; }
inline int CarModel(const Player* player) { return player->carModel; }
inline int Selected(const LobbyScreen* screen) { return screen->m_selected; }

// FUNCTION: RALLYTROPHY 0x43b1d0
// 2026-12-23 (iteration 321): EXACT (4985 / 2422 -> 5003 / 0). Previous lines: commit 2339871e. In the order of the gain:
// (1) accessors for the session's, net race's, player's and screen's members (above): raw insdiff 728 -> 358 lines;
// (2) std::string itself instead of the C4_* stand-ins. The inliner's budget is 2 x the caller's nodes, shared among the call sites left, so
//     the call set (_Eos called or expanded, append called in row 1) depends on both. Replayed with inlsim.py: this many call sites need
//     2610 to 2623 nodes; the function has 2623 (one more and the cars row's `": "` expands _Eos);
// (3) the status switch reads GetStatus() into a local before `status = 0` (the original clears esi after the call), joined arm first;
// (4) ReadyText(): the id is ready before the 1.0 arguments are pushed, so the host / client Print tails no longer merge;
// (5) the title and button colours through SetColorObj, `selected ? :` as in the exact 0x43df70, m_game read each time (one symbol less:
//     the operand order of the 24 `lea [ptr + len]` of the string rows follows the symbol numbers).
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
// History: analysis/history/unk_43a390.md
void LobbyScreen::Draw(int noPresent)
{
    WrappedGlyphFont* big = m_game->rankText;
    WrappedGlyphFont* text = m_game->smallText;
    big->SetScale(g_screenScaleX, g_screenScaleY);
    float x0 = g_screenScaleX * 54.0f; // original: hoisted, rounded to float before x1 = half-width + x0
    float colA = g_screenScaleX * 88.0f, colB = g_screenScaleX * 345.0f, colC = g_screenScaleX * 630.0f, colD = g_screenScaleX * 880.0f, colE = g_screenScaleX * 920.0f;
    float rowTop = g_screenScaleY * 362.0f, lineH = g_screenScaleY * 32.0f, rowH = g_screenScaleY * 20.0f, rowBot = g_screenScaleY * 585.0f;
    float colF = g_screenScaleX * 450.0f;
    float rowY = g_screenScaleY * 210.0f;
    std::string line;
    m_game->UpdateVideo();
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->EnableLights(0);
        m_game->DrawVideo(0);
        text->SetColorObj(Color(g_menuTitleColor));
        text->scaleX = g_screenScaleX * 2.0f;
        text->scaleY = g_screenScaleY * 2.0f;
        text->Print(g_renderDevice, LL_TitleX * g_screenScaleX, LL_TitleY * g_screenScaleY, GetText(0x12d), 0, 1.0f, 1.0f);
        text->SetScale(g_screenScaleX, g_screenScaleY);
        BuildRects();
        Color white(0xffffffff);
        text->SetColorObj(white);
        text->Print(g_renderDevice, colA, rowTop, GetText(0x94), 0, 1.0f, 1.0f);
        text->Print(g_renderDevice, colB, rowTop, GetText(0x61), 0, 1.0f, 1.0f);
        text->Print(g_renderDevice, colC, rowTop, GetText(0x132), 0, 1.0f, 1.0f);
        text->Print(g_renderDevice, colE - text->GetWidth(GetText(0x131), 0), rowTop, GetText(0x131), 0, 1.0f,
                    1.0f);
        count = 0;
        if (g_netSession->GetStatus() == 1) {
            // Snapshot the players under the session lock.
            net->Lock();
            count = net->m_players.size();
            for (int i = 0; i < count; i++) {
                Player* p = net->m_players[i];
                LobbyEntry* out = &entries[i];
                strcpy(out->name, p->name);
                out->nationality = CarIcon(p);
                int st = p->state;
                out->state = st;
                out->ping = net->GetLatency(p);
                if (st == 2) {
                    out->carModel = CarModel(p);
                }
            }
            net->Unlock();
            big->SetColor(ColorArg(0xff000000));
            float ly = rowTop + lineH;
            big->scaleX = g_screenScaleX * 1.5f;
            big->scaleY = g_screenScaleY * 1.5f;
            for (int k = 0; k < count; k++) {
                LobbyEntry* e = &entries[k];
#if 0 // 2026-12-19 (iteration 273): the icon is the player-name screen's cell (Game::playerName.cells at Game + 0x14cc + 0x248 = 0x1714 =
      // 0xd3 * 0x1c; C4_Icon was a view of SpriteCell: sprite = texture, left / top / right / bottom = uv[0] / uv[1]). Old lines:
                C4_Icon* icon = &((C4_Icon*)DAT_0056b0c8)[e->unk20 + 0xd3];
                DAT_0056b0ac->vf35(icon->sprite);
#endif
                SpriteCell* icon = &g_game->playerName.cells[e->nationality];
                g_renderDevice->SetMaterial(icon->texture);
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
                float x1 = g_screenScaleX * icon->width * 0.5f;
                float hh = g_screenScaleY * icon->height * 0.5f; // original: rounded to a float slot before + ly
                pos[0].x = pos[3].x = x0;
                pos[0].y = pos[1].y = ly;
                pos[1].x = pos[2].x = x1 + x0;
                pos[2].y = pos[3].y = hh + ly;
                // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
                g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
                big->Print(g_renderDevice, colA, ly, e->name, 0, 1.0f, 1.0f);
                big->Printf(g_renderDevice, colD, ly, "%i", e->ping);
                // 2026-12-23 (iteration 318): the state text chosen per arm, as in the exact RaceMode::DrawPlayerStatus 0x488690
                // (`const char* s; if (...) s = GetText(..); else s = GetText(..);`): the original's push id / shared GetText
                // before the 1.0 arguments. Previous lines: commit 66df2da8.
                const char* state;
                if (e->state == 2) {
                    big->Print(g_renderDevice, colB, ly, GetText(e->carModel + 0x138), 0, 1.0f, 1.0f);
                    state = GetText(0x130);
                } else {
                    state = GetText(0x12f);
                }
                big->Print(g_renderDevice, colC, ly, state, 0, 1.0f, 1.0f);
                ly += lineH;
            }
            big->SetScale(g_screenScaleX, g_screenScaleY);
            // Session description, one "label: value" line per row.
            line = GetText(0x19);
            line += ": ";
            line += GetText(RallyInfo(g_netSession, 0) + 0xb4);
            big->Print(g_renderDevice, colF, rowY, line.c_str(), 0, 1.0f, 1.0f);
            float y = rowY + rowH;
            line = GetText(0x133);
            line += ": ";
            if (RallyInfo(g_netSession, 2)) {
                line += GetText(0x2a);
                line += " ";
            }
            line += GetText(g_rallyOptionTextIds[RallyInfo(g_netSession, 3)]);
            big->Print(g_renderDevice, colF, y, line.c_str(), 0, 1.0f, 1.0f);
            y += rowH;
            line = GetText(0x1a);
            line += ": ";
            char buf[32];
            itoa(RallyInfo(g_netSession, 1), buf, 10);
            line += buf;
            big->Print(g_renderDevice, colF, y, line.c_str(), 0, 1.0f, 1.0f);
            y += rowH;
            line = GetText(0x11a);
            line += ": ";
            line += GetText(g_ghostModeTextIds[GhostMode(g_netSession)]);
            big->Print(g_renderDevice, colF, y, line.c_str(), 0, 1.0f, 1.0f);
            y += rowH;
            line = GetText(0x119);
            line += ": ";
            line += GetText(g_damageTextIds[Damage(g_netSession)]);
            big->Print(g_renderDevice, colF, y, line.c_str(), 0, 1.0f, 1.0f);
            y += rowH;
            line = GetText(0x11c);
            line += ": ";
            line += GetText(g_carsTextIds[Cars(g_netSession)]);
            big->Print(g_renderDevice, colF, y, line.c_str(), 0, 1.0f, 1.0f);
            y += rowH;
            line = GetText(0x11b);
            line += ": ";
            line += g_kickoutTexts[Option4(g_netSession)];
            big->Print(g_renderDevice, colF, y, line.c_str(), 0, 1.0f, 1.0f);
        }

        // Connection status, centred.
        int connection = g_netSession->GetStatus();
        const char* status = 0;
        switch (connection) {
        case -1:
            status = GetText(0x121);
            break;
        case 0:
            status = GetText(0x120);
            break;
        case 1:
            if (IsJoined(g_netSession)) {
                if (!IsHost(net)) {
                    status = GetText(0x11e);
                } else {
                    status = GetText(0x11d);
                }
            } else {
                status = GetText(0x122);
            }
            break;
        }
        // 2026-12-22 (iteration 304): one local, updated in place, as in the original (previous lines: commit 9fb7134f).
        // 2026-12-23 (iteration 321): one expression (raw insdiff 261 -> 129 lines, measured, not traced). Previous lines: commit 2339871e.
        float x = g_screenScaleX * 512.0f - text->GetWidth(status, 0) * 0.5f;
        text->Print(g_renderDevice, x, rowBot, status, 0, 1.0f, 1.0f);

        // The three buttons.
        float bx = g_screenScaleX * 54.0f; // original: both read before FUN_00435b60, bx kept for all three rows
        float by = g_screenScaleY * 262.0f;
        // 2026-12-15 (iteration 241): was `((MenuGame*)DAT_0056b0c8)->DrawMenuFrame(1, 2, 1, 1, 0, -1.0f);` (DAT_0056b0c8 is the Game; the view cast is gone).
        g_game->DrawMenuFrame(1, 2, 1, 1, 0, -1.0f);
        for (int j = 0; j < 3; j++) {
            int selected = (j == Selected(this));
            Color col;
            col.value = selected ? g_menuSelectedColor : g_menuItemColor;
            text->SetColorObj(col);
            switch (j) {
            case 0:
                text->Print(g_renderDevice, bx, by, GetText(0x2c), 0, 1.0f, 1.0f);
                break;
            case 1:
                if (IsHost(net)) {
                    text->Print(g_renderDevice, bx, by, GetText(ReadyText(this, 0x7d)), 0, 1.0f, 1.0f);
                } else {
                    text->Print(g_renderDevice, bx, by, GetText(ReadyText(this, 0x17)), 0, 1.0f, 1.0f);
                }
                break;
            case 2:
                by = LL_BackY * g_screenScaleY;
                text->Print(g_renderDevice, bx, by, GetText(0x30), 0, 1.0f, 1.0f);
                break;
            }
            by += g_screenScaleY * 42.0f;
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        if (noPresent != 1) {
            g_renderDevice->Present();
        }
    }
    big->SetScale(g_screenScaleX, g_screenScaleY);
}

// FUNCTION: RALLYTROPHY 0x43c560
// SYMBOL: _$E26
typedef void Generated_43c560();

// FUNCTION: RALLYTROPHY 0x43c580
// SYMBOL: _$E25
typedef void Generated_43c580();
