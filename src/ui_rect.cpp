// Shared HUD geometry helpers (0x439080-0x43916f).
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "menu_screen.h"
#include "hud_pair.h"

#include "font_pen.h"

// FUNCTION: RALLYTROPHY 0x439080
// original: FUN_00439080
// Returns a copy of the shared default point through a hidden pointer (cdecl). The target also keeps a dead
// zero store to its first stack slot, which the compiler emits for the by-value return of a HudPoint.
// Assembly and pseudocode: ev_1c6681c51a0e8928003868b8f4dd18ed9b27f612f657bf5dd18d4854b99dec08
Vec2 GetDefaultPoint()
{
    return FontPen::end;
}

// The class's own constructor, out of line as its place between the functions of this file says. The symbols with A_Rect are
// those under an earlier class name.

// FUNCTION: RALLYTROPHY 0x4390a0
// SYMBOL: ??0A_Rect@@QAE@UPair@@VHudPoint@@@Z
// SYMBOL: ??0A_Rect@@QAE@UPair@@VVec2@@@Z
// SYMBOL: ??0UIRect@@QAE@VVec2@@0@Z
UIRect::UIRect(Vec2 topLeft, Vec2 bottomRight)
{
    this->topLeft = topLeft;
    this->bottomRight = bottomRight;
    enabled = 1;
}

// FUNCTION: RALLYTROPHY 0x4390d0
int UIRect::Contains(Vec2 point)
{
    point.x *= 1024.0f / (float)g_renderDevice->m_width;
    point.y *= 768.0f / (float)g_renderDevice->m_height;
    if (point.x <= topLeft.x || point.y <= topLeft.y || point.x >= bottomRight.x || point.y >= bottomRight.y)
        return 0;
    return 1;
}

// FUNCTION: RALLYTROPHY 0x439140
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x439160
// SYMBOL: _$E23
