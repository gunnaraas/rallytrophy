// Car replay and network state glue (0x4654f0-0x465e5f, stub 0x465e60). Map: analysis/range-4649f0.md section 2.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_4654f0.h"

// Float to int with the x87 default rounding (inline assembler, as in the original).
inline int FloatToInt(float f)
{
    int i;
    __asm {
        fld f
        fistp i
    }
    return i;
}

// original: FUN_004654f0
// FUNCTION: RALLYTROPHY 0x4654f0
void Car::FUN_004654f0(int mode)
{
    CarReplayView* v = (CarReplayView*)this;
    if (v->mode)
        v->recorder.Stop();
    v->mode = mode;
    if (mode)
        v->recorder.Start(mode);
}

// FUNCTION: RALLYTROPHY 0x465530
void Car::FUN_00465530(const char* name)
{
    ((CarReplayView*)this)->recorder.Load(name);
}

// FUNCTION: RALLYTROPHY 0x465550
void Car::FUN_00465550(const char* name)
{
    ((CarReplayView*)this)->recorder.Save(name);
}

// Scales a float into a byte range (see ClampByte).
inline int ClampByte(float f)
{
    int i = FloatToInt(f * 255.0f);
    if (i < 0)
        i = 0;
    else if (i > 255)
        i = 255;
    return i;
}

inline int ClampShort(float f)
{
    int i = FloatToInt(f * 255.0f);
    if (i > 0x7fff)
        i = 0x7fff;
    else if (i < -0x7fff)
        i = -0x7fff;
    return i;
}

#define V ((CarStateView*)this)

// FUNCTION: RALLYTROPHY 0x465570
void Car::GetState(CarState* packet)
{
    CarStateData* state = (CarStateData*)packet;
        int i;
    state->throttle = ClampByte(V->throttle);
    state->brake = ClampByte(V->brake);
    state->clutch = ClampByte(V->clutch);
    state->handbrake = ClampByte(V->handbrake);
    {
        int s = FloatToInt(V->steer * 127.0f) + 128;
        if (s < 0)
            s = 0;
        else if (s > 255)
            s = 255;
        state->steer = s;
    }
    float ring[8];
    int head = V->steerHead;
    for (i = 8; i; i--)
        ring[8 - i] = V->steerRing[head++ & 7];
    float newest = ring[4] + ring[5] + ring[6] + ring[7];
    float oldest = ring[0] + ring[1] + ring[2] + ring[3];
    state->steerRate = FloatToInt((newest * 0.25f - oldest * 0.25f) * 16383.0f);
    int g = V->gear;
    state->gear = g;
    state->rpm = FloatToInt(V->rpm);
    StateBody* b = V->body;
    state->body[0] = b->unk14c;
    state->body[1] = b->unk150;
    state->body[2] = b->unk154;
    state->body[3] = b->unk158;
    state->body[4] = *(int*)&b->position[0];
    state->body[5] = *(int*)&b->position[1];
    state->body[6] = *(int*)&b->position[2];
    state->body[7] = b->vel[0];
    state->body[8] = b->vel[1];
    state->body[9] = b->vel[2];
    state->body[10] = b->vel[3];
    state->body[11] = b->vel[4];
    state->body[12] = b->vel[5];
    for (i = 0; i < 4; i++) {
        state->compression[i] = ClampByte((V->wheel[i].topY - V->wheel[i].pos[1]) / V->spring[i].length);
        state->spin[i] = ClampShort(V->wheel[i].spin);
        state->load[i] = ClampShort(V->spring[i].load);
    }
    if (V->damageSet)
        state->damage = ClampByte(V->damage);
    else
        state->damage = 0;
}

// Transforms *point by the rotation *matrix (rows 0x10 apart) and adds *trans into *result.
#define TRANSFORM_ADD() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, result \
    __asm mov ebx, trans \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx] \
    __asm fxch st(1) \
    __asm fadd dword ptr [ebx+4] \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx+8] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

inline float ByteToUnitF(int b)
{
    return (float)b * 0.003921569f;
}

// The controls block (Car+0x1338) and the drivetrain block as SetState reaches them: through inline accessors that
// return a sub-object pointer. VC6 keeps a store through such a pointer (plus a non-zero offset) in source order,
// which is what the original shows for the handbrake, steer and rpm stores.
struct StateControls {
    float throttle, brake, clutch;     // 0x00
    BYTE unk0c[8];
    float steer;                       // 0x14
    BYTE steerSet;                     // 0x18
};
struct StateDrive {
    BYTE unk0[4];
    float handbrake;                   // 0x04: Car+0xf80
    BYTE unk8[4];
    float rpm;                         // 0x0c: Car+0xf88
    int gear;                          // 0x10: Car+0xf8c
};
// fakematch: StateControls/StateDrive are overlays on the flat CarStateView (not nested members in the header).
static __forceinline StateControls* Controls(CarStateView* v)
{
    return (StateControls*)&v->throttle;
}
// fakematch: the handbrake store is only pinned at a non-zero offset, so the block starts before Car+0xf80; where
// exactly is unknown (Car+0xf7c assumed).
static __forceinline StateDrive* Drive(CarStateView* v)
{
    return (StateDrive*)&v->unkdd0[0xf7c - 0xdd0];
}

static __forceinline void CopyVector(float* to, const float* from)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
}

// original: FUN_004658a0 (declared with PlayerSample*, the same packet seen from the player side)
// FUNCTION: RALLYTROPHY 0x4658a0
// Was: NONMATCHING, 926/926 bytes, 129 differing (history below).
// 2026-12-05 (rung 10): exact, ~330 compiles. Three causes, each an inline-helper/member shape: (1) the hit-normal
// induction base +8 and the whole second loop: the normal is copied by an inline CopyVector helper and the wheel
// position by the Vec3 copy constructor followed by `local.y -= ...` (no int/volatile reads); (2) the control stores
// stay in source order (steerSet, steer, gear, rpm; body pointer loaded last) because the handbrake, steer and rpm
// stores go through inline accessors returning a sub-object pointer (Controls, Drive), with rpm/gear read into locals
// rpm first; (3) the 13 body dwords are in plain packet order: the four rotation words through the local `b`, position
// and velocities through V->body (re-read member), which gives the original's late unk158 store. Did not help: Vec3
// struct assignment (948 bytes), float-typed body copies, struct/memcpy body copies (897 bytes), member setter
// functions, all 120 orders of the body[2..6] stores (best 8), an int local for body[3] (949 bytes).
// 2026-11-18 (not kept): all 240 orders of the front block (steer, gear, rpm, b0, steerSet volatile/plain): best raw 57 -> 55 but norm 79 -> 85. Hunks 3-6 are one cause: the original's strength-reduced hit-normal base is hitNormal[i]+8 (`lea ecx,[esi+0x1e0c]`, copies to [ebx-8],[ebx-4],[ebx]), ours +0; in-body `&hitNormal[i][2]` pointer, loop-carried hn += 3, int nz read first, int b3 local all change the size (924-949). No vector math here (packet unpack), so the x87 vector forms do not apply.
// 2026-11-17 (~80 compiles, 24 insns unchanged): orig induction base is hitNormal[i]+8 (ours +0); normal-copy orders move the base but never to +8; 60 front-block orders: plain steerSet store hoists, volatile is the closest.
// 2026-11-16 r22: 145->129 bytes differ, 45->24 insns: int b0 = state->body[0] hoisted above the steerSet store, position[1] stored before position[2], x/z ints + wheelY loaded before Vec3 local. No gain: steerSet/gear/rpm reorders, hn=&hitNormal[0][2] induction (+15..+36 bytes), b1/b2/b3 locals (spill, 949 bytes).
// 2026-11-10: 926/926 bytes, 145 differ (was 913 bytes, 338). The 13 body dwords are assigned in the original's
// store order: unk14c, unk150, unk154, position[0], unk158, position[2], position[1], then vel[0..5].
// Earlier the same day: The contact branch re-reads V->surface[i] for each
// use (no idx local; the original reloads it through its induction pointer three times), copies friction through a
// float temp (fld/fstp in the original) and the two params through an int pointer; rpm is assigned before gear.
// Left: the steerSet store sits between the handbrake and steer stores in the original; the 13 body dwords are
// stored 14c,150,154,pos0,158,pos1,pos2,vel.. there (whole-struct Q4/V3/V6 copies: worse); register roles at the
// second loop's setup (eax/ecx/edx rotated) and the hit-normal induction pointer base (+0x1e0c vs +0x1e04).
// Semantics complete; 917 vs 926 bytes. Multiplying the spring length by the parenthesized normalized compression
// byte matches the target's x87 multiply order. Open: scheduling of body copies (the original loads Car+0x24 late)
// and the hit-array induction pointer (original: Car+0x1e0c + n*12).
// Tried 2026-10-30 night: handbrake/steerSet/steer/gear/rpm volatile barriers, hn=&hitNormal[0][2] induction pointer (hn-2/hn+18/hn+30 args; grows to 939 bytes with extra spill slots); no gain over 74 insns differ, original also stores tyre in a local and tests the call result with the else arm first.
// Tried 2026-10-31 re-pass: inverted if(!hit){active=0}else{...} (-4 bytes) plus volatile steerSet store last (74->73); 10 further variants (steerSet/gear/rpm order, volatile handbrake, block temps, idx volatile, inline tyre) gave no gain; remaining diff is the original's late Car+0x24 body-copy load and Car+0x1e0c+n*12 induction pointers, not a small scheduling slip.
void Car::FUN_004658a0(PlayerSample* packet)
{
    CarStateData* state = (CarStateData*)packet;
    V->throttle = ByteToUnitF(state->throttle);
    FUN_0045da60(ByteToUnitF(state->brake));
    Controls(V)->clutch = ByteToUnitF(state->clutch);
    Drive(V)->handbrake = ByteToUnitF(state->handbrake);
    Controls(V)->steerSet = 1;
    Controls(V)->steer = (float)(state->steer - 128) * 0.007874016f;
    int rpm = state->rpm;
    int gear = (signed char)state->gear;
    Drive(V)->gear = gear;
    Drive(V)->rpm = (float)rpm;
    StateBody* b = V->body;
    b->unk14c = state->body[0];
    b->unk150 = state->body[1];
    b->unk154 = state->body[2];
    b->unk158 = state->body[3];
    *(int*)&V->body->position[0] = state->body[4];
    *(int*)&V->body->position[1] = state->body[5];
    *(int*)&V->body->position[2] = state->body[6];
    V->body->vel[0] = state->body[7];
    V->body->vel[1] = state->body[8];
    V->body->vel[2] = state->body[9];
    V->body->vel[3] = state->body[10];
    V->body->vel[4] = state->body[11];
    V->body->vel[5] = state->body[12];
    b->FUN_0041c390();
    int i;
    for (i = 0; i < 4; i++) {
        float d = V->spring[i].length;
        V->wheel[i].pos[1] = V->wheel[i].topY - d * ((float)state->compression[i] * 0.003921569f);
        V->wheel[i].spin = (float)state->spin[i] * 0.003921569f;
        V->spring[i].load = (float)state->load[i] * 0.003921569f;
        V->spring[i].travel = V->wheel[i].topY - V->wheel[i].pos[1];
    }
    FUN_004581f0();
    float t = V->rideA * 0.45f;
    for (i = 0; i < 4; i++) {
        StateWheel* w = &V->wheel[i];
        Vec3 local(*(Vec3*)w->pos);
        local.y -= V->rideB - t;
        Vec3 world;
        {
            const float* trans = V->body->position;
            const float* matrix = V->body->matrix;
            const float* point = (const float*)&local;
            float* result = (float*)&world;
            TRANSFORM_ADD();
        }
        if (!V->query.FUN_00419770(t + 0.01f, (float*)&world, V->hitNormal[i], V->hitDepth[i], V->hitPoint[i], &V->surface[i])) {
            w->active = 0;
        } else {
            int tyre = V->stage->tyre[V->surface[i]];
            CopyVector(w->normal, V->hitNormal[i]);
            w->surface = V->tyre[tyre];
            { float fr = V->stage->friction[V->surface[i]]; w->friction = fr; }
            { int* np = (int*)V->stage->normal[V->surface[i]]; *(int*)&w->params[0] = np[0]; *(int*)&w->params[1] = np[1]; }
        }
    }
    V->damageOut = (float)state->damage * 0.003921569f;
}

static unsigned char ClampScale(float v, float scale, int lo, int hi);
static float ByteToUnit(int b);

// FUNCTION: RALLYTROPHY 0x465c40
void Car::GetState2(CarState2* packet)
{
    CarWearData* state = (CarWearData*)packet;
    CarStateView* v = (CarStateView*)this;
    for (int i = 0; i < 4; i++) {
        state->a[i] = ClampScale(v->wheel[i].GetWearA(), 255.0f, 0, 255);
        state->b[i] = ClampScale(v->wear[i], 255.0f, 0, 255);
        state->c[i] = ClampScale(v->wheel[i].GetWearC(), 255.0f, 0, 255);
    }
    state->damage[0] = ClampScale(v->wearEngine[1], 255.0f, 0, 255);
    state->damage[1] = ClampScale(v->wearEngine[0], 255.0f, 0, 255);
    state->damage[2] = ClampScale(v->wearEngine[2], 255.0f, 0, 255);
    state->damage[3] = ClampScale(v->wearEngine[3], 255.0f, 0, 255);
}

// FUNCTION: RALLYTROPHY 0x465d50
static unsigned char ClampScale(float v, float scale, int lo, int hi)
{
    v = v * scale;
    int i = FloatToInt(v);
    if (i < lo)
        return lo;
    if (i > hi)
        return hi;
    return i;
}

// original: FUN_00465d80 (declared with CarSetup*, really the wear packet)
// FUNCTION: RALLYTROPHY 0x465d80
void Car::FUN_00465d80(CarSetup* setup)
{
    CarWearData* state = (CarWearData*)setup;
    CarStateView* v = (CarStateView*)this;
    for (int i = 0; i < 4; i++) {
        v->wheel[i].SetWearA(ByteToUnit(state->a[i]));
        v->wear[i] = ByteToUnit(state->b[i]);
        v->wheel[i].SetWearC(ByteToUnit(state->c[i]));
    }
    v->wearEngine[1] = ByteToUnit(state->damage[0]);
    v->wearEngine[0] = ByteToUnit(state->damage[1]);
    v->wearEngine[2] = ByteToUnit(state->damage[2]);
    v->wearEngine[3] = ByteToUnit(state->damage[3]);
}

// FUNCTION: RALLYTROPHY 0x465e40
static float ByteToUnit(int b)
{
    return (float)(b & 0xff) * 0.003921569f;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x465e60
// SYMBOL: _$E23
typedef void Generated_465e60();

// FUNCTION: RALLYTROPHY 0x465e80
// SYMBOL: _$E22
typedef void Generated_465e80();
