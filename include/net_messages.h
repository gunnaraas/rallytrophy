#ifndef NET_MESSAGES_H
#define NET_MESSAGES_H
// The messages the players of a network race send each other. CarStatePacket and CarWearPacket are declared in race.h.
#include "race.h"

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
    BYTE carModel;  // Player::carModel
    BYTE automaticGears;  // Player::automaticGears
    DWORD id;
    BYTE nationality;  // Player::nationality
    char name[30];
};
struct MsgStartTimes {                 // 0/2, 0x27 bytes
    BYTE type;
    BYTE sub;
    BYTE count;
    DWORD ids[6];
    WORD delays[6];                    // ms to wait before starting
};
struct MsgSplit {                      // 1/2, 11 bytes
    MsgSplit(BYTE split_, int time_, float value)
    {
        type = 1;
        sub = 2;
        split = split_;
        time = time_;
        maxSpeed = value;
    }
    BYTE type;
    BYTE sub;
    BYTE split;
    int time;
    float maxSpeed;  // 0x7
};
struct MsgCarState {                   // 1/0, 0x5e bytes (0x76 with the extension)
    BYTE type;
    BYTE sub;
    CarStatePacket state;
    BYTE remoteMask;                   // 0x59: bit (startSlot - 1) per other player whose lagLevel is not 0
    int ghostTime;                     // 0x5a: Player::ghostTime of the sender
    // From here on a whole MsgCarWear (type 1, sub 1), which is sent once a second.
    BYTE wearType;                     // 0x5e
    BYTE wearSub;
    CarWearPacket wear;                // 0x60: the wear packet (CarWearData)
    short clockOffset;                 // 0x74
};
struct MsgCarWear {                    // 1/1, 0x18 bytes: the tail of a MsgCarState sent alone (the wear packet and
                                       // clockOffset)
    BYTE type;
    BYTE sub;
    CarSetup wear;                     // value[0] = time, then the bytes of CarWearData
    short clockOffset;                 // 0x16
};
struct MsgGridSlot {                   // 0/3, 7 bytes
    BYTE type;
    BYTE sub;
    DWORD id;
    BYTE slot;                         // start position from 1, 0 in ghost mode
};
struct MsgSetup {                      // 1/3, 8 bytes
    BYTE type;
    BYTE sub;
    BYTE setup[5];
    BYTE repairBody;
};
// The answer to MsgKeyChallenge.
struct MsgKeyResponse {                   // 0/6, 0x4f bytes
    BYTE type;
    BYTE sub;
    DWORD id;
    char response[0x49];
};
// A random text of the host for the product key test.
struct MsgKeyChallenge {                       // 0/5, 11 bytes
    BYTE type;
    BYTE sub;
    char challenge[8];
    BYTE end;
};
struct MsgClock {                      // 0/4, 4 bytes
    BYTE type;
    BYTE sub;
    short offset;
};
struct MsgLoadProgress {                       // 1/4, 3 bytes
    BYTE type;
    BYTE sub;
    BYTE progress;
};
#pragma pack(pop)
#endif
