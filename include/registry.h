// Writing to the registry (string_convert.cpp).
#ifndef REGISTRY_H
#define REGISTRY_H
#include <windows.h>

HRESULT SetRegistryString(HKEY key, const char* name, const char* value);

#endif
