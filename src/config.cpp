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
#define private public
#include "rallytrophy.h"
#undef private

// Private to this file.
// (The reader state is referenced only from 0x404d50..0x409670; the other four objects, 0x507e84 and
// 0x508284/88/8c, stay externs in rallytrophy.h, see the header note.)
static int DAT_00507e7c;          /* read position within the current statement */
static int DAT_00507e80;          /* length of the current statement */
extern int DAT_00507b6c;          /* current language */
extern int DAT_00507e40;          /* language count */
// Key/value configuration files (.ini style), e.g. data/language/language.ini.
// private -> public only so that the block at the end of this file can name std::string::_Tidy (see there).

// FUNCTION: RALLYTROPHY 0x404d50
// original: FUN_00404d50
// Reads data/language/language.ini: the language count and, per language, its name, initials and id.
// tens/ones are computed from (i + 1) directly; a separate `number` local changes the register allocation.
// History: analysis/history/language.md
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
// original: FUN_004054f0
// Keep `i` read from the global before the test (edi pushed before the jl); assigning i = pos first merges i and pos.
// Copies the next word of the current statement into `word`; returns its length.
// History: analysis/history/language.md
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


// FUNCTION: RALLYTROPHY 0x405580
Config::Config()
{
}

// FUNCTION: RALLYTROPHY 0x4055a0
Config::~Config()
{
    Close();
}

// FUNCTION: RALLYTROPHY 0x405600
// Deletes all entries.
void Config::Close()
{
    unsigned int i = 0;
    ConfigEntry** first = m_entries.begin();
    for (; i < m_entries.size(); i++) {
        delete first[i];
    }
    m_entries.resize(0);
}

// PE observation: extracts the quoted value from the current statement and throws on a missing opening or closing quote.
// The original calls std::string::erase out of line here; inline expansion would use up the inline budget
// that the second throw below needs. A layout-free twin whose member is bound to the real erase keeps it a call.
struct ConfigStringErase {
    std::string& Erase(unsigned int pos, unsigned int count);
};
#pragma comment(linker, "/alternatename:?Erase@ConfigStringErase@@QAEAAU1@II@Z=?erase@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@II@Z")

// FUNCTION: RALLYTROPHY 0x405670
// Parses one quoted string: the text between the first two '"' characters of the statement.
// Both throws expand file_error inline like the original (1109 vs 1069 bytes); the original runs out of inline
// budget just before the second throw's filename string and calls assign() there.
// Matches with two discarded size() calls (fakematch below): they spend the inline budget so the second throw's
// filename temp stays an out-of-line assign(), as in the original.
// History: analysis/history/config.md
void Config::ParseString(ConfigStringEntry* entry)
{
    int inQuote = 0;
    int pos = DAT_00507e7c;
    // fakematch: discarded size() calls spend inline budget the original spent on something unknown (see above).
    m_entries.size();
    m_entries.size();
    if (pos >= DAT_00507e80) {
        throw file_error(m_filename, "missing string\n");
    }
    ((ConfigStringErase*)&entry->m_value)->Erase(0, std::string::npos);
    while (DAT_00507e84[pos]) {
        char c = DAT_00507e84[pos++];
        if (c == '"') {
            if (inQuote) {
                return;
            }
            inQuote = 1;
        } else if (inQuote) {
            entry->m_value += c;
        }
    }
    throw file_error(m_filename, "missing string\n");
}


// Forces the std::string/logic_error members that only other code reaches into this object.
void UseStringMembers(std::string& s, const char* c)
{
    s = c + s;
}

// Address-taking forces the out-of-line members that other code calls.
std::string& (std::string::*const g_append)(size_t, char) = &std::string::append;
std::string& (std::string::*const g_erase)(size_t, size_t) = &std::string::erase;
// _Tidy must be compiled before file_error's constructor (see 0x409390). A direct reference from this file's own
// code puts it in the first group of late instances; the references that inlined string code makes do not.
// What the original source did to get the same order is unknown.
void (std::string::*const g_tidy)(bool) = &std::string::_Tidy;

// FUNCTION: RALLYTROPHY 0x405aa0
// SYMBOL: ??0file_error@@QAE@ABV0@@Z
typedef void Generated_405aa0();

// FUNCTION: RALLYTROPHY 0x405b70
// Parses one integer token.
void Config::ParseInt(ConfigIntEntry* entry)
{
    char word[256];
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing integer value\n");
    }
    entry->m_value = atoi(word);
}

// FUNCTION: RALLYTROPHY 0x405d60
// Parses one float token.
void Config::ParseFloat(ConfigFloatEntry* entry)
{
    char word[256];
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing float value\n");
    }
    entry->m_value = (float)atof(word);
}

// FUNCTION: RALLYTROPHY 0x405f50
void Config::ParseVector2(ConfigVector2Entry* entry)
{
    char word[256];
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing Vector2 value\n");
    }
    entry->m_value.values[0] = (float)atof(word);
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing Vector2 value\n");
    }
    entry->m_value.values[1] = (float)atof(word);
}

// FUNCTION: RALLYTROPHY 0x406390
void Config::ParseVector3(ConfigVector3Entry* entry)
{
    char word[256];
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing Vector3 value\n");
    }
    entry->m_value.values[0] = (float)atof(word);
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing Vector3 value\n");
    }
    entry->m_value.values[1] = (float)atof(word);
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing Vector3 value\n");
    }
    entry->m_value.values[2] = (float)atof(word);
}

// FUNCTION: RALLYTROPHY 0x4067e0
void Config::ParseVector4(ConfigVector4Entry* entry)
{
    char word[256];
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing Vector4 value\n");
    }
    entry->m_value.values[0] = (float)atof(word);
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing Vector4 value\n");
    }
    entry->m_value.values[1] = (float)atof(word);
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing Vector4 value\n");
    }
    entry->m_value.values[2] = (float)atof(word);
    if (!FUN_004054f0(word)) {
        throw file_error(m_filename, "missing Vector4 value\n");
    }
    entry->m_value.values[3] = (float)atof(word);
}

// FUNCTION: RALLYTROPHY 0x406ce0
// Reads semicolon-terminated name = value statements into existing definitions.
int Config::Load(const char* filename, bool requireAll, bool verifyChecksum,
                 unsigned int expectedChecksum)
{
    if (!File::Exists(filename)) {
        throw std::runtime_error(std::string("storage file not found") + filename);
    }
    File file(filename, 0x81);
    DAT_00508288 = file.GetSize();
    DAT_0050828c = new char[DAT_00508288];
    file.Read(DAT_0050828c, DAT_00508288);
    if (verifyChecksum) {
        unsigned short crc = 0xdead;
        unsigned char* current = (unsigned char*)DAT_0050828c;
        for (int i = 0; i < DAT_00508288; i++) {
            crc = (unsigned short)((crc << 8) ^ DAT_004f2c10[(crc >> 8) ^ *current++]);
        }
        if (crc != expectedChecksum) {
            if (DAT_00501454) {
                throw file_error(filename, "corrupted data\n");
            }
            DAT_00501473 = 1;
        }
    }
    DAT_00508284 = 0;
    m_filename = filename;
    char word[1024];
    while (FUN_00405440()) {
        if (!FUN_004054f0(word)) {
            throw file_error(filename, "missing variable name\n");
        }
        ConfigEntry* entry = Find(word);
        if (!entry) {
            std::string message;
            message = "unknown variable '";
            message += word;
            message += "'\n";
            throw file_error(filename, message);
        }
        if (!FUN_004054f0(word) || strcmp(word, "=")) {
            throw file_error(filename, "missing '='\n");
        }
        switch (entry->m_type) {
        case 0: ParseString(static_cast<ConfigStringEntry*>(entry)); break;
        case 1: ParseInt(static_cast<ConfigIntEntry*>(entry)); break;
        case 2: ParseFloat(static_cast<ConfigFloatEntry*>(entry)); break;
        case 3: ParseVector2(static_cast<ConfigVector2Entry*>(entry)); break;
        case 4: ParseVector3(static_cast<ConfigVector3Entry*>(entry)); break;
        case 5: ParseVector4(static_cast<ConfigVector4Entry*>(entry)); break;
        }
        entry->m_assigned = 1;
    }
    // Preserve the original lifetime: the shared pointer is left dangling,
    // and parse/checksum exceptions do not free this raw buffer.
    delete DAT_0050828c;
    if (requireAll) {
        return Validate();
    }
    return 1;
}

// FUNCTION: RALLYTROPHY 0x4076c0
// Replaces the key definitions with count entries of the requested storage types.
// The inline SetType helper preserves the original constructor inlining budget.
void Config::Define(const ConfigKey* keys, int count)
{
    Close();
    for (int i = 0; i < count; i++) {
        ConfigEntry* entry;
        switch (keys[i].type) {
        case 0: entry = new ConfigStringEntry; break;
        case 1: entry = new ConfigIntEntry; break;
        case 2: entry = new ConfigFloatEntry; break;
        case 3: entry = new ConfigVector2Entry; break;
        case 4: entry = new ConfigVector3Entry; break;
        case 5: entry = new ConfigVector4Entry; break;
        default: throw std::runtime_error("illegal storage type");
        }
        entry->m_name = keys[i].name;
        entry->m_assigned = 0;
        m_entries.push_back(entry);
    }
}

// FUNCTION: RALLYTROPHY 0x4079c0
// Throws a filename-bearing missing-variable error for the first entry that was never assigned.
// The filename is the implicit const char* -> string temporary; two extra vector::size() calls before the message
// use up inline budget so VC6 keeps _Tidy out of line.
// History: analysis/history/config.md
int Config::Validate()
{
    // fakematch: discarded size() calls spend inline budget the original spent on something unknown (see above).
    m_entries.size();
    m_entries.size();
    for (unsigned int i = 0; i < m_entries.size(); i++) {
        if (!m_entries[i]->m_assigned) {
            std::string message;
            message = "missing variable '";
            message += m_entries[i]->m_name;
            message += "'\n";
            throw file_error(m_filename, message);
        }
    }
    return 1;
}

// FUNCTION: RALLYTROPHY 0x407c90
ConfigEntry* Config::Find(const char* key)
{
    unsigned int i = 0;
    ConfigEntry** first = m_entries.begin();
    for (; i < m_entries.size(); i++) {
        if (first[i]->m_name == key) {
            return first[i];
        }
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x407d50
// Direct vector indexing preserves VC6's original string-comparison inlining.
// Returns an integer value; throws if no entry has both this name and type.
int Config::GetInt(const char* key)
{
    unsigned int i = 0;
    for (; i < m_entries.size(); i++) {
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == 1) {
            return static_cast<ConfigIntEntry*>(m_entries[i])->m_value;
        }
    }
    std::string message("missing variable '");
    message += key;
    message += "'\n";
    throw std::runtime_error(message);
}

// FUNCTION: RALLYTROPHY 0x407f60
float Config::GetFloat(const char* key)
{
    unsigned int i = 0;
    for (; i < m_entries.size(); i++) {
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == 2) {
            return static_cast<ConfigFloatEntry*>(m_entries[i])->m_value;
        }
    }
    std::string message("missing variable '");
    message += key;
    message += "'\n";
    throw std::runtime_error(message);
}

// FUNCTION: RALLYTROPHY 0x408170
const char* Config::GetString(const char* key)
{
    unsigned int i = 0;
    for (; i < m_entries.size(); i++) {
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == 0) {
            return static_cast<ConfigStringEntry*>(m_entries[i])->m_value.c_str();
        }
    }
    std::string message("missing variable '");
    message += key;
    message += "'\n";
    throw std::runtime_error(message);
}

// FUNCTION: RALLYTROPHY 0x408390
const ConfigVector2& Config::GetVector2(const char* key)
{
    // Retain the original local static's destructor registration, even though
    // the missing-key path throws rather than returning this default.
    static ConfigVector2 empty;
    unsigned int i = 0;
    for (; i < m_entries.size(); i++) {
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == 3) {
            return static_cast<ConfigVector2Entry*>(m_entries[i])->m_value;
        }
    }
    std::string message("missing variable '");
    message += key;
    message += "'\n";
    throw std::runtime_error(message);
}

// FUNCTION: RALLYTROPHY 0x4085e0
const ConfigVector3& Config::GetVector3(const char* key)
{
    // Retain the original local static's destructor registration, even though
    // the missing-key path throws rather than returning this default.
    static ConfigVector3 empty;
    unsigned int i = 0;
    for (; i < m_entries.size(); i++) {
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == 4) {
            return static_cast<ConfigVector3Entry*>(m_entries[i])->m_value;
        }
    }
    std::string message("missing variable '");
    message += key;
    message += "'\n";
    throw std::runtime_error(message);
}

// FUNCTION: RALLYTROPHY 0x408820
const ConfigVector4& Config::GetVector4(const char* key)
{
    // Retain the original local static's destructor registration, even though
    // the missing-key path throws rather than returning this default.
    static ConfigVector4 empty;
    unsigned int i = 0;
    for (; i < m_entries.size(); i++) {
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == 5) {
            return static_cast<ConfigVector4Entry*>(m_entries[i])->m_value;
        }
    }
    std::string message("missing variable '");
    message += key;
    message += "'\n";
    throw std::runtime_error(message);
}

// FUNCTION: RALLYTROPHY 0x408a60
// SYMBOL: ??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV?$allocator@D@1@@Z
// string(const allocator&)
typedef void Inst_408a60();

// FUNCTION: RALLYTROPHY 0x408a80
// SYMBOL: ??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV01@@Z
// string(const string&)
typedef void Inst_408a80();
void CopyFileError(file_error* dest, const file_error& source)
{
    new (dest) file_error(source);
}

// FUNCTION: RALLYTROPHY 0x408ba0
// SYMBOL: ??0logic_error@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@@Z
typedef void Generated_408ba0();
#pragma inline_depth(0)
#pragma auto_inline(off)
void ConstructLogicError(std::logic_error* dest, const std::string& message)
{
    new (dest) std::logic_error(message);
}

#pragma auto_inline(on)
#pragma inline_depth()


// FUNCTION: RALLYTROPHY 0x408d10
// SYMBOL: ?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ID@Z
// string::append(size_t, char)
typedef void Inst_408d10();

// FUNCTION: RALLYTROPHY 0x408de0
// SYMBOL: ?erase@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@II@Z
// string::erase(pos, n)
typedef void Inst_408de0();

// FUNCTION: RALLYTROPHY 0x408ef0
// SYMBOL: ?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z
// string::append(const string&, pos, n)
typedef void Inst_408ef0();

// NONMATCHING: RALLYTROPHY 0x408fd0
// Built 328 vs original 347 bytes: epilogues are not cloned any more. This instance matched only while Validate was a
// naked body (a function after a naked one clones epilogues, see analysis/NOTES.md); with Validate in C++ it does not.
// 2026-12-03 (cf, ~50 compiles, no gain): trivial/naked-asm function before the use site, use site moved to file top/end or
// between every function, explicit instantiation, address-of operator+ (g_plus) at three spots, optimize/inline pragmas
// (file-level and around the use): still 328; the late instance ignores pragmas and ordering. 0x409130/0x409260 clone fine.
// 2026-12-06 (rung 10, ~60 compiles): cause found, not fixed. VC6 clones these epilogues only when the function compiled
// IMMEDIATELY before it has a catch handler (std::string::_Copy's try/catch, or any try/catch function; a naked one too):
// minis `h calls s._Copy(); f returns c + s` give 347 bytes, with any other predecessor 328. 1.00 has 328 as well, so
// 1.01 changed the late order. The original's late block is ...append(str,pos,n) [_Copy etc., folded], op+ x3, then
// file_error ctor, compare, _G/~file_error, ConfigEntry ctor; ours (/YX) puts the non-template header inlines (logger,
// file_error ctor/_G/~, ~ConfigEntry, _G ConfigEntry) between _Copy and op+, and function templates always last
// (direct/non-inlined use, g_plus, top-of-file use, a try/catch template before op+ in source: all still last). With
// code before the includes (no PCH) op+1 follows _Copy and is EXACT, but every inline-dependent function breaks. Needs
// the original's emission order (non-template header inlines after the function templates), not a body change.
// 2026-12-08 (n3, ~12 compiles, NOT MERGED): exact only with an invented class. Header inlines are emitted in header declaration order (file_error ctor,
// ~ConfigEntry, ConfigEntry::_G...) before the function templates; a header-inline virtual function with try/catch
// declared after ConfigEntry (TH in statement_reader.h, referenced by MakeTH at the end of this file) becomes the predecessor of op+
// and the epilogues are cloned (347 bytes). A real original counterpart is unknown. Rejected at review: TH/MakeTH add code
// with no counterpart in the game; the lead is a REAL header inline with a catch declared after ConfigEntry.
// 2026-12-09 (rung 7, 0 compiles): types already right. The VC6 <string> template is `basic_string(_L) += _R` for operator+(const _E*, const basic_string&)
// (the overload used by `c + s`; (const string&, const char*) is 0x409130, which matches). calls.py shows the same call set as the original
// (_Grow x2, _Eos, _Xlen, assign(str,pos,n) out of line); the only delta is the 19-byte cloned epilogue (operator_delete at +0x13e vs +0x12b), so no type or overload change can help.
// 2026-12-13 (iteration 135, rung 3b, ~4 compiles): inline keyword on the use site, result via a local, address-of only (no call), explicit template instantiation: all still 328 / 48 differing bytes; cause stays the late emission order (predecessor without a catch handler).
// 2026-12-14 (iteration 157, rung 3b, ~28 compiles): EXACT. Late-block order follows definition position: a function template defined
// between <string> and rallytrophy.h (own header, address taken at file scope) is emitted right before op+ (after the
// header-inline group); one defined before <string>, after statement_reader.h, in the .cpp, or with a catch-less body
// lands elsewhere or does not help. A body with a real catch handler (operator new in try, catch(...) { delete; throw; })
// as predecessor gives the 347-byte clone. Natural fix still unknown (string::_Copy emitted last would do the same).
// 2026-12-14 merge review: NOT kept: config_guard.h adds a template instance with no counterpart in the game (same reason TH/MakeTH was rejected); the code stays NONMATCHING 328/347. Variant saved as scratchpad leads/config_opplus_guard/.
// 2026-12-14 (iteration 164, rung 3b, ~1 compile): re-read all 7 passes; the body is already the stock VC6 template (operator+ = basic_string(_L) += _R), so no library-style rewrite (Grow(len+n)/Eos) can change the 19-byte cloned epilogue; the gap is purely the emission order (predecessor needs a catch handler). No new natural lead; stopped early.
// SYMBOL: ??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@PBDABV10@@Z
// operator+(const char*, const string&)
typedef void Inst_408fd0();

// FUNCTION: RALLYTROPHY 0x409130
// SYMBOL: ??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@PBD@Z
// operator+(const string&, const char*)
typedef void Inst_409130();

// FUNCTION: RALLYTROPHY 0x409260
// SYMBOL: ??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@0@Z
// operator+(const string&, const string&)
typedef void Inst_409260();

// FUNCTION: RALLYTROPHY 0x409390
// Header-inline constructor, out-of-line copy. It matches only when two callees already have compiled bodies
// in this object by the time it is compiled, because VC6 then treats them as non-throwing and drops the EH
// state stores in front of the calls: the empty logger (an inline function in rallytrophy.h, emitted just
// before this constructor) and std::string::_Tidy (forced ahead by g_tidy at the end of this file). The
// inlined copies in Parse*/Load are compiled earlier and keep the stores, as in the original. Needs /YX,
// which moves this copy to the end of the object. Measurements: analysis/NOTES.md, "Emission order".
// SYMBOL: ??0file_error@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z
// file_error::file_error(filename, message)
typedef void Inst_409390();

// FUNCTION: RALLYTROPHY 0x409500
// SYMBOL: ?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHIIPBDI@Z
// string::compare(pos, n, const char*, n2)
typedef void Inst_409500();

// FUNCTION: RALLYTROPHY 0x409570
// SYMBOL: ??_Gfile_error@@UAEPAXI@Z
// file_error scalar deleting destructor
typedef void Inst_409570();

// FUNCTION: RALLYTROPHY 0x409590
// SYMBOL: ??1file_error@@UAE@XZ
// file_error::~file_error
typedef void Inst_409590();

// FUNCTION: RALLYTROPHY 0x409670
inline ConfigEntry::ConfigEntry()
{
    m_assigned = 0;
}
