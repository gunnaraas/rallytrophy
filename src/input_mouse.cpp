// The mouse input: a thread mouse hook, shared by all MouseInput objects, that keeps the cursor position and the
// button edges.
#include "rallytrophy.h"
#include "input.h"
#include "mouse_cursor.h"

// The definitions without initializer must stay in this order for the match.
int g_rightButtonPressed;  // 0x57ba24
int g_leftButtonPressed;  // 0x57ba20
int g_rightButtonReleased;  // 0x57ba1c
int g_rightButtonDown;  // 0x57ba18
int g_leftButtonReleased;  // 0x57ba14
int g_leftButtonDown;  // 0x57ba10
int g_mouseHookUsers;  // 0x57ba0c
HHOOK g_mouseHook;  // 0x57ba08

extern LRESULT CALLBACK MouseHookProc(int code, WPARAM message, LPARAM data);

// FUNCTION: RALLYTROPHY 0x4b6ac0
MouseInput::MouseInput()
{
    if (g_mouseHookUsers < 1) {
        DWORD threadId = GetCurrentThreadId();
        g_mouseHook = SetWindowsHookExA(
            WH_MOUSE, MouseHookProc, 0, threadId);
        if (!g_mouseHook) {
            throw std::runtime_error("Unable to hook mouse");
        }
    }
    g_mouseHookUsers++;
}

// FUNCTION: RALLYTROPHY 0x4b6bf0
MouseInput::~MouseInput()
{
    g_mouseHookUsers--;
    if (g_mouseHookUsers == 0) {
        UnhookWindowsHookEx(g_mouseHook);
        g_mouseHook = 0;
    }
}

// WH_MOUSE hook: WM_MOUSEMOVE (0x200) stores the cursor; WM_LBUTTONDOWN / UP (0x201 / 0x202) and WM_RBUTTONDOWN / UP
// (0x204 / 0x205) set the button flags. The "released" flags last until the next mouse message, the "pressed" flags
// until a reader clears them.
// FUNCTION: RALLYTROPHY 0x4b6c10
LRESULT CALLBACK MouseHookProc(int code, WPARAM message, LPARAM data)
{
    if (code < 0) {
        return CallNextHookEx(g_mouseHook, code, message, data);
    }

    g_leftButtonReleased = 0;
    g_rightButtonReleased = 0;
    const MOUSEHOOKSTRUCT* info = (const MOUSEHOOKSTRUCT*)data;
    switch (message) {
    case 0x200:
        MouseState::cursor.x = (float)info->pt.x;
        MouseState::cursor.y = (float)info->pt.y;
        break;
    case 0x201:
        g_leftButtonDown = 1;
        g_leftButtonPressed = 1;
        break;
    case 0x202:
        if (g_leftButtonDown == 1) {
            g_leftButtonReleased = 1;
        }
        g_leftButtonDown = 0;
        break;
    case 0x204:
        g_rightButtonDown = 1;
        g_rightButtonPressed = 1;
        break;
    case 0x205:
        if (g_rightButtonDown == 1) {
            g_rightButtonReleased = 1;
        }
        g_rightButtonDown = 0;
        break;
    }
    return CallNextHookEx(g_mouseHook, code, message, data);
}

// FUNCTION: RALLYTROPHY 0x4b6d00
void MouseInput::SetPosition(Vec2* position)
{
    SetCursorPos((int)position->x, (int)position->y);
    MouseState::cursor = *position;
}


// The cursor position, at 0x57ba00; MouseInput::GetPosition (0x4243c0) returns its address.
// fakematch: 2026-12-19: held by MouseState, not as MouseInput's static member as in the original, which would renumber
// the `_$E` symbols of every file.
Vec2 MouseState::cursor(0, 0);

// FUNCTION: RALLYTROPHY 0x4b6d40
// SYMBOL: _$E19
// Initializer of the cursor: Vec2(0, 0).

// FUNCTION: RALLYTROPHY 0x4b6d60
// SYMBOL: _$E22
