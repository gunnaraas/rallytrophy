// 2026-12-14 (TU boundary map): split from unk_4b7390.cpp (the Timer TU ends with the ctype<wchar_t>::id initialiser pair 0x4b7640/0x4b7660;
// Formerly src/unk_4b7670.cpp.
// this TU 0x4b7670..0x4b777f ends with the pair 0x4b7780/0x4b77a0).
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x4b7670
void AnsiToWide(WCHAR* dst, const char* src, int len)
{
    if (dst && src) {
        if (len == -1) {
            len = strlen(src) + 1;
        }
        MultiByteToWideChar(CP_ACP, 0, src, -1, dst, len - 1);
        dst[len - 1] = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4b76c0
void WideToAnsi(char* dst, const WCHAR* src, int len)
{
    if (dst && src) {
        if (len == -1) {
            len = wcslen(src) + 1;
        }
        WideCharToMultiByte(CP_ACP, 0, src, -1, dst, len - 1, NULL, NULL);
        dst[len - 1] = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4b7710
void CopyAnsiToWide(WCHAR* dst, const char* src, int len)
{
    if (dst && src) {
        AnsiToWide(dst, src, len);
    }
}

// FUNCTION: RALLYTROPHY 0x4b7730
void CopyWideToAnsi(char* dst, const WCHAR* src, int len)
{
    if (dst && src) {
        WideToAnsi(dst, src, len);
    }
}

// FUNCTION: RALLYTROPHY 0x4b7750
HRESULT SetRegistryString(HKEY key, const char* name, const char* value)
{
    if (RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, strlen(value) + 1)) {
        return E_FAIL;
    }
    return S_OK;
}
