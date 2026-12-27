#ifndef STAGE_SOUNDS_H
#define STAGE_SOUNDS_H
// Formerly include/unk_414fe0.h.
// Stage helpers 0x414fe0-0x416220 (checkpoint-name placement, ambient sound holders and loop).
#include <string>
#include "rallytrophy.h"

// 2026-12-24 (iteration 340): the name is a std::string (its stand-in PlaceStr: commit 14e29c31).

// Placement object: the scene node of the stage model as the two placement methods read it.
// 2026-12-24 (iteration 340): position, matrix and bounds were `float f[0x114 / 4]` (commit 14e29c31).
struct PlaceObj {
    BYTE unk0[0x14];
    Vec3 position;                     // 0x14
    float matrix[32];                  // 0x20: the first of the node's matrices
    Vec3 boundsMin;                    // 0xa0
    Vec3 boundsMax;                    // 0xac
    BYTE unkb8[0x114 - 0xb8];
    std::string name;                  // 0x114
};

// 2026-12-15 (iteration 237): AmbientSound moved to include/stage.h (Stage::ambient; its pad word at 0x70 is the event's sample), and the
// StageSounds view is the Stage (its methods are Stage members, src/unk_414fe0.cpp).

#endif
