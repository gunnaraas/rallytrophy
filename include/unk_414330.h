#pragma once
// S7 group 0x414330: small vector/sphere helpers.
// 2026-12-24 (iteration 336): S414Vec3 (unused) was the Vec3. Previous lines: commit f36ec135.
// 2026-12-19 (iteration 274): S414Sphere is the SceneSphere (include/scene_object.h; Contains 0x414370 is SceneSphere::Contains(const
// float*, float)): the callers of Stage::CollectNearPoint / CollectInSphere passed their SceneSphere through `(S414Sphere*)` casts. Old text:
#if 0
struct S414Sphere {
    float x, y, z, r;
    int Contains(const float* p, float extra) const; // 0x414370
};
#endif
// 2026-12-24 (iteration 340): S414Node / S414List (the two counts swapped) were the SpriteList (moved here from include/stage.h). Previous lines: commit a8c87605.
class Sprite;
#include "list.h"
// 2026-12-24 (iteration 343): SpriteList was the List (include/list.h). Previous lines: commit 8124cf5a.
typedef List<Sprite*> SpriteList;
#include <string>
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-24 (iteration 342): StMsg, a stand-in for std::string, had no use left. Previous lines: commit fff434ed.
