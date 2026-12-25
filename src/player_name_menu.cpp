// PlayerNameMenu (0x43d770-0x43f9df): the "Enter your name" screen. Map: analysis/range-43d770.md section 1; classes in
// include/player_name_menu.h.
// Formerly src/unk_43d770.cpp.
// Work groups: A1 (lifecycle: ctor/dtors/SpriteCell/Release/Open, module-end stubs; prefix A1_), A2 (Setup, SetupLabels,
// CheckCheatName, DrawTextCursor, DrawPlate), A3 (BuildRects), A4 (Run).
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "hud_prims.h"
#include "player_name_menu.h"
// 2026-12-15 (iteration 241): m_game is read as the Game (was the GameView view): the Game class and its remaining prerequisite headers.
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "slot_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"
#include "input_state.h"
#include "profile_names.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// ---- Group A1 ----
// Layout constants of the constructor (the original reads each from .rdata; sums are not folded).
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e17d8..0x4e17fc). Previous lines: commit e4b59d99.
static const float kFirstRowY = 262.0f;          // 0x4e17d8: first row y
static const float kRowStep = 42.0f;         // 0x4e17dc: row pitch
static const float kTitleX = 54.0f;   // 0x4e17e0
static const float kTitleY = 142.0f;  // 0x4e17e4
static const float kBackY = 610.0f;        // 0x4e17e8: Back row y
static const float kTextX = 54.0f;             // 0x4e17ec: name column x
static const float A1_NameX = 381.0f;      // 0x4e17f0
static const float kArrowX = 762.0f;       // 0x4e17f4: arrow column x
static const float kFlagCount = 64.0f;   // icon cells (the grid is 4 x 16) (0x4e17f8)
#define A1_NameXAdd 58.0f    // 0x4e14c4
// A1_RowY is A3_TOP: one static serves both groups (iteration 188).
// A1_RowStep is A3_PITCH: one static serves both groups (iteration 188).
// A1_Up (8.0f) is the pooled literal 0x4e1644 in the original: written as the literal (iteration 188).
// A1_LabelX is A3_X: one static serves both groups (iteration 188).


// ---- from group draft X2 ----
// 2026-12-24 (iteration 345): three texts; nothing reads the first one. Previous line: commit 2ab26e6c.
int g_continueBackTextIds[3] = {148, 23, 24};  // 0x4f8f18: ?, Continue, Back


// ---- from group draft X3 ----
// 2026-12-15 (iteration 203): A3_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): A3_Rect is HudRectNew in include/hud_prims.h.


// ---- from group draft X4 ----
// 2026-12-24 (iteration 341): A4_Device was the RenderDevice (m_textInput, m_charCount). Previous lines: commit 14e29c31.
// The mouse-warp temporary: inline constructor and empty destructor (see SME_WarpPoint in service_menu.cpp).
// 2026-12-15 (iteration 203): A4_WarpPoint is WarpPoint in include/hud_prims.h.
// 2026-12-24 (iteration 340): the std::string stand-in A4_Str is gone (Run uses std::string). Previous lines: commit 1742f9c1.
// Constants the original reads from .rdata as separate objects.
#define A4_ONE 1.0f
// A4_ARROW_X is A3_ARROWX: one static serves both groups (iteration 188).
// The player profile global DAT_00501300: the six default names are 30-byte slots at +0x38 (0x501338), the six icon
// indices follow at +0xec (0x5013ec) and the row count is the dword at +0x34. Run writes names and icons back through
// this one array (separate externs let VC6 turn the icon copy into a rep movs).

// 2026-12-15 (iteration 199): ProfileNamesView moved to include/profile_names.h (it was duplicated in unk_420490.cpp and unk_43d770.cpp).

// FUNCTION: RALLYTROPHY 0x43d770
// Copies the six default names and icon indices from the profile and lays out the "Player n:" captions and name
// positions, one row every 42 pixels.
PlayerNameMenu::PlayerNameMenu()
{
    m_selected = 0;
    m_state = 0;
    for (int i = 0; i < 6; i++) {
        name[i] = g_options.playerNames[i];
        // 2026-12-24 (tools/linkcheck.py): operands in the original's order (its first load is the constant named second before). Previous lines: commit acb60c81.
        positions[i].x = (A1_NameXAdd + A1_NameX) * g_screenScale.x;
        positions[i].y = ((float)i * kRowStep + kFirstRowY - 8.0f) * g_screenScale.y;
        labels[i].text = GetText(0x94);
        char number[8];
        _itoa(i + 1, number, 10);
        labels[i].text += " ";
        labels[i].text += number;
        labels[i].text += ":";
        labels[i].x = kTextX * g_screenScale.x;
        labels[i].y = ((float)i * kRowStep + kFirstRowY) * g_screenScale.y;
        nationality[i] = g_options.playerNationalities[i];
    }
}

// FUNCTION: RALLYTROPHY 0x43db20
// SYMBOL: ??_GPlayerNameMenu@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x43db40
// SYMBOL: ??0SpriteCell@@QAE@XZ
// Implicit constructor of SpriteCell: the vector constructor of its two HudPoints.

// FUNCTION: RALLYTROPHY 0x43db60
// SYMBOL: ??1SpriteCell@@QAE@XZ
// Implicit destructor of SpriteCell.

// FUNCTION: RALLYTROPHY 0x43db80
PlayerNameMenu::~PlayerNameMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x43dc70
// Uses (col + 1) / (row + 1) expression temporaries so the int->float conversions share one stack slot.
// original: FUN_0043dc70 (vtable slot 1)
void PlayerNameMenu::Setup(Game* game)
{
    if (m_state) {
        return;
    }
    m_game = game;
    flagsTexture = game->flags;
    m_state = 1;
    int row = 0;
    int col = 0;
    for (int i = 0; i < 64; i++) {
        cells[i].texture = flagsTexture;
        cells[i].width = 64.0f;
        cells[i].height = 32.0f;
        cells[i].uv[0].x = col * 0.25f;
        cells[i].uv[0].y = row * 0.0625f;
        cells[i].uv[1].x = (col + 1) * 0.25f;
        cells[i].uv[1].y = (row + 1) * 0.0625f;
        col++;
        if (col == 4) {
            col = 0;
            row++;
        }
    }
    plate = new Sprite();
    plate->texture = new Texture("data/menu/linename.tga", 0x841, 0);
    plate->texture->Upload(g_renderDevice);
    plate->flags = 2;
    plate->materialSources = 0xf;
    plate->srcBlend = 5;
    plate->emissive[0] = 1.0f;
    plate->emissive[1] = 1.0f;
    plate->emissive[2] = 1.0f;
    plate->emissive[3] = 1.0f;
    plate->destBlend = 6;
    plate->diffuse[0] = 1.0f;
    plate->diffuse[1] = 1.0f;
    plate->diffuse[2] = 1.0f;
    plate->diffuse[3] = 1.0f;
    plate->alphaOp = 2;
}

// FUNCTION: RALLYTROPHY 0x43de10
// Frees the name plate sprite and its texture; does nothing if the screen was never set up.
// original: FUN_0043de10 (vtable slot 2)
void PlayerNameMenu::Release()
{
    if (m_state) {
        Sprite* sprite = plate;
        m_state = 0;
        m_game = 0;
        delete sprite->texture;
        delete sprite;
    }
}

// FUNCTION: RALLYTROPHY 0x43de50
// Entry point: loads the default names into the edit buffers, shows one row in career mode, builds the captions and
// runs the screen; returns the selected item, or -1 when cancelled.
// original: FUN_0043de50
int PlayerNameMenu::Open(Game* game, NetRace* net_)
{
    net = net_;
    Setup(game);
    for (int i = 0; i < 6; i++) {
        name[i] = g_options.playerNames[i];
    }
    if (g_race.arcadeMode) {
        g_options.playerCount = 1;
    }
    SetupLabels();
    if (m_selected < 6 && m_selected >= rowCount) {
        m_selected = 0;
    }
    return Run();
}

// ---- module end: guard-bit initialiser of the STL header statics and its atexit registration ----

// FUNCTION: RALLYTROPHY 0x43df70
// original: FUN_0043df70
// `int rows = rowCount + 1;` as a named local before the FUN_00435b60 call fixes the register choice and loop-
// pointer setup order.
// History: analysis/history/player_name_menu.md
int PlayerNameMenu::Run()
{
    Vec2 mouse;
    int done = 0;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int picked = 0;
    g_keyboardInput->ClearKeys();
    WrappedGlyphFont* text = m_game->smallText;
    WrappedGlyphFont* nameText = m_game->rankText;
    nameText->scaleX = g_screenScale.x * 1.5f;
    int first = 1;
    int typing = 0;
    nameText->scaleY = g_screenScale.y * 1.5f;
    BuildRects();
    m_selected = 0;
    for (int k = 0; k < 6; k++) {
        clearOnEdit[k] = 1;
    }
    g_renderDevice->m_textInput = 1;
    g_renderDevice->FlushChars();
    int wait = 0;
    while (PumpMessages(wait) && !done && !picked) {
        int hit;
        m_game->Update();
        if (net) {
            net->ServiceNetwork();
        }
        mouse = GetMouseCursor();
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            SetLeftPressed(0);
            SetRightPressed(0);
            hit = HitTest(mouse, 0, 7);
            if (hit != -1 && !typing) {
                m_selected = hit;
            }
        }
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        int horiz = 0;
        int vert = 0;
        if (GetKeyPressed(VK_ESCAPE)) {
            if (!typing) {
                done = 1;
            } else {
                name[m_selected] = scratch;
                typing = 0;
            }
        } else if (GetKeyPressed(VK_RETURN)) {
            if (m_selected == 7) {
                done = 1;
                continue;
            }
            if (m_selected == 6) {
                m_game->Play(1);
                picked = 1;
                continue;
            }
            if (!typing) {
                typing = 1;
                scratch = name[m_selected];
            } else {
                typing = 0;
                if (CheckCheatName(GetName(m_selected).c_str()) || name[m_selected] == "") {
                    name[m_selected] = scratch;
                }
            }
            g_renderDevice->FlushChars();
            if (clearOnEdit[m_selected]) {
                clearOnEdit[m_selected] = 0;
                name[m_selected] = "";
            }
        } else if (GetKeyPressed(VK_LEFT)) {
            horiz = -1;
        } else if (GetKeyPressed(VK_RIGHT)) {
            horiz = 1;
        } else if (GetKeyPressed(VK_DOWN)) {
            vert = 1;
            typing = 0;
        } else if (GetKeyPressed(VK_UP)) {
            vert = -1;
            typing = 0;
        } else if (m_selected < rowCount && typing && g_renderDevice->m_charCount > 0) {
            unsigned char c = g_renderDevice->ReadChar();
            if (c == 8) {
                int n = (int)GetName(m_selected).length() - 1;
                if (n >= 0) {
                    name[m_selected].resize(n);
                }
            } else if ((c >= 0x21 && c <= 0x7e) || (c >= 0xc0 && c <= 0xff) || c == 0x20) {
                if (GetName(m_selected).length() == 0x10) {
                    name[m_selected].resize(0xf);
                }
                name[m_selected] += c;
            }
        }
        hit = HitTest(mouse, 0, 7);
        if (hit != -1 && !typing) {
            if (m_selected != hit) {
                m_game->Play(0);
            }
            m_selected = hit;
        }
        int s = m_selected + vert;
        m_selected = s;
        int lim = rowCount - 1;
        while (1) {
            if (s <= lim || s >= 6) break;
            s += vert;
            m_selected = s;
        }
        if (m_selected < 0) {
            m_selected = 7;
        } else if (m_selected > 7) {
            m_selected = 0;
        }
        if (vert != 0) {
            m_game->Play(0);
            float cx = m_items[m_selected]->GetTopLeft().x +
                       (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f;
            float cy = m_items[m_selected]->GetTopLeft().y +
                       (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition(&Vec2(cx * sx, cy * sy));
        }
        if (GetLeftPressed()) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[7]->Contains(*g_mouseInput->GetPosition())) {
                done = 1;
                continue;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[6]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                picked = 1;
                continue;
            }
            int k = 8;
            for (int i = 0; i < rowCount; i++) {
                if (m_items[k]->Contains(mouse)) {
                    horiz--;
                }
                k++;
                if (m_items[k]->Contains(mouse)) {
                    horiz++;
                }
                k++;
            }
            if (horiz == 0 && !typing) {
                hit = HitTest(mouse, 0, rowCount - 1);
                if (hit != -1 && kArrowX * g_screenScale.x > mouse.x) {
                    typing = 1;
                    if (clearOnEdit[m_selected]) {
                        clearOnEdit[m_selected] = 0;
                        name[m_selected] = "";
                    }
                }
            }
        }
        if (horiz != 0) {
            switch (m_selected) {
            case 0:
                AdjustValue(&nationality[0], horiz, 0, (int)(kFlagCount - A4_ONE));
                break;
            case 1:
                AdjustValue(&nationality[1], horiz, 0, (int)(kFlagCount - A4_ONE));
                break;
            case 2:
                AdjustValue(&nationality[2], horiz, 0, (int)(kFlagCount - A4_ONE));
                break;
            case 3:
                AdjustValue(&nationality[3], horiz, 0, (int)(kFlagCount - A4_ONE));
                break;
            case 4:
                AdjustValue(&nationality[4], horiz, 0, (int)(kFlagCount - A4_ONE));
                break;
            case 5:
                AdjustValue(&nationality[5], horiz, 0, (int)(kFlagCount - A4_ONE));
                break;
            }
        }
        Game* game = m_game;
        game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->EnableLights(0);
            game->DrawVideo(0);
            text->SetColorObj(Color(TextColors::title.value));
            text->scaleX = g_screenScale.x * 2.0f;
            text->scaleY = g_screenScale.y * 2.0f;
            text->Print(g_renderDevice, kTitleX * g_screenScale.x, kTitleY * g_screenScale.y, GetText(0x39), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScale.x, g_screenScale.y);
            DrawPlate(433.0f, 242.0f);
            int rows = rowCount + 1;
            // 2026-12-15 (iteration 241): was `((MenuGame*)DAT_0056b0c8)->DrawMenuFrame(1, rows, 1, 1, 1, -1.0f);` (DAT_0056b0c8 is the Game; the view cast is gone).
            g_game->DrawMenuFrame(1, rows, 1, 1, 1, -1.0f);
            for (int i = 0; i < 8; i++) {
                if (i < 6 && i >= rowCount) {
                    continue;
                }
                int selected = (i == m_selected);
                Color col;
                col.value = selected ? TextColors::selected.value : TextColors::item.value;
                float ly = labels[i].y;
                float lx = labels[i].x;
                text->SetColorObj(col);
                text->Print(g_renderDevice, lx, ly, labels[i].text.c_str(), 0, 1.0f, 1.0f);
                if (i < rowCount) {
                    nameText->scaleX = g_screenScale.x * 1.5f;
                    ly = positions[i].y;
                    lx = positions[i].x;
                    nameText->SetColorObj(col);
                    float s = g_screenScale.x * 490.0f / nameText->GetWidth(GetName(i).c_str(), 0);
                    if (s > 1.5f) {
                        s = 1.5f;
                    }
                    nameText->scaleX = s * g_screenScale.x;
                    nameText->scaleY = g_screenScale.y * 1.5f;
                    nameText->Print(g_renderDevice, lx, ly, GetName(i).c_str(), 0, 1.0f, 1.0f);
                    nameText->scaleX = g_screenScale.x * 1.5f;
                    nameText->scaleY = g_screenScale.y * 1.5f;
                    if (i == m_selected && typing) {
                        int elapsed = timeGetTime() - blinkTick;
                        if (elapsed >= 80 && !blinkOn) {
                            blinkTick = timeGetTime();
                            blinkOn = 1;
                        } else if (elapsed >= 120 && blinkOn) {
                            blinkTick = timeGetTime();
                            blinkOn = 0;
                        }
                        if (blinkOn) {
                            nameText->scaleX = g_screenScale.x * 1.5f;
                            float s2 = g_screenScale.x * 490.0f / nameText->GetWidth(GetName(i).c_str(), 0);
                            if (s2 > 1.5f) {
                                s2 = 1.5f;
                            }
                            nameText->scaleX = s2 * g_screenScale.x;
                            lx = nameText->GetWidth(GetName(i).c_str(), 0) + lx;
                            col = 0xffffff;
                            DrawTextCursor(g_renderDevice, lx, ly, col);
                            nameText->scaleX = g_screenScale.x * 1.5f;
                        }
                    }
                }
                Vec2 cell;
                cell.x = kArrowX * g_screenScale.x;
                cell.y = ly - g_screenScale.y * 4.0f;
                if (i < rowCount) {
                    col.value = selected ? TextColors::selected.value : TextColors::item.value;
                    text->SetColorObj(col);
                    DrawIconCell(text, &cells[GetNationality(i)], cell.x, cell.y, selected, GetNationality(i), 0, (int)kFlagCount);
                }
            }
            DrawCursor(mouse);
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
        g_keyboardInput->ClearKeys();
        SetLeftPressed(0);
        SetRightPressed(0);
    }
    int r = m_selected;
    DeleteItemRects();
    g_renderDevice->SetTextInput(0);
    for (int i = 0; i < 6; i++) {
        memcpy(g_options.playerNames[i], GetName(i).c_str(), strlen(GetName(i).c_str()) + 1);
        g_options.playerNationalities[i] = GetNationality(i);
    }
    nameText->SetScale(g_screenScale.x, g_screenScale.y);
    if (done || GetQuitRequested()) {
        r = -1;
        m_game->Play(2);
    }
    return r;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x43ee70
// Evidence: ev_da7ed8b81af567d9496d671ab8bdb1d8721ec075f7a0c69f6cf4463f594c899a.
// Reuse the row counter for arrow rectangles to reproduce the original temporary slots.
// Pushes the hit rectangles: a row per name, Continue, Back, then a left and a right arrow per used row.
// original: FUN_0043ee70 (builds the hit rectangles: 6 name rows, Continue, Back, 2 arrow rects per row)
void PlayerNameMenu::BuildRects()
{
    float top;
    int i;
    UIRect* rect;
    Vec2 a;
    Vec2 b;
    top = kFirstRowY - 10.0f;
    for (i = 0; i < 6; i++) {
        b.x = kTextX + 915.0f;
        a.x = kTextX;
        a.y = i * kRowStep + top;
        b.y = (i + 1) * kRowStep + top;
        rect = new UIRect(a, b);
        if (i >= rowCount)
            rect->enabled = 0;
        m_items.push_back(rect);
    }
    a.x = kTextX;
    b.x = kTextX + 420.0f;
    a.y = rowCount * kRowStep + top;
    b.y = (rowCount + 1) * kRowStep + top;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    b.x = kTextX + 200.0f;
    a.x = kTextX;
    a.y = kBackY - 10.0f;
    b.y = kBackY + kRowStep;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    for (i = 0; i < rowCount; i++) {
        b.x = kArrowX + 32.0f;
        a.x = kArrowX;
        a.y = i * kRowStep + top;
        b.y = (i + 1) * kRowStep + top;
        rect = new UIRect(a, b);
        if (i >= rowCount)
            rect->enabled = 0;
        m_items.push_back(rect);
        a.x = kArrowX + 96.0f;
        b.x = kArrowX + 128.0f;
        a.y = i * kRowStep + top;
        b.y = (i + 1) * kRowStep + top;
        rect = new UIRect(a, b);
        if (i >= rowCount)
            rect->enabled = 0;
        // fakematch: 2026-12-25 (iteration 363, untagged until now): a second name for m_items; m_items.insert(m_items.end(), rect) gives 1418 bytes instead of 1415, push_back 1086.
        std::vector<UIRect*>& v = m_items;
        v.insert(v.end(), rect);
    }
}

// FUNCTION: RALLYTROPHY 0x43f400
// Draws the 12x24 pixel text cursor quad at (x, y) from the cursor cell of the font material.
// original: FUN_0043f400 (thiscall that reads only this->game; the by-value Color parameter gives EH state 0)
void PlayerNameMenu::DrawTextCursor(RenderDevice* device, float x, float y, Color color)
{
#if 0 // 2026-12-16 (iteration 248): MenuGame is Game: the interim view cast is gone
    void* material = ((Game*)m_game)->GetMenuItems(); // 2026-12-15 (iteration 241): interim view cast: MenuGame (m_game) is a view of the Game; was `(GameView*)`
#endif
    void* material = m_game->GetMenuItems();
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
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)device)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    device->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x43f570
// Takes the row count from the profile and places the Continue and Back captions below the name rows.
// History: analysis/history/player_name_menu.md
void PlayerNameMenu::SetupLabels()
{
    rowCount = g_options.playerCount;
    labels[6].text = GetText(g_continueBackTextIds[1]);
    labels[6].x = kTextX * g_screenScale.x;
    labels[6].y = (rowCount * kRowStep + kFirstRowY) * g_screenScale.y;
    labels[7].text = GetText(g_continueBackTextIds[2]);
    labels[7].x = kTextX * g_screenScale.x;
    labels[7].y = kBackY * g_screenScale.y;
    blinkTick = timeGetTime();
}

// FUNCTION: RALLYTROPHY 0x43f740
// Evidence: ev_458b690eef42d1cb1d8756b8afed275ba2a1f4a75d7b04d9eb77dc29442b42b0.
// Draws the 512x256 "linename" plate behind the name rows with its top left corner at (x, y) in 1024x768 units.
// Construct Color after the arrays; assign it later to preserve EH and store scheduling.
void PlayerNameMenu::DrawPlate(float x, float y)
{
    Vec2 uv[4];
    Vec2 pos[4];
    Color color;
    pos[0].x = pos[3].x = g_screenScale.x * x;
    uv[0].x = uv[3].x = 0.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].y = pos[1].y = g_screenScale.y * y;
    color.value = -1;
    pos[1].x = pos[2].x = (x + 512.0f) * g_screenScale.x;
    pos[2].y = pos[3].y = (y + 256.0f) * g_screenScale.y;
    g_renderDevice->SetMaterial(plate);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x43f8b0
// Cheat names: "KALJAKOPPA" unlocks the profile (returns 1), "QUALIFY" toggles DAT_00501480.
// original: FUN_0043f8b0 (thiscall that never reads this; the two strcmp loops are the inlined intrinsic)
int PlayerNameMenu::CheckCheatName(const char* name)
{
    if (strcmp(name, "KALJAKOPPA") == 0) {
        g_unlocks.cars = -1;
        g_unlocks.arcadeCars = -1;
        g_unlocks.expert = 1;
        g_unlocks.arcadeExpert = 1;
        g_unlocks.rallies = 5;
        g_unlocks.arcadeRallies = 5;
        for (int i = 0; i < 5; i++) {
            g_unlocks.stages[i] = 6;
            g_unlocks.arcadeStages[i] = 2;
        }
        g_unlocks.stages[0] = 8;
        return 1;
    }
    if (strcmp(name, "QUALIFY") == 0) {
        g_assists.qualifyRequired = g_assists.qualifyRequired == 0;
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x43f9b0
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x43f9d0
// SYMBOL: _$E33

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
// 2026-12-24 (iteration 343): PlayerNameMenu::Draw is defined in the class (0x4414c0 is the inline copy, tools/link.py --list folds).
