// HUD layout constants constructed at startup (static initialisers at 0x40b110).
#ifndef HUD_LAYOUT_H
#define HUD_LAYOUT_H

struct HudVec2 {
    float x, y;
    HudVec2(float ax, float ay) : x(ax), y(ay) {}
    ~HudVec2() {}
};

// DAT_005083d8, DAT_005083d0 and the trail corner uv table DAT_005082d0[32] are file-statics of src/unk_409690.cpp
// (2026-12-14 TU audit: referenced only from 0x40b122..0x40b7cb).

#endif
