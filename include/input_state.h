// The mouse, keyboard and quit state as the screen loops read and clear it. Include after rallytrophy.h and
// menu_screen.h. The accessors are inferred and their names are ours; they must stay inline calls for the match.
// History: analysis/history/headers.md
#ifndef INPUT_STATE_H
#define INPUT_STATE_H

#include "mouse_cursor.h"

inline Vec2& GetMouseCursor() { return MouseState::cursor; }
inline int GetLeftPressed() { return g_leftButtonPressed; }
inline void SetLeftPressed(int pressed) { g_leftButtonPressed = pressed; }
inline void SetRightPressed(int pressed) { g_rightButtonPressed = pressed; }
inline int GetKeyPressed(int key) { return g_keyPressed[key]; }
inline int GetQuitRequested() { return g_quitRequested; }

#endif
