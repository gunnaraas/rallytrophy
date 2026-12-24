// Car replay and network state glue (0x4654f0-0x465e5f, stub 0x465e60). Map: analysis/range-4649f0.md section 2.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_4654f0.h"

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// original: FUN_004654f0
// FUNCTION: RALLYTROPHY 0x4654f0
void Car::SetReplayMode(int mode)
{
    CarReplayView* v = (CarReplayView*)this;
    if (v->replayMode)
        v->recorder.Stop();
    v->replayMode = mode;
    if (mode)
        v->recorder.Start(mode);
}

// FUNCTION: RALLYTROPHY 0x465530
void Car::LoadReplay(const char* name)
{
    ((CarReplayView*)this)->recorder.Load(name);
}

// FUNCTION: RALLYTROPHY 0x465550
void Car::SaveReplay(const char* name)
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
    state->clutch = ClampByte(V->handbrake);
    state->handbrake = ClampByte(V->clutch);
    {
        int s = FloatToInt(V->steerAnalog * 127.0f) + 128;
        if (s < 0)
            s = 0;
        else if (s > 255)
            s = 255;
        state->steer = s;
    }
    float ring[8];
    int head = V->steerIndex;
    for (i = 8; i; i--)
        ring[8 - i] = V->steerHist[head++ & 7];
    float newest = ring[4] + ring[5] + ring[6] + ring[7];
    float oldest = ring[0] + ring[1] + ring[2] + ring[3];
    state->steerRate = FloatToInt((newest * 0.25f - oldest * 0.25f) * 16383.0f);
    int g = V->gear;
    state->gear = g;
    state->rpm = FloatToInt(V->rpm);
    CarBody* b = V->body;
    state->body[0] = *(int*)&b->src14c.x;
    state->body[1] = *(int*)&b->src14c.y;
    state->body[2] = *(int*)&b->src14c.z;
    state->body[3] = *(int*)&b->src14c.w;
    state->body[4] = *(int*)&b->position.x;
    state->body[5] = *(int*)&b->position.y;
    state->body[6] = *(int*)&b->position.z;
    state->body[7] = *(int*)&b->linMom.x;
    state->body[8] = *(int*)&b->linMom.y;
    state->body[9] = *(int*)&b->linMom.z;
    state->body[10] = *(int*)&b->angMom.x;
    state->body[11] = *(int*)&b->angMom.y;
    state->body[12] = *(int*)&b->angMom.z;
    for (i = 0; i < 4; i++) {
        state->compression[i] = ClampByte((V->wheel[i].topY - V->wheel[i].position[1]) / V->spring[i].length);
        state->spin[i] = ClampShort(V->wheel[i].spin);
        state->load[i] = ClampShort(V->spring[i].load);
    }
    if (V->damageSet)
        state->damage = ClampByte(V->damage);
    else
        state->damage = 0;
}

// Transforms *point by the rotation *matrix (rows 0x10 apart) and adds *trans into *result.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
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
    float throttle, brake, handbrake;  // 0x00
    BYTE unk0c[8];
    float steer;                       // 0x14
    BYTE steerSet;                     // 0x18
};
struct StateDrive {
    BYTE unk0[4];
    float clutch;                      // 0x04: Car+0xf80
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
// Hit normal is copied by an inline CopyVector helper, the wheel position by the Vec3 copy constructor then
// `local.y -= ...`;
// control stores stay in source order via inline accessors (Controls, Drive), rpm/gear read into locals rpm first;
// the 13 body dwords are in plain packet order (rotation words through local `b`, position/velocities through
// V->body).
// History: analysis/history/unk_4654f0.md
void Car::SetState(PlayerSample* packet)
{
    CarStateData* state = (CarStateData*)packet;
    V->throttle = ByteToUnitF(state->throttle);
    SetBrake(ByteToUnitF(state->brake));
    Controls(V)->handbrake = ByteToUnitF(state->clutch);
    Drive(V)->clutch = ByteToUnitF(state->handbrake);
    Controls(V)->steerSet = 1;
    Controls(V)->steer = (float)(state->steer - 128) * 0.007874016f;
    int rpm = state->rpm;
    int gear = (signed char)state->gear;
    Drive(V)->gear = gear;
    Drive(V)->rpm = (float)rpm;
    CarBody* b = V->body;
    *(int*)&b->src14c.x = state->body[0];
    *(int*)&b->src14c.y = state->body[1];
    *(int*)&b->src14c.z = state->body[2];
    *(int*)&b->src14c.w = state->body[3];
    *(int*)&V->body->position.x = state->body[4];
    *(int*)&V->body->position.y = state->body[5];
    *(int*)&V->body->position.z = state->body[6];
    *(int*)&V->body->linMom.x = state->body[7];
    *(int*)&V->body->linMom.y = state->body[8];
    *(int*)&V->body->linMom.z = state->body[9];
    *(int*)&V->body->angMom.x = state->body[10];
    *(int*)&V->body->angMom.y = state->body[11];
    *(int*)&V->body->angMom.z = state->body[12];
    b->UpdateDerived();
    int i;
    for (i = 0; i < 4; i++) {
        float d = V->spring[i].length;
        V->wheel[i].position[1] = V->wheel[i].topY - d * ((float)state->compression[i] * 0.003921569f);
        V->wheel[i].spin = (float)state->spin[i] * 0.003921569f;
        V->spring[i].load = (float)state->load[i] * 0.003921569f;
        V->spring[i].travel = V->wheel[i].topY - V->wheel[i].position[1];
    }
    CollectNearbyGeometry();
    float t = V->tireWidth * 0.45f;
    for (i = 0; i < 4; i++) {
        StateWheel* w = &V->wheel[i];
        Vec3 local(*(Vec3*)w->position);
        local.y -= V->tireRadius - t;
        Vec3 world;
        {
            const float* trans = &V->body->position.x;
            const float* matrix = V->body->local.m;
            const float* point = (const float*)&local;
            float* result = (float*)&world;
            TRANSFORM_ADD();
        }
        if (!V->query.Contact(t + 0.01f, &world, V->hitNormal[i], V->hitDepth[i], V->hitPoint[i], &V->wheelSurface[i])) {
            w->active = 0;
        } else {
            int tyre = V->stage->tyre[V->wheelSurface[i]];
            CopyVector(w->normal, V->hitNormal[i]);
            w->surface = V->tyreSurface[tyre];
            { float fr = V->stage->friction[V->wheelSurface[i]]; w->friction = fr; }
            { int* np = (int*)V->stage->normal[V->wheelSurface[i]]; *(int*)&w->params[0] = np[0]; *(int*)&w->params[1] = np[1]; }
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
        state->b[i] = ClampScale(wheelDamage[i], 255.0f, 0, 255);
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
void Car::SetState2(CarSetup* setup)
{
    CarWearData* state = (CarWearData*)setup;
    CarStateView* v = (CarStateView*)this;
    for (int i = 0; i < 4; i++) {
        v->wheel[i].SetWearA(ByteToUnit(state->a[i]));
        wheelDamage[i] = ByteToUnit(state->b[i]);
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
