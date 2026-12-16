#ifndef LOADING_REPLAY_H
#define LOADING_REPLAY_H
// Declarations shared by the loading-screen TU (src/unk_403230.cpp, 0x403230..0x403ba0) and the replay TU
// (src/unk_403c90.cpp, 0x403c90..0x404ba0), taken from the former merged unk_404ba0.cpp (2026-12-14, iteration 172).
#include "nullstr.h"
#include <string>
#include <windows.h>
class RenderDevice;
class File;
// 2026-12-15 (iteration 244): NetRace has one definition, include/unk_481390.h (session is RaceMode::m_localPlayer, unk28 / unk2c are RaceMode's,
// FUN_00485f60 is RaceMode::AddPlayer, FUN_0048f600 is ReplayRace::Load); this copy was a C2011 redefinition there. src/unk_403230.cpp
// includes unk_481390.h; src/unk_403c90.cpp keeps these lines as its TU-local view until its CarBody (= Car), ReplayCar (= Player) and
// Stage views go. Old text:
// 2026-12-16 (iteration 247): src/unk_403c90.cpp's copy is retired too (that TU includes stage.h / unk_481390.h; ReplayCar is Player, CarBody is Car).
#if 0
class NetRace {                               // see include/unk_481390.h
public:
    BYTE pad[0x24];
    BYTE* session;                            // +0x24: progress percent at +0x17ec
    int unk28, unk2c;                         // replay header +0x24, +0x28
    void SendByte(BYTE value);                // 0x483040
    void FUN_00485f60(class ReplayCar* car);
#if 0   // 2026-12-15 (iteration 227): the replay file is File (rallytrophy.h)
    void FUN_0048f600(class ReplayFile* f);
#endif
    void FUN_0048f600(File* f);
};
extern NetRace* DAT_00501450;
#endif
// 2026-12-15 (iteration 238): the loading screen's font is the game's WrappedGlyphFont (include/glyph_font.h, Print 0x4a97a0), now
// that Sprite and Color / ColorArg have headers of their own. Old text:
#if 0
class TextRenderer {                          // see include/unk_481390.h
public:
    BYTE unk0[0x1c];
    float scaleX, scaleY;                     // 0x1c, 0x20
    BYTE unk24[0xfc];
    int color;                                // 0x120
    void Print(RenderDevice* device, float x, float y, const char* text, int flags, float sx, float sy); // 0x4a97a0
};
#endif
#include "color.h"
#include "sprite.h"
#include "glyph_font.h"

// The path string as the original builds it (VC6 std::string layout): the constructor calls the out-of-line
// _Tidy (0x402700) and the destructor is _Tidy(true) expanded inline. Each append/assign site is pinned either
// out of line (0x403ba0) or expanded around _Grow (0x402980) and _Eos (0x402960), as the target has them.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class PathText {
public:
    PathText(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    PathText(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        size_t n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    ~PathText() { Free(true); }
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
    bool Grow(size_t n, bool trim);    // 0x402980
    void Eos(size_t n);                // 0x402960
    void Append(const char* s, size_t n); // 0x403ba0
    void AppendCall(const char* s) { Append(s, strlen(s)); }
    void AssignGrow(const char* s)     // assign with _Grow and _Eos out of line
    {
        size_t n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    void AssignInline(const char* s)   // assign with _Eos expanded
    {
        size_t n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            len = n, ptr[n] = 0;
        }
    }
    void AppendInline(const char* s)   // append expanded around _Grow and _Eos
    {
        size_t n = strlen(s);
        if (std::string::npos - len <= n)
            std::_Xlen();
        if (0 < n) {
            size_t m = len + n;
            if (Grow(m, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                Eos(m);
            }
        }
    }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    size_t len;
    size_t reserve;
};
#endif
