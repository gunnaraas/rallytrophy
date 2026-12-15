// 2026-12-14 (TU split, iteration 172): second TU of the former unk_404ba0.cpp (0x403190..0x4031e0, pair 0x4031f0): the zeroed table at 0x56aeb0.
#include <string>
#include "unk_402d70.h"

// FUNCTION: RALLYTROPHY 0x403190
Zeroed403190::Zeroed403190()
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
void __stdcall Noop4031e0(int, int, int)
{
}

