/* The 2D point with the out-of-line copy (0x424300) and the HUD rectangle that takes it by value (0x4390a0).
 * 2026-12-15 (iteration 227): replaces the per-file stand-ins (C_Point / C_Rect, G10_Point / G10_Rect, A_Point, TSG_*, FA1_*,
 * SMD_*, LL_*, NR_*, HudPointOut / HudRectNew) and HitPoint: Pair is the class of 0x424300 (Pair::Assign, src/unk_420490.cpp)
 * and A_Rect the class of 0x4390a0 (src/unk_439080.cpp). HudPoint (unk_481390.h) is only declared here. */
#ifndef HUD_PAIR_H
#define HUD_PAIR_H

// 2026-12-19 (iteration 275): HudPoint is a typedef of Vec2 (include/unk_481390.h) (previous line `class HudPoint;`: commit 495f1c4).
class Vec2;

// 0x424300 copies two dwords and returns this. The compiler's out-of-line copy constructor of the point is that function
// (the original has one address for both, as for the other folded functions): the copy constructors are linker aliases of it.
// The HitTest argument converts from a HudPoint with the same copy.
struct Pair {
    Pair() {}
    Pair(const Pair& other);               // 0x424300 (Pair::Assign)
    // 2026-12-19 (iteration 275): HudPoint is Vec2 (previous line `Pair(const HudPoint& other);           // 0x424300`: commit 495f1c4).
    Pair(const Vec2& other);               // 0x424300
    ~Pair() {}
    Pair* Assign(const Pair* o);           // 0x424300
    float x, y;
};
#pragma comment(linker, "/alternatename:??0Pair@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
// 2026-12-19 (iteration 275): the Vec2 spelling of the next line (previous line
// `#pragma comment(linker, "/alternatename:??0Pair@@QAE@ABVHudPoint@@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")`: commit 495f1c4).
#pragma comment(linker, "/alternatename:??0Pair@@QAE@ABVVec2@@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")

// The HUD rectangle constructor (0x4390a0), out of line, taking the upper left corner as a Pair. Same layout as UIRect
// (unk_450ee0.h), whose own constructor is the inline copy of it.
class A_Rect {
public:
    // 2026-12-19 (iteration 275): HudPoint is Vec2 (previous line `A_Rect(Pair topLeft, HudPoint bottomRight);   // 0x4390a0`: commit 495f1c4).
    A_Rect(Pair topLeft, Vec2 bottomRight);       // 0x4390a0
    float left, top, right, bottom;
    int enabled;
};

#endif
