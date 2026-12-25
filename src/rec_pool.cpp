// Early helpers (0x401000-0x4018d0): float formatter, file cipher, replay recorder pool.
// Formerly src/unk_401270.cpp.
// 2026-12-14 (iteration 173): split off unk_401000.cpp: replay recorder pool 0x401270..0x4018d0 (segment 0x401261..0x401c00, pair 0x401c00; same segment as the RecList of unk_4018f0.cpp).
// 2026-12-14 (iteration 174): merged unk_4018f0.cpp back in (RecList 0x4018f0..0x401b00 + vector<void*> dtor 0x401bb0). Evidence: RecList is the same class as RecPool (RecList::Stop/Reset/Alloc are declared at 0x4013b0/0x401880/0x4018d0, the RecPool bodies here; Append 0x4018f0 follows Alloc 0x4018d0 directly), one segment 0x401261..0x401c00 with one pair.
#include <string>
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "rec_pool.h"
#include "car_state.h"

// 2026-12-24 (iteration 345): 0x4e1334 is read by this function group only, so it is a named constant, not the shared literal. Previous lines: commit e4b59d99.
static const float kByteUnit = 1.0f / 255.0f;    // 0x004e1334
static const float kSteerUnit = 1.0f / 127.0f;   // 0x004e1338

// 2026-12-25 (iteration 361): RoundF is gone, nothing called it (same bytes). Previous lines: commit a957b479.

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
    BYTE remoteMask;                   // 0x57: Player::unk50 [0x50]
    int ghostTime;                     // 0x58: Player::flagTime
};

// Stores one interpolated control value. The playback writes throttle, clutch, damage and handbrake through a
// setter (the original sinks those fstp's past the next call's argument loads; a plain member store does not).
// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed. Previous lines: commit a957b479.
// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours; plain assignments give 66 differing bytes in Push.
static inline void SetControl(float& field, float value)
{
    field = value;
}

// FUNCTION: RALLYTROPHY 0x4013c0
// Typed program (Player* player = car->player, RecSample/CarStateView members); no volatile `self` copy (it moves
// registers).
// `t = clock - a; t /= b - a;` and the throttle/clutch/damage/handbrake stores through an inline setter are load-
// bearing.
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
        SetControl(car->throttle, Lerp8(t, a->state.throttle, b->state.throttle));
        car->SetBrake(Lerp8(t, a->state.brake, b->state.brake));
        SetControl(car->handbrake, Lerp8(t, a->state.brake, b->state.brake));
        car->steerAnalog = steer;
        car->analog = 1;
        SetControl(car->shiftProgress, Lerp8(t, a->state.shiftProgress, b->state.shiftProgress));
        SetControl(car->drivetrain.clutch, Lerp8(t, a->state.clutch, b->state.clutch));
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


// A recorded sample: the car state packet plus the player's flag state.
#pragma pack(push, 1)
#pragma pack(pop)

// Replay record list (0x4018f0-0x401b00), pointer holder and interpolated mesh set (0x401bb0-0x4021b0).
// 2026-12-14 (iteration 173): RecList 0x4018f0..0x401b00 + vector<void*> dtor 0x401bb0 stay (segment 0x401261..0x401c00, pair 0x401c00); the MeshSet code moved to unk_401c10.cpp.
#include "recorder_includes.h"
#include "race.h"
#include <math.h>
#include <vector>
// 2026-12-14: one TU with the old unk_401cf0.cpp (MeshSetLoader::Load 0x401cf0): the original places MeshSet::Interp 0x4021b0 after it
// (0x4018f0..0x401c30, 0x401cf0, 0x4021b0 interleave).
#include <string>
#include <stdexcept>
#include <string.h>
#include "mesh_set_loader.h"
#include "debug_log.h"

// FUNCTION: RALLYTROPHY 0x4018f0
// SYMBOL: ?Insert@RecPool@@QAEXPAURecSlot@@@Z
// 2026-12-16 (iteration 247): RecPool's (the RecList view is retired, include/unk_4018f0.h). Old text:
#if 0
void RecList::Append(RecNode* n)
{
    if (tail == 0) {
        head = n;
        tail = n;
        n->next = 0;
        return;
    }
    tail->next = n;
    tail = n;
    n->next = 0;
}
#endif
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
// 2026-12-16 (iteration 247): RecPool's (the RecList view is retired, include/unk_4018f0.h). Old text:
#if 0
BOOL RecList::Save(const char* name)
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
#endif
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
// 2026-12-16 (iteration 247): RecPool's (the RecList view is retired, include/unk_4018f0.h). Old text:
#if 0
BOOL RecList::WriteTo(File* f)
{
    int magic = 0x42420008;
    f->Write(&magic, 4);
    f->Write(&count, 4);
    f->Write(&extra, 4);
    for (RecNode* n = head; n != 0; n = n->next)
        f->Write(n, 0x5c);
    return TRUE;
}
#endif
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
// 2026-12-16 (iteration 247): RecPool's (the RecList view is retired, include/unk_4018f0.h). Old text:
#if 0
BOOL RecList::Load(const char* name)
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
#endif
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
// 2026-12-16 (iteration 247): RecPool's (the RecList view is retired, include/unk_4018f0.h). Old text:
#if 0
BOOL RecList::ReadFrom(File* f)
{
    int magic, n, ex;
    f->Read(&magic, 4);
    f->Read(&n, 4);
    f->Read(&ex, 4);
    if (magic == 0x42420008 && n != 0) {
        Stop();
        Reset();
        count = n;
        extra = ex;
        for (; n != 0; n--) {
            RecNode* r = Alloc();
            f->Read(r, 0x5c);
            Append(r);
        }
        return TRUE;
    }
    return FALSE;
}
#endif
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
// std::vector<T*>::~vector(), out of line; must be the real template instance (callers: stage.h StPtrVecOut,
// shared_tri_collector_query.h).
// History: analysis/history/unk_4018f0.md
// 2026-12-24 (iteration 344): the lines that forced every member of vector<void*> are gone: the original's unit emits only what its own code uses. Previous lines: commit ae1c7ca7.
