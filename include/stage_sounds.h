#ifndef STAGE_SOUNDS_H
#define STAGE_SOUNDS_H
// Types for the stage helpers that place checkpoint names and play ambient sounds.
#include <string>
#include "rallytrophy.h"

// Placement object: the scene node of the stage model as the two placement methods read it.
struct PlaceObj {
    BYTE unk0[0x14];
    Vec3 position;                     // 0x14
    float matrix[32];                  // 0x20: the first of the node's matrices
    Vec3 boundsMin;                    // 0xa0
    Vec3 boundsMax;                    // 0xac
    BYTE unkb8[0x114 - 0xb8];
    std::string name;                  // 0x114
};

#endif
