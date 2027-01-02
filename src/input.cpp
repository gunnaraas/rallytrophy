// The keyboard (KeyboardInput): a hook that keeps the key states and queues typed characters. The mouse code is in
// src/input_mouse.cpp.
#include "rallytrophy.h"
#include "input.h"
#include <queue>

extern int g_keyRepeatEnabled;  // 0x57bc58

// The definitions without initializer must stay in this order for the match.
int g_keysDownCount;  // 0x57bc68
HHOOK g_keyboardHook;  // 0x57bc64
int g_keyboardHookUsers;  // 0x57bc60
int g_textInputEnabled;  // 0x57bc5c
int g_keyRepeatEnabled;  // 0x57bc58

// The characters typed while text input is on.
extern std::queue<unsigned char> g_keyboardCharacterQueue;

LRESULT CALLBACK KeyboardHookProc(int code, WPARAM key, LPARAM flags);

// 0x4b73c0 and 0x4b7490 are the constructor and destructor of this queue.
std::queue<unsigned char> g_keyboardCharacterQueue;
unsigned char g_keyStates[0x100];  // 0x57bb28: per virtual key: bit 7 = down, bit 0 toggles at every press
unsigned char g_keyPressed[0x100];  // 0x57ba28: per virtual key: 1 = pressed since the last ClearKeys

// FUNCTION: RALLYTROPHY 0x4b6dc0
// SYMBOL: _$E21
// FUNCTION: RALLYTROPHY 0x4b6dd0
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x4b6df0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x4b6e00
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x4b6e10
KeyboardInput::KeyboardInput()
{
    if (g_keyboardHookUsers < 1) {
        memset(g_keyStates, 0, sizeof(g_keyStates));
        memset(g_keyPressed, 0, sizeof(g_keyPressed));

        DWORD threadId = GetCurrentThreadId();
        g_keyboardHook = SetWindowsHookExA(
            WH_KEYBOARD, KeyboardHookProc, 0, threadId);
        if (!g_keyboardHook) {
            throw std::runtime_error("Unable to hook keyboard");
        }
        g_keysDownCount = 0;
    }
    g_keyboardHookUsers++;
}

// FUNCTION: RALLYTROPHY 0x4b6f60
KeyboardInput::~KeyboardInput()
{
    g_keyboardHookUsers--;
    if (g_keyboardHookUsers == 0) {
        if (g_keyboardHook) {
            UnhookWindowsHookEx(g_keyboardHook);
        }
        g_keyboardHook = 0;
    }
}

// WH_KEYBOARD hook: wParam = virtual key, lParam bit 31 = key released, bit 30 = was already down. Keeps the key-state
// and "pressed since last read" tables; with text input on, queues a character: letters, digits, some control keys and
// the Scandinavian OEM keys. `int ch = vk` must stay before `upper` for the match.
// FUNCTION: RALLYTROPHY 0x4b6f90
// History: analysis/history/input.md
LRESULT CALLBACK KeyboardHookProc(int code, WPARAM key, LPARAM flags)
{
    if (code < 0) {
        return CallNextHookEx(g_keyboardHook, code, key, flags);
    }
    unsigned vk = key & 0xff;
    if (flags & 0x80000000) {
        unsigned char state = g_keyStates[vk];
        if (state & 0x80) {
            g_keysDownCount--;
        }
        g_keyStates[vk] = state & 0x7f;
    } else if (g_keyRepeatEnabled || !(flags & 0x40000000)) {
        unsigned char state = g_keyStates[vk];
        if (!(state & 0x80)) {
            g_keysDownCount++;
        }
        g_keyStates[vk] = (state ^ 1) | 0x80;
        g_keyPressed[vk] = 1;
        if (g_textInputEnabled) {
            int ch = vk;
            int upper = (g_keyStates[VK_SHIFT] & 0x80) || g_keyStates[VK_CAPITAL];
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
                g_keyboardCharacterQueue.push((unsigned char)ch);
            }
        }
    }
    return CallNextHookEx(g_keyboardHook, code, key, flags);
}

// FUNCTION: RALLYTROPHY 0x4b7390
void KeyboardInput::ClearKeys()
{
    memset(g_keyPressed, 0, sizeof(g_keyPressed));
}

// FUNCTION: RALLYTROPHY 0x4b73b0
void SetKeyRepeatEnabled(int value)
{
    g_keyRepeatEnabled = value;
}

// FUNCTION: RALLYTROPHY 0x4b73c0
// SYMBOL: ??0?$queue@EV?$deque@EV?$allocator@E@std@@@std@@@std@@QAE@ABV?$allocator@E@1@@Z

// FUNCTION: RALLYTROPHY 0x4b73f0
// SYMBOL: ?_Growmap@?$deque@EV?$allocator@E@std@@@std@@IAEPAPAEI@Z

// FUNCTION: RALLYTROPHY 0x4b7490
// SYMBOL: ??1?$queue@EV?$deque@EV?$allocator@E@std@@@std@@@std@@QAE@XZ
