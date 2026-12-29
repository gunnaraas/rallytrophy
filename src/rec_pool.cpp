// Replay recorder pool and record list (0x401270..0x401bb0).
#include <string>
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "rec_pool.h"
#include "car_state.h"

// 0x4e1334 is read by this function group only, so it is a named constant, not the shared literal.
static const float kByteUnit = 1.0f / 255.0f;    // 0x004e1334
static const float kSteerUnit = 1.0f / 127.0f;   // 0x004e1338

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
float __cdecl Lerp8(float t, BYTE a, BYTE b);
struct RecSample {
    CarStateData state;                // 0x00
    BYTE remoteMask;                   // 0x57: Player::remoteMask
    int ghostTime;                     // 0x58: Player::ghostTime
};

// Stores the interpolated shift progress.
// fakematch: 2026-12-28: the helper is ours and used once; Car has no setter for shiftProgress as it has for throttle, brake and handbrake. With
// `SetShiftProgress(float)` in include/car.h Push is exact without it; the plain assignment gives 11 differing bytes.
static inline void SetControl(float& field, float value)
{
    field = value;
}

// FUNCTION: RALLYTROPHY 0x4013c0
// One step of the recorder. Mode 1 records a sample every 40 ms. Mode 2 plays back: the whole state at the time of a
// sample, in between only interpolated controls. As in the original the hand brake is interpolated from the BRAKE bytes,
// although CarStateData has a hand brake byte of its own (0x06).
// `t = clock - a; t /= b - a;` and the throttle, handbrake and clutch stores through the inline setters of Car and Drivetrain are
// load-bearing.
// History: analysis/history/format_decimal.md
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
            rs->ghostTime = player->ghostTime;
            rs->state.time = clock;
            int seen = player->remoteMask;          // read whole: the original loads the dword, stores the low byte
            rs->remoteMask = (BYTE)seen;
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
    if (((RecSample*)cur)->state.time == clock) {
        car->SetState((PlayerSample*)a);
        int tm = a->ghostTime;
        if ((float)(clock - tm) < 5000.0f)
            player->SetGhosted(1, tm);
    } else if (nx != 0) {
        RecSample* b = (RecSample*)nx;
        float t = (float)(clock - a->state.time);
        t /= b->state.time - a->state.time;
        float s0 = (float)(a->state.steer - 0x80) * kSteerUnit;
        float s1 = (float)(b->state.steer - 0x80) * kSteerUnit;
        float steer = (s1 - s0) * t + s0;
        car->SetThrottle(Lerp8(t, a->state.throttle, b->state.throttle));
        car->SetBrake(Lerp8(t, a->state.brake, b->state.brake));
        car->SetHandbrake(Lerp8(t, a->state.brake, b->state.brake));
        car->SetSteering(steer);
        SetControl(car->shiftProgress, Lerp8(t, a->state.shiftProgress, b->state.shiftProgress));
        car->drivetrain.SetClutch(Lerp8(t, a->state.clutch, b->state.clutch));
        int tm = a->ghostTime;
        if ((float)(clock - tm) < 5000.0f)
            player->SetGhosted(1, tm);
    } else {
        cur = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x401610
float __cdecl Lerp8(float t, BYTE a, BYTE b)
{
    return (b * kByteUnit - a * kByteUnit) * t + a * kByteUnit;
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

#pragma pack(push, 1)
#pragma pack(pop)

// Replay record list (0x4018f0-0x401b00) and the std::vector destructor 0x401bb0.
#include "recorder_includes.h"
#include "race.h"
#include <math.h>
#include <vector>
#include <string>
#include <stdexcept>
#include <string.h>
#include "mesh_set_loader.h"
#include "debug_log.h"

// FUNCTION: RALLYTROPHY 0x4018f0
// SYMBOL: ?Insert@RecPool@@QAEXPAURecSlot@@@Z
void RecPool::Insert(RecSlot* s)
{
    if (tail == 0) {
        head = s;
        tail = s;
        s->next = 0;
        return;
    }
    tail->next = s;
    tail = s;
    s->next = 0;
}

// FUNCTION: RALLYTROPHY 0x401920
// SYMBOL: ?Save@RecPool@@QAEHPBD@Z
BOOL RecPool::Save(const char* name)
{
    if (count == 0)
        return TRUE;
    File f;
    if (!f.Open(name, 0x82))
        return FALSE;
    BOOL r = WriteTo(&f);
    f.Close();
    return r;
}

// FUNCTION: RALLYTROPHY 0x4019e0
// SYMBOL: ?WriteTo@RecPool@@QAEHPAVFile@@@Z
BOOL RecPool::WriteTo(File* f)
{
    int magic = 0x42420008;
    f->Write(&magic, 4);
    f->Write(&count, 4);
    f->Write(&lastTime, 4);
    for (RecSlot* n = head; n != 0; n = n->next)
        f->Write(n, 0x5c);
    return TRUE;
}

// FUNCTION: RALLYTROPHY 0x401a40
// SYMBOL: ?Load@RecPool@@QAEHPBD@Z
BOOL RecPool::Load(const char* name)
{
    if (!File::Exists(name))
        return FALSE;
    File f;
    if (!f.Open(name, 0x81))
        return FALSE;
    BOOL r = ReadFrom(&f);
    f.Close();
    return r;
}

// FUNCTION: RALLYTROPHY 0x401b00
// SYMBOL: ?ReadFrom@RecPool@@QAEHPAVFile@@@Z
BOOL RecPool::ReadFrom(File* f)
{
    int magic, n, ex;
    f->Read(&magic, 4);
    f->Read(&n, 4);
    f->Read(&ex, 4);
    if (magic == 0x42420008 && n != 0) {
        Stop();
        Reset();
        count = n;
        lastTime = ex;
        for (; n != 0; n--) {
            RecSlot* r = Alloc();
            f->Read(r, 0x5c);
            Insert(r);
        }
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: RALLYTROPHY 0x401bb0
// SYMBOL: ??1?$vector@PAURecSlot@@V?$allocator@PAURecSlot@@@std@@@std@@QAE@XZ
// std::vector<T*>::~vector(), out of line; must be the real template instance.
// History: analysis/history/unk_4018f0.md
