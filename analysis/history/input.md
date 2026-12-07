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
