// 2026-12-14 (TU split, iteration 172): TU 0x40c6f0..0x40c700 (pair 0x40c750), split from the Stage module: SampleHolder.
#include <string>
#include "rallytrophy.h"
#include "unk_40c280.h"

// FUNCTION: RALLYTROPHY 0x40c6f0
SampleHolder::SampleHolder() : sample(0)
{
}

// FUNCTION: RALLYTROPHY 0x40c700
// The header's empty-destructor members reproduce the original SEH state 4; the true owner class is still unknown.
SampleHolder::~SampleHolder()
{
    if (sample != 0)
        g_soundSystem->ReleaseSample((Sample*)sample);
}

