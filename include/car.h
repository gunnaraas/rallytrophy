// Car: the complete layout of the object (0x1f30c bytes), as the constructor 0x45e480 and the destructor 0x461a40 see
// it, and the small records it holds. Members stand in construction order; each member with a destructor must stay as
// it is for the unwind tables to match. The offset checks at the end guard the layout.
// History: analysis/history/headers.md
#ifndef CAR_H
#define CAR_H

#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "drivetrain.h"
#include "spring_follower.h"
#include "wheel_spray.h"
#include "exhaust_smoke.h"
#include "car_tyre_smoke.h"
#include "car_debris.h"
#include "skid_marks.h"
#include "car_light.h"
#include "car_snapshot.h"
#include "rec_pool.h"
#include "car_body.h"
#include "model_triangle_cache.h"
#include "wheel.h"
#include "car_sounds.h"
#include "light.h"
#include "texture_cache.h"
#include "mesh_set.h"
#include <stddef.h>


// A speech of the co-driver that waits to be spoken (Car+0x1f24c, eight of them). ResetState clears its id.
struct QueuedSpeech {
    int id;                            // 0x00: queued speech id (0 = free)
    int aux;                           // 0x04: second QueueSpeech argument
    int timeout;                       // 0x08: race time until which it may still be spoken
};

// The car owns these objects through pointers and deletes them virtually: the car body (0x24, 0x284 bytes,
// constructor 0x41bab0), the drive light (0x1f18, SpotLight, 0x178 bytes, constructor 0x4ba5a0), the shadow renderer
// (0x20ec, ParallelShadow, 0x330 bytes, constructor 0x4703c0) and the cube map texture (0x1bce4).
// Model parts (wipers, interior, steering wheel, indicators, tire shadows, crash parts, window and glow sprites) are
// ModelObject (include/model_object.h): 0x12c bytes, constructor 0x4a6910(partName), vtable 0x4e2930.

#include "list.h"

// A sprite (0xd4 bytes) of the three material lists. The scalar deleting destructor 0x462330 destroys it.
class MaterialSprite : public Sprite {
public:
    MaterialSprite() {}
};

// A ModelObject holds: bits = SceneNode::id (0x08), pivot position (0x14), local matrix (0x20), name = the
// SceneNode::name pointer (0x118), meshes (0x124). FirstMesh 0x4649b0 is a ModelObject member.

// ModelFile is the loaded .bmf model of a car part, a local of the constructor (0x80 bytes, constructor 0x4af950,
// destructor 0x4afe20): the part list is at +0x28, the owned objects at +0x48.
class ModelFile;                       // include/model_file.h

// A detail level of a car (Car::detailLevel), not a class of cars: one row (12 bytes) of the table at 0x4fb0f8.
struct CarDetailLevel {
    int textureDetail;                 // 0x00
    BYTE useBodyLod;                   // 0x04
    BYTE useTyreLod;                   // 0x05
    BYTE hasInterior;                  // 0x06
    BYTE shadowBodyLod;                // 0x07
    int shadowSize;                    // 0x08
};
extern CarDetailLevel g_carDetailLevels[]; // one row per detail level of a car [0x4fb0f8]
extern int g_carsCreated;                  // number of cars created so far; 1 << n marks the parts of a car [0x508f60]

// The caches at Car+0xfa0 (ModelCacheState, 0x3c bytes, constructor 0x4ade40, destructor 0x4ade80) and Car+0xfa4
// (TextureCacheState, 0x20 bytes, constructor 0x4aee00, destructor 0x4aee20, SetDetail 0x4aeec0, Load 0x4aef30) hold
// shared models and textures. The car borrows them from the game or owns them (Car+0xfa8 != 0). Stage uses
// TextureCacheState too.
#include "model_cache.h"

// The replay and ghost recorder at Car+0x1bed0 (0x2c bytes) is a RecPool: constructor 0x401270, destructor 0x4012d0.

// One of the four windows of a car (Car+0x1bcf0, 0x10 bytes).
struct CarWindow {
    CarWindow()
    {
        target = 0;
        intact = 0;
        damaged = 0;
        broken = 0;
    }
    Texture** target;                  // 0x00: the material's texture slot
    Texture* intact;                   // 0x04
    Texture* damaged;                  // 0x08
    BYTE broken;                       // 0x0c
    BYTE unkd[3];
};

// One light of a car (0x1c bytes; 12 per car in five arrays at Car+0x1bd40): constructor 0x464a70, empty destructor
// (0x402c90). `damage` is MeshModel::Find(light position) (0x4b9790); UpdateLights breaks the light when it is above
// 0.3 (a rear lamp breaks only with its brake lamp). `target` is the texture slot of the lamp's material: it holds
// `intact`, and `damaged` once the light is broken. Only the first record of each front side and the two brake records
// have a damaged texture.
struct LightRec {
    LightRec()                         // 0x464a70
    {
        light = 0;
        broken = 0;
        damage = 0;
        target = 0;
        intact = 0;
        unk14 = 0;
        damaged = 0;
    }
    ~LightRec() {}
    CarLight* light;                   // 0x00: the glow sprite (deleted by ~Car)
    BYTE broken;                       // 0x04: set when the light is broken
    float* damage;                     // 0x08: the damage value of the body mesh nearest the light
    Texture** target;                  // 0x0c: the texture slot of the lamp's material
    Texture* intact;                   // 0x10: the texture while intact
    // Only cleared, never read.
    int unk14;                         // 0x14
    Texture* damaged;                  // 0x18: the texture when broken
};

// PaceNoteQueue, the pace note pictures on the screen (Car+0x1f160, 0xa8 bytes; constructor 0x40b4e0, push 0x40b580,
// draw 0x40b600, destructor 0x4649f0).
#include "pace_note_queue.h"

// The glow parameters of one kind of light, from car.ini {Front,Rear,Brake,Reverse}Flare{Radius,Sharpness,AlphaMin}.
struct FlareParams {
    float radius;                      // 0x00
    float exponent;                    // 0x04
    float bias;                        // 0x08
};

// The suspension of one wheel (Car+0xce8 + n*0x34).
struct CarSpring {
    // Car::PlaceAt must read `suspMin` twice through this accessor for the match.
    float MinLength() const { return suspMin; }
    // Car::ApplySuspensionForces and CarInput::Update must read `length` through this accessor for the match.
    float Length() const { return length; }
    // fakematch: 2026-12-28: setters for Car::Car and SetSuspensionPreset; with plain stores both functions differ.
    // In Car::Car the arguments of the last four are loaded with fld/fstp, right to left, as for an inline function.
    void SetRest(float value) { rest = value; }
    void SetSpringConst(float value) { springConst = value; }
    void SetTravel(float restLength, float minimum, float maximum) { rest = restLength; suspMin = minimum; suspMax = maximum; }
    void SetBumper(float length, float stiffness) { limit = length; bumperConst = stiffness; }
    void SetDamping(float bumpValue, float reboundValue) { bump = bumpValue; rebound = reboundValue; }
    Vec3 anchor;                       // 0x00: attachment point of the spring on the body
    float springConst;                 // 0x0c: frontConst/rearConst[suspensionSetup]
    float bump;                        // 0x10: frontBump/rearBump[suspensionSetup]
    float rebound;                     // 0x14: frontRebound/rearRebound[suspensionSetup]
    float rest;                        // 0x18: frontRest/rearRest[suspensionSetup]
    float suspMin;                     // 0x1c
    float suspMax;                     // 0x20
    float length;                      // 0x24: distance from the top of the travel (large = extended)
    float vel;                         // 0x28: its rate of change
    // 0x2c: the length of the bump stop, frontBumperLength or rearBumperLength (SetBumper). ApplySuspensionForces and
    // CarInput::Update compare its bits as an int (limitBits).
    union {
        float limit;
        int limitBits;
    };
    float bumperConst;                 // 0x30: stiffness of the bump stop (frontBumperConst/rearBumperConst)
};

// One contact of the car in this step. Car::AddContact (0x459890) adds it; Car::ProcessContacts (0x459910) fills in the
// factors and turns it into dents and damage.
struct DamageContact {
    float strength;                    // 0x00
    Vec3 pos;                          // 0x04: local point
    Vec3 dir;                          // 0x10
    float amount;                      // 0x1c: factor 0..1
    float innerRadius;                 // 0x20: factor * 0.2
    float outerRadius;                 // 0x24: factor * 0.7 + 0.1
};

class Car {
public:
    // a = the game's texture cache (Game::textures1 for the local player, textures2 for the others), or 0 for caches
    // of its own (the ghost car). b = car model number (data/cars/car_<b>/). c = detail level (row 0 to 4 of
    // g_carDetailLevels). d = reflection detail. e = 0 for the ghost car (LoadTextures then gives the damaged window
    // texture opacityBias). f = effect detail. g = flags: bit 0 the local player's car, bit 1 no shadow and no damaged
    // light or window textures, bit 2 no sounds.
    Car(TextureCacheState* a, int b, int c, int d, int e, int f, unsigned int g); // 0x45e480
    ~Car();                            // 0x461a40
    void ResetMessage()                // 0x464a50
    {
        messageId = 0;
        messageTime = -60000;
    }

    // Methods defined in src/car.cpp.
    void LoadCarIni(const char* path, unsigned int checksum);    // 0x462350
    void LoadTiresIni(const char* path, unsigned int checksum);  // 0x4634e0
    void LoadTextures(const std::string& dir);                   // 0x463940
    void SetLightIntensity(float level);                         // 0x4644b0
    void CountHit() { bodyHits++; }
    void AttachStage(Stage* stage, int b);                       // 0x464530
    void ResetControls();                                        // 0x464680
    void AttachLights();                                         // 0x4646c0
    // Methods implemented elsewhere that the destructor and the constructor call.
    void ReleaseSounds();                                        // 0x466fe0
    void InitSounds(const std::string& dir);                     // 0x4666a0
    void LoadWipers(const std::string& dir);                   // 0x455ec0
    void LoadRainDrops(const std::string& dir);                   // 0x4560a0
    void LoadTyreDynamics(int value);                                // 0x465e90
    void SetGearingPreset(int value);                                // 0x466500
    void SetSuspensionPreset(int value);                                // 0x466520
    void SetBalancePreset(int value);                                // 0x466590
    void SetSteeringPreset(int value);                                // 0x466610
    void EmptyStub();                                         // empty; folded at 0x48e660
    void RepairAll();                                         // 0x45a850
    // Defined in src/car.cpp and the other src/car_*.cpp files.
    void ResetState();
    void SetBrake(float a);
    // CarInput::Update, AIDriver::SetCarPedals and RecPool's playback (0x4013c0) must set the throttle and the
    // handbrake through these setters for the match.
    void SetThrottle(float value) { throttle = value; }
    void SetHandbrake(float value) { handbrake = value; }
    // fakematch: 2026-12-25: a setter for CarInput::Update only; the other writers of this pair are exact either way.
    void SetSteering(float value) { steerAnalog = value; analog = 1; }
    // fakematch: 2026-12-28: a setter for RecPool's playback only; a plain assignment differs in 11 bytes there.
    void SetShiftProgress(float value) { shiftProgress = value; }
    void SetReplayMode(int mode);
    void ClearDirt();
    void RespawnAtIndex(int index);
    void GetState(struct CarStatePacket* state); // 0x465570
    void GetWear(struct CarWearPacket* state); // 0x465c40
    void BeginFrame(void* camera, int time, int dt);
    void Update(int dt);
    int CollideWithCar(Car* other);
    void ApplyCarCollisions();
    void EndFrame();
    void RespawnAtResetPoint(int mode);
    // 1 = the look of a ghost car (all materials see-through), 0 = the saved materials again.
    void SetTransparent(int mode);
    void SetBodyAlpha(float fade);
    void BuildVisibleParts(class DrawContext* context);
    void DrawCar(class Camera* view, class DrawContext* context, int dt, Car* viewer); // slot 19
    void UpdateLighting(class Camera* view, class DrawContext* context); // slots 20/23
    void RenderShadow(class Camera* view, class DrawContext* context);   // slots 21/24
    struct CarSnapshot* SaveSnapshot(int a);
    void RestoreSnapshot(int a);
    CarSnapshot* GetSnapshot(int i) { return &snapshot[i]; }
    void ReloadTextures(int a);
    void StartSounds();
    void StopSounds();
    void UpdateSounds(int a);
    void PlaceAt(const class Vec3& start, const struct SceneTransform& world); // 0x45cc30
    void SetupMirrorCamera(class ViewManager* view);
    void DrawMirror(float dt);
    // The mirror's visibility test of another car's body (Car::DrawCar calls it on the viewer car).
    int CanSee(class CarBody* body);     // 0x464ea0
    void DrawGauges();
    void FlushMessageQueue();
    void LoadReplay(const char* name);   // load the replay file
    void SaveReplay(const char* name);   // save the replay file
    void SuspendEffects();                 // 0x468bd0
    void SetState(PlayerSample* sample); // 0x4658a0: apply a network sample
    void ResumeEffects();                   // 0x468c00
    void SetWear(CarSetup* setup); // 0x465d80
    void RepairBody();               // 0x45a890
    // src/car_sounds.cpp
    void UpdatePaceNotes();            // 0x468550
    // src/car_checkpoints.cpp
    void DetectStuck(float dt);       // 0x468720: stuck detection
    void UpdateSplits(int ms);              // 0x4689b0: split and lap times
    // src/car_model_parts.cpp
    void SetCockpitView(int cockpit);    // 0x4691e0
    // Render transforms, lighting, shadow, surface mix and gauges (0x469630-0x46a89f, src/car_render.cpp).
    // With reflectionDetail 1, the reflection texture coordinates of the body.
    void UpdateReflection(class Camera* view, class DrawContext* context); // 0x4699d0
    void UpdateDirt(float k);              // 0x469ea0
    // Particle emission and tire tracks.
    void EmitEffects(float cost, float backTime, float age); // 0x469a20
    void UpdateTyreTracks();           // 0x46a000
    // src/car_collision.cpp
    // Collects the stage triangles near the body, for PhysicsStep, PlaceAt and SetState.
    void CollectNearbyGeometry();               // 0x4581f0
    // src/car.cpp
    void SetEnvironmentMap(class Texture* texture); // 0x464940
    // src/car_damage.cpp
    void AddContact(class Vec3* a, class Vec3* b, float strength); // 0x459890
    void ApplyWheelDamage(int n);      // 0x45a7a0
    void RebuildLights();              // 0x45a980
    void RepairGearbox();              // 0x45ab30
    void RepairEngine();               // 0x45ab40
    void RepairDriveshaft();           // 0x45ab50
    void ResetBrakeDamage();           // 0x45ab60
    void ResetWheelDamage();           // 0x45ab90
    void ResetSteeringDamage();        // 0x45abc0
    float GetBrakeDamage();            // 0x45abf0
    float GetWheelDamage();            // 0x45ac40
    float GetSteeringDamage();         // 0x45ac90
    void ProcessContacts();            // 0x459910: apply the buffered contact records to the damage state
    // src/car_sun_factor.cpp, src/car_update_lights.cpp
    // Shade of the ground under the car (the context's ModelObject roots)
    float SunFactor(class DrawContext* context); // 0x45dac0
    void UpdateLights();               // 0x45de90
    // src/car_physics.cpp
    void UpdateSteering(float dt);     // 0x45ad40: steering smoothing, wheel orientation matrices
    void PhysicsStep(float dt);        // 0x45bc20
    void ApplySuspensionForces();      // 0x45c400
    void UpdateWheelContact();         // 0x45c700
    void SetupBrakes();                // 0x45cb80
    // src/car_input.cpp
    // Shifts to the gear Drivetrain::SelectGear chooses; for computer drivers (kind 1)
    void ShiftToSelectedGear();               // 0x4590b0
    // src/car_animation.cpp
    void UpdatePointVelocities();               // 0x452b20
    void UpdatePointAccelerations(float dt); // 0x452eb0
    void UpdateVisuals(float k);        // 0x453940
    void UpdateCoDriverTilt();             // 0x454d10: tilt of the co-driver's body and head from the acceleration
    void LoadDriver(const char* dir);  // 0x455070
    // src/car_environment_map.cpp
    void DrawEnvironmentMap(class Camera* view, class DrawContext* context); // 0x459270

    // Chosen presets 0..4: tire dynamics, gearing, suspension, balance, steering (2 = middle)
    int tyreSetup;                     // 0x00
    int gearingSetup;                  // 0x04
    int suspensionSetup;               // 0x08
    int balanceSetup;                  // 0x0c
    int steeringSetup;                 // 0x10
    float brakeFrontShare;             // 0x14: share of the brake torque on the front axle (selected from brakeBalance)
    // TireTurnAngleIn (scaled); steer < 0 gives it to the right wheel (UpdateSteering)
    float lockIn;                      // 0x18
    float lockOut;                     // 0x1c: TireTurnAngleOut (scaled); steer < 0 gives it to the left wheel
    ViewManager* camera;               // 0x20: the car's camera
    CarBody* body;                     // 0x24: constructor 0x41bab0, new 0x284 bytes
    Wheel wheel[4];                    // 0x28: destructor 0x46c420, stride 0x330
    CarSpring spring[4];               // 0xce8: the suspension of each wheel, stride 0x34
    Drivetrain drivetrain;             // 0xdb8: 0x1e8 bytes
    ModelCacheState* modelCache;       // 0xfa0: borrowed (Game+0x139424) or new, 0x3c bytes
    TextureCacheState* textureCache;   // 0xfa4: borrowed (argument a) or new, 0x20 bytes
    int ownsCaches;                    // 0xfa8
    List<Sprite*> materials;           // 0xfac: destructor 0x49ad30
    List<Sprite*> materials2;          // 0xfc0
    List<Sprite*> savedMaterials;      // 0xfd4: copies of `materials`, from which SetTransparent(0) restores them
    // car.ini WheelDisplacement (x) and WheelAligningTorqueLimits (y, z).
    Vec3 steeringShake;                // 0xfe8: the first car.ini field
    RawVec3 interiorLoc;               // 0xff4: car.ini interior camera location
    RawVec3 bumperLoc;                 // 0x1000
    RawVec3 hoodLoc;                   // 0x100c
    RawVec3 driverLoc;                 // 0x1018
    RawVec3 coDriverLoc;               // 0x1024
    int driverType;                    // 0x1030: digit of the driver model data/drivers/driver<N>/
    float bodyMass;                    // 0x1034: second argument of the CarBody constructor
    RawVec3 momentOfInertia;           // 0x1038
    RawVec3 centerOfMass;              // 0x1044
    RawVec3 aero;                      // 0x1050: per body axis drag coefficients
    // AeroDragLoc (0x105c) is where the drag acts, CenterOfDownForce (0x1070) the downforce.
    RawVec3 aeroDragLoc;               // 0x105c: application point of the drag
    float linearDamping;               // 0x1068
    float angularDamping;              // 0x106c
    RawVec3 downForceCenter;           // 0x1070: application point of the downforce
    float downForceConst;              // 0x107c
    float damageSpeedMin;              // 0x1080: car.ini damage speed range
    float damageSpeedMax;              // 0x1084
    float reflectivity;                // 0x1088
    float opacityBias;                 // 0x108c
    RawVec3 driveLightPos;             // 0x1090
    RawVec3 driveLightColor;           // 0x109c
    float driveLightAngle;             // 0x10a8
    FlareParams frontFlare;            // 0x10ac
    FlareParams rearFlare;             // 0x10b8
    FlareParams brakeFlare;            // 0x10c4
    FlareParams reverseFlare;          // 0x10d0
    float steeringSpeeds[2];              // 0x10dc
    float steeringLimit;                  // 0x10e4: loaded, never read
    float steeringReduction;              // 0x10e8: loaded, never read
    float tireTurnAngleIn;                // 0x10ec
    float tireTurnAngleOut;               // 0x10f0
    float tireCenteringSpeed;             // 0x10f4
    float tireWidth;                      // 0x10f8
    float tireRadius;                     // 0x10fc
    float tireMass;                       // 0x1100
    float invTireMass;                    // 0x1104
    RawVec3 brakeBalance;                 // 0x1108
    float brakeTorque;                    // 0x1114
    float handBrakeTorque;                // 0x1118
    // Only cleared by LoadCarIni, never read.
    int unk111c;                          // 0x111c
    float frontCamberAngle;               // 0x1120
    float frontCamberTravelUp;            // 0x1124
    float frontCamberTravelDown;          // 0x1128
    float frontTireMomentOfInertia;       // 0x112c
    float frontSuspMin;                   // 0x1130
    float frontSuspMax;                   // 0x1134
    float frontRest[5];                   // 0x1138
    float frontConst[5];                  // 0x114c
    float frontStatic[5];                 // 0x1160
    float frontInvStatic[5];              // 0x1174
    float frontInvTravel[5];              // 0x1188
    float frontRollBar[5];                // 0x119c
    float frontBumperLength;              // 0x11b0
    float frontBumperConst;               // 0x11b4
    float frontBump[5];                   // 0x11b8
    float frontRebound[5];                // 0x11cc
    int solidRearAxle;                    // 0x11e0
    float rearCamberAngle;                // 0x11e4
    float rearCamberTravelUp;             // 0x11e8
    float rearCamberTravelDown;           // 0x11ec
    float rearTireMomentOfInertia;        // 0x11f0
    float rearSuspMin;                    // 0x11f4
    float rearSuspMax;                    // 0x11f8
    float rearRest[5];                    // 0x11fc
    float rearConst[5];                   // 0x1210
    float rearStatic[5];                  // 0x1224
    float rearInvStatic[5];               // 0x1238
    float rearInvTravel[5];               // 0x124c
    float rearRollBar[5];                 // 0x1260
    float rearBumperLength;               // 0x1274
    float rearBumperConst;                // 0x1278
    float rearBump[5];                    // 0x127c
    float rearRebound[5];                 // 0x1290
    int frontTraction;                    // 0x12a4
    int rearTraction;                     // 0x12a8
    float ffFrictionNominalLoad;          // 0x12ac
    float ffFrictionOffset;               // 0x12b0
    float ffCenteringNominalLoad;         // 0x12b4
    float ffCenteringOffset;              // 0x12b8
    RawVec3 hoodNormal;                   // 0x12bc
    RawVec3 hoodDirection;                // 0x12c8
    RawVec3 trunkNormal;                  // 0x12d4
    RawVec3 trunkDirection;               // 0x12e0
    BYTE unk12ec[0x12f4 - 0x12ec];
    float hoodMaxAngle;                   // 0x12f4
    float trunkMaxAngle;                  // 0x12f8
    int numWipers;                        // 0x12fc
    float wiperAnimSpeed;                 // 0x1300
    float wiperRadius[2];                 // 0x1304
    float wiper1Angle[2];                 // 0x130c
    float wiper2Angle[2];                 // 0x1314
    RawVec3 wiper1Pivot;                  // 0x131c
    RawVec3 wiper2Pivot;                  // 0x1328
    // 1 = SetBrake applies the brake fully (the car is held before the start)
    int skipInput;                        // 0x1334
    float throttle;                    // 0x1338: cleared by ResetControls
    float brake;                       // 0x133c: cleared by ResetControls
    float handbrake;                   // 0x1340: cleared by ResetControls
    float steerDigital;                // 0x1344: cleared by ResetControls
    // Largest |steerAnalog| while digital steering is held (0 again without it); blends the two steeringSpeeds.
    float steerPeak;                   // 0x1348
    float steerAnalog;                   // 0x134c: cleared by ResetControls
    BYTE analog;                       // 0x1350: cleared by the constructor
    BYTE unk1351[0x1354 - 0x1351];
    float steerHist[8];                  // 0x1354: cleared by ResetState and PlaceAt
    int steerIndex;                    // 0x1374: cleared by ResetState and PlaceAt
    int steerCount;                    // 0x1378: ms until the next entry of steerHist (16 ms apart)
    float dt;                          // 0x137c: step length (s)
    float invDt;                       // 0x1380: 1 / dt
    Vec3 frameAcceleration;            // 0x1384
    Vec3 frameStartVelocity;           // 0x1390
    Vec3 stepAcceleration;             // 0x139c
    Vec3 rearAcceleration;             // 0x13a8
    Vec3 frontAcceleration;            // 0x13b4
    Vec3 driverAcceleration;           // 0x13c0
    Vec3 coDriverAcceleration;         // 0x13cc
    Vec3 smoothAcceleration;           // 0x13d8
    Vec3 smoothRearAcceleration;       // 0x13e4
    Vec3 smoothFrontAcceleration;      // 0x13f0
    Vec3 smoothDriverAcceleration;     // 0x13fc
    Vec3 smoothCoDriverAcceleration;   // 0x1408
    float contactTimer;                // 0x1414: counts down the 0.02 s steps of ProcessContacts (Car::Update)
    float effectsTimer;                // 0x1418: 0.02 s steps of EmitEffects
    float tracksTimer;                 // 0x141c: 0.02 s steps of UpdateTyreTracks
    // Two counters that Car::DrawCar counts down by dt and sets to 40 at 0; nothing else reads them.
    int unk1420;                       // 0x1420: cleared by PlaceAt
    int unk1424;                       // 0x1424
    // Number of draws of the environment map: the first draws all six faces, the next ones three each (odd: 1, 3, 5,
    // even: 0, 2, 4)
    int cubeMapDraws;                  // 0x1428
    // Nonzero = the body touches (CarBody::Collide); cleared by ResetControls.
    int bodyContact;                   // 0x142c
    TriCollector placementQuery;       // 0x1430: the constructor reserves 0x400; +0x1460 = 0x11
    TriCollector nearbyQuery;          // 0x1464: the constructor reserves 0x400; +0x1494 = 0x11
    Quat savedOrientation;             // 0x1498: the body's orientation, matrix and position before the step
    RawMatrix savedMatrix;             // 0x14a8
    // The stage the car drives on and the contact bookkeeping. PhysicsStep restores savedPosition after a collision.
    Vec3 savedPosition;                // 0x14e8
    // Body contacts with cars and signs; cleared by ApplyCarCollisions, PhysicsStep (end), PlaceAt.
    int bodyHits;                      // 0x14f4
    // 1 = the car hit another car or a sign in this frame (BeginFrame clears it)
    int hitCarOrSign;                  // 0x14f8
    Stage* stage;                      // 0x14fc
    // The tire.ini tire dynamics presets (TyreSurface records, 5 used): factors on tyreSurface.
    RawMatrix tireSets[6];             // 0x1500
    RawMatrix tyreSurface[30];         // 0x1680: 30 surfaces
    // Never written. Its size sets how much the steering wheel shakes (UpdateVisuals, between steeringShake.y and .z)
    float aligningTorque;              // 0x1e00
    Vec3 hitNormal[4];                 // 0x1e04
    float lastLoad[4];                 // 0x1e34: spring load of each wheel in the last step
    int wheelSurface[4];               // 0x1e44
    // TriCollector::Contact and ContactList write the plane normal and the closest point of the first triangle here
    // (UpdateTyreTracks moves the mark along the normal). hitNormal is the direction from the ground to the wheel
    // center.
    Vec3 contactNormal[4];                  // 0x1e54
    Vec3 contactPoint[4];                  // 0x1e84
    int cockpit;                       // 0x1eb4: 1 = seen from the cockpit (SetCockpitView)
    int transparent;                   // 0x1eb8: 1 = drawn as a ghost (SetTransparent)
    float DamageGearbox() const { return damageGearbox; }
    int detailLevel;                   // 0x1ebc: arg c
    int effectDetail;                  // 0x1ec0: arg f
    int tractionMask;                  // 0x1ec4: bit1 front traction wheels, bit0 rear
    // The dashboard Sprites (LoadTextures: OverlayMetersKmh.tga / OverlayMetersMph.tga, drawn by DrawGauges).
    class Sprite* metersKmh;           // 0x1ec8
    class Sprite* metersMph;           // 0x1ecc
    Vec2 dashPos;                      // 0x1ed0: dashboard position x, y
    float overlayRpmLocation[2];       // 0x1ed8: car.ini dashboard overlay
    float overlaySpeedLocation[2];     // 0x1ee0
    float overlayGearLocation[2];      // 0x1ee8
    RawVec3 overlayRpmSize;            // 0x1ef0
    RawVec3 overlaySpeedSize;          // 0x1efc
    float overlayRpmMax;               // 0x1f08: car.ini dashboard overlay maxima
    float overlaySpeedMax;             // 0x1f0c
    float interiorRpmMax;              // 0x1f10: interior gauge maxima (UpdateVisuals divides the rpm / speed by them)
    float interiorSpeedMax;            // 0x1f14
    // The car's drive light, no shadow caster.
    SpotLight* driveLight;          // 0x1f18: new 0x178, ctor 0x4ba5a0
    ModelObject* shadowTyre[4];        // 0x1f1c
    ModelObject* unusedModel;          // 0x1f2c: never created; the constructor sets 0, the destructor deletes it
    SpringFollower trunkSpring;        // 0x1f30: the constructor sets 250.0, 3.5, 0.1
    SpringFollower hoodSpring;         // 0x1f4c
    ModelObject* hoodCrash;            // 0x1f68
    ModelObject* trunkCrash;           // 0x1f6c
    RawMatrix hoodMatrix;              // 0x1f70
    RawMatrix trunkMatrix;             // 0x1fb0
    ModelObject* shadowBody;           // 0x1ff0
    ModelObject* wipers;               // 0x1ff4
    MeshSet*  wiperAnim;               // 0x1ff8
    int rainy;                         // 0x1ffc
    float wiperPhase;                  // 0x2000: 0..1, the position in the wiper cycle
    // The rain on the windows and on the body (Car::LoadRainDrops creates them).
    class WindowRain* windowRain;      // 0x2004
    class CarRain* bodyRain;           // 0x2008
    ModelObject* interior;             // 0x200c: interiorLo or interiorHi (SetCockpitView)
    ModelObject* interiorLo;           // 0x2010
    ModelObject* interiorHi;           // 0x2014
    ModelObject* driverBody;           // 0x2018
    ModelObject* driverHead;           // 0x201c
    ModelObject* leftArm;              // 0x2020
    ModelObject* rightArm;             // 0x2024
    ModelObject* coDriverBody;         // 0x2028
    ModelObject* coDriverHead;         // 0x202c
    Vec3 coDriverBodyPosition;         // 0x2030
    Vec3 coDriverHeadPosition;         // 0x203c
    ModelObject* steering;             // 0x2048: steeringLo or steeringHi (SetCockpitView)
    ModelObject* steeringLo;           // 0x204c
    ModelObject* steeringHi;           // 0x2050
    ModelObject* indicatorSpeed;       // 0x2054
    ModelObject* indicatorRpm;         // 0x2058
    Vec3 speedIndicatorAxis;           // 0x205c
    Vec3 rpmIndicatorAxis;             // 0x2068
    MeshSet* leftArmAnim;              // 0x2074: leftArmLo or leftArmHi (SetCockpitView)
    MeshSet* rightArmAnim;             // 0x2078: rightArmLo or rightArmHi
    MeshSet* transmissionAnim;         // 0x207c: transmissionLo or transmissionHi
    MeshSet*  leftArmLo;               // 0x2080
    MeshSet*  leftArmHi;               // 0x2084
    MeshSet*  rightArmLo;              // 0x2088
    MeshSet*  rightArmHi;              // 0x208c
    MeshSet*  transmissionLo;          // 0x2090
    MeshSet*  transmissionHi;          // 0x2094
    float steerHalf;                   // 0x2098: the steering position, 0 left .. 1 right (0.5 after PlaceAt)
    float armLevel;                    // 0x209c: steerHalf, or the gear shift / handbrake movement while shifting
    // The gear change of a replayed car (SetState); UpdateVisuals moves the driver's hand by it.
    float shiftProgress;               // 0x20a0
    int shifting;                      // 0x20a4: the hand is off the wheel (UpdateVisuals)
    float steeringNoise;               // 0x20a8: smoothed steering shake
    Vec3 driverSway;                   // 0x20ac
    // Smoothed driver acceleration in car axes, -1..1; moves the cockpit camera.
    Vec3 cockpitCameraSway;            // 0x20b8
    Vec3 driverBodyPosition;           // 0x20c4
    Vec3 driverHeadPosition;           // 0x20d0
    Vec3 exhaustPos;                   // 0x20dc: ext_pipe01 location
    int hasExhaust;                    // 0x20e8: set when the model has ext_pipe01
    class ParallelShadow* parallelShadow; // 0x20ec: ParallelShadow, 0x330 bytes, constructor 0x4703c0
    ChunkList meshes;                  // 0x20f0: the chunks with flag 0x100
    WheelSpray spray;                  // 0x2100: size 0x12c
    TyreSmoke tyreSmoke;             // 0x222c: size 0x12c
    CarParticles dust;                 // 0x2358: size 0x130
    CarSparks sparks;                // 0x2488: size 0x160
    ExhaustSmoke exhaust;              // 0x25e8: the class has 0x12c bytes; nothing uses the rest of the 0x160
    BYTE exhaustTail[0x160 - 0x12c];
    SkidMarks skid[4];                 // 0x2748: stride 0x6558
    // Set when Update drew the tire tracks this step; EndFrame draws them otherwise.
    int tracksUpdated;                 // 0x1bca8
    float dirt[4];                     // 0x1bcac: cleared by ResetState
    Vec2 unk1bcbc;                     // 0x1bcbc: ResetState sets it to 0, nothing reads it
    std::vector<Sprite*> dirtMaterials; // 0x1bcc4: materials that get dirty
    // Materials whose second texture is the environment map (SetEnvironmentMap)
    std::vector<Sprite*> reflectiveMaterials; // 0x1bcd4
    class Texture* cubeMap;            // 0x1bce4: the environment map of reflectionDetail 2
    int reflectionDetail;              // 0x1bce8: arg d
    int arg1bcec;                      // 0x1bcec: arg e: 0 = the damaged window texture gets opacityBias as extra alpha
    CarWindow windowFront;               // 0x1bcf0
    CarWindow windowBack;                // 0x1bd00
    CarWindow windowLeft;                // 0x1bd10
    CarWindow windowRight;               // 0x1bd20
    // The "windows" material (effect 0x11 = damaged, factorColor = stage's interior window color)
    MaterialSprite* windowsMaterial;   // 0x1bd30
    // The second texture of the windows seen from inside, and two effect numbers.
    Texture* windowTexture;            // 0x1bd34: interior_windows_damaged.tga
    int windowEffect;                  // 0x1bd38: Sprite::effect of the windows of a car with an interior
    int windowEffectOutside;           // 0x1bd3c: the same without one
    LightRec lightFrontLeft[3];        // 0x1bd40
    LightRec lightFrontRight[3];       // 0x1bd94
    LightRec lightRear[2];             // 0x1bde8
    LightRec lightBrake[2];            // 0x1be20
    LightRec lightReverse[2];          // 0x1be58
    Sprite* glowMaterial;              // 0x1be90 (deleted with ~Sprite + operator delete)
    Texture* lightsLit;                // 0x1be94: glowMaterial's texture without the brake
    Texture* lightsBraking;            // 0x1be98: and with the brake on
    ModelObject* glowBrakeLeft;        // 0x1be9c
    ModelObject* glowBrakeRight;       // 0x1bea0
    ModelObject* glowFrontLeft[3];     // 0x1bea4
    ModelObject* glowFrontRight[3];    // 0x1beb0
    Sprite* flareFront;                // 0x1bebc: the flare sprites (LoadTextures)
    Sprite* flareRear;                 // 0x1bec0
    Sprite* flareBrake;                // 0x1bec4
    Sprite* flareReverse;              // 0x1bec8
    Player* player;                    // 0x1becc
    RecPool recorder;              // 0x1bed0
    int replayMode;                    // 0x1befc: 0 off, 1 recording, 2 playing a recording
    unsigned int flags;                // 0x1bf00: arg g (bit 2: no sounds)
    SoundSlot slot0;                   // 0x1bf04: five separate members, not an array
    SoundSlot slot1;                   // 0x1bf78
    SoundSlot slot2;                   // 0x1bfec
    SoundSlot slot3;                   // 0x1c060
    SoundSlot slot4;                   // 0x1c0d4
    SoundSlot& Slot(int k) { return (&slot0)[k]; }
    SoundSource& CrashSound(int k) { return (&impactSound)[k]; }
    SoundSource impactSound;           // 0x1c148 (hard)
    SoundSource windowSmashSound;      // 0x1c1b8 (window)
    SoundSource lightSmashSound;       // 0x1c228 (light)
    Sample* windowSmashSample[2];      // 0x1c298
    Sample* lightSmashSample;          // 0x1c2a0
    Sample* hardCrashSample[2];        // 0x1c2a4
    Sample* softCrashSample[2];        // 0x1c2ac
    SoundLayer engineLayer[4];         // 0x1c2b4: engine idle, 1 to 3
    SoundLayer exhaustLayer[4];        // 0x1c4e4
    float throttleRpm;                 // 0x1c714: rpm added at full throttle for the engine sound
    Vec3 engineLoc;                    // 0x1c718
    Vec3 exhaustLoc;                   // 0x1c724
    int trunkLoose;                    // 0x1c730: cleared by the constructor
    int hoodLoose;                     // 0x1c734
    // 1 when no front light is intact (UpdateLights), cleared by RebuildLights.
    int noFrontLight;                  // 0x1c738
    float wheelDamage[4];              // 0x1c73c: cleared by the constructor (loop)
    float damageBody;                  // 0x1c74c: 0..1, as the three below
    float damageEngine;                // 0x1c750
    float damageDriveshaft;            // 0x1c754
    float damageGearbox;               // 0x1c758
    CarSnapshot snapshot[3];           // 0x1c75c
    // 1 = the driver was told: body, gearbox, engine, driveshaft, brakes, wheels, steering.
    BYTE damageLatch[7];               // 0x1c900
    // 1 = out of the race: more than three of damageLatch (championship with one local player)
    BYTE wrecked;                      // 0x1c907
    // 1 body, 2 engine, 3 driveshaft, 4 wheels, 5 brakes, 6 steering, 7 gearbox, 8 wrecked.
    int messageId;                     // 0x1c908
    int messageTime;                   // 0x1c90c: race time of the message
    float maxStrength;                 // 0x1c910: strongest contact of the frame, 0..1: (strength - 3) * 0.05
    DamageContact contacts[0x100];        // 0x1c914
    int contactCount;                  // 0x1f114: cleared by ResetState
    // 0 none, 1 in the air, 2 lying on the body, 3 stopped off the track, 4 on a reset surface (DetectStuck, 0x468720)
    int stuckState;                    // 0x1f118
    float stuckTime;                   // 0x1f11c: seconds in a stuck state
    int resetPoint;                    // 0x1f120: number of the last reset point within 10 m; cleared by ResetState
    int resetPointHistory[4];          // 0x1f124: numbers of the last four reset points, for wrongWay
    int resetPointHistoryIndex;        // 0x1f134
    int wrongWay;                      // 0x1f138: 1 = the last four reset points were passed backwards
    float maxSpeedSq;                  // 0x1f13c: highest squared speed of the race so far; cleared by ResetState
    float distanceToFinish;            // 0x1f140: meters (EndFrame)
    int passed;                        // 0x1f144: number of splits passed; cleared by ResetState
    int raceTime;                      // 0x1f148: ms; cleared by ResetState
    int dtMs;                          // 0x1f14c
    float dtSec;                       // 0x1f150
    int frameStartTime;                // 0x1f154
    BYTE effectsSuspended;             // 0x1f158: 1 = effects, tire tracks and contacts off; cleared by the constructor
    BYTE unk1f159[0x1f15c - 0x1f159];
    struct PaceNote* lastPaceNote;  // 0x1f15c: the pace note whose speech was queued last (UpdatePaceNotes)
    PaceNoteQueue queue;               // 0x1f160: destructor 0x4649f0: the pace note pictures on the screen
    struct PaceNote* paceNoteRing[16]; // 0x1f208: the last 16 pace notes (UpdatePaceNotes); cleared by PlaceAt
    int paceNoteRingHead;              // 0x1f248
    QueuedSpeech speechQueue[8];          // 0x1f24c: ids cleared by ResetState
    int speechQueueHead;               // 0x1f2ac: cleared by ResetState
    // Race time of the last respawn speech (UpdateSounds, 5 s apart); cleared by ResetState.
    int respawnSpeechTime;             // 0x1f2b0
    int hitSpeechTime;                 // 0x1f2b4: race time of the last hard-hit speech (5 s apart)
    int placeSpeechTime;               // 0x1f2b8: race time of the last speech near the stage's animal (10 s apart)
    // Respawns this step (RespawnAtResetPoint; UpdateSounds speaks and clears it)
    int respawnCount;                  // 0x1f2bc
    int hardHits;                      // 0x1f2c0: contacts stronger than 15 this step (ProcessContacts)
    int windowBreaks;                  // 0x1f2c4: windows broken this step (window crash sound)
    int lightBreaks;                   // 0x1f2c8: lights broken this step (light crash sound)
    int hardCount;                     // 0x1f2cc: hard contact sounds requested this step
    int softCount;                     // 0x1f2d0: soft contact sounds requested this step
    Vec3 windowPos;                    // 0x1f2d4
    Vec3 hardPos;                      // 0x1f2e0
    int hardVolume;                    // 0x1f2ec
    Vec3 softPos;                      // 0x1f2f0
    int softVolume;                    // 0x1f2fc
    Vec3 lightPos;                     // 0x1f300 (ends at sizeof = 0x1f30c)
};

#define CAR_OFFSET(m) ((int)&((Car*)0)->m)
#ifdef RT_LAYOUT_CHECKS
typedef char Car_flare_check[CAR_OFFSET(frontFlare) == 0x10ac ? 1 : -1];
typedef char Car_bodyVecB_check[CAR_OFFSET(centerOfMass) == 0x1044 ? 1 : -1];
typedef char Car_hasExhaust_check[CAR_OFFSET(hasExhaust) == 0x20e8 ? 1 : -1];
typedef char ModelObject_size_check[sizeof(ModelObject) == 0x12c ? 1 : -1];
typedef char Car_size_check[sizeof(Car) == 0x1f30c ? 1 : -1];
typedef char Car_wheel_check[CAR_OFFSET(wheel) == 0x28 ? 1 : -1];
typedef char Car_spring_check[CAR_OFFSET(spring) == 0xce8 ? 1 : -1];
typedef char Car_drive_check[CAR_OFFSET(drivetrain) == 0xdb8 ? 1 : -1];
typedef char Car_modelCache_check[CAR_OFFSET(modelCache) == 0xfa0 ? 1 : -1];
typedef char Car_materials_check[CAR_OFFSET(materials) == 0xfac ? 1 : -1];
typedef char Car_savedMaterials_check[CAR_OFFSET(savedMaterials) == 0xfd4 ? 1 : -1];
typedef char Car_smoothCoDriverAcceleration_check[CAR_OFFSET(smoothCoDriverAcceleration) == 0x1408 ? 1 : -1];
typedef char Car_placementQuery_check[CAR_OFFSET(placementQuery) == 0x1430 ? 1 : -1];
typedef char Car_nearbyQuery_check[CAR_OFFSET(nearbyQuery) == 0x1464 ? 1 : -1];
typedef char Car_savedOrientation_check[CAR_OFFSET(savedOrientation) == 0x1498 ? 1 : -1];
typedef char Car_tireSets_check[CAR_OFFSET(tireSets) == 0x1500 ? 1 : -1];
typedef char Car_tyreMat_check[CAR_OFFSET(tyreSurface) == 0x1680 ? 1 : -1];
typedef char Car_hitNormal_check[CAR_OFFSET(hitNormal) == 0x1e04 ? 1 : -1];
typedef char Car_hitPoint_check[CAR_OFFSET(contactNormal) == 0x1e54 ? 1 : -1];
typedef char Car_hitDepth_check[CAR_OFFSET(contactPoint) == 0x1e84 ? 1 : -1];
typedef char Car_dashPos_check[CAR_OFFSET(dashPos) == 0x1ed0 ? 1 : -1];
typedef char Car_follower_check[CAR_OFFSET(hoodSpring) == 0x1f4c ? 1 : -1];
typedef char Car_hood_check[CAR_OFFSET(hoodMatrix) == 0x1f70 ? 1 : -1];
typedef char Car_trunk_check[CAR_OFFSET(trunkMatrix) == 0x1fb0 ? 1 : -1];
typedef char Car_rpmIndicatorAxis_check[CAR_OFFSET(rpmIndicatorAxis) == 0x2068 ? 1 : -1];
typedef char Car_exhaustPos_check[CAR_OFFSET(exhaustPos) == 0x20dc ? 1 : -1];
typedef char Car_meshes_check[CAR_OFFSET(meshes) == 0x20f0 ? 1 : -1];
typedef char Car_spray_check[CAR_OFFSET(spray) == 0x2100 ? 1 : -1];
typedef char Car_tyreSmoke_check[CAR_OFFSET(tyreSmoke) == 0x222c ? 1 : -1];
typedef char Car_dust_check[CAR_OFFSET(dust) == 0x2358 ? 1 : -1];
typedef char Car_sparks_check[CAR_OFFSET(sparks) == 0x2488 ? 1 : -1];
typedef char Car_exhaust_check[CAR_OFFSET(exhaust) == 0x25e8 ? 1 : -1];
typedef char Car_skid_check[CAR_OFFSET(skid) == 0x2748 ? 1 : -1];
typedef char Car_unk1bcbc_check[CAR_OFFSET(unk1bcbc) == 0x1bcbc ? 1 : -1];
typedef char Car_dirtMaterials_check[CAR_OFFSET(dirtMaterials) == 0x1bcc4 ? 1 : -1];
typedef char Car_reflectiveMaterials_check[CAR_OFFSET(reflectiveMaterials) == 0x1bcd4 ? 1 : -1];
typedef char Car_windowRight_check[CAR_OFFSET(windowRight) == 0x1bd20 ? 1 : -1];
typedef char Car_lightFL_check[CAR_OFFSET(lightFrontLeft) == 0x1bd40 ? 1 : -1];
typedef char Car_lightFR_check[CAR_OFFSET(lightFrontRight) == 0x1bd94 ? 1 : -1];
typedef char Car_lightRear_check[CAR_OFFSET(lightRear) == 0x1bde8 ? 1 : -1];
typedef char Car_lightBrake_check[CAR_OFFSET(lightBrake) == 0x1be20 ? 1 : -1];
typedef char Car_lightReverse_check[CAR_OFFSET(lightReverse) == 0x1be58 ? 1 : -1];
typedef char Car_glow_check[CAR_OFFSET(glowBrakeLeft) == 0x1be9c ? 1 : -1];
typedef char Car_recorder_check[CAR_OFFSET(recorder) == 0x1bed0 ? 1 : -1];
typedef char Car_flags_check[CAR_OFFSET(flags) == 0x1bf00 ? 1 : -1];
typedef char Car_sound4_check[CAR_OFFSET(slot4) == 0x1c0d4 ? 1 : -1];
typedef char Car_crash2_check[CAR_OFFSET(lightSmashSound) == 0x1c228 ? 1 : -1];
typedef char Car_layer0_check[CAR_OFFSET(engineLayer) == 0x1c2b4 ? 1 : -1];
typedef char Car_layer1_check[CAR_OFFSET(exhaustLayer) == 0x1c4e4 ? 1 : -1];
typedef char Car_snapshot_check[CAR_OFFSET(snapshot) == 0x1c75c ? 1 : -1];
typedef char Car_history_check[CAR_OFFSET(contacts) == 0x1c914 ? 1 : -1];
typedef char Car_queue_check[CAR_OFFSET(queue) == 0x1f160 ? 1 : -1];
typedef char Car_vec1f300_check[CAR_OFFSET(lightPos) == 0x1f300 ? 1 : -1];
typedef char Car_tireWidth_check[CAR_OFFSET(tireWidth) == 0x10f8 ? 1 : -1];
typedef char Car_frontBump_check[CAR_OFFSET(frontBump) == 0x11b8 && CAR_OFFSET(rearRebound) == 0x1290 ? 1 : -1];
typedef char Car_ffOffset_check[CAR_OFFSET(ffCenteringOffset) == 0x12b8 && CAR_OFFSET(wiper2Pivot) == 0x1328 ? 1 : -1];
typedef char Car_skipInput_check[CAR_OFFSET(skipInput) == 0x1334 && CAR_OFFSET(throttle) == 0x1338 ? 1 : -1];
typedef char Car_tractionMask_check[CAR_OFFSET(tractionMask) == 0x1ec4 && CAR_OFFSET(metersKmh) == 0x1ec8 ? 1 : -1];
typedef char Car_unk1c73c_check[CAR_OFFSET(wheelDamage) == 0x1c73c && CAR_OFFSET(damageBody) == 0x1c74c ? 1 : -1];
typedef char Car_unk2074_check[CAR_OFFSET(leftArmAnim) == 0x2074 && CAR_OFFSET(steeringNoise) == 0x20a8 && CAR_OFFSET(steering) == 0x2048 ? 1 : -1];
typedef char Car_unk1f158_check[CAR_OFFSET(effectsSuspended) == 0x1f158 && CAR_OFFSET(rainy) == 0x1ffc && CAR_OFFSET(interior) == 0x200c ? 1 : -1];
typedef char Car_stage_check[CAR_OFFSET(stage) == 0x14fc && CAR_OFFSET(cockpit) == 0x1eb4 ? 1 : -1];
typedef char CarSpring_size_check[sizeof(CarSpring) == 0x34 ? 1 : -1];
typedef char LightRec_size_check[sizeof(LightRec) == 0x1c ? 1 : -1];
typedef char CarLamp_size_check[sizeof(CarWindow) == 0x10 ? 1 : -1];
typedef char Wheel_size_check[sizeof(Wheel) == 0x330 ? 1 : -1];
typedef char SoundSource_size_check[sizeof(SoundSource) == 0x70 ? 1 : -1];
#endif

#endif
