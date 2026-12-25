// SlotMenu (0x44ea60-0x450edf): the eight-slot list screen. Map: analysis/range-44ea60.md; classes in
// include/slot_menu.h.
// Formerly src/unk_44ea60.cpp.
// Work groups: A (lifecycle, Setup, Run, BuildRects: prefix A_), B (RefreshSlots, DrawCaret, Draw), C (Frame: prefix C_),
// D (DrawField: prefix SMD_).
#include <string>
#include <stddef.h>
#include "nullstr.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "slot_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "hud_prims.h"
#include "game.h"
#include "input_state.h"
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
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e19d4..0x4e19f8). Previous lines: commit e4b59d99.
static const float A_TOP = 262.0f;       // first row (0x4e19d4)
static const float A_PITCH = 42.0f;      // row pitch (0x4e19d8)
static const float A_TITLEX = 54.0f;     // Slot3 header text x (its own constant at 0x4e19dc)
static const float A_TITLEY = 142.0f;    // Slot3 header text y (0x4e19e0)
static const float A_BACKY = 610.0f;     // back text y (0x4e19e4)
static const float A_LEFT = 54.0f;       // title and back text x (0x4e19e8)
static const float A_COLX = 485.0f;      // slot column x (0x4e19ec)
static const float DF_COLX = 485.0f;    // the record text's column x, a constant of its own beside the slots' (iteration 345) (0x4e19f0)
static const float DF_RIGHT = 908.0f;    // right-aligned record text x (0x4e19f4)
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
// 2026-12-24 (iteration 341): C_Device was the RenderDevice (m_textInput, m_charCount). Previous lines: commit 14e29c31.
// The game object's confirmation dialog (0x436250), and the profile object at +0x2dcc.
// 2026-12-15 (iteration 204): C_Game is gone: Game::FUN_00436250 (include/unk_4303e0.h); the old text follows.
// class C_Game : public MenuGame {
// public:
//     int FUN_00436250(MenuScreen* screen);
// };
// 2026-12-24 (iteration 340): C_Profile was the SaveGame (include/unk_44d260.h). Previous lines: commit a8c87605.
// The mouse-warp temporary: inline constructor and empty destructor (see FA2_Point in replay_menu.cpp).
struct C_WarpPoint {
    C_WarpPoint(float px, float py)
    {
        x = px;
        y = py;
    }
    ~C_WarpPoint() {}
    float x, y;
};

// 2026-12-24 (iteration 340): the std::string stand-in C_Str (hand-expanded assign, erase, resize and append) is gone: std::string with the
// accessors of include/input_state.h gives the original's calls. Previous lines: commit 1742f9c1.
// File-local view of the Game object (DAT_0056b0c8) at the heap object pointer +0x2dcc (Game::save in game.h
// is an untyped GameSave there; this module sees it as the profile / slot store).
// The pointer at Game+0x2dcc (MenuGame::save, a SaveGame in the header) is the profile / slot store here.
#ifdef RT_LAYOUT_CHECKS
typedef char AssertMenuGameSave[offsetof(MenuGame, save) == 0x2dcc ? 1 : -1];
#endif

// FUNCTION: RALLYTROPHY 0x44ed90
// 2026-12-22 (iteration 302): exact with `len = n; ptr[len]` in EosInline (gone since 2026-12-24 with the stand-in).
// original: FUN_0044ed90
// History: analysis/history/slot_menu.md
int SlotMenu::Frame()
{
    Vec2 mouse;
    int done = 0;
    std::string saved;
    std::string unused;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    clock = timeGetTime();
    editing = 0;
    g_keyboardInput->ClearKeys();
    int first = 1;
    m_selected = 0;
    RefreshSlots();
    g_renderDevice->m_textInput = 1;
    g_renderDevice->FlushChars();
    int wait = 0;
    while (PumpMessages(wait) && !done) {
        int hit;
        m_game->Update();
        mouse = GetMouseCursor();
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            SetLeftPressed(0);
            SetRightPressed(0);
            hit = HitTest(mouse, 0, 9);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (!g_renderDevice->m_active) { // 2026-12-24 (iteration 344): was `== 0`, tuned while `allowed` below was a literal
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        int dir = 0;
        if (GetKeyPressed(VK_ESCAPE)) {
            if (m_selected <= 1) {
                done = 1;
                continue;
            }
            if (editing == 0) {
                m_selected = 0;
                dir = 1;
            } else {
                editing = 0;
                labels[m_selected].text = saved;
            }
        } else if (GetKeyPressed(VK_RETURN)) {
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
                    if (labels[m_selected].GetText().length() > 0) {
                        int ok = 0;
                        if (records[m_selected - 2].kind > 0) {
                            ok = m_game->RunConfirmDialog(this);
                        } else {
                            ok = 1;
                        }
                        if (ok) {
                            strcpy(records[m_selected - 2].name, labels[m_selected].GetText().c_str());
                            m_game->GetSave()->SetName(records[m_selected - 2].name);
                            m_game->GetSave()->SaveSlot(m_selected - 2);
                            RefreshSlots();
                            editing = 0;
                        } else {
                            editing = 0;
                            labels[m_selected].text = saved;
                        }
                    }
                } else {
                    editing = 1;
                    saved = labels[m_selected].GetText();
                    if (records[m_selected - 2].kind == 0) {
                        labels[m_selected].text.resize(0);
                    }
                }
            }
        }
        if (GetKeyPressed(VK_DOWN)) {
            dir++;
        } else if (GetKeyPressed(VK_UP)) {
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
        if (GetLeftPressed()) {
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
                    if (labels[m_selected].GetText().length() > 0) {
                        int ok = 0;
                        if (records[m_selected - 2].kind > 0) {
                            ok = m_game->RunConfirmDialog(this);
                        } else {
                            ok = 1;
                        }
                        if (ok) {
                            strcpy(records[m_selected - 2].name, labels[m_selected].GetText().c_str());
                            m_game->GetSave()->SaveSlot(hit - 2);
                            RefreshSlots();
                            editing = 0;
                        } else {
                            editing = 0;
                            labels[m_selected].text = saved;
                        }
                    }
                } else {
                    editing = 1;
                    saved = labels[m_selected].GetText();
                    if (records[m_selected - 2].kind == 0) {
                        labels[m_selected].text.resize(0);
                    }
                }
            }
        }
        if (editing && g_renderDevice->m_charCount > 0) {
            char c = g_renderDevice->ReadChar();
            if (c == 8) {
                int n = (int)labels[m_selected].GetText().length() - 1;
                if (n >= 0) {
                    labels[m_selected].text.resize(n);
                }
            }
            // 2026-12-24 (iteration 344): 0x4e19f8, in .rdata: a constant array, as in RaceMode (src/unk_4856e0.cpp). Previous lines: commit ae1c7ca7.
            static const char allowed[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ\305\304\326abcdefghijklmnopqrstuvwxyz\345\344\366\334\374"
                                          "0123456789!%&/()=-+* ";
            for (unsigned i = 0; i < strlen(allowed); i++) {
                if (allowed[i] == c) {
                    // fakematch: 2026-12-24 (iteration 345): `.text` here but GetText() in the same expression above: exactly one of the two sites may be the
                    // accessor (`.text` at both: 3384 of 3386 bytes, GetText() at both: 3281; the inline budget). The original's own spelling is not known.
                    if (labels[m_selected].text.length() == 0x16) {
                        labels[m_selected].text.resize(0x15);
                    }
                    labels[m_selected].text += c;
                }
            }
        }
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
        Slot3(0);
#endif
        Draw(0);
        g_keyboardInput->ClearKeys();
        SetLeftPressed(0);
        SetRightPressed(0);
    }
    g_renderDevice->SetTextInput(0);
    int r = m_selected;
    if (done || GetQuitRequested()) {
        r = -1;
        m_game->Play(2);
    }
    SetLeftPressed(0);
    SetRightPressed(0);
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
    Vec2 a;
    Vec2 b;
    top = A_TOP - 20.0f;
    b.x = 420.0f + A_LEFT;
    a.x = A_LEFT;
    a.y = top;
    b.y = A_PITCH + top;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    b.x = A_LEFT + 200.0f;
    a.x = A_LEFT;
    a.y = A_BACKY - 10.0f;
    b.y = A_BACKY + A_PITCH;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    for (int i = 0; i < 8; i++) {
        b.x = 430.0f + A_COLX;
        a.x = A_COLX;
        a.y = i * A_PITCH + top;
        b.y = (i + 1) * A_PITCH + top;
        rect = new UIRect(a, b);
        m_items.push_back(rect);
    }
}

// 2026-12-24 (iteration 340): SMD_Str (a std::string stand-in) is retired: std::string, exact with the accessors of the record and SetColorObj as inline sites. Previous lines: commit 1a8123d8.

// original: FUN_0044fd30
// FUNCTION: RALLYTROPHY 0x44fd30
// History: analysis/history/slot_menu.md
void SlotMenu::DrawField(int k)
{
    WrappedGlyphFont* text = m_game->rankText;
    std::string left;
    std::string right;
    Color color(TextColors::item.value);
    float x = DF_COLX * g_screenScaleX;
    float y = g_screenScaleY * 598.0f;
    char buf[0x20];
    char dateBuf[0x20];
    if (records[k].kind == 1) {
        left = GetText(0x9a);
        left += ": ";
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        x = DF_RIGHT * g_screenScaleX - text->GetWidth(records[k].text, 0);
        text->Print(g_renderDevice, x, y, records[k].text, 0, 1.0f, 1.0f);
    } else if (records[k].kind == 0) {
        return;
    } else {
        left = GetText(0x96);
        left += ": ";
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        itoa(records[k].kind, buf, 10);
        left = buf;
        x = DF_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = g_screenScaleY * 18.0f + y;
    x = DF_COLX * g_screenScaleX;
    left = GetText(0x9f);
    left += ": ";
    text->SetColorObj(color);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    left = GetText(0xb4 + records[k].GetRally());
    left += " ";
    left += GetText(0x1b);
    left += " ";
    int v = records[k].GetStage();
    if (g_race.arcadeMode) {
        v -= m_game->trackSelect.GetFirstArcadeStage(records[k].GetRally());
    }
    itoa(v, buf, 10);
    left += buf;
    x = DF_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    if (records[k].kind == 1) {
        y = g_screenScaleY * 18.0f + y;
        x = DF_COLX * g_screenScaleX;
        left = GetText(0xa0);
        left += ": ";
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        if (records[k].GetPlace() > 0) {
            itoa(records[k].GetPlace(), buf, 10);
            left = buf;
        } else {
            left = "-";
        }
        x = DF_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        y = g_screenScaleY * 18.0f + y;
        x = DF_COLX * g_screenScaleX;
        left = GetText(0xa1);
        left += ": ";
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        if (records[k].GetRank() > 0) {
            itoa(records[k].GetRank(), buf, 10);
            left = buf;
        } else {
            left = "-";
        }
        x = DF_RIGHT * g_screenScaleX - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = g_screenScaleY * 18.0f + y;
    x = DF_COLX * g_screenScaleX;
    left = GetText(0x171);
    left += ": ";
    text->SetColorObj(color);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    GetDateFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    right = dateBuf;
    GetTimeFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    right += " / ";
    right += dateBuf;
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
    Vec2 uv[4];
    Vec2 pos[4];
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
    device->SetMaterial((Sprite*)material);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)device)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    device->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
}

// 2026-12-14 (iteration 187, reloccheck): the title x is its own 54.0 constant (A_TITLEX, 0x4e19dc), not A_LEFT.
// FUNCTION: RALLYTROPHY 0x450be0
// original: FUN_00450be0 (vtable slot 3, Draw)
// The caret's skip is `goto next` (label at body end), not `continue`: keeps i in ebp; caret uses the `ly` local.
// Title position goes through named constants (A_LEFT, A_TITLEY): the original loads the constant before the scale.
// History: analysis/history/slot_menu.md
// 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1) (previous line `void SlotMenu::Slot3(int skipPresent)`: commit bf7c959).
void SlotMenu::Draw(int skipPresent)
{
    MenuGame* game = m_game;
    WrappedGlyphFont* text = game->smallText;
    game->UpdateVideo();
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->EnableLights(0);
        game->DrawVideo(0);
        text->SetColorObj(Color(TextColors::title.value));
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
            col.value = selected ? TextColors::selected.value : TextColors::item.value;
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
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x450ed0
// SYMBOL: _$E33

// The linker folded this copy with RaceOptionsMenu::Release 0x43ff80 (2026-12-24, iteration 340).
void SlotMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}
