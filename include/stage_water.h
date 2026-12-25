/* StageScene::LoadEffect (0x410720): river/waterfall/water material effects. Include after stage_scene.h. */
// Formerly include/unk_410720.h.
#ifndef STAGE_WATER_H
#define STAGE_WATER_H
// 2026-12-24 (iteration 345): the empty constructor and destructor: each global has an empty initialiser pair (0x410470..). Previous line: commit e4b59d99.
struct EffectUV {
    EffectUV() {}
    ~EffectUV() {}
    float x, y;
};
extern EffectUV g_waterfallScale1, g_waterfallScale2, g_waterfallSpeed1, g_waterfallSpeed2;  // waterfall layers: scale1, scale2, speed1, speed2 [0x508438, 0x508430, 0x508428, 0x508420]
extern EffectUV g_river1Scale, g_river1Speed;  // river1 scale, speed [0x508418, 0x508410]
extern EffectUV g_river2Scale, g_river2Speed;  // river2 scale, speed [0x508408, 0x508400]
extern EffectUV g_waterScale, g_waterSpeed1, g_waterSpeed2;  // water scale, speed1, speed2 [0x5083f8, 0x5083f0, 0x5083e8]
extern float g_waterAnimationRate;                   // water animation rate [0x5083e0]
extern char g_waterLoopPath[];                  // "data/global/effects/water_loop1000.tga" (digits patched in place) [0x4f3ba0]
#endif
