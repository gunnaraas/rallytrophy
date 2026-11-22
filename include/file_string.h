#ifndef RT_FILE_STRING_H
#define RT_FILE_STRING_H

#include <string>
#include <string.h>

// Layout twin of the VC6 std::string used by File::m_name. The original expands
// erase() with _Tidy/_Grow/_Eos left out of line, which the real string would
// inline here, so the erase is written out over the twin. Same 16-byte layout.
struct FileNameString {
    char alloc;          // 0x0: empty allocator
    char* ptr;           // 0x4
    unsigned int len;    // 0x8
    unsigned int res;    // 0xc
    void Tidy(bool built);
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
};
#pragma comment(linker, "/alternatename:?Tidy@FileNameString@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Grow@FileNameString@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@FileNameString@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")

// name.erase(0, npos) as the original compiled it.
static __forceinline void EraseFileName(std::string& name, unsigned int count = std::string::npos)
{
    FileNameString* s = (FileNameString*)&name;
    if (s->ptr && s->ptr[-1] != 0 && s->ptr[-1] != (char)0xff) {
        char* old = s->ptr;
        s->Tidy(true);
        unsigned int n = strlen(old);
        if (s->Grow(n, true)) {
            memcpy(s->ptr, old, n);
            s->Eos(n);
        }
    }
    if (s->len < count) {
        count = s->len;
    }
    if (0 < count) {
        memmove(s->ptr, s->ptr + count, s->len - count);
        unsigned int n = s->len - count;
        if (s->Grow(n, false)) {
            s->len = n;
            s->ptr[n] = 0;
        }
    }
}

#endif
