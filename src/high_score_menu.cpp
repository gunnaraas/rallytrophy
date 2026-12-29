// HighScoreMenu (0x42c2b0-0x42e92f): the screen embedded in the Game object at +0x1e9c. Map: analysis/range-4266c0.md
// module 4; class in include/high_score_menu.h.
#include <string>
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
#include "high_score_menu.h"
#include "game.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "mouse_cursor.h"
#include "input_state.h"
#include "debug_log.h"

// `text = GetText(id)` has the original's calls (the first four _Eos out of line, the last three inline) with six inline calls after
// the last text: the two Sprite::SetColor, the two TrackSelectMenu accessors and these two (inferred, the names are ours).
// fakematch: 2026-12-25 (iteration 361, untagged until now): both helpers are ours and used once, for the count of inline calls; without either 721 bytes of Setup differ.
static inline void UploadTexture(Texture* texture) { texture->Upload(g_renderDevice); }
static inline Sprite* GetFlagSprite(Game* game) { return game->flags; }
// Layout constants (the original reads each as a separate .rdata object: fld const; fmul scale).
// The constants of this file in the order the original has them in .rdata (0x4e15cc..0x4e1630).
static const float kRowStep = 42.0f;         // 0x4e15cc
static const float kRankingRowStep = 32.0f;   // 0x004e15d0
static const float kBackY = 684.0f;       // 0x4e15d4
static const float kTitleX = 54.0f;       // 0x4e15d8
static const float kTitleY = 136.0f;      // 0x4e15dc
static const float kTextX = 54.0f;        // 0x4e15e0
static const float kBoxX = 212.0f;  // 0x4e15e4
static const float kRankX = 227.0f;   // 0x004e15e8
static const float kFlagX = 243.0f;   // 0x004e15ec
static const float kHeadingX = 247.0f;   // 0x004e15f0
static const float kCarX = 516.0f;  // 0x4e15f4
static const float kRankingTitleX = 613.0f;   // 0x004e15f8
static const float kTimeX = 723.0f;  // 0x4e15fc
static const float kDateX = 875.0f;  // 0x4e1600
static const float kNameX = 277.0f;  // 0x4e1604
static const float kValueX = 300.0f;      // 0x4e1608
static const float kToggleX = 250.0f;     // 0x4e160c
static const float kFirstRowY = 166.0f;    // 0x4e1610
static const float kBoxY = 251.0f;  // 0x4e1614
static const float kRankingFirstRowY = 366.0f;   // 0x004e1618
static const float kHeadingY = 333.0f;   // 0x004e161c
static const float kRallyTitleY = 261.0f;   // 0x004e1620
static const float kStageTitleY = 293.0f;   // 0x004e1624
static const float kValueWidth = 270.0f;      // 0x4e1628
static const float kToggleWidth = 320.0f;     // 0x4e162c

int g_rowValueTextIds[3] = {9, 10, 11};  // 0x4f7548: text ids of the value row's first three entries (index stage - 1)



// Car index per value 1..22 of the menu's car filter (the same order as g_carOrder in src/car_select_menu.cpp).
int g_carByRankingFilter[22] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 14, 15, 16, 17, 10, 11, 18, 19, 20, 21};  // 0x4f7554

// The layout constants stay variables (the original does not fold sums like 212 + 1024).
// Screen-layout constants the original reads from .rdata (not literals), scaled by the screen size.
// Constants of this file (0x4e15e4, 0x4e1614); the size 1024 x 512 reads the program's shared literals.
// 73.0f (0x4e165c) and 64.0f (0x4e1658) are pooled float literals in the original: written as the literals.

// FUNCTION: RALLYTROPHY 0x42c2b0
HighScoreMenu::HighScoreMenu()
{
    m_selected = 0;
    m_state = 0;
    unk124 = 0;
    carFilter = 0;
    rally = 1;
    rallyStage = 1;
    arcadeStage = 1;
    stage = 1;
}

// FUNCTION: RALLYTROPHY 0x42c360
// SYMBOL: ??_GHighScoreMenu@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x42c380
HighScoreMenu::~HighScoreMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x42c400
void HighScoreMenu::Setup(Game* game)
{
    if (m_state) {
        return;
    }
    mode = 0;
    m_game = game;
    m_state = 1;
    float x = g_screenScale.x * 54.0f;
    float y = kFirstRowY * g_screenScale.y;
    items[0].SetText(GetText(0xb1));
    items[0].x = x;
    items[0].y = y;
    x = g_screenScale.x * 54.0f;
    y += kRowStep * g_screenScale.y;
    items[1].SetText(GetText(0x29));
    items[1].x = x;
    items[1].y = y;
    y += kRowStep * g_screenScale.y;
    items[2].SetText(GetText(0x1b));
    items[2].x = x;
    items[2].y = y;
    y += kRowStep * g_screenScale.y;
    items[3].SetText(GetText(0x61));
    items[3].x = x;
    items[3].y = y;
    y = kBackY * g_screenScale.y;
    items[4].SetText(GetText(0x18));
    items[4].x = x;
    items[4].y = y;
    modeTexts[0].SetText(GetText(0x35));
    modeTexts[1].SetText(GetText(0x2a));
    box = new Sprite();
    box->texture = new Texture("data/menu/highscorebox.tga", 0x841, 0);
    UploadTexture(box->texture);
    box->flags = 2;
    box->materialSources = 0xf;
    Sprite::SetColor(box->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    box->srcBlend = 5;
    Sprite::SetColor(box->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    box->destBlend = 6;
    box->alphaOp = 2;
    flags = GetFlagSprite(m_game);
    for (int i = 0; i < 5; i++) {
        numExpert[i] = m_game->trackSelect.GetNumExpert(i + 1);
        numArcade[i] = m_game->trackSelect.GetNumArcade(i + 1);
    }
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x42c860
void HighScoreMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        if (box) {
            delete box->texture;
            delete box;
        }
        box = 0;
        DeleteItemRects();
    }
}

// FUNCTION: RALLYTROPHY 0x42c8c0
void HighScoreMenu::Run(Game* game)
{
    Setup(game);
    Frame();
}

// FUNCTION: RALLYTROPHY 0x42c8e0
// The menu loop. Rows: 0 mode, 1 rally, 2 stage, 3 car filter, 4 "Back". It ends with Escape, "Back" or a quit request, so
// it always returns -1. Title colour goes through the inline SetColorObj(Color(...)) setter.
// History: analysis/history/high_score_menu.md
// All three clamps are written out.
int HighScoreMenu::Frame()
{
    Vec2 mouse;
    int done = 0;
    std::string str;
    char buf[32];
    DEBUG_LOG("loadmenu");
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    float s = g_renderDevice->GetWidth() * 0.0009765625f;
    g_keyboardInput->ClearKeys();
    WrappedGlyphFont* text = m_game->smallText;
    int first = 1;
    int wait = 0;
    while (PumpMessages(wait) && !done) {
        m_game->Update();
        mouse = GetMouseCursor();
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            int hit = HitTest(mouse, 0, 3);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        int dx = 0;
        int dy = 0;
        if (GetKeyPressed(VK_ESCAPE)) {
            done = 1;
            continue;
        }
        if (GetKeyPressed(VK_RETURN) && m_selected == 4) {
            done = 1;
            continue;
        }
        if (GetKeyPressed(VK_DOWN)) {
            dy = 1;
        } else if (GetKeyPressed(VK_UP)) {
            dy = -1;
        }
        if (GetKeyPressed(VK_RIGHT)) {
            dx = 1;
        } else if (GetKeyPressed(VK_LEFT)) {
            dx = -1;
        }
        m_selected += dy;
        if (dy) {
            m_game->Play(0);
        }
        if (m_selected < 0) {
            m_selected = 4;
        } else if (m_selected >= 5) {
            m_selected = 0;
        }
        if (dy) {
            float cx = m_items[m_selected]->GetTopLeft().x +
                       (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f;
            float cy = m_items[m_selected]->GetTopLeft().y +
                       (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f;
            SetCursorPos((int)(cx * g_screenScale.x), (int)(cy * g_screenScale.y));
        }
        int hit = HitTest(mouse, 0, 4);
        if (hit != -1 && !dy) {
            if (m_selected != hit) {
                m_game->Play(0);
            }
            m_selected = hit;
        }
        if (GetLeftPressed()) {
            Vec2 click = GetMouseCursor();
            m_items[6]->Contains(*g_mouseInput->GetPosition());
            m_items[7]->Contains(*g_mouseInput->GetPosition());
            if (m_items[4]->Contains(*g_mouseInput->GetPosition())) {
                done = 1;
                continue;
            }
            if (m_items[5]->Contains(*g_mouseInput->GetPosition())) {
                dx++;
            }
            if (m_items[6]->Contains(*g_mouseInput->GetPosition()) ||
                m_items[7]->Contains(*g_mouseInput->GetPosition())) {
                dx--;
            }
        }
        if (dx) {
            switch (m_selected) {
            case 0:
                if (mode) {
                    arcadeStage = stage;
                } else {
                    rallyStage = stage;
                }
                AdjustValue(&mode, dx, 0, 1);
                if (mode) {
                    stage = arcadeStage;
                    // As in the original: the limit is numExpert + 3 here, although this is the arcade mode.
                    if (numExpert[rally - 1] + 3 < stage) {
                        stage = numExpert[rally - 1] + 3;
                    }
                } else {
                    stage = rallyStage;
                }
                break;
            case 1:
                AdjustValue(&rally, dx, 1, 5);
                if (!mode) {
                    if (numExpert[rally - 1] + 3 < stage) {
                        stage = numExpert[rally - 1] + 3;
                    }
                } else {
                    if (numArcade[rally - 1] < stage) {
                        stage = numArcade[rally - 1];
                    }
                }
                break;
            case 2:
                if (!mode) {
                    AdjustValue(&stage, dx, 1, numExpert[rally - 1] + 3);
                } else {
                    AdjustValue(&stage, dx, 1, numArcade[rally - 1]);
                }
                break;
            case 3:
                AdjustValue(&carFilter, dx, 0, 22);
                break;
            }
        }
        m_game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->EnableLights(0);
            m_game->DrawVideo(0);
            text->SetColorObj(Color(TextColors::title.value));
            text->scaleX = g_screenScale.x * 2.0f;
            text->scaleY = g_screenScale.y * 2.0f;
            text->Print(g_renderDevice, kTitleX * g_screenScale.x, kTitleY * g_screenScale.y, GetText(0x2d), 0,
                        1.0f, 1.0f);
            text->SetScale(g_screenScale.x, g_screenScale.y);
            DrawRanking();
            for (int i = 0; i < 5; i++) {
                int selected = (i == m_selected);
                Color col;
                col.value = selected ? TextColors::selected.value : TextColors::item.value;
                float y = items[i].y;
                float x = items[i].x;
                text->SetColorObj(col);
                text->Print(g_renderDevice, x, y, items[i].text.c_str(), 0, 1.0f, 1.0f);
                switch (i) {
                case 0:
                    x = kToggleX * s;
                    DrawToggle(text, modeTexts, x, y, kToggleWidth * g_screenScale.x, selected, mode, 0, 1);
                    break;
                case 1:
                    x = kValueX * s;
                    _itoa(rally, buf, 10);
                    str = buf;
                    str += "/";
                    _itoa(5, buf, 10);
                    str += buf;
                    DrawSelector(text, &str, x, y, kValueWidth * g_screenScale.x, selected, rally, 1, 5);
                    break;
                case 2:
                    x = kValueX * s;
                    if (!mode) {
                        if (stage <= 3) {
                            str = GetText(g_rowValueTextIds[stage - 1]);
                        } else {
                            _itoa(stage - 3, buf, 10);
                            str = buf;
                        }
                    } else {
                        _itoa(stage, buf, 10);
                        str = buf;
                    }
                    DrawSelector(text, &str, x, y, kValueWidth * g_screenScale.x, selected, stage, 1,
                                 !mode ? numExpert[rally - 1] + 3 : numArcade[rally - 1]);
                    break;
                case 3:
                    x = kValueX * s;
                    if (!carFilter) {
                        str = GetText(0x26);
                    } else {
                        _itoa(carFilter, buf, 10);
                        str = buf;
                    }
                    DrawSelector(text, &str, x, y, kValueWidth * g_screenScale.x, selected, carFilter, 0, 22);
                    break;
                }
            }
            g_game->DrawMenuFrameLong(-1, 4, 0, 1, 1, 678.0f);
            DrawCursor(mouse);
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
    }
    int r = m_selected;
    if (mode) {
        arcadeStage = stage;
    } else {
        rallyStage = stage;
    }
    if (done || GetQuitRequested()) {
        r = -1;
        m_game->Play(2);
    }
    return r;
}

#define H4c_w 720.0f       // 0x4e1650
// 300.0f (0x4e1608) is kValueX: one static serves both functions.
#define H4c_btn 42.0f      // 0x4e1640
// 200.0f, 10.0f, 3.0f, 4.0f, 20.0f and 8.0f are pooled float literals in the original (0x4e1648, 0x4e1330, 0x4e13dc, 0x4e164c,
// 0x4e1654, 0x4e1644): written as the literals.

// All eight rectangles are added with insert(end(), rect), which has one more inline call site than push_back.
// Hit rectangles: 0..3 the value rows, 4 "Back", 5 the right arrows, 6 the left arrows of rows 1..3, 7 the left arrow of row 0.
// FUNCTION: RALLYTROPHY 0x42d710
// The `items` reference is taken after the first new.
// History: analysis/history/high_score_menu.md
void HighScoreMenu::BuildRects()
{
    Vec2 a;
    Vec2 b;
    UIRect* rect;
    float top = kFirstRowY - 20.0f;
    b.x = H4c_w + kTextX;
    a.x = kTextX;
    a.y = top;
    b.y = kRowStep + top;
    rect = new UIRect(a, b);
    std::vector<UIRect*>& items = m_items;
    items.insert(items.end(), rect);
    b.x = H4c_w + kTextX;
    a.x = kTextX;
    a.y = kRowStep + top;
    b.y = kRowStep + kRowStep + top;
    rect = new UIRect(a, b);
    items.insert(items.end(), rect);
    b.x = H4c_w + kTextX;
    a.x = kTextX;
    a.y = kRowStep + kRowStep + top;
    b.y = kRowStep * 3.0f + top;
    rect = new UIRect(a, b);
    items.insert(items.end(), rect);
    b.x = H4c_w + kTextX;
    a.x = kTextX;
    a.y = kRowStep * 3.0f + top;
    b.y = kRowStep * 4.0f + top;
    rect = new UIRect(a, b);
    items.insert(items.end(), rect);
    b.x = kTextX + 200.0f;
    a.x = kTextX;
    a.y = kBackY - 10.0f;
    b.y = kBackY + kRowStep;
    rect = new UIRect(a, b);
    items.insert(items.end(), rect);
    a.x = 554.0f;
    b.x = 596.0f;
    a.y = 150.0f;
    b.y = 329.0f;
    rect = new UIRect(a, b);
    items.insert(items.end(), rect);
    b.x = (a.x = kValueX - 8.0f) + H4c_btn;
    a.y = kRowStep + top;
    b.y = kRowStep * 4.0f + top;
    rect = new UIRect(a, b);
    items.insert(items.end(), rect);
    b.y = kRowStep + top;
    a.x = 242.0f;
    b.x = 284.0f;
    a.y = top;
    rect = new UIRect(a, b);
    items.insert(items.end(), rect);
}

// Draws the box, the headings and the ten best entries of the chosen rally, stage and car.
// FUNCTION: RALLYTROPHY 0x42ddc0
// History: analysis/history/high_score_menu.md
void HighScoreMenu::DrawRanking()
{
    std::string line;
    Vec2 uv[4];
    Vec2 pos[4];
    Color color;
    char timeBuf[0x20];
    char buf[0x20];
    WrappedGlyphFont* text = m_game->rankText;
    pos[0].x = pos[3].x = kBoxX * g_screenScale.x;
    uv[0].x = uv[3].x = 0.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].y = pos[1].y = kBoxY * g_screenScale.y;
    // Operands in the original's order (its first load is the constant named second).
    pos[1].x = pos[2].x = (kBoxX + 1024.0f) * g_screenScale.x;
    pos[2].y = pos[3].y = (kBoxY + 512.0f) * g_screenScale.y;
    color = 0xffffffff;
    g_renderDevice->SetMaterial(box);
    g_renderDevice->DrawTexturedQuad(pos, uv, color, 1.0f, 1.0f);
    text->SetColorObj(color);
    float y = kHeadingY * g_screenScale.y;
    float x = kHeadingX * g_screenScale.x;
    text->Printf(g_renderDevice, x, y, GetText(0x95));
    x = kCarX * g_screenScale.x;
    text->Printf(g_renderDevice, x, y, GetText(0x61));
    x = kTimeX * g_screenScale.x;
    if (mode == 0) {
        text->Printf(g_renderDevice, x, y, GetText(0xb2));
    } else {
        text->Printf(g_renderDevice, x, y, GetText(0xb3));
    }
    x = kDateX * g_screenScale.x;
    text->Printf(g_renderDevice, x, y, GetText(0xb4));
    x = kRankingTitleX * g_screenScale.x;
    y = kRallyTitleY * g_screenScale.y;
    line = GetText(0x19);
    line += ": ";
    line += GetText(0xb4 + rally);
    text->Printf(g_renderDevice, x, y, line.c_str());
    x = kRankingTitleX * g_screenScale.x;
    y = kStageTitleY * g_screenScale.y;
    line = GetText(0xf9);
    line += ": ";
    if (mode == 0) {
        if (stage > 3) {
            line += GetText(0xb1 + rally * 10 + stage);
        }
    } else {
        line += GetText(numExpert[rally - 1] + (rally * 5 + 0x5a) * 2 + stage);
    }
    text->Printf(g_renderDevice, x, y, line.c_str());
    int n = carFilter;
    if (n) {
        n = g_carByRankingFilter[n - 1] + 1;
    }
    color.value = TextColors::item.value;
    text->SetColorObj(color);
    y = kRankingFirstRowY * g_screenScale.y;
    for (int i = 0; i < 10; i++) {
        RecordEntry* rec;
        if (mode == 0) {
            if (stage <= 3) {
                rec = m_game->records.GetRecord(rally - 1, stage - 1, i, n);
            } else {
                rec = m_game->records.GetRecordSkip3(rally - 1, stage - 4, i, n);
            }
        } else {
            rec = m_game->records.GetRecordSkip3(rally - 1, numExpert[rally - 1] + stage - 1, i, n);
        }
        x = kRankX * g_screenScale.x;
        itoa(i + 1, buf, 10);
        text->Printf(g_renderDevice, x - text->GetWidth(buf, 0) * 0.5f, y, buf);
        DrawFlag(kFlagX * g_screenScale.x, y, (char)rec->GetNationality());
        text->SetScaleX(1.0f);
        float w = text->GetWidth(rec->name, 0);
        float k = (kCarX - kNameX - 10.0f) / w;
        if (k > 1.0f) {
            k = 1.0f;
        }
        text->SetScaleX(k * g_screenScale.x);
        text->Printf(g_renderDevice, kNameX * g_screenScale.x, y, rec->name);
        text->SetScaleX(g_screenScale.x);
        x = kCarX * g_screenScale.x;
        text->Printf(g_renderDevice, x, y, GetText(rec->GetCarModel() + 0x138));
        x = (kTimeX + 73.0f) * g_screenScale.x;
        FormatTime((mode != 1 && stage > 3) ? rec->splits[10] : rec->time, timeBuf);
        text->Printf(g_renderDevice, x - text->GetWidth(timeBuf, 0) * g_screenScale.x * 0.5f, y, timeBuf);
        x = (kDateX + 64.0f) * g_screenScale.x;
        GetDateFormatA(0x400, 0, (SYSTEMTIME*)rec->date, NULL, timeBuf, 0x20);
        text->Printf(g_renderDevice, x - text->GetWidth(timeBuf, 0) * g_screenScale.x * 0.5f, y, timeBuf);
        y += kRankingRowStep * g_screenScale.y;
    }
}

// FUNCTION: RALLYTROPHY 0x42e760
void HighScoreMenu::DrawFlag(float x, float y, int flag)
{
    Vec2 uv[4];
    Vec2 pos[4];
    Color color;
    color.value = 0xffffffff;
    int col = flag & 3;
    int row = flag >> 2;
    uv[0].x = uv[3].x = col * 0.25f;
    uv[0].y = uv[1].y = row * 0.0625f;
    uv[2].x = uv[1].x = (col + 1.0f) * 0.25f;
    uv[2].y = uv[3].y = (row + 1.0f) * 0.0625f;
    pos[0].x = pos[3].x = x;
    pos[0].y = pos[1].y = y;
    pos[2].x = pos[1].x = g_screenScale.x * 32.0f + x;
    pos[2].y = pos[3].y = g_screenScale.y * 16.0f + y;
    g_renderDevice->SetMaterial(flags);
    g_renderDevice->DrawTexturedQuad(pos, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x42e900
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x42e920
// SYMBOL: _$E33

// Empty or one-line members the linker folded with an identical function of another class.
