// Car update and physics step (0x45ad10-0x45dabf, module end pair 0x45da90/0x45dab0). Map: analysis/range-459890.md section 2.
// Merged from the work groups W3 (steering geometry, timing, SetBrake), W4 (PostUpdate, Update), W5 (PhysicsStep),
// W6 (suspension, wheel contact, brakes) and W7 (Reset / PlaceOnTrack). File-local helpers keep their group prefix.
#include "stage.h"   // the real Stage (Stage::CollectNearPoint), before race.h
#include "race.h"
#include "scene_object.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car.h"
#include "car_particles.h"
#include "wheel_spray.h"
#include "exhaust_smoke.h"
#include "car_tyre_smoke.h"
#include "car_debris.h"
#include "drivetrain.h"
#include "wheel.h"
#include "spring_follower.h"
#include "skid_marks.h"
#include "trail_queue.h"
#include "rec_pool.h"
#include <math.h>
#include <string.h>
#include <stddef.h>
#include "x87_cross.h"
#include "game_options.h"

// ---- W3 helpers ----
// 1 / g; nothing reads it (dead global). The compiler makes two functions of the dynamic initialiser: the init-table
// entry (a jmp, 0x45ad10) and its body (0x45ad20).
// The constants of this file, in the order of the original's .rdata (0x4e1c1c..0x4e1c2c).
static const float W7_kOne = 1.0f;  // 0x4e1c1c
static const float W7_kRay = 15.0f;  // 0x4e1c20
static const float W3_kGravity = 9.81f;  // 0x4e1c24
static const float kMsToSeconds = 0.001f;            // 0x4e1c28
// 0x4e1c28 is a constant of this file (the literal 0.001f is at 0x4e1398).
static float g_inverseGravity = 1.0f / W3_kGravity;  // 0x508f5c

// FUNCTION: RALLYTROPHY 0x45ad10
// SYMBOL: _$E19
// Init-table entry of DAT_00508f5c (jmp to the body).

// FUNCTION: RALLYTROPHY 0x45ad20
// SYMBOL: _$E18
// Dynamic initialiser body: DAT_00508f5c = 1.0f / 9.81f.

// A plain vector (the original's temporaries have no destructor).
#include "cross_product.h"

// ---- W4 helpers ----
#include <math.h>

// Plain vector helpers over Car members.
static inline void W4_Zero(Vec3& p)
{
    p.z = 0;
    p.y = 0;
    p.x = 0;
}

// ---- W5 helpers ----
#include <stddef.h>

// The two scale factors the tyre code reads (src/wheel.cpp): PhysicsStep is their only writer.
// Defined in src/wheel.cpp, as their place in .bss shows (between those of two other files).
extern float g_physicsStep;             // 0x50941c: Car+0x137c
extern float g_physicsRate;             // 0x509418: Car+0x1380

// ---- W6 helpers ----
// x87 transforms of a vector by the body matrix, as in the original (hand-written assembler, operands in
// stack locals): same macros as the Wheel file.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define W6_XFORM_ADD() \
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
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define W6_XFORM() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, result \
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
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+4] \
    __asm fstp dword ptr [eax+8]
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define W6_XFORM_ROW() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, result \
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
    __asm fadd dword ptr [edx+48] \
    __asm fxch st(1) \
    __asm fadd dword ptr [edx+52] \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+56] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

// One suspension record (Car+0xce8 + i*0x34).

// CarBody::depth is the float contact depth at 0x230.
// fakematch: 2026-12-25 (iteration 361, untagged until now): the accessor is ours and has one user, UpdateWheelContact; with body->depth it is 1142 bytes long and 630 differ.
static inline float W6_Depth(const CarBody* b)
{
    return b->depth;
}

// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours; the plain copy of the roughness gives 4 differing bytes in UpdateWheelContact.
static inline float W6_PassFloat(float v)
{
    return v;
}

// dst += v written as v + dst (the original's operand order).
static inline void W6_AddTo(float* dst, const Vec3& v)
{
    dst[0] = v.x + dst[0];
    dst[1] = v.y + dst[1];
    dst[2] = v.z + dst[2];
}

// The anti-roll terms read the lengths through CarSpring::Length(), as CarInput::Update does: an accessor's value is
// a web of its own, so both lengths are loaded before the subtraction.


// ---- W7 helpers ----

// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours; the plain copy of the roughness gives 217 differing bytes in PlaceAt.
inline float W7_PassFloat(float v)
{
    return v;
}

// Transforms *point by the rotation *matrix (rows 0x10 apart), adds *trans and stores the result in *result.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define W7_TRANSFORM_ADD() \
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
// The same with the translation row of the matrix (matrix+0x30) instead of *trans.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define W7_TRANSFORM() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, result \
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
    __asm fadd dword ptr [edx+0x30] \
    __asm fxch st(1) \
    __asm fadd dword ptr [edx+0x34] \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+0x38] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

// out = a x b of the three-float vectors (inline assembler in the original: the operands are loaded from the stack).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define W7_CROSS() \
    __asm mov ecx, a \
    __asm mov edx, b \
    __asm mov eax, dst \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx] \
    __asm fxch st(2) \
    __asm fsubp st(5), st \
    __asm fsubp st(3), st \
    __asm fsubp st(1), st \
    __asm fxch st(2) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+4] \
    __asm fstp dword ptr [eax+8]

inline void W7_Normalize(float* p)
{
    float inv = 1.0f / (float)sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
    p[0] *= inv;
    p[1] *= inv;
    p[2] *= inv;
}

// Non-folded constants (loaded from memory in the original: .rdata 0x4e1c18 / 0x4e1c1c / 0x4e1c20).
#define W7_kTyreScale 0.45f

// ---- functions in address order ----
// FUNCTION: RALLYTROPHY 0x45ad40
// Use math.h's inline float wrappers cosf/sinf/atanf, not (float)cos(...): they delay the int copy past the fsin. The
// front wheels share ONE set of function-scope scratch floats; the rear block reuses the front sp1/tb variables.
// History: analysis/history/car_physics.md
void Car::UpdateSteering(float dt)
{
    if (!this->analog) {
        float a = (float)fabs(this->steerAnalog);
        if (a > this->steerPeak) {
            this->steerPeak = a;
        }
        if ((float)fabs(this->steerDigital) < 0.1f) {
            this->steerPeak = 0;
            this->steerAnalog = (float)pow(1.0f - this->tireCenteringSpeed, dt) * this->steerAnalog;
        } else {
            float rate = (1.0f - this->steerPeak) * this->steeringSpeeds[0] + this->steeringSpeeds[1] * this->steerPeak;
            if (this->steerDigital < 0.0f) {
                rate = -rate;
            }
            float s = rate * dt + this->steerAnalog;
            this->steerAnalog = s;
            if (s > 1.0f) {
                this->steerAnalog = 1.0f;
            } else if (s < -1.0f) {
                this->steerAnalog = -1.0f;
            }
        }
    }

    float x;
    float sp1 = this->spring[1].length;
    float tb = this->frontCamberAngle;
    float s0 = this->spring[0].length; float tb0 = this->frontCamberAngle;
    dt = this->frontStatic[this->setup[2]];
    if (s0 < dt) x = (dt - s0) * this->frontInvStatic[this->setup[2]] * this->frontCamberTravelUp + tb0;
    else x = (s0 - dt) * this->frontInvTravel[this->setup[2]] * this->frontCamberTravelDown + tb0;
    if (sp1 < dt) tb = (dt - sp1) * this->frontInvStatic[this->setup[2]] * this->frontCamberTravelUp + tb;
    else tb = (sp1 - dt) * this->frontInvTravel[this->setup[2]] * this->frontCamberTravelDown + tb;
    float y = tb;
    float steer = this->steerAnalog;
    float l0 = (1.0f - this->wheel[0].steerDamage * 0.5f) * steer - this->wheel[0].steerDamage * 0.25f;
    float l1 = (1.0f - this->wheel[1].steerDamage * 0.5f) * steer + this->wheel[1].steerDamage * 0.25f;
    float a0, a1;
    if (*(unsigned int*)&steer & 0x80000000) {
        a0 = l0 * this->lockOut;
        a1 = l1 * this->lockIn;
    } else {
        a0 = l0 * this->lockIn;
        a1 = l1 * this->lockOut;
    }

    // local.m[0..2] / [4..6] / [8..10] are the wheel's axle / up / forward rows of SceneNode::local (through the
    // Wheel::Axle() / Up() / Forward() accessors stores move here: 194 bytes)
    Wheel* w = &this->wheel[0];
    float cosA = cosf(a0);
    float sinA = sinf(a0);
    w->local.m[8] = sinA;
    w->local.m[9] = 0;
    w->local.m[10] = cosA;
    float sinToe = sinf(x);
    w->local.m[5] = cosf(x);
    w->local.m[4] = sinToe * cosA;
    w->local.m[6] = -(sinToe * sinA);
    X87Cross(&w->local.m[0], &w->local.m[4], &w->local.m[8]);

    w = &this->wheel[1];
    cosA = cosf(a1);
    sinA = sinf(a1);
    w->local.m[8] = sinA;
    w->local.m[9] = 0;
    w->local.m[10] = cosA;
    sinToe = sinf(-y);
    w->local.m[5] = cosf(-y);
    w->local.m[4] = sinToe * cosA;
    w->local.m[6] = -(sinToe * sinA);
    X87Cross(&w->local.m[0], &w->local.m[4], &w->local.m[8]);

    if (this->solidRearAxle) {
        float ang = atanf((this->wheel[2].position.y - this->wheel[3].position.y) /
                                (this->wheel[2].position.x - this->wheel[3].position.x));
        float p = ang - this->rearCamberAngle;
        this->wheel[2].local.m[0] = cosf(p);
        this->wheel[2].local.m[1] = sinf(p);
        float q = ang + this->rearCamberAngle;
        this->wheel[3].local.m[0] = cosf(q);
        this->wheel[3].local.m[1] = sinf(q);
        this->wheel[2].local.up = CrossProduct(this->wheel[2].local.Row(2), this->wheel[2].local.Row(0));
        this->wheel[3].local.up = CrossProduct(this->wheel[3].local.Row(2), this->wheel[3].local.Row(0));
    } else {
        sp1 = this->spring[2].length;
        tb = this->rearCamberAngle;
        float s3 = this->spring[3].length; float cb0 = this->rearCamberAngle;
        float x2;
        dt = this->rearStatic[this->setup[2]];
        if (s3 < dt) x2 = (dt - s3) * this->rearInvStatic[this->setup[2]] * this->rearCamberTravelUp + cb0;
        else x2 = (s3 - dt) * this->rearInvTravel[this->setup[2]] * this->rearCamberTravelDown + cb0;
        if (sp1 < dt) tb = (dt - sp1) * this->rearInvStatic[this->setup[2]] * this->rearCamberTravelUp + tb;
        else tb = (sp1 - dt) * this->rearInvTravel[this->setup[2]] * this->rearCamberTravelDown + tb;
        Wheel* w3 = &this->wheel[3];
        w3->local.m[8] = 0;
        w3->local.m[9] = 0;
        w3->local.m[10] = 1.0f;
        w3->local.m[6] = 0;
        w3->local.m[5] = cosf(x2);
        w3->local.m[4] = sinf(x2);
        X87Cross(&w3->local.m[0], &w3->local.m[4], &w3->local.m[8]);
        Wheel* w2 = &this->wheel[2];
        w2->local.m[5] = cosf(-tb);
        w2->local.m[9] = 0;
        w2->local.m[10] = 1.0f;
        w2->local.m[6] = 0;
        w2->local.m[8] = 0;
        w2->local.m[4] = sinf(-tb);
        X87Cross(&w2->local.m[0], &w2->local.m[4], &w2->local.m[8]);
    }
}


// original: FUN_0045b2c0
// FUNCTION: RALLYTROPHY 0x45b2c0
// prevVel.SetBits(body velocity) is a typed helper; the store order matters.
// History: analysis/history/car_physics.md
void Car::BeginFrame(void* camera, int time, int dt)
{
    raceTime = time;
    dtSec = dt * kMsToSeconds;
    this->camera = (ViewManager*)camera;
    dtMs = dt;
    frameStartTime = time;
    CarBody* b = body;
    frameStartVelocity = b->vel;
    W4_Zero(b->force);
    W4_Zero(b->torque);
    W4_Zero(b->force2);
    W4_Zero(b->torque2);
    tracksUpdated = 0;
    if (camera) {
        ((ViewManager*)camera)->UpdateZone();
    }
    maxStrength = 0;
    hitsApplied = 0;
}

// FUNCTION: RALLYTROPHY 0x45b390
// StagePointCopy preserves the target's integer y-copy before the x87 x-load. The explicit z
// delta store reproduces its stack spill. Evidence: `ev_482eda42dbfbd7e19e133ac34ae46d58a20274d24bb34531c85f16e68882584a`.
void Car::EndFrame()
{
    if (driveLight) {
        Vec3 t;
        t.x = driveLightPos.x;
        t.y = driveLightPos.y;
        t.z = driveLightPos.z;
        float y = t.y;
        CarBody* b = body;
        t.x = t.x + y * b->local.m[1];
        t.y = y * b->local.m[5];
        t.z = t.z + y * b->local.m[9];
        driveLight->position = t;
    }
    float dtSec = dtMs * kMsToSeconds;
    frameAcceleration = body->vel;
    frameAcceleration -= frameStartVelocity;
    frameAcceleration *= 1.0f / dtSec;
    for (int i = 0; i < 4; i++)
        wheel[i].UpdateSpinMatrix(dtSec);
    if (!effectsSuspended) {
        if (camera)
            camera->UpdatePose(dtSec);
        spray.Update(dtSec);
        tyreSmoke.Update(dtSec);
        dust.Update(dtSec);
        sparks.Update(dtSec);
        exhaust.Update(dtSec);
        if (tracksUpdated == 0) {
            tracksTimer = 0.02f;
            if (transparent == 0)
                UpdateTyreTracks();
        }
    }
    UpdateLights();
    UpdateVisuals(dtSec);
    Stage* stage = this->stage;
    ResetPoint* cp = stage->NearestResetPoint(&body->position, 0);
    if (cp) {
        {
            Vec3 d = cp->position;
            d -= body->position;
            float distanceSq = d.SquaredLength();
            if (distanceSq < 100.0f) {
                resetPoint = cp->index;
                distanceToFinish = stage->trackLength - cp->distance;
            }
        }
        if (player->local && replayMode != 2) {
            int id = cp->index;
            int n = resetPointHistoryIndex;
            if (id != resetPointHistory[n]) {
                n = (n + 1) & 3;
                resetPointHistoryIndex = n;
                resetPointHistory[n] = id;
            }
            int idx = resetPointHistoryIndex;
            int cur = resetPointHistory[idx];
            n = idx - 1;
            if (n < 0)
                n = 3;
            wrongWay = 1;
            for (int i = 0; i < 3; i++) {
                int prev = resetPointHistory[n];
                if (prev <= cur) {
                    wrongWay = 0;
                    break;
                }
                n--;
                cur = prev;
                if (n < 0)
                    n = 3;
            }
            if (g_race.damageEnabled) {
                float limit = 0.8f;
                if (g_race.networkGame == 0 && g_race.gameMode != MODE_TIME_TRIAL) {
                    switch (g_options.difficulty) {
                    case 0:
                        limit = 0.9f;
                        break;
                    case 1:
                        limit = 0.8f;
                        break;
                    case 2:
                        limit = 0.7f;
                        break;
                    }
                }
                if (!wrecked) {
                    if (!damageLatch[0] && damageBody > limit) {
                        damageLatch[0] = 1;
                        messageId = 1;
                        messageTime = raceTime;
                    }
                    if (!damageLatch[1] && damageGearbox > limit) {
                        damageLatch[1] = 1;
                        messageId = 7;
                        messageTime = raceTime;
                    }
                    if (!damageLatch[2] && damageEngine > limit) {
                        damageLatch[2] = 1;
                        messageId = 2;
                        messageTime = raceTime;
                    }
                    if (!damageLatch[3] && damageDriveshaft > limit) {
                        damageLatch[3] = 1;
                        messageId = 3;
                        messageTime = raceTime;
                    }
                    if (!damageLatch[4] && GetBrakeDamage() > limit) {
                        damageLatch[4] = 1;
                        messageId = 5;
                        messageTime = raceTime;
                    }
                    if (!damageLatch[5] && GetWheelDamage() > limit) {
                        damageLatch[5] = 1;
                        messageId = 4;
                        messageTime = raceTime;
                    }
                    if (!damageLatch[6] && GetSteeringDamage() > limit) {
                        damageLatch[6] = 1;
                        messageId = 6;
                        messageTime = raceTime;
                    }
                    if (!wrecked && !g_race.networkGame && !g_race.arcadeMode && !g_race.gameMode
                        && g_race.netRace->m_localPlayers.size() == 1) {
                        int n = 0;
                        if (damageLatch[0])
                            n++;
                        if (damageLatch[1])
                            n++;
                        if (damageLatch[2])
                            n++;
                        if (damageLatch[3])
                            n++;
                        if (damageLatch[4])
                            n++;
                        if (damageLatch[5])
                            n++;
                        if (damageLatch[6])
                            n++;
                        if (n > 3) {
                            wrecked = 1;
                            messageId = 8;
                            messageTime = raceTime;
                        }
                    }
                }
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x45b900
void Car::Update(int dt)
{
    CarBody* b = body;
    if (player->kind == 1)
        ShiftToSelectedGear();
    this->dt = dt * kMsToSeconds;
    invDt = 1000.0f / dt;
    float dtClock = (raceTime - frameStartTime) * kMsToSeconds;
    float dtSec = dt * kMsToSeconds;
    if (replayMode)
        recorder.Push(this, raceTime);
    steerCount -= dt;
    if (steerCount <= 0) {
        steerCount = 16;
        steerHist[steerIndex] = steerAnalog;
        steerIndex = (steerIndex + 1) & 7;
    }
    stepAcceleration = body->vel;
    UpdatePointVelocities();
    PhysicsStep(dtSec);
    stepAcceleration = body->vel - stepAcceleration;
    stepAcceleration *= invDt;
    UpdateSpringPoints(dtSec);
    if (replayMode != 2) {
        int s = player->kind;
        if (s == 1 || (s == 0 && player->local))
            UpdateSplits(dt);
    }
    raceTime += dt;
    UpdateSteering(dtSec);
    if (camera)
        camera->UpdateFollowCamera(dtSec);
    if (!effectsSuspended) {
        UpdateDirt(dtSec);
        effectsTimer -= dtSec;
        if (effectsTimer <= 0) {
            effectsTimer += 0.02f;
            if (effectDetail)
                EmitEffects(0.02f, dtClock, this->dtSec - dtClock);
            b->bestWork = 0;
        }
        tracksTimer -= dtSec;
        if (tracksTimer <= 0) {
            tracksTimer += 0.02f;
            if (transparent == 0)
                UpdateTyreTracks();
            tracksUpdated = 1;
        }
        contactTimer -= dtSec;
        if (contactTimer <= 0) {
            contactTimer += 0.02f;
            if (player->kind != 2)
                ProcessContacts();
            contactCount = 0;
            b->maxImpact = 0;
        }
    }
    if (player->local && replayMode != 2) {
        Vec3* vel = &body->vel;
        float speed2 = vel->x * vel->x + vel->y * vel->y + vel->z * vel->z;
        if (maxSpeedSq < speed2)
            maxSpeedSq = speed2;
        if (wrongWay == 0)
            UpdateSurfaceSound();
        DetectStuck(dtSec);
    }
}


// Vector copies between a Vec3 and a float[3] (the Vec3 side is read/written through its pointer, as the original
// does for the body position).
// fakematch: 2026-12-25 (iteration 361, untagged until now): W5_Copy and W5_Set are ours and used once each; with a plain assignment for W5_Copy PhysicsStep is 1974 bytes instead of 2002, for W5_Set 6 bytes differ.
static inline void W5_Copy(float* d, const Vec3& s) { d[0] = s.x; d[1] = s.y; d[2] = s.z; }
static inline void W5_Set(Vec3& d, const float* s) { d.x = s[0]; d.y = s[1]; d.z = s[2]; }

// Squared length, summed x, z, y as the original (VC6 canonicalises a plain one-expression sum to z, x, y).
// fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): the (float)(double) round trip on x*x; parentheses keep x first at the speed2 site.
static inline float W5_LengthSq(const Vec3& v) { return (v.x * v.x) + v.z * v.z + v.y * v.y; }
// fakematch: one-use named squares keep the x, z, y order at the normalise site
// one named square is enough.
static inline float W5_LengthSqN(const Vec3& v) { float xx = v.x * v.x; return v.y * v.y + (xx + v.z * v.z); }

// Dot product, summed z, y, x.
static inline float W5_Dot(const Vec3& a, const float* b) { return a.y * b[1] + a.z * b[2] + a.x * b[0]; }

// The force f applied at the world point p: added to the body force, and (f x (p - centre)) to the torque.
static inline void W5_AddForceAt(CarBody* b, const Vec3& f, const Vec3& p)
{
    Vec3 arm;
    W6_AddTo(&b->force.x, f);
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference `centre`; with b->centre at the three reads 6 bytes of PhysicsStep differ, with `arm -= b->centre` 1942 bytes instead of 2002.
    const Vec3& centre = b->centre;
    arm.x = p.x - centre.x;
    arm.y = p.y - centre.y;
    arm.z = p.z - centre.z;
    b->torque += CrossProduct(f, arm);
}

// FUNCTION: RALLYTROPHY 0x45bc20
// original: FUN_0045bc20
// Exact with tagged steering: rate/step temps, double k, -(down + 0.0f), the two squared-length spellings and six
// unused locals (the x87 operand orders of the torque adds follow the local count).
// One physics step of dt seconds: gravity, aerodynamic drag and downforce, suspension, brakes, drivetrain, tyre
// forces, rigid body integration and the collision with the stage (restoring the pose when the body hit).
// History: analysis/history/car_physics.md
void Car::PhysicsStep(float dt)
{
    CarBody* b = this->body;
    // The torque add's load order follows the count of named values: the forms below (whole-vector drag, the centre
    // by reference, i per loop, sq) give the right count together, none of them alone.
    // The original reads W3_kGravity (0x4e1c24) here, not the shared literal; with the name 25 bytes differ (order of the loads).
    float weight = b->mass * 9.81f;
    Vec3 gravity(0.0f, -weight, 0.0f);
    float rate = this->invDt; // fakematch: temp copies give the fld/fstp stores
    // Without the copy one commuted add stays (gravity * 0.5f, 6 bytes): an inline setter with both values, `b->force += f` in W5_AddForceAt and `downForce = b->Up()`.
    g_physicsStep = this->dt;
    g_physicsRate = rate;
    this->savedOrientation.v[0] = b->orientation.v[0];
    this->savedOrientation.v[1] = b->orientation.v[1];
    this->savedOrientation.v[2] = b->orientation.v[2];
    this->savedOrientation.v[3] = b->orientation.v[3];
    this->savedMatrix = b->local;
    W5_Copy(&this->savedPosition.x, b->position);
    b->dt = dt;
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference is read once; `b->force += gravity` gives 1974 bytes instead of 2002.
    Vec3& force = b->force;
    force += gravity;
    {
        int n = 0;
        for (int i = 0; i < 4; i++) {
            if (this->wheel[i].active == 0) {
                n++;
            }
        }
        if (n == 4) {
            b->force += gravity * 0.5f;
        }
    }
    Vec3 vel(b->vel);
    float speed2 = W5_LengthSq(vel);
    float e;
    {
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the four locals are for the bytes only; the sum written directly gives 1960 bytes instead of 2002.
        float q0 = this->wheel[0].groundClearance, q1 = this->wheel[1].groundClearance, q2 = this->wheel[2].groundClearance, q3 = this->wheel[3].groundClearance;
        float s = (q3 + q2 + q1 + q0) * 0.625f;
        float sq = s * s;
        // fakematch: 2026-12-25 (iteration 361, untagged until now): a double only for the bytes; `e = (float)exp(..)` gives 1974 bytes instead of 2002.
        double ex = exp(sq * sq * -3.0f);
        e = (float)ex;
    }
    Vec3 wp;
    {
        const float* matrix = b->local.m;
        const float* trans = &b->position.x;
        const float* point = (const float*)&this->downForceCenter;
        float* result = (float*)&wp;
        W6_XFORM_ADD();
    }
    Vec3 downForce;
    W5_Set(downForce, &b->local.m[4]);
    downForce *= -(e * this->downForceConst * speed2);
    W5_AddForceAt(b, downForce, wp);
    if (speed2 > 1.0f) {
        Vec3 wp2;
        float inv;
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the assignment inside the product keeps inv on the x87 stack; in a statement of its own 7 bytes differ.
        vel.x *= (inv = 1.0f / (float)sqrt(W5_LengthSqN(vel)));
        vel.y = vel.y * inv;
        vel.z = vel.z * inv;
        float dragForce;
        {
            float d0 = W5_Dot(vel, &b->local.m[0]);
            float d1 = W5_Dot(vel, &b->local.m[4]);
            float d2 = W5_Dot(vel, &b->local.m[8]);
            float sc = this->damageBody * 0.4f + 1.0f;
            float factor = (d2 * this->aero.z * d2 + d1 * this->aero.y * d1 + d0 * this->aero.x * d0) * sc;
            dragForce = factor * speed2;
        }
        {
            const float* matrix = b->local.m;
            const float* trans = &b->position.x;
            const float* point = (const float*)&this->aeroDragLoc;
            float* result = (float*)&wp2;
            W6_XFORM_ADD();
        }
        W5_AddForceAt(b, vel * -(dragForce + 0.0f), wp2); // fakematch: flips fchs/push order and the torque add
    }
    ApplySuspensionForces();
    b->Integrate();
    SetupBrakes();
    this->drivetrain.SetThrottle(this->throttle);
    this->drivetrain.ComputeEngineTorque();
    this->drivetrain.DistributeDifferential(this->tractionMask);
    int i;
    for (i = 0; i < 4; i++) {
        this->wheel[i].UpdateForces();
    }
    b->Integrate();
    int wasClear = this->bodyContact == 0;
    b->IntegrateRotation();
    CollectNearbyGeometry();
    this->bodyContact = b->Collide(&this->nearbyQuery, 0);
    if (this->bodyContact) {
        Vec3 delta(this->savedPosition);
        delta -= b->position;
        b->Respond(this, this->stage, 1);
        b->orientation.v[0] = this->savedOrientation.v[0];
        b->orientation.v[1] = this->savedOrientation.v[1];
        b->orientation.v[2] = this->savedOrientation.v[2];
        b->orientation.v[3] = this->savedOrientation.v[3];
        b->position = this->savedPosition;
        b->local = this->savedMatrix;
        b->UpdateDerived();
        b->IntegrateRotation();
        b->Damp(this->linearDamping, this->angularDamping);
        if (wasClear) {
            delta.x *= 0.05f;
            delta.y *= 0.05f;
            delta.z *= 0.05f;
            b->position += delta;
            Vec3 centre = b->centre; // the centre of mass moves with the body (copied out and back, as the original)
            centre.x += delta.x;
            centre.y += delta.y;
            centre.z += delta.z;
            b->centre.x = centre.x;
            b->centre.y = centre.y;
            b->centre.z = centre.z;
        }
    } else {
        b->Damp(this->linearDamping, this->angularDamping);
    }
    UpdateWheelContact();
    for (i = 0; i < 4; i++) {
        this->wheel[i].IntegrateSpin(dt);
    }
    this->drivetrain.Update(this->tractionMask, dt);
    this->bodyHits = 0;
}


// FUNCTION: RALLYTROPHY 0x45c400
// Per wheel: spring force + anti-roll term, applied to the body force and (arm x force) torque.
// Exact: the if/else damping products make VC6 base the spring IV at vel, the per-wheel `last` output pointer sits at
// the loop top (latch order), each asm transform has its own operand block and the anti-roll lengths come through
// an accessor.
// History: analysis/history/car_physics.md
void Car::ApplySuspensionForces()
{
    CarBody* body = this->body;
    float front = (this->spring[1].Length() - this->spring[0].Length()) * this->frontRollBar[this->setup[2]];
    float rear = (this->spring[2].Length() - this->spring[3].Length()) * this->rearRollBar[this->setup[2]];
    float arb[4];
    arb[0] = front;
    arb[1] = -front;
    arb[3] = rear;
    arb[2] = -rear;
    Wheel* w = &this->wheel[0];
    for (int i = 0; i < 4; i++, w++) {
        CarSpring* s = &this->spring[i];
        float* last = &this->lastLoad[i]; // at the loop top: the latch then steps arb's IV before this one
        if (w->active) {
            float f = s->rest - s->length;
            f *= s->springConst;
            // damping as an if/else of two products (not a ?: factor): this makes VC6 base the spring IV at vel
            if (*(unsigned int*)&s->vel & 0x80000000) {
                f += s->rebound * s->vel;
            } else {
                f += s->bump * s->vel;
            }
            int comp = *(int*)&s->length;
            int limit = s->limitBits;
            if (comp < limit) {
                f += (s->limit - s->length) * s->bumperConst;
            }
            f += arb[i];
            if (*(unsigned int*)&f & 0x80000000) {
                f = 0.0f;
            }
            const float* point = &w->local.Row(1).x; // stored before dead's EH state (row 1 of SceneNode::local)
            Vec3 dead;
            {
                const float* matrix = body->local.m;
                float* result = (float*)&dead;
                W6_XFORM();
            }
            Vec3 force = body->local.Row(1) * f;
            Vec3 world;
            { // own operand locals (the original re-stores matrix in a new slot)
                const float* trans = &body->position.x;
                const float* matrix = body->local.m;
                const float* point = &s->anchor.x;
                float* result = (float*)&world;
                W6_XFORM_ADD();
            }
            {
                Vec3 arm; // declared before the force add, in its own block (frame slot below dead)
                body->force += force;
                arm = world;
                arm -= body->centre;
                body->torque += CrossProduct(force, arm);
            }
            float lf = (*(unsigned int*)&f & 0x80000000) ? 0.0f : f;
            *last = lf;
            w->load = lf;
        } else {
            *last = 0.0f;
            w->load = 0.0f;
        }
    }
}


// Turns an up axis into the downward probe ray of the given length (the three sphere casts of PlaceAt).
// One helper for the three casts; PlaceAt's comment has the trace. UpdateWheelContact's probe ray uses it too.
static inline void W7_ScaleNegated(Vec3& d, const float& length)
{
    float k = -length;
    d *= k;
}

// FUNCTION: RALLYTROPHY 0x45c700
// Wheel contact of the four wheels: spring travel and force, the surface under each wheel, its friction and tyre parameters.
// Exact. (1) Base registers: the loop pass merges the field addresses of one object into the one with the most uses;
// an address reached through a reference or a sub-object is made one round later and visited first. `rate` as a
// reference makes spring.vel the base (+0x28), the copy constructor of `local` makes wheel.vec124.z the base (+0x12c);
// vec124.y must keep fewer uses than z collects, so t2 and compress read it directly. (2) Scheduler: accesses through
// references with equal offsets inside their object get alias edges. top / active hold the store of active below the
// load of vec124.y; rate / height / active hold the stores of compress and vel above position.y and the load of active.
// (3) `add ecx,0x5a` has priority 27; the store of normal.y had 25 and needs two more edges: the 8-byte copy into
// `params` through a reference overlaps it twice.
// History: analysis/history/car_physics.md
void Car::UpdateWheelContact()
{
    float radius = tireWidth * 0.45f;
    float loadForce = body->local.m[5] * tireMass * 9.81f;
    for (int i = 0; i < 4; i++) {
        Wheel* w = &wheel[i];
        CarSpring* sp = &spring[i];
        // fakematch: 2026-12-23 (iteration 328): four fields read and written through references (vec124.y partly direct); see the note above the function.
        const float& top = w->suspensionTop.y;
        float& rate = sp->vel;
        float& height = w->position.y;
        int& active = w->active;
        Vec3 world;
        Vec3 v; // never used, as in Collide / CollideWith; the original has it in its unwind data
        float rideTop = sp->suspMax + tireRadius;
        float rideHeight = tireRadius;
        float t = W7_kOne + rideTop;
        Vec3 local(w->suspensionTop);
        // A separate `+=`: the original loads the point first, then adds radius.
        local.y += radius;
        const float* matrix = body->local.m;
        const float* point = (const float*)&local;
        float* result = (float*)&world;
        W6_XFORM_ROW();
        Vec3 dir = body->Up();
        W7_ScaleNegated(dir, t);
        world += body->position;
        float hFrac = nearbyQuery.Cast(radius, &world, &dir, 0, 0);
        float dist = hFrac * t;
        // comp and the rideTop test use the x87 product hFrac * t, not the stored dist (the original's operands)
        float comp = W6_Depth(body) + (hFrac * t + radius - local.y);
        if (comp < 0.0f) {
            comp = 0.0f;
        }
        w->groundClearance = comp;
        float x;
        if (hFrac * t >= rideTop) {
            active = 0;
            x = rideTop - rideHeight;
        } else {
            active = 1;
            x = hFrac * t - rideHeight;
        }
        if (x < 0.0f) {
            x = 0.0f;
        }
        float V = rate;
        float s = (sp->rest - sp->length) * sp->springConst;
        s += (((*(unsigned int*)&rate) & 0x80000000) ? sp->rebound : sp->bump) * rate;
        // bump-stop test on the float bits, written as in ApplySuspensionForces (0x45c400, exact) for the same spring fields
        // (the original's eax compare)
        int compBits = *(int*)&sp->length;
        int limitBits = *(int*)&sp->limit;
        if (compBits < limitBits) {
            s += (sp->limit - sp->length) * sp->bumperConst;
        }
        s += loadForce;
        float prev = height;
        float vNew = V - (s * dt) * invTireMass;
        float pNew = vNew * dt + prev;
        float t2 = w->suspensionTop.y - x;
        float a = (t2 - prev) * invDt;
        float vel;
        if (t2 < pNew) {
            if (pNew > top - sp->MinLength()) {
                vel = (float)fabs(vNew) * -0.7f;
                t2 = top - sp->MinLength();
            } else {
                vel = vNew; // before `t2 = pNew`: pNew then takes t's slot as in the original
                t2 = pNew;
            }
            active = 0;
        } else {
            if (t2 > top - sp->MinLength()) {
                if (a < 0.0f) {
                    a = 0.0f;
                } else if (a > 10.0f) {
                    a = 10.0f;
                }
                t2 = top - sp->MinLength();
            }
            if (hFrac == 1.0f) {
                a = 0.0f;
            }
            vel = a;
        }
        sp->length = w->suspensionTop.y - t2;
        rate = vel;
        height = t2;
        if (active) {
            world -= body->local.Row(1) * dist; // original's vector class is ScenePoint (0x40b0c0)
            // Failure first, `int tyre` before the normal copy and the range through a pointer: the shape of the exact
            // sibling Car::SetState (0x4658a0).
            if (!nearbyQuery.ContactList(radius + 0.01f, &world, &hitNormal[i], &contactPoint[i], &contactNormal[i], &wheelSurface[i])) {
                active = 0;
            } else {
                Stage* st = this->stage;
                int tyre = st->scene.dynamics[wheelSurface[i]];
                w->normal = hitNormal[i]; // ScenePoint copy: the Vec3 assignment builds 1135 bytes / 277 differing
                *(void**)&w->surface = &tyreSurface[tyre];
                w->roughness = W6_PassFloat(st->roughness[wheelSurface[i]]);
                const Vec2* range = &st->forceRange[wheelSurface[i]];
                // fakematch: 2026-12-23 (iteration 328): `range` and `params` are used once; see the note above the function.
                Vec3& params = w->params;
                memcpy(&params, range, sizeof(st->forceRange[0]));
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x45cb80
// original: FUN_0045cb80 (brake torque per wheel from input, bias and brake damage)
void Car::SetupBrakes()
{
    float b = this->brake * this->brakeTorque * 0.5f;
    float f = b * this->brakeFrontShare;
    this->wheel[0].brakingTorque = (1.0f - this->wheel[0].brakeDamage * 0.7f) * f;
    this->wheel[1].brakingTorque = (1.0f - this->wheel[1].brakeDamage * 0.7f) * f;
    float r = (1.0f - this->brakeFrontShare) * b;
    float h = this->handbrake * this->handBrakeTorque * 0.5f;
    this->wheel[2].brakingTorque = (1.0f - this->wheel[2].brakeDamage * 0.7f) * r + h;
    this->wheel[3].brakingTorque = (1.0f - this->wheel[3].brakeDamage * 0.7f) * r + h;
}

// original: FUN_0045cc30 (Car::Reset / PlaceOnTrack: clear the per-race state, place the car at `start` with the
// orientation `world`, drop it onto the terrain and settle the suspension with 100 physics steps)
// The vector-clear helper of the preamble: ctor-free stores into the Vec3 members (the inline-helper lever; plain
// `v.x = v.y = v.z = 0` on a Vec3 member schedules its stores differently from the original's float[3]).
static inline void W7_Zero(Vec3& v)
{
    v.x = v.y = v.z = 0;
}

// FUNCTION: RALLYTROPHY 0x45cc30
// What makes it match: W7_ScaleNegated for `dir` in all three casts; the right / fwd axes stored through the body before
// the operand pointers of the cross product; `wp` declared first in the settle loop; the translation row cleared as a
// Vec3 before pos is assigned; the query's box corners copied whole by SetBox (Vec3 members).
// History: analysis/history/car_physics.md
void Car::PlaceAt(const Vec3& start, const SceneTransform& world)
{
    CarBody* body = this->body;
    int i;
    maxStrength = 0;
    stuckState = 0;
    stuckTime = 0;
    contactCount = 0;
    unk1420 = 0;
    unk1424 = 0;
    cubeMapDraws = 0;
    wrongWay = 0;
    resetPointHistoryIndex = 0;
    for (i = 0; i < 4; i++)
        resetPointHistory[i] = 0;
    spray.Clear();
    tyreSmoke.Clear();
    dust.Clear();
    sparks.Clear();
    exhaust.Clear();
    steerHalf = 0.5f;
    armLevel = 0.5f;
    shifting = 0;
    shiftProgress = 0;
    lastPaceNote = 0;
    queue.Clear();
    paceNoteRingHead = 0;
    for (i = 0; i < 16; i++)
        paceNoteRing[i] = 0;
    W7_Zero(frameAcceleration);
    bodyContact = 0;
    bodyHits = 0;
    skipInput = 0;
    throttle = 0;
    brake = 0;
    handbrake = 0;
    steerDigital = 0;
    steerPeak = 0;
    steerAnalog = 0;
    drivetrain.ResetState();
    trunkSpring.Reset();
    hoodSpring.Reset();
    W7_Zero(smoothAcceleration);
    W7_Zero(smoothRearAcceleration);
    W7_Zero(smoothFrontAcceleration);
    W7_Zero(smoothDriverAcceleration);
    W7_Zero(smoothCoDriverAcceleration);
    contactTimer = 0.02f;
    effectsTimer = 0.02f;
    tracksTimer = 0.02f;
    W7_Zero(driverSway);
    steeringNoise = 0;
    W7_Zero(cockpitCameraSway);
    for (i = 0; i < 8; i++)
        steerHist[i] = 0;
    steerIndex = steerCount = 0;
    for (i = 0; i < 4; i++)
        wheel[i].Reset();

    Vec3 pos = start;
    pos += world.Row(1);
    memcpy(&body->local.m[0], &world, 64);
    body->local.Row(3) = Vec3(0.0f, 0.0f, 0.0f);
    body->position = pos;
    SceneSphere sphere;
    Vec3 top(pos);
    Vec3 bottom(pos);
    bottom -= world.Row(1) * W7_kRay;
    sphere.center = (bottom + top) * 0.5f;
    float r = (float)sqrt((sphere.center - top).SquaredLength()) + body->ownBounds.radius;
    sphere.radius = r;
    Vec3 mn;
    Vec3 mx;
    mn.x = sphere.center.x - r;
    mn.y = sphere.center.y - r;
    mn.z = sphere.center.z - r;
    mx.x = sphere.center.x + r;
    mx.y = sphere.center.y + r;
    mx.z = sphere.center.z + r;
    TriCollector* q = &placementQuery;
    q->Reset();
    placementQuery.SetSphere(&sphere);
    q->mn = mn;   // whole vectors here (SetBox stores the numbers: 23 bytes off).
    q->mx = mx;
    this->stage->CollectNearPoint(q, &sphere);

    if (body->local.m[10] >= 0.999f && body->local.m[5] >= 0.999f && body->local.m[0] >= 0.999f) {
        float best = W7_kRay + W7_kRay;
        float lowDrop = 0.0f;
        float h[4];
        BYTE hit[4];
        for (i = 0; i < 4; i++) {
            Vec3 wp;
            {
                const float* point = &wheel[i].suspensionTop.x;
                const float* matrix = (const float*)&body->local.m[0];
                float* result = (float*)&wp;
                W7_TRANSFORM();
            }
            wp += body->position;
            Vec3 dir(body->Up());
            W7_ScaleNegated(dir, W7_kRay);
            float r = q->Cast(tireRadius, &wp, &dir, 0, 0);
            if (r < 1.0f) {
                if (r < best) {
                    best = r;
                    float rest = spring[i].suspMax;
                    lowDrop = r * W7_kRay - rest;
                }
                h[i] = r * W7_kRay;
                hit[i] = 1;
                if (i < 2)
                    h[i] -= frontStatic[setup[2]];
                else
                    h[i] -= rearStatic[setup[2]];
            } else {
                hit[i] = 0;
            }
        }
        if ((hit[0] || hit[1]) && (hit[2] || hit[3])) {
            body->position -= body->Up() * lowDrop;
            float front = 0.0f;
            float rear = 0.0f;
            float k = 2.0f;
            if (hit[0]) {
                front = h[0];
                k = 1.0f;
            }
            if (hit[1]) {
                front = h[1] + front;
                k *= 0.5f;
            }
            front = k * front;
            k = 2.0f;
            if (hit[2]) {
                rear = h[2];
                k = 1.0f;
            }
            if (hit[3]) {
                rear += h[3];
                k *= 0.5f;
            }
            rear = rear * k;
            body->local.m[8] = 0;
            body->local.m[0] = 1.0f;
            body->local.m[9] = rear - front;
            body->local.m[1] = 0;
            body->local.m[2] = 0;
            body->local.m[10] = wheel[0].position.z - wheel[2].position.z;
            float* a = &body->local.m[8];
            const float* b = &body->local.m[0];
            W7_Normalize(a);
            float* dst = &body->local.m[4];
            W7_CROSS();
            W7_Normalize(&body->local.m[4]);
        }
    }

    float best = W7_kRay + W7_kRay;
    float off = 0.0f;
    for (i = 0; i < 4; i++) {
        Vec3 wp;
        {
            const float* point = &wheel[i].suspensionTop.x;
            const float* matrix = (const float*)&body->local.m[0];
            float* result = (float*)&wp;
            W7_TRANSFORM();
        }
        wp += body->position;
        Vec3 dir(body->Up());
        W7_ScaleNegated(dir, W7_kRay);
        float r = q->Cast(tireRadius, &wp, &dir, 0, 0);
        if (r < best) {
            best = r;
            if (i < 2)
                off = r * W7_kRay - frontStatic[setup[2]];
            else
                off = r * W7_kRay - rearStatic[setup[2]];
        }
    }
    body->position -= body->Up() * off;

    float rr = tireWidth * W7_kTyreScale;
    for (i = 0; i < 4; i++) {
        Vec3 wp;
        Wheel* w = &wheel[i];
        float a = spring[i].suspMax + tireRadius;
        float rh = tireRadius;
        float len = a + W7_kOne;
        Vec3 qp(w->suspensionTop);
        qp.y += rr;
        {
            const float* point = (const float*)&qp;
            const float* matrix = (const float*)&this->body->Right();
            float* result = (float*)&wp;
            W7_TRANSFORM();
        }
        wp += this->body->position;
        Vec3 dir(this->body->Up());
        W7_ScaleNegated(dir, len);
        float r = q->Cast(rr, &wp, &dir, 0, 0);
        float dist = r * len;
        float base = this->body->depth;
        float c = base + (dist + rr - qp.y);
        if (c < 0.0f)
            c = 0.0f;
        w->groundClearance = c;
        float e;
        if (dist > a) {
            w->active = 0;
            e = a - rh;
        } else {
            w->active = 1;
            e = dist - rh;
            if (e < 0.0f)
                e = 0.0f;
        }
        float f = w->suspensionTop.y - e;
        if (f > w->suspensionTop.y - spring[i].MinLength())
            f = w->suspensionTop.y - spring[i].MinLength();
        spring[i].length = w->suspensionTop.y - f;
        spring[i].vel = 0;
        hitNormal[i].x = 0;
        hitNormal[i].z = 0;
        hitNormal[i].y = 1.0f;
        w->unk27c = 0;
        w->brakingTorque = 0;
        w->spin = 0;
        w->lonSlipVelocity = 0;
        w->latSlipVelocity = 0;
        wheelSurface[i] = 0;
        lastLoad[i] = 0;
        skid[i].Expire();
        w->position.y = f;
        if (w->active) {
            Vec3 u(w->position);
            u.y -= tireRadius - rr;
            {
                const float* trans = (const float*)&this->body->position;
                const float* matrix = (const float*)&this->body->Right();
                const float* point = (const float*)&u;
                float* result = (float*)&wp;
                W7_TRANSFORM_ADD();
            }
            if (!q->ContactList(rr + 0.01f, &wp, &hitNormal[i], &contactPoint[i], &contactNormal[i], &wheelSurface[i])) {
                w->active = 0;
            } else {
                int s = this->stage->scene.dynamics[wheelSurface[i]];
                w->normal = hitNormal[i];
                w->surface = (WheelTyreSurface*)&tyreSurface[s];
                w->roughness = W7_PassFloat(this->stage->roughness[wheelSurface[i]]);
                const Vec2* pr = &this->stage->forceRange[wheelSurface[i]];
                w->params.x = pr->x;
                w->params.y = pr->y;
            }
        }
    }
    CollectNearbyGeometry();
    body->Reset();
    dt = 0.01f;
    invDt = 100.0f;
    for (i = 0; i < 100; i++)
        PhysicsStep(0.01f);
    for (i = 0; i < 8; i++)
        steerHist[i] = 0;
    steerIndex = steerCount = 0;
    body->Reset();
    for (i = 0; i < 4; i++)
        wheel[i].Reset();
    drivetrain.ResetState();
}

// FUNCTION: RALLYTROPHY 0x45da60
void Car::SetBrake(float a)
{
    this->brake = this->skipInput ? 1.0f : a;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration. The pair is only emitted
// when the translation unit instantiates the STL statics (the other functions of this file do); with the static
// initialiser above the compiler numbers them _$E26 / _$E25 (the numbers move with the reference-bound temporaries of
// the whole file).

// FUNCTION: RALLYTROPHY 0x45da90
// SYMBOL: _$E26

// FUNCTION: RALLYTROPHY 0x45dab0
// SYMBOL: _$E25

