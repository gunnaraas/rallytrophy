// Keyboard hook state and lifetime management.
// 2026-12-14 (TU merge): input_mouse.cpp, input_static_init.cpp and input_deque.cpp merged in, markers in address order. Evidence: the mouse code 0x4b6d00-0x4b6d60 and the _$E stubs 0x4b6dc0-0x4b6e00 sit between this file's 0x4b6c10 and 0x4b6e10 (interleave); the key queue 0x57bc28 (g_keyboardCharacterQueue) is referenced from the initialisers, the hook 0x4b6f90 and the deque COMDATs 0x4b73c0-0x4b7490. `#pragma inline_depth(0)` is restored right after the queue definition (left on, it changes the constructors' inlining; in a file's last position the hook inlines differently); the _$E anchors were rebound with renum.py (E5->E28 by reloccheck after renum.py bound a look-alike stub, E2->E25, E4->E27) and E3->E26 by hand (the atexit thunk, same bytes; renum.py could not match it). Not merged: unk_4b7390.cpp (ClearKeys 0x4b7390 and 0x4b73b0 use the same input state, and the deque COMDATs sit between them and Timer 0x4b7520; the rest of that file is likely a separate TU, lead for a later split). All 16 functions exact, no byte changes.
// 2026-12-14: ClearKeys 0x4b7390 and FUN_004b73b0 (former unk_4b7390.cpp) moved in: they use the same key-state objects 0x57ba28/0x57bc58 and sit between the hook 0x4b6f90 and the deque COMDATs 0x4b73c0.. (interleave with input.cpp).
#include "rallytrophy.h"
#include <queue>

// 2026-12-25 (iteration 349): private to this file; were in include/rallytrophy.h. Previous lines: commit 136fa465.
extern int g_keyRepeatEnabled;  // 0x57bc58
// VC6 STL instances used by the keyboard character queue.
// 2026-12-14 (TU split, iteration 172): the mouse code 0x4b6ac0..0x4b6d60 went to input_mouse.cpp (pair 0x4b6d90 ends that TU); this file is
// the TU 0x4b6dc0..0x4b7490 (pair 0x4b7460; the deque destructor 0x4b7490 is a COMDAT placed after it).


// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
int g_keysDownCount;  // 0x57bc68
HHOOK g_keyboardHook;  // 0x57bc64
int g_keyboardHookUsers;  // 0x57bc60
int g_textInputEnabled;  // 0x57bc5c
int g_keyRepeatEnabled;  // 0x57bc58

// The original callback stores translated character input in a global deque.
extern std::queue<unsigned char> g_keyboardCharacterQueue;

LRESULT CALLBACK KeyboardHookProc(int code, WPARAM key, LPARAM flags);

inline assertion_error::assertion_error(const std::string& what)
    : exception(""), m_message(what)
{
}


// 2026-12-25 (iteration 356): a std::queue, was a std::deque under `#pragma inline_depth(0)`: 0x4b73c0 and 0x4b7490 are queue's own constructor and destructor
// with the deque's expanded in them. Previous lines: commit 6ddca828.
std::queue<unsigned char> g_keyboardCharacterQueue;
unsigned char g_keyStates[0x100];  // 0x57bb28
unsigned char g_keyPressed[0x100];  // 0x57ba28

// 2026-12-24 (iteration 344): the lines that forced every member of deque<unsigned char> are gone: the original's unit emits only what its own code uses. Previous lines: commit ae1c7ca7.


// FUNCTION: RALLYTROPHY 0x4b6dc0
// SYMBOL: _$E21
// original: FUN_004b6dc0
// Instruction evidence: ev_23848954be2b36fbe2cf5d0dbf09307ed5a61ce59be50689f8f3bad5a12b9b81
// and ev_0fcd12520fbe22b9fb096df7eade2259493a4134a03eb09920f19decdd8aecd1
// FUNCTION: RALLYTROPHY 0x4b6dd0
// SYMBOL: _$E18
// original: FUN_004b6dd0
// Evidence: ev_84a551c584a67e76f3b94a2967a1518713dceb1e203a79dd540b3f666184066e

// FUNCTION: RALLYTROPHY 0x4b6df0
// SYMBOL: _$E20
// original: FUN_004b6df0
// Evidence: ev_c847cd2aa3c94f51b560f9358ee1a9280b29c7154ad8c165f173e28ea1319dd2

// FUNCTION: RALLYTROPHY 0x4b6e00
// SYMBOL: _$E19
// original: FUN_004b6e00
// Instruction evidence: ev_4af00e43c8acfb090bcde32cb6a3ad5464d09f8452ecd35462e52450cb12335e
// and ev_55cbb4f10a232fff7b11b6bec8ddb367676f4a417a317686a1488fefe73541c5


// FUNCTION: RALLYTROPHY 0x4b6e10
// original: FUN_004b6e10
KeyboardInput::KeyboardInput()
{
    if (g_keyboardHookUsers < 1) {
        memset(g_keyStates, 0, sizeof(g_keyStates));
        memset(g_keyPressed, 0, sizeof(g_keyPressed));

        DWORD threadId = GetCurrentThreadId();
        g_keyboardHook = SetWindowsHookExA(
            WH_KEYBOARD, KeyboardHookProc, 0, threadId);
        if (!g_keyboardHook) {
            // 2026-12-24 (tools/linkcheck.py): the ThrowInfo behind every throw here names .?AVruntime_error@std@@; was assertion_error. Previous lines: commit acb60c81.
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

// FUNCTION: RALLYTROPHY 0x4b6f90
// WH_KEYBOARD hook: wParam = virtual key, lParam bit 31 = key released, bit 30 = was already down.
// Keeps the key-state and "pressed since last read" tables; with text input on, queues a character (Scandinavian
// OEM keys).
// `int ch = vk` before `upper`; int constants for 'A'/'a'; the OEM cases `goto push` into the `if (ch)` block.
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

