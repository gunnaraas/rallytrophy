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
// 2026-12-24 (iteration 336): PinnedString is retired: its three users have a real std::string (include/hit_rects.h). Previous lines: commit f36ec135.

#endif
