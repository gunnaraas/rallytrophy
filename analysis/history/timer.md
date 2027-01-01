# Attempt history: src/timer.cpp

## Notes moved from the source (2027-01-01)

### static members of Timer

The definitions without initialiser are in the original's order: with a precompiled header the compiler lays them out
from the last to the first.

### unit border after Timer::GetCycles (0x4b7620)

The string and registry helpers from 0x4b7670 on are string_convert.cpp: the ctype<wchar_t>::id initialiser pair
0x4b7640/0x4b7660 lies between Timer::GetCycles 0x4b7620 and 0x4b7670, so they are two units.
