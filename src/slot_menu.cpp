// SlotMenu (0x44ea60-0x450edf): the eight-slot list screen. Map: analysis/range-44ea60.md; classes in
// include/slot_menu.h.
// Work groups: A (lifecycle, Setup, Run, BuildRects: prefix A_), B (RefreshSlots, DrawCaret, Draw), C (Frame: prefix C_),
// D (DrawField: prefix SMD_).
#include <string>
#include <stddef.h>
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

// Layout constants of the 1024x768 design space (kept as named constants: the original does not fold them).
// In the order the original has them in .rdata (0x4e19d4..0x4e19f8).
static const float kFirstRowY = 262.0f;       // first row (0x4e19d4)
static const float kRowStep = 42.0f;      // row pitch (0x4e19d8)
static const float kTitleX = 54.0f;     // header text x (its own constant at 0x4e19dc)
static const float kTitleY = 142.0f;    // header text y (0x4e19e0)
static const float kBackY = 610.0f;     // back text y (0x4e19e4)
static const float kTextX = 54.0f;       // title and back text x (0x4e19e8)
static const float kSlotX = 485.0f;      // slot column x (0x4e19ec)
static const float kRecordX = 485.0f;    // the record text's column x, a constant of its own beside the slots' (0x4e19f0)
static const float kRecordRight = 908.0f;    // right-aligned record text x (0x4e19f4)
static const float kSlotY = 260.0f;      // slot rows y
// The pooled literals 20.0 (0x4e1654, margin), 420.0 (0x4e16a0, title width), 200.0 (0x4e1648, back width), 430.0 (0x4e169c, slot
// width) and 10.0 (0x4e1330, back margin) are written as literals where used.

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
void SlotMenu::Setup(Game* game)
{
    if (m_state) {
        return;
    }
    m_game = game;
    m_state = 1;
    float x = kTextX * g_screenScale.x;
    float y = kFirstRowY * g_screenScale.y;
    labels[0].text = GetText(0x170);
    labels[0].x = x;
    labels[0].y = y;
    y = kBackY * g_screenScale.y;
    labels[1].text = GetText(0x18);
    labels[1].x = x;
    labels[1].y = y;
    float sx = kSlotX * g_screenScale.x;
    float sy = g_screenScale.y * 260.0f; // literal preserves target global/constant operand order
    float step = kRowStep * g_screenScale.y;
    for (int i = 2; i < 10; i++) {
        labels[i].x = sx;
        labels[i].y = sy;
        sy += step;
    }
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x44ed70
int SlotMenu::Run(Game* game)
{
    Setup(game);
    return Frame();
}

// ---- Group C: Frame ----
// The pointer at Game+0x2dcc (Game::save, an untyped GameSave in game.h) is the profile / slot store here.
#ifdef RT_LAYOUT_CHECKS
typedef char AssertMenuGameSave[offsetof(Game, save) == 0x2dcc ? 1 : -1];
#endif

// FUNCTION: RALLYTROPHY 0x44ed90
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
        if (!g_renderDevice->m_active) {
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
                g_mouseInput->SetPosition(&Vec2(cx * sx, cy * sy));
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
                    saved = labels[m_selected].text;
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
            g_mouseInput->SetPosition(&Vec2(cx * sx, cy * sy));
        }
        if (GetLeftPressed()) {
            if (m_items[1]->Contains(*g_mouseInput->GetPosition())) {
                done = 1;
                continue;
            }
            if (m_items[0]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                m_selected = 2;
                float cx = m_items[2]->GetTopLeft().x +
                           (m_items[2]->GetBottomRight().x - m_items[2]->GetTopLeft().x) * 0.5f;
                float cy = m_items[2]->GetTopLeft().y +
                           (m_items[2]->GetBottomRight().y - m_items[2]->GetTopLeft().y) * 0.5f;
                g_mouseInput->SetPosition(&Vec2(cx * sx, cy * sy));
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
                    saved = labels[m_selected].text;
                    if (records[m_selected - 2].kind == 0) {
                        labels[m_selected].text.resize(0);
                    }
                }
            }
        }
        if (editing && g_renderDevice->m_charCount > 0) {
            char c = g_renderDevice->ReadChar();
            if (c == 8) {
                int n = (int)labels[m_selected].text.length() - 1;
                if (n >= 0) {
                    labels[m_selected].text.resize(n);
                }
            }
            // 0x4e19f8 is in .rdata: a constant array, as in RaceMode (src/race_mode.cpp).
            static const char allowed[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ\305\304\326abcdefghijklmnopqrstuvwxyz\345\344\366\334\374"
                                          "0123456789!%&/()=-+* ";
            for (unsigned i = 0; i < strlen(allowed); i++) {
                if (allowed[i] == c) {
                    if (labels[m_selected].text.length() == 0x16) {
                        labels[m_selected].text.resize(0x15);
                    }
                    labels[m_selected].text += c;
                }
            }
        }
        Draw(0);
        g_keyboardInput->ClearKeys();
        SetLeftPressed(0);
        SetRightPressed(0);
    }
    g_renderDevice->m_textInput = 0;
    int r = m_selected;
    if (done || g_quitRequested) {
        r = -1;
        m_game->Play(2);
    }
    SetLeftPressed(0);
    SetRightPressed(0);
    g_keyboardInput->ClearKeys();
    return r;
}

// original: FUN_0044fad0 (thiscall; creates the ten hit rectangles)
// Right edges are width + left (the original's fld/fadd operand order); the back rect uses the pooled literal 200.0 (0x4e1648).
// FUNCTION: RALLYTROPHY 0x44fad0
void SlotMenu::BuildRects()
{
    float top;
    UIRect* rect;
    Vec2 a;
    Vec2 b;
    top = kFirstRowY - 20.0f;
    b.x = 420.0f + kTextX;
    a.x = kTextX;
    a.y = top;
    b.y = kRowStep + top;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    b.x = kTextX + 200.0f;
    a.x = kTextX;
    a.y = kBackY - 10.0f;
    b.y = kBackY + kRowStep;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    for (int i = 0; i < 8; i++) {
        b.x = 430.0f + kSlotX;
        a.x = kSlotX;
        a.y = i * kRowStep + top;
        b.y = (i + 1) * kRowStep + top;
        rect = new UIRect(a, b);
        m_items.push_back(rect);
    }
}

// original: FUN_0044fd30
// FUNCTION: RALLYTROPHY 0x44fd30
// History: analysis/history/slot_menu.md
void SlotMenu::DrawField(int k)
{
    WrappedGlyphFont* text = m_game->rankText;
    std::string left;
    std::string right;
    Color color(TextColors::item.value);
    float x = kRecordX * g_screenScale.x;
    float y = g_screenScale.y * 598.0f;
    char buf[0x20];
    char dateBuf[0x20];
    if (records[k].kind == 1) {
        left = GetText(0x9a);
        left += ": ";
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        x = kRecordRight * g_screenScale.x - text->GetWidth(records[k].text, 0);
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
        x = kRecordRight * g_screenScale.x - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = g_screenScale.y * 18.0f + y;
    x = kRecordX * g_screenScale.x;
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
    x = kRecordRight * g_screenScale.x - text->GetWidth(left.c_str(), 0);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    if (records[k].kind == 1) {
        y = g_screenScale.y * 18.0f + y;
        x = kRecordX * g_screenScale.x;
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
        x = kRecordRight * g_screenScale.x - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
        y = g_screenScale.y * 18.0f + y;
        x = kRecordX * g_screenScale.x;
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
        x = kRecordRight * g_screenScale.x - text->GetWidth(left.c_str(), 0);
        text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = g_screenScale.y * 18.0f + y;
    x = kRecordX * g_screenScale.x;
    left = GetText(0x171);
    left += ": ";
    text->SetColorObj(color);
    text->Print(g_renderDevice, x, y, left.c_str(), 0, 1.0f, 1.0f);
    GetDateFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    right = dateBuf;
    GetTimeFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    right += " / ";
    right += dateBuf;
    x = kRecordRight * g_screenScale.x - text->GetWidth(right.c_str(), 0);
    text->Print(g_renderDevice, x, y, right.c_str(), 0, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x450920
void SlotMenu::RefreshSlots()
{
    for (int i = 0; i < 8; i++) {
        m_game->save->GetSlotInfo(i, &records[i]);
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
    pos[2].x = pos[1].x = g_screenScale.x * 12.0f + x;
    pos[1].y = y;
    pos[3].y = pos[2].y = g_screenScale.y * 24.0f + y;
    pos[3].x = x;
    device->SetMaterial((Sprite*)material);
    device->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x450be0
// original: FUN_00450be0 (vtable slot 3, Draw)
// The caret's skip is `goto next` (label at body end), not `continue`: keeps i in ebp; caret uses the `ly` local.
// Title position goes through named constants (the title x has its own, kTitleX at 0x4e19dc): the original loads the
// constant before the scale.
// History: analysis/history/slot_menu.md
// MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit
// draws the screen under its box with 1).
void SlotMenu::Draw(int skipPresent)
{
    Game* game = m_game;
    WrappedGlyphFont* text = game->smallText;
    game->UpdateVideo();
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->EnableLights(0);
        game->DrawVideo(0);
        text->SetColorObj(Color(TextColors::title.value));
        text->scaleX = g_screenScale.x * 2.0f;
        text->scaleY = g_screenScale.y * 2.0f;
        text->Print(g_renderDevice, kTitleX * g_screenScale.x, kTitleY * g_screenScale.y, GetText(0x16f), 0, 1.0f, 1.0f);
        text->SetScale(g_screenScale.x, g_screenScale.y);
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
        g_game->DrawMenuFrame(1, 1, 1, 1, 1, -1.0f);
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

// The linker folded this copy with RaceOptionsMenu::Release 0x43ff80.
void SlotMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}
