// Languages and the game's text table, loaded from a simple text format:
// statements end with ';', '#' starts a comment, words are separated by
// whitespace, ',', '{' or '}'.
#include "rallytrophy.h"
#include "statement_reader.h"

// Private to this file.
extern int DAT_00507b6c;          /* current language */
extern int DAT_00507e40;          /* language count */

// FUNCTION: RALLYTROPHY 0x404d50
// original: FUN_00404d50
// Reads data/language/language.ini: the language count and, per language, its name, initials and id.
// Was: NONMATCHING. 822 bytes (70 differing): `int ones = number % 10;` next to `tens` and the interleaved name/initials/id digit
// stores fixed the size (was 818). Left: the original keeps the zero constant and the string-array offset in ebp,
// the digit quotient in ebx (ours: ebx/ecx) and stores both digits before the first GetString call.
// 2026-12-03 tried: char digit locals, chained stores, grouped tens/ones stores (821), id/initials/name order.
// 2026-12-04 (rung 9): exact with `tens`/`ones` computed from `(i + 1)` directly; the `number` local alone moved
// the zero/offset register to ebx and the quotient to ecx (our build had 1.00's allocation, v100.py).
void FUN_00404d50()
{
    Config config;
    config.Define(DAT_004f2598, 0x3d);
    config.Load("data/language/language.ini", true, false, 0);
    DAT_00507e40 = config.GetInt("NumLanguages");
    char nameKey[] = "LanguageName00";
    char initialsKey[] = "LanguageInitials00";
    char idKey[] = "LanguageId00";
    for (int i = 0; i < DAT_00507e40; i++) {
        int tens = (i + 1) / 10;
        int ones = (i + 1) % 10;
        nameKey[12] = '0' + tens;
        nameKey[13] = '0' + ones;
        initialsKey[16] = '0' + tens;
        initialsKey[17] = '0' + ones;
        idKey[10] = '0' + tens;
        idKey[11] = '0' + ones;
        DAT_00507d00[i] = config.GetString(nameKey);
        DAT_00507bc0[i] = config.GetString(initialsKey);
        DAT_00507b70[i] = config.GetInt(idKey);
    }
    config.Close();
}
// FUNCTION: RALLYTROPHY 0x405090
// Loads the texts of a language from data/language/language_<name>.txt, one per line.
void FUN_00405090(int language)
{
    DAT_00507b6c = language;
    std::string path("data/language/language_");
    path += DAT_00507d00[language].c_str();
    path += ".txt";
    File file;
    file.Open(path.c_str(), 0x81);
    for (int i = 0; i < 0x1a3; i++) {
        file.ReadLine(DAT_005070e0, sizeof(DAT_005070e0));
        int length = strlen(DAT_005070e0);
        if (length > 0) {
            DAT_005074e0[i] = new char[length + 1];
            strcpy(DAT_005074e0[i], DAT_005070e0);
        }
    }
    file.Close();
    DAT_00507e44 = 1;
}

// FUNCTION: RALLYTROPHY 0x4052f0
// Frees the texts of the current language.
void FUN_004052f0(void)
{
    if (DAT_00507e44) {
        DAT_00507e44 = 0;
        for (int i = 0; i < 0x1a3; i++) {
            delete DAT_005074e0[i];
        }
    }
}

// FUNCTION: RALLYTROPHY 0x405330
const char* FUN_00405330(int index)
{
    return DAT_00507d00[index].c_str();
}

// FUNCTION: RALLYTROPHY 0x405350
int FUN_00405350(void)
{
    return DAT_00507e40;
}

// FUNCTION: RALLYTROPHY 0x405360
const char* FUN_00405360(int index)
{
    return DAT_00507bc0[index].c_str();
}

// FUNCTION: RALLYTROPHY 0x405380
const char* FUN_00405380(int index)
{
    return DAT_005074e0[index];
}

// FUNCTION: RALLYTROPHY 0x405390
int FUN_00405390(void)
{
    return DAT_00507b6c;
}

// FUNCTION: RALLYTROPHY 0x4053a0
int FUN_004053a0(int index)
{
    return DAT_00507b70[index];
}

// FUNCTION: RALLYTROPHY 0x4053e0
// Word separators of the text format.
int FUN_004053e0(char c)
{
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == ',' || c == '{' || c == '}') {
        return 1;
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x405410
// Skips the rest of the line (comments).
void FUN_00405410(void)
{
    char c = 0;
    while (DAT_00508284 < DAT_00508288) {
        if (c == '\n') {
            break;
        }
        c = DAT_0050828c[DAT_00508284++];
    }
}

// FUNCTION: RALLYTROPHY 0x405440
// Reads the next ';'-terminated statement into DAT_00507e84; returns its length.
int FUN_00405440(void)
{
    DAT_00507e7c = 0;
    int started = 0;
    int length = 0;
    while (DAT_00508284 < DAT_00508288) {
        char c = DAT_0050828c[DAT_00508284++];
        if (c == ';') {
            if (started) {
                goto done;
            }
        } else if (c != '#') {
            if (started) {
                DAT_00507e84[length++] = c;
            } else if (!FUN_004053e0(c)) {
                started = 1;
                DAT_00507e84[length++] = c;
            }
        } else {
            FUN_00405410();
            if (started) {
                goto done;
            }
        }
    }
    DAT_00507e80 = 0;
    return 0;
done:
    DAT_00507e84[length] = 0;
    DAT_00507e80 = length;
    return length;
}

// FUNCTION: RALLYTROPHY 0x4054f0
// Before 2026-12-03: same loop as the original, differing only in where edi/ebx are pushed and the early-out epilogue (129 vs 130 bytes).
// 2026-12-03 tried: early return, i = pos before/inside the test, p before the test, for/pre-increment loop forms:
// any form that assigns i before the test merges i with pos in edi (120 bytes, no lea), so the base form stays.
// 2026-12-03 (rung 2): exact with early return, `i` read from the global before the test (so edi is pushed before the
// jl) and the test/base re-reading DAT_00507e7c; `char c` declared at function scope.
// original: FUN_004054f0
// Copies the next word of the current statement into `word`; returns its length.
int __cdecl FUN_004054f0(char* word)
{
    int length = 0;
    int started = 0;
    char c;
    int i = DAT_00507e7c;
    int end = DAT_00507e80;
    if (DAT_00507e7c >= end) {
        return 0;
    }
    char* p = &DAT_00507e84[DAT_00507e7c];
    while (*p) {
        c = *p;
        i++;
        if (!FUN_004053e0(c)) {
            word[length++] = c;
            started = 1;
        } else if (started) {
            break;
        }
        p = &DAT_00507e84[i];
    }
    DAT_00507e7c = i;
    word[length] = 0;
    return length;
}
