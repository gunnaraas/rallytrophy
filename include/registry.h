// The registry key of the game, and writing to it (string_convert.cpp).
#ifndef REGISTRY_H
#define REGISTRY_H
#include <windows.h>

extern HKEY g_registryKey;        // 0x56b0a8: HKLM\Software\Bugbear\Rally Trophy

HRESULT SetRegistryString(HKEY key, const char* name, const char* value);

#endif
