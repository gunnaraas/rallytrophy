// Mouse position helpers. Layout-local view, as used by the race-mode callers.
// 2026-12-14 (TU split, iteration 172): the mouse half of the former merged input.cpp. Its range 0x4b6ac0..0x4b6d60 ends with the
// ctype<wchar_t>::id initialiser pair at 0x4b6d90; the keyboard code (0x4b6dc0..0x4b7490, pair at 0x4b7460) is the next TU (input.cpp).
// Merging by interleave was wrong: the _$E stubs sit after this TU's pair, not between its functions.
#include "rallytrophy.h"
#include "vec2.h"

float DAT_0057ba00;
float DAT_0057ba04;
HHOOK DAT_0057ba08;
int DAT_0057ba0c;
int DAT_0057ba10;
int DAT_0057ba14;
int DAT_0057ba18;
int DAT_0057ba1c;
int DAT_0057ba20;
int DAT_0057ba24;

extern LRESULT CALLBACK MouseHookProc(int code, WPARAM message, LPARAM data);

inline assertion_error::assertion_error(const std::string& what)
    : exception(""), m_message(what)
{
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
struct MouseState {
    static Vec2 cursor;                // 0x57ba00: MouseInput's cursor
};
Vec2 MouseState::cursor(0, 0);

// FUNCTION: RALLYTROPHY 0x4b6ac0
// original: FUN_004b6ac0
// 2026-12-19 (iteration 275): T_56b0c0 is MouseInput (previous line `T_56b0c0::T_56b0c0()`: commit 495f1c4).
MouseInput::MouseInput()
{
    if (DAT_0057ba0c < 1) {
        DWORD threadId = GetCurrentThreadId();
        DAT_0057ba08 = SetWindowsHookExA(
            WH_MOUSE, MouseHookProc, 0, threadId);
        if (!DAT_0057ba08) {
            // 2026-12-24 (tools/linkcheck.py): the ThrowInfo behind every throw here names .?AVruntime_error@std@@; was assertion_error. Previous lines: commit acb60c81.
            throw std::runtime_error("Unable to hook mouse");
        }
    }
    DAT_0057ba0c++;
}

// FUNCTION: RALLYTROPHY 0x4b6bf0
// 2026-12-19 (iteration 275): T_56b0c0 is MouseInput (previous line `T_56b0c0::~T_56b0c0()`: commit 495f1c4).
MouseInput::~MouseInput()
{
    DAT_0057ba0c--;
    if (DAT_0057ba0c == 0) {
        UnhookWindowsHookEx(DAT_0057ba08);
        DAT_0057ba08 = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4b6c10
// original: FUN_004b6c10
// Instruction body plus aligned six-entry jump table match; see input-initializers.md.
LRESULT CALLBACK MouseHookProc(int code, WPARAM message, LPARAM data)
{
    if (code < 0) {
        return CallNextHookEx(DAT_0057ba08, code, message, data);
    }

    DAT_0057ba14 = 0;
    DAT_0057ba1c = 0;
    int* point = (int*)data;
    switch (message) {
    case 0x200:
        DAT_0057ba00 = (float)point[0];
        DAT_0057ba04 = (float)point[1];
        break;
    case 0x201:
        DAT_0057ba10 = 1;
        DAT_0057ba20 = 1;
        break;
    case 0x202:
        if (DAT_0057ba10 == 1) {
            DAT_0057ba14 = 1;
        }
        DAT_0057ba10 = 0;
        break;
    case 0x204:
        DAT_0057ba18 = 1;
        DAT_0057ba24 = 1;
        break;
    case 0x205:
        if (DAT_0057ba18 == 1) {
            DAT_0057ba1c = 1;
        }
        DAT_0057ba18 = 0;
        break;
    }
    return CallNextHookEx(DAT_0057ba08, code, message, data);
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

// FUNCTION: RALLYTROPHY 0x4b6d40
// original: FUN_004b6d40
// SYMBOL: _$E19
// Compiler-generated initialiser of MouseInput::cursor.
void Anchor4b6d40();

// FUNCTION: RALLYTROPHY 0x4b6d60
// SYMBOL: _$E22
void Anchor4b6d60();

