/* The mouse cursor in window pixels, 0x57ba00: written by the mouse hook and by MouseInput::SetPosition (src/input_mouse.cpp), read by the menus.
 * 2026-12-24 (iteration 343): one variable for all. It had two storages (g_mouseX / g_mouseY and MouseState::cursor), so SetPosition did not reach the menus.
 * In the original it is a static member of MouseInput (rallytrophy.h). It has a holder and a header of its own because every declaration of a static member
 * advances VC6's `_$E` / `_$S` counter: only the files that use the cursor include this. */
#ifndef MOUSE_CURSOR_H
#define MOUSE_CURSOR_H

#include "vec2.h"

struct MouseState {
    static Vec2 cursor;                // 0x57ba00
};

#endif
