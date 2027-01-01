// SampleHolder: releases its sound sample when destroyed.
#include <string>
#include "rallytrophy.h"
#include "stage_cell.h"

// FUNCTION: RALLYTROPHY 0x40c6f0
SampleHolder::SampleHolder() : sample(0)
{
}

// FUNCTION: RALLYTROPHY 0x40c700
SampleHolder::~SampleHolder()
{
    if (sample != 0)
        g_soundSystem->ReleaseSample(sample);
}

