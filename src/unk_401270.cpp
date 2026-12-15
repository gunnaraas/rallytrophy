// Early helpers (0x401000-0x4018d0): float formatter, file cipher, replay recorder pool.
// 2026-12-14 (iteration 173): split off unk_401000.cpp: replay recorder pool 0x401270..0x4018d0 (segment 0x401261..0x401c00, pair 0x401c00; same segment as the RecList of unk_4018f0.cpp).
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_401000.h"
#include "unk_4654f0.h"

extern float DAT_004e1330;
extern float DAT_004e1334;
extern float DAT_004e1338;
extern float DAT_004e133c;

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// FUNCTION: RALLYTROPHY 0x401270
RecPool::RecPool()
{
    head = 0;
    tail = 0;
    freeList = 0;
    mode = 0;
    count = 0;
    lastTime = 0;
    Grow();
}

// FUNCTION: RALLYTROPHY 0x4012d0
RecPool::~RecPool()
{
    for (unsigned i = 0; i < blocks.size(); i++)
        delete[] blocks[i];
}

// FUNCTION: RALLYTROPHY 0x401380
void RecPool::Start(int newMode)
{
    if (newMode == 1) {
        Reset();
        lastTime = 0;
    } else {
        cur = head;
    }
    mode = newMode;
}

// FUNCTION: RALLYTROPHY 0x4013b0
void RecPool::Stop()
{
    mode = 0;
}

// FUNCTION: RALLYTROPHY 0x401610
float __cdecl Lerp8(float t, BYTE a, BYTE b)
{
    return (b * DAT_004e1334 - a * DAT_004e1334) * t + a * DAT_004e1334;
}

// FUNCTION: RALLYTROPHY 0x401650
void RecPool::Grow()
{
    RecSlot* s = new RecSlot[0x400];
    blocks.push_back(s);
    for (int j = 0x400; j != 0; j--, s++) {
        s->next = freeList;
        freeList = s;
    }
}

// FUNCTION: RALLYTROPHY 0x401880
void RecPool::Reset()
{
    head = 0;
    tail = 0;
    freeList = 0;
    count = 0;
    for (unsigned i = 0; i < blocks.size(); i++) {
        RecSlot* s = blocks[i];
        for (int j = 0x400; j != 0; j--, s++) {
            s->next = freeList;
            freeList = s;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4018d0
RecSlot* RecPool::Alloc()
{
    if (freeList == 0)
        Grow();
    RecSlot* s = freeList;
    freeList = s->next;
    return s;
}

extern float DAT_004e1338;

// A recorded sample: the car state packet plus the player's flag state.
#pragma pack(push, 1)
struct RecSample {
    CarStateData state;                // 0x00
    BYTE unk50;                        // 0x57: Player::unk50
    int flagTime;                      // 0x58: Player::flagTime
};
#pragma pack(pop)

// Stores one interpolated control value. The playback writes throttle, clutch, damage and handbrake through a
// setter (the original sinks those fstp's past the next call's argument loads; a plain member store does not).
static __forceinline void SetControl(float& field, float value)
{
    field = value;
}

// FUNCTION: RALLYTROPHY 0x4013c0
// Typed program (Player* player = car->player, RecSample/CarStateView members); no volatile `self` copy (it moves
// registers).
// `t = clock - a; t /= b - a;` and the throttle/clutch/damage/handbrake stores through an inline setter are load-
// bearing.
// History: analysis/history/unk_401000.md
void RecPool::Push(Car* car, int clock)
{
    if (mode == 0)
        return;
    Player* player = car->player;
    if (mode == 1) {
        int last = clock - 0x28;
        if (tail)
            last = ((RecSample*)tail)->state.time;
        if (clock - last >= 0x28) {
            RecSlot* s = Alloc();
            car->GetState((CarState*)s);
            RecSample* rs = (RecSample*)s;
            rs->flagTime = player->flagTime;
            rs->state.time = clock;
            int seen = player->unk50;          // read whole: the original loads the dword, stores the low byte
            rs->unk50 = (BYTE)seen;
            Insert(s);
            lastTime = clock;
            count++;
        }
        return;
    }
    if (cur == 0) {
        cur = head;
        if (head == 0)
            return;
    }
    RecSlot* nx = cur->next;
    for (; nx && ((RecSample*)nx)->state.time <= clock; nx = nx->next)
        cur = nx;
    RecSample* a = (RecSample*)cur;
    CarStateView* v = (CarStateView*)car;
    if (((RecSample*)cur)->state.time == clock) {
        car->FUN_004658a0((PlayerSample*)a);
        int tm = a->flagTime;
        if ((float)(clock - tm) < DAT_004e133c)
            player->FUN_00491110(1, tm);
    } else if (nx != 0) {
        RecSample* b = (RecSample*)nx;
        float t = (float)(clock - a->state.time);
        t /= b->state.time - a->state.time;
        float s0 = (float)(a->state.steer - 0x80) * DAT_004e1338;
        float s1 = (float)(b->state.steer - 0x80) * DAT_004e1338;
        float steer = (s1 - s0) * t + s0;
        SetControl(v->throttle, Lerp8(t, a->state.throttle, b->state.throttle));
        car->FUN_0045da60(Lerp8(t, a->state.brake, b->state.brake));
        SetControl(v->clutch, Lerp8(t, a->state.brake, b->state.brake));
        v->steer = steer;
        v->steerSet = 1;
        SetControl(v->damageOut, Lerp8(t, a->state.damage, b->state.damage));
        SetControl(v->handbrake, Lerp8(t, a->state.handbrake, b->state.handbrake));
        int tm = a->flagTime;
        if ((float)(clock - tm) < DAT_004e133c)
            player->FUN_00491110(1, tm);
    } else {
        cur = 0;
    }
}
