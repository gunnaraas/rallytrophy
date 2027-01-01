# Attempt history: src/language.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x404d50 `void FUN_00404d50()`

original: FUN_00404d50
Reads data/language/language.ini: the language count and, per language, its name, initials and id.
Was: NONMATCHING. 822 bytes (70 differing): `int ones = number % 10;` next to `tens` and the interleaved name/initials/id digit
stores fixed the size (was 818). Left: the original keeps the zero constant and the string-array offset in ebp,
the digit quotient in ebx (ours: ebx/ecx) and stores both digits before the first GetString call.
2026-12-03 tried: char digit locals, chained stores, grouped tens/ones stores (821), id/initials/name order.
2026-12-04 (rung 9): exact with `tens`/`ones` computed from `(i + 1)` directly; the `number` local alone moved
the zero/offset register to ebx and the quotient to ecx (our build had 1.00's allocation, v100.py).

## 0x4054f0 `int __cdecl FUN_004054f0(char* word)`

Before 2026-12-03: same loop as the original, differing only in where edi/ebx are pushed and the early-out epilogue (129 vs 130 bytes).
2026-12-03 tried: early return, i = pos before/inside the test, p before the test, for/pre-increment loop forms:
any form that assigns i before the test merges i with pos in edi (120 bytes, no lea), so the base form stays.
2026-12-03 (rung 2): exact with early return, `i` read from the global before the test (so edi is pushed before the
jl) and the test/base re-reading DAT_00507e7c; `char c` declared at function scope.
original: FUN_004054f0
Copies the next word of the current statement into `word`; returns its length.

## Notes moved from the source (2027-01-01)

### language.cpp, the unit

One original TU (0x404c80..0x4053a0), ended by the ctype<wchar_t>::id initialiser pair 0x4053b0; the string arrays
and their _$E initialisers 0x404c80..0x404d20 belong to it. The statement reader (0x4053e0 on) is in src/config.cpp.

### g_texts and g_textLine

In front of the functions, as their initialisers 0x404c80..0x404d40 show.

### LoadLanguageList, 0x404d50

With the two arrays defined in front of it, as in the original, the plain text with `number` is exact.
