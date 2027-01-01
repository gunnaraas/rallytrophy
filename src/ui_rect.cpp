// Shared HUD geometry: the default print position and the constructor and hit test of UIRect.
#include "race.h"
#include "rallytrophy.h"
#include "menu_screen.h"
#include "hud_pair.h"

#include "font_pen.h"

// Returns where the last printed line ended (FontPen::end).
// FUNCTION: RALLYTROPHY 0x439080
// History: analysis/history/ui_rect.md
Vec2 GetDefaultPoint()
{
    return FontPen::end;
}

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

// Returns 1 if the point (in window pixels) is inside the rectangle (in the 1024 x 768 design space), else 0.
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
