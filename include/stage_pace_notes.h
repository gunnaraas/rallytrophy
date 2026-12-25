#ifndef STAGE_PACE_NOTES_H
#define STAGE_PACE_NOTES_H
// Formerly include/unk_416260.h.
#include <string>
#include "rallytrophy.h"
// Stage object (same one as StageSounds, stage_sounds.h): loads the stage<N>.npf / .spf files.
struct PaceNote;
#if 0 // 2026-12-15 (iteration 234): StageSoundLoader is the Stage (Stage::LoadSoundFiles, include/stage.h; the class below with its members)
class StageSoundLoader {
public:
    void LoadSoundFiles();   // 0x416260
    BYTE unk0[4];
    int number;                        // 0x04: stage number (file names stage<N>.npf / .spf)
    std::string dir;                   // 0x08: data directory prefix
    BYTE unk18[0x24c8 - 0x18];
    SurfaceZone* npfRecs;                   // 0x24c8: speech records read from the .npf
    int npfCount;                      // 0x24cc
    int sfxCount;                      // 0x24d0: positional sounds read from the .spf
    SoundSource* sfx;                  // 0x24d4
};
#endif
#endif
