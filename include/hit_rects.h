/* The hit rectangles of a menu screen, read from its layout file (data/menu/<name>.ini: <name>_UpperLeft / <name>_LowerRight).
 * 2026-12-24 (iteration 336): replaces the per-file insertion macros and the std::vector / std::string stand-ins they needed
 * (H1c_, H3c_, G10_, B3_, TSG_, C_RectVector; PinnedString, TSG_String, M4_String, C_String). Previous lines: commit f36ec135.
 * Include after rallytrophy.h (Config) and menu_screen.h (UIRect). */
#ifndef HIT_RECTS_H
#define HIT_RECTS_H

// A layout point: the same two floats as the menu's point class.
// fakematch: 2026-12-24 (iteration 336): the spelling through the first component is a choice. VC6 gives a function an inline budget
// of twice its size, and the last push_back of each of the nine loaders needs 19 to 20 more nodes per rectangle than
// `*(HudPoint*)&config.GetVector2(key)` gives (measured with tools/c2trace; this one gives 19).
// 2026-12-24 (iteration 344): Config::GetVector2 returns a Vec2 (HudPoint) now, so `config.GetVector2(key)` alone is the point. The nine loaders need 6 nodes per
// point more than that (measured: 5 rectangles, 915 against 975 nodes), so the spelling keeps the node count. Previous line: commit dcdc8784.
// 2026-12-25 (iteration 361): measured on all nine: the original has 173 nodes per rectangle (Game::LoadMainMenuLayout, 7 rectangles, needs more than 172 when its
// `name` local goes; GraphicsMenu::LoadLayout, 25, needs less than 174). A plain block has 153, this macro 172. The missing 20 make no code and are not in 1.00 as a log.
#define LAYOUT_POINT(key) (*reinterpret_cast<Vec2*>(const_cast<float*>(&(&config.GetVector2(key).x)[0])))

#define ADD_HIT_RECT(rect, list, name) \
    do { \
        rect = new UIRect(LAYOUT_POINT(name "_UpperLeft"), LAYOUT_POINT(name "_LowerRight")); \
        list.push_back(rect); \
    } while (0)

#endif
