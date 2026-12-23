/* 2026-12-14 (iteration 175): src/unk_4137c0.cpp merged into src/unk_40c790.cpp (the Stage body TU); TextureLoader unified in texture_loader.h.
 * Race scene setup (0x4137c0): flares/sky from the flare ini, weather, skid marks, car environment sprites.
 * Include after unk_481390.h, rallytrophy.h, unk_47c460.h, unk_4758b0.h, unk_474c50.h, unk_472c90.h and
 * unk_465e90.h. Layout is raw (offsets in the source); the owning class is unknown. */
#ifndef UNK_4137C0_H
#define UNK_4137C0_H
#include "nullstr.h"

// PathString with the out-of-line assignment from a temporary string (std::string::assign, 0x4024f0).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class FlareStringBase {
public:
    FlareStringBase(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free(bool built)              // std::string::_Tidy, expanded inline
    {
        if (!built || ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, reserve = 0;
    }
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    // 2026-12-18 (iteration 264): Eos / Append / Assign had no user left (Stage::InitEnvironment's path, layer and throw message are real
    // std::string); retired. Old text:
#if 0
    void Eos(unsigned int n);          // 0x402960
    void Append(const char* s, unsigned int n); // 0x403ba0
    __forceinline void Assign(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
#endif
    void Add(const char* s)            // std::string::append(const char*), expanded inline
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n)
            Xlen();
        if (n > 0) {
            unsigned int newLen = len + n;
            if (Grow(newLen, false)) {
                char* d = ptr + len; memcpy(d, s, n);
                len = newLen;
                ptr[len] = 0;
            }
        }
    }
    static void Xlen();                // 0x4bd00b
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
    void AssignTmp(const TmpString& s, unsigned int pos, unsigned int n); // 0x4024f0
};
class FlareString : public FlareStringBase {
public:
    FlareString() {}
#if 0 // 2026-12-18 (iteration 264): no user left (the throw message is a real std::string)
    __forceinline FlareString(const char* s) { Assign(s); }
#endif
    __forceinline explicit FlareString(const TmpString& t) { AssignTmp(t, 0, std::string::npos); }
    // 2026-12-17 (iteration 252): std::string(const string&): copies the source's allocator byte, Tidy(false), assign(s, 0, npos)
    // (Stage::InitEnvironment's layer = path). AssignTmp is std::string::assign(const string&, pos, n) 0x4024f0; TmpString and
    // FlareString are both stand-ins of that std::string, hence the view of s.
#if 0 // 2026-12-18 (iteration 264): no user left (`std::string layer(path)` in Stage::InitEnvironment)
    __forceinline FlareString(const FlareString& s) : FlareStringBase(s.alloc) { AssignTmp(*(const TmpString*)&s, 0, std::string::npos); }
#endif
    ~FlareString() { Tidy(true); }
};
// Same string, destructor expanded inline (the last local of the function).
class FlareStringInl : public FlareStringBase {
public:
    ~FlareStringInl() { Free(true); }
};
// 2026-12-18 (iteration 264): Stage::InitEnvironment builds the flare path with the real std::operator+(const char*, const string&)
// (0x408fd0); FlarePath had no other user. Old line:
#if 0
TmpString FlarePath(const char* prefix, const FlareString& name); // 0x408fd0: operator+(const char*, string)
#endif

// 2026-12-21 (iteration 286): StPath (texDir's type) instead of FlareString -- the cast at Stage::Stage's call is retired; all 42 functions of src/unk_40c790.cpp and the 110 in the other stage.h TUs identical. Old line (commit b870862):
// TmpString MissingText2(const FlareString& prefix, const char* name);
// 2026-12-23 (iteration 323): std::string. Previous line: commit 1a3dffb7.
TmpString MissingText2(const std::string& prefix, const char* name); // 0x409130

#if 0 // 2026-12-15 (iteration 234): SceneSetup is the Stage (Stage::InitEnvironment, include/stage.h)
class SceneSetup {
public:
    void FUN_004137c0(const FlareString& dir); // 0x4137c0 (thiscall, ret 4)
};
#endif
#endif
