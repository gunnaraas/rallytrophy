// The mouse cursor in window pixels, written by the mouse hook and MouseInput::SetPosition, read by the menus. In the
// original it is a static member of MouseInput. Only the files that use it must include this, for the match.
// History: analysis/history/headers.md
#ifndef MOUSE_CURSOR_H
#define MOUSE_CURSOR_H

#include "vec2.h"

struct MouseState {
    static Vec2 cursor;                // 0x57ba00
};

#endif
