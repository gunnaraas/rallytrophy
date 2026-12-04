// Keyboard hook state and lifetime management.
#include "rallytrophy.h"
#include <deque>

unsigned char DAT_0057bb28[0x100];
int DAT_0057bc60;
HHOOK DAT_0057bc64;
int DAT_0057bc68;
int DAT_0057bc5c;

// The original callback stores translated character input in a global deque.
extern std::deque<unsigned char> g_keyboardCharacterQueue;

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

LRESULT CALLBACK FUN_004b6f90(int code, WPARAM key, LPARAM flags);
extern LRESULT CALLBACK FUN_004b6c10(int code, WPARAM message, LPARAM data);

inline assertion_error::assertion_error(const std::string& what)
    : exception(""), m_message(what)
{
}

// FUNCTION: RALLYTROPHY 0x4b6ac0
// original: FUN_004b6ac0
T_56b0c0::T_56b0c0()
{
    if (DAT_0057ba0c < 1) {
        DWORD threadId = GetCurrentThreadId();
        DAT_0057ba08 = SetWindowsHookExA(
            WH_MOUSE, FUN_004b6c10, 0, threadId);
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
LRESULT CALLBACK FUN_004b6c10(int code, WPARAM message, LPARAM data)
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

// FUNCTION: RALLYTROPHY 0x4b6e10
// original: FUN_004b6e10
T_56b0bc::T_56b0bc()
{
    if (DAT_0057bc60 < 1) {
        memset(DAT_0057bb28, 0, sizeof(DAT_0057bb28));
        memset(DAT_0057ba28, 0, sizeof(DAT_0057ba28));

        DWORD threadId = GetCurrentThreadId();
        DAT_0057bc64 = SetWindowsHookExA(
            WH_KEYBOARD, FUN_004b6f90, 0, threadId);
        if (!DAT_0057bc64) {
            throw assertion_error("Unable to hook keyboard");
        }
        DAT_0057bc68 = 0;
    }
    DAT_0057bc60++;
}

// FUNCTION: RALLYTROPHY 0x4b6f60
T_56b0bc::~T_56b0bc()
{
    DAT_0057bc60--;
    if (DAT_0057bc60 == 0) {
        if (DAT_0057bc64) {
            UnhookWindowsHookEx(DAT_0057bc64);
        }
        DAT_0057bc64 = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4b6f90
// History: was 987 / 1011 bytes (~315 differing): ch kept in ebx early, letter/digit path falls into the inlined deque
// push_back and the switch cases jump past its zero test. Tried ternary/-32 forms, default-return, ch=0 default.
// 2026-12-04 (loop, rung 3): MATCH. `int ch = vk` declared before `upper` (mov ebx,ecx early); `upper ? int('A') : int('a')` with
// int constants (char constants give movsx/sete, `(upper?-32:0)+c` folds into the lea); the three OEM cases `goto push`
// into the `if (ch)` block (jump past the zero test) in the original's case order a-ring, a-umlaut, o-umlaut.
// WH_KEYBOARD hook: wParam = virtual key, lParam bit 31 = key released, bit 30 = was already down.
// Keeps the key-state table (bit 7 = down, bit 0 = toggle), the "pressed since last read" table and, when text input
// is on (DAT_0057bc5c), translates the key to a character (Scandinavian OEM keys) for the character queue.
LRESULT CALLBACK FUN_004b6f90(int code, WPARAM key, LPARAM flags)
{
    if (code < 0) {
        return CallNextHookEx(DAT_0057bc64, code, key, flags);
    }
    unsigned vk = key & 0xff;
    if (flags & 0x80000000) {
        unsigned char state = DAT_0057bb28[vk];
        if (state & 0x80) {
            DAT_0057bc68--;
        }
        DAT_0057bb28[vk] = state & 0x7f;
    } else if (DAT_0057bc58 || !(flags & 0x40000000)) {
        unsigned char state = DAT_0057bb28[vk];
        if (!(state & 0x80)) {
            DAT_0057bc68++;
        }
        DAT_0057bb28[vk] = (state ^ 1) | 0x80;
        DAT_0057ba28[vk] = 1;
        if (DAT_0057bc5c) {
            int ch = vk;
            int upper = (DAT_0057bb28[VK_SHIFT] & 0x80) || DAT_0057bb28[VK_CAPITAL];
            if (vk >= 'A' && vk <= 'Z') {
                ch = (upper ? int('A') : int('a')) + vk - 'A';
            } else if (vk < '0' || vk > '9') {
                switch (vk) {
                case VK_BACK:
                case VK_RETURN:
                case VK_SPACE:
                case VK_DELETE:
                    break;
                case 0xdd: // OEM key: a-ring
                    ch = upper ? -59 : -27; // 0xc5 : 0xe5
                    goto push;
                case 0xde: // OEM key: a-umlaut
                    ch = upper ? -60 : -28; // 0xc4 : 0xe4
                    goto push;
                case 0xc0: // OEM key: o-umlaut
                    ch = upper ? -42 : -10; // 0xd6 : 0xf6
                    goto push;
                default:
                    ch = 0;
                }
            }
            if (ch) {
            push:
                g_keyboardCharacterQueue.push_back((unsigned char)ch);
            }
        }
    }
    return CallNextHookEx(DAT_0057bc64, code, key, flags);
}
