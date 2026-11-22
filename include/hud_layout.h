// HUD layout constants constructed at startup (static initialisers at 0x40b110).
#ifndef HUD_LAYOUT_H
#define HUD_LAYOUT_H

struct HudVec2 {
    float x, y;
    HudVec2(float ax, float ay) : x(ax), y(ay) {}
    ~HudVec2() {}
};

extern HudVec2 DAT_005083d8;
extern HudVec2 DAT_005083d0;
extern HudVec2 DAT_005082d0[32]; // trail corner uv table

#endif
