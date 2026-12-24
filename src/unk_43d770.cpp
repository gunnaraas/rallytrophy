// PlayerNameMenu (0x43d770-0x43f9df): the "Enter your name" screen. Map: analysis/range-43d770.md section 1; classes in
// include/unk_43d770.h.
// Work groups: A1 (lifecycle: ctor/dtors/SpriteCell/Release/Open, module-end stubs; prefix A1_), A2 (Setup, SetupLabels,
// CheckCheatName, DrawTextCursor, DrawPlate), A3 (BuildRects), A4 (Run).
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "hud_prims.h"
#include "unk_43d770.h"
// 2026-12-15 (iteration 241): m_game is read as the Game (was the GameView view): the Game class and its remaining prerequisite headers.
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_44ea60.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "unk_4303e0.h"
#include "profile_names.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// ---- Group A1 ----
// Layout constants of the constructor (the original reads each from .rdata; sums are not folded).
static const float A1_NameX = 381.0f;      // 0x4e17f0
static const float A1_NameXAdd = 58.0f;    // 0x4e14c4
// A1_RowY is A3_TOP: one static serves both groups (iteration 188).
// A1_RowStep is A3_PITCH: one static serves both groups (iteration 188).
// A1_Up (8.0f) is the pooled literal 0x4e1644 in the original: written as the literal (iteration 188).
// A1_LabelX is A3_X: one static serves both groups (iteration 188).


// ---- from group draft X2 ----
extern int g_playerCount;               // number of name rows in use (initially 1) [0x501334]
extern BYTE g_expertUnlocked, g_arcadeExpertUnlocked;  // 0x5014c8, 0x5014c9
extern int g_continueBackTextIds[2];            // text ids of the Continue and Back captions (0x17, 0x18) [0x4f8f1c]


// ---- from group draft X3 ----
// 2026-12-15 (iteration 203): A3_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): A3_Rect is HudRectNew in include/hud_prims.h.
static float A3_X = 54.0f;             // 0x4e17ec: name column x
static float A3_ARROWX = 762.0f;       // 0x4e17f4: arrow column x
static float A3_BACKY = 610.0f;        // 0x4e17e8: Back row y
static float A3_TOP = 262.0f;          // 0x4e17d8: first row y
static float A3_PITCH = 42.0f;         // 0x4e17dc: row pitch


// ---- from group draft X4 ----
class A4_Device : public RenderDevice {
public:
    int busy;                          // 0x2c
    BYTE unk30[0x5c - 0x30];
    int pending;                       // 0x5c: typed characters waiting
};
// The mouse-warp temporary: inline constructor and empty destructor (see SME_WarpPoint in unk_445e80.cpp).
// 2026-12-15 (iteration 203): A4_WarpPoint is WarpPoint in include/hud_prims.h.
// A view of std::string whose assign(const char*) is expanded by hand: the VC6 inline budget runs out part way through
// Run, so the two sites differ (AssignB calls _Eos 0x402960, AssignC stores the length and terminator inline).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct A4_Str {
    BYTE alloc[4];
    char* ptr;
    unsigned int len;
    unsigned int res;
    bool Grow(unsigned int n, bool trim);  // 0x402980
    void Eos(unsigned int n);              // 0x402960
    void Erase(unsigned int pos, unsigned int n); // 0x408de0
    void AppendFill(unsigned int n, char c);      // 0x408d10
    void Resize(unsigned int n)
    {
        n <= len ? Erase(n, std::string::npos) : AppendFill(n - len, 0);
    }
    void AssignB(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    void AssignC(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            len = n;
            ptr[n] = 0;
        }
    }
};
#define A4_STR(s) ((A4_Str*)&(s))
// Constants the original reads from .rdata as separate objects.
static const float A4_ICONS = 64.0f;   // icon cells (the grid is 4 x 16)
static const float A4_ONE = 1.0f;
// A4_ARROW_X is A3_ARROWX: one static serves both groups (iteration 188).
static const float A4_TITLE_X = 54.0f;   // 0x4e17e0
static const float A4_TITLE_Y = 142.0f;  // 0x4e17e4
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
        name[i] = g_playerNames[i];
        // 2026-12-24 (tools/linkcheck.py): operands in the original's order (its first load is the constant named second before). Previous lines: commit acb60c81.
        positions[i].x = (A1_NameXAdd + A1_NameX) * g_screenScaleX;
        positions[i].y = ((float)i * A3_PITCH + A3_TOP - 8.0f) * g_screenScaleY;
        labels[i].text = GetText(0x94);
        char number[8];
        _itoa(i + 1, number, 10);
        labels[i].text += " ";
        labels[i].text += number;
        labels[i].text += ":";
        labels[i].x = A3_X * g_screenScaleX;
        labels[i].y = ((float)i * A3_PITCH + A3_TOP) * g_screenScaleY;
        icon[i] = g_playerIcons[i];
    }
}

// FUNCTION: RALLYTROPHY 0x43db20
// SYMBOL: ??_GPlayerNameMenu@@UAEPAXI@Z
typedef void Generated_43db20();

// FUNCTION: RALLYTROPHY 0x43db40
// SYMBOL: ??0SpriteCell@@QAE@XZ
// Implicit constructor of SpriteCell: the vector constructor of its two HudPoints.
typedef void Generated_43db40();

// FUNCTION: RALLYTROPHY 0x43db60
// SYMBOL: ??1SpriteCell@@QAE@XZ
// Implicit destructor of SpriteCell.
typedef void Generated_43db60();

// FUNCTION: RALLYTROPHY 0x43db80
PlayerNameMenu::~PlayerNameMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x43dc70
// Uses (col + 1) / (row + 1) expression temporaries so the int->float conversions share one stack slot.
// original: FUN_0043dc70 (vtable slot 1)
void PlayerNameMenu::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    m_game = game;
    iconTexture = game->flags;
    m_state = 1;
    int row = 0;
    int col = 0;
    for (int i = 0; i < 64; i++) {
        cells[i].texture = iconTexture;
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
int PlayerNameMenu::Open(MenuGame* game, NetRace* net_)
{
    net = net_;
    Setup(game);
    for (int i = 0; i < 6; i++) {
        name[i] = g_playerNames[i];
    }
    if (g_arcadeMode) {
        g_playerCount = 1;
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
// History: analysis/history/unk_43d770.md
int PlayerNameMenu::Run()
{
    HudPoint mouse;
    int done = 0;
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->SetDepthFunc(8);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int picked = 0;
    g_keyboardInput->ClearKeys();
    WrappedGlyphFont* text = m_game->smallText;
    WrappedGlyphFont* nameText = m_game->rankText;
    nameText->scaleX = g_screenScaleX * 1.5f;
    int first = 1;
    int typing = 0;
    nameText->scaleY = g_screenScaleY * 1.5f;
    BuildRects();
    m_selected = 0;
    for (int k = 0; k < 6; k++) {
        editing[k] = 1;
    }
    ((A4_Device*)g_renderDevice)->busy = 1;
    g_renderDevice->vf09();
    int wait = 0;
    while (PumpMessages(wait) && !done && !picked) {
        int hit;
        m_game->Update();
        if (net) {
            net->ServiceNetwork();
        }
        mouse = *(HudPoint*)&g_mouseX;
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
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
        if (g_keyPressed[VK_ESCAPE]) {
            if (!typing) {
                done = 1;
            } else {
                name[m_selected] = scratch;
                typing = 0;
            }
        } else if (g_keyPressed[VK_RETURN]) {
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
                if (CheckCheatName(name[m_selected].c_str()) || name[m_selected] == "") {
                    name[m_selected] = scratch;
                }
            }
            g_renderDevice->vf09();
            if (editing[m_selected]) {
                editing[m_selected] = 0;
                A4_STR(name[m_selected])->AssignB("");
            }
        } else if (g_keyPressed[VK_LEFT]) {
            horiz = -1;
        } else if (g_keyPressed[VK_RIGHT]) {
            horiz = 1;
        } else if (g_keyPressed[VK_DOWN]) {
            vert = 1;
            typing = 0;
        } else if (g_keyPressed[VK_UP]) {
            vert = -1;
            typing = 0;
        } else if (m_selected < rowCount && typing && ((A4_Device*)g_renderDevice)->pending > 0) {
            unsigned char c = g_renderDevice->ReadChar();
            if (c == 8) {
                int n = (int)name[m_selected].length() - 1;
                if (n >= 0) {
                    A4_STR(name[m_selected])->Resize(n);
                }
            } else if ((c >= 0x21 && c <= 0x7e) || (c >= 0xc0 && c <= 0xff) || c == 0x20) {
                if (name[m_selected].length() == 0x10) {
                    A4_STR(name[m_selected])->Resize(0xf);
                }
                A4_Str* t = A4_STR(name[m_selected]); t->AppendFill(1, c);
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
            g_mouseInput->SetPosition((Vec2*)&WarpPoint(cx * sx, cy * sy));
        }
        if (g_leftButtonPressed) {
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
                if (hit != -1 && A3_ARROWX * g_screenScaleX > mouse.x) {
                    typing = 1;
                    if (editing[m_selected]) {
                        editing[m_selected] = 0;
                        A4_STR(name[m_selected])->AssignC("");
                    }
                }
            }
        }
        if (horiz != 0) {
            switch (m_selected) {
            case 0:
                AdjustValue(&icon[0], horiz, 0, (int)(A4_ICONS - A4_ONE));
                break;
            case 1:
                AdjustValue(&icon[1], horiz, 0, (int)(A4_ICONS - A4_ONE));
                break;
            case 2:
                AdjustValue(&icon[2], horiz, 0, (int)(A4_ICONS - A4_ONE));
                break;
            case 3:
                AdjustValue(&icon[3], horiz, 0, (int)(A4_ICONS - A4_ONE));
                break;
            case 4:
                AdjustValue(&icon[4], horiz, 0, (int)(A4_ICONS - A4_ONE));
                break;
            case 5:
                AdjustValue(&icon[5], horiz, 0, (int)(A4_ICONS - A4_ONE));
                break;
            }
        }
        MenuGame* game = m_game;
        game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->EnableLights(0);
            game->DrawVideo(0);
            text->SetColorObj(Color(g_menuTitleColor));
            text->scaleX = g_screenScaleX * 2.0f;
            text->scaleY = g_screenScaleY * 2.0f;
            text->Print(g_renderDevice, A4_TITLE_X * g_screenScaleX, A4_TITLE_Y * g_screenScaleY, GetText(0x39), 0, 1.0f, 1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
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
                col.value = selected ? g_menuSelectedColor : g_menuItemColor;
                float ly = labels[i].y;
                float lx = labels[i].x;
                text->color.value = col.value;
                text->Print(g_renderDevice, lx, ly, labels[i].text.c_str(), 0, 1.0f, 1.0f);
                if (i < rowCount) {
                    nameText->scaleX = g_screenScaleX * 1.5f;
                    ly = positions[i].y;
                    lx = positions[i].x;
                    nameText->color.value = col.value;
                    float s = g_screenScaleX * 490.0f / nameText->GetWidth(name[i].c_str(), 0);
                    if (s > 1.5f) {
                        s = 1.5f;
                    }
                    nameText->scaleX = s * g_screenScaleX;
                    nameText->scaleY = g_screenScaleY * 1.5f;
                    nameText->Print(g_renderDevice, lx, ly, name[i].c_str(), 0, 1.0f, 1.0f);
                    nameText->scaleX = g_screenScaleX * 1.5f;
                    nameText->scaleY = g_screenScaleY * 1.5f;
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
                            nameText->scaleX = g_screenScaleX * 1.5f;
                            float s2 = g_screenScaleX * 490.0f / nameText->GetWidth(name[i].c_str(), 0);
                            if (s2 > 1.5f) {
                                s2 = 1.5f;
                            }
                            nameText->scaleX = s2 * g_screenScaleX;
                            lx = nameText->GetWidth(name[i].c_str(), 0) + lx;
                            col.value = 0xffffff;
                            DrawTextCursor(g_renderDevice, lx, ly, col);
                            nameText->scaleX = g_screenScaleX * 1.5f;
                        }
                    }
                }
                HudPoint cell;
                cell.x = A3_ARROWX * g_screenScaleX;
                cell.y = ly - g_screenScaleY * 4.0f;
                if (i < rowCount) {
                    col.value = selected ? g_menuSelectedColor : g_menuItemColor;
                    text->color.value = col.value;
                    DrawIconCell(text, &cells[icon[i]], cell.x, cell.y, selected, icon[i], 0, (int)A4_ICONS);
                }
            }
            DrawCursor(mouse);
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
    }
    int r = m_selected;
    DeleteItemRects();
    ((A4_Device*)g_renderDevice)->busy = 0;
    for (int i = 0; i < 6; i++) {
        memcpy(((ProfileNamesView*)g_playerProfile)->name[i], name[i].c_str(), strlen(name[i].c_str()) + 1);
        g_playerProfile[0x3b + i] = icon[i];
    }
    nameText->SetScale(g_screenScaleX, g_screenScaleY);
    if (done || g_quitRequested) {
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
    Pair a;
    HudPoint b;
    top = A3_TOP - 10.0f;
    for (i = 0; i < 6; i++) {
        b.x = A3_X + 915.0f;
        a.x = A3_X;
        a.y = i * A3_PITCH + top;
        b.y = (i + 1) * A3_PITCH + top;
        rect = (UIRect*)new A_Rect(a, b);
        if (i >= rowCount)
            rect->enabled = 0;
        m_items.push_back(rect);
    }
    a.x = A3_X;
    b.x = A3_X + 420.0f;
    a.y = rowCount * A3_PITCH + top;
    b.y = (rowCount + 1) * A3_PITCH + top;
    rect = (UIRect*)new A_Rect(a, b);
    m_items.push_back(rect);
    b.x = A3_X + 200.0f;
    a.x = A3_X;
    a.y = A3_BACKY - 10.0f;
    b.y = A3_BACKY + 42.0f;
    rect = (UIRect*)new A_Rect(a, b);
    m_items.push_back(rect);
    for (i = 0; i < rowCount; i++) {
        b.x = A3_ARROWX + 32.0f;
        a.x = A3_ARROWX;
        a.y = i * A3_PITCH + top;
        b.y = (i + 1) * A3_PITCH + top;
        rect = (UIRect*)new A_Rect(a, b);
        if (i >= rowCount)
            rect->enabled = 0;
        m_items.push_back(rect);
        a.x = A3_ARROWX + 96.0f;
        b.x = A3_ARROWX + 128.0f;
        a.y = i * A3_PITCH + top;
        b.y = (i + 1) * A3_PITCH + top;
        rect = (UIRect*)new A_Rect(a, b);
        if (i >= rowCount)
            rect->enabled = 0;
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
    HudPoint uv[4];
    HudPoint pos[4];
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

// FUNCTION: RALLYTROPHY 0x43f570
// Takes the row count from the profile and places the Continue and Back captions below the name rows.
// History: analysis/history/unk_43d770.md
void PlayerNameMenu::SetupLabels()
{
    rowCount = g_playerCount;
    labels[6].text = GetText(g_continueBackTextIds[0]);
    labels[6].x = g_screenScaleX * 54.0f;
    labels[6].y = (rowCount * 42.0f + 262.0f) * g_screenScaleY;
    labels[7].text = GetText(g_continueBackTextIds[1]);
    labels[7].x = g_screenScaleX * 54.0f;
    labels[7].y = A3_BACKY * g_screenScaleY;
    blinkTick = timeGetTime();
}

// FUNCTION: RALLYTROPHY 0x43f740
// Evidence: ev_458b690eef42d1cb1d8756b8afed275ba2a1f4a75d7b04d9eb77dc29442b42b0.
// Draws the 512x256 "linename" plate behind the name rows with its top left corner at (x, y) in 1024x768 units.
// Construct Color after the arrays; assign it later to preserve EH and store scheduling.
void PlayerNameMenu::DrawPlate(float x, float y)
{
    HudPoint uv[4];
    HudPoint pos[4];
    Color color;
    pos[0].x = pos[3].x = g_screenScaleX * x;
    uv[0].x = uv[3].x = 0.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].y = pos[1].y = g_screenScaleY * y;
    color.value = -1;
    pos[1].x = pos[2].x = (x + 512.0f) * g_screenScaleX;
    pos[2].y = pos[3].y = (y + 256.0f) * g_screenScaleY;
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
        g_unlockState[0xd] = -1;
        g_unlockState[0xe] = -1;
        g_expertUnlocked = 1;
        g_arcadeExpertUnlocked = 1;
        g_unlockState[0] = 5;
        g_unlockState[1] = 5;
        for (int i = 2; i < 7; i++) {
            g_unlockState[i] = 6;
            g_unlockState[i + 5] = 2;
        }
        g_unlockState[2] = 8;
        return 1;
    }
    if (strcmp(name, "QUALIFY") == 0) {
        g_qualifyRequired = g_qualifyRequired == 0;
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x43f9b0
// SYMBOL: _$E23
typedef void Generated_43f9b0();

// FUNCTION: RALLYTROPHY 0x43f9d0
// SYMBOL: _$E22
typedef void Generated_43f9d0();

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
void PlayerNameMenu::Draw(int) {}
