/* Small UI value classes the menu loaders (src/player_name_menu.cpp ... src/game.cpp) share. Include after
 * <string> and race.h (HudPoint).
 * 2026-12-15 (iteration 203): replaces the per-file copies (A3_Point, B3_Point, G10_Point, H1c_Point, ... , H2b_WarpPoint,
 * G13_WarpPoint, ..., B3_String, G10_String, H1c_String, H3c_String). */
#ifndef HUD_PRIMS_H
#define HUD_PRIMS_H
#include <string>
#include <string.h>

// 2026-12-15 (iteration 227): HudPointOut / HudRectNew are Pair / A_Rect of include/hud_pair.h (0x424300 / 0x4390a0).
#include "hud_pair.h"

// 2026-12-24 (iteration 348): WarpPoint was the Vec2 (its constructor and empty destructor). Previous lines: commit 136fa465.

// A std::string (same layout) whose _Grow (0x402980) and _Eos (0x402960) stay out of line, as in the original.
// 2026-12-24 (iteration 336): PinnedString is retired: its three users have a real std::string (include/hit_rects.h). Previous lines: commit f36ec135.

#endif
