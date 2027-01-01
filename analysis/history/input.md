# Attempt history: src/input.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4b6f90 `LRESULT CALLBACK FUN_004b6f90(int code, WPARAM key, LPARAM flags)`

History: was 987 / 1011 bytes (~315 differing): ch kept in ebx early, letter/digit path falls into the inlined deque
push_back and the switch cases jump past its zero test. Tried ternary/-32 forms, default-return, ch=0 default.
2026-12-04 (loop, rung 3): MATCH. `int ch = vk` declared before `upper` (mov ebx,ecx early); `upper ? int('A') : int('a')` with
int constants (char constants give movsx/sete, `(upper?-32:0)+c` folds into the lea); the three OEM cases `goto push`
into the `if (ch)` block (jump past the zero test) in the original's case order a-ring, a-umlaut, o-umlaut.
WH_KEYBOARD hook: wParam = virtual key, lParam bit 31 = key released, bit 30 = was already down.
Keeps the key-state table (bit 7 = down, bit 0 = toggle), the "pressed since last read" table and, when text input
is on (DAT_0057bc5c), translates the key to a character (Scandinavian OEM keys) for the character queue.

## Notes moved from the source (2027-01-01)

### input.cpp, the unit and its STL instances

VC6 STL instances used by the keyboard character queue.
This file is the translation unit 0x4b6dc0..0x4b7490 (pair 0x4b7460; the deque destructor 0x4b7490 is a COMDAT placed after
it). The mouse code is src/input_mouse.cpp.

### KeyboardInput static initializer, 0x4b6dc0

Instruction evidence: ev_23848954be2b36fbe2cf5d0dbf09307ed5a61ce59be50689f8f3bad5a12b9b81
and ev_0fcd12520fbe22b9fb096df7eade2259493a4134a03eb09920f19decdd8aecd1

### KeyboardInput static initializer, 0x4b6dd0

Evidence: ev_84a551c584a67e76f3b94a2967a1518713dceb1e203a79dd540b3f666184066e

### KeyboardInput static initializer, 0x4b6df0

Evidence: ev_c847cd2aa3c94f51b560f9358ee1a9280b29c7154ad8c165f173e28ea1319dd2

### KeyboardInput static initializer, 0x4b6e00

Instruction evidence: ev_4af00e43c8acfb090bcde32cb6a3ad5464d09f8452ecd35462e52450cb12335e
and ev_55cbb4f10a232fff7b11b6bec8ddb367676f4a417a317686a1488fefe73541c5

### KeyboardInput::KeyboardInput, 0x4b6e10

The ThrowInfo behind every throw here names .?AVruntime_error@std@@.
