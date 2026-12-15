// GameSpy nonport.c portability helpers reconstructed for byte matching.
#include "rallytrophy.h"
#include <stdlib.h>
#include <string.h>
#include <winsock.h>

extern "C" {
// FUNCTION: RALLYTROPHY 0x480740
// SYMBOL: _current_time
// current_time(): milliseconds since start-up.
unsigned int current_time()
{
    return GetTickCount();
}

// FUNCTION: RALLYTROPHY 0x480780
// SYMBOL: _goastrdup
char* goastrdup(const char* source)
{
    if (!source)
        return 0;
    char* copy = (char*)malloc(strlen(source) + 1);
    if (copy)
        strcpy(copy, source);
    return copy;
}

// FUNCTION: RALLYTROPHY 0x480750
// SYMBOL: _SocketStartUp
void SocketStartUp()
{
    WSADATA data;
    WSAStartup(0x101, &data);
}

// FUNCTION: RALLYTROPHY 0x480770
// SYMBOL: _SocketShutDown
// Socket shutdown: the tail call is the WSACleanup import thunk (0x4cf7a2).
void SocketShutDown()
{
    WSACleanup();
}
}
