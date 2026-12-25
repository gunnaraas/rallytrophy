// MenuScreen base class (0x437ea0-0x43907f): ten file-scope colour objects, the MenuScreen methods, and the module-end
// stub. Map: analysis/range-437ea0.md. Group A prefix: GA_.
// Formerly src/unk_437ea0.cpp.
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "hud_pair.h"
// HitTest destroys its by-value point, as well as the point passed to Contains.
#if 0
#define HITPOINT_DEFINED
class HitPoint {
public:
    HitPoint(const HudPoint& other);
    ~HitPoint() {}
    float x, y;
};
#endif
#include "menu_screen.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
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

// ---- Group A: static colours (original: 0x437ea0-0x4381b4) ----
// Ten file-scope colour objects with an inline constructor and an empty destructor: each gives four `_$E` COMDATs
// (initialiser, constructor, atexit registration, guarded destructor thunk). Other modules see them as plain DWORDs
// (DAT_00508c0c ...), so the objects have file-local type names here.
// Static data members of one class: their guard bits share the bytes 0x508be4/0x508be5 and the destructor thunks set them.
// 2026-12-24 (iteration 343): TextColors of include/text_colors.h, which the users include (was GA_Colors and nine DWORDs elsewhere).
// 2026-12-24 (iteration 348): the original has the two guard bytes behind all ten colours (0x508be4, 0x508be5), ours stand between them. Tested with small
// sources: the compiler does that when a function in front of these lines names the colours in this order; no such function is in the image (the linker
// dropped it, or it was inline), so the difference stays.
Color TextColors::selected(0xffeaf1f7);
Color TextColors::unavailable(0xffa0a0a0);
Color TextColors::item(0xff000000);
Color TextColors::unk508c00(0xff000000);
Color TextColors::title(0x35ffffff);
Color TextColors::splitAhead(0xff90c04b);
Color TextColors::splitBehind(0xffd14a4f);
Color TextColors::localPlayer(0xffffa62a);
Color TextColors::otherHuman(0xffffd79b);
Color TextColors::leader(0xffd14a4f);

// Generated code of the ten colour members: per object the initialiser (10 bytes), the constructor (11), the atexit
// registration (12) and the guarded destructor thunk (21), in address order. The `_$E` numbers depend on the whole TU:
// re-read them from the symbol list after merging with the other groups.

// ---- from group draft Q2 ----

// ---- from group draft Q3 ----

// ---- from group draft O4 ----
static float g_sliderWidth = 400.0f;       // 0x4f8ce0: slider width (plain static: the original multiplies const * scale)


// ---- from group draft Q5 ----

// ---- from group draft Q6 ----

// ---- from group draft O7 ----
// 2026-12-24 (iteration 340): G_Point / HudPoint_Default were Vec2 and GetDefaultPoint (include/unk_481390.h). Previous lines: commit a8c87605.


// ---- from group draft Q8 ----

// FUNCTION: RALLYTROPHY 0x437ea0
// SYMBOL: _$E32

// FUNCTION: RALLYTROPHY 0x437eb0
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x437ec0
// SYMBOL: _$E31

// FUNCTION: RALLYTROPHY 0x437ed0
// SYMBOL: _$E29

// FUNCTION: RALLYTROPHY 0x437ef0
// SYMBOL: _$E37

// FUNCTION: RALLYTROPHY 0x437f00
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x437f10
// SYMBOL: _$E36

// FUNCTION: RALLYTROPHY 0x437f20
// SYMBOL: _$E35

// FUNCTION: RALLYTROPHY 0x437f40
// SYMBOL: _$E42

// FUNCTION: RALLYTROPHY 0x437f50
// SYMBOL: _$E39

// FUNCTION: RALLYTROPHY 0x437f60
// SYMBOL: _$E41

// FUNCTION: RALLYTROPHY 0x437f70
// SYMBOL: _$E40

// FUNCTION: RALLYTROPHY 0x437f90
// SYMBOL: _$E47

// FUNCTION: RALLYTROPHY 0x437fa0
// SYMBOL: _$E44

// FUNCTION: RALLYTROPHY 0x437fb0
// SYMBOL: _$E46

// FUNCTION: RALLYTROPHY 0x437fc0
// SYMBOL: _$E45

// FUNCTION: RALLYTROPHY 0x437fe0
// SYMBOL: _$E52

// FUNCTION: RALLYTROPHY 0x437ff0
// SYMBOL: _$E49

// FUNCTION: RALLYTROPHY 0x438000
// SYMBOL: _$E51

// FUNCTION: RALLYTROPHY 0x438010
// SYMBOL: _$E50

// FUNCTION: RALLYTROPHY 0x438030
// SYMBOL: _$E57

// FUNCTION: RALLYTROPHY 0x438040
// SYMBOL: _$E54

// FUNCTION: RALLYTROPHY 0x438050
// SYMBOL: _$E56

// FUNCTION: RALLYTROPHY 0x438060
// SYMBOL: _$E55

// FUNCTION: RALLYTROPHY 0x438080
// SYMBOL: _$E62

// FUNCTION: RALLYTROPHY 0x438090
// SYMBOL: _$E59

// FUNCTION: RALLYTROPHY 0x4380a0
// SYMBOL: _$E61

// FUNCTION: RALLYTROPHY 0x4380b0
// SYMBOL: _$E60

// FUNCTION: RALLYTROPHY 0x4380d0
// SYMBOL: _$E67

// FUNCTION: RALLYTROPHY 0x4380e0
// SYMBOL: _$E64

// FUNCTION: RALLYTROPHY 0x4380f0
// SYMBOL: _$E66

// FUNCTION: RALLYTROPHY 0x438100
// SYMBOL: _$E65

// FUNCTION: RALLYTROPHY 0x438120
// SYMBOL: _$E73

// FUNCTION: RALLYTROPHY 0x438130
// SYMBOL: _$E69

// FUNCTION: RALLYTROPHY 0x438140
// SYMBOL: _$E72

// FUNCTION: RALLYTROPHY 0x438150
// SYMBOL: _$E70

// FUNCTION: RALLYTROPHY 0x438170
// SYMBOL: _$E78

// FUNCTION: RALLYTROPHY 0x438180
// SYMBOL: _$E75

// FUNCTION: RALLYTROPHY 0x438190
// SYMBOL: _$E77

// FUNCTION: RALLYTROPHY 0x4381a0
// SYMBOL: _$E76

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x4381c0
MenuScreen::MenuScreen()
    : m_items()
{
    m_state = 0;
    m_game = 0;
    m_selected = 0;
}

// FUNCTION: RALLYTROPHY 0x4381f0
// SYMBOL: ??_GMenuScreen@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x438210
MenuScreen::~MenuScreen()
{
}

// original: DrawCellA
// FUNCTION: RALLYTROPHY 0x438240
// Lever: plain per-point stores (`pos[i].x = x; pos[i].y = y;`), not chained assignments - chains made VC6 copy x/y (+2 bytes).
// original: DrawCellA
// Draws the left arrow cell (w x h at x, y) from the menu items sprite; `flag` picks the lit half of the atlas.
void MenuScreen::DrawCellA(float x, float y, float w, float h, Color color, int flag)
{
    Vec2 uv[4];
    Vec2 pos[4];
    float u = flag ? 0.25f : 0.0f;
    uv[0].x = uv[3].x = u;
    uv[0].y = uv[1].y = 0.5f;
    uv[1].x = uv[2].x = u + 0.125f;
    uv[2].y = uv[3].y = 0.75f;
    pos[0].x = x; pos[0].y = y;
    pos[1].x = x + w; pos[1].y = y;
    pos[2].x = x + w; pos[2].y = y + h;
    pos[3].x = x; pos[3].y = y + h;
#if 0 // 2026-12-16 (iteration 248): MenuGame is Game: the interim view cast is gone
    DAT_0056b0ac->vf35((Sprite*)((Game*)m_game)->GetMenuItems()); // 2026-12-15 (iteration 241): interim view cast: MenuGame (m_game) is a view of the Game; was `(GameView*)`
#endif
    g_renderDevice->SetMaterial((Sprite*)m_game->GetMenuItems());
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
}

// original: DrawCellB
// FUNCTION: RALLYTROPHY 0x4383b0
// Lever: plain per-point stores (`pos[i].x = x; pos[i].y = y;`), not chained assignments - chains made VC6 copy x/y (+2 bytes).
// original: DrawCellB
// Draws the right arrow cell: the same atlas row as DrawCellA, one cell further right.
void MenuScreen::DrawCellB(float x, float y, float w, float h, Color color, int flag)
{
    Vec2 uv[4];
    Vec2 pos[4];
    float u = flag ? 0.25f : 0.0f;
    uv[0].x = uv[3].x = u + 0.125;
    uv[0].y = uv[1].y = 0.5f;
    uv[1].x = uv[2].x = u + 0.25f;
    uv[2].y = uv[3].y = 0.75f;
    pos[0].x = x; pos[0].y = y;
    pos[1].x = x + w; pos[1].y = y;
    pos[2].x = x + w; pos[2].y = y + h;
    pos[3].x = x; pos[3].y = y + h;
#if 0 // 2026-12-16 (iteration 248): MenuGame is Game: the interim view cast is gone
    DAT_0056b0ac->vf35((Sprite*)((Game*)m_game)->GetMenuItems()); // 2026-12-15 (iteration 241): interim view cast: MenuGame (m_game) is a view of the Game; was `(GameView*)`
#endif
    g_renderDevice->SetMaterial((Sprite*)m_game->GetMenuItems());
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
}

// original: DrawBar
// FUNCTION: RALLYTROPHY 0x438520
// Lever: plain per-point stores (`pos[i].x = x; pos[i].y = y;`), not chained assignments - chains made VC6 copy x/y (+2 bytes).
// Draws a slider bar (w x h at x, y): the empty bar, then the filled part for `value` (0..100) over it.
void MenuScreen::DrawBar(float x, float y, float w, float h, int value)
{
    Vec2 uv[4];
    Vec2 pos[4];
    Color color;
    uv[0].x = uv[3].x = 0.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[2].y = uv[3].y = 0.25f;
    pos[0].x = x; pos[0].y = y;
    pos[1].x = x + w; pos[1].y = y;
    pos[2].x = x + w; pos[2].y = y + h;
    pos[3].x = x; pos[3].y = y + h;
    color.value = -1;
#if 0 // 2026-12-16 (iteration 248): MenuGame is Game: the interim view cast is gone
    DAT_0056b0ac->vf35((Sprite*)((Game*)m_game)->GetMenuItems()); // 2026-12-15 (iteration 241): interim view cast: MenuGame (m_game) is a view of the Game; was `(GameView*)`
#endif
    g_renderDevice->SetMaterial((Sprite*)m_game->GetMenuItems());
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
    float fill = (value * 2.24f + 16.0f) * 0.00390625f;
    uv[0].y = uv[1].y = 0.25f;
    uv[1].x = uv[2].x = fill;
    uv[2].y = uv[3].y = 0.5f;
    pos[1].x = pos[2].x = fill * w + x;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x438700
void MenuScreen::DrawSlider(float x, float y, int value, int selected)
{
    Color white(0xffffffff);
    float w = g_screenScale.x * 32.0f;
    float h = g_screenScale.y * 32.0f;
    DrawCellA(x, y, w, h, white, selected && value > 0);
    DrawBar(x + w, y, g_sliderWidth * g_screenScale.x - w, g_screenScale.y * 32.0f, value);
    DrawCellB(g_sliderWidth * g_screenScale.x + x, y, w, h, white, selected && value < 100);
}

// FUNCTION: RALLYTROPHY 0x438810
void MenuScreen::DrawSpinner(WrappedGlyphFont* text, std::string* label, float x, float y, float w, int enabled,
                             Color color, int value, int lo, int hi)
{
    Color white;
    Color col;
    white.value = 0xffffffff;
    if (enabled)
        col = color;
    else
        col = TextColors::item.value;
    float aw = g_screenScale.x * 32.0f;
    float h = g_screenScale.y * 32.0f;
    float right = x + w;
    DrawCellA(x, y, aw, h, white, enabled && value > lo);
    x = (w * 0.5f - 16.0f) + (aw + x);
    x -= text->GetWidth(label->c_str(), 0) * 0.5f;
    text->color.value = col.value;
    text->Print(g_renderDevice, x, y, label->c_str(), 0, 1.0f, 1.0f);
    GetDefaultPoint();
    DrawCellB(right, y, aw, h, white, enabled && value < hi);
}

// FUNCTION: RALLYTROPHY 0x438990
// The -1 lives in edi because DrawCellA/DrawCellB/vf66 take Color by value (bitwise copy of `color`).
// original: FUN_00438990 (thiscall, ret 0x20; draws one icon sprite between two cell backgrounds; `text` unused)
void MenuScreen::DrawIconCell(WrappedGlyphFont* text, SpriteCell* cell, float x, float y, int selected, int icon, int a, int b)
{
    Color color;                       // slot 0x1c: white, the colour of both cell backgrounds and the icon
    Color other;                       // slot 0x18: selected/unselected colour, stored but never read
    Vec2 uv[4];
    Vec2 pos[4];
    color.value = -1;
    other.value = selected ? TextColors::selected.value : TextColors::item.value;
    float w = g_screenScale.x * 32.0f;
    float h = g_screenScale.y * 32.0f;
    DrawCellA(x, g_screenScale.y * 5.0f + y, w, h, color, selected && icon > a);
    x = w + x;
    float off = (32.0f - cell->height) * 0.5f;
    pos[0].x = pos[3].x = x;
    pos[0].y = pos[1].y = g_screenScale.y * off + y;
    pos[1].x = pos[2].x = g_screenScale.x * cell->width + x;
    pos[2].y = pos[3].y = (off + cell->height) * g_screenScale.y + y;
    uv[0].x = uv[3].x = cell->uv[0].x;
    uv[0].y = uv[1].y = cell->uv[0].y;
    uv[1].x = uv[2].x = cell->uv[1].x;
    uv[2].y = uv[3].y = cell->uv[1].y;
#if 0 // 2026-12-19 (iteration 273): SpriteCell::texture is a Sprite* (include/unk_43d770.h). Old line:
    DAT_0056b0ac->vf35((Sprite*)cell->texture);
#endif
    g_renderDevice->SetMaterial(cell->texture);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
    x = g_screenScale.x * cell->width + x;
    DrawCellB(x, g_screenScale.y * 5.0f + y, w, h, color, selected && icon < b);
}

static inline void ClampPlay(MenuScreen* g, int* value, int delta, int lo, int hi)
{
    int result;
    result = (*value += delta);
    if (result < lo) {
        *value = lo;
        g->m_game->Play(3);
    } else if (result > hi) {
        *value = hi;
        g->m_game->Play(3);
    } else {
        g->m_game->Play(0);
    }
}

// FUNCTION: RALLYTROPHY 0x438be0
// SYMBOL: ?AdjustVolume@MenuScreen@@QAEXPAHH@Z
// original: FUN_00438be0
// Evidence: ev_e5708bce5e935b3631bf65aabe4486c745e193900d58c65781c931a3c9d9eed2
// AdjustValue(value, delta, 0, 100) with the limit sound (3) at either end, the move sound (0) otherwise.
void MenuScreen::AdjustVolume(int* value, int delta)
{
    int result;
    result = (*value += delta);
    if (*value < 0) {
        *value = 0;
        m_game->Play(3);
    } else if (result > 100) {
        *value = 100;
        m_game->Play(3);
    } else {
        m_game->Play(0);
    }
}

// FUNCTION: RALLYTROPHY 0x438c40
void MenuScreen::AdjustValue(int* value, int delta, int lo, int hi)
{
    int result;
    result = (*value += delta);
    if (result < lo) {
        *value = lo;
        m_game->Play(3);
    } else if (result > hi) {
        *value = hi;
        m_game->Play(3);
    } else {
        m_game->Play(0);
    }
}

// FUNCTION: RALLYTROPHY 0x438ca0
// Lever: single combined conditions on a local copy of *value (nested ifs gave 84 bytes).
// original: FUN_00438ca0
// Evidence: ev_2ab283cfb89f84060c770854ed06878ade9425b940cbb1b45f575886fa0a0e38
// Flips a 0/1 option: delta < 0 switches it off, delta > 0 on; anything else plays the limit sound.
void MenuScreen::Toggle(int* value, int delta)
{
    int cur = *value;
    if (cur != 0 && delta < 0) {
        *value = 0;
        m_game->Play(0);
    } else if (cur == 0 && delta > 0) {
        *value = 1;
        m_game->Play(0);
    } else {
        m_game->Play(3);
    }
}

// FUNCTION: RALLYTROPHY 0x438d00
void MenuScreen::DeleteItemRects()
{
    for (unsigned int i = 0; i < m_items.size(); ++i) {
        UIRect* item = m_items[i];
        if (item) {
            item->~UIRect();
            operator delete(item);
        }
    }
    m_items.resize(0);
}

// FUNCTION: RALLYTROPHY 0x438d80
void MenuScreen::DrawToggle(WrappedGlyphFont* text, MenuLabel* labels, float x, float y, float w, int selected, int value,
                            int a, int b)
{
    DrawSelector(text, &labels[value].text, x, y, w, selected, value, a, b);
}

// FUNCTION: RALLYTROPHY 0x438dc0
// Default construction precedes white assignment to preserve VC6 EH-state scheduling.
void MenuScreen::DrawSelector(WrappedGlyphFont* text, std::string* value, float x, float y, float w, int selected,
                              int current, int lo, int hi)
{
    Color white;
    Color col;
    white.value = -1;
    col.value = selected ? TextColors::selected.value : TextColors::item.value;
    float sx = g_screenScale.x * 32.0f;
    float sy = g_screenScale.y * 32.0f;
    float right = x + w;
    DrawCellA(x, y, sx, sy, white, selected && current > lo);
    x = (x + sx) + (w * 0.5f - 16.0f);
    x -= text->GetWidth(value->c_str(), 0) * 0.5f;
    text->color.value = col.value;
    text->Print(g_renderDevice, x, y, value->c_str(), 0, 1.0f, 1.0f);
    GetDefaultPoint();
    DrawCellB(right, y, sx, sy, white, selected && current < hi);
}

// FUNCTION: RALLYTROPHY 0x438f40
void MenuScreen::DrawCursor(Vec2 position)
{
    m_game->DrawCursor(position);
}

// FUNCTION: RALLYTROPHY 0x438f90
int MenuScreen::HitTest(Vec2 position, int first, int last)
{
    int end;
    if (first == -1) {
        first = 0;
        end = (int)m_items.size() - 1;
    } else {
        end = last;
    }

    for (int i = first, stop = end + 1; i < stop; ++i) {
        if (m_items[i]->enabled) {
            if (m_items[i]->Contains(*(Vec2*)&position))
                return i;
        }
    }
    return -1;
}

// FUNCTION: RALLYTROPHY 0x439050
// SYMBOL: _$E85

// FUNCTION: RALLYTROPHY 0x439070
// SYMBOL: _$E84
