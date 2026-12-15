// The per-stage records of the Game object (DAT_0056b0c8): 0x5e8 bytes each from +0x3680, `best` first. They overlap the Game's
// embedded menu members (MenuManager at +0x2df4, TrackSelectMenu at +0x3aec), so GameView cannot declare them as a member array; the
// views below are the one shared spelling (2026-12-15, iteration 206: src/unk_4856e0.cpp and src/unk_491fb0.cpp each had a copy).
#ifndef STAGE_RECORD_H
#define STAGE_RECORD_H
#include <windows.h>

struct StageRecord {                   // DAT_0056b0c8 + 0x3680 + stage * 0x5e8
    int best;                          // +0x00 (the start time is read as the int at +0x04 of the +0x367c view)
    BYTE unk4[0x5e8 - 4];
};
struct StageRecordGameView {
    BYTE unk0[0x3680];
    StageRecord records[1];            // 0x3680
};
// The +0x367c base is a second, one-int-earlier view of the same array (0x367c + stage * 0x5e8 compiles differently from
// 0x3680 + (stage - 1) * 0x5e8).
struct StageRecordBaseView {
    BYTE unk0[0x367c];
    StageRecord records[1];            // 0x367c
};
#endif
