// Languages and the game's text table, loaded from a simple text format:
// statements end with ';', '#' starts a comment, words are separated by
// whitespace, ',', '{' or '}'.
// 2026-12-14 (TU merge): language.cpp (0x404d50..0x4054f0) merged in; the file keeps the config name. Evidence: the
// statement-reader state 0x507e7c/80/84 and 0x508284/88/8c is read and written by both halves and nowhere else, so
// the objects are file-statics (0x507e7c/80 here, their externs and include/statement_reader.h removed). The other four
// (0x507e84, 0x508284/88/8c) stay extern in rallytrophy.h: removing those four lines flips StageConfigLoader::LoadConfig
// 0x411600 (9 bytes, a declaration-count reactor, see analysis/NOTES.md global-cause audit).
// language's functions sit contiguously before config's (no function-level interleave). `#define private public`
// wraps the first include of rallytrophy.h (config's std::string::_Tidy block needs it). Effect: every function stays
// exact, FUN_00404d50 included (it only broke when language went into unk_404ba0.cpp); std::operator+ 0x408fd0 is
// unchanged by the merge (328 bytes / 48 differing before and after).
// 2026-12-14 (TU split, iteration 172): language TU, 0x404c80..0x4053a0, ends with the ctype<wchar_t>::id initialiser pair 0x4053b0. The statement reader 0x4053e0.. is in
// 2026-12-14 (TU split, iteration 172): the config TU after that pair (src/config.cpp); the iteration-168 merge of the two rested on reader state that only the reader half
// 2026-12-14 (TU split, iteration 172): references, so the two halves are separate TUs again. The string arrays below and their _$E initialisers 0x404c80..0x404d20 (formerly in the
// 2026-12-14 (TU split, iteration 172): merged unk_404ba0.cpp; the pair 0x404c40 ends the replay TU just before them) belong to this TU.
#include "rallytrophy.h"

extern int DAT_00507b6c;          /* current language */
extern int DAT_00507e40;          /* language count */

// FUNCTION: RALLYTROPHY 0x404d50
// original: FUN_00404d50
// Reads data/language/language.ini: the language count and, per language, its name, initials and id.
// tens/ones are computed from (i + 1) directly; a separate `number` local changes the register allocation.
// History: analysis/history/language.md
void LoadLanguageList()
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
void LoadLanguageTexts(int language)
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
void FreeLanguageTexts(void)
{
    if (DAT_00507e44) {
        DAT_00507e44 = 0;
        for (int i = 0; i < 0x1a3; i++) {
            delete DAT_005074e0[i];
        }
    }
}

// FUNCTION: RALLYTROPHY 0x405330
const char* GetLanguageName(int index)
{
    return DAT_00507d00[index].c_str();
}

// FUNCTION: RALLYTROPHY 0x405350
int GetLanguageCount(void)
{
    return DAT_00507e40;
}

// FUNCTION: RALLYTROPHY 0x405360
const char* GetLanguageInitials(int index)
{
    return DAT_00507bc0[index].c_str();
}

// FUNCTION: RALLYTROPHY 0x405380
const char* GetText(int index)
{
    return DAT_005074e0[index];
}

// FUNCTION: RALLYTROPHY 0x405390
int GetLanguage(void)
{
    return DAT_00507b6c;
}

// FUNCTION: RALLYTROPHY 0x4053a0
int GetLanguageId(int index)
{
    return DAT_00507b70[index];
}

// 2026-12-14 (TU split): defined after the functions: defined before FUN_00404d50 the TU changes its register allocation (ebp/ebx, 70 differing
// bytes, as in iteration 167); the original lays the _$E initialisers out before the language code (0x404c80 < 0x404d50), unexplained.
std::string DAT_00507d00[20];
std::string DAT_00507bc0[20];

// Compiler-generated static-init stubs of the two arrays above (vector ctor, atexit vector dtor);
// the dummy declarations only anchor the match markers.
// FUNCTION: RALLYTROPHY 0x404c80
// SYMBOL: _$E18
void Anchor0(int);
// FUNCTION: RALLYTROPHY 0x404ca0
// SYMBOL: _$E20
void Anchor1(int);
// FUNCTION: RALLYTROPHY 0x404d00
// SYMBOL: _$E23
void Anchor2(int);
// FUNCTION: RALLYTROPHY 0x404d20
// SYMBOL: _$E25
void Anchor3(int);
