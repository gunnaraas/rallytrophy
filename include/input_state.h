/* The mouse, keyboard and quit state as the screen loops read and clear it. Include after rallytrophy.h and menu_screen.h.
 * 2026-12-24 (iteration 340): inferred. Each accessor is an inline call site in VC6's inline budget: with them SlotMenu::Frame (0x44ed90)
 * is exact with plain std::string, without them the budget reaches further into the string operations than in the original. The state
 * is static data of the input classes (MouseInput's cursor has the guarded destructor of a static member, src/input_mouse.cpp), so the
 * accessors were probably theirs; they are free functions here because rallytrophy.h carries symbol-count ties. The names are ours. */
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
