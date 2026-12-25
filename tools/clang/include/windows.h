// mingw keeps the macros min and max from C++; VC6 defines them (and has no std::min).
#pragma once
#include_next <windows.h>
#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
#endif
