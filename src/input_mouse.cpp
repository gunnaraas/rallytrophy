// Mouse position helpers. Layout-local view, as used by the race-mode callers.
// 2026-12-14 (TU split, iteration 172): the mouse half of the former merged input.cpp. Its range 0x4b6ac0..0x4b6d60 ends with the
// ctype<wchar_t>::id initialiser pair at 0x4b6d90; the keyboard code (0x4b6dc0..0x4b7490, pair at 0x4b7460) is the next TU (input.cpp).
// Merging by interleave was wrong: the _$E stubs sit after this TU's pair, not between its functions.
#include "rallytrophy.h"
#include "mouse_cursor.h"

// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
int g_rightButtonPressed;  // 0x57ba24
int g_leftButtonPressed;  // 0x57ba20
int g_rightButtonReleased;  // 0x57ba1c
int g_rightButtonDown;  // 0x57ba18
int g_leftButtonReleased;  // 0x57ba14
int g_leftButtonDown;  // 0x57ba10
int g_mouseHookUsers;  // 0x57ba0c
HHOOK g_mouseHook;  // 0x57ba08

extern LRESULT CALLBACK MouseHookProc(int code, WPARAM message, LPARAM data);

inline assertion_error::assertion_error(const std::string& what)
    : exception(""), m_message(what)
{
}

// FUNCTION: RALLYTROPHY 0x4b6ac0
// original: FUN_004b6ac0
// 2026-12-19 (iteration 275): T_56b0c0 is MouseInput (previous line `T_56b0c0::T_56b0c0()`: commit 495f1c4).
MouseInput::MouseInput()
{
    if (g_mouseHookUsers < 1) {
        DWORD threadId = GetCurrentThreadId();
        g_mouseHook = SetWindowsHookExA(
            WH_MOUSE, MouseHookProc, 0, threadId);
        if (!g_mouseHook) {
            // 2026-12-24 (tools/linkcheck.py): the ThrowInfo behind every throw here names .?AVruntime_error@std@@; was assertion_error. Previous lines: commit acb60c81.
            throw std::runtime_error("Unable to hook mouse");
        }
    }
    g_mouseHookUsers++;
}

// FUNCTION: RALLYTROPHY 0x4b6bf0
// 2026-12-19 (iteration 275): T_56b0c0 is MouseInput (previous line `T_56b0c0::~T_56b0c0()`: commit 495f1c4).
MouseInput::~MouseInput()
{
    g_mouseHookUsers--;
    if (g_mouseHookUsers == 0) {
        UnhookWindowsHookEx(g_mouseHook);
        g_mouseHook = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4b6c10
// original: FUN_004b6c10
// Instruction body plus aligned six-entry jump table match; see input-initializers.md.
LRESULT CALLBACK MouseHookProc(int code, WPARAM message, LPARAM data)
{
    if (code < 0) {
        return CallNextHookEx(g_mouseHook, code, message, data);
    }

    g_leftButtonReleased = 0;
    g_rightButtonReleased = 0;
    // 2026-12-25 (iteration 350): the hook's data is a MOUSEHOOKSTRUCT (was read as two ints). Previous lines: commit 136fa465.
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
// original: FUN_004b6d00
// 2026-12-19 (iteration 275): the point is a Vec2 (previous line `void MouseInput::SetPosition(MousePosition* position)`: commit 495f1c4).
void MouseInput::SetPosition(Vec2* position)
{
    SetCursorPos((int)position->x, (int)position->y);
    // 2026-12-19 (iteration 275): the cursor's holder (previous lines `cursor.x = position->x;`, `cursor.y = position->y;`: commit 495f1c4).
    MouseState::cursor.x = position->x;
    MouseState::cursor.y = position->y;
}


// The cursor position: a static data member of the mouse input (hence the guarded destructor), at 0x57ba00.
// 2026-12-19 (iteration 275): the cursor is a Vec2 (the initialiser 0x4b6d40 is Vec2(0, 0)) and this TU's MouseInput is the
// one of rallytrophy.h (was T_56b0c0 there). Old text:
#if 0
struct MousePosition {
    float x, y;
    MousePosition() : x(0), y(0) {}
    ~MousePosition() {}
};

class MouseInput {
public:
    void SetPosition(MousePosition* position);
    static MousePosition cursor;
};

MousePosition MouseInput::cursor;
#endif
// 2026-12-19 (iteration 275): fakematch: in the original the cursor is MouseInput's own `static Vec2 cursor;` (the guarded
// atexit destructor 0x4b6d70 is that of a static data member). It is declared on this TU-local holder instead of in
// rallytrophy.h's MouseInput because VC6 advances its `_$E` / `_$S` counter once per static data member declaration (measured
// with `static int` / `static float[2]` / `static Vec2` probes: winmain.cpp's _$E18.. become _$E19..), so the shared header
// would renumber the static-initialiser symbols of every TU (487 `// SYMBOL: _$E` anchors in 98 files) and it flips the
// LoadConfig 0x411600 / SaveGame::LoadSlot 0x44d6a0 reactors. MouseInput::GetPosition 0x4243c0 returns the same 0x57ba00.
// 2026-12-24 (iteration 343): the holder is in include/mouse_cursor.h and is the only storage: the hook and the menus had g_mouseX / g_mouseY.
// Previous lines: commit 34835ac4.
Vec2 MouseState::cursor(0, 0);

// FUNCTION: RALLYTROPHY 0x4b6d40
// original: FUN_004b6d40
// SYMBOL: _$E19
// Compiler-generated initialiser of MouseInput::cursor.

// FUNCTION: RALLYTROPHY 0x4b6d60
// SYMBOL: _$E22
