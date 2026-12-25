// Early helpers (0x401000-0x4018d0): float formatter, file cipher, replay recorder pool.
// Formerly src/unk_401000.cpp.
// 2026-12-14 (iteration 173): own TU: the float formatter 0x401000 (ctype<wchar_t>::id pair 0x4010e0 ends it).
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "rec_pool.h"
#include "format_decimal.h"
#include "car_state.h"


// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed. Previous lines: commit a957b479.
static inline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// Formats value as a one-decimal fixed-point string ("123.4"), leading zeros of the first two digits suppressed.
// FUNCTION: RALLYTROPHY 0x401000
void __cdecl FormatOneDecimal(char* out, float value)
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
