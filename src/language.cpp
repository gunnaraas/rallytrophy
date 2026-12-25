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
#include "config_type.h"

// 2026-12-25 (iteration 349): private to this file; were in include/rallytrophy.h. Previous lines: commit 136fa465.
extern char* g_texts[0x1a3]; /* texts of the current language */  // 0x5074e0
extern int g_languageIds[20];      /* language ids (PRIMARYLANGID) */  // 0x507b70
extern std::string g_languageInitials[20]; /* language initials */  // 0x507bc0
extern std::string g_languageNames[20]; /* language names */  // 0x507d00
extern ConfigKey g_languageKeys[];     /* keys of language.ini */  // 0x4f2598
extern int g_textsLoaded;          /* texts loaded */  // 0x507e44
extern char g_textLine[0x400];  /* line buffer for loading texts */  // 0x5070e0

ConfigKey g_languageKeys[61] = {   // 0x4f2598
    { "NumLanguages", CONFIG_INT },
    { "LanguageName01", CONFIG_STRING },
    { "LanguageInitials01", CONFIG_STRING },
    { "LanguageId01", CONFIG_INT },
    { "LanguageName02", CONFIG_STRING },
    { "LanguageInitials02", CONFIG_STRING },
    { "LanguageId02", CONFIG_INT },
    { "LanguageName03", CONFIG_STRING },
    { "LanguageInitials03", CONFIG_STRING },
    { "LanguageId03", CONFIG_INT },
    { "LanguageName04", CONFIG_STRING },
    { "LanguageInitials04", CONFIG_STRING },
    { "LanguageId04", CONFIG_INT },
    { "LanguageName05", CONFIG_STRING },
    { "LanguageInitials05", CONFIG_STRING },
    { "LanguageId05", CONFIG_INT },
    { "LanguageName06", CONFIG_STRING },
    { "LanguageInitials06", CONFIG_STRING },
    { "LanguageId06", CONFIG_INT },
    { "LanguageName07", CONFIG_STRING },
    { "LanguageInitials07", CONFIG_STRING },
    { "LanguageId07", CONFIG_INT },
    { "LanguageName08", CONFIG_STRING },
    { "LanguageInitials08", CONFIG_STRING },
    { "LanguageId08", CONFIG_INT },
    { "LanguageName09", CONFIG_STRING },
    { "LanguageInitials09", CONFIG_STRING },
    { "LanguageId09", CONFIG_INT },
    { "LanguageName10", CONFIG_STRING },
    { "LanguageInitials10", CONFIG_STRING },
    { "LanguageId10", CONFIG_INT },
    { "LanguageName11", CONFIG_STRING },
    { "LanguageInitials11", CONFIG_STRING },
    { "LanguageId11", CONFIG_INT },
    { "LanguageName12", CONFIG_STRING },
    { "LanguageInitials12", CONFIG_STRING },
    { "LanguageId12", CONFIG_INT },
    { "LanguageName13", CONFIG_STRING },
    { "LanguageInitials13", CONFIG_STRING },
    { "LanguageId13", CONFIG_INT },
    { "LanguageName14", CONFIG_STRING },
    { "LanguageInitials14", CONFIG_STRING },
    { "LanguageId14", CONFIG_INT },
    { "LanguageName15", CONFIG_STRING },
    { "LanguageInitials15", CONFIG_STRING },
    { "LanguageId15", CONFIG_INT },
    { "LanguageName16", CONFIG_STRING },
    { "LanguageInitials16", CONFIG_STRING },
    { "LanguageId16", CONFIG_INT },
    { "LanguageName17", CONFIG_STRING },
    { "LanguageInitials17", CONFIG_STRING },
    { "LanguageId17", CONFIG_INT },
    { "LanguageName18", CONFIG_STRING },
    { "LanguageInitials18", CONFIG_STRING },
    { "LanguageId18", CONFIG_INT },
    { "LanguageName19", CONFIG_STRING },
    { "LanguageInitials19", CONFIG_STRING },
    { "LanguageId19", CONFIG_INT },
    { "LanguageName20", CONFIG_STRING },
    { "LanguageInitials20", CONFIG_STRING },
    { "LanguageId20", CONFIG_INT },
};
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
int g_textsLoaded;  // 0x507e44
int g_languageCount;  // 0x507e40
std::string g_languageNames[20];  // 0x507d00
std::string g_languageInitials[20];  // 0x507bc0
int g_languageIds[20];  // 0x507b70
int g_currentLanguage;  // 0x507b6c

// 2026-12-24 (units): in front of the functions, as their initialisers 0x404c80..0x404d40 show. They stood behind them until
// LoadLanguageList had its `number` local.
char* g_texts[0x1a3];  // 0x5074e0
char g_textLine[0x400];  // 0x5070e0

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


// FUNCTION: RALLYTROPHY 0x404d50
// original: FUN_00404d50
// Reads data/language/language.ini: the language count and, per language, its name, initials and id.
// 2026-12-24 (units): with the two arrays defined in front of it, as in the original, the plain text with `number` is exact.
// History: analysis/history/language.md
void LoadLanguageList()
{
    Config config;
    config.Define(g_languageKeys, 0x3d);
    config.Load("data/language/language.ini", true, false, 0);
    g_languageCount = config.GetInt("NumLanguages");
    char nameKey[] = "LanguageName00";
    char initialsKey[] = "LanguageInitials00";
    char idKey[] = "LanguageId00";
    for (int i = 0; i < g_languageCount; i++) {
        int number = i + 1;
        int tens = number / 10;
        int ones = number % 10;
        nameKey[12] = '0' + tens;
        nameKey[13] = '0' + ones;
        initialsKey[16] = '0' + tens;
        initialsKey[17] = '0' + ones;
        idKey[10] = '0' + tens;
        idKey[11] = '0' + ones;
        g_languageNames[i] = config.GetString(nameKey);
        g_languageInitials[i] = config.GetString(initialsKey);
        g_languageIds[i] = config.GetInt(idKey);
    }
    config.Close();
}
// FUNCTION: RALLYTROPHY 0x405090
// Loads the texts of a language from data/language/language_<name>.txt, one per line.
void LoadLanguageTexts(int language)
{
    g_currentLanguage = language;
    std::string path("data/language/language_");
    path += g_languageNames[language].c_str();
    path += ".txt";
    File file;
    file.Open(path.c_str(), 0x81);
    for (int i = 0; i < 0x1a3; i++) {
        file.ReadLine(g_textLine, sizeof(g_textLine));
        int length = strlen(g_textLine);
        if (length > 0) {
            g_texts[i] = new char[length + 1];
            strcpy(g_texts[i], g_textLine);
        }
    }
    file.Close();
    g_textsLoaded = 1;
}

// FUNCTION: RALLYTROPHY 0x4052f0
// Frees the texts of the current language.
void FreeLanguageTexts(void)
{
    if (g_textsLoaded) {
        g_textsLoaded = 0;
        for (int i = 0; i < 0x1a3; i++) {
            delete g_texts[i];
        }
    }
}

// FUNCTION: RALLYTROPHY 0x405330
const char* GetLanguageName(int index)
{
    return g_languageNames[index].c_str();
}

// FUNCTION: RALLYTROPHY 0x405350
int GetLanguageCount(void)
{
    return g_languageCount;
}

// FUNCTION: RALLYTROPHY 0x405360
const char* GetLanguageInitials(int index)
{
    return g_languageInitials[index].c_str();
}

// FUNCTION: RALLYTROPHY 0x405380
const char* GetText(int index)
{
    return g_texts[index];
}

// FUNCTION: RALLYTROPHY 0x405390
int GetLanguage(void)
{
    return g_currentLanguage;
}

// FUNCTION: RALLYTROPHY 0x4053a0
int GetLanguageId(int index)
{
    return g_languageIds[index];
}
