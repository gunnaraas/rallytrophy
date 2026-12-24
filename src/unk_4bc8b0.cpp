// CStr (0x4bc8b0..0x4bc930). 2026-12-14 (iteration 173): split from the former unk_4bc680.cpp: own TU, segment 0x4bc8a1..0x4bc960 (pair 0x4bc940).
#include <string.h>
#include <stdlib.h>
#include "unk_4bc680.h"

extern const char g_nullText[];  // 0x5024f0

// FUNCTION: RALLYTROPHY 0x4bc8b0
// Frees the held string.
CStr::~CStr()
{
    operator delete(p);
}

// FUNCTION: RALLYTROPHY 0x4bc8c0
void CStr::Set(const char* s)
{
    operator delete(p);
    if (s == 0) {
        p = (char*)operator new(1); // cast: operator new returns void*
        *p = 0;
        return;
    }
    p = (char*)operator new(strlen(s) + 1);
    strcpy(p, s);
}

// FUNCTION: RALLYTROPHY 0x4bc930
const char* CStr::Get()
{
    return p ? p : g_nullText;
}

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
CStr::CStr() : p(0) {}
