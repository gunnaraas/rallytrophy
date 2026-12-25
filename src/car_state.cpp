// Car replay and network state glue (0x4654f0-0x465e5f, stub 0x465e60). Map: analysis/range-4649f0.md section 2.
// Formerly src/unk_4654f0.cpp.
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_state.h"
#include "stage.h"

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// 2026-12-24 (iteration 345): the two scales are constants of this file, not shared literals (their own places in .rdata). Previous lines: commit e4b59d99.
static const float kByteUnit = 1.0f / 255.0f;   // 0x4e1e8c
static const float kSteerUnit = 1.0f / 127.0f;  // 0x4e1e90

// original: FUN_004654f0
// FUNCTION: RALLYTROPHY 0x4654f0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::SetReplayMode(int mode)
{
    if (replayMode)
        recorder.Stop();
    replayMode = mode;
    if (mode)
        recorder.Start(mode);
}

// FUNCTION: RALLYTROPHY 0x465530
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::LoadReplay(const char* name)
{
    recorder.Load(name);
}

// FUNCTION: RALLYTROPHY 0x465550
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::SaveReplay(const char* name)
{
    recorder.Save(name);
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

// 2026-12-24 (iteration 341): CarStateData reads and writes the Car members; the macro V (this as CarStateView) is gone. Previous lines: commit a8c87605.

// FUNCTION: RALLYTROPHY 0x465570
void Car::GetState(CarState* packet)
{
    CarStateData* state = (CarStateData*)packet;
        int i;
    state->throttle = ClampByte(throttle);
    state->brake = ClampByte(brake);
    state->handbrake = ClampByte(handbrake);
    state->clutch = ClampByte(drivetrain.clutch);
    {
        int s = FloatToInt(steerAnalog * 127.0f) + 128;
        if (s < 0)
            s = 0;
        else if (s > 255)
            s = 255;
        state->steer = s;
    }
    float ring[8];
    int head = steerIndex;
    for (i = 8; i; i--)
        ring[8 - i] = steerHist[head++ & 7];
    float newest = ring[4] + ring[5] + ring[6] + ring[7];
    float oldest = ring[0] + ring[1] + ring[2] + ring[3];
    state->steerRate = FloatToInt((newest * 0.25f - oldest * 0.25f) * 16383.0f);
    int g = drivetrain.gear;
    state->gear = g;
    state->rpm = FloatToInt(drivetrain.engineSpeed);
    CarBody* b = body;
    // 2026-12-24 (iteration 341): the packet holds a quaternion and three vectors (were int body[13]). Previous lines: commit a8c87605.
    state->rotation.x = b->orientation.x;
    state->rotation.y = b->orientation.y;
    state->rotation.z = b->orientation.z;
    state->rotation.w = b->orientation.w;
    state->position = b->position;
    state->linMom = b->linMom;
    state->angMom = b->angMom;
    for (i = 0; i < 4; i++) {
        state->compression[i] = ClampByte((wheel[i].suspensionTop.y - wheel[i].position.y) / spring[i].suspMax);
        state->spin[i] = ClampShort(wheel[i].spin);
        state->springVelocity[i] = ClampShort(spring[i].vel);
    }
    if (shifting)
        state->shiftProgress = ClampByte(armLevel);
    else
        state->shiftProgress = 0;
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
    return (float)b * kByteUnit;
}

// The controls block (Car+0x1338) and the drivetrain block as SetState reaches them: through inline accessors that
// return a sub-object pointer. VC6 keeps a store through such a pointer (plus a non-zero offset) in source order,
// which is what the original shows for the handbrake, steer and rpm stores.
// 2026-12-24 (iteration 341): the overlays StateControls / StateDrive are gone: the Car members, and its drivetrain through this accessor. Previous lines: commit a8c87605.
// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed. Previous lines: commit a957b479.
// fakematch: 2026-12-25 (iteration 361, untagged until now): the accessor is ours; with the member drivetrain 114 bytes of SetState differ (order of the stores).
static inline Drivetrain* Drive(Car* car)
{
    return &car->drivetrain;
}

// 2026-12-25 (iteration 361): CopyVector is gone, nothing called it (same bytes). Previous lines: commit a957b479.

// original: FUN_004658a0 (declared with PlayerSample*, the same packet seen from the player side)
// FUNCTION: RALLYTROPHY 0x4658a0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// The wheel position is copied by the Vec3 copy constructor, then
// `local.y -= ...`;
// control stores stay in source order via the inline accessor Drive, rpm/gear read into locals rpm first;
// the 13 body dwords are in plain packet order (rotation words through local `b`, position/velocities through
// V->body).
// History: analysis/history/car_state.md
void Car::SetState(PlayerSample* packet)
{
    CarStateData* state = (CarStateData*)packet;
    throttle = ByteToUnitF(state->throttle);
    SetBrake(ByteToUnitF(state->brake));
    handbrake = ByteToUnitF(state->handbrake);
    Drive(this)->clutch = ByteToUnitF(state->clutch);
    analog = 1;
    steerAnalog = (float)(state->steer - 128) * kSteerUnit;
    int rpm = state->rpm;
    int gear = (signed char)state->gear;
    Drive(this)->gear = gear;
    Drive(this)->engineSpeed = (float)rpm;
    CarBody* b = body;
    b->orientation.x = state->rotation.x;
    b->orientation.y = state->rotation.y;
    b->orientation.z = state->rotation.z;
    b->orientation.w = state->rotation.w;
    b->position = state->position;
    b->linMom = state->linMom;
    b->angMom = state->angMom;
    b->UpdateDerived();
    int i;
    for (i = 0; i < 4; i++) {
        float d = spring[i].suspMax;
        wheel[i].position.y = wheel[i].suspensionTop.y - d * ((float)state->compression[i] * kByteUnit);
        wheel[i].spin = (float)state->spin[i] * kByteUnit;
        spring[i].vel = (float)state->springVelocity[i] * kByteUnit;
        spring[i].length = wheel[i].suspensionTop.y - wheel[i].position.y;
    }
    CollectNearbyGeometry();
    float t = tireWidth * 0.45f;
    for (i = 0; i < 4; i++) {
        Wheel* w = &wheel[i];
        Vec3 local(w->position);
        local.y -= tireRadius - t;
        Vec3 world;
        {
            const float* trans = &body->position.x;
            const float* matrix = body->local.m;
            const float* point = (const float*)&local;
            float* result = (float*)&world;
            TRANSFORM_ADD();
        }
        if (!nearbyQuery.Contact(t + 0.01f, &world, &hitNormal[i], &contactPoint[i], &contactNormal[i], &wheelSurface[i])) {
            w->active = 0;
        } else {
            int tyre = stage->scene.dynamics[wheelSurface[i]];
            w->normal = hitNormal[i];
            w->surface = (WheelTyreSurface*)&tyreSurface[tyre];
            { float fr = stage->roughness[wheelSurface[i]]; w->roughness = fr; }
            const Vec2& forceRange = stage->forceRange[wheelSurface[i]];
            w->params.x = forceRange.x;
            w->params.y = forceRange.y;
        }
    }
    shiftProgress = (float)state->shiftProgress * kByteUnit;
}

static unsigned char ClampScale(float v, float scale, int lo, int hi);
static float ByteToUnit(int b);

// FUNCTION: RALLYTROPHY 0x465c40
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::GetState2(CarState2* packet)
{
    CarWearData* state = (CarWearData*)packet;
    for (int i = 0; i < 4; i++) {
        state->brakeDamage[i] = ClampScale(wheel[i].BrakeDamage(), 255.0f, 0, 255);
        state->wheelDamage[i] = ClampScale(wheelDamage[i], 255.0f, 0, 255);
        state->steerDamage[i] = ClampScale(wheel[i].SteerDamage(), 255.0f, 0, 255);
    }
    state->damage[0] = ClampScale(damageEngine, 255.0f, 0, 255);
    state->damage[1] = ClampScale(damageBody, 255.0f, 0, 255);
    state->damage[2] = ClampScale(damageDriveshaft, 255.0f, 0, 255);
    state->damage[3] = ClampScale(damageGearbox, 255.0f, 0, 255);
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
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::SetState2(CarSetup* setup)
{
    CarWearData* state = (CarWearData*)setup;
    for (int i = 0; i < 4; i++) {
        wheel[i].SetBrakeDamage(ByteToUnit(state->brakeDamage[i]));
        wheelDamage[i] = ByteToUnit(state->wheelDamage[i]);
        wheel[i].SetSteerDamage(ByteToUnit(state->steerDamage[i]));
    }
    damageEngine = ByteToUnit(state->damage[0]);
    damageBody = ByteToUnit(state->damage[1]);
    damageDriveshaft = ByteToUnit(state->damage[2]);
    damageGearbox = ByteToUnit(state->damage[3]);
}

// FUNCTION: RALLYTROPHY 0x465e40
static float ByteToUnit(int b)
{
    return (float)(b & 0xff) * 0.003921569f;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x465e60
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x465e80
// SYMBOL: _$E22
