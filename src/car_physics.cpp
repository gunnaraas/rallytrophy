// Car update and physics step (0x45ad10-0x45dabf, module end pair 0x45da90/0x45dab0). Map: analysis/range-459890.md section 2.
// Formerly src/unk_45ad10.cpp.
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
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e1c1c..0x4e1c2c). Previous lines: commit e4b59d99.
static const float W7_kOne = 1.0f;  // 0x4e1c1c
static const float W7_kRay = 15.0f;  // 0x4e1c20
static const float W3_kGravity = 9.81f;  // 0x4e1c24
static const float kMsToSeconds = 0.001f;            // 0x4e1c28
// 2026-12-24 (iteration 345): 0x4e1c28 is a constant of this file (the literal 0.001f is at 0x4e1398). Previous lines: commit e4b59d99.
static float g_inverseGravity = 1.0f / W3_kGravity;  // 0x508f5c

// FUNCTION: RALLYTROPHY 0x45ad10
// SYMBOL: _$E19
// Init-table entry of DAT_00508f5c (jmp to the body).

// FUNCTION: RALLYTROPHY 0x45ad20
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// SYMBOL: _$E18
// Dynamic initialiser body: DAT_00508f5c = 1.0f / 9.81f.

// A plain vector (the original's temporaries have no destructor).
// 2026-12-24 (iteration 343): W3_Vec is retired (nothing uses it; it was a partial copy of Vec3). Previous lines: commit 8124cf5a.
#include "cross_product.h"

// 2026-12-15 (iteration 203): the file-local W3_Wheel is the real Wheel (include/unk_46c2c0.h): row0/row1/row2 are
// axle/up/forward, `damage` is steer (+0x2a4).
// One wheel of the car as UpdateSteering sees it (stride 0x330 from Car+0x28): the orientation rows at +0x20.
// position: 0x14: relative to the body; row0/row1/row2: 0x20/0x30/0x40; damage: 0x2a4: steering (toe) damage.

// 2026-12-15 (iteration 205): W3_Spring is the real CarSpring (value = compress). Its old text:
// struct W3_Spring {
//     BYTE unk0[0x24];
//     float value;                       // 0x24
//     BYTE unk28[0x34 - 0x28];
// };

// 2026-12-15 (iteration 204): W3_Body is the real CarBody (include/unk_41b9e0.h: vel 0x1cc, force 0x1e4, torque 0x1f0,
// force2 0x1fc, torque2 0x208); no function of this file reads it through the W3 view. Its old text:
// struct W3_Body {
//     BYTE unk0[0x1cc];
//     float velocity[3];                 // 0x1cc
//     BYTE unk1d8[0x1e4 - 0x1d8];
//     float force[3];                    // 0x1e4
//     float torque[3];                   // 0x1f0
//     float extra[3];                    // 0x1fc
//     float extra2[3];                   // 0x208
// };

// 2026-12-15 (iteration 205): W3_CarView is the real CarObject (include/unk_45e480.h; tuning = setup[2], steerInput = steerDigital,
// steer = steerAnalog, steerLocked = analog, centering = tireCenteringSpeed, toe*/camber* = front/rearCamber*, frontRef/In/Out =
// frontStatic/InvStatic/InvTravel, forceBrake = skipInput, clock = raceTime). Its old text:
// struct W3_CarView {
//     BYTE unk0[8];
//     int tuning;                        // 0x08: index into the per-car tables
//     BYTE unkc[0x18 - 0xc];
//     float lockLeft;                    // 0x18
//     float lockRight;                   // 0x1c
//     void* camera;                      // 0x20
//     CarBody* body;                     // 0x24
//     Wheel wheel[4];                 // 0x28
//     W3_Spring spring[4];               // 0xce8
//     BYTE unkdb8[0x10dc - 0xdb8];
//     float steerRate;                   // 0x10dc
//     float steerSpeed;                  // 0x10e0
//     BYTE unk10e4[0x10f4 - 0x10e4];
//     float centering;                   // 0x10f4
//     BYTE unk10f8[0x1120 - 0x10f8];
//     float toeBase;                     // 0x1120
//     float toeIn;                       // 0x1124
//     float toeOut;                      // 0x1128
//     BYTE unk112c[0x1160 - 0x112c];
//     float frontRef[5];                 // 0x1160
//     float frontIn[5];                  // 0x1174
//     float frontOut[5];                 // 0x1188
//     BYTE unk119c[0x11e0 - 0x119c];
//     int fixedRear;                     // 0x11e0
//     float camberBase;                  // 0x11e4
//     float camberIn;                    // 0x11e8
//     float camberOut;                   // 0x11ec
//     BYTE unk11f0[0x1224 - 0x11f0];
//     float rearRef[5];                  // 0x1224
//     float rearIn[5];                   // 0x1238
//     float rearOut[5];                  // 0x124c
//     BYTE unk1260[0x1334 - 0x1260];
//     int forceBrake;                    // 0x1334: nonzero = brake input forced to full
//     BYTE unk1338[0x133c - 0x1338];
//     float brake;                       // 0x133c
//     BYTE unk1340[0x1344 - 0x1340];
//     float steerInput;                  // 0x1344
//     float steerPeak;                   // 0x1348
//     float steer;                       // 0x134c
//     BYTE steerLocked;                  // 0x1350
//     BYTE unk1351[0x1390 - 0x1351];
//     float lastVelocity[3];             // 0x1390
//     BYTE unk139c[0x14f8 - 0x139c];
//     int unk14f8;                       // 0x14f8
//     BYTE unk14fc[0x1bca8 - 0x14fc];
//     int unk1bca8;                      // 0x1bca8
//     BYTE unk1bcac[0x1c910 - 0x1bcac];
//     int unk1c910;                      // 0x1c910
//     BYTE unk1c914[0x1f148 - 0x1c914];
//     int clock;                         // 0x1f148
//     int dtMs;                          // 0x1f14c
//     float dtSec;                       // 0x1f150
//     int prevClock;                     // 0x1f154
//
    // Front toe: the base angle plus the deflection of a front spring from its reference height.
//     float Toe(float base, float spring)
//     {
//         float ref = frontRef[tuning];
//         if (spring < ref) {
//             return (ref - spring) * frontIn[tuning] * toeIn + base;
//         }
//         return (spring - ref) * frontOut[tuning] * toeOut + base;
//     }
    // Rear camber, same shape with the rear tables.
//     float Camber(float base, float spring)
//     {
//         volatile float ref = rearRef[tuning];
//         if (spring < ref) {
//             return (ref - spring) * rearIn[tuning] * camberIn + base;
//         }
//         return (spring - ref) * rearOut[tuning] * camberOut + base;
//     }
// };

// 2026-12-15 (iteration 204): the file-local W3_Camera is the real ViewManager (include/unk_481390.h; Attach = UpdateZone 0x4569e0), Car+0x20
// stays a void* in W3_CarView (nothing in UpdateSteering calls it). Its old text:
// The camera object handed to BeginTiming.
// struct W3_Camera {
//     void Attach();                     // 0x4569e0
// };

// ---- W4 helpers ----
#include <math.h>

// 2026-12-24 (iteration 343): W4_Vec3 (unused) was the Vec3. Previous lines: commit 8124cf5a.

// 2026-12-15 (iteration 204): W4_Camera is the real ViewManager (include/unk_481390.h: Update = UpdateFollowCamera 0x456820,
// Tick = FUN_00456b10, Attach = UpdateZone 0x4569e0) and W4_Recorder is the real RecPool (include/unk_401000.h, 0x2c bytes).
// Their old text:
// The camera object at Car+0x20.
// class W4_Camera {
// public:
//     void Update(float dt);             // 0x456820
//     void Tick(float dt);               // 0x456b10
//     void Attach();                     // 0x4569e0
// };
//
// The recorder at Car+0x1bed0.
// class W4_Recorder {
// public:
//     void Push(Car* car, int clock);    // 0x4013c0
// };

// 2026-12-15 (iteration 215): W4_Body is the real CarBody (include/unk_41b9e0.h: vel 0x1cc, force/torque/force2/torque2 0x1e4.., rot 0x20, d240, d268). Its old text:
#if 0
// The car body (Car+0x24) as these two functions see it.
struct W4_Body {
    BYTE unk0[0x14];
    W4_Vec3 pos;                       // 0x14
    float m[3][4];                     // 0x20: rotation rows
    BYTE unk50[0x1cc - 0x50];
    W4_Vec3 velocity;                  // 0x1cc
    BYTE unk1d8[0x1e4 - 0x1d8];
    W4_Vec3 accum[4];                  // 0x1e4: force/torque accumulators, cleared every step
    BYTE unk214[0x240 - 0x214];
    int unk240;                        // 0x240
    BYTE unk244[0x268 - 0x244];
    int unk268;                        // 0x268
};
#endif

// The shadow caster at Car+0x1f18.
// 2026-12-24 (iteration 343): W4_Shadow was the ShadowCaster (SceneNode::position). Previous lines: commit 8124cf5a.

// 2026-12-15 (iteration 204): W4_Wheel is the real Wheel (include/unk_46c2c0.h, UpdateSpinMatrix 0x46c550). Its old text:
// The wheel (stride 0x330) as the post-update sees it.
// struct W4_Wheel {
//     BYTE unk0[0x330];
//     void UpdateSpinMatrix(float dt);   // 0x46c550
// };

// 2026-12-15 (iteration 203): W4_Player is gone: Player (include/unk_481390.h; its state at 0x40 is roundState).
// struct W4_Player {
//     BYTE unk0[0x38];
//     int local;                         // 0x38
//     int unk3c;
//     int state;                         // 0x40
// };

// 2026-12-15 (iteration 215): ctor-free vector helpers over Car members (the inline-helper lever); the W4_Vec3 methods
// Zero / SetBits / Set stay below for the functions not yet moved.
// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed (also W6_Depth, W7_Zero). Previous lines: commit a957b479.
static inline void W4_Zero(Vec3& p)
{
    p.z = 0;
    p.y = 0;
    p.x = 0;
}
// 2026-12-25 (iteration 361): W4_Set is gone, plain assignments (same bytes). Previous lines: commit a957b479.
// 2026-12-24 (iteration 337): W4_Scale is gone: Vec3::operator*=. Previous lines: commit f36ec135.
// ctrl2 = bodyVel - ctrl2, bit for bit, through the out-of-line subtract 0x414330 whose result is a plain (ctor-free) W4_Vec3.
// The casts bridge the vector types this decomp keeps apart (ScenePoint / Vec3 carry destructors, which would add an EH state
// to Car::Update); not steering.
// 2026-12-15 (iteration 230): W4_SubBits retired; Car::Update writes `ctrl2 = body->vel - ctrl2;` in its body (the real
// Vec3::operator- 0x414330 as a full-expression temporary, no EH state).
#if 0
static __forceinline void W4_SubBits(Car* c)
{
    ((W4_Vec3&)c->ctrl2).SetBits((const W4_Vec3&)c->body->vel - (const W4_Vec3&)c->ctrl2);
}
#endif
// 2026-12-25 (iteration 361): W4_CopyBits is gone, a plain assignment (same bytes). Previous lines: commit a957b479.

// 2026-12-15 (iteration 215): BeginFrame / EndFrame / Update read the real Car members. The only view left is the int at Car+0x1bca8
// (padding BYTE unk1bca8[4] in include/unk_45e480.h: the "no tracks drawn this step" flag), which needs a header member.
// 2026-12-15 (iteration 216): gone, the flag is Car::noTracks (include/unk_45e480.h).
#if 0
struct W4_CarView {
    BYTE unk0[0x1bca8];
    int unk1bca8;                      // 0x1bca8
};
#endif

// 2026-12-15 (iteration 215): the full old view (every member is a Car member now except 0x1bca8; shadow at 0x1f18 is PolyObject*,
// which has no pos). Its old text:
#if 0
struct W4_CarView {
    BYTE unk0[0x20];
    ViewManager* camera;               // 0x20
    W4_Body* body;                     // 0x24
    Wheel wheel[4];                    // 0x28
    BYTE unkce8[0x1090 - 0xce8];
    W4_Vec3 shadowOffset;              // 0x1090
    BYTE unk109c[0x134c - 0x109c];
    float steer;                       // 0x134c
    BYTE unk1350[4];
    float steerHist[8];                // 0x1354
    int steerIndex;                    // 0x1374
    int steerCount;                    // 0x1378
    float dtSec;                       // 0x137c
    float invDt;                       // 0x1380
    W4_Vec3 accel;                     // 0x1384
    W4_Vec3 prevVel;                   // 0x1390
    W4_Vec3 vel;                       // 0x139c
    BYTE unk13a8[0x1414 - 0x13a8];
    float timer1414;                   // 0x1414
    float timer1418;                   // 0x1418
    float timer141c;                   // 0x141c
    BYTE unk1420[0x14f8 - 0x1420];
    int applied;                       // 0x14f8: contacts already applied to the body
    Stage* stage;                      // 0x14fc
    BYTE unk1500[0x1eb8 - 0x1500];
    int damaged;                       // 0x1eb8
    BYTE unk1ebc[4];
    int slot;                          // 0x1ec0
    BYTE unk1ec4[0x1f18 - 0x1ec4];
    W4_Shadow* shadow;                 // 0x1f18
    BYTE unk1f1c[0x2100 - 0x1f1c];
    WheelSpray spray;                  // 0x2100
    CarEmitterB smokeB;                // 0x222c
    CarParticles dust;                 // 0x2358
    CarEmitterC debris;                // 0x2488
    ExhaustSmoke exhaust;              // 0x25e8
    BYTE unk2714[0x1bca8 - 0x2714];
    int unk1bca8;                      // 0x1bca8
    BYTE unk1bcac[0x1becc - 0x1bcac];
    Player* player;                 // 0x1becc
    RecPool recorder;                  // 0x1bed0 (0x2c bytes)
    int replayMode;                    // 0x1befc
    BYTE unk1bf00[0x1c74c - 0x1bf00];
    float damageBody;                  // 0x1c74c
    float damageZone2;                 // 0x1c750
    float damageZone3;                 // 0x1c754
    float damageZone1;                 // 0x1c758
    BYTE unk1c75c[0x1c900 - 0x1c75c];
    BYTE latch[8];                     // 0x1c900
    int messageId;                     // 0x1c908
    int messageTime;                   // 0x1c90c
    float maxStrength;                 // 0x1c910: strongest contact of the step
    BYTE unk1c914[0x1f114 - 0x1c914];
    int contactCount;                  // 0x1f114
    BYTE unk1f118[0x1f120 - 0x1f118];
    int stageSlice;                    // 0x1f120
    int ring[4];                       // 0x1f124
    int ringIndex;                     // 0x1f134
    int ringMonotonic;                 // 0x1f138
    float maxSpeed2;                   // 0x1f13c
    float stageDistance;               // 0x1f140
    BYTE unk1f144[4];
    int clock;                         // 0x1f148
    int dtMs;                          // 0x1f14c
    float dtClock;                     // 0x1f150
    int prevClock;                     // 0x1f154
    BYTE noVisual;                     // 0x1f158
};
#endif

// Stage+0xa00 as a float (rally length used for the stage distance); include/race.h's Stage does not declare it.
// 2026-12-24 (iteration 342): it does now, as Stage::trackLength (float); the view W4_StageLength is gone (before: commit 68af928a).


// ---- W5 helpers ----
#include <stddef.h>

// The two scale factors the tyre code reads (src/wheel.cpp): PhysicsStep is their only writer.
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
// 2026-12-24 (iteration 345): defined in unk_46c2c0.cpp: they lie between the .bss of unk_465e90.cpp and unk_46e880.cpp. Previous lines: commit e4b59d99.
extern float g_physicsStep;             // 0x50941c: Car+0x137c
extern float g_physicsRate;             // 0x509418: Car+0x1380

// 2026-12-15 (iteration 205): W5_Mat is the real RawMatrix. Its old text:
// struct W5_Mat {
//     float m[16];
// };

// 2026-12-15 (iteration 228): PhysicsStep uses the real CarBody (include/unk_41b9e0.h: Integrate 0x41c010, FUN_0041c540, UpdateDerived 0x41c390,
// Damp 0x41c220, FUN_0041ca70 / FUN_0041ef60 = ColBody::Collide / RespBody::Respond; position / local / vel / force / torque / centre / src14c). The view's old text:
#if 0
// The car body (Car+0x24) as PhysicsStep sees it; the methods are the rigid body integrator.
struct W5_Body {
    BYTE unk0[0x14];
    float position[3];                 // 0x14
    float rot[16];                     // 0x20: rows 0x10 apart
    BYTE unk60[0x12c - 0x60];
    float mass;                        // 0x12c
    BYTE unk130[0x14c - 0x130];
    int in14c[4];                      // 0x14c
    BYTE unk15c[0x1cc - 0x15c];
    float velocity[3];                 // 0x1cc
    BYTE unk1d8[0x1e4 - 0x1d8];
    float force[3];                    // 0x1e4
    float torque[3];                   // 0x1f0
    BYTE unk1fc[0x214 - 0x1fc];
    float dt;                          // 0x214
    BYTE unk218[0x224 - 0x218];
    Vec3 centre;                       // 0x224: centre of mass
    void FUN_0041c010();               // 0x41c010: integrate / clear forces
    void FUN_0041c540();               // 0x41c540
    void UpdateDerived();               // 0x41c390
    void FUN_0041c220(float a, float b); // 0x41c220
    int FUN_0041ca70(void* query, int flag); // 0x41ca70: collide with the stage
    void FUN_0041ef60(void* car, void* stage, int flag); // 0x41ef60
};
#endif

// The Car as PhysicsStep sees it (view; the real class is Car in race.h).
// 2026-12-15 (iteration 205): W5_Car is the real CarObject (include/unk_45e480.h; rate = invDt, saved = blk1498.saved, savedMat =
// mat14a8, savedPos = blk14e8.savedPos, drive = drivetrain, driveType = tractionMask, query = vec1464, damage = damageBody).
// Its body stays the W5_Body view (cast at PhysicsStep's top). Its old text:
// struct W5_Car {
//     BYTE unk0[0x24];
//     W5_Body* body;                     // 0x24
//     Wheel wheel[4];                    // 0x28
//     BYTE unkce8[0xdb8 - 0xce8];
//     Drivetrain drive;                  // 0xdb8
//     BYTE unkfa0[0x1050 - 0xdb8 - 0x1e8];
//     Vec3 aero;                         // 0x1050: per body axis drag coefficients
//     Vec3 downPoint;                    // 0x105c: application point of the downforce
//     float stepA;                       // 0x1068
//     float stepB;                       // 0x106c
//     Vec3 dragPoint;                    // 0x1070: application point of the drag
//     float dragScale;                   // 0x107c
//     BYTE unk1080[0x1338 - 0x1080];
//     float throttle;                    // 0x1338
//     BYTE unk133c[0x137c - 0x133c];
//     float dt;                          // 0x137c
//     float rate;                        // 0x1380
//     BYTE unk1384[0x142c - 0x1384];
//     int airborne;                      // 0x142c: result of the last collision query
//     BYTE unk1430[0x1464 - 0x1430];
//     BYTE query[0x1498 - 0x1464];       // 0x1464: ground query object
//     int saved[4];                      // 0x1498: copy of body+0x14c
//     W5_Mat savedMat;                   // 0x14a8: copy of the body matrix
//     float savedPos[3];                 // 0x14e8: copy of the body position
//     int unk14f4;                       // 0x14f4
//     BYTE unk14f8[4];
//     void* stage;                       // 0x14fc
//     BYTE unk1500[0x1ec4 - 0x1500];
//     int driveType;                     // 0x1ec4
//     BYTE unk1ec8[0x1c74c - 0x1ec8];
//     float damage;                      // 0x1c74c: body damage (scales the drag)
// };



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
// 2026-12-15 (iteration 205): W6_Spring is the real CarSpring (k = springConst, dampBump/dampRebound = bump/rebound, minLen/rideOffset =
// suspMin/suspMax, endK = dampRate; limit is the union of CarSpring: float limit / int limitBits). Its old text:
// struct W6_Spring {
//     float anchor[3];                   // 0x00
//     float k;                           // 0x0c
//     float dampBump;                    // 0x10
//     float dampRebound;                 // 0x14
//     float rest;                        // 0x18
//     float minLen;                      // 0x1c
//     float rideOffset;                  // 0x20
//     float compress;                    // 0x24
//     float vel;                         // 0x28
//     float limit;                       // 0x2c
//     float endK;                        // 0x30
    // Spring force of the record (shared by both suspension passes).
//     float Force()
//     {
//         float f = (rest - compress) * k;
//         f += ((*(unsigned int*)&vel & 0x80000000) ? dampRebound : dampBump) * vel;
//         if (*(int*)&compress < *(int*)&limit) {
//             f += (limit - compress) * endK;
//         }
//         return f;
//     }
// };

// 2026-12-15 (iteration 215): W6_Wheel is the real Wheel (include/unk_46c2c0.h: vec124 = pos, position[1] = prevLen 0x18, active 0x298, friction 0x328).
// UpdateWheelContact still walks the wheel/spring records with float* induction variables (see the function). Its old text:
#if 0
// The wheel as the contact code sees it (Wheel is 0x330 bytes).
struct W6_Wheel {
    BYTE unk0[0x18];
    float prevLen;                     // 0x18 (previous ride length)
    BYTE unk1c[0x30 - 0x1c];
    float up[3];                       // 0x30
    BYTE unk3c[0x124 - 0x3c];
    float pos[3];                      // 0x124
    BYTE unk130[0x260 - 0x130];
    float compress;                    // 0x260
    BYTE unk264[0x280 - 0x264];
    float brakeTorque;                 // 0x280
    BYTE unk284[0x298 - 0x284];
    int contact;                       // 0x298
    BYTE unk29c[0x2a0 - 0x29c];
    float brakeDamage;                 // 0x2a0
    BYTE unk2a4[0x2ac - 0x2a4];
    float load;                        // 0x2ac
    void* surface;                     // 0x2b0
    float normal[3];                   // 0x2b4
    int params[2];                     // 0x2c0
    BYTE unk2c8[0x328 - 0x2c8];
    float grip;                        // 0x328
    BYTE unk32c[4];
};
#endif

// 2026-12-15 (iteration 216): CarBody::depth is the float contact depth at 0x230. The read goes through a free inline accessor (lever q of
// iteration 146: without it UpdateWheelContact is 1136 bytes / 684 differing); a CarBody::Depth() member moved LoadConfig / SnowFall.
// fakematch: 2026-12-25 (iteration 361, untagged until now): the accessor is ours and has one user, UpdateWheelContact; with body->depth it is 1142 bytes long and 630 differ.
static inline float W6_Depth(const CarBody* b)
{
    return b->depth;
}

// The body at Car+0x24 (the part the suspension reads; the rest is WheelBody).
// 2026-12-15 (iteration 216): gone, depth is CarBody::depth (Depth()); the ApplySuspensionForces reads stay on WheelBody.
#if 0
struct W6_Body : public WheelBody {
    float depth;                       // 0x230
    float Depth() const { return depth; }
};
#endif

// 2026-12-24 (iteration 341): W6_Stage was the Stage (scene.dynamics, forceRange, roughness). Previous lines: commit 14e29c31.

// 2026-12-15 (iteration 233): W6_Query is TriCollector (Car::vec1464; Cast 0x418b90, ContactList 0x419be0). Old text:
#if 0
// The terrain query at Car+0x1464 (object of the stage collision code; only the two entry points the wheels use).
struct W6_Query {
    float Trace(float radius, const void* origin, const void* dir, int a, int b); // 0x418b90 (thiscall)
    int Surface(float radius, const void* point, void* normal, void* depth, void* hit, int* surface); // 0x419be0
};
#endif

// 2026-12-15 (iteration 215): W6_Car is Car (tireWidth 0x10f8, tireRadius 0x10fc, tireMass 0x1100, invTireMass 0x1104, dt, invDt, vec1464 = query,
// stageRef.stage, tyreSurface, hitNormal / hitDepth / hitPoint, wheelSurface). Its old text:
#if 0
struct W6_Car {
    int setup[3];                      // 0x00 (setup[2] = 0x08)
    BYTE unkc[8];
    float brakeBalance;                // 0x14
    BYTE unk18[0x24 - 0x18];
    W6_Body* body;                     // 0x24
    W6_Wheel wheel[4];                 // 0x28 (stride 0x330)
    CarSpring spring[4];               // 0xce8
    BYTE unkdb8[0x10f8 - 0xdb8];
    float wheelRadius;                 // 0x10f8
    float rideHeight;                  // 0x10fc
    float loadScale;                   // 0x1100
    float invMass;                     // 0x1104
    BYTE unk1108[0x1114 - 0x1108];
    float brakeFront;                  // 0x1114
    float brakeRear;                   // 0x1118
    BYTE unk111c[0x119c - 0x111c];
    float rateFront[5];                // 0x119c
    BYTE unk11b0[0x1260 - 0x11b0];
    float rateRear[5];                 // 0x1260
    BYTE unk1274[0x133c - 0x1274];
    float brakeFrontIn;                // 0x133c
    float brakeRearIn;                 // 0x1340
    BYTE unk1344[0x137c - 0x1344];
    float dt;                          // 0x137c
    float invDt;                       // 0x1380
    BYTE unk1384[0x1464 - 0x1384];
    W6_Query query;                    // 0x1464 (empty class, 1 byte)
    BYTE unk1465[0x14fc - 0x1465];
    W6_Stage* stage;                   // 0x14fc
    BYTE unk1500[0x1680 - 0x1500];
    BYTE tyreMat[30][0x40];            // 0x1680
    BYTE unk1e00[4];
    ScenePoint hitNormal[4];           // 0x1e04
    float lastLoad[4];                 // 0x1e34
    int wheelSurface[4];               // 0x1e44
    float hitPoint[4][3];              // 0x1e54
    float hitDepth[4][3];              // 0x1e84
};
#ifdef RT_LAYOUT_CHECKS
typedef char W6_AssertWheel[offsetof(W6_Car, wheel) == 0x28 ? 1 : -1];
typedef char W6_AssertSpring[offsetof(W6_Car, spring) == 0xce8 ? 1 : -1];
typedef char W6_AssertStage[offsetof(W6_Car, stage) == 0x14fc ? 1 : -1];
typedef char W6_AssertQuery[offsetof(W6_Car, query) == 0x1464 ? 1 : -1];
typedef char W6_AssertHitDepth[offsetof(W6_Car, hitDepth) == 0x1e84 ? 1 : -1];
typedef char W6_AssertWheelSize[sizeof(W6_Wheel) == 0x330 ? 1 : -1];
typedef char W6_AssertSpringSize[sizeof(CarSpring) == 0x34 ? 1 : -1];
#endif
#endif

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

// 2026-12-25 (iteration 361): W6_Rd is gone, nothing called it (same bytes). Previous lines: commit a957b479.
// W6_AddTo for the torque add: fakematch (resolved 2026-12-24): x is read into a temp so VC6 loads the cross result first
// (fld [eax]; fadd torque.x) as the original does; the plain form commutes that one add.
// 2026-12-24 (iteration 337): W6_AddTorque is gone: `torque += CrossProduct(...)` with the force added the same way. Previous lines: commit f36ec135.

// 2026-12-25 (iteration 361): the anti-roll terms read the lengths through CarSpring::Length(), as CarInput::Update does (were W6_Roll, then SpringLength, both tagged;
// text in analysis/history/car_physics.md): an accessor's value is a web of its own, so both lengths are loaded before the subtraction. Previous lines: commit a957b479.


// ---- W7 helpers ----
// ---- group W7: file-local views of the Car and the objects Reset touches ----

// 2026-12-15 (iteration 204): W7_Emitter / W7_EmitterN are the real WheelSpray, CarEmitterB, CarParticles, CarEmitterC and ExhaustSmoke
// (the virtual slot 9 "Reset" is Effect::Clear); ExhaustSmoke is 0x12c in its header, the object 0x160, so the tail is
// padding in W7_Car. Their old text:
// An embedded particle emitter (WheelSpray, CarEmitterB, CarParticles, CarEmitterC, ExhaustSmoke); only its
// virtual slot 9 (Reset) is called.
// class W7_Emitter {
// public:
//     virtual void v0();
//     virtual void v1();
//     virtual void v2();
//     virtual void v3();
//     virtual void v4();
//     virtual void v5();
//     virtual void v6();
//     virtual void v7();
//     virtual void v8();
//     virtual void Reset();              // slot 9
// };
// template <int N>
// class W7_EmitterN : public W7_Emitter {
//     BYTE pad[N - 4];
// };

// 2026-12-24 (iteration 343): W7_Wheel is retired (nothing uses it; it was a partial copy of the Wheel). Previous lines: commit 8124cf5a.

// 2026-12-15 (iteration 205): W7_Spring is the real CarSpring (top = suspMin, rest = suspMax, lower = compress, lowerRate = vel). Its old text:
// struct W7_Spring {                     // 0x34 bytes at Car+0xce8
//     BYTE unk0[0x1c];
//     float top;                         // 0x1c
//     float rest;                        // 0x20
//     float lower;                       // 0x24
//     float lowerRate;                   // 0x28
//     BYTE unk2c[0x34 - 0x2c];
// };

// 2026-12-15 (iteration 203): the file-local W7_Drive, W7_Follower, W7_Skid and W7_Queue are the real Drivetrain
// (unk_46a8a0.h), SpringFollower (unk_46d720.h), SkidMarks (unk_4741a0.h) and TrailQueue (unk_40b560.h). Their old text:
// class W7_Drive {
// public:
//     void ResetState();                 // 0x46ae30
// };
// class W7_Follower {
// public:
//     void Reset();                      // 0x46d7f0
//     BYTE data[0x1c];
// };
// class W7_Skid {
// public:
//     void Expire();                     // 0x474600
//     BYTE data[0x6558];
// };
// class W7_Queue {
// public:
//     void Clear();                      // 0x40b560
//     BYTE data[0xa8];
// };

// 2026-12-24 (iteration 336): W7_Body was the CarBody (include/unk_41b9e0.h). Previous lines: commit f36ec135.
    // 2026-12-22 (iteration 309): the translation row as a Vec3, like the three rotation rows. Previous line: commit ce65cf7e.

// 2026-12-15 (iteration 203): the file-local SceneSphere (ScenePoint center; float radius) is SceneSphere (scene_object.h).

// 2026-12-15 (iteration 216): the terrain query object at Car+0x1430 is CarTrace (include/unk_45e480.h: vector, box, sphere, limit); the
// sweep calls go through W6_Query (0x418b90 / 0x419be0). Its old text:
#if 0
// The terrain query object at Car+0x1430.
class W7_Query {
public:
    void Erase(void* first, void* last);                                        // 0x484380
    float Cast(float r, Vec3* from, Vec3* dir, int a, int b);                   // 0x418b90
    int Probe(float r, Vec3* at, Vec3* normal, Vec3* p, Vec3* q, int* surface); // 0x419be0
    int unk0;
    void* first;                       // 0x04
    void* last;                        // 0x08
    BYTE unkc[0x14 - 0xc];
    float minX, minY, minZ;            // 0x14
    float maxX, maxY, maxZ;            // 0x20
    SceneSphere* sphere;                 // 0x2c
    int mode;                          // 0x30
};
#endif

// 2026-12-24 (iteration 343): W7_Pair was Vec2. Previous lines: commit 8124cf5a.

// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours; the plain copy of the roughness gives 217 differing bytes in PlaceAt.
inline float W7_PassFloat(float v)
{
    return v;
}

// 2026-12-24 (iteration 343): W7_Stage was the Stage (scene.dynamics, forceRange, roughness). Previous lines: commit 8124cf5a.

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

// 2026-12-15 (iteration 204): W7_Block is the real RawMatrix (include/unk_46c2c0.h; CarObject::tyreSurface[30]). Its old text:
// struct W7_Block {                      // 0x40 bytes: Car+0x1680 is an array of tyre matrices
//     BYTE data[0x40];
// };

// 2026-12-15 (iteration 215): PlaceAt reads Car members for everything but the members below (Wheel's pos/local/normal are Vec3 / float[3]
// where the code needs ScenePoint (the iteration-145 lever), CarBody's rotation rows / margin 0xc4 / d230 as floats, CarTrace at 0x1430 is the
// query class W7_Query, Stage has no tables at 0x24c / 0x38c / 0x47c, hitNormal is Vec3). Everything else is a Car member now: the preamble
// clears (with W7_Zero on the Vec3 members), emitters, spring, skid, follower, drivetrain, frontStatic / rearStatic, tireWidth / tireRadius,
// hitPoint / hitDepth, lastLoad, wheelSurface, dt / invDt. The full old view:
#if 0
struct W7_Car {
    BYTE unk0[8];
    int setup2;                        // 0x08
    BYTE unkc[0x24 - 0xc];
    W7_Body* body;                     // 0x24
    W7_Wheel wheel[4];                 // 0x28
    CarSpring spring[4];               // 0xce8
    Drivetrain drivetrain;               // 0xdb8
    BYTE unkdb8[0x10f8 - 0xdb8 - sizeof(Drivetrain)];
    float tyreRadius;                  // 0x10f8
    float rideHeight;                  // 0x10fc
    BYTE unk1100[0x1160 - 0x1100];
    float frontOffset[49];             // 0x1160
    float rearOffset[1];               // 0x1224
    BYTE unk1228[0x1334 - 0x1228];
    int z1334, z1338, z133c, z1340, z1344, z1348, z134c; // 0x1334
    BYTE unk1350[4];
    int z1354[8];                      // 0x1354
    int z1374, z1378;                  // 0x1374
    float step;                        // 0x137c
    float stepMax;                     // 0x1380
    float v1384[3];                    // 0x1384
    BYTE unk1390[0x13d8 - 0x1390];
    float v13d8[3], v13e4[3], v13f0[3], v13fc[3], v1408[3]; // 0x13d8
    float k1414[3];                    // 0x1414
    int z1420, z1424, z1428, z142c;    // 0x1420
    W7_Query query;                    // 0x1430
    BYTE unk1464[0x14f4 - 0x1464];
    int z14f4;                         // 0x14f4
    BYTE unk14f8[4];
    W7_Stage* stage;                   // 0x14fc
    BYTE unk1500[0x1e04 - 0x1500];
    ScenePoint hitNormal[4];           // 0x1e04
    int z1e34[4];                      // 0x1e34
    int wheelSurface[4];               // 0x1e44
    Vec3 hitA[4];                      // 0x1e54
    Vec3 hitB[4];                      // 0x1e84
    BYTE unk1eb4[0x1f30 - 0x1eb4];
    SpringFollower follower0;             // 0x1f30
    SpringFollower follower1;             // 0x1f4c
    BYTE unk1f68[0x2098 - 0x1f68];
    float steerHalf, armLevel;                  // 0x2098
    int z20a0, z20a4;                  // 0x20a0
    int z20a8;                         // 0x20a8
    float z20ac[3];                    // 0x20ac
    float z20b8[3];                    // 0x20b8
    BYTE unk20c4[0x2100 - 0x20c4];
    WheelSpray emitter0;               // 0x2100
    CarEmitterB emitter1;              // 0x222c
    CarParticles emitter2;             // 0x2358
    CarEmitterC emitter3;              // 0x2488
    ExhaustSmoke emitter4;             // 0x25e8
    BYTE emitter4Tail[0x160 - sizeof(ExhaustSmoke)];
    SkidMarks skid[4];                   // 0x2748
    BYTE unk1bca8[0x1c910 - 0x1bca8];
    int z1c910;                        // 0x1c910
    BYTE unk1c914[0x1f114 - 0x1c914];
    int z1f114, z1f118, z1f11c;        // 0x1f114
    BYTE unk1f120[4];
    int z1f124[4];                     // 0x1f124
    int z1f134, z1f138;                // 0x1f134
    BYTE unk1f13c[0x1f15c - 0x1f13c];
    int z1f15c;                        // 0x1f15c
    TrailQueue queue;                    // 0x1f160
    int ring[16];                      // 0x1f208
    int z1f248;                        // 0x1f248
};
#endif
// 2026-12-24 (iteration 343): W7_Car is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.


// ---- functions in address order ----
// FUNCTION: RALLYTROPHY 0x45ad40
// Use math.h's inline float wrappers cosf/sinf/atanf, not (float)cos(...): they delay the int copy past the fsin. The
// front wheels share ONE set of function-scope scratch floats; the rear block reuses the front sp1/tb variables.
// History: analysis/history/car_physics.md
// 2026-12-25 (iteration 361): the members through `this`, the second name for it is gone; same bytes. Previous lines: commit a957b479.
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

    // 2026-12-15 (iteration 237): local.m[0..2] / [4..6] / [8..10] are the wheel's axle / up / forward rows of SceneNode::local (were the arrays;
    // the Wheel::Axle() / Up() / Forward() accessors move stores here: 194 bytes)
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
            // 2026-12-18 (iteration 270): was camera->FUN_00456b10(dtSec) (previous text: commit d47d37b).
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
            // 2026-12-24 (iteration 341): whole-vector operations and the squared distance in a variable (was StagePointCopy, now retired, and a
            // volatile store of z). Previous lines: commit a8c87605.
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
            // 2026-12-19 (iteration 276): CarBody::bestWork (previous line `b->d268 = 0;`: commit bed2c18).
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
// fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): the (float)(double) round trip on x*x; parentheses keep x first at the speed2 site. Previous lines: commit 4b5812f9.
static inline float W5_LengthSq(const Vec3& v) { return (v.x * v.x) + v.z * v.z + v.y * v.y; }
// fakematch: one-use named squares keep the x, z, y order at the normalise site
// 2026-12-24 (iteration 340): one named square is enough. Previous lines: commit 2e8ec187.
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

// 2026-12-15 (iteration 210): PhysicsStep spelled its Car members through `#define V ((CarObject*)this)` (undefined after it); with one Car class they are `this->` members.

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
    // fakematch (resolved 2026-12-24, iteration 340): the six unused locals (pad0..pad5) are gone. The torque add loads by the count of named values: the forms below
    // (whole-vector drag, the centre by reference, i per loop, sq) give the right count together, none of them alone. Previous lines: commit 2e8ec187.
    // 2026-12-24 (iteration 348): the original reads W3_kGravity (0x4e1c24) here, not the shared literal; with the name 25 bytes differ (order of the loads).
    float weight = b->mass * 9.81f;
    Vec3 gravity(0.0f, -weight, 0.0f);
    float rate = this->invDt; // fakematch: temp copies give the fld/fstp stores
    // 2026-12-25 (iteration 358): without the copy one commuted add stays (gravity * 0.5f, 6 bytes): an inline setter with both values, `b->force += f` in W5_AddForceAt and `downForce = b->Up()`.
    // fakematch (resolved 2026-12-24, iteration 340): step, a copy of dt, is gone. Previous lines: commit 2e8ec187.
    g_physicsStep = this->dt;
    g_physicsRate = rate;
    this->savedOrientation.v[0] = b->orientation.v[0];
    this->savedOrientation.v[1] = b->orientation.v[1];
    this->savedOrientation.v[2] = b->orientation.v[2];
    this->savedOrientation.v[3] = b->orientation.v[3];
    // 2026-12-15 (iteration 232): was `this->mat14a8 = *(RawMatrix*)b->local.m;` (RawMatrix is SceneTransform now).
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
    // fakematch (resolved 2026-12-24, iteration 340): the scaling by a double k in three lines is Vec3::operator*=. Previous lines: commit 2e8ec187.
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
    // 2026-12-19 (iteration 275): CarBody::Collide (previous line `this->airborne = b->FUN_0041ca70(&this->vec1464, 0);`: commit 495f1c4).
    this->bodyContact = b->Collide(&this->nearbyQuery, 0);
    if (this->bodyContact) {
        Vec3 delta(this->savedPosition);
        delta -= b->position;
        // 2026-12-19 (iteration 275): CarBody::Respond (previous line `b->FUN_0041ef60(this, this->stageRef.stage, 1);`: commit 495f1c4).
        b->Respond(this, this->stage, 1);
        b->orientation.v[0] = this->savedOrientation.v[0];
        b->orientation.v[1] = this->savedOrientation.v[1];
        b->orientation.v[2] = this->savedOrientation.v[2];
        b->orientation.v[3] = this->savedOrientation.v[3];
        b->position = this->savedPosition;
        // 2026-12-15 (iteration 232): was `*(RawMatrix*)b->local.m = this->mat14a8;` (RawMatrix is SceneTransform now).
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
    // 2026-12-19 (iteration 274): stageRef.hits (previous line `this->stageRef.unk14f4 = 0;`: commit 893319e).
    this->bodyHits = 0;
}


// FUNCTION: RALLYTROPHY 0x45c400
// 2026-12-24 (iteration 341): the anti-roll forces are plain floats, stored front pair first. Previous lines: commit a8c87605.
// Per wheel: spring force + anti-roll term, applied to the body force and (arm x force) torque.
// Exact. The spring record is a compiler IV through W6_Spring* (the if/else damping products base it at vel), a
// per-wheel `last` output pointer sits at the loop top (latch order), each asm transform has its own operand block,
// and the anti-roll lengths come through an accessor. The W6_XFORM macros are inline assembly (to convert).
// History: analysis/history/car_physics.md
// 2026-12-25 (iteration 361): the members through `this`, the second name for it is gone; same bytes. Previous lines: commit a957b479.
void Car::ApplySuspensionForces()
{
    // 2026-12-24 (iteration 337): on the real CarBody (was a WheelBody view), force and torque through Vec3's operators. Previous lines: commit f36ec135.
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
            const float* point = &w->local.Row(1).x; // stored before dead's EH state (2026-12-15, iteration 237: row 1 of SceneNode::local, was w->up)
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
// 2026-12-22 (iteration 309): one helper for the three casts; PlaceAt's comment has the trace. Previous lines: commit ce65cf7e.
// 2026-12-23 (iteration 315): moved here from above PlaceAt; UpdateWheelContact's probe ray uses it too.
static inline void W7_ScaleNegated(Vec3& d, const float& length)
{
    float k = -length;
    d *= k;
}

// original: FUN_0045c700. Current candidate: 1128/1144 bytes, 868 differing bytes outside relocations. Loading the
// target's 1.0f at 0x4e1c1c through a volatile read reproduces its `fld [constant]; fadd rideTop` order; reading
// rideHeight directly instead of caching rideBase reduces the frame and mismatch count. Constructor initialization
// for local and caching ly-r[-3] as a spring-minimum local were worse. Other open differences: local-y x87 stack use
// and hoisting zero in ECX for the contact flag. Evidence: ev_af5f5586f35ae18eb2ec962f2895369e53df17277d2c787e5bd8b75f92d812f0.
// Tried 2026-10-30 night: Surface() args fixed to nz-2/nz+0x78/4/nz+0x48/4 (original disasm: base-8,+0x48,+0x78; was off by 8 bytes); rideHeight int-copy, lx/lz int-copy loads, local/world hoisted, dir default-ctor, swapped surfP/nz decls, nz-2 cast forms: no gain (176 insns); still differs: orig keeps only nz (not nz-2) as loop pointer, EH state 3 at Trace (ours 2), dist<rideTop branch layout without hoisted xor ecx.
// Tried 2026-11-01 re-pass: W6_Body::depth was at 0x234 (bogus pad), fixed to 0x230; volatile loop pointers surfP/nz (original reloads both from slots, no hoisted nz-2) and a volatile int copy of rideHeight after rideTop took 176->136 insns; ~35 variants of body->depth/comp order, empty-dtor locals, dist flag layout, rideHeight/radius slot forms gave no more; still differs: radius/loadForce slot numbers, EH state 3 at Trace (ours 2), original loads depth first in comp (fld depth; fld st(1)), dist<rideTop branch without hoisted xor ecx.
// Pass 2026-11-13: 114 -> 103 insns differ (1134 -> 1152 bytes, orig 1144): W6_Rd() inline read of r[-3] reproduces the original's `fld min; fld ly; fsub st,st(1)`, local.y set after the t compute (local.x/z first), `dir.x *= (k = -t)`, vNew = V - (s*dt)*invMass. Open: a variant dropping the `ly` local (use wp[-1]) and caching Surface's nz in a local is structurally closer (582 vs 670 differing bytes, 1140 bytes) but shifts one frame slot (127 raw insns); original keeps vNew and t in separate slots.
// Pass 2026-11-16: 103 -> 95 insns differ (1152 -> 1132 bytes): surfP no longer volatile (declared after nz), ly re-read as wp[-1] in the two comparisons. Open: one frame slot short (dropping `ly` entirely gives 586 bytes but 126 insns; a live t across vNew would fix it but needs a behaviour-changing use).
// Per wheel: ground ray cast, suspension integration step (explicit spring/damper/bump stop), surface lookup.
// 2026-12-05 (rung 10, dead-log pass): DEBUG_LOG("false contact") after the failed Surface() contact clear (1.00 position): no byte changes (1132/669), not kept.
// 2026-12-05 (asm->inline-helper sweep): W6_XFORM_ROW as X87Xform with direct arguments: 669 -> 668 bytes, insdiff 230 -> 232; not kept.
// 2026-12-08 (steering cleanup): removed the volatile nz walking pointer, the volatile int copy of rideHeight and the volatile raw read of 0x4e1c1c (now W7_kOne + rideTop: same fld [const]; fadd order). Clean form: 1132/669 -> 1125/565 (insdiff 228 -> 149 lines): Surface() takes c->hitNormal[i]/hitDepth[i]/hitPoint[i] and the normal copies index hitNormal[i] (one IV, nz/nz-2 pair gone), no `ly` local (wp[-1] re-read as the original), `float rideHeight` local right after rideTop (the original's int copy to a slot), loadForce written rotation[5] * loadScale (orig fld loadScale first). Left: 19 bytes short, mostly VC6's hoisted `xor ecx,ecx` zero register for the contact stores (orig immediates; a W6_SetContact helper changed nothing); the original bases the normal IV at .z (`add edx,-8; mov edx,[edx]`); prologue slot stores; pNew branch order.
// 2026-12-08 (rung 2, Sonnet): ScenePoint operator* now used for the `world -= up * dist` step (calls.py: 0x368 operator* matches; Cast/ContactList are naming-only for Trace/Surface). Body->depth read through W6_Rd (orig `fld depth; fld st(1)` comp order now matches) and the pNew bounce branch written first: insdiff 236 -> 226 lines, 1125 -> 1124 bytes (differing bytes 565 -> 726). Tried, no gain: ScenePoint dir/world locals, contact flag ternary/int-flag/if-else orders, `touching` local, comp expression orders (5), volatile flag read. Left: VC6 hoists `xor ecx,ecx` for the 3 contact=0 stores + test (orig uses immediates), normal IV base.
// Merge review 2026-12-08: the extra W6_Rd(&c->body->depth) read was dropped (a steering accessor, not allowed for a partial gain); without it 1122 bytes, insdiff --norm 151 -> 147 (base 1125/565 differing).
// 2026-12-09 (iteration 121, rung 3b, ~150 compiles): no gain kept (1122/572, insdiff 103). Tried: `contact` int* local for the flag stores (CSE folds it, same xor ecx), `local.y = radius + wp[-1]` and accumulated `y = wp[-1]; y += radius` (fixes the fld [esi-4]; fadd radius order, insdiff unchanged), non-volatile walking `nz = &hitNormal[0][2]` with nz-2/nz+0x12/nz+0x1e (size 1139, insdiff 125, nz becomes a separate slot IV: worse), all 24 orders of the four normal-copy stores (best 94 with z-first, size unchanged; not the original order, not kept), all 120 declaration orders of radius/loadForce/r/wp/surfP (best 101). Left: IV base at hitNormal.x instead of .z, hoisted xor ecx, frame slots radius/surfP swapped (orig radius -0x1c, surfP -0x18), 22 bytes short.
// 2026-12-13 (iteration 136, rung 3b, ~14 compiles): no kept change (1122/572, insdiff 103). Tried, no gain: `int touching = flag; if (touching != 0)` (105), the bounce flag clear hoisted before the inner if so only two zero stores remain (size unchanged at 1122, 594 bytes, insdiff 109: VC6 still keeps the zero in ecx; the hoist is not driven by the store count), lever (q) as a W6_Body::Depth() member accessor for the comp read (insdiff 103 -> 100 but 1124 bytes / 726 differing: partial, not kept; header change would be `float Depth() const`). Left: the -22 byte gap is the hoisted `xor ecx,ecx` (3 zero stores + the flag test as `cmp [flag],ecx` vs the original's immediates and `mov eax,[flag]; test eax,eax`) plus the prologue int-copy schedule.
// 2026-12-14 (iteration 144, rung 3b, ~42 compiles): kept natural gains 103 -> 96 insdiff --norm lines, 1122 -> 1119 bytes, 572 -> 566 differing: no `type` local (surfaceType[*surfP] inline), comp as an accumulated sum (`comp = depth; comp += dist + radius; comp -= local.y`, lever c: depth loaded first), local.y accumulated. Tried, no gain: Surface stores as int copies, pair row pointer, body local (139), volatile surfP (fails to compile), loadScale/rotation[5] source order and accumulated forms (VC6 ranks rotation[5] first regardless), inverted/flag-local dist branch (102/110), double dist (113), d = dist (104), rideHeight declared at use (136), flag test forms >0/==1/unsigned/&1/local (xor ecx stays: it comes from the zero stores, not the test), const surfP, 1-3 dummy initialised locals (lever s: no effect). Left: xor ecx hoist (shifts eax/ecx/edx rotation), *surfP reload after the flag/normal stores (orig reloads, ours CSEs: ~8 bytes of the gap), IV base at .z, rideHeight slot rank (orig 0x28 below prev, ours topmost).
// Merge review 2026-12-14 (iteration 144): only the inlined surfaceType read was kept. The accumulated `comp = depth; comp += dist + radius; comp -= local.y` changes the float association: the original computes depth + ((dist + radius) - local.y) (fld st(1); fadd radius; fsub local.y; faddp), the form already here. The split `local.y +=` (one byte) was dropped too.
// 2026-12-14 (iteration 146, rung 3b, ~75 compiles): kept natural gains 100 -> 64 insdiff --norm lines, 1119 -> 1138 bytes, 569 -> 239 differing. The hoisted `xor ecx,ecx` is gone: VC6 keeps 0 in a register once there are 3 zero stores to the flag (any 2 give immediates), so the bounce clear is one `contact = 0` after the inner if/else (VC6 copies it back into both arms as the original). hitNormal is ScenePoint[4] with a struct copy into the wheel normal (IV now based at .z, `add edx,-8` x read), the surface id is read as c->wheelSurface[i] (VC6 reloads it after each store like the original), stage pair as W6_Pair struct copy, tyre pointer as &tyreMat[type], comp/compare/arm-B use the x87 product hFrac * t (one register copy as the original; dist only for the later Surface step), x = rideTop/product - rideHeight in both arms (rideHeight slot rank 0x28 as the original), world/unused/local declared at the loop top (EH state 0 = world as the original), local.y accumulated (fld [esi-4]; fadd radius), W6_Body::Depth() accessor (lever q: fld depth; fld st(1)). Steered best (scratch/v30 in the iteration workspace): 30 lines, 1144/1144 bytes, 115 differing, adding `int type = surfaceType[...]` before the normal copy (type load first, tyre store after the y copy), `int comp2/limit` locals for the bump-stop compare (eax rotation, as ApplySuspensionForces) and an explicit W6_Pair::operator= (orig `lea eax,[pair]; mov eax,[eax+4]`). Left in that variant: loadForce fld loadScale/fmul rot[5] order (flips with local-count changes: lever s), matrix load schedule, dir.x fstp before the EH state 3 store, vNew/pNew slots swapped (0x20/0x24), latch order of the surface IV.
// Merge review 2026-12-14 (iteration 146): the split `local.y = wp[-1]; local.y += radius;` was dropped (plain sum: 1138 bytes, 235 differing, 62 lines, better than the agent's 239/64); W6_Body::Depth() kept as lever (q): it is the only depth read in the file (without it 1136 / 688 / 71). The agent's edit of the iteration-144 history line (*surfP -> c->wheelSurface[i]) was reverted to the original text. Steered 1144/115 variant saved as scratchpad leads/steered_best_UpdateWheelContact.cpp.
// 2026-12-14 (iteration 149, rung 3b, ~50 compiles): no kept change (1138/235, insdiff 62). Re-applied the iteration-146 steered set (type local before the normal copy, comp2/limit locals, W6_Pair::operator=) on top of the split `local.y += radius`: 1144/115, insdiff 34 -> 28. Further steers found: `float ls = c->loadScale; loadForce = ls * rot[5] * 9.81f` fixes the loadScale-first fld (115 -> 111; a `double lf` accumulator does the same but multiplies by a QWORD 9.81), and `r += 0x34/4` before `wp += 0x330/4` at the loop end gives 1144/104 (insdiff 30; alone on the natural file it is 66 lines, worse). Best steered file: scratchpad ws/w2/scratch/steered_best_104.cpp. Not fixed: matrix pointer (`mov edx,[body]; add edx,0x10`) is scheduled before the t fadd, orig after it (matrix decl before/after t/local.y, same bytes); prologue lea ebx/esi vs the fmul K order (wp/r decl order no change); dir.x fstp before the EH state 3 store (`float k = -t` 110/30, ScenePoint dir ctor and dir via matrix[4] much worse); the loop-end slot reload `add ecx; mov [slot],ecx; mov ecx,[slot]` (orig) vs ours; lever s (1-8 initialised dummy locals: no effect, they are eliminated). Not exact, so none of the steering is kept.
// 2026-12-23 (iteration 321, ~30 compiles, nothing kept: 77): accessors for body, stageRef.stage, tireRadius, tireWidth, tireMass, dt, invDt,
// invTireMass, the surface id and body->position change none of the hunks for the better. LEAD (not kept, bases wrong): the typed loop
// (`Wheel* w = &wheel[i]; CarSpring* sp = &spring[i];` in the body, real members, every suspMin read as sp->MinLength()) gives the
// original's latch; with the bases' displacements and jump targets masked 18 diff lines are left (lea esi, matrix load, one zero store, one fstp,
// add ecx). VC6 then bases
// the IVs at spring rest 0x18 and wheel vec124.y 0x128; the original's are vel 0x28 and vec124.z 0x12c (not moved by the damping
// as if / else or with vel first, V < 0.0f, operand order of the spring term, `local` built or copied as a whole).
// 2026-12-23 (iteration 315, ~40 compiles; placed above the iteration-215 lines so the marker still finds the definition): 84 -> 77 differing (1144), raw insdiff 30 -> 28: the probe ray through W7_ScaleNegated, the
// exact Car::PlaceAt's helper; the dir.x fstp now stands after the EH state-3 store as in the original. 1-16 assigned dummy floats change
// nothing (not a symbol-number tie). No gain: `int& surface` (73 diff lines against 26) / `ScenePoint& normal` for the hit arrays (54),
// `float radius = tireWidth; radius *= 0.45f` (36), local as a whole Vec3 copy (110), the asm operand homes in any order or in a block,
// `Vec3 dir(..)` / `dir = ..`, `world +=`, t declared later. Left: prologue leas, matrix pointer load, `add ecx,0x5a`, latch.
// 2026-12-23 (iteration 316, traced, no change: 77): the latch registers follow from the scheduler's anti-dependence. In ours the normal
// pointer's latch value is in eax, the counter's register, so its chain gets height 11 (surface 7) and goes first; with ecx (the surface's
// register) the order would be the original's. The latch pieces of both pointers (priority 20) do not appear in the colouring hook
// 107330fd nor in the scratch-pick hook 1073c97c, so which pass chooses eax is still not known.
// 2026-12-15 (iteration 215): Car members instead of the W6_Car view (tireWidth, tireMass, invTireMass, dt, invDt, body->rot / pos, vec1464, stageRef.stage, tyreSurface, hitNormal / hitDepth / hitPoint, wheelSurface), 1138 bytes / 235 differing as before. The r / wp float* walk over spring[0].vel / wheel[0].vec124.z stays: the typed `Wheel* w` / `CarSpring* sp` loops build 1132-1135 bytes / 561-571 differing (the base registers move). The hitNormal copy stays a ScenePoint copy (the Vec3 assignment: 1135 / 277); query, stage tables, CarBody::d230 (float depth) and the W6_Pair copy into Wheel::params (Vec3) keep their file-local views.
// 2026-12-18 (iteration 265, ~45 compiles; placed above the iteration-260/261 lines so the marker still finds the definition): kept 1138 / 235 -> 1144 / 182 (the original's size), raw insdiff -/+ lines 96 -> 45. Three natural
// changes, same values: (1) the bump-stop test through int locals as ApplySuspensionForces writes it (235 -> 220: the original's eax compare
// and the operator* argument order after it); (2) arm B `vel = vNew; t2 = pNew;` (was t2 first): the vNew/pNew slot tie follows the order of
// the last references - pNew used last takes t's slot (-0x24) as in the original (220 -> 212; also by clamping pNew in place and `t2 = pNew`
// after the inner if, 434 at 1134 B: the arm-A reload form changes); (3) W6_Stage's 0x38c table as `float range[30][2]` (the settings'
// forceRange) copied element by element, with the hit branch first: the separate id reads give the wheelSurface IV the count that puts it
// above radius (radius -0x1c, IV -0x18 as the original; 1144 B / 182). Fail-first with the element copies puts the hit block after the
// `ret` (1139 B / 323). No gain: `float pNew = prev; pNew += vNew * dt` (identical), names of vNew/pNew (5 pairs) and radius (3: not
// name-keyed), statement order normal before tyre (1136 / 259), `r +=` before `wp +=` (221), a file-local W6_SetSurface(wp, tyre, n, grip,
// range) helper (1143 / 919: one id read, frame grows), typed `spring[i]` / `wheel[i]` indexing for the r / wp walks (1135 / 587-596: VC6
// bases the IVs at spring+0x18 / wheel+0x128, the original's are +0x28 / +0x12c; `Vec3 local(wheel[i].vec124)` and if/else damping do
// not move them), W6_PassFloat dropped (212, raw 64), a `const W6_Pair&` / `const float* range` reference for the pair (1141 / 216-224),
// W6_Pair::operator= (216 on 212; 246 with the hit branch first), the row pointer with either arm order (216 / 246). Probes (steering, not
// kept): `int type` before the normal copy (191 on 220; 246 on 182: type spilled to [ebp-0x44] instead of ecx). The split `local.y =
// wp[-1]; local.y += radius;` gives the original's `fld [esi-4]; fadd radius` at the same 182 bytes (raw 43): not taken (merge reviews of
// 2026-12-14 kept the plain sum). Left (182): prologue lea ebx/esi and the matrix pointer load scheduled early, dir.x fstp after the EH
// state-3 store, and the hit block: the original tests the failure first (`mov [contact],eax` from the call result), loads the tyre type
// into ecx before the normal copy and reloads the IV after the tyre store, and copies the range with one id read (lea + [eax+4]).
// 2026-12-18 (iteration 266, ~35 compiles): kept 1144 / 182 -> 1144 / 84 differing, raw insdiff -/+ lines 45 -> 30. Two natural changes, same
// values: (1) the hit block in the shape of the exact sibling Car::SetState 0x4658a0 (src/unk_4654f0.cpp: `int tyre = ...surface type...;`
// before the normal copy, the tyre pointer stored after it, the range through a two-use pointer like its `int* np`; PlaceAt has the same
// shape with `int s` / `pr`) with the failure branch first: the original's `mov [contact],eax` test layout, the type held in ecx across
// the normal copy, the IV reload after the tyre store and the one-id-read range copy (lea + [eax+4]) all appear (182 -> 103; the
// element copies with fail-first put the hit block after `ret`, the range pointer alone gives 1141 / 216); (2) the walk increments in
// the for statement (`i++, wp += ..., r += ...`; was two statements at the loop end): the latch reloads the surface IV into ecx as the
// original (103 -> 84; the other five clause orders 81-103 bytes / 30-36 lines). Previous text at commit 0c1e0ff. No gain: `radius +
// wp[-1]` (identical), the split local.y (103 / 28 lines on the hit-block change: not taken, as in 2026-12-14), the asm operand homes
// in a block or any of the 6 declaration orders (103-106), `r +=` before `wp +=` at the loop end (96 / 32), r / wp declared before
// radius (107) or between radius and loadForce (107), r / wp initialised in the for-init (identical), `dir.x *= -t` per component (142),
// `float k = -t` before the dir copy (1142 / 789), `Vec3 dir; dir = ...` (EH store moves before the dir.x fstp as the original but the
// pushes shift: 110 / 91), the grip without W6_PassFloat (107). Probe: per-iteration `float* r = &spring[i].vel; float* wp =
// &wheel[i].vec124.z;` makes the two leas compiler IVs scheduled after the slot IVs as the original (the prologue hunk's cause), but VC6
// rebases them at spring+0x18 / wheel+0x128 (1141 / 561). Left (84): prologue lea ebx/esi and matrix pointer load scheduled early, the
// local.y operand order, the dir.x fstp before the EH state-3 store, `add ecx,0x5a` of the tyre pointer one slot early, latch (the
// original stores the surface IV before loading the normal IV, both in ecx).
// 2026-12-19 (iteration 277, ~12 compiles; placed above the iteration-215 / 260 / 261 lines so the marker still finds the definition): no kept change (1144 / 84, raw 30). Frame / EH: ehcheck --nonmatching gives the same structure;
// its [frame] hint is the unreferenced `unused` Vec3 (state 1): the original's cleanup addresses [ebp-0x58] (inside dir, -0x5c), ours
// [ebp-0x4c] (inside world) - a zero-reference object VC6 overlaps with a live one in both builds; no byte effect. The ScanObstacles
// finding of this iteration (a shared address expression forms a CSE web that rotates registers) has no candidate here (the call
// arguments are frame addresses and the hit-array IVs). Tried, identical (84 / 30): the normal copy through W5_Copy(&wp[0x188 / 4], hitNormal[i]) and
// through a CopyVector(float*, const float*) helper as in the exact sibling Car::SetState 0x4658a0 (same `add ecx,0x5a` placement);
// `matrix = &body->local.m[0]`. Worse: `Vec3 local(*(Vec3*)&wp[-2]); local.y += radius;` (SetState's `Vec3 local(..); local.y -=`
// shape: 1138 / 520), `local = *(Vec3*)&wp[-2]; local.y += radius;` (507-510). The split `local.y = wp[-1]; local.y += radius;` is
// still 84 / 28 lines (not taken, as before).
// 2026-12-22 (iteration 299, ~75 compiles; operand-order rule of NOTES iterations 293-298): kept the split `local.y = wp[-1]; local.y +=
// radius;` (84 differing unchanged, raw insdiff 30 -> 28; x87check --sym --resolve --locals 0 differing, --resolve --hidden empty). It is
// the only x87 operand-order hunk: the rule ranks the frame leaf radius above the pointer leaf wp[-1], so the one-expression sum loads radius
// first in every spelling (`radius + wp[-1]` identical); a statement chain keeps its own order (rule 6) and gives the original's `fld
// [esi-4]; fadd radius`; `W6_Rd(&wp[-1]) + radius` (inline-only read outranks the frame leaf) gives the same bytes but is a one-site
// steering read. The other four hunks are schedules (prologue leas, matrix pointer load, dir.x fstp vs EH state 3, `add ecx,0x5a`, latch).
// IV-base finding (per-iteration `float* r = &spring[i].vel; float* wp = &wheel[i].vec124.z;` probe, 1141 / 561, leas after the slot IVs
// as the original): VC6 bases the spring IV at the SECOND spring field read as float in source order (r[-2] rideTop, r[-4] rest -> 0x18;
// without the r[-2] read or without the r[-4] read the base moves to r[-7] springConst 0xc; without r[-7] it stays at 0x18; int-read
// fields r[-1] / r[0] / r[1] are skipped), the wheel IV at wp[-1] (0x128, the only one); the original's vel / vec124.z bases need another
// read set. Not moved by: the damping as if/else or `r[0] * (?:)`, sign test on V or as `r[0] < 0.0f`, no V local, V after s, split
// local.y. No gain (84 unless noted): split + matrix at the loop top (103), split + local.y before t (81 but raw 36), redundant parentheses
// (1-4) on local.y / t / rideTop (84 / 87), on radius (103-105: the loadForce operands flip), radius through W7_kTyreScale (121), `(float)`
// casts, loadForce through body->Up().y, as a `*= 9.81f` chain or with inner parentheses (84-94).
// 2026-12-15 (iteration 215): the world -= up * dist line below was spelled over the W6_Car view; its old text:
// 2026-12-17 (iteration 256, math-level sweep): fabsf: no change.
#if 0
            world -= c->body->rotation[4] * dist; // original's vector class is ScenePoint (0x40b0c0)
#endif
// FUNCTION: RALLYTROPHY 0x45c700
// Wheel contact of the four wheels: spring travel and force, the surface under each wheel, its friction and tyre parameters.
// 2026-12-23 (iteration 328): EXACT (77 -> 0), traced. (1) Base registers: the loop pass merges the field addresses of one object into the one with the
// most uses; an address reached through a reference or a sub-object is made one round later and visited first. `rate` as a reference makes spring.vel the
// base (+0x28), the copy constructor of `local` makes wheel.vec124.z the base (+0x12c); vec124.y must keep fewer uses than z collects, so t2 and
// compress read it directly. (2) Scheduler: accesses through references with equal offsets inside their object get alias edges. top / active hold the store
// of active below the load of vec124.y; rate / height / active hold the stores of compress and vel above position.y and the load of active. (3) `add ecx,0x5a`
// has priority 27; the store of normal.y had 25 and needs two more edges: the 8-byte copy into `params` through a reference overlaps it twice.
// Open: unwind data only. The cleanup of the unreferenced `unused` addresses [ebp-0x58] in the original, [ebp-0x48] here (ehcheck; ~Vec3 is empty, no effect at run time).
// 2026-12-23 (iteration 328): closed: named `v`, as in Collide / CollideWith, it gets the original's slot (tools/localslots.py: bucket 6, computed before compiling).
// History: analysis/history/car_physics.md
void Car::UpdateWheelContact()
{
    float radius = tireWidth * 0.45f;
    float loadForce = body->local.m[5] * tireMass * 9.81f;
    // 2026-12-18 (iteration 266): the walk increments in the for statement (were `wp += ...; r += ...;` at the loop end): 103 -> 84
    // 2026-12-23 (iteration 328): typed: Wheel / CarSpring members for the walking pointers r and wp. Previous lines: commit 3c7de961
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
        // 2026-12-22 (iteration 299): a statement chain (was `local.y = wp[-1] + radius;`, commit cfdcb39): the original's fld wp[-1]; fadd radius
        local.y += radius;
        const float* matrix = body->local.m;
        const float* point = (const float*)&local;
        float* result = (float*)&world;
        W6_XFORM_ROW();
        // 2026-12-20 (iteration 281): the up row through CarBody::Up() (was `*(Vec3*)&body->local.m[4]`, commit 6c4453f).
        Vec3 dir = body->Up();
        // 2026-12-23 (iteration 315): PlaceAt's helper (was k written out; previous lines: commit c9eaac7c)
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
        // (2026-12-18, iteration 265; was `if (*(int*)&r[-1] < *(int*)&r[1])`): the original's eax compare, 235 -> 220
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
                vel = vNew; // before `t2 = pNew` (2026-12-18, iteration 265; was after it): pNew then takes t's slot as in the original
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
#if 0 // 2026-12-15 (iteration 217): SceneNode::local (was CarBody::rot); the old line:
            world -= body->rot.m[4] * dist; // original's vector class is ScenePoint (0x40b0c0)
#endif
            world -= body->local.Row(1) * dist; // original's vector class is ScenePoint (0x40b0c0)
            // 2026-12-18 (iteration 265): the hit branch first and the range copied element by element (previous text at commit 2bc50c0:
            // `if (!ContactList(...)) contact = 0; else { ...; *(W6_Pair*)&wp[0x194 / 4] = st->pair[...]; }`): 1144 bytes (the original's size)
            // 2026-12-18 (iteration 266): failure first, `int tyre` before the normal copy and the range through a pointer, the shape of the
            // exact sibling Car::SetState 0x4658a0 (one-use `tyre` as spelled there); previous text at commit 0c1e0ff: 182 -> 103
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
// 2026-12-25 (iteration 361): the members through `this`, the second name for it is gone; same bytes. Previous lines: commit a957b479.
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
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// 2026-12-22 (iteration 309): 124 -> 23 differing (3623). Every scheduling hunk traced; they had separate causes, not one shifted window:
// (1) `dir.x *= (k = -W7_kRay)` left an x87 copy entry (op 162) that took an integer slot in all three casts: one helper, W7_ScaleNegated.
// (2) the right / fwd axes are stored through the body, the operand pointers a and b of the cross product come after (b's home store, no alias
// edge from *b to the reads through a). (3) wp is declared first in the settle loop, as in the two casts above: its EH marker was a barrier between
// suspMax and qp's loads. (4) the translation row is cleared as a Vec3 before pos is assigned as a Vec3.
// (5) the query's box corners are Vec3 members (include/tri_collector.h), copied whole by SetBox: `push ecx; mov ecx,[stage]` before Collect needed one more
// successor on mn.y's and mn.z's stores. Exact (23 -> 0). Previous lines: commit ce65cf7e.
// History: analysis/history/car_physics.md
void Car::PlaceAt(const Vec3& start, const SceneTransform& world)
{
    // 2026-12-24 (iteration 336): the CarBody (was the W7_Body view). Previous lines: commit f36ec135.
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
    // 2026-12-19 (iteration 274): stageRef.hits (previous line `stageRef.unk14f4 = 0;`: commit 893319e).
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
    // 2026-12-23 (iteration 324): TriCollector::Reset (was hits.Erase(begin, end) and the limit store). Previous lines: commit 56a4a7e1.
    q->Reset();
    placementQuery.SetSphere(&sphere);
    q->mn = mn;   // 2026-12-25 (iteration 355): whole vectors here (SetBox stores the numbers: 23 bytes off).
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
#if 0 // 2026-12-17 (iteration 260): the clamp reads the minimum length through CarSpring::MinLength() (include/unk_45e480.h). Old lines:
        float top = spring[i].suspMin;
        float g = w->vec124.y - top;
        if (f > g)
            f = g;
#endif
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
// 2026-12-25 (iteration 361): the members through `this`, the second name for it is gone; same bytes. Previous lines: commit a957b479.
void Car::SetBrake(float a)
{
    this->brake = this->skipInput ? 1.0f : a;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration. The pair is only emitted
// when the translation unit instantiates the STL statics (the other functions of this file do); with the static
// initialiser above the compiler numbers them _$E26 / _$E25 in this merged file (the numbers move with the reference-bound
// temporaries of the whole file: PhysicsStep binding none since 2026-12-08 took them from 27/26 to 26/25).

// FUNCTION: RALLYTROPHY 0x45da90
// SYMBOL: _$E26

// FUNCTION: RALLYTROPHY 0x45dab0
// SYMBOL: _$E25

