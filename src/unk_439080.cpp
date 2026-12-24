// Shared HUD geometry helpers (0x439080-0x43916f).
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "hud_pair.h"

#include "font_pen.h"

// FUNCTION: RALLYTROPHY 0x439080
// original: FUN_00439080
// Returns a copy of the shared default point through a hidden pointer (cdecl). The target also keeps a dead
// zero store to its first stack slot, which the compiler emits for the by-value return of a HudPoint.
// Assembly and pseudocode: ev_1c6681c51a0e8928003868b8f4dd18ed9b27f612f657bf5dd18d4854b99dec08
HudPoint GetDefaultPoint()
{
    return FontPen::end;
}

// The standalone copy of UIRect's constructor (callers elsewhere inline it from include/unk_450ee0.h), defined on a
// layout twin so the shared inline definition stays as it is.
// 2026-12-15 (iteration 227): the layout-twin struct that stood here is A_Rect in include/hud_pair.h (the upper left corner is a Pair).
#if 0
struct A_Rect {
    A_Rect(HudPoint topLeft, HudPoint bottomRight);
    float left, top, right, bottom;
    int enabled;
};
// SYMBOL: ??0A_Rect@@QAE@VHudPoint@@0@Z
#endif

// FUNCTION: RALLYTROPHY 0x4390a0
// SYMBOL: ??0A_Rect@@QAE@UPair@@VHudPoint@@@Z
// 2026-12-19 (iteration 275): HudPoint is a typedef of Vec2, so the parameter mangles as Vec2 (the line above is the old symbol):
// SYMBOL: ??0A_Rect@@QAE@UPair@@VVec2@@@Z
// 2026-12-24 (iteration 343): the class's own constructor, out of line as its place between the functions of this file says; the layout twin A_Rect beside an inline
// constructor in unk_450ee0.h made two copies of it (tools/link.py --list folds). Previous lines: commit 34835ac4.
// SYMBOL: ??0UIRect@@QAE@VVec2@@0@Z
UIRect::UIRect(HudPoint topLeft, HudPoint bottomRight)
{
    left = topLeft.x;
    top = topLeft.y;
    right = bottomRight.x;
    bottom = bottomRight.y;
    enabled = 1;
}

// FUNCTION: RALLYTROPHY 0x4390d0
int UIRect::Contains(HudPoint point)
{
    point.x *= 1024.0f / (float)g_renderDevice->m_width;
    point.y *= 768.0f / (float)g_renderDevice->m_height;
    if (point.x <= left || point.y <= top || point.x >= right || point.y >= bottom)
        return 0;
    return 1;
}

// FUNCTION: RALLYTROPHY 0x439140
// SYMBOL: _$E24
typedef void Generated_439140();

// FUNCTION: RALLYTROPHY 0x439160
// SYMBOL: _$E23
typedef void Generated_439160();
