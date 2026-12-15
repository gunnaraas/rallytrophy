// Early helpers (0x401000-0x4018d0): float formatter, file cipher, replay recorder pool.
// 2026-12-14 (iteration 173): own TU: the float formatter 0x401000 (ctype<wchar_t>::id pair 0x4010e0 ends it).
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_401000.h"
#include "unk_4654f0.h"

extern float DAT_004e1330;
extern float DAT_004e1334;
extern float DAT_004e1338;
extern float DAT_004e133c;

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// Formats value as a one-decimal fixed-point string ("123.4"), leading zeros of the first two digits suppressed.
// FUNCTION: RALLYTROPHY 0x401000
void __cdecl TD_FloatToText_(char* out, float value)
{
    int n = 0;
    bool started = false;
    value = value * 10.0f;
    int v = RoundF(value);
    int d = v / 1000 % 10;
    if (d > n) {
        started = true;
        out[n++] = (char)('0' + d);
    }
    d = v / 100 % 10;
    if (started || d > 0)
        out[n++] = (char)('0' + d);
    out[n++] = (char)('0' + v / 10 % 10);
    out[n++] = '.';
    out[n++] = (char)('0' + v % 10);
    out[n] = 0;
}
