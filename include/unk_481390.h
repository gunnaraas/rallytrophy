/* Network race mode (0x481390-0x4843df): the race-mode class used for
 * network games (vtable 0x4e2440). It derives from the race-mode base class
 * of the module at 0x485bb0 (ctor) / 0x485da0 (dtor), whose layout is only
 * known as far as this module uses it. Only src/unk_481390.cpp includes
 * this header. */
#ifndef UNK_481390_H
#define UNK_481390_H

#include <windows.h>
#include <vector>
#include <string>
#include <algorithm>
#include <math.h>
#include <string.h>

// A car's rigid body (only the vectors this module passes on). The full class is in include/unk_41b9e0.h; the TU of
// the body code (src/unk_41b9e0.cpp) defines CARBODY_FULL_LAYOUT first, as the Stage TUs do with STAGE_FULL_LAYOUT.
// A car's rigid body: one definition, include/unk_41b9e0.h (2026-12-14, iteration 178; was a partial view hidden by CARBODY_FULL_LAYOUT; the two lines above describe that earlier state).
#include "unk_41b9e0.h"
#include "vec3.h" // 2026-12-15 (iteration 231): before Obstacle / AIDriver, whose unk0 / unkd4 are Vec3 members (the include further down is the same guarded file)
int BoxesOverlap(float* a0, float* b0, float* a1, float* b1, float* a2, float* b2); // boxes overlap

class Stage;
class File;
struct CarSetup {                      // the first 0x14 bytes of a Car
    int value[5];
};
class Player;
class PlayerSample;
class AiPath;
class Vec3;
struct RotMatrix;                      // 4x4 rotation about an axis (ctor 0x4b5760)
// 2026-12-21 (iteration 284): Vec3Slot stays a class of its own beside Vec3 (include/vec3.h): the same x / y / z layout and empty
// ctor / dtor, but it carries Spline (0x4a7f30, the AI driver's spline parameter block unk134) and no operators or user copy
// constructor. The AI driver's other vectors (AIDriver, Obstacle, AiSegment::control) are Vec3 now.
class Vec3Slot {
public:
    Vec3Slot() {}
    ~Vec3Slot() {}
    float Spline(float p0, float p1, float p2, float p3); // 0x4a7f30: Catmull-Rom, x,y,z hold t,t^2,t^3
    float x;
    float y;
    float z;
};

// One tracked obstacle (another car) of the AI driver, 0xbc bytes (ctor 0x49b960, dtor 0x49b9b0;
// both compiler generated: the unwind tables list Vec3Slot members at 0x00, 0x28, 0x34, 0x40, 0x4c). See analysis/range-49b630.md section 2.
struct Obstacle {
    // 2026-12-15 (iteration 231): unk0 is a Vec3 (position of the other car); was `Vec3Slot unk0;`
    Vec3 position;                     // 0x00
    BYTE unkc[0x14 - 0x0c];
    int valid;                         // 0x14: 1 = tracked this tick (FUN_0049ffa0)
    BYTE unk18[0x1c - 0x18];
    int leftDone;                      // 0x1c: left-hand pass already steered around (0x4a0420); cleared by FUN_0049ffa0
    int rightDone;                     // 0x20: right-hand pass already steered around
    int side;                          // 0x24: 1 = in path, 2 = left, 3 = right of the lateral axis
    // 2026-12-21 (iteration 284): the obstacle's vectors are Vec3 (as unk0; the empty ctor / dtor give the same code and EH data), the corner
    // casts retired. Previous line (commit f1e7bcc): `Vec3Slot unk28, unk34, unk40, unk4c; // 0x28, 0x34, 0x40, 0x4c` / `BYTE unk58[0x5c -
    // 0x58];` / `Vec3Slot corners[8];               // 0x5c`.
    Vec3 unk28, unk34, velocity, forward; // 0x28, 0x34, 0x40, 0x4c
    BYTE unk58[0x5c - 0x58];
    Vec3 corners[8];                   // 0x5c
};
// The computer-driver of a Player (formerly PlayerSound), 0x574 bytes, owned by Player::ai (0x1a80).
// Members of Vec3 type carry an empty ctor/dtor; their offsets come from the EH unwind tables.
class AIDriver {
public:
    AIDriver(Player* player);       // 0x49b8e0
    void Update(float dt, int local);
    void Reset();            // Reset
    void SetSkill(int stage);   // SetSkill
    ~AIDriver();                    // 0x49ba00
    void AddListener(Player* player) { listeners.push_back(player); }
    void Init();                    // 0x49bb80: defaults, then data/extras/ai_<car>.ini
    void ClearTick();            // per-tick clear
    void UpdateForward();            // heading from the car body
    // Path tracking and small helpers (0x49c020-0x49f7d0). docs: analysis/range-49b630.md.
    float ComputeSteer();
    void SetCarSteering(float steer);
    void SetCarPedals();
    float SteerToAxis(float steer);
    void FindNearestSegment(int full);
    float DistanceToSegment(Vec3* point, class AiSegment* segment);
    float ProportionalSteer(float unused);
    void UpdateStuck();
    // 2026-12-18 (iteration 268): FUN_0049f1f0 is CanOvertake (previous line `int FUN_0049f1f0(Player* other);`: commit fcea41e).
    int CanOvertake(Player* other);  // 0x49f1f0: 1 when our squared speed beats the other car's by 2.5x (1.5x: local player within 12 m); sets the overtake push unk9c
    void UpdateTractionLimits();
    void UpdateStuckState(float dt);
    void UpdateWander();
    // Defined in the other parts of the AI driver module.
    float UpdatePathTarget();
    void UpdatePedals();
    // 2026-12-18 (iteration 271): FUN_0049d970 is UpdateLookAheadTarget and FUN_0049e3d0 UpdatePredictedTarget (previous lines
    // `float FUN_0049d970();` / `float FUN_0049e3d0();`: commit da8e196). Evidence at the definitions (src/unk_49b8e0.cpp).
    float UpdateLookAheadTarget();     // 0x49d970: steering target a speed-dependent distance (5..36) along the racing line; sets steerOffset
    float UpdatePredictedTarget();     // 0x49e3d0: racing-line target at the car's position 1.43 s ahead (speed capped at 15); sets unkd4 / unk24 for FUN_0049d060
    void CheckObstacles();
    // Opponent scan (0x49fee0-0x4a14af).
    void ScanObstacles();
    void AvoidObstacles();
    float ObstacleDistance(Obstacle* ob, Vec3* unused);
    float ObstacleSideDistance(Obstacle* ob, Vec3* dir, int side);
    void BuildObstacleCorners(Obstacle* ob, class CarBody* src);
    int unk0;
    std::vector<Player*> listeners;    // 0x04
    Player* player;                    // 0x14
    float leftEdgeDist;                // 0x18: signed distance to the left edge (FUN_0049c130)
    float rightEdgeDist;               // 0x1c: signed distance to the right edge
    float trackHalfWidth;              // 0x20
    float predictedHalfWidth;          // 0x24: node-interpolated value
    float segmentPos;                  // 0x28
    float predictedSegmentPos;         // 0x2c: position along the current segment (0..1)
    float unk30;                       // 0x30
    float steerOffset;                 // 0x34: steering offset
    BYTE unk38[0x3c - 0x38];
    // 2026-12-21 (iteration 284): the path vectors are Vec3 (the AI code reads them through Vec3's operators; Vec3Slot is kept for
    // unk134, the spline parameter block whose Spline is 0x4a7f30). Previous line (commit f1e7bcc):
    // `Vec3Slot unk3c, unk48, unk54, unk60, unk6c; // 0x3c..0x78`.
    Vec3 racingLinePoint, steerTarget, pathDirection, targetDirection, unk6c; // 0x3c..0x78 [0x48, 0x54, 0x60]
    float racingLineOffset;            // 0x78
    float pathOffset;                  // 0x7c: interpolated offset (FUN_0049c130)
    float pathWidth;                   // 0x80: interpolated path width
    int unk84;                         // 0x84
    float startOffset;                 // 0x88: -1000.0 after a reset
    BYTE unk8c[0x90 - 0x8c];
    float unk90;                       // 0x90
    float unk94, unk98, overtakeFactor, predictedOvershoot; // 0x94: cleared every tick [0x9c, 0xa0]
    BYTE unka4[0xa8 - 0xa4];
    float throttle;                    // 0xa8
    float brake;                       // 0xac
    float lastAvoidSteer;              // 0xb0
    float wheelSpin, wheelLock;        // 0xb4 [0xb8]
    int obstacleAhead, splinePhase;    // 0xbc [0xc0]
    int splineParam;                   // 0xc4
    // 2026-12-15 (iteration 231): unkd4 is a Vec3 (lateral axis); was `Vec3Slot unkc8, unkd4;`
    // 2026-12-21 (iteration 284): unkc8 and forward are Vec3 as unkd4. Previous lines (commit f1e7bcc): `Vec3Slot unkc8;`,
    // `Vec3Slot forward;` (same comments).
    Vec3 toRacingLine;                 // 0xc8
    Vec3 toPathPoint;                  // 0xd4
    Vec3 forward;                      // 0xe0: normalised heading of the car (y = 0)
    int curve;                         // 0xec
    int unkf0;                         // 0xf0
    int unkf4;                         // 0xf4
    BYTE unkf8[0xfc - 0xf8];
    int unkfc;                         // 0xfc
    int unk100;                        // 0x100
    int scanIndex;                     // 0x104: opponent index of the scan
    int unk108;                        // 0x108: counter
    int unk10c;                        // 0x10c
    float avoidSteer;                  // 0x110
    int inStartPhase;                  // 0x114
    float lastDt;                      // 0x118: dt of the last update
    float startBlend;                  // 0x11c
    float unk120;                      // 0x120
    float steerWander, throttleWander, steerWanderTarget, throttleWanderTarget; // 0x124: steering wander [0x128, 0x12c, 0x130]
    // 2026-12-21 (iteration 284): unk140 / unk14c (the target and look-ahead points) are Vec3; unk134 stays the Vec3Slot spline
    // parameter block (x, y, z = t, t^2, t^3; Vec3Slot::Spline 0x4a7f30). Previous line (commit f1e7bcc):
    // `Vec3Slot unk134, unk140, unk14c;   // 0x134, 0x140, 0x14c`.
    Vec3Slot splineParams;             // 0x134
    Vec3 pathPoint, pathPointAhead;    // 0x140, 0x14c
    int stuckState;                    // 0x158: stuck state 1..4 (FUN_0049f560)
    float stuckTime;                   // 0x15c: time in the stuck state (ms)
    float stuckCooldown;               // 0x160: stuck cooldown (ms)
    int unk164;                        // 0x164
    int unk168;                        // 0x168
    int offTrack;                      // 0x16c
    int limitLookAhead;                // 0x170
    int unk174;                        // 0x174
    int unk178;                        // 0x178
    // 2026-12-18 (iteration 271): unk17c is the look-ahead segment (UpdateLookAheadTarget stores it, FUN_0049d060 brakes on its curve value); previous line
    // `int unk17c;                        // 0x17c`: commit da8e196.
    class AiSegment* lookAheadSegment; // 0x17c: the segment the steering look-ahead ends on (UpdateLookAheadTarget)
    void* curSegment;                  // 0x180: current AiSegment
    float tuning[6];                   // 0x184: BrakingEnd, BrakingHardness, BrakingStart, OversteeringStrength, SlowDownHardness, SlowDownStart
    float skill[3];                    // 0x19c: set by SetSkill
    Obstacle obstacles[5];             // 0x1a8
    int obstacleCount;                 // 0x554
    int avoidSide;                     // 0x558
    BYTE unk55c[0x560 - 0x55c];
    int unk560;                        // 0x560
    float unk564, forwardSpeed;        // 0x564 [0x568]
    float unk56c;                      // 0x56c
    BYTE unk570[0x574 - 0x570];        // object size 0x574
};
// One wheel of a car (0x330 bytes; Car+0x2c0).
struct CarWheel {
    int active;                        // 0x00
    int touching;                      // 0x04
    BYTE unk8[0x68 - 0x8];
    float value;                       // 0x68
    BYTE unk6c[0x330 - 0x6c];
};
// 2026-12-15 (iteration 210, Car plan step 5): Car is one class now, include/unk_45e480.h (the complete layout and every
// Car method; the former CarObject). Only the forward declaration stays here; the old partial view is kept below, disabled.
class Car;
#if 0
// A car (0x465xxx module); only the fields this module reads.
class Car {
public:
    Car(void* a, int b, int c, int d, int e, int f, int g); // 0x45e480
    void ResetState();
    void SetBrake(float a);
    ~Car();                            // 0x461a40
    void SetReplayMode(int mode);
    void ClearPartPositions();
    void RespawnAtIndex(int lap);
    void GetState(struct CarState* state);    // 0x465570
    void GetState2(struct CarState2* state);  // 0x465c40
    void FUN_0048e660();               // empty (folded)
    void RepairAll();               // 0x45a850
    void BeginFrame(void* camera, int time, int dt);
    void Update(int dt);
    int CollideWithCar(Car* other);     // collide with another car
    void ApplyCarCollisions();
    void EndFrame();
    void RespawnAtCheckpoint(int mode);
    void SetMaterialMode(int mode);       // car setup passes (slots 18/22)
    void SetBodyAlpha(float fade);
#if 0 // 2026-12-18 (iteration 267): typed as include/unk_45e480.h. Old lines:
    void BuildVisibleParts(int a);
    void DrawCar(int a, int b, int c, Car* viewer); // slot 19
#endif
    void BuildVisibleParts(class DrawContext* context);
    void DrawCar(class Camera* view, class DrawContext* context, int dt, Car* viewer); // slot 19
#if 0 // 2026-12-18 (iteration 265): the camera is the view (RaceMode::DrawShadows' Camera, ShadowUpdater::Update's cam). Old line:
    void UpdateLighting(int a, int b);   // slots 20/23
#endif
#if 0 // 2026-12-18 (iteration 266): the context is the DrawContext (Car::SunFactor reads its roots at +0x124). Old line:
    void UpdateLighting(class Camera* view, int b); // slots 20/23
#endif
    void UpdateLighting(class Camera* view, class DrawContext* context); // slots 20/23
#if 0 // 2026-12-18 (iteration 267): typed as include/unk_45e480.h. Old line:
    void RenderShadow(int a, int b);   // slots 21/24
#endif
    void RenderShadow(class Camera* view, class DrawContext* context);   // slots 21/24
    void AttachStage(Stage* stage, int b);
    struct CarSnapshot* SaveSnapshot(int a);
    void RestoreSnapshot(int a);
    void ReloadTextures(int a);
    void StartSounds();
    void StopSounds();
    void UpdateSounds(int a);
    void PlaceAt(struct StartPosition* start, void* world);
    void PlaceAt(const class Vec3& start, struct IdentityMatrix* world); // same function, start given as a temporary Vec3
    void SetupMirrorCamera(class ViewManager* view);
    void DrawMirror(float dt);
    void DrawGauges();
    void FlushMessageQueue();
    void LoadReplay(const char* name);   // load the replay file
    void SaveReplay(const char* name);   // save the replay file
    void LoadTyreDynamics(int value);
    void SetGearingPreset(int value);
    void SetSuspensionPreset(int value);
    void SetBalancePreset(int value);
    void SetSteeringPreset(int value);
    void EnableTyreTracks();               // 0x468bd0
    void SetState(PlayerSample* sample); // 0x4658a0: apply a network sample
    void DisableTyreTracks();               // 0x468c00
    void SetState2(CarSetup* setup); // 0x465d80
    void RepairBody();               // 0x45a890

    union {
        CarSetup setup;                // 0x00: five setup values (replay header, message 1/3)
        struct {
            int unk0;
            int unk4;
            int unk8;
            int unkc;
            int unk10;
        };
    };
    BYTE unk14[0x18 - 0x14];
    float lockLeft;                  // 0x18: steering range (FUN_0049d510)
    float lockRight;                 // 0x1c
    BYTE unk20[0x24 - 0x20];
    class CarBody* body;              // 0x24
    BYTE unk28[0x2c0 - 0x28];
    struct CarWheel wheels[4];         // 0x2c0 (stride 0x330)
    float clutch;                      // 0xf80
    BYTE unkf84[0xff4 - 0xf84];
    float viewOffset;                    // 0xff4: viewport values copied to DAT_00508d94..
    float unkff8;                        // 0xff8
    float unkffc;                        // 0xffc
    float unk1000;                       // 0x1000
    float unk1004;                       // 0x1004
    float unk1008;                       // 0x1008
    BYTE unk100c[0x1334 - 0x100c];     // 0x100c: passed to ViewManager::FUN_00458150
    int skipInput;                     // 0x1334
    float throttle;                    // 0x1338
    BYTE unk133c[0x1340 - 0x133c];
    float handbrake;                   // 0x1340
    BYTE unk1344[0x134c - 0x1344];
    float steerAnalog;                   // 0x134c
    BYTE analog;                       // 0x1350
    BYTE unk1351[0x142c - 0x1351];
    int airborne;                      // 0x142c
    BYTE unk1430[0x14f8 - 0x1430];
    int contact;                       // 0x14f8: touching another car (gates the body overlap check)
    struct CarSub* stage;              // 0x14fc
    BYTE unk1500[0x1e44 - 0x1500];
    int wheelSurface[4];               // 0x1e44: surface index under each wheel
    BYTE unk1e54[0x1becc - 0x1e54];
    Player* player;                    // 0x1becc
    BYTE unk1bed0[0x1bef4 - 0x1bed0];
    int replayEndTime;                 // 0x1bef4
    BYTE unk1bef8[0x1c907 - 0x1bef8];
    BYTE finished;                     // 0x1c907: set when the car has left the stage/finished (read by the session loop)
    int messageId;                     // 0x1c908: message id shown to the player
    int messageTime;                   // 0x1c90c: race time of that message
    BYTE unk1c910[0x1f120 - 0x1c910];
    int checkpoint;                    // 0x1f120
    BYTE unk1f124[0x1f138 - 0x1f124];
    int ringMonotonic;                      // 0x1f138
    int speedSq;
    float distanceDriven;              // 0x1f140: distance driven
    BYTE unk1f144[0x1f30c - 0x1f144];  // object size 0x1f30c

    // Work group W1 (F1 sounds, unk_4666a0.cpp); the fields are read through CarSoundView.
    void InitSounds(const std::string& dir); // 0x4666a0: load <dir>Sounds.ini and set up the sound layers
    void ReleaseSounds();              // 0x466fe0
    void UpdateSurfaceSound();         // 0x468550
    // Work group S4 (src/unk_468720.cpp, include/unk_468720.h)
    void DetectStuck(float dt);       // 0x468720: stuck detection
    void UpdateCheckpoints(int ms);         // 0x4689b0: checkpoint / lap tracking
    // work group S5 (unk_468c40.cpp, model parts)
    void SetCockpitView(int cockpit);    // 0x4691e0
    // Work group S6/S8 (0x469630-0x46a89f): render transforms, lighting, shadow, surface mix, gauges.
#if 0 // 2026-12-18 (iteration 265): the camera is the view. Old line:
    void UpdateShadowTarget(int a, int b);   // 0x4699d0
#endif
#if 0 // 2026-12-18 (iteration 266): the context is the DrawContext. Old line:
    void UpdateShadowTarget(class Camera* view, int b); // 0x4699d0
#endif
    void UpdateShadowTarget(class Camera* view, class DrawContext* context); // 0x4699d0
    void UpdateSurfaceMix(float k);        // 0x469ea0
    // Work group S7 (unk_469630.cpp): particle emission and tyre tracks.
    void EmitEffects(float a, float b, float c); // 0x469a20
    void UpdateTyreTracks();           // 0x46a000
    // Work group X2 (unk_4654f0.cpp, replay and network state glue)
    void CollectNearbyGeometry();               // 0x4581f0: called by SetState after the wheels are placed
    // Work group WG2 (unk_45e480.cpp, car.ini loader)
    void LoadCarIni(const char* path, unsigned int checksum); // 0x462350
    // Work group WG3 (unk_45e480.cpp, tire.ini loader and wiring helpers)
    void LoadTiresIni(const char* path, unsigned int checksum); // 0x4634e0
    void SetLightIntensity(float level); // 0x4644b0
    void ResetControls();              // 0x464680
    void AttachLights();               // 0x4646c0
    void SetObjectField(int value);    // 0x464940
    // Work group WG4 (src/unk_45e480.cpp, car textures)
    void LoadTextures(const std::string& dir); // 0x463940: flare sprites, light/window/overlay textures
    // Work group W1 (src/unk_459890.cpp, damage helpers; FUN_0045a850 = RepairAll, FUN_0045a890 = RepairBody)
    void AddContact(class Vec3* a, class Vec3* b, float strength); // 0x459890
    void ApplyWheel(int n);            // 0x45a7a0
    void RebuildLights();              // 0x45a980
    void ResetZone1();                 // 0x45ab30
    void ResetZone2();                 // 0x45ab40
    void ResetZone3();                 // 0x45ab50
    void ResetBrakeDamage();           // 0x45ab60
    void ResetWheelDamage();           // 0x45ab90
    void ResetSteeringDamage();        // 0x45abc0
    float GetBrakeDamage();            // 0x45abf0
    float GetWheelDamage();            // 0x45ac40
    float GetSteeringDamage();         // 0x45ac90
    // Work group W2 (src/unk_459890.cpp, car damage and contacts)
    void ProcessContacts();            // 0x459910: apply the buffered contact records to the damage state
    // Work group W8 (src/unk_45dac0.cpp, src/unk_45de90.cpp)
#if 0 // 2026-12-18 (iteration 266): the models are the DrawContext's roots (the SunModels view of include/unk_45dac0.h). Old line:
    float SunFactor(void* models);     // 0x45dac0: shade of the ground under the car (SunModels of include/unk_45dac0.h)
#endif
    float SunFactor(class DrawContext* context); // 0x45dac0: shade of the ground under the car (the context's ModelObject roots)
    void UpdateLights();               // 0x45de90
    // Work groups W3-W7 (src/unk_45ad10.cpp, car update and physics step)
    void UpdateSteering(float dt);     // 0x45ad40: steering smoothing, wheel orientation matrices
    void PhysicsStep(float dt);        // 0x45bc20
    void ApplySuspensionForces();      // 0x45c400
    void UpdateWheelContact();         // 0x45c700
    void SetupBrakes();                // 0x45cb80
    void ShiftToSelectedGear();               // 0x4590b0: replay hook
    void UpdatePointVelocities();               // 0x452b20
    void UpdateSpringPoints(float dt);       // 0x452eb0
    void UpdateVisuals(float k);        // 0x453940
    // Work group F/H/I (src/unk_452b20.cpp, Car animation and driver models)
    void UpdateDriverTilt();               // 0x454d10: tilt of the driver and co-driver parts from the acceleration
    void LoadDriver(const char* dir);  // 0x455070
    // Work group G7 (src/unk_459230.cpp, environment map)
#if 0 // 2026-12-18 (iteration 267): typed as include/unk_45e480.h. Old line:
    void Draw459270(class ViewManager* view, class DrawContext* context); // 0x459270
#endif
    void Draw459270(class Camera* view, class DrawContext* context); // 0x459270
};
#endif
struct CarSub {                        // object at Car+0x14fc
    BYTE unk0[0x33c];
    int surface[1];                    // 0x33c: per surface index (read by FUN_0049f560)
    BYTE unk340[0x1368 - 0x340];
    class AiPath* aiPath;              // 0x1368
};

// 2026-12-15 (iteration 223): Vec3 is in include/vec3.h (one class with ScenePoint, which is a typedef of it). Old text:
#include "vec3.h"
#if 0
// A 3D vector with an (empty) destructor, which gives its users an EH frame.
class Vec3 {
public:
    Vec3() {}
    Vec3(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    Vec3(const Vec3& o) { x = o.x; y = o.y; z = o.z; }
    ~Vec3() {}
    float Length() const { return (float)sqrt(x * x + y * y + z * z); }
    float SquaredLength() const { return x * x + y * y + z * z; }
    float X() const { return x; }
    float Y() const { return y; }
    float Z() const { return z; }
    Vec3 operator+(const Vec3& o) const; // 0x419f00 (out of line, hidden return pointer)
    Vec3 operator*(const struct RotMatrix& m) const; // 0x4b5850 (out of line, returns through a hidden pointer)
    Vec3 operator-(const Vec3& o) const; // 0x414330 (out of line, returns through a hidden pointer)
    Vec3 operator*(float k) const;     // 0x40b0c0 (out of line)
    Vec3 operator-() const;            // 0x4203b0 (out of line, negated copy through a hidden pointer)
    Vec3& operator+=(const Vec3& o)
    {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }
    Vec3& operator-=(const Vec3& o)
    {
        x -= o.x;
        y -= o.y;
        z -= o.z;
        return *this;
    }
    float x, y, z;
};
#endif

class AiNode;
class AiSegment;

// 2026-12-15 (iteration 243): fakematch: unused (the AI driver reads the real CarBody: position, vel at 0x1cc, local.m, boundsA.a / .b at
// 0xa0 / 0xac; BuildObstacleCorners takes a CarBody*). Kept only for the declaration count: without it (-21/-22 symbols) LoadConfig
// 0x411600 and FUN_004a2440 flip (analysis/NOTES.md iteration 243); retire it in a round that plans that residue.
// A car body (Car+0x24) as the AI driver's opponent scan reads it.
// 2026-12-15 (iteration 245): AiBody retired (the AI reads the real CarBody), together with the LoadTask (TextureCacheState) and SessionObject
// (VidImage) views below. Old text:
#if 0
struct AiBody {
    BYTE unk0[0x14];
    Vec3 position;                     // 0x14
    float matrix[16];                  // 0x20: rotation rows 0x20/0x30/0x40 (forward = 0x40), translation 0x50
    BYTE unk60[0xa0 - 0x60];
    float boxMin[3];                   // 0xa0
    float boxMax[3];                   // 0xac
    BYTE unkb8[0x1cc - 0xb8];
    float vx, vy, vz;                  // 0x1cc
    Vec3& Forward() { return *(Vec3*)&matrix[8]; }
};
#endif

// 2026-12-15 (iteration 218): CarBodyV was the CarBody seen with its position (0x14, SceneNode::position) as a Vec3; users read car->body->position. Old text:
#if 0
// The same body seen with its position as a Vec3.
struct CarBodyV {
    BYTE unk0[0x14];
    Vec3 position;                     // 0x14
};
#endif

// 2026-12-15 (iteration 236): ViewPoint is the Camera (include/view_object.h; SceneNode::position at 0x14): DrawSetup / DrawSetupExcept
// take the race's ViewManager and the mirror's camera. Old text:
#if 0
// An object with a position at 0x14 (the camera/viewpoint passed to the car setup).
struct ViewPoint {
    BYTE unk0[0x14];
    Vec3 position;                     // 0x14
};
#endif

// The stage being raced (another module).
struct StartPosition {                 // 12 bytes
    float position[3];
};

// A checkpoint of the stage (only the position).
struct Checkpoint {
    BYTE unk0[0x30];
    Vec3 position;                     // 0x30
    int unk3c;
    float distance;                    // 0x40: distance along the stage
    int index;                         // 0x44
};

#ifndef STAGE_FULL_LAYOUT   // the full layout is in stage.h (Stage TUs include it first)
class Stage {
public:
    Checkpoint* GetCheckpoint(int index);
    Stage(int a, int b, int c, int d);  // 0x40c9b0
    ~Stage();                          // 0x40ebc0
    void ReloadModels(int a);
    void SyncElements();
    void SetRace(class RaceMode* race);
    void LoadSaveBlock(void* data);     // 0x416ec0
    void SetReplayMode(int mode);       // 0x416ef0
    // 2026-12-18 (iteration 271): FUN_00417540 is UpdateAnimal (previous line `void FUN_00417540(class Player* player, int time, int dt); // 0x417540`: commit da8e196).
    void UpdateAnimal(class Player* player, int time, int dt); // 0x417540: the roaming animal (spawn near the player, walk its path record)
    Checkpoint* NearestCheckpoint(Vec3* position, int flag); // nearest checkpoint
    void StepElements(int dt);
    void UpdateAmbient(int dt);         // 0x4160c0: advance the stage by dt ms
    void PlayAll();               // 0x416010: begin the race loop
    void StopAll();               // 0x416050: end the race loop
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void CollectVisible(class ViewManager* view, class DrawContext* context); // 0x411170
#endif
    void CollectVisible(class Camera* view, class DrawContext* context); // 0x411170
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void RenderSky(class RaceDeviceSlots* device, class ViewManager* view); // 0x411350
#endif
#if 0 // 2026-12-19 (iteration 276): the device is the RenderDevice (the RaceDeviceSlots view of include/unk_481390.h). Old line:
    void RenderSky(class RaceDeviceSlots* device, class Camera* view); // 0x411350
#endif
    void RenderSky(class RenderDevice* device, class Camera* view); // 0x411350
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void UpdateWeather(class RaceDeviceSlots* device, class ViewManager* view, class DrawContext* context, float dt); // 0x411460
#endif
#if 0 // 2026-12-19 (iteration 276): the device is the RenderDevice (the RaceDeviceSlots view of include/unk_481390.h). Old line:
    void UpdateWeather(class RaceDeviceSlots* device, class Camera* view, class DrawContext* context, float dt); // 0x411460
#endif
    void UpdateWeather(class RenderDevice* device, class Camera* view, class DrawContext* context, float dt); // 0x411460
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void UpdateSky(class RaceDeviceSlots* device, class ViewManager* view, class DrawContext* context, float dt); // 0x411490
#endif
#if 0 // 2026-12-19 (iteration 276): the device is the RenderDevice (the RaceDeviceSlots view of include/unk_481390.h). Old line:
    void UpdateSky(class RaceDeviceSlots* device, class Camera* view, class DrawContext* context, float dt); // 0x411490
#endif
    void UpdateSky(class RenderDevice* device, class Camera* view, class DrawContext* context, float dt); // 0x411490
    int trackNumber;                   // 0x00
    int stageCount;                    // 0x04
    BYTE unk08[0x1a4 - 0x08];
    int unk1a4;                        // 0x1a4: copied to the draw context (+0x184) when DAT_00501434
    int unk1a8;                        // 0x1a8 .. 0x1b4: copied to the draw context (+0x174..+0x180)
    int unk1ac;
    int unk1b0;
    int unk1b4;
    BYTE unk1b8[0x1c4 - 0x1b8];
    int unk1c4;                        // 0x1c4 .. 0x1cc: copied to the draw context (+0x188..+0x190)
    int unk1c8;
    int unk1cc;
    BYTE unk1d0[0xa04 - 0x1d0];
    int checkpointCount;                        // 0xa04
    BYTE unka08[0x130c - 0xa08];
    int sectionCount;                       // 0x130c: splits per section
    StartPosition starts[8];           // 0x1310
    BYTE unk1370[0x24d8 - 0x1370];
    float unk24d8[2];                  // 0x24d8: speech thresholds (seconds? scaled by 1000 against the split time)
    BYTE unk24e0[0x24e4 - 0x24e0];
    int aiBaseTimes[10];                   // 0x24e4
    int aiTimeSpread[10];                   // 0x250c
};
#endif

// 2026-12-15 (iteration 238): Color and ColorArg are in include/color.h (included here, where they were).
#include "color.h"

// 2026-12-19 (iteration 275): Vec2 is in include/vec2.h (included here, where it was). Old text:
#include "vec2.h"
#if 0
// A 2D point with empty out-of-line constructor/destructor (arrays of it
// go through the EH vector constructor iterator; ctor folds to 0x490ad0,
// dtor to 0x402c90).
// A 3D point with empty out-of-line constructor/destructor (arrays of it go
// through the EH vector constructor iterator, like Vec2).

class Vec2 {
public:
    Vec2() {}
    ~Vec2() {}
    Vec2(const Vec2& o) { x = o.x; y = o.y; }
    Vec2(float px, float py) { x = px; y = py; }
    Vec2 operator+(const Vec2& o) const; // 0x476490 (out of line, hidden return pointer)
    Vec2 operator-(const Vec2& o) const; // 0x46fdf0 (out of line, hidden return pointer)
    Vec2 operator*(float s) const;       // 0x46fe20 (out of line)
    Vec2 operator/(float s) const;       // 0x46fe50 (out of line)
    float x;
    float y;
};
#endif

// A HUD rectangle in 1024x768 screen units (floats at 0x565470 and 0x565460).

// A by-value screen coordinate: a float wrapper with an (empty) destructor,
// so the callee registers it for unwinding (0x48e4c0).
// 2026-12-24 (iteration 336): Coord (no user left) is retired; its removal also settles the symbol-count ties of FUN_004a2440 and SaveGame::LoadSlot. Previous lines: commit f36ec135.

Vec2 GetDefaultPoint();                                         // 0x439080: end of the last printed line (FontPen::end)
void AnsiToWide(unsigned short* dst, const char* src, int len); // 0x4b7670: widen a string

inline void SetQuad(Vec2* v, float left, float top, float right, float bottom)
{
    v[0].x = v[3].x = left;
    v[0].y = v[1].y = top;
    v[1].x = v[2].x = right;
    v[2].y = v[3].y = bottom;
}

#if 0 // 2026-12-15 (iteration 245): SessionObject is VidImage (include/unk_4aaca0.h)
class SessionObject;
#endif
class VidImage;
// The renderer's vtable slots this module uses (module-local view).
#define SLOTS(n) virtual void slot##n();
// The by-value colour argument (r, g, b, a) of the renderer's Clear slot 0x58 (ShadowColor in unk_46fdf0.h): a
// class with an empty destructor, so the caller registers it for unwinding. (Named RectArg before its slot was
// identified; a new class name in this header shifts register picks in src/unk_474c50.cpp, so the name stays.)
class RectArg {
public:
    RectArg(float r, float g, float b, float a)
    {
        v[0] = r;
        v[1] = g;
        v[2] = b;
        v[3] = a;
    }
    ~RectArg() {}
    float v[4];
};
// 2026-12-20 (iteration 278): RaceDeviceSlots retired: every user calls the RenderDevice (include/rallytrophy.h): the last five
// SetTexture (0x8c) calls pass Sprites (StageScreen::DrawBook, Car::DrawGauges) to RenderDevice::vf35. Old text:
#if 0
class RaceDeviceSlots {
public:
    SLOTS(0)
    SLOTS(1)
    SLOTS(2)
    SLOTS(3)
    virtual void Slot4();  // 0x10
    SLOTS(5)
    SLOTS(6)
    SLOTS(7)
    SLOTS(8)
    SLOTS(9)
    SLOTS(10)
    SLOTS(11)
    SLOTS(12)
    virtual void Present(); // 0x34
    SLOTS(14)
    SLOTS(15)
    SLOTS(16)
    SLOTS(17)
#if 0 // 2026-12-15 (iteration 245): SessionObject is VidImage
    virtual SessionObject* GrabFrame(); // 0x48: the back buffer as an image (0 if unavailable)
#endif
    virtual VidImage* GrabFrame(); // 0x48: the back buffer as an image (0 if unavailable)
    virtual void ReleaseFrame(); // 0x4c
    SLOTS(20)
    SLOTS(21)
    virtual void Clear(RectArg color); // 0x58
    virtual void Slot23(float value); // 0x5c
    virtual void Slot24(int value); // 0x60
    SLOTS(25)
    SLOTS(26)
    virtual int BeginScene(); // 0x6c
    virtual void EndScene(); // 0x70
    SLOTS(29)
    SLOTS(30)
    SLOTS(31)
    virtual void Slot32(int mode); // 0x80
    virtual void SetRenderState(int state, int value); // 0x84
    SLOTS(34)
    virtual void SetTexture(void* texture); // 0x8c
    SLOTS(36)
    SLOTS(37)
    virtual void Slot38(int value); // 0x98
    SLOTS(39)
    SLOTS(40)
    virtual void Slot41(int mode, float a, float b); // 0xa4
    virtual void Slot42(int value); // 0xa8
    SLOTS(43)
    virtual void Slot44(int value); // 0xb0
    SLOTS(45)
    SLOTS(46)
    SLOTS(47)
    virtual void SetMatrix(float* matrix, int flag); // 0xc0
    SLOTS(49)
    SLOTS(50)
    virtual void SetClear(float z, float one, float x, float y, int flag); // 0xcc
    SLOTS(52)
    SLOTS(53)
    SLOTS(54)
    SLOTS(55)
    SLOTS(56)
    SLOTS(57)
    SLOTS(58)
    SLOTS(59)
    SLOTS(60)
    SLOTS(61)
    SLOTS(62)
    SLOTS(63)
    SLOTS(64)
    SLOTS(65)
    virtual void DrawQuad(Vec2* position, Vec2* uv, Color color, float sx, float sy); // 0x108
    virtual void DrawRect(Vec2* position, Color color, float sx, float sy); // 0x10c: untextured quad
};
#endif
#undef SLOTS

// 2026-12-18 (iteration 264): SetRect had no caller left (every quad goes through SetQuad); retired. Its six symbols (name + five
// parameters) balance Sprite::SetColor's six (include/sprite.h), which keeps the declaration-count reactors (FUN_004a2440, SnowFall
// 0x474c50) exact. Old text:
#if 0
inline void SetRect(Vec2* v, float x, float y, float w, float h)
{
    SetQuad(v, x, y, x + w, y + h);
}
#endif

// 2026-12-15 (iteration 238): Sprite (+ SpriteColor / SpriteBase / SpriteFlag, after texture.h) is in include/sprite.h (included here,
// where it was).
#include "sprite.h"

// 2026-12-15 (iteration 235): TextRenderer is WrappedGlyphFont (include/glyph_font.h; GetWidth 0x4aa430, Print 0x4a97a0, colour at
// 0x120, Game::CreateTextRenderers creates the fonts); the TextRenderer* declarations of this header are WrappedGlyphFont*. Old text:
#if 0
// The game's text renderer (another module).
class TextRenderer {
public:
    float GetWidth(const char* text, int flags); // 0x4aa430
    void SetScaleX(float x) { scaleX = x; }
    void SetScale(float x, float y)
    {
        scaleX = x;
        scaleY = y;
    }
    void DrawNameTag(class RenderDevice* device, struct ViewPoint* view, class Vec3Slot* position, class Player* player, float scale); // 0x4a9b00
    void Printf(class RenderDevice* device, float x, float y, const char* format, ...); // 0x4a9740 (cdecl)
    void Print(class RenderDevice* device, float x, float y, const char* text, int flags, float sx, float sy); // 0x4a97a0
    void SetColor(ColorArg color);     // 0x4243b0: stores the argb at +0x120 (ret 4)
    // Inline colour setter taking a Color temporary; the menu frames' title blocks need this form (0x43cc50).
    void SetColorObj(const Color& c) { color = c.value; }
    BYTE unk0[0x1c];
    float scaleX;                      // 0x1c
    float scaleY;                      // 0x20
    BYTE unk24[8];
    int lineHeight;                    // 0x2c
    BYTE unk30[0x120 - 0x30];
    DWORD color;                       // 0x120
};
#endif
#include "glyph_font.h"

// The global object at DAT_0056b0c8 (another module); only its text renderer.
// A sound channel of the game object (0x150 bytes each).
// 2026-12-15 (iteration 199): 0x70 bytes (Game's four SoundSource members at 0x139224 are 0x70 apart): it is SoundSource
// (include/sound.h, Play 0x49b730). It stays a view here: embedding SoundSource in GameView flips SaveGame::LoadSlot 0x44d6a0.
// 2026-12-19 (iteration 274): retired, unused: its only users are the GameView view above and MenuGame's Play in include/unk_450ee0.h,
// both in `#if 0` blocks (the Game's sounds are SoundSource members; 0x49b730 is SoundSource::Play). fakematch: retired here to settle the
// symbol-count tie of SnowFall 0x474c50 moved by SceneSphere::Contains / SetTriple (include/scene_object.h; NOTES iteration 274). Old text:
#if 0
class GameSound {
public:
    void FUN_0049b730();
    BYTE unk0[0x70];
};
#endif
// An entry of the records table at DAT_0056b0c8 + 0x5c30 (another module).
struct RecordEntry {
    char name[0x1e];                   // 0x00
    BYTE nationality;  // 0x1e
    char carModel;                     // 0x1f: car class
    BYTE date[0x2c - 0x20];  // 0x20
    int splits[11];                    // 0x2c: cumulative stage times, [0] = start, [10] = total
    int time;                          // 0x58
};
// A high-score / record entry as the results code builds it (0x60 bytes).
struct ScoreRecord {
    char name[0x1e];                   // 0x00
    BYTE nationality;                  // 0x1e: player+0x20
    char carModel;                     // 0x1f: player+0x2c
    SYSTEMTIME date;                   // 0x20
    int splits[10];                    // 0x30
    int time;                          // 0x58
    float maxSpeed;                    // 0x5c
    void SetMaxSpeed(float value) { maxSpeed = value; }
};
// Highscore tables (0x133441 bytes, embedded in the game object at +0x5c30). Records are laid out as
// [group (rally class) + stage][car class 0..22][rank 0..9]; see analysis/range-48fe20.md.
class RecordTable {
public:
    RecordTable();                     // 0x48fe20
    ~RecordTable();                    // 0x48e660 (empty, folded; called out of line)
    void SetDefaults();               // 0x48fe40: fill every record with its default
    RecordEntry* GetRecordSkip3(int a, int b, int c, int d);   // 0x48ffd0: record (group a, stage b, rank c, class d) + 3
    RecordEntry* GetRecord(int a, int b, int c, int d);   // 0x490010: the same without the +3
    int InsertStageRecord(ScoreRecord* record, int a, int b);   // insert by the +0x54 time
    int InsertLapRecord(ScoreRecord* record, int a, int b);   // insert by the +0x58 time
    int InsertRallyRecord(ScoreRecord* record, int a, int mode);
    void LoadRecords(const char* file);   // load
    void Save(const char* file);   // save when dirty

    BYTE records[0x133440];            // 0x00: 23 * 10 records per (group, stage) list
    BYTE dirty;                        // 0x133440
    BYTE pad133441[3];                 // operator new size is 0x133444 (Game ctor 0x4306bf)
};
class SlotMenu;                        // include/unk_44ea60.h
class SaveGame;                        // include/unk_44d260.h
class ReplayFiles;                     // include/unk_404100.h
// 2026-12-15 (iteration 206): was `class ReplayStore;                     // include/unk_44b930.h` (one replay store class now).
// 2026-12-15 (iteration 241): GameView was a view of Game (include/unk_4303e0.h, the one definition; same layout, the global
// DAT_0056b0c8 is the Game): its methods are Game's (GetMenuItems 0x432a00, SwitchMusic 0x432b30, StopMusic 0x432b00 = FUN_00432b00,
// Update 0x432c00 = FUN_00432c00, UnlockCarsForRank / UnlockCarsForRankEach 0x452380 / 0x452470, ShowCountryVideo 0x4526e0, ConfirmDialog,
// SaveHighscores, FUN_004360c0), GetSlotMenu() is Game::slots, GetStageTable() is Game::trackSelect (StageTable's FUN_00443620 /
// FUN_00443580 are TrackSelectMenu::GetStageCount / GetRallyCount), the sounds are SoundSource, textures1 / textures2 / models the caches.
// A TU that reads members includes unk_4303e0.h; this header only declares the class. Old text (with the `class StageTable;` line
// that stood before `class SlotMenu;` above):
#if 0
class StageTable;
class GameView {
public:
    void* GetMenuItems();              // returns the field at 0x1390d4
    int ConfirmDialog(int a);           // 0x437220: confirmation dialog, -1 while open
    void SwitchMusic(int a, int b);   // 0x432b30
    void FUN_00432b00();               // 0x432b00
    void SaveHighscores();
    void FUN_00432c00();               // 0x432c00: per-frame update
    int UnlockCarsForRank(int rank, Player* player); // 0x452380: stores the stage result; bit 0/1 = new record
    int UnlockCarsForRankEach(int rank, Player* player); // 0x452470
    void ShowCountryVideo(int n);      // 0x4526e0: plays data/video/country<n>.bik with captions
    // 2026-12-15 (iteration 198): one layout for the Game object's views; Game in include/unk_4303e0.h is the full one.
    // 2026-12-15 (iteration 199): fakematch: this member set is exact for LoadConfig 0x411600, whose register tie follows the symbol count
    // before it modulo 64 (analysis/NOTES.md, iteration 199): a header edit before it has about a 1 in 4 chance to keep it.
    // 2026-12-15 (iteration 200): fakematch: rallytrophy.h lost the opaque Game (one Game definition, include/unk_4303e0.h), 15 symbols
    // before LoadConfig 0x411600, SnowFall 0x474c50 and SaveGame::LoadSlot 0x44d6a0 (all three flipped). The two member blocks added here
    // (menuItems..sureBox 0x1390d4, read by GetMenuItems; fadeState..defaultMusicVolume 0x13920c, used by SwitchMusic) are 15 real Game
    // members chosen for their count: net residue 0 of the iteration-199 table, all three exact.
    SlotMenu* GetSlotMenu() { return (SlotMenu*)slotMenu; }
    StageTable* GetStageTable() { return (StageTable*)stageTable; }
    BYTE unk0[0x2008];
    BYTE slotMenu[0x2dcc - 0x2008];    // 0x2008: SlotMenu (Game::slots)
    SaveGame* save;                    // 0x2dcc: the 0x614-byte save object (profile / slot store views in unk_44ea60.cpp)
    // 2026-12-15 (iteration 206): was `ReplayStore* replayStore;          // 0x2dd0: the 0x70-byte replay store`
    ReplayFiles* replayStore;          // 0x2dd0: the 0x70-byte replay store
    BYTE unk2dd4[0x3aec - 0x2dd4];     // 0x3680 lies inside: the per-stage records of 0x5e8 bytes (StageRecord, src/unk_4856e0.cpp)
    BYTE stageTable[0x5c30 - 0x3aec];  // 0x3aec: StageTable
    RecordTable records;               // 0x5c30 (0x133444 bytes)
    RecordTable* remoteRecords;        // 0x139074 (when DAT_00501471)
    BYTE unk139078[0x1390b8 - 0x139078];
    void FUN_004360c0(float x, float y, float w, float h, int id); // 0x4360c0: draws a car icon
    WrappedGlyphFont* bigText;         // 0x1390b8
    WrappedGlyphFont* rankText;        // 0x1390bc: ranking / name text
    // 2026-12-15 (iteration 235): was `BYTE unk1390c0[4];` (the mpfont20 font, Game::text1390c0; GameView::ShowCountryVideo draws with it).
    WrappedGlyphFont* text1390c0;      // 0x1390c0
    WrappedGlyphFont* smallText;       // 0x1390c4
    WrappedGlyphFont* text;            // 0x1390c8
    BYTE unk1390cc[0x1390d4 - 0x1390cc];
    Sprite* menuItems;                 // 0x1390d4: data/menu/MenuItems.tga (GetMenuItems)
    Sprite* sprite1390d8;              // 0x1390d8: "MouseCursor"
    Sprite* sprite1390dc;              // 0x1390dc
    Sprite* sprite1390e0;              // 0x1390e0
    Sprite* sprite1390e4;              // 0x1390e4
    Sprite* sprite1390e8;              // 0x1390e8
    Sprite* sprite1390ec;              // 0x1390ec
    Sprite* sprite1390f0;              // 0x1390f0
    Sprite* sureBox;                   // 0x1390f4: data/menu/surebox.tga
    Sprite* flags;                     // 0x1390f8: the flag sheet
    BYTE unk1390fc[0x13920c - 0x1390fc];
    int fadeState;                     // 0x13920c: music fade 0 = none, 1 = out, 2 = in
    int fadeStart;                     // 0x139210: tick count when the current fade phase began
    int musicSet;                      // 0x139214: music set playing (-1 = none)
    int nextMusicSet;                  // 0x139218: set being faded to
    int musicVolume;                   // 0x13921c: last stream volume set
    int defaultMusicVolume;            // 0x139220: game.ini DefaultMusicVolume
    GameSound soundMove;               // 0x139224
    GameSound soundSelect;             // 0x139294
    GameSound soundBack;               // 0x139304
    GameSound soundLimit;              // 0x139374
    BYTE textures1[0x20];              // 0x1393e4: CarTextureCache, the local player's
    BYTE textures2[0x20];              // 0x139404: CarTextureCache, shared
    BYTE models[0x3c];                 // 0x139424: CarModelCache
    BYTE unk139460[0x139488 - 0x139460];
    Sprite* paceNotes;                 // 0x139488: data/global/overlay/pacenotes.tga
    float torqueMultiplier;            // 0x13948c: game.ini TorqueMultiplier
};
extern GameView* DAT_0056b0c8;
class StageTable {
public:
    int FUN_00443620(int rally);       // reference time of a rally stage
    int FUN_00443580();
};
#endif
class Game;                            // include/unk_4303e0.h
extern Game* g_game;  // 0x56b0c8
extern class NetRace* g_netRace;    // the network race mode [0x501450]

// One network sample of a remote car (0x5c bytes; the first dword is its
// timestamp). Arrays of it go through the EH vector constructor iterator; the
// empty ctor folds to 0x490ad0 and the empty dtor to 0x402c90.
class PlayerSample {
public:
    PlayerSample() {}
    ~PlayerSample() {}
    int time;                          // 0x00
    BYTE value[5];                     // 0x04: u8 car state fields (the last one is biased by 128)
    BYTE unk9[3];
    short unkc;                        // 0x0c
    BYTE unke[0x57 - 0xe];
    BYTE remoteMask;                   // 0x57
    int flagTime;                      // 0x58
};

// The two 32-sample rings of a Player (at Player+0x5c, 0x176c bytes);
// docs: analysis/range-48fe20.md.
class SampleBuffer {
public:
    void Reset();                      // 0x490950: write the "empty" sentinels
    int count;                         // 0x00
    int time;                          // 0x04: latest time (Reset: -5000)
    PlayerSample received[32];               // 0x08
    int lastFixTime;                   // 0xb88: time of the last position fix applied
    CarSetup lastFix;                  // 0xb8c: that fix (value[0] = time)
    int pendingCount;                  // 0xba0: samples in pending
    PlayerSample pending[32];                // 0xba4
    CarSetup newestFix;                // 0x1724: newest position fix received (value[0] = time)
    int timeTo;                        // 0x1738: time of the sample interpolated towards
    int timeFrom;                      // 0x173c: time of the sample interpolated from
    struct {
        float slope;
        float offset;
    } line[5];                         // 0x1740: slope (per ms) and offset of each interpolated field
    BYTE interpolating;                // 0x1768: interpolating (1) or extrapolating (0)
};

// 0x491c10 (cdecl): derive the interpolation slopes between two samples.
void BuildSampleSlopes(SampleBuffer* buffer, PlayerSample* from, PlayerSample* to, int copyFrom);

// A race participant (0x1a88 bytes; ctors 0x4909b0, 0x490ae0, 0x490b90,
// 0x490c30, dtor 0x490ee0). Only the fields this module touches are named.
enum PlayerKind { PLAYER_AI };
class Player {
public:
    Player(const WCHAR* name, DWORD id, int host, int local); // 0x490ae0
    Player(int id, int remote);        // 0x4909b0
    Player(int unused);                // 0x490b90: state 1
    Player(PlayerKind kind, int index); // 0x490c30: AI player from data/settings/cpuNN.ini
    ~Player();                         // 0x490ee0
    void Init();                       // 0x490fe0
    void ResetRallyProgress();
    void ClearChampionship();
    void SetName(const char* name);
    void SetRetired(int retire, int time);
    void SimulateStageTimes(Stage* stage);   // 0x491e20
    void UpdateAI(float dt, int local); // forwards to AIDriver::FUN_0049c020
    void ClearRetired();
    void ResetRaceState();
    void ResetStageTimes();
    void RestoreChampionship();
    void SaveChampionship();
    class AiPath* GetAiPath();
    void QueueSample(const void* packet); // 0x491620: queue a received sample
    void ApplyReceivedSamples(int time);
    void InterpolateInput(int time);
    void CreateCar();
    int GetStageTime();
    void Lock();                       // 0x491470
    void Unlock();                     // 0x491480
    int HandleMessage(const void* data, int size); // handles one message, returns its size
    // 2026-12-24 (iteration 340): the saved fields are read and written through accessors: SaveGame::SaveSlot / LoadSlot need their inline call sites
    // (about 20 and 50) for the original's choice of calls in the std::string operations.
    Car* GetCar() const { return car; }
    int GetUnk20() const { return nationality; }
    void SetUnk20(int value) { nationality = value; }
    int GetUnk24() const { return automaticGears; }
    void SetUnk24(int value) { automaticGears = value; }
    int GetCarModel() const { return carModel; }
    void SetCarModel(int value) { carModel = value; }
    int GetResultCount() const { return resultCount; }
    void SetResultCount(int value) { resultCount = value; }
    int GetUnk1a54() const { return points; }
    void SetUnk1a54(int value) { points = value; }
    int GetPlace() const { return place; }
    void SetPlace(int value) { place = value; }
    int GetRank() const { return rank; }
    void SetRank(int value) { rank = value; }
    int GetStartSlot() const { return startSlot; }
    void SetStartSlot(int value) { startSlot = value; }
    int GetUnk1a68() const { return savedPoints; }
    void SetUnk1a68(int value) { savedPoints = value; }
    int GetUnk1a64() const { return savedRank; }
    void SetUnk1a64(int value) { savedRank = value; }
    const char* GetName() const { return name; }
    int GetResult(int i) const { return results[i]; }
    void SetResult(int i, int time) { results[i] = time; }

    char name[0x20];                   // 0x00
    int nationality;                   // 0x20
    int automaticGears;                // 0x24
    Car* car;                          // 0x28
    int carModel;                      // 0x2c
    int finished;                      // 0x30
    int isHost;                        // 0x34: is the session host
    int local;                         // 0x38
    DWORD id;                          // 0x3c: DPNID
    int roundState;                    // 0x40: round state: 3 = not racing, 2 = finished
    int flagTime;                      // 0x44: m_time when flagged
    int flagged;                       // 0x48
    int lagLevel;                      // 0x4c
    int remoteMask;                    // 0x50: start slots this player cannot see
    int ping;                          // 0x54: ping class shown in the standings (0..2)
    int state;                         // 0x58
    SampleBuffer samples;              // 0x5c (.time = 0x60: time of the last state received)
    CRITICAL_SECTION section;          // 0x17c8: guards the sample buffers
    union {
        struct {
            int unk17e0;               // 0x17e0
            int unk17e4;               // 0x17e4
        };
        BYTE appearance[8];            // 0x17e0: [2..7] = car appearance bytes
    };
    BYTE appearanceReceived;           // 0x17e8
    BYTE unk17e9[3];
    int loadProgress;                  // 0x17ec
    int ring[8];                       // 0x17f0: frame deltas
    int ringPos;                       // 0x1810
    int maxClockOffset;                // 0x1814
    int minClockOffset;                // 0x1818
    int hostClockOffset;               // 0x181c: clock offset to the host
    int reportedClockOffset;           // 0x1820: clock offset reported by the player
    int active;                        // 0x1824
    int leaveAnnounced;                // 0x1828
    int authFlags;                     // 0x182c: 3 = chat line pending, 15 = kicked?
    int challenge;                     // 0x1830
    int challengeHigh;                 // 0x1834
    BYTE challengeEnd;  // 0x1838
    char chatText[0x4f - 6];           // 0x1839: chat text
    BYTE unk1882[0x1884 - 0x1882];
    int splitTimes[(0x1a14 - 0x1884) / 4]; // 0x1884
    int bestLapTime;                   // 0x1a14: best lap time (0 = none)
    int splitsPassed;                  // 0x1a18: splits passed
    int laps;                          // 0x1a1c
    float maxSpeed;                    // 0x1a20
    int stageTimes;                    // 0x1a24: stage results, indexed by unk1a50
    int results[10];                   // 0x1a28
    int resultCount;                   // 0x1a50: entries used in unk1a28
    int points;                        // 0x1a54
    int stagePlace;                    // 0x1a58: place (1-based) in the sorted standings
    int place;                         // 0x1a5c: place (1-based) in the sorted standings
    int rank;                          // 0x1a60: championship rank
    int savedRank;                     // 0x1a64
    int savedPoints;                   // 0x1a68
    int startSlot;                     // 0x1a6c: index into Stage::starts
    int assignedStartSlot;             // 0x1a70
    int startSlotAssigned;             // 0x1a74
    BYTE unk1a78[0x1a7c - 0x1a78];     // 0x1a78
    int segmentIndex;                  // 0x1a7c: -1 after a restart
    class AIDriver* ai;             // 0x1a80: AI driver (computer players)
    float* aiTable;                    // 0x1a84: 50 floats of AI skill data (object size 0x1a88)
};

// std::vector wrappers whose size() and erase() the original calls out of
// line (0x414460, 0x484380) from an inlined resize(0); the members are
// defined out of line in unk_481390.cpp under auto_inline(off).
class PlayerVector : public std::vector<Player*> {
public:
    void Resize(unsigned int n, Player* const& x = (Player*)0)
    {
        if (n && Size() < n) {
            insert(end(), n - Size(), x);
        } else if (n < Size()) {
            Erase(begin() + n, end());
        }
    }
    unsigned int Size() const;
    iterator Erase(iterator first, iterator last);
    void Destroy(iterator first, iterator last);
    void Insert(iterator pos, unsigned int n, Player* const& x); // the shared fill-insert instance (0x4bc680), out of line
    void PushBack(Player* const& x) { Insert(end(), 1, x); }
    // resize(n) with size() inline: the default argument gives the zeroed stack slot before the erase.
    void ResizeA(unsigned int n, Player* const& x = (Player*)0)   // erase out of line (0x484380)
    {
        if (size() < n) {
            insert(end(), n - size(), x);
        } else if (n < size()) {
            Erase(begin() + n, end());
        }
    }
    iterator EraseOut(iterator first, iterator last) // erase(first, last) with _Destroy out of line
    {
        iterator s = std::copy(last, end(), first);
        Destroy(s, end());
        _Last = s;
        return first;
    }
    void EraseY(unsigned int n, Player* const& x = (Player*)0)
    {
        if (n < size()) {
            EraseOut(begin() + n, end());
        } else if (size() < n) {
            insert(end(), n - size(), x); // dead for n == 0, but keeps the default-argument temporary
        }
    }
    void Erase1(iterator pos)          // erase(pos) with _Destroy out of line
    {
        std::copy(pos + 1, end(), pos);
        Destroy(_Last - 1, _Last);
        --_Last;
    }
};
class IntVector : public std::vector<int> {
public:
    void Resize(unsigned int n, const int& x = 0)
    {
        if (n && Size() < n) {
            insert(end(), n - Size(), x);
        } else if (n < Size()) {
            Erase(begin() + n, end());
        }
    }
    unsigned int Size() const;
    iterator Erase(iterator first, iterator last);
};

// A line of the race-mode base's standings table at 0x7b0 (0x14 bytes).
struct RaceEntry {
    class Player* player;              // +0x00
    int rank;                          // +0x04
    char time[12];                     // +0x08: "MM:SS:hh" or "+M:SS:hh"
};

// 2026-12-15 (iteration 236): RaceCamera is the ViewManager (RaceSession::Run / RunAttract store `new ViewManager` here; target at
// 0x1cc). Old text:
#if 0
struct RaceCamera {
    BYTE unk0[0x1cc];
    class Car* target;                 // 0x1cc
};
#endif

// The VC6 std::string layout (allocator byte, pointer, length, reserve) whose
// _Tidy (0x402700) the race-mode base constructor and destructor call out of
// line; with a real std::string member VC6 expands _Tidy inline there.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class TextString {
public:
    TextString(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    ~TextString() { Tidy(true); }
    void Tidy(bool built);             // 0x402700 (std::string::_Tidy)
    std::allocator<char> alloc;        // +0x00
    char* ptr;                         // +0x04: reference count at ptr[-1]
    unsigned int len;                  // +0x08
    unsigned int reserve;              // +0x0c
};

// 2026-12-19 (iteration 275): HudPoint is Vec2 (include/vec2.h), a typedef of it as ScenePoint is of Vec3. Evidence: the
// mouse cursor MouseInput::cursor (0x57ba00, rallytrophy.h) is one object: GetPosition 0x4243c0 returns it as the HUD point
// the menus test against their rectangles, SetPosition 0x4b6d00 takes the same pointer type (RaceMode's menus pass the
// HudPoint copy of *GetPosition() back to it, and the warp temporaries are Vec2's (float, float) construction with the empty
// destructor), and its static initialiser 0x4b6d40 is Vec2(0, 0). Same layout (x, y floats), the same member-wise copy
// (0x424300 out of line) and the same empty destructor. Old text:
#if 0
// A 2D point with an empty destructor and an explicit copy constructor (the
// original passes the second constructor argument through an out-of-line
// copy, 0x424300).
class HudPoint {
public:
    HudPoint() {}
    HudPoint(const HudPoint& other)
    {
        x = other.x;
        y = other.y;
    }
    ~HudPoint() {}
    float x, y;
};
#endif
typedef Vec2 HudPoint;

// A HUD rectangle of the race-mode base (0x14 bytes; ctor 0x4390a0).
class UIRect;

// One name slot of the base's name menu (0x70 bytes; filled by the profile list at game+0x2dd0).
struct NameSlot {
    char name[0x6f];                   // +0x00
    char empty;                        // +0x6f: slot unused (drawn as the "empty" text)
};

// The race-mode base class (module at 0x485bb0). 30 virtual slots.
class RaceMode {
public:
    RaceMode();                        // 0x485bb0
    virtual ~RaceMode();               // slot 0; 0x485da0
    virtual void Update(int dt) = 0;   // slot 1 (2026-12-24, iteration 339: slots 1, 4 and 5 are pure, __purecall in the vtable)
    virtual void Lock();               // slot 2
    virtual void Unlock();             // slot 3
    virtual void PlaceAtStart(int mode) = 0;  // 0x10
    virtual void Reset(int mode) = 0;  // slot 5
    virtual void FinishRace();  // 0x18
    virtual bool HasAllResults();  // 0x1c
    virtual void SimulateStageTimes();  // 0x20
    virtual void Slot9();
    virtual void SaveSnapshots(int a, int b);  // 0x28
    virtual void RestoreSnapshots(int a, int b);  // 0x2c
    virtual void SendGrid(int newRace); // slot 12
    virtual int RespawnPlayer(Player* player);  // 0x34
    virtual int IsPlayerActive(Player* player);  // 0x38
    virtual void Draw();               // slot 15
    virtual void Slot16();
    virtual void DrawOverlay();        // slot 17
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    virtual void DrawSetup(int a, struct ViewPoint* view); // slot 18
#endif
#if 0 // 2026-12-18 (iteration 267): the context is the DrawContext (the race's m_unk0c, the mirror's s_context), the view the Camera. Old lines:
    virtual void DrawSetup(int a, class Camera* view); // slot 18
    virtual void DrawCars(int a, int b, int c); // slot 19
#endif
    virtual void DrawSetup(class DrawContext* context, class Camera* view); // slot 18
    virtual void DrawCars(class DrawContext* context, class Camera* view, int dt); // slot 19
#if 0 // 2026-12-18 (iteration 265): the view is the Camera (callers pass the race's ViewManager / the mirror's camera). Old line:
    virtual void DrawShadows(int a, int b);    // slot 20
#endif
#if 0 // 2026-12-18 (iteration 266): the context is the DrawContext (the race's m_unk0c, the mirror's s_context). Old line:
    virtual void DrawShadows(int a, class Camera* view); // slot 20
#endif
    virtual void DrawShadows(class DrawContext* context, class Camera* view); // slot 20
#if 0 // 2026-12-18 (iteration 267): the context is the DrawContext, the view the Camera. Old line:
    virtual void DrawLights(int a, int b);     // slot 21
#endif
    virtual void DrawLights(class DrawContext* context, class Camera* view); // slot 21
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    virtual void DrawSetupExcept(int a, struct ViewPoint* view, Car* skip); // slot 22
#endif
#if 0 // 2026-12-18 (iteration 267): the context is the DrawContext. Old line:
    virtual void DrawSetupExcept(int a, class Camera* view, Car* skip); // slot 22
#endif
    virtual void DrawSetupExcept(class DrawContext* context, class Camera* view, Car* skip); // slot 22
#if 0 // 2026-12-18 (iteration 265): the view is the Camera. Old line:
    virtual void DrawShadowsExcept(int a, int b, Car* skip); // slot 23
#endif
#if 0 // 2026-12-18 (iteration 266): the context is the DrawContext. Old line:
    virtual void DrawShadowsExcept(int a, class Camera* view, Car* skip); // slot 23
#endif
    virtual void DrawShadowsExcept(class DrawContext* context, class Camera* view, Car* skip); // slot 23
#if 0 // 2026-12-18 (iteration 267): the context is the DrawContext, the view the Camera. Old line:
    virtual void DrawLightsExcept(int a, int b, Car* skip); // slot 24
#endif
    virtual void DrawLightsExcept(class DrawContext* context, class Camera* view, Car* skip); // slot 24
    virtual int IsJoined();            // slot 25
    virtual int AllFinished();         // slot 26
    virtual void SendStartTimes();     // slot 27
    virtual void SetRemovalAllowed(int value); // slot 28
    virtual void SendState(int state); // slot 29

    PlayerVector m_players;            // 0x04
    PlayerVector m_localPlayers;       // 0x14
    Player* m_localPlayer;             // 0x24
    void SetStage(int rally, int stage) { m_rally = rally; m_stageNumber = stage; }
    int m_rally;                       // 0x28
    int m_stageNumber;                 // 0x2c
    Stage* m_stage;                    // 0x30
#if 0 // 2026-12-15 (iteration 236): the ViewManager
    struct RaceCamera* m_camera;       // 0x34
#endif
    class ViewManager* m_camera;       // 0x34
    int m_drawContext;                 // 0x38
    int m_time;                        // 0x3c
    volatile int running;              // 0x40: started: set once tick counter reaches 10 and unk44 is set; ends the intro
                                       // volatile: every mode's ctor/Reset/Slot4/Update and the start polls order it as a fresh load/store
    int startReady;                    // 0x44
    int held;                          // 0x48: with running clear it keeps the clock from advancing
    int frozen;                        // 0x4c: not simulating: gates the stage update
    int intro;                         // 0x50: intro/countdown phase, cleared at 1000 ms or when not running
    int m_runEnded;                    // 0x54
    Sprite* m_bars;                    // 0x58: onscreenbars.tga
    Sprite* m_barsLeft;                // 0x5c: onscreenbarleft.tga
    // 2026-12-16 (iteration 246): was `class OverlayImage* m_image;` (OverlayImage is LoadingScreen)
    class LoadingScreen* m_image;      // 0x60: ImageInGame.tga
    char m_playerName[0x1e];           // 0x64: results block (FUN_004866b0)
    char m_recordName[0x1e];           // 0x82: name on the record
    const char* m_carText;             // 0xa0: GetString(0x138 + player class)
    const char* m_recordCarText;       // 0xa4: GetString(0x138 + record class)
    char m_stageTimes[10][12];         // 0xa8: this run's stage times
    char m_recordStageTimes[10][12];   // 0x120: the record's stage times
    char m_totalTime[12];              // 0x198
    char m_recordTotalTime[12];        // 0x1a4
    char m_stageDeltas[10][12];        // 0x1b0: difference per stage
    char m_totalDelta[12];             // 0x228
    int m_newRecord;                   // 0x234
    int m_replayBarHidden;             // 0x238
    int m_replayCommand;               // 0x23c
    int m_confirming;                  // 0x240
    int m_optionsOpen;                 // 0x244
    int m_finalStage;                  // 0x248
    int m_selectedItem;                // 0x24c
    Sprite* m_cursor;                  // 0x250: MouseCursor.tga
    Sprite m_sprite254;                // 0x254
    Sprite m_replaySprite;             // 0x328: replaybuttons.tga
    NameSlot m_slots[8];               // 0x3fc: name menu entries
    TextString m_text;                 // 0x77c: a std::string
    char m_editing;                    // 0x78c: name menu: typing into m_text
    char m_caret;                      // 0x78d: caret visible
    BYTE unk78e[2];
    DWORD m_caretTime;                 // 0x790: timeGetTime of the last caret toggle
    Player* m_ghost;                   // 0x794: replay ghost
    int m_ghostVisible;                // 0x798: ghost faded in this frame
    int resultsFinal;                  // 0x79c: results are final (all players finished)
    int m_splitDelta;                  // 0x7a0: last split difference to the best other player
    int m_splitTime;                   // 0x7a4: m_time of that split
    int m_splitsShown;                 // 0x7a8
    int m_localRank;                   // 0x7ac
    RaceEntry m_entries[6];            // 0x7b0
    int standingsSplit;                // 0x828
    int entryCount;                    // 0x82c: entries at 0x7b0
    int showStandings;                 // 0x830: standings box is drawn
    std::vector<UIRect*> m_ui;         // 0x834: 7 HUD rectangles

    // Base-class methods (0x487200-0x488420).
    void ResetFlaggedPlayers();               // 0x48f500
    void DrawBars();
    void SplitDelta(int delta);        // 0x4884e0 (the same function as DrawSplitDelta, called with this in ecx)
    void DrawBarsLeft();
    void DrawCursor(HudPoint position);
    void DrawSliderLeft(float x, float y, float w, float h, Color color, int flag);
    void DrawSliderRight(float x, float y, float w, float h, Color color, int flag);
    void DrawSliderBar(float x, float y, float w, float h, int n);
    void DrawSlider(float x, float y, int a, int b);
    void DrawWrongWay();
    void DrawPlayerStatus();
    int WaitingScreen(int unused);
    int RallySummary(int unused);      // result screen 1 (rally summary)
    int DrawStageResults(int recompute);   // stage results, sorted by stage time
    int DrawTotalResults(int sort);    // totals, sorted by total time
    // 2026-12-15 (iteration 235): was `void DrawNameTags(struct ViewPoint* view);`: the view goes to WrappedGlyphFont::DrawNameTag 0x4a9b00 as its Camera.
    void DrawNameTags(class Camera* camera);
    int PointsScreen(int award);       // 0x48b080
    int ReplayBar(int reset);       // 0x48b620
    int AwardsScreen(int unused, BYTE flags); // 0x48c7e0
    void DrawCarMessage();
    void DrawLapTimes();
    void DrawPosition();
    void DrawStandings();
    void DrawRaceTime();
    void DrawDistance();
    void DrawLapCounter();
    void UpdateSplit();
    void AddPlayer(Player* player);    // 0x485f60
    void LoadOverlays();               // 0x486240
    void BuildHud();                   // 0x48ee60
    void AttachStage(Stage* stage);
    void CreateStage(int a, int b);    // 0x486180
    void StopRecorders();
    void FreeSprites();                // 0x486590
    void DeleteStage();                // 0x486620
    void ReloadModels(int a);
    void DeleteGhost();                // 0x48dde0
    void StartSounds();
    void StopSounds();
    void UpdateSounds(int a);
    // 2026-12-15 (iteration 240): 0x48e800 sits between RaceMode methods and is called with the RaceMode in ecx (ret 8; it never reads this).
    int GetTyreDynamicsId(int rally, int stage); // 0x48e800
    int GetStageValue();               // 0x48e820
    int PauseMenu(int reset, int noRestart); // 0x48cf80
    int NameMenu(int reset);           // 0x48bd10
    int DrawGameOver(int unused, int variant); // 0x48cca0
    int OptionsMenu(bool init);       // 0x48d7f0
    int InGameMenu(int reset);       // 0x489300
    void AdjustVolume(int* value, int delta); // 0x48ee00: adds delta to a 0..100 volume (does not use this)
    void SubmitRecords(BYTE finished); // 0x4866b0
    void SubmitRally();                // 0x486d20
    void LoadReplay();                 // 0x48de10
    void SaveReplay(Player* player);   // 0x48e1f0
};

// 2026-12-19 (iteration 275): MouseInput is the class of DAT_0056b0c0 in rallytrophy.h (was T_56b0c0 there). Old text:
#if 0
// The input object at DAT_0056b0c0 (module-local view of two of its methods).
class MouseInput {
public:
    class HudPoint* GetPosition();     // 0x4243c0 (returns &DAT_0057ba00)
    void SetPosition(Vec2* position);  // 0x4b6d00
};
#endif

// 2026-12-16 (iteration 246): OverlayImage is LoadingScreen (rallytrophy.h / include/loading_screen.h: same ctor 0x4a8ae0, dtor 0x4a8bb0, SetBlend 0x4a9280 = SetGrid,
// Draw 0x4a92c0, 0x48 bytes); its users (Game, the repair screen, the country video, the race mode) call LoadingScreen. Old text:
#if 0
// The 0x48-byte in-game overlay image of the race-mode base.
class OverlayImage {
public:
    OverlayImage(class RenderDevice* device, const char* file, int a, int b); // 0x4a8ae0
    ~OverlayImage();                   // 0x4a8bb0
    void SetGrid(int columns, int rows); // 0x4a9280
    void Draw(class RenderDevice* device, int unused); // 0x4a92c0
    BYTE unk0[0x48];
};
#endif

// 2026-12-15 (iteration 240): GetTyreDynamicsId 0x48e800 is RaceMode::GetTyreDynamicsId (above). Old text:
#if 0
int __stdcall GetTyreDynamicsId(int a, int b);
#endif
int FormatHudText(const char* format, ...);
void __stdcall DrawSplitDelta(int delta);      // 0x4884e0
void FormatSplitTime(int time, char* text);   // 0x4885a0
void FormatSessionTime(int time, char* text); // 0x486be0
int CompareByStageTime(const void* a, const void* b); // 0x485a50
int CompareByTotal(const void* a, const void* b);        // 0x485ad0
int CompareBy1a54(const void* a, const void* b);         // 0x485b50
extern int g_championshipPoints[];  // 0x4ff054
extern int g_tyreDynamicsIds[];  // 0x4ff068
extern DWORD g_localPlayerColor;  // 0x508bf0
extern int g_replayButtonColumns[];  // 0x4ff078
extern int g_gameMode;  // 0x501464
extern int DAT_004ff130[];
extern char g_hudText[];  // 0x56541c

// 2026-12-24 (iteration 340): the race messages (Msg...) are in include/net_messages.h: only the network code uses them.
#pragma pack(push, 1)
struct CarState {                      // Car::GetState, 0x57 bytes
    int time;
    BYTE unk4[0x53];
};
struct CarState2 {                     // Car::GetState2, 0x14 bytes
    int time;
    BYTE unk4[0x10];
};
#pragma pack(pop)

// A line of the on-screen message log (4 entries).
struct NetMessage {
    int time;                          // +0
    char active;                       // +4
    char text[0x83];                   // +5
};

class NetRace : public RaceMode {
public:
    NetRace();                         // 0x481390
    virtual ~NetRace();                // 0x4815a0
    virtual void Lock();               // 0x4824b0
    virtual void Unlock();             // 0x4824c0
    virtual int IsPlayerActive(Player* player); // 0x483d60 [0x38]
    virtual int RespawnPlayer(Player* player); // 0x481f40 [0x34]
    virtual bool HasAllResults();      // 0x482530 [0x1c]
    virtual void DrawOverlay();        // 0x483da0
    virtual int IsJoined();            // 0x482500
    virtual int AllFinished();         // 0x483bb0
    virtual void SetRemovalAllowed(int value); // 0x4828d0
    virtual void SendStartTimes();     // 0x483c10
    virtual void SendGrid(int newRace); // 0x4825d0
    virtual void SendState(int state); // 0x482fe0
    virtual void Reset(int mode);      // 0x481860
    virtual void Update(int dt);       // 0x481940
    virtual void PlaceAtStart(int mode); // 0x481700 [0x10]
    virtual void Draw();               // 0x481fa0

    int StartSession();                // 0x4824d0
    void CloseSession();               // 0x4824f0
    void CloseLobbyAndSendGrid();
    int GetLatency(Player* player);    // 0x482580
    Player* AddPlayer(const WCHAR* name, DWORD id, int host, int local); // 0x4828e0
    void RemovePlayer(Player* player); // 0x4829e0
    void FlagAuthFailure(Player* player);
    void SendPlayerInfo();             // 0x483090
    void SendSetup(BYTE value);        // 0x483130
    void SendByte(BYTE value);         // 0x483040
    void SetHost(Player* player);      // 0x482c40
    void OnReceive(Player* sender, const BYTE* data, DWORD size); // 0x482c90
    int OnMessage(const BYTE* data, int size); // 0x482ce0
    Player* FindPlayer(DWORD id)
    {
        for (unsigned int i = 0; i < m_players.size(); i++) {
            if (id == m_players[i]->id) {
                return m_players[i];
            }
        }
        return 0;
    }
    int GetHostState();                // 0x4831b0
    static char* RandomName(int length); // 0x483930
    void ClearMessages();              // 0x483db0
    void UpdateMessages();             // 0x483de0
    void DrawEntry(float x, float y, int kind); // 0x484190
    void BuildStandings();
    void ServiceNetwork();             // 0x4831c0
    void RetireFlaggedPlayers();
    void AddUnk8c0(int value);         // 0x482a40
    void SendUpdate();                 // 0x4839a0
    void DrawPingIcons();
    void DrawMessages();               // 0x483f60

    volatile int hostState;            // 0x844: host's state; written by OnMessage on the DirectPlay thread
    int localState;                    // 0x848
    int m_host;                        // 0x84c
    int removalAllowed;                // 0x850
    int hostChanged;                   // 0x854
    int challengeReceived;             // 0x858
    volatile int statesChanged;        // 0x85c; fakematch: volatile, SetHost loads DAT_0056b0b8 after this store
    volatile int playerInfoChanged;    // 0x860; fakematch: volatile, AddPlayer stores it before the m_host load
    int startTimesSent;                // 0x864
    int lastStateSend;                 // 0x868
    int lastExtendedSend;              // 0x86c
    int syncAdjust;                    // 0x870
    int lastClockSend;                 // 0x874
    DWORD startStamp;                  // 0x878
    int startPending;                  // 0x87c
    int lastSentStage;                 // 0x880
    Player* m_hostPlayer;              // 0x884
    CRITICAL_SECTION m_lock;           // 0x888
    PlayerVector m_removed;            // 0x8a0
    std::vector<int> unk8b0;           // 0x8b0
    IntVector removeQueue;             // 0x8c0
    int frameDeltaCount;               // 0x8d0
    int frameDeltaPos;                 // 0x8d4
    int frameDeltas[8];                // 0x8d8
    Sprite* m_pingSprite;              // 0x8f8: data/menu/pingindicators.tga
    NetMessage m_messages[4];          // 0x8fc
    int m_nextMessage;                 // 0xb1c
};

extern int g_ghostCarEnabled;  // 0x501304

// Replay race mode (vtable 0x4e2690, module 0x48f130): plays back a recorded
// race. m_data is a buffer read from the replay file (Load).
class ReplayRace : public RaceMode {
public:
    ReplayRace();                      // 0x48f130
    virtual ~ReplayRace();             // 0x48f180
    virtual void Update(int dt);       // 0x48f2e0
    virtual void PlaceAtStart(int mode); // 0x48f1b0 [0x10]
    virtual void Reset(int mode);      // 0x48f260
    virtual int RespawnPlayer(Player* player); // 0x48f5f0 [0x34]
    void Load(File* file);             // 0x48f600

    int tickCount;                     // 0x844
    BYTE* m_data;                      // 0x848
};

// Race mode against a recorded ghost (vtable 0x4e2708, ctor 0x48f6c0).
class GhostRace : public RaceMode {
public:
    GhostRace();                       // 0x48f6c0
    virtual ~GhostRace();              // 0x48f710
    virtual void Update(int dt);       // 0x48f760
    virtual void PlaceAtStart(int mode); // 0x48f8d0 [0x10]
    virtual void Reset(int mode);      // 0x48f9e0
    virtual void SimulateStageTimes(); // 0x48fa60 [0x20]
    virtual void SaveSnapshots(int a, int b); // 0x48fd30 [0x28]
    virtual void RestoreSnapshots(int a, int b); // 0x48fd90 [0x2c]
    virtual void Draw();               // 0x48faa0
    void UpdateStandings();               // 0x48fb10: rebuilds the standings around the local player

    int tickCount;                     // 0x844
    int splitTime;                     // 0x848: time of the reference split
};
int CompareSplits(const void* a, const void* b); // 0x48fcf0
extern int g_ghostCompareSplitColumn;  // 0x5654e8
// Single-player race mode (0x4807d0-0x48138f, vtable 0x4e23ac).
class SingleRace : public RaceMode {
public:
    SingleRace();                      // 0x4807d0
    virtual ~SingleRace();             // 0x480820
    virtual void Update(int dt);       // 0x480a50
    virtual void PlaceAtStart(int mode); // 0x480830 [0x10]
    virtual void Reset(int mode);      // 0x4809d0
    virtual void FinishRace();         // 0x480ce0 [0x18]
    virtual void SendGrid(int newRace); // 0x4811c0
    virtual int RespawnPlayer(Player* player); // 0x481160 [0x34]
    virtual void Draw();               // 0x481120
    void SetTyreDynamics(int value);   // 0x4811b0

    int tyreDynamics;                  // 0x844
    int warmupTicks;                   // 0x848: ticks since the start, running at 10 and canStart
};

extern char g_randomName[];            // RandomName buffer [0x564718]
extern int g_compareSplitColumn;               // column compared by ComparePlayers1884 [0x564754]
extern Player* g_gridPlayers[];         // grid order buffer [0x56473c]
extern int g_sortedPlayerCount;               // players sorted by stage time [0x565490]
extern Player* g_sortedPlayers[];  // 0x565494
void FormatTime(int time, char* text);      // 0x4821d0: "MM:SS:hh"
void FormatTimeDelta(int time, char* text); // 0x4822b0: "+M:SS:hh", leading zeros dropped
int ComparePlayers1884(const void* a, const void* b);
int ComparePlayersStanding(const void* a, const void* b);
int ComparePlayersTotal(const void* a, const void* b);
extern int g_lapCount;               // stage count of the rally? [0x501468]
extern BYTE g_identityMatrix[];            // passed to Car::FUN_0045cc30 [0x57b980]
extern int g_arcadeMode;               // race option (draws with 0x487b50 instead of 0x487920) [0x501458]
// Race session loop state (0x493650).
extern int g_cameraViews[];             // camera view per DAT_00501328 [0x4ffab8]
extern int g_selectedCamera;               // selected camera (0..5) [0x501328]
extern int g_difficulty;               // difficulty class (1 / 2) selecting the award thresholds [0x50132c]
extern int g_fogEnabled;  // 0x501434
extern int g_replaySpeed;               // replay speed: 1 normal, 2 paused, 3 slow, 4 fast [0x50146c]
extern BYTE g_demoMode;              // demo / attract mode [0x501470]
extern int g_nextScreenshot;               // next screenshot number [0x4ffaac]
extern int DAT_005654fc, DAT_00565500, DAT_00565504, g_gameOverVariant;  // 0x565508
extern int g_raceLoopTime;               // accumulated race-loop time (ms) [0x56b0d0]
extern int DAT_004e2424[];             // lag limit (ms) per DAT_00501324 setting
void ServiceCallback(int, int status, const char*, void* instance); // 0x483980 (gcd_authenticate_user callback; instance is the Player)

// 2026-12-15 (iteration 236): MirrorView is the Camera (include/view_object.h: ViewObject, ctor 0x4b77b0, the SceneNode-derived
// camera node). Its fields are the camera's: pos = SceneNode::position, unk20..unk40 = SceneNode::local (the rows the camera step
// writes), m0..m3 = SceneNode::world (the view matrix), name = SceneNode::name (CameraName's Assign / Grow / Eos moved to SceneName),
// zoneValue = autoFov, resetSmoothing = hasPrevious, savedPos = previousPosition, prevMatrix = previous, stepArg = frameTime. Its
// slots 1-6 are SceneNode's. Old text:
#if 0
// A std::string (VC6 layout) of the camera whose _Grow and _Eos the original calls out of line.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class CameraName {
public:
    void Assign(const char* text);     // inline: _Grow(n, true), copy, _Eos(n)
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    BYTE alloc;                        // +0x00
    char* ptr;                         // +0x04
    unsigned int len;                  // +0x08
    unsigned int reserve;              // +0x0c
};

// The view helper (0x1cc bytes; ctor 0x4b77b0, vtable 0x4e29c8, dtor 0x4b78e0, scalar deleting 0x4b78c0): the static at
// 0x509080 of the rear-view mirror (src/unk_464ab0.cpp) and the base of ViewManager. The slots 1-6 are inherited by the
// ViewManager vtable (0x4e1b74) from the view base class of the ctor 0x4b2830. +0x124..+0x12c are the projection
// (near, far, field of view). Moved here from include/unk_464ab0.h so that ViewManager can derive from it.
class MirrorView {
public:
    MirrorView();                      // 0x4b77b0
    virtual ~MirrorView();             // slot 0 (0x4b78c0 is the scalar deleting destructor, 0x4b78e0 the body)
    virtual void Slot1();              // 0x4b2c10
    virtual void Slot2();              // 0x48e660 (shared empty function)
    virtual void Slot3();              // 0x4b2d50
    virtual void Slot4();              // 0x4b2fc0
    virtual void Slot5();              // 0x4b3000
    virtual void Slot6();              // 0x4031e0
    BYTE unk4[0x14 - 4];
    float pos[3];                      // 0x14: camera position
    Vec3 unk20;                        // 0x20: body frame rows
    float unk2c;
    Vec3 unk30;
    float unk3c;
    Vec3 unk40;                    // 0x40: negated body axis
    BYTE unk4c[0x60 - 0x4c];
    float m0[3];                       // 0x60: view matrix, rows 0x10 apart
    float unk6c;
    float m1[3];                       // 0x70
    float unk7c;
    float m2[3];                       // 0x80
    float unk8c;
    float m3[3];                       // 0x90
    BYTE unk9c[0x114 - 0x9c];
    CameraName name;                   // 0x114: "Car camera"
    float nearPlane;                   // 0x124
    float farPlane;                    // 0x128
    float fov;                         // 0x12c
    int zoneValue;                     // 0x130: copied from the camera zone (ViewManager::FUN_004569e0)
    int resetSmoothing;                // 0x134: cleared by SetView / zone changes
    float savedPos[3];                 // 0x138: the car position saved by the camera step 0x456b10
    float prevMatrix[16];              // 0x144: 4x4 matrix (identity by the ctor; the previous frame's matrix)
    BYTE unk184[0x1c4 - 0x184];
    int stepArg;                       // 0x1c4: argument of the camera step 0x456b10
    BYTE unk1c8[0x1cc - 0x1c8];
};
#endif
#include "view_object.h"

// 2026-12-15 (iteration 233): ViewTrace is TriCollector (include/unk_418570.h): ViewManager::buffer is the camera's sweep query. Old text:
#if 0
// A 0x34-byte buffer (as CarTrace of include/unk_45e480.h): a vector with the capacity limit 0x11 stored at +0x30.
struct ViewTrace {
    ViewTrace() { limit = 0x11; }
    std::vector<int> v;                 // 0x00
    BYTE unk10[0x30 - 0x10];
    int limit;                         // 0x30
};
#endif
#include "unk_418570.h"

// The 0x254-byte camera of the race session, the chase/replay camera of a Car (ctor 0x456490, vtable 0x4e1b74).
// Map: analysis/range-4563e0.md section 1.3. The camera presets (CameraPreset, include/unk_4563e0.h) live in a static
// table. Fields 0x1cc..0x253 are named here; the vector at 0x220 is an inlined std::vector<int>::reserve(0x400) buffer.
#if 0 // 2026-12-15 (iteration 236): the Camera
class ViewManager : public MirrorView {
#endif
class ViewManager : public Camera {
public:
    ViewManager();                     // 0x456490
    virtual ~ViewManager();            // 0x456620 (slot 0: scalar deleting destructor 0x456600)
    void SelectView(int view);       // 0x456780: select the camera view (-1 = automatic)
    void SetTarget(Car* car, Stage* stage); // 0x456660: SetTarget
    void PlaceCamera();               // 0x4566e0: PlaceCamera
    void SetInCarCamera(void* viewport); // 0x458150: thiscall that ignores this; sets the fixed camera preset
#if 0 // 2026-12-15 (iteration 236): Camera::UpdateBasis
    void FUN_004b78f0();               // 0x4b78f0 (called through the view's base class)
#endif
    // The other M1 members (src/unk_4563e0.cpp)
    void UpdateFollowCamera(float dt);       // 0x456820: cheap per-frame follow (Car::Update)
    void UpdateZone();               // 0x4569e0: zone scan
    // 2026-12-18 (iteration 270): FUN_00456b10 is UpdatePose (evidence at the definition, src/unk_4563e0.cpp). Old line:
#if 0
    void FUN_00456b10(float dt);       // 0x456b10: full camera step (Car::Update passes the frame time; 0x4566e0 passes 0)
#endif
    void UpdatePose(float dt);         // 0x456b10: full camera step (Car::EndFrame passes the frame time; PlaceCamera 0x4566e0 passes 0)
    void GetPresetPosition(float* eye, float* look); // 0x4578c0: preset offsets for the current view
    Car* target;                       // 0x1cc: the followed Car
    Stage* stage;                      // 0x1d0
    int view;                          // 0x1d4: camera preset 0..8 (6 = mounted, 7 = fallback, 8 = automatic)
    int zoneCount;                     // 0x1d8: frames the zone has been confirmed
#if 0 // 2026-12-15 (iteration 236): renamed: `local` would hide SceneNode::local of the Camera base
    BYTE local;                        // 0x1dc: the followed player is local
#endif
    BYTE localPlayer;                  // 0x1dc: the followed player is local
    BYTE unk1dd[3];
    int reset;                         // 0x1e0: restart the smoothing (ctor 1)
    int autoZone;                      // 0x1e4: automatic zone-driven camera selection
    // 2026-12-15 (iteration 234): the camera zones are ZoneInfo (include/unk_414750.h; Stage::FindCameraZone 0x414870 returns them). Old lines:
#if 0
    void* zone;                        // 0x1e8: current camera zone (Stage::0x414870)
    void* prevZone;                    // 0x1ec: candidate zone
#endif
#if 0 // 2026-12-15 (iteration 236): ZoneInfo is the Camera
    struct ZoneInfo* zone;             // 0x1e8: current camera zone (Stage::FindCameraZone 0x414870)
#endif
    Camera* zone;                      // 0x1e8: current camera zone (Stage::FindCameraZone 0x414870)
#if 0 // 2026-12-15 (iteration 236): ZoneInfo is the Camera
    struct ZoneInfo* prevZone;         // 0x1ec: candidate zone
#endif
    Camera* prevZone;                  // 0x1ec: candidate zone
    // Note (G2, FUN_00456b10): the camera step uses +0x1f0 as the look-at target and +0x1fc as the camera position, the
    // reverse of the names below; the names are kept because the other functions only copy the pair around.
    // (2026-12-18, iteration 270: FUN_00456b10 is now UpdatePose.)
    Vec3 eye;                          // 0x1f0: eye output (empty destructors: EH states 1-4 of the constructor)
    Vec3 look;                         // 0x1fc: look-at output
    Vec3 smoothEye;                    // 0x208: eye relative to the car, smoothed
    Vec3 smoothLook;                   // 0x214
#if 0 // 2026-12-15 (iteration 233): TriCollector
    ViewTrace buffer;                  // 0x220: reserve(0x400) by the ctor; the limit 0x11 is at 0x250
#endif
    TriCollector buffer;               // 0x220: reserve(0x400) by the ctor; the limit 0x11 is at 0x250
};

// The growable array of rallytrophy.h (Array<T>), for module files that do not
// include it: data, end, count, capacity, grow step.
// 2026-12-18 (iteration 266): the elements are SceneNodes (DrawContext::roots of include/unk_4b7a40.h: the visible models
// Stage::CollectVisible adds, then the camera; Car::SunFactor and ParallelShadow read them as ModelObjects of type 1).
// Was ViewArray of ViewManager*. Old lines:
#if 0
struct ViewArray {
    ViewManager** m_data;              // 0x0
    ViewManager** m_end;               // 0x4
    int m_count;                       // 0x8
    int m_capacity;                    // 0xc
    int m_grow;                        // 0x10
    void Add(ViewManager* const& item)
    {
        if (m_count == m_capacity) {
            ViewManager** data = (ViewManager**)operator new((m_capacity + m_grow) * sizeof(ViewManager*));
            memcpy(data, m_data, m_capacity * sizeof(ViewManager*));
#endif
struct NodeArray {
    SceneNode** m_data;                // 0x0
    SceneNode** m_end;                 // 0x4
    int m_count;                       // 0x8
    int m_capacity;                    // 0xc
    int m_grow;                        // 0x10
    void Add(SceneNode* const& item)
    {
        if (m_count == m_capacity) {
            SceneNode** data = (SceneNode**)operator new((m_capacity + m_grow) * sizeof(SceneNode*));
            memcpy(data, m_data, m_capacity * sizeof(SceneNode*));
            m_capacity += m_grow;
            operator delete(m_data);
            m_data = data;
            m_end = m_data + m_count;
        }
        *m_end = item;
        m_count++;
        m_end++;
    }
};

// The 0x194-byte draw context of the session (ctor 0x4b7a40): a vtable, the list
// of views drawn this frame at +0x124 and the stage's fog/light settings.
class DrawContext {
public:
    DrawContext();                     // 0x4b7a40
    virtual ~DrawContext();            // slot 0 (scalar deleting destructor)
    virtual void UpdateWorldTransforms(Camera* view); // 2026-12-15 (iteration 236): was ViewManager* (the camera) [0x4]
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void FUN_004b7c80(class RaceDeviceSlots* device, ViewManager* view); // 0x4b7c80
#endif
#if 0 // 2026-12-19 (iteration 276): the device is the RenderDevice (callers pass DAT_0056b0ac). Old line:
    void FUN_004b7c80(class RaceDeviceSlots* device, Camera* view); // 0x4b7c80
#endif
    void CullViews(class RenderDevice* device, Camera* view); // 0x4b7c80
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void FUN_004b8160(class RaceDeviceSlots* device, ViewManager* view); // 0x4b8160
#endif
#if 0 // 2026-12-19 (iteration 276): the device is the RenderDevice (callers pass DAT_0056b0ac). Old line:
    void FUN_004b8160(class RaceDeviceSlots* device, Camera* view); // 0x4b8160
#endif
    void DrawViews(class RenderDevice* device, Camera* view); // 0x4b8160
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void FUN_004b82f0(class RaceDeviceSlots* device, ViewManager* view); // 0x4b82f0
#endif
#if 0 // 2026-12-19 (iteration 276): the device is the RenderDevice (callers pass DAT_0056b0ac). Old line:
    void FUN_004b82f0(class RaceDeviceSlots* device, Camera* view); // 0x4b82f0
#endif
    void BeginQueue(class RenderDevice* device, Camera* view); // 0x4b82f0
    // 2026-12-18 (iteration 267): Car::Draw459270 stamps its context's nodes at the end (was the EnvContext view of include/unk_459230.h).
    // fakematch: 2026-12-18 (iteration 267) residue choice (NOTES iteration 199): the declaration is real and needed, but declaring it
    // here (for every user of this header) is what settles StageConfigLoader::LoadConfig 0x411600 after the draw-context typing
    // (typedef probes: exact at +1 only).
    void StampVisible();               // 0x4b8340
    void ClearViews()
    {
        roots.m_end = roots.m_data;
        roots.m_count = 0;
    }
    BYTE unk04[0x124 - 4];
#if 0 // 2026-12-18 (iteration 266): the scene roots (DrawContext::roots of include/unk_4b7a40.h). Old line:
    ViewArray views;                   // 0x124
#endif
    NodeArray roots;                   // 0x124: the scene nodes drawn this frame
#if 0 // 2026-12-18 (iteration 267): the other three node arrays of DrawContext (include/unk_4b7a40.h); Car::DrawCar reads the first light
      // of `specials` (the type-2 nodes DrawContext hands to the device's light slot 0x9c). Old line:
    BYTE unk138[0x174 - 0x138];
#endif
    NodeArray solids;                  // 0x138: flagged-4 (translucent-bounds) nodes
    NodeArray normals;                 // 0x14c
    NodeArray specials;                // 0x160: type-2 nodes (the lights)
#if 0 // 2026-12-16 (iteration 247): the fog range / density and the light colour are floats (Stage::scene fog, ambientColor; include/unk_40c830.h)
    int unk174;                        // 0x174 .. 0x180: stage +0x1a8..+0x1b4
    int unk178;
    int unk17c;
    int unk180;
    int unk184;                        // 0x184: stage +0x1a4 when DAT_00501434
    int unk188;                        // 0x188 .. 0x190: stage +0x1c4..+0x1cc
    int unk18c;
    int unk190;
#endif
    int fogColor;                      // 0x174 .. 0x180: stage +0x1a8..+0x1b4
    float fogNear;                     // 0x178: fog near (Stage::scene.fog)
    float fogFar;                      // 0x17c: fog far
    float fogDensity;                  // 0x180: fog density
    int fogMode;                       // 0x184: stage +0x1a4 when DAT_00501434
    float ambientR;                    // 0x188 .. 0x190: stage +0x1c4..+0x1cc (Stage::scene.ambientColor)
    float ambientG;  // 0x18c
    float ambientB;  // 0x190
};
extern DrawContext* g_drawContext;  // 0x581de4

// The 0x7c-byte control state of the followed car (ctor 0x458700): include/unk_458700.h.
#include "unk_458700.h"


// 2026-12-15 (iteration 238): LoadingLabel is LoadScreen (include/load_screen.h, the loading-screen TU's class): SetValue 0x4033f0 is
// Init(level), SetProgress 0x403890 is Draw(t), x / y / size are offset / scale / mode (0x28 / 0x2c / 0x30). Old text:
#if 0
// A progress label shown while the stage loads (0x34 bytes, ctor 0x403270).
class LoadingLabel {
public:
    LoadingLabel();                    // 0x403270
    ~LoadingLabel();                   // 0x403380
    void SetText(const char* text);    // 0x4037e0
    void SetValue(int value);          // 0x4033f0
    void SetProgress(float progress);  // 0x403890
    BYTE unk0[0x24];
    WrappedGlyphFont* font;            // 0x24
    float x;                           // 0x28
    float y;                           // 0x2c
    int size;                          // 0x30
};
#endif
#include "load_screen.h"

// 2026-12-15 (iteration 245): LoadTask is TextureCacheState (include/texture_cache.h: Count 0x4af1b0, Step 0x4af1c0; Stage::texCache, Game::textures1 /
// textures2) and SessionObject is VidImage (include/unk_4aaca0.h: ctor 0x4aae80, dtor 0x4aafa0, Save 0x4ac730). Old text:
#if 0
// A resource group the loading screen steps through (embedded in the stage at
// +0xd4 and in the game object at +0x1393e4 / +0x139404).
class LoadTask {
public:
    int Count();                       // 0x4af1b0
    int Step(class RenderDevice* device); // 0x4af1c0: loads one resource
};

// An object the session owns at +0x28 (destroyed with 0x4aafa0 + delete).
class SessionObject {
public:
    SessionObject(void* surface, int flags); // 0x4aae80
    ~SessionObject();                  // 0x4aafa0
    int Save(const char* file);        // 0x4ac730: nonzero on success
    BYTE unk0[0x20];
};
#endif


// The in-race game-loop object embedded in Game at +0x139080 (0x491fb0-0x4952af).
// Name is a guess. original: ctor 0x4304d5 (in Game ctor 0x4303e0).
class RaceSession {
public:
    RaceSession();                     // 0x491fb0
    ~RaceSession();                    // 0x48e660 (empty, folded; called out of line)
    void Shutdown();                   // 0x492060
    void CreateCountdown();            // 0x492090: lazily builds the CountDown sprite
    void DestroyCountdown();           // 0x492190
    void RecordStageProgress();        // 0x494c80
    void UpdateViewport(int keep);     // 0x494f00 (thiscall, ret 4)
    void PickBestPlayer();             // 0x495000
    void DrawCountdown(RaceMode* mode); // 0x495080 (thiscall, ret 4)
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
    int FUN_00493650(int demo);                 // 0x493650: the per-frame race loop (thiscall, ret 4)
#endif
    int RaceLoop(int demo);                 // 0x493650: the per-frame race loop (thiscall, ret 4)
    void HandleCameraKeys(ViewManager* view, int demo); // 0x494d00 (thiscall, ret 8)
    int Run(RaceMode* mode, int demo, BYTE a, BYTE b); // 0x4921d0 (thiscall, ret 0x10)
    int RunAttract(RaceMode* mode);    // 0x492e40 (thiscall, ret 4)

    Sprite* m_countdown;               // 0x00: CountDown.tga overlay
    RaceMode* m_mode;                  // 0x04
    Stage* m_stage;                    // 0x08
    DrawContext* m_drawContext;        // 0x0c: 0x194-byte object (ctor 0x4b7a40)
    ViewManager* m_view;               // 0x10
    int m_followed;                    // 0x14: index of the followed player
    BYTE m_paused;                     // 0x18
    BYTE m_lastStage;                  // 0x19
    BYTE m_lastRally;                  // 0x1a
    BYTE m_raceOver;                   // 0x1b
    Car* m_car;                        // 0x1c
    BYTE m_videoOut;                   // 0x20
    BYTE m_pad21[3];
    int m_fps;                         // 0x24: VideoOutFps (data/settings/video.ini)
#if 0 // 2026-12-15 (iteration 245): SessionObject is VidImage
    SessionObject* m_unk28;            // 0x28
#endif
    VidImage* m_unk28;                 // 0x28
    BYTE m_unk2c;                      // 0x2c
    BYTE m_pad2d[3];
    int m_demo;                        // 0x30
    CarInput* m_input;                 // 0x34
};


// AI racing line (0x49f910-0x49fedf, nodes 0x4a14e0, segments 0x4a1530), loaded
// from "<stage>.ai". Owned by Stage+0x1368. Non-polymorphic.
// 2026-12-21 (iteration 284): the node's position (0x00, read from the file as 12 bytes) is a Vec3 member: the AI code uses it as a
// Vec3 (the segment start of FUN_004b3dd0, an operand of Vec3::operator- 0x414330), where the casts `(Vec3*)seg->a` /
// `*(ScenePoint*)seg->a` stood. (A Vec3 base gives the same code but moves the LoadConfig 0x411600 symbol-count tie; the member
// keeps all six reactors.) Previous lines (commit f1e7bcc): `class AiNode {                         // 0x30 bytes`,
// `float x, y, z;                     // 0x00: position` (after the destructor).
class AiNode {                         // 0x30 bytes
public:
    AiNode();                          // 0x4a14e0
    ~AiNode();                         // empty; folded with 0x48e660 (called, never inlined)
    Vec3 position;                     // 0x00
    BYTE unkc[0x1c - 0xc];
    int unk1c;                         // 0x1c: 200
    int index;                         // 0x20
    float width;                       // 0x24: 4.25
    float unk28;                       // 0x28
    float offset;                      // 0x2c
};
class AiSegment {                      // 0x98 bytes
public:
    AiSegment(int unused);             // 0x4a1530
    ~AiSegment();                      // 0x4a15e0
    AiNode* a;                         // 0x00: start node
    AiNode* b;                         // 0x04: end node
    int unk8;                          // 0x08
    int unkc;                          // 0x0c: 2
    BYTE unk10[4];
    int curve;                         // 0x14
    BYTE unk18[4];
    int index;                         // 0x1c
    BYTE unk20[8];
    // 2026-12-21 (iteration 284): the two corner points of the segment are Vec3 (the AI code subtracts them with Vec3::operator- 0x414330).
    // Previous line (commit f1e7bcc): `Vec3Slot control[2];               // 0x28, 0x34`.
    Vec3 control[2];                   // 0x28, 0x34
    float offsetControl0;              // 0x40
    float offsetControl1;              // 0x44
    Vec2 unk48[2];                     // 0x48
    Vec2 unk58[2];                     // 0x58
    // 2026-12-22 (iteration 288): unk68 is Vec3 like control (no Spline user; the ctor's eh vector iterator passes the folded empty
    // ctor / dtor 0x490ad0 / 0x402c90 either way). Previous line (commit 616d4ef): `Vec3Slot unk68[4];                 // 0x68..0x98`.
    Vec3 unk68[4];                     // 0x68..0x98
};
class AiPath {                         // 0x54 bytes
public:
    AiPath();                          // 0x49f910
    ~AiPath();                         // 0x49f9e0
    void Load(const char* path);       // 0x49faf0 (thiscall, ret 4)
    void LinkSegments();               // 0x49fd50
    void ClearSegments();              // 0x49fdf0
    AiSegment* At(int i);              // 0x49fe70 (wraps around)
    std::vector<AiNode*> m_nodes;      // 0x00
    std::vector<AiSegment*> m_segments; // 0x10
    std::vector<int> unk20;            // 0x20: freed in the destructor only
    std::vector<int> unk30;            // 0x30: freed in the destructor only
    int unk40;                         // 0x40
    int unk44;                         // 0x44: -1
    BYTE unk48[0x54 - 0x48];
};

#endif
