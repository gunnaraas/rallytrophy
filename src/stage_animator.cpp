// 2026-12-14 (TU split, iteration 172): the merged unk_4ba440.cpp held five original TUs, cut at the ctype<wchar_t>::id pairs 0x4ba5c0, 0x4baf10,
// 0x4bb100, 0x4bb140 (tools/tu/boundary_map.py). This file: 0x4bb130 alone between the pairs 0x4bb100 and 0x4bb140 (a 16-byte inline-looking constructor; no other function in its segment).
// Formerly src/unk_4bb130.cpp.
#include <string>
#include "light.h"
#include <math.h>
#include <string.h>

// FUNCTION: RALLYTROPHY 0x4bb130
// 2026-12-24 (iteration 341): StageAnimator::stamp is an int. Previous lines: commit a8c87605.
StageAnimator::StageAnimator()
{
    stamp = -1;
}
