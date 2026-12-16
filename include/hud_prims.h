/* Small UI value classes the menu loaders (src/unk_43d770.cpp ... src/unk_4303e0.cpp) share. Include after
 * nullstr.h, <string> and unk_481390.h (HudPoint).
 * 2026-12-15 (iteration 203): replaces the per-file copies (A3_Point, B3_Point, G10_Point, H1c_Point, ... , H2b_WarpPoint,
 * G13_WarpPoint, ..., B3_String, G10_String, H1c_String, H3c_String). */
#ifndef HUD_PRIMS_H
#define HUD_PRIMS_H
#include <string>
#include <string.h>
#include "nullstr.h"

// 2026-12-15 (iteration 227): HudPointOut / HudRectNew are Pair / A_Rect of include/hud_pair.h (0x424300 / 0x4390a0).
#include "hud_pair.h"
#if 0
// A 2D point whose copy constructor is out of line (0x424300) and whose destructor is empty.
struct HudPointOut {
    HudPointOut() {}
    HudPointOut(const HudPointOut& other);   // 0x424300
    ~HudPointOut() {}
    float x, y;
};
// The HUD rectangle constructor (0x4390a0) taking the upper left corner as HudPointOut.
class HudRectNew {
public:
    HudRectNew(HudPointOut topLeft, HudPoint bottomRight);   // 0x4390a0
    float f[5];
};
#pragma comment(linker, "/alternatename:??0HudPointOut@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0HudRectNew@@QAE@UHudPointOut@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
#endif

// The mouse-warp temporary: inline constructor and empty destructor.
struct WarpPoint {
    WarpPoint(float px, float py)
    {
        x = px;
        y = py;
    }
    ~WarpPoint() {}
    float x, y;
};

// A std::string (same layout) whose _Grow (0x402980) and _Eos (0x402960) stay out of line, as in the original.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class PinnedString {
public:
    PinnedString(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    ~PinnedString() { Free(true); }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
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
    void Eos(unsigned int n);          // 0x402960
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};
#pragma comment(linker, "/alternatename:?Tidy@PinnedString@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Grow@PinnedString@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@PinnedString@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")

#endif
