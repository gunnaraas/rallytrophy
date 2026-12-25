/* The 2D point with the out-of-line copy (0x424300) and the HUD rectangle that takes it by value (0x4390a0).
 * 2026-12-15 (iteration 227): replaces the per-file stand-ins (C_Point / C_Rect, G10_Point / G10_Rect, A_Point, TSG_*, FA1_*,
 * SMD_*, LL_*, NR_*, HudPointOut / HudRectNew) and HitPoint: Pair is the class of 0x424300 (Pair::Assign, src/unk_420490.cpp)
 * and A_Rect the class of 0x4390a0 (src/unk_439080.cpp). HudPoint (unk_481390.h) is only declared here. */
#ifndef HUD_PAIR_H
#define HUD_PAIR_H

// 2026-12-19 (iteration 275): HudPoint is a typedef of Vec2 (include/unk_481390.h) (previous line `class HudPoint;`: commit 495f1c4).
class Vec2;

// 2026-12-24 (iteration 346): Pair was Vec2 (its copy constructor 0x424300, include/vec2.h); nothing used it any more. Previous lines: commit 0a468f49.

// The HUD rectangle constructor (0x4390a0), out of line, taking the upper left corner as a Pair. Same layout as UIRect
// (menu_screen.h), whose own constructor is the inline copy of it.
// 2026-12-24 (iteration 342): it is the constructor of UIRect itself; nothing used A_Rect any more. Previous lines: commit fff434ed.

#endif
