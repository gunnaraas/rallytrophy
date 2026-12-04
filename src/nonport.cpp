// GameSpy nonport.c portability helpers reconstructed for byte matching.
#include "rallytrophy.h"
#include <stdlib.h>
#include <string.h>
#include <winsock.h>

extern "C" {
// FUNCTION: RALLYTROPHY 0x480740
// SYMBOL: _FUN_00480740
// current_time(): milliseconds since start-up.
unsigned int FUN_00480740()
{
    return GetTickCount();
}

// FUNCTION: RALLYTROPHY 0x480780
// SYMBOL: _FUN_00480780
char* FUN_00480780(const char* source)
{
    if (!source)
        return 0;
    char* copy = (char*)malloc(strlen(source) + 1);
    if (copy)
        strcpy(copy, source);
    return copy;
}

// FUNCTION: RALLYTROPHY 0x480750
// SYMBOL: _FUN_00480750
void FUN_00480750()
{
    WSADATA data;
    WSAStartup(0x101, &data);
}

// FUNCTION: RALLYTROPHY 0x480770
// SYMBOL: _FUN_00480770
// Socket shutdown: the tail call is the WSACleanup import thunk (0x4cf7a2).
void FUN_00480770()
{
    WSACleanup();
}
}
