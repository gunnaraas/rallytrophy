// A translation unit of its own (0x403190..0x4031e0, ctype pair 0x4031f0): the zeroed table at 0x56aeb0.
#include <string>
#include "hash_map.h"

// FUNCTION: RALLYTROPHY 0x403190
DebugOverlay::DebugOverlay()
{
    a = 0;
    for (int i = 0; i < 8; i++) {
        b[i] = 0;
        for (int j = 0; j < 13; j++)
            d[i][j] = 0;
    }
    for (int j = 0; j < 13; j++)
        c[j] = 0;
}

// FUNCTION: RALLYTROPHY 0x4031e0
// The overlay's text pass, a thiscall member (RaceLoop calls it with ecx = 0x56aeb0).
// original: FUN_004031e0
void DebugOverlay::DrawDebugText(WrappedGlyphFont* text, int a, int b)
{
}
