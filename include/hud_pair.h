// Shared HUD geometry (ui_rect.cpp). 0x424300 is the copy constructor of Vec2 (include/vec2.h), 0x4390a0 the constructor of
// UIRect (menu_screen.h).
#ifndef HUD_PAIR_H
#define HUD_PAIR_H

class Vec2;

Vec2 GetDefaultPoint(); // 0x439080: end of the last printed line (FontPen::end)

#endif
