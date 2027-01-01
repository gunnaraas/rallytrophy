// CStr: a heap string held by one char*.
#include <string.h>
#include <stdlib.h>
#include "draw_queue_includes.h"


// Frees the held string.
// FUNCTION: RALLYTROPHY 0x4bc8b0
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
    return p ? p : "NULL";
}

CStr::CStr() : p(0) {}
