// DebugOverlay: its table at 0x56aeb0, which the constructor zeroes, and its empty text pass.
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

// Draws the debug text. Empty in the release build.
// FUNCTION: RALLYTROPHY 0x4031e0
void DebugOverlay::DrawDebugText(WrappedGlyphFont* text, int a, int b)
{
}
