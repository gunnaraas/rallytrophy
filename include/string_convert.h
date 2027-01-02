// Conversion between ANSI and wide strings.
#ifndef STRING_CONVERT_H
#define STRING_CONVERT_H
#include <windows.h>

void AnsiToWide(WCHAR* dst, const char* src, int len);
void CopyAnsiToWide(WCHAR* dst, const char* src, int len);
void CopyWideToAnsi(char* dst, const WCHAR* src, int len);

#endif
