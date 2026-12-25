/* The screen scale (g_screenScale, include/rallytrophy.h) read through accessors.
 * 2026-12-24 (iteration 347): inferred, as include/input_state.h; the names are ours. Each accessor is an inline call site in VC6's inline
 * budget. GameScreen1E9C::Setup and LobbyScreen::Draw need one more site than the plain member reads give, both where the back row is
 * placed (analysis/linking.md).
 * Include after the header that defines Vec2. */
#ifndef SCREEN_SCALE_H
#define SCREEN_SCALE_H

inline float GetScreenScaleY() { return g_screenScale.y; }

#endif
