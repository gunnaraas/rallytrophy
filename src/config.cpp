// Key/value configuration files (.ini style), e.g. data/language/language.ini.
// private -> public only so that the block at the end of this file can name std::string::_Tidy (see there).
// 2026-12-14 (TU split, iteration 172): config TU, 0x4053e0..0x409590 and the ConfigEntry constructor COMDAT 0x409670 (after its pair 0x409640); language.cpp (0x404c80..0x4053a0)
// 2026-12-14 (TU split, iteration 172): is the TU before it. The reader state 0x507e7c/80 is only referenced from here (file-statics).
// 2026-12-14 (iteration 184): the `#define private public` / `#undef private` pair around the include is removed (VC6 accepts &std::string::_Tidy without it); with the hack <string> suppressed the ctype<wchar_t>::id guard/atexit pair (ends this TU at 0x409640/0x409660), now our object has it.
// 2026-12-22 (iteration 304): <string> ahead of rallytrophy.h (so ahead of <windows.h>): the std::string members whose bodies are compiled last then end
// with string::_Copy (try / catch, ebp frame) right before operator+ 0x408fd0, which makes operator+ exact (see there). Previous line: commit f290d75b.
#include <string>
#include "rallytrophy.h"
#include "config_type.h"

// Private to this file.
// (The reader state is referenced only from 0x404d50..0x409670; the other four objects, 0x507e84 and
// 0x508284/88/8c, stay externs in rallytrophy.h, see the header note.)
static int g_statementPos;          /* read position within the current statement */  // 0x507e7c
static int g_statementLength;          /* length of the current statement */  // 0x507e80
char g_statement[1024];  // 0x507e84
int g_parsePos;  // 0x508284
int g_parseBufferSize;  // 0x508288
char* g_parseBuffer;  // 0x50828c

// FUNCTION: RALLYTROPHY 0x4053e0
// Word separators of the text format.
int IsSeparator(char c)
{
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == ',' || c == '{' || c == '}') {
        return 1;
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x405410
// Skips the rest of the line (comments).
void SkipComment(void)
{
    char c = 0;
    while (g_parsePos < g_parseBufferSize) {
        if (c == '\n') {
            break;
        }
        c = g_parseBuffer[g_parsePos++];
    }
}

// FUNCTION: RALLYTROPHY 0x405440
// Reads the next ';'-terminated statement into DAT_00507e84; returns its length.
int ReadStatement(void)
{
    g_statementPos = 0;
    int started = 0;
    int length = 0;
    while (g_parsePos < g_parseBufferSize) {
        char c = g_parseBuffer[g_parsePos++];
        if (c == ';') {
            if (started) {
                goto done;
            }
        } else if (c != '#') {
            if (started) {
                g_statement[length++] = c;
            } else if (!IsSeparator(c)) {
                started = 1;
                g_statement[length++] = c;
            }
        } else {
            SkipComment();
            if (started) {
                goto done;
            }
        }
    }
    g_statementLength = 0;
    return 0;
done:
    g_statement[length] = 0;
    g_statementLength = length;
    return length;
}

// FUNCTION: RALLYTROPHY 0x4054f0
// original: FUN_004054f0
// Keep `i` read from the global before the test (edi pushed before the jl); assigning i = pos first merges i and pos.
// Copies the next word of the current statement into `word`; returns its length.
// History: analysis/history/language.md
int __cdecl ReadWord(char* word)
{
    int length = 0;
    int started = 0;
    char c;
    int i = g_statementPos;
    int end = g_statementLength;
    if (g_statementPos >= end) {
        return 0;
    }
    char* p = &g_statement[g_statementPos];
    while (*p) {
        c = *p;
        i++;
        if (!IsSeparator(c)) {
            word[length++] = c;
            started = 1;
        } else if (started) {
            break;
        }
        p = &g_statement[i];
    }
    g_statementPos = i;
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
// fakematch (resolved 2026-12-24, iteration 340; was 2026-12-15, iteration 223): std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// `entry->m_value.resize(0)` on the real std::string calls erase out of line by itself, so the ConfigStringErase twin is gone. Previous lines: commit 2e8ec187.

// FUNCTION: RALLYTROPHY 0x405670
// Parses one quoted string: the text between the first two '"' characters of the statement.
// Both throws expand file_error inline like the original (1109 vs 1069 bytes); the original runs out of inline
// budget just before the second throw's filename string and calls assign() there.
// History: analysis/history/config.md
void Config::ParseString(ConfigStringEntry* entry)
{
    int inQuote = 0;
    int pos = g_statementPos;
    // fakematch (resolved 2026-12-24, iteration 340): the two discarded m_entries.size() calls only paid for the erase twin below. Previous lines: commit 2e8ec187.
    if (pos >= g_statementLength) {
        throw file_error(m_filename, "missing string\n");
    }
    entry->m_value.resize(0);
    while (g_statement[pos]) {
        char c = g_statement[pos++];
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

// 2026-12-24 (iteration 343): g_erase, a pointer that forced std::string::erase, is gone: the code above calls it. Previous lines: commit 34835ac4.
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
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing integer value\n");
    }
    entry->m_value = atoi(word);
}

// FUNCTION: RALLYTROPHY 0x405d60
// Parses one float token.
void Config::ParseFloat(ConfigFloatEntry* entry)
{
    char word[256];
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing float value\n");
    }
    entry->m_value = (float)atof(word);
}

// FUNCTION: RALLYTROPHY 0x405f50
void Config::ParseVector2(ConfigVector2Entry* entry)
{
    char word[256];
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing Vector2 value\n");
    }
    entry->m_value.values[0] = (float)atof(word);
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing Vector2 value\n");
    }
    entry->m_value.values[1] = (float)atof(word);
}

// FUNCTION: RALLYTROPHY 0x406390
void Config::ParseVector3(ConfigVector3Entry* entry)
{
    char word[256];
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing Vector3 value\n");
    }
    entry->m_value.values[0] = (float)atof(word);
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing Vector3 value\n");
    }
    entry->m_value.values[1] = (float)atof(word);
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing Vector3 value\n");
    }
    entry->m_value.values[2] = (float)atof(word);
}

// FUNCTION: RALLYTROPHY 0x4067e0
void Config::ParseVector4(ConfigVector4Entry* entry)
{
    char word[256];
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing Vector4 value\n");
    }
    entry->m_value.values[0] = (float)atof(word);
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing Vector4 value\n");
    }
    entry->m_value.values[1] = (float)atof(word);
    if (!ReadWord(word)) {
        throw file_error(m_filename, "missing Vector4 value\n");
    }
    entry->m_value.values[2] = (float)atof(word);
    if (!ReadWord(word)) {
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
    g_parseBufferSize = file.GetSize();
    g_parseBuffer = new char[g_parseBufferSize];
    file.Read(g_parseBuffer, g_parseBufferSize);
    if (verifyChecksum) {
        unsigned short crc = 0xdead;
        unsigned char* current = (unsigned char*)g_parseBuffer;
        for (int i = 0; i < g_parseBufferSize; i++) {
            crc = (unsigned short)((crc << 8) ^ g_crcTable[(crc >> 8) ^ *current++]);
        }
        if (crc != expectedChecksum) {
            if (g_race.networkGame) {
                throw file_error(filename, "corrupted data\n");
            }
            g_race.dataCorrupted = 1;
        }
    }
    g_parsePos = 0;
    m_filename = filename;
    char word[1024];
    while (ReadStatement()) {
        if (!ReadWord(word)) {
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
        if (!ReadWord(word) || strcmp(word, "=")) {
            throw file_error(filename, "missing '='\n");
        }
        switch (entry->m_type) {
        case CONFIG_STRING: ParseString(static_cast<ConfigStringEntry*>(entry)); break;
        case CONFIG_INT: ParseInt(static_cast<ConfigIntEntry*>(entry)); break;
        case CONFIG_FLOAT: ParseFloat(static_cast<ConfigFloatEntry*>(entry)); break;
        case CONFIG_VECTOR2: ParseVector2(static_cast<ConfigVector2Entry*>(entry)); break;
        case CONFIG_VECTOR3: ParseVector3(static_cast<ConfigVector3Entry*>(entry)); break;
        case CONFIG_VECTOR4: ParseVector4(static_cast<ConfigVector4Entry*>(entry)); break;
        }
        entry->m_assigned = 1;
    }
    // Preserve the original lifetime: the shared pointer is left dangling,
    // and parse/checksum exceptions do not free this raw buffer.
    delete g_parseBuffer;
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
        case CONFIG_STRING: entry = new ConfigStringEntry; break;
        case CONFIG_INT: entry = new ConfigIntEntry; break;
        case CONFIG_FLOAT: entry = new ConfigFloatEntry; break;
        case CONFIG_VECTOR2: entry = new ConfigVector2Entry; break;
        case CONFIG_VECTOR3: entry = new ConfigVector3Entry; break;
        case CONFIG_VECTOR4: entry = new ConfigVector4Entry; break;
        default: throw std::runtime_error("illegal storage type");
        }
        entry->m_name = keys[i].name;
        entry->m_assigned = 0;
        m_entries.push_back(entry);
    }
}

// 2026-12-15 (iteration 219): tools/ehcheck.py: the original has maxState 12 (state 11, parent 0, no cleanup, no state store found in the body); the build has 11. Cause not found; left.
// 2026-12-15 (iteration 231, rung 0b): state 11 (parent 0 = `message` live, no cleanup, numbered after the whole throw) is the mark of an EH construct in dead code inside the if block (scratch compiles: `if (0) { G = new T(1); }` or a `new` after a `return` give a no-cleanup entry with the enclosing state as parent; Game::CreateTextRenderers 0x430cf0 has six such). After the throw, tried: `return 0;` and `m_entries.push_back(0);` (exact, no state: nothing destructible), `std::string tail;` (634 bytes, no state), the two size() calls moved after the throw (705 bytes: dead code still moves the inline budget). The dead construct also likely spent the inline budget the two size() calls stand in for; its text is unknown, so nothing landed.
// FUNCTION: RALLYTROPHY 0x4079c0
// Throws a filename-bearing missing-variable error for the first entry that was never assigned.
// The filename is the implicit const char* -> string temporary; two extra vector::size() calls before the message
// use up inline budget so VC6 keeps _Tidy out of line.
// 2026-12-23 (iteration 332): unwind data identical (maxState 12) and the two discarded size() calls are gone: the dead `new` below gives the
// original's state 11 and spends the same inline budget. Previous lines: commit b86f1ed4.
// History: analysis/history/config.md
int Config::Validate()
{
    for (unsigned int i = 0; i < m_entries.size(); i++) {
        if (!m_entries[i]->m_assigned) {
            std::string message;
            message = "missing variable '";
            message += m_entries[i]->m_name;
            message += "'\n";
            throw file_error(m_filename, message);
            // fakematch: 2026-12-23 (iteration 332): dead block found by trying; what the original had here is unknown.
            // That the original had dead code with a `new` or a string temporary here is proved by its unwind table (NOTES, iteration 231).
            if (0) {
                new std::string(message);
            }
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
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == CONFIG_INT) {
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
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == CONFIG_FLOAT) {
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
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == CONFIG_STRING) {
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
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == CONFIG_VECTOR2) {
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
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == CONFIG_VECTOR3) {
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
        if (m_entries[i]->m_name.compare(key) == 0 && m_entries[i]->m_type == CONFIG_VECTOR4) {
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
// SYMBOL: ??0runtime_error@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@@Z
typedef void Generated_408ba0();
// 2026-12-24 (iteration 343): this is the constructor of runtime_error, the base of file_error; ConstructLogicError, which forced a second copy as logic_error, is gone.
// Previous lines: commit 34835ac4.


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

// FUNCTION: RALLYTROPHY 0x408fd0
// 2026-12-22 (iteration 304): EXACT (347 bytes) with `#include <string>` as the first include of this file. c2 copies the end of a function into a jump to
// it when the copied instructions are at most 20 bytes (c2 0x1073663c); it measures them before it knows this function's own frame kind, with the flag the
// previous function left (0x107ac388: esp-relative operands count one byte more). After string::_Copy (ebp frame) the epilogue still fits.
// The include is not proven to be the original's. Previous lines: commit 9fb7134f.
// History: analysis/history/config.md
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

// The destructors of the entries that Define creates (vtables 0x4e136c..0x4e1384). The five ConfigValue types without a string share ConfigEntry's.
// 2026-12-24 (iteration 343): were NamedHolder / NamedDerived in unk_409690.cpp. Previous lines: commit 34835ac4.
// FUNCTION: RALLYTROPHY 0x409690
// SYMBOL: ??1ConfigEntry@@UAE@XZ
typedef void Generated_409690();

// FUNCTION: RALLYTROPHY 0x4096e0
// SYMBOL: ??_G?$ConfigValue@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@$0A@@@UAEPAXI@Z
typedef void Generated_4096e0();

// FUNCTION: RALLYTROPHY 0x409700
// SYMBOL: ??_GConfigEntry@@UAEPAXI@Z
typedef void Generated_409700();

// FUNCTION: RALLYTROPHY 0x409720
// SYMBOL: ??1?$ConfigValue@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@$0A@@@UAE@XZ
typedef void Generated_409720();

// The table of the CRC-16 of the config files' checksum line (polynomial 0x1021, most significant bit first).
unsigned short g_crcTable[256] = {   // 0x4f2c10
    0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50a5, 0x60c6, 0x70e7,
    0x8108, 0x9129, 0xa14a, 0xb16b, 0xc18c, 0xd1ad, 0xe1ce, 0xf1ef,
    0x1231, 0x0210, 0x3273, 0x2252, 0x52b5, 0x4294, 0x72f7, 0x62d6,
    0x9339, 0x8318, 0xb37b, 0xa35a, 0xd3bd, 0xc39c, 0xf3ff, 0xe3de,
    0x2462, 0x3443, 0x0420, 0x1401, 0x64e6, 0x74c7, 0x44a4, 0x5485,
    0xa56a, 0xb54b, 0x8528, 0x9509, 0xe5ee, 0xf5cf, 0xc5ac, 0xd58d,
    0x3653, 0x2672, 0x1611, 0x0630, 0x76d7, 0x66f6, 0x5695, 0x46b4,
    0xb75b, 0xa77a, 0x9719, 0x8738, 0xf7df, 0xe7fe, 0xd79d, 0xc7bc,
    0x48c4, 0x58e5, 0x6886, 0x78a7, 0x0840, 0x1861, 0x2802, 0x3823,
    0xc9cc, 0xd9ed, 0xe98e, 0xf9af, 0x8948, 0x9969, 0xa90a, 0xb92b,
    0x5af5, 0x4ad4, 0x7ab7, 0x6a96, 0x1a71, 0x0a50, 0x3a33, 0x2a12,
    0xdbfd, 0xcbdc, 0xfbbf, 0xeb9e, 0x9b79, 0x8b58, 0xbb3b, 0xab1a,
    0x6ca6, 0x7c87, 0x4ce4, 0x5cc5, 0x2c22, 0x3c03, 0x0c60, 0x1c41,
    0xedae, 0xfd8f, 0xcdec, 0xddcd, 0xad2a, 0xbd0b, 0x8d68, 0x9d49,
    0x7e97, 0x6eb6, 0x5ed5, 0x4ef4, 0x3e13, 0x2e32, 0x1e51, 0x0e70,
    0xff9f, 0xefbe, 0xdfdd, 0xcffc, 0xbf1b, 0xaf3a, 0x9f59, 0x8f78,
    0x9188, 0x81a9, 0xb1ca, 0xa1eb, 0xd10c, 0xc12d, 0xf14e, 0xe16f,
    0x1080, 0x00a1, 0x30c2, 0x20e3, 0x5004, 0x4025, 0x7046, 0x6067,
    0x83b9, 0x9398, 0xa3fb, 0xb3da, 0xc33d, 0xd31c, 0xe37f, 0xf35e,
    0x02b1, 0x1290, 0x22f3, 0x32d2, 0x4235, 0x5214, 0x6277, 0x7256,
    0xb5ea, 0xa5cb, 0x95a8, 0x8589, 0xf56e, 0xe54f, 0xd52c, 0xc50d,
    0x34e2, 0x24c3, 0x14a0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
    0xa7db, 0xb7fa, 0x8799, 0x97b8, 0xe75f, 0xf77e, 0xc71d, 0xd73c,
    0x26d3, 0x36f2, 0x0691, 0x16b0, 0x6657, 0x7676, 0x4615, 0x5634,
    0xd94c, 0xc96d, 0xf90e, 0xe92f, 0x99c8, 0x89e9, 0xb98a, 0xa9ab,
    0x5844, 0x4865, 0x7806, 0x6827, 0x18c0, 0x08e1, 0x3882, 0x28a3,
    0xcb7d, 0xdb5c, 0xeb3f, 0xfb1e, 0x8bf9, 0x9bd8, 0xabbb, 0xbb9a,
    0x4a75, 0x5a54, 0x6a37, 0x7a16, 0x0af1, 0x1ad0, 0x2ab3, 0x3a92,
    0xfd2e, 0xed0f, 0xdd6c, 0xcd4d, 0xbdaa, 0xad8b, 0x9de8, 0x8dc9,
    0x7c26, 0x6c07, 0x5c64, 0x4c45, 0x3ca2, 0x2c83, 0x1ce0, 0x0cc1,
    0xef1f, 0xff3e, 0xcf5d, 0xdf7c, 0xaf9b, 0xbfba, 0x8fd9, 0x9ff8,
    0x6e17, 0x7e36, 0x4e55, 0x5e74, 0x2e93, 0x3eb2, 0x0ed1, 0x1ef0,
};
