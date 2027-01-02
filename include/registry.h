// Writing of values to the Windows registry.
#ifndef REGISTRY_H
#define REGISTRY_H
#include <windows.h>

HRESULT SetRegistryString(HKEY key, const char* name, const char* value); // writes a string to the registry

#endif
