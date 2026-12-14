// Keyboard hook state and lifetime management.
// 2026-12-14 (TU merge): input_mouse.cpp, input_static_init.cpp and input_deque.cpp merged in, markers in address order. Evidence: the mouse code 0x4b6d00-0x4b6d60 and the _$E stubs 0x4b6dc0-0x4b6e00 sit between this file's 0x4b6c10 and 0x4b6e10 (interleave); the key queue 0x57bc28 (g_keyboardCharacterQueue) is referenced from the initialisers, the hook 0x4b6f90 and the deque COMDATs 0x4b73c0-0x4b7490. `#pragma inline_depth(0)` is restored right after the queue definition (left on, it changes the constructors' inlining; in a file's last position the hook inlines differently); the _$E anchors were rebound with renum.py (E5->E28 by reloccheck after renum.py bound a look-alike stub, E2->E25, E4->E27) and E3->E26 by hand (the atexit thunk, same bytes; renum.py could not match it). Not merged: unk_4b7390.cpp (ClearKeys 0x4b7390 and 0x4b73b0 use the same input state, and the deque COMDATs sit between them and Timer 0x4b7520; the rest of that file is likely a separate TU, lead for a later split). All 16 functions exact, no byte changes.
// 2026-12-14: ClearKeys 0x4b7390 and FUN_004b73b0 (former unk_4b7390.cpp) moved in: they use the same key-state objects 0x57ba28/0x57bc58 and sit between the hook 0x4b6f90 and the deque COMDATs 0x4b73c0.. (interleave with input.cpp).
#include "rallytrophy.h"
#include <deque>
// Mouse position helpers. Layout-local view, as used by the race-mode callers.
// VC6 STL instances used by the keyboard character queue.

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

// Keep the shared VC6 deque constructor out of the startup initializer.
#pragma inline_depth(0)
std::deque<unsigned char> g_keyboardCharacterQueue;
#pragma inline_depth()

template class std::deque<unsigned char>;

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


// FUNCTION: RALLYTROPHY 0x4b6dc0
// SYMBOL: _$E28
// original: FUN_004b6dc0
// Instruction evidence: ev_23848954be2b36fbe2cf5d0dbf09307ed5a61ce59be50689f8f3bad5a12b9b81
// and ev_0fcd12520fbe22b9fb096df7eade2259493a4134a03eb09920f19decdd8aecd1
typedef void Generated_4b6dc0();
// FUNCTION: RALLYTROPHY 0x4b6dd0
// SYMBOL: _$E25
// original: FUN_004b6dd0
// Evidence: ev_84a551c584a67e76f3b94a2967a1518713dceb1e203a79dd540b3f666184066e
typedef void Generated_4b6dd0();

// FUNCTION: RALLYTROPHY 0x4b6df0
// SYMBOL: _$E27
// original: FUN_004b6df0
// Evidence: ev_c847cd2aa3c94f51b560f9358ee1a9280b29c7154ad8c165f173e28ea1319dd2
typedef void Generated_4b6df0();

// FUNCTION: RALLYTROPHY 0x4b6e00
// SYMBOL: _$E26
// original: FUN_004b6e00
// Instruction evidence: ev_4af00e43c8acfb090bcde32cb6a3ad5464d09f8452ecd35462e52450cb12335e
// and ev_55cbb4f10a232fff7b11b6bec8ddb367676f4a417a317686a1488fefe73541c5
typedef void Generated_4b6e00();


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
// WH_KEYBOARD hook: wParam = virtual key, lParam bit 31 = key released, bit 30 = was already down.
// Keeps the key-state and "pressed since last read" tables; with text input on, queues a character (Scandinavian
// OEM keys).
// `int ch = vk` before `upper`; int constants for 'A'/'a'; the OEM cases `goto push` into the `if (ch)` block.
// History: analysis/history/input.md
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


// FUNCTION: RALLYTROPHY 0x4b7390
void T_56b0bc::ClearKeys()
{
    memset(DAT_0057ba28, 0, sizeof(DAT_0057ba28));
}

// FUNCTION: RALLYTROPHY 0x4b73b0
void FUN_004b73b0(int value)
{
    DAT_0057bc58 = value;
}

// FUNCTION: RALLYTROPHY 0x4b73c0
// SYMBOL: ??0?$deque@EV?$allocator@E@std@@@std@@QAE@ABV?$allocator@E@1@@Z
typedef void Generated_4b73c0();

// FUNCTION: RALLYTROPHY 0x4b73f0
// SYMBOL: ?_Growmap@?$deque@EV?$allocator@E@std@@@std@@IAEPAPAEI@Z
typedef void Generated_4b73f0();

// FUNCTION: RALLYTROPHY 0x4b7490
// SYMBOL: ??1?$deque@EV?$allocator@E@std@@@std@@QAE@XZ
typedef void Generated_4b7490();

