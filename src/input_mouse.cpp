// Mouse position helpers. Layout-local view, as used by the race-mode callers.
// 2026-12-14 (TU split, iteration 172): the mouse half of the former merged input.cpp. Its range 0x4b6ac0..0x4b6d60 ends with the
// ctype<wchar_t>::id initialiser pair at 0x4b6d90; the keyboard code (0x4b6dc0..0x4b7490, pair at 0x4b7460) is the next TU (input.cpp).
// Merging by interleave was wrong: the _$E stubs sit after this TU's pair, not between its functions.
#include "rallytrophy.h"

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

// FUNCTION: RALLYTROPHY 0x4b6ac0
// original: FUN_004b6ac0
T_56b0c0::T_56b0c0()
{
    if (DAT_0057ba0c < 1) {
        DWORD threadId = GetCurrentThreadId();
        DAT_0057ba08 = SetWindowsHookExA(
            WH_MOUSE, MouseHookProc, 0, threadId);
        if (!DAT_0057ba08) {
            throw assertion_error("Unable to hook mouse");
        }
    }
    DAT_0057ba0c++;
}

// FUNCTION: RALLYTROPHY 0x4b6bf0
T_56b0c0::~T_56b0c0()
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
void MouseInput::SetPosition(MousePosition* position)
{
    SetCursorPos((int)position->x, (int)position->y);
    cursor.x = position->x;
    cursor.y = position->y;
}

// FUNCTION: RALLYTROPHY 0x4b6d40
// original: FUN_004b6d40
// SYMBOL: _$E19
// Compiler-generated initialiser of MouseInput::cursor.
void Anchor4b6d40();

// FUNCTION: RALLYTROPHY 0x4b6d60
// SYMBOL: _$E22
void Anchor4b6d60();

