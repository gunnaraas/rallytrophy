// 2026-12-14 (TU split, iteration 172): second TU of the former unk_404ba0.cpp (0x403190..0x4031e0, pair 0x4031f0): the zeroed table at 0x56aeb0.
// Formerly src/unk_403190.cpp.
#include <string>
#include "hash_map.h"

// FUNCTION: RALLYTROPHY 0x403190
// 2026-12-19 (iteration 275): Zeroed403190 is DebugOverlay (previous line `Zeroed403190::Zeroed403190()`: commit 495f1c4).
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
// 2026-12-19 (iteration 275): the overlay's text pass, a thiscall member (RaceLoop calls it with ecx = 0x56aeb0) (previous line
// `void __stdcall Noop4031e0(int, int, int)`: commit 495f1c4).
// original: FUN_004031e0
void DebugOverlay::DrawDebugText(WrappedGlyphFont* text, int a, int b)
{
}

