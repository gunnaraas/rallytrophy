#ifndef NET_MESSAGES_H
#define NET_MESSAGES_H
// The messages the players of a network race send each other (moved from include/unk_481390.h, 2026-12-24, iteration 340).
// CarState and CarState2 are declared there.
#include "unk_481390.h"

// Race messages (type byte 0 = race, 1 = player; then a sub-type).
#pragma pack(push, 1)
struct MsgState {                      // 0/0, 10 bytes
    BYTE type;
    BYTE sub;
    DWORD id;
    int state;
};
struct MsgPlayerInfo {                 // 0/1, 0x27 bytes
    BYTE type;
    BYTE sub;
    BYTE carModel;  // 0x2c
    BYTE automaticGears;  // 0x24
    DWORD id;
    BYTE nationality;  // 0x20
    char name[30];
};
struct MsgStartTimes {                 // 0/2, 0x27 bytes
    BYTE type;
    BYTE sub;
    BYTE count;
    DWORD ids[6];
    WORD delays[6];                    // ms to wait before starting
};
struct MsgStage {                      // 1/2, 11 bytes
    MsgStage(BYTE stage_, int time_, float value)
    {
        type = 1;
        sub = 2;
        stage = stage_;
        time = time_;
        maxSpeed = value;
    }
    BYTE type;
    BYTE sub;
    BYTE stage;
    int time;
    float maxSpeed;  // 0x7
};
struct MsgCarState {                   // 1/0, 0x5e bytes (0x76 with the extension)
    BYTE type;
    BYTE sub;
    CarState state;
    BYTE remoteMask;                   // 0x59: bit (startSlot - 1) per other driving player
    int ghostTime;                     // 0x5a [0x44]
    BYTE extended;                     // 0x5e
    BYTE unk5f;
    CarState2 state2;                  // 0x60
    short clockOffset;                 // 0x74
};
// 2026-12-24 (iteration 341): MsgCarFix names the fields the car message handler read at raw offsets. Previous lines: commit a8c87605.
struct MsgCarFix {                     // 1/1, 0x18 bytes: the tail of a MsgCarState sent alone (state2, clockOffset)
    BYTE type;
    BYTE sub;
    CarSetup fix;                      // value[0] = time
    short clockOffset;                 // 0x16
};
struct MsgGridSlot {                   // 0/3, 7 bytes
    BYTE type;
    BYTE sub;
    DWORD id;
    BYTE slot;                         // start position (1-based), 0 = any
};
struct MsgSetup {                      // 1/3, 8 bytes
    BYTE type;
    BYTE sub;
    BYTE setup[5];
    BYTE value;
};
struct MsgChatLine {                   // 0/6, 0x4f bytes
    BYTE type;
    BYTE sub;
    DWORD id;
    char text[0x49];
};
struct MsgName {                       // 0/5, 11 bytes
    BYTE type;
    BYTE sub;
    char name[8];
    BYTE end;
};
struct MsgClock {                      // 0/4, 4 bytes
    BYTE type;
    BYTE sub;
    short offset;
};
struct MsgByte {                       // 1/4, 3 bytes
    BYTE type;
    BYTE sub;
    BYTE value;
};
#pragma pack(pop)
#endif
