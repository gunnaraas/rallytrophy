#ifndef UNK_414FE0_H
#define UNK_414FE0_H
// Stage helpers 0x414fe0-0x416220 (checkpoint-name placement, ambient sound holders and loop).
#include <string>
#include "rallytrophy.h"

// A VC6 std::string whose helpers stay out of line (names: max_size, _Xlen, _Copy, _Eos, _Tidy).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct PlaceStr {
    BYTE alloc;
    char* ptr;                         // +0x04
    unsigned int len;                  // +0x08
    unsigned int res;                  // +0x0c
    unsigned int MaxSize();            // 0x402aa0
    static void Xlen();                       // 0x4bd00b
    void Copy(unsigned int n);         // 0x402ab0
    void Eos(unsigned int n);          // 0x402960
    void Tidy(char built);             // 0x402700
    // non-const operator[] on the 6th character: split a shared buffer, then freeze it
    const char* Chars6();
};

// Placement object: floats at 0x14.., name string (VC6 layout) at 0x114.
struct PlaceObj {
    float f[0x114 / 4];
    PlaceStr name;                     // 0x114
};

// 2026-12-15 (iteration 237): AmbientSound moved to include/stage.h (Stage::ambient; its pad word at 0x70 is the event's sample), and the
// StageSounds view is the Stage (its methods are Stage members, src/unk_414fe0.cpp). Old text:
#if 0
// One ambient sound slot (0x88 bytes): a SoundSource plus random timing.
struct AmbientSound : public SoundSource {
    BYTE pad[0x74 - sizeof(SoundSource)];
    int timer;                         // 0x74
    float minTime, maxTime;            // 0x78, 0x7c
    float minVol, maxVol;              // 0x80, 0x84
};

struct StageSoundSlot { BYTE d[0x2c]; };   // one table entry (members not known)

class StageSounds {
public:
    BYTE unk0[0xa0c];
    float placed[0x48 / 4];            // 0xa0c: 0x48-byte records
    BYTE unk1[0x130c - 0xa0c - 0x48];
    int sectionCount;                  // 0x130c: splits per section (highest checkpoint number + 1)
    Vector3 slots[8];                  // 0x1310: checkpoint positions, indexed by the digit in the name
    BYTE unk1370[0x15f8 - 0x1370];
    SoundSource* ambientTrack;         // 0x15f8: the stage's looping background sound
    AmbientSound* ambient;             // 0x15fc: array of ambientCount slots
    int ambientCount;                  // 0x1600
    BYTE unk1604[0x1608 - 0x1604];
    StageSoundSlot roll[0x10];         // 0x1608: the four 16-entry sound tables (0x2c bytes each)
    StageSoundSlot ground[0x10];       // 0x18c8
    StageSoundSlot slide[0x10];        // 0x1b88
    StageSoundSlot brake[0x10];        // 0x1e48
    BYTE unk2108[0x24d0 - 0x2108];
    int pointCount;                    // 0x24d0: positional sounds
    SoundSource* points;               // 0x24d4: array of pointCount sources
    void FUN_00414fe0(PlaceObj* o);    // 0x414fe0
    void AddSplit(PlaceObj* o);    // 0x4150b0
    void PlayAll();               // 0x416010
    void StopAll();               // 0x416050
    void UpdateAmbient(int dt);         // 0x4160c0
    BYTE* GetRollSound(int i);         // 0x4161c0
    BYTE* GetGroundSound(int i);         // 0x4161e0
    BYTE* GetSlideSound(int i);         // 0x416200
    BYTE* GetBrakeSound(int i);         // 0x416220
};
#endif

struct SoundHolder416000 : public SoundSource {
    SoundHolder416000();               // 0x416000
};
#endif
