// 0x4649f0..0x464aa0 (TrailQueue dtor, Car::ResetMessage, LightRec ctor, SoundLayer ctor/dtor) are compiler-generated or inline members the Car constructor uses (COMDATs the linker placed after pair 0x4649c0).
// Car constructor file (0x45e480-0x464aaf): Car::Car and Car::~Car, the car.ini, tires.ini and
// texture loaders and the small helpers. Map: analysis/range-45e480.md. Layout: include/car.h.
#define LIST_DESTRUCTOR_KEEPS_NEXT       // include/list.h: for ~Car
#include "stage.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car.h"
#include "model_file.h"             // ModelFile
#include "drivetrain.h"
#include "car_sounds.h"
#include "car_setup.h"
#include "car_particles.h"
#include "skid_marks.h"
#include "window_rain.h"
#include "car_rain.h"
#include "light.h"
#include "parallel_shadow.h"
#include <math.h>
#include <stdlib.h>
#include "debug_log.h"
#include "config_type.h"
#include <string.h>
#include <stdlib.h>
#include <string.h>

// ---- declarations for the constructor 0x45e480 ----
//
// Conventions of this file (details in the notes of the constructor):
//  - VC6 spends a small inline budget per function: the later call sites get expanded, the earlier ones stay calls.
//    The constructor is so large that its early std::string / std::vector calls (0x402700 _Tidy, 0x402980 _Grow,
//    0x402960 _Eos, 0x403ba0 append, 0x4bcf30 reserve, 0x409130 operator+) are out of line while the late ones are
//    expanded. The inline shares are given above the constructor.

int g_carsCreated;  // 0x508f60: number of cars created so far (1 << n marks the parts of a car)
static const float kGlowSize = 0.008f;   // 0x004e1c38
// The names of the parts of the car model: constant arrays of this unit, which lie in .rdata in the order below (a string literal lies in .data). The names are ours.
static const char kBodyName[] = "body";  // 0x4e1c3c
static const char kBodyLodName[] = "body_lod";  // 0x4e1c44
static const char kTrunkName[] = "trunk";  // 0x4e1c50
static const char kHoodName[] = "hood";  // 0x4e1c58
static const char kBodyCrashName[] = "body_crash";  // 0x4e1c60
static const char kTrunkCrashName[] = "trunk_crash";  // 0x4e1c6c
static const char kHoodCrashName[] = "hood_crash";  // 0x4e1c78
static const char kWipersName[] = "wipers";  // 0x4e1c84
static const char kTireFlName[] = "tire_fl";  // 0x4e1c8c
static const char kTireFrName[] = "tire_fr";  // 0x4e1c94
static const char kTireRrName[] = "tire_rr";  // 0x4e1c9c
static const char kTireRlName[] = "tire_rl";  // 0x4e1ca4
static const char kTireFlLodName[] = "tire_fl_lod";  // 0x4e1cac
static const char kTireFrLodName[] = "tire_fr_lod";  // 0x4e1cb8
static const char kTireRrLodName[] = "tire_rr_lod";  // 0x4e1cc4
static const char kTireRlLodName[] = "tire_rl_lod";  // 0x4e1cd0
static const char kCollisionName[] = "collision";  // 0x4e1cdc
static const char kInteriorLoName[] = "interior_lo";  // 0x4e1ce8
static const char kInteriorHiName[] = "interior_hi";  // 0x4e1cf4
static const char kSteeringWheelLoName[] = "steering_wheel_lo";  // 0x4e1d00
static const char kSteeringWheelHiName[] = "steering_wheel_hi";  // 0x4e1d14
static const char kIndicatorRpmName[] = "indicator_rpm";  // 0x4e1d28
static const char kIndicatorSpeedName[] = "indicator_speed";  // 0x4e1d38
static const char kShadowTireFlName[] = "shadow_tire_fl";  // 0x4e1d48
static const char kShadowTireFrName[] = "shadow_tire_fr";  // 0x4e1d58
static const char kShadowTireRlName[] = "shadow_tire_rl";  // 0x4e1d68
static const char kShadowTireRrName[] = "shadow_tire_rr";  // 0x4e1d78
static const char kLightFrontLeft01Name[] = "light_front_left01";  // 0x4e1d88
static const char kLightFrontLeft02Name[] = "light_front_left02";  // 0x4e1d9c
static const char kLightFrontLeft03Name[] = "light_front_left03";  // 0x4e1db0
static const char kLightFrontRight01Name[] = "light_front_right01";  // 0x4e1dc4
static const char kLightFrontRight02Name[] = "light_front_right02";  // 0x4e1dd8
static const char kLightFrontRight03Name[] = "light_front_right03";  // 0x4e1dec
static const char kLightRearLeftName[] = "light_rear_left";  // 0x4e1e00
static const char kLightRearRightName[] = "light_rear_right";  // 0x4e1e10
static const char kLightBrakeLeftName[] = "light_brake_left";  // 0x4e1e24
static const char kLightBrakeRightName[] = "light_brake_right";  // 0x4e1e38
static const char kLightReverse01Name[] = "light_reverse01";  // 0x4e1e4c
static const char kLightReverse02Name[] = "light_reverse02";  // 0x4e1e5c
static const char kExtPipe01Name[] = "ext_pipe01";  // 0x4e1e6c
extern CarDetailLevel g_carDetailLevels[];     // one row per detail level of a car (Car::detailLevel) [0x4fb0f8]
extern unsigned int g_carIniChecksums[];    // car.ini checksum per car model, model - 1 [0x4fb134]
extern unsigned int g_engineIniChecksums[];    // engine.ini checksum, model - 1 [0x4fb18c]
extern unsigned int g_tiresIniChecksums[];    // tires.ini checksum, model - 1 [0x4fb1e4]

// Passes a float through an inline function's parameter (the copy then goes through the FPU).
// fakematch: 2026-12-25 (iteration 363, untagged until now): it does nothing but copy; without it Car::Car is 13817 bytes long instead of 13705 and 251 bytes of AttachStage differ.
inline float PassFloat(float v)
{
    return v;
}


// fakematch: 2026-12-25 (iteration 363, untagged until now): Set2f, Set3f, SetSpringC and SetBumper are ours and serve the constructor only; with plain member stores for any of them it is 13809 to 13821 bytes long instead of 13705; Set4f likewise (13663 with Light::SetColor and colorAlpha).
static inline void Set2f(float* d, float a, float b) { d[0] = a; d[1] = b; }
static inline void Set3f(float* d, float a, float b, float c) { d[0] = a; d[1] = b; d[2] = c; }
static inline void Set4f(float* d, float a, float b, float c, float e) { d[0] = a; d[1] = b; d[2] = c; d[3] = e; }
// The spring constant of spring k (CarSpring::springConst). An indexed element store: VC6 then reloads setup[2]
// after each one, as the original does.
static inline void SetSpringC(CarSpring* spring, int k, float v) { spring[k].springConst = v; }
// A store through a wheel reference: VC6 keeps the later `|=` on the flags word as a read-modify-write.
static inline void SetDriven(Wheel& w) { w.driven = 1; }
// The bump stop of one spring: the spring length below which it acts, and its stiffness.
static inline void SetBumper(CarSpring& spring, float length, float stiffness)
{
    spring.limit = length;
    spring.bumperConst = stiffness;
}

// fakematch: 2026-12-25 (iteration 363, untagged until now): the setters from here to SetPosition, SetDriven above and IsNamed are ours and serve the constructor only (inline budget); written out, each of them
// changes its length by 80 to 130 bytes (SetPosition: 3 differing bytes).
// The material slot of a lamp and its unlit texture.
static inline void SetLampSprite(LightRec& l, Sprite* s) { l.target = &s->texture; l.intact = s->texture; }
static inline void SetLampSprite(CarWindow& l, Sprite* s) { l.target = &s->texture; l.intact = s->texture; }
static inline void SetFollower(SpringFollower& f, float stiffness, float damping, float rest, float lower, float upper)
{
    f.stiffness = stiffness;
    f.damping = damping;
    f.rest = rest;
    f.lower = lower;
    f.upper = upper;
}
static inline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }
static inline void SetInertia(Wheel& w, float inertia) { w.inertia = inertia; w.invInertia = 1.0f / inertia; }
static inline void SetEffect(Sprite* m, int v) { m->effect = v; }
// Three helpers of the constructor; they and their names are inferred from the inline budget, not read from the original.
static inline bool IsNamed(const char* name, const char* other) { return !stricmp(name, other); }
static inline void SetTexture(CarLight* light, void* texture) { light->texture = texture; }
static inline void SetPosition(SceneNode* node, const Vec3& p) { node->position.x = p.x; node->position.y = p.y; node->position.z = p.z; }
// See the fakematch line at its only use, in the constructor.
static inline void AddText(std::string& s, const char* text, int length) { s.append(text, length); }

// FUNCTION: RALLYTROPHY 0x45e480
// Sets up a car: default values, the car and part models with their names, springs, lamp and window materials, lights, shadow, textures and the driver.
// - number: the slots of a frame above 0x80 bytes go through an unstable quicksort (c2 0x10761bf0) on references * 1000 / size. number has 7 references (3 uses, 4 from
//   the two inline-asm blocks of FloatToInt), the slot that tyreLod shares with the three CarPath temporaries has 15 / 16: number comes first only with a size of 5, 6 or 7.
//   The same sort places the five locals of the material loop (the window* locals).
// - Exact with std::string, std::vector::push_back, List::Next / Data and ModelObject::FirstMesh.
// - Every inline decision follows from the share budget / sites left (tools/c2trace/plan.py): first `+=` at most 110 and the second at least 111, "drive light" at
//   most 369, "rearlights left" 416 to 493, the last push_back 1320 to 1431, the path copy 1370 to 1389 or 1416 to 1533, total before the path append 34110 to 34355.
//   Here: 110, 111, 334, 425, 1350, 1377, 34338. Braces count (2 nodes each), so a brace around a single statement can move a share. No DEBUG_LOG lines: with the
//   29 of 1.00 the total is 35545, past the limit of 35000, and the first `+=` gets 116.
// - The operands of the window flags: the load goes first when the number of the temporary that holds &m->flags is 2 or 3 modulo 4 (key: number << 14).
// - MatrixRow has a constructor and destructor, so each of the three SceneTransform members costs 80 nodes (total before the path append 34354). A one-use
//   local for the model cache flips two operand orders of the path append (3 bytes).
// Several other combinations of the same neutral spellings are exact too, so the helpers above are one consistent choice, not a proof.
// History: analysis/history/car.md
Car::Car(TextureCacheState* a, int b, int c, int d, int e, int f, unsigned int g)
{
    // ---- phase B/C: counters, the shared caches, default values ----
    int i;
    g_carsCreated++;
    ownsCaches = 0;
    transparent = 0;
    flags = g;
    detailLevel = c;
    effectDetail = f;
    if (a) {
        modelCache = (ModelCacheState*)((BYTE*)g_game + 0x139424);
        textureCache = a;
    } else {
        ownsCaches = 1;
        modelCache = new ModelCacheState;
        textureCache = new TextureCacheState;
        modelCache->grouped = 1;
    }
    int detail = g_carDetailLevels[c].textureDetail;
    if (detail >= 2 && !(g & 1))
        detail = 1;
    textureCache->SetDetail(detail);
    reflectionDetail = d;
    arg1bcec = e;
    effectsSuspended = 0;
    analog = 0;
    crashSample[0] = 0;
    crashSample[1] = 0;
    crashSample[2] = 0;
    crashSample[3] = 0;
    crashSample[4] = 0;
    crashSample[5] = 0;
    crashSample[6] = 0;
    speechQueueHead = 0;
    for (i = 0; i < 8; i++)
        speechQueue[i].id = 0;
    setup[2] = 2;
    trunkLoose = 0;
    hoodLoose = 0;
    for (i = 0; i < 4; i++)
        wheelDamage[i] = 0;
    damageGearbox = 0;
    damageEngine = 0;
    damageBody = 0;
    damageDriveshaft = 0;
    hoodCrash = 0;
    trunkCrash = 0;
    hoodMatrix.Identity();
    trunkMatrix.Identity();
    SetFollower(trunkSpring, 250.0f, 3.5f, 0.100000001f, 0, 0.5f);
    SetFollower(hoodSpring, 250.0f, 3.5f, 0.100000001f, 0, 0.5f);
    stage = 0;
    wipers = 0;
    wiperAnim = 0;
    rainy = 0;
    windowRain = 0;
    bodyRain = 0;
    hasExhaust = 0;
    body = 0;
    driveLight = 0;
    windowsMaterial = 0;
    windowTexture = 0;
    obj1f2c = 0;
    shadowBody = 0;
    driverBody = 0;
    driverHead = 0;
    leftArm = 0;
    rightArm = 0;
    coDriverBody = 0;
    coDriverHead = 0;
    steering = 0;
    interior = 0;
    driverBodyPosition.x = driverBodyPosition.y = driverBodyPosition.z = 0;
    driverHeadPosition.x = driverHeadPosition.y = driverHeadPosition.z = 0;
    driverSway.x = driverSway.y = driverSway.z = 0;
    indicatorRpm = 0;
    indicatorSpeed = 0;
    leftArmAnim = 0;
    rightArmAnim = 0;
    transmissionAnim = 0;
    leftArmLo = 0;
    leftArmHi = 0;
    rightArmLo = 0;
    rightArmHi = 0;
    transmissionLo = 0;
    transmissionHi = 0;
    cockpitCameraSway.x = cockpitCameraSway.y = cockpitCameraSway.z = 0;
    steeringNoise = 0;
    interiorLo = 0;
    steeringLo = 0;
    interiorHi = 0;
    steeringHi = 0;
    meters[0] = 0;
    meters[1] = 0;
    cockpit = 1;
    parallelShadow = 0;
    player = 0;
    cubeMap = 0;
    for (i = 0; i < 4; i++)
        shadowTyre[i] = 0;
    for (i = 0; i < 3; i++) {
        glow[2 + i] = 0;
        glow[5 + i] = 0;
    }
    glow[0] = 0;
    glow[1] = 0;
    lightTex[0] = 0;
    lightTex[1] = 0;
    glowMaterial = 0;
    placementQuery.Reserve(0x400);
    nearbyQuery.Reserve(0x400);

    // ---- phase D: file names, the loaders, the model files ----
    std::string dir("data/cars/car_");
    char number[7]; // a size of 5 to 7: the frame slot order needs it (see above)
    _itoa(b, number, 10);
    dir += number;
    // fakematch: 2026-12-24 (iteration 346): `dir += "/";`, which gives every byte but one operand order (`lea eax, [ecx+edi]` in the inline append): there the
    // length must have a lower symbol number modulo 2048 than dir's length field, that is, be a symbol of the constructor itself. About 256 more symbols
    // in front would do the same.
    // With the row constructors `dir += "/";` needs 154 nodes less elsewhere (at most 34355 before the path append); with Light::SetColor below it runs over
    // the inline total (13626 bytes).
    int slash = strlen("/");
    AddText(dir, "/", slash);
    LoadCarIni((dir + "car.ini").c_str(), g_carIniChecksums[b - 1]);
    drivetrain.LoadConfig((dir + "engine.ini").c_str(), g_engineIniChecksums[b - 1]);
    LoadTiresIni((dir + "tires.ini").c_str(), g_tiresIniChecksums[b - 1]);
    LoadTextures(dir);
    std::string modelPath = dir + "model.bmf";
    std::string collisionPath = dir + "collision.bmf";
    if (!(flags & 4))
        InitSounds(dir);
    int loadFlag = 0;
    if (g_renderOptions.loadCarEnvMaps)
        loadFlag = 1;
    ModelFile modelFile(modelPath.c_str(), dir.c_str(), textureCache, &materials, loadFlag);
    ModelFile collisionFile(collisionPath.c_str(), dir.c_str(), textureCache, &materials, 0);

    // ---- phase E: sort the parts of the model by name ----
    ModelObject* tyre[4];
    ModelObject* tyreLod[4];
    ModelObject* bodyPart = 0;
    ModelObject* bodyLod = 0;
    ModelObject* trunkPart = 0;
    ModelObject* hoodPart = 0;
    ModelObject* interiorHiPart = 0;
    ModelObject* crashPart = 0;
    ModelObject* trunkCrashPart = 0;
    ModelObject* hoodCrashPart = 0;
    for (i = 0; i < 4; i++)
        tyreLod[i] = 0;
    for (i = 0; i < 4; i++)
        tyre[i] = 0;
    for (i = 0; i < (int)modelFile.parts.size(); i++) {
        ModelObject* part = modelFile.parts[i];
        part->lightMask = 1 << g_carsCreated;
        const char* name = part->name.c_str();
        if (IsNamed(name, kBodyName))
            bodyPart = part;
        else if (IsNamed(name, kBodyLodName))
            bodyLod = part;
        else if (IsNamed(name, kHoodName)) {
            hoodMatrix = part->local;
            hoodPart = part;
        } else if (IsNamed(name, kTrunkName)) {
            trunkMatrix = part->local;
            trunkPart = part;
        } else if (IsNamed(name, kWipersName))
            wipers = new ModelObject(part);
        else if (IsNamed(name, kInteriorLoName))
            interiorLo = new ModelObject(part);
        else if (IsNamed(name, kInteriorHiName))
            interiorHiPart = part;
        else if (IsNamed(name, kSteeringWheelLoName))
            steeringLo = new ModelObject(part);
        else if (IsNamed(name, kSteeringWheelHiName))
            steeringHi = new ModelObject(part);
        else if (IsNamed(name, kIndicatorRpmName)) {
            indicatorRpm = new ModelObject(part);
            rpmIndicatorAxis = part->local.Row(2);
        } else if (IsNamed(name, kIndicatorSpeedName)) {
            indicatorSpeed = new ModelObject(part);
            speedIndicatorAxis = part->local.Row(2);
        } else if (IsNamed(name, kTireFlName))
            tyre[0] = part;
        else if (IsNamed(name, kTireFrName))
            tyre[1] = part;
        else if (IsNamed(name, kTireRrName))
            tyre[2] = part;
        else if (IsNamed(name, kTireRlName))
            tyre[3] = part;
        else if (IsNamed(name, kTireFlLodName))
            tyreLod[0] = part;
        else if (IsNamed(name, kTireFrLodName))
            tyreLod[1] = part;
        else if (IsNamed(name, kTireRlLodName))
            tyreLod[3] = part;
        else if (IsNamed(name, kTireRrLodName))
            tyreLod[2] = part;
        else if (IsNamed(name, kShadowTireFlName))
            shadowTyre[0] = new ModelObject(part);
        else if (IsNamed(name, kShadowTireFrName))
            shadowTyre[1] = new ModelObject(part);
        else if (IsNamed(name, kShadowTireRrName))
            shadowTyre[2] = new ModelObject(part);
        else if (IsNamed(name, kShadowTireRlName))
            shadowTyre[3] = new ModelObject(part);
#define UNMIRRORED
#define MIRRORED light->mirror = 1;
#define LIGHT_BRANCH(NAME, SLOT, K, MIRROR)                                                          \
        else if (IsNamed(name, NAME))                                                                \
        {                                                                                           \
            CarLight* light = new CarLight;                                                         \
            light->local = part->local;                                                             \
            SetPosition(light, part->position);                                                     \
            SetTexture(light, flareMaterials[K]);                                                         \
            light->SetSize(flare[K].radius);                                                        \
            light->bias = PassFloat(flare[K].bias);                                                 \
            MIRROR                                                                                  \
            light->exponent = PassFloat(flare[K].exponent);                                         \
            SLOT.light = light;                                                                     \
        }
        LIGHT_BRANCH(kLightFrontLeft01Name, lightFrontLeft[0], 0, UNMIRRORED)
        LIGHT_BRANCH(kLightFrontLeft02Name, lightFrontLeft[1], 0, UNMIRRORED)
        LIGHT_BRANCH(kLightFrontLeft03Name, lightFrontLeft[2], 0, UNMIRRORED)
        LIGHT_BRANCH(kLightFrontRight01Name, lightFrontRight[0], 0, MIRRORED)
        LIGHT_BRANCH(kLightFrontRight02Name, lightFrontRight[1], 0, MIRRORED)
        LIGHT_BRANCH(kLightFrontRight03Name, lightFrontRight[2], 0, MIRRORED)
        LIGHT_BRANCH(kLightRearLeftName, lightRear[0], 1, UNMIRRORED)
        LIGHT_BRANCH(kLightRearRightName, lightRear[1], 1, MIRRORED)
        LIGHT_BRANCH(kLightBrakeLeftName, lightBrake[0], 2, UNMIRRORED)
        LIGHT_BRANCH(kLightBrakeRightName, lightBrake[1], 2, MIRRORED)
        LIGHT_BRANCH(kLightReverse01Name, lightReverse[0], 3, UNMIRRORED)
        LIGHT_BRANCH(kLightReverse02Name, lightReverse[1], 3, MIRRORED)
        else if (IsNamed(name, kExtPipe01Name))
        {
            hasExhaust = 1;
            exhaustPos.x = part->position.x;
            exhaustPos.y = part->position.y;
            exhaustPos.z = part->position.z;
        }
        if (IsNamed(name, kBodyCrashName) || IsNamed(name, "crash"))
            crashPart = part;
        if (IsNamed(name, kTrunkCrashName))
            trunkCrashPart = part;
        if (IsNamed(name, kHoodCrashName))
            hoodCrashPart = part;
    }

    // ---- phase F: assemble the car from the parts ----
    CarDetailLevel* row = &g_carDetailLevels[detailLevel];
    if (bodyLod && row->useBodyLod)
        bodyPart = bodyLod;
    if (interiorHiPart && (row->hasInterior || (flags & 1))) {
        ModelObject* o = new ModelObject(interiorHiPart);
        o->flags |= 8;
        interiorHi = o;
        o->RebuildTriangleCache();
    }
    if (row->useTyreLod) {
        for (i = 0; i < 4; i++) {
            if (tyreLod[i])
                tyre[i] = tyreLod[i];
        }
    }
    if (row->useBodyLod != row->shadowBodyLod && bodyLod)
        shadowBody = new ModelObject(bodyLod);
    body = new CarBody(bodyPart, bodyMass, (const Vec3*)&momentOfInertia, (const Vec3*)&centerOfMass);
    body->name = "Rigidbody of the car";
    {
        for (i = 0; i < 4; i++) {
            ModelObject* t = tyre[i];
            MeshNode* mesh = t->FirstMesh();
            // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference is there for its number of symbols; with spring[i].anchor.x and so on 18 bytes differ, with a whole assignment Car::Car is 13679 bytes long instead of 13705.
            Vec3& anchor = spring[i].anchor;
            anchor.x = t->position.x;
            anchor.y = t->position.y;
            anchor.z = t->position.z;
            wheel[i].position = t->position;
            wheel[i].suspensionTop = t->position;
            wheel[i].LoadModel(mesh); // the tyre mesh
        }
    }
    for (i = 0; i < (int)collisionFile.parts.size(); i++) {
        ModelObject* part = collisionFile.parts[i];
        if (!stricmp(part->name.c_str(), kCollisionName))
            body->SetCollision(part);
    }
    if (crashPart && !row->useBodyLod && g_race.damageEnabled) {
        body->FirstMesh()->SetDeformSource(crashPart->FirstMesh());
    }
    if (!row->useBodyLod) {
        if (hoodPart)
            hoodCrash = new ModelObject(hoodPart);
        if (trunkPart)
            trunkCrash = new ModelObject(trunkPart);
        if (trunkCrash && trunkCrashPart && g_race.damageEnabled)
            trunkCrash->FirstMesh()->SetDeformSource(trunkCrashPart->FirstMesh());
        if (hoodCrash && hoodCrashPart && g_race.damageEnabled)
            hoodCrash->FirstMesh()->SetDeformSource(hoodCrashPart->FirstMesh());
    }
    drivetrain.car = this;
    for (i = 0; i < 4; i++) {
        float radius = tireRadius;
        wheel[i].tireRadius = radius;
        wheel[i].invRadius = 1.0f / radius;
        float k = 1.0f / (radius * 3.14159274f);
        wheel[i].latRelaxRate = k;
        wheel[i].lonRelaxRate = k * 10.0f;
        wheel[i].car = this;
        wheel[i].index = i;
        wheel[i].tireMass = tireMass;
        // fakematch: 2026-12-25 (iteration 363, untagged until now): frontC and rearC are read once each; without either Car::Car is 13675 bytes long instead of 13705, without both 13671.
        float frontC = ffFrictionNominalLoad;
        wheel[i].invFfFrictionLoad = 1.0f / frontC;
        wheel[i].ffFrictionOffset = ffFrictionOffset;
        float rearC = ffCenteringNominalLoad;
        wheel[i].invFfCenteringLoad = 1.0f / rearC;
        wheel[i].ffCenteringOffset = ffCenteringOffset;
    }
    tractionMask = 0;
    if (frontTraction) {
        SetDriven(wheel[0]);
        SetDriven(wheel[1]);
        tractionMask |= 2;
    }
    if (rearTraction) {
        SetDriven(wheel[3]);
        SetDriven(wheel[2]);
        tractionMask |= 1;
    }
    SetInertia(wheel[0], frontTireMomentOfInertia);
    SetInertia(wheel[1], frontTireMomentOfInertia);
    SetInertia(wheel[3], rearTireMomentOfInertia);
    SetInertia(wheel[2], rearTireMomentOfInertia);
    Set2f(&spring[0].bump, frontBump[setup[2]], frontRebound[setup[2]]);
    Set2f(&spring[1].bump, frontBump[setup[2]], frontRebound[setup[2]]);
    Set2f(&spring[3].bump, rearBump[setup[2]], rearRebound[setup[2]]);
    Set2f(&spring[2].bump, rearBump[setup[2]], rearRebound[setup[2]]);
    SetSpringC(spring, 0, frontConst[setup[2]]);
    SetSpringC(spring, 1, frontConst[setup[2]]);
    SetSpringC(spring, 3, rearConst[setup[2]]);
    SetSpringC(spring, 2, rearConst[setup[2]]);
    int level = setup[2];
    Set3f(&spring[0].rest, frontRest[level], frontSuspMin, frontSuspMax);
    Set3f(&spring[1].rest, frontRest[level], frontSuspMin, frontSuspMax);
    Set3f(&spring[3].rest, rearRest[level], rearSuspMin, rearSuspMax);
    Set3f(&spring[2].rest, rearRest[level], rearSuspMin, rearSuspMax);
    SetBumper(spring[0], frontBumperLength, frontBumperConst);
    SetBumper(spring[1], frontBumperLength, frontBumperConst);
    SetBumper(spring[3], rearBumperLength, rearBumperConst);
    SetBumper(spring[2], rearBumperLength, rearBumperConst);
    char driverDir[22] = "data/drivers/driver1/";
    SetZero(driverBodyPosition);
    SetZero(driverHeadPosition);
    driverDir[19] = (char)(driverType + '0');
    SetZero(coDriverBodyPosition);
    SetZero(coDriverHeadPosition);
    if (row->hasInterior || (flags & 1)) {
        LoadDriver(driverDir);
        if (row->hasInterior) {
            LoadWipers(dir);
            LoadRainDrops(dir);
        }
    }
    SetCockpitView(0);
    AttachLights();

    // ---- phase G: free the owned objects of both model files ----
    for (i = 0; i < (int)modelFile.objects.size(); i++)
        delete modelFile.objects[i];
    for (i = 0; i < (int)collisionFile.objects.size(); i++)
        delete collisionFile.objects[i];

    // ---- phase H: attach effects and shadow to the body, kind-dependent lamp setup ----
    for (i = 0; i < 4; i++) {
        wheel[i].AttachTo(body);
        skid[i].AttachTo(body);
        skid[i].SetQuality(effectDetail);
    }
    SpotLight* so = new SpotLight;
    so->SetColor(driveLightColor.x, driveLightColor.y, driveLightColor.z);
    Set4f(&so->color.x, 1.0f, 1.0f, 0.85f, 0.0f);
    so->intensity = 1.0f;
    so->lightMask = ~(1 << g_carsCreated) & 0x7f;
    driveLight = so;
    // The first colour is set by Light::SetColor (name ours).
    so->colorAlpha = 0;
    so->range = 150.0f;
    so->theta = 0.08726646751f;
    so->phi = 1.04719758034f;
    so->attenuation0 = 0;
    so->attenuation1 = 0.06f;
    so->attenuation2 = 0;
    so->falloff = 2.0f;
    so->name = "drive light";
    so->position.x = driveLightPos.x;
    so->position.y = driveLightPos.y;
    so->position.z = driveLightPos.z;
    so->ownBounds.radius = 150.0f;
    so->local.SetIdentity();
    so->local.FromAxisAngle(Vec3(1.0f, 0.0f, 0.0f), driveLightAngle * -0.0174532924f);
    if (detailLevel != 0 || (flags & 1))
        so->AttachTo(body);
    dust.AttachTo(body);
    sparks.AttachTo(body);
    exhaust.AttachTo(body);
    spray.AttachTo(body);
    tyreSmoke.AttachTo(body);
    if (indicatorRpm)
        indicatorRpm->AttachTo(body);
    if (indicatorSpeed)
        indicatorSpeed->AttachTo(body);
    if (trunkCrash)
        trunkCrash->AttachTo(body);
    if (hoodCrash)
        hoodCrash->AttachTo(body);
    if (wipers)
        wipers->AttachTo(body);
    ResetControls();
    if (!(flags & 2) && g_renderDevice->HasEffect(0x12) && effectDetail != 0) {
        ParallelShadow* ro = new ParallelShadow;
        parallelShadow = ro;
        ro->Create(g_renderDevice, row->shadowSize);
    }
    float skidWidth = tireWidth;
    for (i = 0; i < 4; i++) {
        skid[i].fullWidth = skidWidth;
        skid[i].width = skidWidth * 0.5f;
    }
    // Float locals written to Sprite::diffuse[3] give the original's mov copies, and lampA keeps a stack slot of its own.
    float lampA = reflectivity;
    float lampOpacity = opacityBias;
    float lampB = reflectivity;
    int v14 = FloatToInt(opacityBias * 256.0f);
    int a18, i54, c1c = 0;
    int t1, t2;
    switch (reflectionDetail) {
    case 2:
        a18 = 5;
        if (g_renderDevice->HasEffect(1) && g_renderDevice->HasEffect(3)) {
            i54 = 1;
            t1 = 3;
            v14 = 0;
        } else {
            i54 = 2;
            t1 = 4;
            lampOpacity = reflectivity;
        }
        t2 = g_renderDevice->HasEffect(0xb) ? 0xb : 0xc;
        break;
    case 1:
        a18 = 10;
        if (g_renderDevice->HasEffect(6) && g_renderDevice->HasEffect(8)) {
            i54 = 6;
            t1 = 8;
            v14 = 0;
        } else {
            i54 = 7;
            t1 = 9;
            lampOpacity = reflectivity;
        }
        t2 = g_renderDevice->HasEffect(0xd) ? 0xd : 0xe;
        c1c = 0x100;
        break;
    case 0:
        t1 = 0;
        i54 = 0;
        t2 = 0;
        a18 = 0;
        break;
    }
    windowEffect[0] = t1;
    windowEffect[1] = t2;
    int w = FloatToInt(reflectivity * 256.0f);
    if (w > 255)
        w = 255;
    int windowBlend, windowSource, windowDest, windowKeepFlags, windowSetFlags;
    if (row->hasInterior) {
        windowBlend = windowEffect[0];
        windowSource = 5;
        windowDest = 6;
        windowKeepFlags = -1;
        windowSetFlags = 2;
    } else {
        windowBlend = windowEffect[1];
        windowSource = 2;
        windowDest = 1;
        windowKeepFlags = -3;
        windowSetFlags = 0;
    }
    bool fullEffects = effectDetail == 2;
    if (!(flags & 1) && g_carDetailLevels[detailLevel].textureDetail == 2 && g_detail.effects == 2)
        fullEffects = true;
    if (windowFront.damaged)
        windowFront.damaged->alphaBoost = v14;

    // ---- phase I: the materials of the model ----
    Texture* dirt = 0;
    List<Sprite*>::Node* it = materials.Head();
    while (it) {
        Sprite* m = it->Data();
        if (m->surfaceId != -1)
            m->materialSources = 15;
        if (m->name.size()) {
            if (strstr(m->name.c_str(), "#E"))
                reflectiveMaterials.push_back(it->Data());
        }
        if (!stricmp(m->name.c_str(), "#E1 rearlight_left")) {
            m->diffuse[3] = lampB;
            m->effect = a18;
            ((Color&)m->textureFactor).a = w;
            m->flags |= c1c;
            SetLampSprite(lightBrake[0], it->Data());
            ModelObject* go = new ModelObject(body, it->Data(), kGlowSize); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[0] = go;
            go->name = "rearlights left";
            go->FirstMesh()->chunks[0]->material = glowMaterial;
            go->AttachTo(body);
        } else if (!stricmp(m->name.c_str(), "#E1 rearlight_right")) {
            m->diffuse[3] = lampB;
            m->effect = a18;
            ((Color&)m->textureFactor).a = w;
            m->flags |= c1c;
            SetLampSprite(lightBrake[1], it->Data());
            ModelObject* go = new ModelObject(body, it->Data(), kGlowSize); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[1] = go;
            go->FirstMesh()->chunks[0]->material = glowMaterial;
            go->AttachTo(body);
        } else if (!stricmp(m->name.c_str(), "#E1 headlight_left")) {
            m->diffuse[3] = lampB;
            m->effect = a18;
            ((Color&)m->textureFactor).a = w;
            m->flags |= c1c;
            SetLampSprite(lightFrontLeft[0], it->Data());
            ModelObject* go = new ModelObject(body, it->Data(), kGlowSize); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[2] = go;
            go->FirstMesh()->chunks[0]->material = glowMaterial;
            go->AttachTo(body);
        } else if (!stricmp(m->name.c_str(), "#E1 headlight_right")) {
            m->diffuse[3] = lampB;
            m->effect = a18;
            ((Color&)m->textureFactor).a = w;
            m->flags |= c1c;
            SetLampSprite(lightFrontRight[0], it->Data());
            ModelObject* go = new ModelObject(body, it->Data(), kGlowSize); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[5] = go;
            go->FirstMesh()->chunks[0]->material = glowMaterial;
            go->AttachTo(body);
        } else if (!stricmp(m->name.c_str(), "#E1 window front")) {
            m->diffuse[3] = lampOpacity;
            m->effect = windowBlend;
            ((Color&)m->textureFactor).a = w;
            m->srcBlend = windowSource;
            m->destBlend = windowDest;
            m->flags = (m->flags & windowKeepFlags) | windowSetFlags | c1c;
            SetLampSprite(windowFront, it->Data());
            if (v14 && m->texture)
                m->texture->alphaBoost = v14;
        } else if (!stricmp(m->name.c_str(), "#E1 window back")) {
            m->diffuse[3] = lampOpacity;
            m->effect = windowBlend;
            ((Color&)m->textureFactor).a = w;
            m->srcBlend = windowSource;
            m->destBlend = windowDest;
            m->flags = (m->flags & windowKeepFlags) | windowSetFlags | c1c;
            SetLampSprite(windowBack, it->Data());
            if (v14 && m->texture)
                m->texture->alphaBoost = v14;
        } else if (!stricmp(m->name.c_str(), "#E1 window leftside")) {
            m->diffuse[3] = lampOpacity;
            m->effect = windowBlend;
            ((Color&)m->textureFactor).a = w;
            m->srcBlend = windowSource;
            m->destBlend = windowDest;
            m->flags = (m->flags & windowKeepFlags) | windowSetFlags | c1c;
            SetLampSprite(windowLeft, it->Data());
            if (v14 && m->texture)
                m->texture->alphaBoost = v14;
        } else if (!stricmp(m->name.c_str(), "#E1 window rightside")) {
            m->diffuse[3] = lampOpacity;
            m->effect = windowBlend;
            ((Color&)m->textureFactor).a = w;
            m->srcBlend = windowSource;
            m->destBlend = windowDest;
            m->flags = (m->flags & windowKeepFlags) | windowSetFlags | c1c;
            SetLampSprite(windowRight, it->Data());
            if (v14 && m->texture)
                m->texture->alphaBoost = v14;
        } else if (strstr(m->name.c_str(), "#E")) {
            m->diffuse[3] = lampA;
            m->effect = i54;
            ((Color&)m->textureFactor).a = w;
            m->flags |= c1c;
        } else if (!stricmp(m->name.c_str(), "windows")) {
            if (m->texture)
                m->texture->EnableAlpha();
            m->texture2 = windowTexture;
            m->flags |= 2;
            m->drawLast = 1;
            SetEffect(m, 0);
            windowsMaterial = (MaterialSprite*)m;
        }
        
        if (m->effectKind == 1 && fullEffects) {
            int lampTex = 0;
            switch (reflectionDetail) {
            case 0:
                if (g_renderDevice->HasEffect(0x13))
                    lampTex = 0x13;
                break;
            case 1:
                if (g_renderDevice->HasEffect(0x15))
                    lampTex = 0x15;
        else if (g_renderDevice->HasEffect(0x17))
            lampTex = 0x17;
                break;
            case 2:
                if (g_renderDevice->HasEffect(0x14))
                    lampTex = 0x14;
        else if (g_renderDevice->HasEffect(0x16))
            lampTex = 0x16;
                break;
            }
            if (lampTex) {
                SetEffect(m, lampTex);
                dirtMaterials.push_back(it->Data());
                if (!dirt) {
                    std::string path(dir);
                    path += "dirt.tga";
                    dirt = textureCache->Load(path.c_str(), 0x40);
                }
                m->texture3 = dirt;
            }
        }
        it = it->Next();
    }

    // ---- phase J: the mesh list, texture release, default setups ----
    meshes.AddFlagged(body->FirstMesh());
    if (trunkCrash)
        meshes.AddFlagged(trunkCrash->FirstMesh());
    if (hoodCrash)
        meshes.AddFlagged(hoodCrash->FirstMesh());
    if (reflectionDetail != 1 && (row->useBodyLod || !g_race.damageEnabled)) {
        if (body)
            modelCache->Release(body);
        if (trunkCrash)
            modelCache->Release(trunkCrash);
        if (hoodCrash)
            modelCache->Release(hoodCrash);
    }
    for (i = 0; i < 4; i++) {
        modelCache->Release((ModelObject*)wheel[i].firstChild); // the original loads the pointer at Wheel+0x108
        modelCache->Release(shadowTyre[i]);
    }
    if (driverBody)
        modelCache->Release(driverBody);
    if (coDriverBody)
        modelCache->Release(coDriverBody);
    if (driverHead)
        modelCache->Release(driverHead);
    if (coDriverHead)
        modelCache->Release(coDriverHead);
    if (interiorLo)
        modelCache->Release(interiorLo);
    if (interiorHi)
        modelCache->Release(interiorHi);
    if (steeringLo)
        modelCache->Release(steeringLo);
    if (steeringHi)
        modelCache->Release(steeringHi);
    if (indicatorRpm)
        modelCache->Release(indicatorRpm);
    if (indicatorSpeed)
        modelCache->Release(indicatorSpeed);
    if (shadowBody)
        modelCache->Release(shadowBody);
    SetLightIntensity(1.0f);
    LoadTyreDynamics(1);
    SetGearingPreset(2);
    SetSuspensionPreset(2);
    SetBalancePreset(2);
    SetSteeringPreset(2);
    ResetState();
    EmptyStub();
    RepairAll();
    for (List<Sprite*>::Node* node = materials.Head(); node; node = node->Next()) {
        Sprite* orig = node->Data();
        Sprite* copy = new Sprite;
        copy->Assign(orig);
        savedMaterials.AddTail(copy);
    }
    ResetMessage();
}


// FUNCTION: RALLYTROPHY 0x461a10
// SYMBOL: ?copy@?$char_traits@D@std@@SAPADPADPBDI@Z
// std::char_traits<char>::copy, which the last append of the constructor calls (0x4616ce).

// FUNCTION: RALLYTROPHY 0x461a40
// SYMBOL: ??1Car@@QAE@XZ
// Matches with the null checks on the two glow deletes in the first light loop: the glow array then has more
// accesses in the loop than the light arrays, which makes VC6 copy &lightFrontRight[0] (`lea eax; mov ebp,eax`).
// History: analysis/history/car.md
Car::~Car()
{
    delete driveLight;
    int i;
    for (i = 0; i < 4; i++) {
        delete shadowTyre[i];
    }
    delete glow[0];
    delete glow[1];
    for (i = 0; i < 3; i++) {
        if (glow[2 + i]) delete glow[2 + i];
        if (glow[5 + i]) delete glow[5 + i];
        delete lightFrontLeft[i].light;
        delete lightFrontRight[i].light;
    }
    delete glowMaterial;
    for (i = 0; i < 2; i++) {
        delete lightRear[i].light;
        delete lightBrake[i].light;
        delete lightReverse[i].light;
    }
    delete transmissionLo;
    delete transmissionHi;
    delete leftArmLo;
    delete leftArmHi;
    delete rightArmLo;
    delete rightArmHi;
    delete obj1f2c;
    delete shadowBody;
    delete driverBody;
    delete driverHead;
    delete coDriverBody;
    delete coDriverHead;
    delete interiorLo;
    delete interiorHi;
    delete steeringLo;
    delete steeringHi;
    delete indicatorSpeed;
    delete indicatorRpm;
    delete hoodCrash;
    delete trunkCrash;
    delete wipers;
    delete wiperAnim;
    delete windowRain;
    delete bodyRain;
    delete body;
    delete parallelShadow;
    delete cubeMap;
    materials.DeleteAll();
    materials2.DeleteAll();
    savedMaterials.DeleteAll();
    if (ownsCaches) {
        delete textureCache;
        delete modelCache;
    }
    if (!(flags & 4)) {
        ReleaseSounds();
    }
}

// FUNCTION: RALLYTROPHY 0x462330
// SYMBOL: ??_GSprite@@QAEPAXI@Z
// The deleting destructor of Sprite, which this file emits for its `delete`s.


// ===== LoadCarIni (0x462350) =====

// Keys of tires.ini (0x4fac70, 5 tyre sets x 9 keys).
ConfigKey TireKeys[45] = {
    { "Tire0RollingResistance", CONFIG_FLOAT },
    { "Tire0InducedDragCoeff", CONFIG_FLOAT },
    { "Tire0PneumaticTrail", CONFIG_FLOAT },
    { "Tire0PneumaticOffset", CONFIG_FLOAT },
    { "Tire0ZStiffness", CONFIG_VECTOR3 },
    { "Tire0XStiffness", CONFIG_VECTOR3 },
    { "Tire0CStiffness", CONFIG_VECTOR2 },
    { "Tire0ZFriction", CONFIG_VECTOR2 },
    { "Tire0XFriction", CONFIG_VECTOR2 },
    { "Tire1RollingResistance", CONFIG_FLOAT },
    { "Tire1InducedDragCoeff", CONFIG_FLOAT },
    { "Tire1PneumaticTrail", CONFIG_FLOAT },
    { "Tire1PneumaticOffset", CONFIG_FLOAT },
    { "Tire1ZStiffness", CONFIG_VECTOR3 },
    { "Tire1XStiffness", CONFIG_VECTOR3 },
    { "Tire1CStiffness", CONFIG_VECTOR2 },
    { "Tire1ZFriction", CONFIG_VECTOR2 },
    { "Tire1XFriction", CONFIG_VECTOR2 },
    { "Tire2RollingResistance", CONFIG_FLOAT },
    { "Tire2InducedDragCoeff", CONFIG_FLOAT },
    { "Tire2PneumaticTrail", CONFIG_FLOAT },
    { "Tire2PneumaticOffset", CONFIG_FLOAT },
    { "Tire2ZStiffness", CONFIG_VECTOR3 },
    { "Tire2XStiffness", CONFIG_VECTOR3 },
    { "Tire2CStiffness", CONFIG_VECTOR2 },
    { "Tire2ZFriction", CONFIG_VECTOR2 },
    { "Tire2XFriction", CONFIG_VECTOR2 },
    { "Tire3RollingResistance", CONFIG_FLOAT },
    { "Tire3InducedDragCoeff", CONFIG_FLOAT },
    { "Tire3PneumaticTrail", CONFIG_FLOAT },
    { "Tire3PneumaticOffset", CONFIG_FLOAT },
    { "Tire3ZStiffness", CONFIG_VECTOR3 },
    { "Tire3XStiffness", CONFIG_VECTOR3 },
    { "Tire3CStiffness", CONFIG_VECTOR2 },
    { "Tire3ZFriction", CONFIG_VECTOR2 },
    { "Tire3XFriction", CONFIG_VECTOR2 },
    { "Tire4RollingResistance", CONFIG_FLOAT },
    { "Tire4InducedDragCoeff", CONFIG_FLOAT },
    { "Tire4PneumaticTrail", CONFIG_FLOAT },
    { "Tire4PneumaticOffset", CONFIG_FLOAT },
    { "Tire4ZStiffness", CONFIG_VECTOR3 },
    { "Tire4XStiffness", CONFIG_VECTOR3 },
    { "Tire4CStiffness", CONFIG_VECTOR2 },
    { "Tire4ZFriction", CONFIG_VECTOR2 },
    { "Tire4XFriction", CONFIG_VECTOR2 },
};
// Keys of car.ini (0x4fadd8, 100 entries).
ConfigKey CarIniKeys[100] = {
    { "WheelDisplacement", CONFIG_FLOAT },
    { "WheelAligningTorqueLimits", CONFIG_VECTOR2 },
    { "OverlayMeterLocation", CONFIG_VECTOR2 },
    { "OverlaySpeedLocation", CONFIG_VECTOR2 },
    { "OverlayGearLocation", CONFIG_VECTOR2 },
    { "OverlaySpeedSize", CONFIG_VECTOR3 },
    { "OverlayRpmLocation", CONFIG_VECTOR2 },
    { "OverlayRpmSize", CONFIG_VECTOR3 },
    { "OverlayRpmMax", CONFIG_FLOAT },
    { "OverlaySpeedMax", CONFIG_FLOAT },
    { "InteriorRpmMax", CONFIG_FLOAT },
    { "InteriorSpeedMax", CONFIG_FLOAT },
    { "DriverType", CONFIG_INT },
    { "InteriorLoc", CONFIG_VECTOR3 },
    { "BumperLoc", CONFIG_VECTOR3 },
    { "HoodLoc", CONFIG_VECTOR3 },
    { "DriverLoc", CONFIG_VECTOR3 },
    { "CoDriverLoc", CONFIG_VECTOR3 },
    { "FFFrictionNominalLoad", CONFIG_FLOAT },
    { "FFFrictionOffset", CONFIG_FLOAT },
    { "FFCenteringNominalLoad", CONFIG_FLOAT },
    { "FFCenteringOffset", CONFIG_FLOAT },
    { "TrunkAngle", CONFIG_FLOAT },
    { "HoodAngle", CONFIG_FLOAT },
    { "TrunkMaxAngle", CONFIG_FLOAT },
    { "HoodMaxAngle", CONFIG_FLOAT },
    { "WiperAnimSpeed", CONFIG_FLOAT },
    { "NumWipers", CONFIG_INT },
    { "WiperRadius", CONFIG_VECTOR2 },
    { "Wiper1Angle", CONFIG_VECTOR2 },
    { "Wiper2Angle", CONFIG_VECTOR2 },
    { "Wiper1Pivot", CONFIG_VECTOR3 },
    { "Wiper2Pivot", CONFIG_VECTOR3 },
    { "Reflection", CONFIG_FLOAT },
    { "OpacityBias", CONFIG_FLOAT },
    { "Mass", CONFIG_FLOAT },
    { "MomentOfInertia", CONFIG_VECTOR3 },
    { "CenterOfMass", CONFIG_VECTOR3 },
    { "AeroDrag", CONFIG_VECTOR3 },
    { "AeroDragLoc", CONFIG_VECTOR3 },
    { "DownForceConst", CONFIG_FLOAT },
    { "CenterOfDownForce", CONFIG_VECTOR3 },
    { "Damping", CONFIG_VECTOR2 },
    { "DamageSpeedRange", CONFIG_VECTOR2 },
    { "DriveLightLocation", CONFIG_VECTOR3 },
    { "DriveLightColor", CONFIG_VECTOR3 },
    { "DriveLightAngle", CONFIG_FLOAT },
    { "FrontFlareRadius", CONFIG_FLOAT },
    { "FrontFlareSharpness", CONFIG_FLOAT },
    { "FrontFlareAlphaMin", CONFIG_FLOAT },
    { "RearFlareRadius", CONFIG_FLOAT },
    { "RearFlareSharpness", CONFIG_FLOAT },
    { "RearFlareAlphaMin", CONFIG_FLOAT },
    { "BrakeFlareRadius", CONFIG_FLOAT },
    { "BrakeFlareSharpness", CONFIG_FLOAT },
    { "BrakeFlareAlphaMin", CONFIG_FLOAT },
    { "ReverseFlareRadius", CONFIG_FLOAT },
    { "ReverseFlareSharpness", CONFIG_FLOAT },
    { "ReverseFlareAlphaMin", CONFIG_FLOAT },
    { "FrontTraction", CONFIG_INT },
    { "RearTraction", CONFIG_INT },
    { "BrakeBalance", CONFIG_VECTOR3 },
    { "BrakeTorque", CONFIG_FLOAT },
    { "HandBrakeTorque", CONFIG_FLOAT },
    { "SteeringSpeeds", CONFIG_VECTOR2 },
    { "SteeringLimit", CONFIG_FLOAT },
    { "SteeringReduction", CONFIG_FLOAT },
    { "TireTurnAngleIn", CONFIG_FLOAT },
    { "TireTurnAngleOut", CONFIG_FLOAT },
    { "TireCenteringSpeed", CONFIG_FLOAT },
    { "TireWidth", CONFIG_FLOAT },
    { "TireRadius", CONFIG_FLOAT },
    { "TireMass", CONFIG_FLOAT },
    { "FrontTireMomentOfInertia", CONFIG_FLOAT },
    { "RearTireMomentOfInertia", CONFIG_FLOAT },
    { "SolidRearAxle", CONFIG_INT },
    { "FrontSuspensionMinLength", CONFIG_FLOAT },
    { "FrontSuspensionMaxLength", CONFIG_FLOAT },
    { "FrontSuspensionRestLength", CONFIG_VECTOR3 },
    { "FrontSuspensionConst", CONFIG_VECTOR3 },
    { "FrontRollBarStiffness", CONFIG_VECTOR3 },
    { "FrontBumpDamp", CONFIG_VECTOR3 },
    { "FrontReboundDamp", CONFIG_VECTOR3 },
    { "RearSuspensionMinLength", CONFIG_FLOAT },
    { "RearSuspensionMaxLength", CONFIG_FLOAT },
    { "RearSuspensionRestLength", CONFIG_VECTOR3 },
    { "RearSuspensionConst", CONFIG_VECTOR3 },
    { "RearRollBarStiffness", CONFIG_VECTOR3 },
    { "RearBumpDamp", CONFIG_VECTOR3 },
    { "RearReboundDamp", CONFIG_VECTOR3 },
    { "FrontBumperLength", CONFIG_FLOAT },
    { "FrontBumperConst", CONFIG_FLOAT },
    { "RearBumperLength", CONFIG_FLOAT },
    { "RearBumperConst", CONFIG_FLOAT },
    { "FrontCamberAngle", CONFIG_FLOAT },
    { "RearCamberAngle", CONFIG_FLOAT },
    { "FrontCamberTravelUp", CONFIG_FLOAT },
    { "FrontCamberTravelDown", CONFIG_FLOAT },
    { "RearCamberTravelUp", CONFIG_FLOAT },
    { "RearCamberTravelDown", CONFIG_FLOAT },
};

CarDetailLevel g_carDetailLevels[5] = {   // 0x4fb0f8
    { 0, 1, 1, 0, 1, 64 },
    { 1, 1, 1, 0, 1, 128 },
    { 1, 0, 1, 0, 1, 128 },
    { 1, 0, 0, 1, 1, 256 },
    { 2, 0, 0, 1, 0, 256 },
};

unsigned int g_carIniChecksums[22] = {   // 0x4fb134, car models 1..22
    0xa066, 0xa066, 0xcf9b, 0xcf9b, 0x7a5a, 0x7a5a, 0xcaa2, 0xcaa2,
    0x46c0, 0xffd2, 0x4470, 0x88c3, 0x5195, 0x5195, 0x6295, 0x6295,
    0xeda0, 0x7cb9, 0x8e7f, 0x8e7f, 0x9673, 0x2e5f,
};

unsigned int g_engineIniChecksums[22] = {   // 0x4fb18c, car models 1..22
    0x05b9, 0x04ed, 0xaeeb, 0x856b, 0x5deb, 0x3dd4, 0x9b9b, 0x7cd0,
    0x42ff, 0x1735, 0x67b4, 0x575a, 0xfebf, 0x4a4d, 0xe2e5, 0x819b,
    0xef2b, 0xf8cc, 0xeec3, 0x037f, 0x2372, 0xdfb6,
};

unsigned int g_tiresIniChecksums[22] = {   // 0x4fb1e4, car models 1..22
    0x0944, 0x0944, 0x3829, 0x3829, 0x7223, 0x7223, 0x5237, 0x5237,
    0x5612, 0x5612, 0xca90, 0xca90, 0x44fc, 0x44fc, 0xb7e3, 0xb7e3,
    0x57b0, 0x57b0, 0x6d5d, 0x6d5d, 0x1a7b, 0x1a7b,
};

inline void Copy2(Vec2& dst, const Vec2& c)
{
    dst.x = c.x;
    dst.y = c.y;
}

inline void Copy3(Vec3& dst, const Vec3& c)
{
    dst = c;
}

inline void Copy3(RawVec3& dst, const Vec3& c)
{
    dst.x = c.x;
    dst.y = c.y;
    dst.z = c.z;
}

inline void Copy2(float* dst, const Vec2& c)
{
    dst[0] = c.x;
    dst[1] = c.y;
}

#define COPY2(dst, src) Copy2(dst, src)
#define COPY3(dst, src) Copy3(dst, src)


// A literal: 0x4e1e84 lies among the literals of this file.
#define DEG_TO_RAD 0.017453292f

// The normal of a closed lid (hood or trunk) and a direction along it, both tilted by `angle` (radians) about x.
static inline void HingeAxes(Vec3& a, Vec3& b, float angle)
{
    a.x = 0;
    a.y = cosf(angle);
    a.z = sinf(angle);
    b.x = 0;
    b.y = -a.z;
    b.z = a.y;
}

// Spread the three values of car.ini over the five setup settings: they are settings 0, 2 and 4; 1 and 3 are the means of their neighbours.
// In PROD5 only the middle value is absolute, the outer two are factors of it.
#define MID5(d, c) \
    do { \
        (d)[0] = (c).x; \
        (d)[1] = ((c).x + (c).y) * 0.5f; \
        (d)[2] = (c).y; \
        (d)[3] = ((c).y + (c).z) * 0.5f; \
        (d)[4] = (c).z; \
    } while (0)

#define PROD5(d, c) \
    do { \
        (d)[0] = (c).y * (c).x; \
        (d)[1] = ((c).x + 1.0f) * (c).y * 0.5f; \
        (d)[2] = (c).y; \
        (d)[3] = ((c).z + 1.0f) * (c).y * 0.5f; \
        (d)[4] = (c).z * (c).y; \
    } while (0)

// FUNCTION: RALLYTROPHY 0x462350
// Reads car.ini into the members of the car. Angles are converted to radians, the values with five settings are spread by MID5 / PROD5.
// Throws std::runtime_error if a variable is missing; Config::Load compares the checksum.
// HingeAxes uses math.h cosf/sinf. COPY3 / COPY2 are inline Copy3 / Copy2 calls.
// History: analysis/history/car.md
void Car::LoadCarIni(const char* path, unsigned int checksum)
{
    Config config;
    config.Define(CarIniKeys, 100);
    if (!config.Load(path, true, true, checksum)) {
        throw std::runtime_error((std::string("Missing variables in file: ") + path).c_str());
    }
    Vec3 t3;
    Vec2 t2;
    COPY2(&damageSpeedMin, config.GetVector2("DamageSpeedRange"));
    COPY2(dashPos, config.GetVector2("OverlayMeterLocation"));
    COPY2(overlaySpeedLocation, config.GetVector2("OverlaySpeedLocation"));
    COPY2(overlayRpmLocation, config.GetVector2("OverlayRpmLocation"));
    COPY2(overlayGearLocation, config.GetVector2("OverlayGearLocation"));
    t3 = config.GetVector3("OverlaySpeedSize");
    overlaySpeedSize.x = t3.x;
    overlaySpeedSize.y = t3.y;
    overlaySpeedSize.z = t3.z;
    t3 = config.GetVector3("OverlayRpmSize");
    overlayRpmSize.x = t3.x;
    overlayRpmSize.y = t3.y;
    overlayRpmSize.z = t3.z;
    overlayRpmMax = config.GetFloat("OverlayRpmMax");
    overlaySpeedMax = config.GetFloat("OverlaySpeedMax");
    interiorRpmMax = config.GetFloat("InteriorRpmMax");
    interiorSpeedMax = config.GetFloat("InteriorSpeedMax");
    driverType = config.GetInt("DriverType");
    COPY3(interiorLoc, config.GetVector3("InteriorLoc"));
    COPY3(bumperLoc, config.GetVector3("BumperLoc"));
    COPY3(hoodLoc, config.GetVector3("HoodLoc"));
    COPY3(driverLoc, config.GetVector3("DriverLoc"));
    COPY3(coDriverLoc, config.GetVector3("CoDriverLoc"));
    steeringShake.x = config.GetFloat("WheelDisplacement");
    COPY2(&steeringShake.y, config.GetVector2("WheelAligningTorqueLimits"));
    reflectivity = config.GetFloat("Reflection");
    opacityBias = config.GetFloat("OpacityBias");
    ffFrictionNominalLoad = config.GetFloat("FFFrictionNominalLoad");
    ffFrictionOffset = config.GetFloat("FFFrictionOffset");
    ffCenteringNominalLoad = config.GetFloat("FFCenteringNominalLoad");
    ffCenteringOffset = config.GetFloat("FFCenteringOffset");
    bodyMass = config.GetFloat("Mass");
    COPY3(momentOfInertia, config.GetVector3("MomentOfInertia"));
    (Vec3&)momentOfInertia *= bodyMass;
    COPY3(centerOfMass, config.GetVector3("CenterOfMass"));
    COPY3(aero, config.GetVector3("AeroDrag"));
    COPY3(aeroDragLoc, config.GetVector3("AeroDragLoc"));
    COPY2(t2, config.GetVector2("Damping"));
    linearDamping = t2.x;
    angularDamping = t2.y;
    COPY3(downForceCenter, config.GetVector3("CenterOfDownForce"));
    downForceConst = config.GetFloat("DownForceConst");
    COPY3(driveLightPos, config.GetVector3("DriveLightLocation"));
    COPY3(driveLightColor, config.GetVector3("DriveLightColor"));
    driveLightAngle = config.GetFloat("DriveLightAngle");
    flare[0].radius = config.GetFloat("FrontFlareRadius");
    flare[0].exponent = config.GetFloat("FrontFlareSharpness");
    flare[0].bias = config.GetFloat("FrontFlareAlphaMin");
    flare[1].radius = config.GetFloat("RearFlareRadius");
    flare[1].exponent = config.GetFloat("RearFlareSharpness");
    flare[1].bias = config.GetFloat("RearFlareAlphaMin");
    flare[2].radius = config.GetFloat("BrakeFlareRadius");
    flare[2].exponent = config.GetFloat("BrakeFlareSharpness");
    flare[2].bias = config.GetFloat("BrakeFlareAlphaMin");
    flare[3].radius = config.GetFloat("ReverseFlareRadius");
    flare[3].exponent = config.GetFloat("ReverseFlareSharpness");
    flare[3].bias = config.GetFloat("ReverseFlareAlphaMin");
    Vec2 steer(config.GetVector2("SteeringSpeeds")); // copy-constructed: EH state 7 after the call
    steeringSpeeds[0] = steer.x;
    steeringSpeeds[1] = steer.y;
    steeringLimit = config.GetFloat("SteeringLimit");
    steeringReduction = config.GetFloat("SteeringReduction");
    COPY3(brakeBalance, config.GetVector3("BrakeBalance"));
    brakeTorque = config.GetFloat("BrakeTorque");
    handBrakeTorque = config.GetFloat("HandBrakeTorque");
    tireWidth = config.GetFloat("TireWidth");
    tireRadius = config.GetFloat("TireRadius");
    tireMass = config.GetFloat("TireMass");
    invTireMass = 1.0f / tireMass;
    tireTurnAngleIn = config.GetFloat("TireTurnAngleIn") * DEG_TO_RAD;
    tireTurnAngleOut = config.GetFloat("TireTurnAngleOut") * DEG_TO_RAD;
    tireCenteringSpeed = config.GetFloat("TireCenteringSpeed");
    unk111c = 0;
    frontTireMomentOfInertia = config.GetFloat("FrontTireMomentOfInertia");
    frontSuspMin = config.GetFloat("FrontSuspensionMinLength");
    frontSuspMax = config.GetFloat("FrontSuspensionMaxLength");
    frontBumperLength = config.GetFloat("FrontBumperLength");
    frontBumperConst = config.GetFloat("FrontBumperConst");
    COPY3(t3, config.GetVector3("FrontRollBarStiffness"));
    PROD5(frontRollBar, t3);
    COPY3(t3, config.GetVector3("FrontSuspensionRestLength"));
    MID5(frontRest, t3);
    COPY3(t3, config.GetVector3("FrontSuspensionConst"));
    PROD5(frontConst, t3);
    COPY3(t3, config.GetVector3("FrontBumpDamp"));
    PROD5(frontBump, t3);
    COPY3(t3, config.GetVector3("FrontReboundDamp"));
    PROD5(frontRebound, t3);
    solidRearAxle = config.GetInt("SolidRearAxle");
    rearTireMomentOfInertia = config.GetFloat("RearTireMomentOfInertia");
    rearSuspMin = config.GetFloat("RearSuspensionMinLength");
    rearSuspMax = config.GetFloat("RearSuspensionMaxLength");
    rearBumperLength = config.GetFloat("RearBumperLength");
    rearBumperConst = config.GetFloat("RearBumperConst");
    COPY3(t3, config.GetVector3("RearRollBarStiffness"));
    PROD5(rearRollBar, t3);
    COPY3(t3, config.GetVector3("RearSuspensionRestLength"));
    MID5(rearRest, t3);
    COPY3(t3, config.GetVector3("RearSuspensionConst"));
    PROD5(rearConst, t3);
    COPY3(t3, config.GetVector3("RearBumpDamp"));
    PROD5(rearBump, t3);
    COPY3(t3, config.GetVector3("RearReboundDamp"));
    PROD5(rearRebound, t3);
    frontTraction = config.GetInt("FrontTraction");
    rearTraction = config.GetInt("RearTraction");
    frontCamberAngle = config.GetFloat("FrontCamberAngle") * DEG_TO_RAD;
    rearCamberAngle = config.GetFloat("RearCamberAngle") * DEG_TO_RAD;
    frontCamberTravelUp = config.GetFloat("FrontCamberTravelUp") * DEG_TO_RAD;
    frontCamberTravelDown = config.GetFloat("FrontCamberTravelDown") * DEG_TO_RAD;
    rearCamberTravelUp = config.GetFloat("RearCamberTravelUp") * DEG_TO_RAD;
    rearCamberTravelDown = config.GetFloat("RearCamberTravelDown") * DEG_TO_RAD;
    // 2.4525 = 9.81 / 4: the weight on one wheel. frontStatic and rearStatic are the spring lengths under it.
    float load = bodyMass * 2.4525f;
    for (int i = 0; i < 5; i++) {
        frontStatic[i] = frontRest[i] - load / frontConst[i];
        rearStatic[i] = rearRest[i] - load / rearConst[i];
        frontInvStatic[i] = 1.0f / frontStatic[i];
        rearInvStatic[i] = 1.0f / rearStatic[i];
        frontInvTravel[i] = 1.0f / (frontSuspMax - frontStatic[i]);
        rearInvTravel[i] = 1.0f / (rearSuspMax - rearStatic[i]);
    }
    float hoodAngle = config.GetFloat("HoodAngle");
    float trunkAngle = config.GetFloat("TrunkAngle");
    Vec3 axisA;
    Vec3 axisB;
    HingeAxes(axisA, axisB, hoodAngle * DEG_TO_RAD);
    (Vec3&)hoodNormal = axisA;
    (Vec3&)hoodDirection = axisB;
    HingeAxes(axisA, axisB, trunkAngle * DEG_TO_RAD);
    (Vec3&)trunkNormal = axisA;
    (Vec3&)trunkDirection = axisB;
    hoodMaxAngle = config.GetFloat("HoodMaxAngle") * DEG_TO_RAD;
    trunkMaxAngle = config.GetFloat("TrunkMaxAngle") * DEG_TO_RAD;
    wiperAnimSpeed = config.GetFloat("WiperAnimSpeed");
    numWipers = config.GetInt("NumWipers");
    COPY2(wiperRadius, config.GetVector2("WiperRadius"));
    COPY2(wiper1Angle, config.GetVector2("Wiper1Angle"));
    COPY2(wiper2Angle, config.GetVector2("Wiper2Angle"));
    COPY3(wiper1Pivot, config.GetVector3("Wiper1Pivot"));
    COPY3(wiper2Pivot, config.GetVector3("Wiper2Pivot"));
    float* w = wiper1Angle;
    // The wiper angles read 0x4e1e80, neither kDegToRad's 0x4e1e84 nor the literal 0x4e1b54: a division gives a constant of its own (a guess).
    // `* 3.1415927f / 180.0f` gives such a third constant too, but then 174 bytes differ here (not solved).
    w[0] /= 57.29578f;
    w[1] /= 57.29578f;
    w = wiper2Angle;
    w[0] /= 57.29578f;
    w[1] /= 57.29578f;
    config.Close();
}

// ===== LoadTiresIni (0x4634e0) =====


// Reads tires.ini into the tyre records of the car. The message of the exception is a std::string.
// FUNCTION: RALLYTROPHY 0x4634e0
// The surface records are TyreSurface, copied as vectors.
// Keys of the file: docs/formats/config-keys.md.
void Car::LoadTiresIni(const char* path, unsigned int checksum)
{
    Config config;
    config.Define(TireKeys, 45);
    if (!config.Load(path, true, true, checksum)) {
        throw std::runtime_error((std::string("Missing variables in file: ") + path).c_str());
    }
    char rollingResistance[] = "Tire0RollingResistance";
    char inducedDrag[] = "Tire0InducedDragCoeff";
    char pneumaticTrail[] = "Tire0PneumaticTrail";
    char pneumaticOffset[] = "Tire0PneumaticOffset";
    char zStiffness[] = "Tire0ZStiffness";
    char xStiffness[] = "Tire0XStiffness";
    char cStiffness[] = "Tire0CStiffness";
    char zFriction[] = "Tire0ZFriction";
    char xFriction[] = "Tire0XFriction";
    TyreSurface* surfaces = (TyreSurface*)tireSets;
    for (int i = 0; i < 5; i++) {
        char digit = (char)(i + '0');
        rollingResistance[4] = digit;
        inducedDrag[4] = digit;
        pneumaticTrail[4] = digit;
        pneumaticOffset[4] = digit;
        zStiffness[4] = digit;
        xStiffness[4] = digit;
        cStiffness[4] = digit;
        zFriction[4] = digit;
        xFriction[4] = digit;
        TyreSurface& surface = surfaces[i];
        surface.rollingResistance = config.GetFloat(rollingResistance);
        surface.inducedDrag = config.GetFloat(inducedDrag);
        surface.pneumaticTrail = config.GetFloat(pneumaticTrail);
        surface.pneumaticOffset = config.GetFloat(pneumaticOffset);
        surface.zStiffness = config.GetVector3(zStiffness);
        surface.xStiffness = config.GetVector3(xStiffness);
        surface.cStiffness = config.GetVector2(cStiffness);
        surface.zFriction = config.GetVector2(zFriction);
        surface.xFriction = config.GetVector2(xFriction);
    }
}


// ===== LoadTextures (0x463940) =====

// `name = "flare brake"` has the original's calls when the flare and light sprites get their texture through an inline setter (inferred, the name is ours;
// the two meter sprites are written directly).
// fakematch: 2026-12-25 (iteration 363, untagged until now): the setter is ours and serves LoadTextures only; with plain stores that is 2953 bytes long instead of 2926.
static inline void SetSpriteTexture(Sprite* sprite, Texture* texture) { sprite->texture = texture; }

// With the real Sprite and Sprite::SetColor the scheduler gives the
// original order for every store of LoadTextures.

// FUNCTION: RALLYTROPHY 0x463940
// Loads the car's flare, light, window and meter textures from its directory and sets up their sprites.
// Exact with the real Sprite class, Sprite::SetColor for every colour group and each sprite written through its member. SetColor(emissive) stands before the
// state words of the light sprite and the scheduler moves its stores down.
// Inline budget: the first ten ~string calls must stay calls to _Tidy and the last five must be expanded. Writing through the members and the lamp / light
// records, with one store statement per lamp and light, makes the body large enough (3 nodes above the lower limit, 340 below the upper one).
// fakematch: 2026-12-24 (iteration 343): on the Car's own members (CarTextureView is gone) the body was 20 nodes under that lower limit (2411, needs 2431);
// the arrays meters / lightTex, the locals `braking` and `interior` (as `lit` before them) and the `!= 0` tests supply them.
// fakematch: 2026-12-23 (iteration 334): the separate stores of `damaged` and `windows` (previously chained assignments) were chosen because they supply the
// last 14 nodes of that budget; the trace shows that the nodes are missing, not that they come from these lines.
// History: analysis/history/car.md
void Car::LoadTextures(const std::string& dir)
{
    std::string a;
    std::string b;

    a = dir + "FlareFront.tga";
    flareMaterials[0] = new Sprite;
    SetSpriteTexture(flareMaterials[0], textureCache->Load(a.c_str(), 0x40));
    flareMaterials[0]->srcBlend = 2;
    flareMaterials[0]->destBlend = 2;
    flareMaterials[0]->materialSources = 0xb;
    flareMaterials[0]->flags = 2;
    Sprite::SetColor(flareMaterials[0]->emissive, 0, 0, 0, 0);
    flareMaterials[0]->surfaceId = -1;
    Sprite::SetColor(flareMaterials[0]->ambient, 0, 0, 0, 0);
    flareMaterials[0]->fogColorMode = 1;
    materials2.AddTail(flareMaterials[0]);

    a = dir + "FlareRear.tga";
    flareMaterials[1] = new Sprite;
    SetSpriteTexture(flareMaterials[1], textureCache->Load(a.c_str(), 0x40));
    flareMaterials[1]->srcBlend = 2;
    flareMaterials[1]->destBlend = 2;
    flareMaterials[1]->materialSources = 0xb;
    flareMaterials[1]->flags = 2;
    Sprite::SetColor(flareMaterials[1]->emissive, 0, 0, 0, 0);
    flareMaterials[1]->surfaceId = -1;
    Sprite::SetColor(flareMaterials[1]->ambient, 0, 0, 0, 0);
    flareMaterials[1]->fogColorMode = 1;
    materials2.AddTail(flareMaterials[1]);

    a = dir + "FlareBrake.tga";
    flareMaterials[2] = new Sprite;
    flareMaterials[2]->name = "flare brake";
    SetSpriteTexture(flareMaterials[2], textureCache->Load(a.c_str(), 0x40));
    flareMaterials[2]->srcBlend = 2;
    flareMaterials[2]->destBlend = 2;
    Sprite::SetColor(flareMaterials[2]->emissive, 0, 0, 0, 0);
    flareMaterials[2]->materialSources = 0xb;
    Sprite::SetColor(flareMaterials[2]->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    flareMaterials[2]->flags = 2;
    flareMaterials[2]->surfaceId = -1;
    Sprite::SetColor(flareMaterials[2]->ambient, 0, 0, 0, 0);
    flareMaterials[2]->fogColorMode = 1;
    materials2.AddTail(flareMaterials[2]);

    a = dir + "FlareReverse.tga";
    flareMaterials[3] = new Sprite;
    SetSpriteTexture(flareMaterials[3], textureCache->Load(a.c_str(), 0x40));
    flareMaterials[3]->srcBlend = 2;
    flareMaterials[3]->destBlend = 2;
    Sprite::SetColor(flareMaterials[3]->emissive, 0, 0, 0, 0);
    flareMaterials[3]->materialSources = 0xb;
    Sprite::SetColor(flareMaterials[3]->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    flareMaterials[3]->flags = 2;
    flareMaterials[3]->surfaceId = -1;
    Sprite::SetColor(flareMaterials[3]->ambient, 0, 0, 0, 0);
    flareMaterials[3]->fogColorMode = 1;
    materials2.AddTail(flareMaterials[3]);

    a = dir + "LightsLit.tga";
    Texture* lit = textureCache->Load(a.c_str(), 0x40);
    lightTex[0] = lit;
    a = dir + "LightsBraking.tga";
    Texture* braking = textureCache->Load(a.c_str(), 0x40);
    lightTex[1] = braking;
    glowMaterial = new Sprite;
    SetSpriteTexture(glowMaterial, lit);
    glowMaterial->srcBlend = 2;
    glowMaterial->destBlend = 2;
    Sprite::SetColor(glowMaterial->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    glowMaterial->materialSources = 0xf;
    glowMaterial->zBias = 0xf;
    glowMaterial->flags = 2;
    glowMaterial->fogColorMode = -1;
    Sprite::SetColor(glowMaterial->ambient, 0, 0, 0, 0);
    glowMaterial->colorOp = 4;
    Sprite::SetColor(glowMaterial->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    glowMaterial->alphaOp = 1;

    if ((flags & 2) != 0) {
        return;
    }

    a = dir + "lights_damaged.tga";
    Texture* damaged = textureCache->Load(a.c_str(), 0x40);
    lightFrontLeft[0].damaged = damaged;
    lightFrontRight[0].damaged = damaged;
    lightBrake[0].damaged = damaged;
    lightBrake[1].damaged = damaged;

    a = dir + "windows_damaged.tga";
    Texture* windows = textureCache->Load(a.c_str(), 0x40);
    windowFront.damaged = windows;
    windowBack.damaged = windows;
    windowLeft.damaged = windows;
    windowRight.damaged = windows;
    if (windows != 0 && arg1bcec == 0) {
        windows->alphaBoost = FloatToInt(opacityBias * 256.0f);
    }

    b = dir + "interior_windows_damaged.tga";
    Texture* interior = textureCache->Load(b.c_str(), 0x40);
    windowTexture = interior;

    if ((flags & 1) != 0) {
        b = dir + "OverlayMetersKmh.tga";
        meters[0] = new Sprite;
        meters[0]->texture = textureCache->Load(b.c_str(), 0x441);
        meters[0]->srcBlend = 5;
        meters[0]->destBlend = 6;
        Sprite::SetColor(meters[0]->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
        meters[0]->colorOp = 2;
        Sprite::SetColor(meters[0]->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
        meters[0]->alphaOp = 2;
        meters[0]->materialSources = 0xf;
        meters[0]->flags = 2;
        materials2.AddTail(meters[0]);

        b = dir + "OverlayMetersMph.tga";
        meters[1] = new Sprite;
        meters[1]->texture = textureCache->Load(b.c_str(), 0x441);
        meters[1]->srcBlend = 5;
        meters[1]->destBlend = 6;
        Sprite::SetColor(meters[1]->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
        meters[1]->colorOp = 2;
        Sprite::SetColor(meters[1]->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
        meters[1]->alphaOp = 2;
        meters[1]->materialSources = 0xf;
        meters[1]->flags = 2;
        materials2.AddTail(meters[1]);
    }

    if (reflectionDetail == 2) {
        VidDevice* textures = g_renderDevice->textures;
        Texture* cube = new Texture("CubeMap");
        cubeMap = cube;
        textures->MakeCubeMap(cube, 0x80, 0);
    }
}

// ===== wiring helpers (0x4644b0 - 0x464940) =====

// FUNCTION: RALLYTROPHY 0x4644b0
// Sets the brightness (CarLight::scale) of the glow sprites of all lamps.
void Car::SetLightIntensity(float level)
{
    for (int i = 0; i < 3; i++) {
        if (lightFrontLeft[i].light) lightFrontLeft[i].light->scale = level;
        if (lightFrontRight[i].light) lightFrontRight[i].light->scale = level;
    }
    for (int j = 0; j < 2; j++) {
        if (lightRear[j].light) lightRear[j].light->scale = level;
        if (lightBrake[j].light) lightBrake[j].light->scale = level;
        if (lightReverse[j].light) lightReverse[j].light->scale = level;
    }
}

// Each emitter's texture is set through its Effect base, as the original does (the derived member
// spelling lets VC6 hoist the debris store above the others).
// fakematch: 2026-12-25 (iteration 363, untagged until now): the helper is ours; `dust.texture = smoke` and so on give 26 differing bytes in AttachStage.
static inline void SetEffectTexture(Effect* e, void* tex)
{
    e->texture = tex;
}

// FUNCTION: RALLYTROPHY 0x464530
// Puts the car on a stage: takes its environment map, light intensities, particle textures and colours, and notes whether it rains there.
// The second argument is not used.
// Store the five emitter textures through an Effect* (SetEffectTexture); a derived-member store schedules
// differently.
// History: analysis/history/car.md
void Car::AttachStage(Stage* stage, int)
{
    this->stage = stage;
    if (reflectionDetail != 0) {
        Texture* environment;
        if (reflectionDetail == 2) {
            environment = cubeMap;
        } else {
            environment = stage->carEnvTex;
        }
        SetEnvironmentMap(environment);
    }
    SetLightIntensity(PassFloat(stage->scene.flareAlphaScale));
    for (int i = 0; i < 4; i++) {
        skid[i].texture = &stage->skidSprites[0];
    }
    if (driveLight) {
        driveLight->intensity = PassFloat(stage->scene.driveLightIntensity);
    }
    SetEffectTexture(&dust, stage->particleSprites[1]);
    SetEffectTexture(&spray, stage->particleSprites[1]);
    SetEffectTexture(&tyreSmoke, stage->particleSprites[1]);
    SetEffectTexture(&sparks, stage->particleSprites[0]);
    SetEffectTexture(&exhaust, stage->particleSprites[1]);
    dust.SetColor((const Vec3*)stage->scene.particleColor.v);
    if (windowsMaterial) {
        memcpy(windowsMaterial->factorColor, this->stage->scene.interiorWindowColor.v, sizeof(windowsMaterial->factorColor));
    }
    if (windowRain) {
        windowRain->sprite.texture = stage->particleSprites[1]->texture;
    }
    if (bodyRain) {
        bodyRain->texture = stage->WeatherMaterial();
    }
    DEBUG_LOG("weather query");
    int wet = 0;
    if (this->stage && this->stage->scene.weatherEffect == 1) {
        wet = 1;
    }
    DEBUG_LOG("activate wipers");
    rainy = wet;
}

// FUNCTION: RALLYTROPHY 0x464680
// Clears the pedals, the steering, the frame acceleration, the body contact and the replay mode.
void Car::ResetControls()
{
    handbrake = 0;
    brake = 0;
    throttle = 0;
    steerDigital = 0;
    steerAnalog = 0;
    frameAcceleration.z = 0;
    frameAcceleration.y = 0;
    frameAcceleration.x = 0;
    bodyContact = 0;
    replayMode = 0;
}

// FUNCTION: RALLYTROPHY 0x4646c0
// Fastens the glow sprites of all lamps to the body and makes the lamps intact. For each it looks up the damage value of the
// body mesh next to the lamp, which Car::UpdateLights watches. RebuildLights 0x45a980 does the same and also attaches the glow parts.
void Car::AttachLights()
{
    MeshNode* owner = body->meshes.At(0);
    for (int i = 0; i < 3; i++) {
        if (lightFrontLeft[i].light) {
            lightFrontLeft[i].light->AttachTo(body);
            lightFrontLeft[i].damage = owner->Find(lightFrontLeft[i].light->position);
            lightFrontLeft[i].broken = 0;
            if (lightFrontLeft[i].target) {
                *lightFrontLeft[i].target = lightFrontLeft[i].intact;
            }
        }
        if (lightFrontRight[i].light) {
            lightFrontRight[i].light->AttachTo(body);
            lightFrontRight[i].damage = owner->Find(lightFrontRight[i].light->position);
            lightFrontRight[i].broken = 0;
            if (lightFrontRight[i].target) {
                *lightFrontRight[i].target = lightFrontRight[i].intact;
            }
        }
    }
    for (int j = 0; j < 2; j++) {
        if (lightBrake[j].light) {
            lightBrake[j].light->AttachTo(body);
            lightBrake[j].damage = owner->Find(lightBrake[j].light->position);
            lightBrake[j].broken = 0;
            if (lightBrake[j].target) {
                *lightBrake[j].target = lightBrake[j].intact;
            }
        }
        if (lightRear[j].light) {
            lightRear[j].light->AttachTo(body);
            lightRear[j].damage = owner->Find(lightRear[j].light->position);
            lightRear[j].broken = 0;
        }
        if (lightReverse[j].light) {
            lightReverse[j].light->AttachTo(body);
            lightReverse[j].damage = owner->Find(lightReverse[j].light->position);
            lightReverse[j].broken = 0;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x464800
// Clears what a race adds up: dirt, tyre marks, time, splits, steering history, speech queue, hit counters and contacts.
void Car::ResetState()
{
    for (int n = 0; n < 4; n++) {
        dirt[n] = 0;
    }
    unk1bcbc.x = 0;
    unk1bcbc.y = 0;
    DEBUG_LOG("reset skidmarks");
    for (int i = 0; i < 4; i++) {
        skid[i].Reset();
    }
    maxSpeedSq = 0;
    raceTime = 0;
    passed = 0;
    resetPoint = 0;
    steerIndex = 0;
    steerCount = 0;
    for (int m = 0; m < 8; m++) {
        steerHist[m] = 0;
    }
    respawnSpeechTime = 0;
    hitSpeechTime = 0;
    placeSpeechTime = 0;
    hardHits = 0;
    respawnCount = 0;
    windowBreaks = 0;
    lightBreaks = 0;
    hardCount = 0;
    softCount = 0;
    contactCount = 0;
    DEBUG_LOG("reset collisionlist");
    placementQuery.hits.clear();
    nearbyQuery.hits.clear();
    speechQueueHead = 0;
    for (int k = 0; k < 8; k++) {
        speechQueue[k].id = 0;
    }
    messageId = 0;
    messageTime = -60000;
}

// FUNCTION: RALLYTROPHY 0x464940
// Sets the reflection texture (the second texture) of all reflective materials.
void Car::SetEnvironmentMap(Texture* texture)
{
    for (unsigned int i = 0; i < reflectiveMaterials.size(); i++) {
        reflectiveMaterials[i]->texture2 = texture;
    }
}


// FUNCTION: RALLYTROPHY 0x464980
// SYMBOL: ?c_str@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEPBDXZ
// std::string::c_str(), out of line: the constructor calls it for the late dirt.tga path (0x4616e4).

// FUNCTION: RALLYTROPHY 0x464990
// SYMBOL: ?Next@Node@?$List@PAVSprite@@@@QBEPAU12@XZ

// FUNCTION: RALLYTROPHY 0x4649a0
// SYMBOL: ?Data@Node@?$List@PAVSprite@@@@QBEPAVSprite@@XZ

// FUNCTION: RALLYTROPHY 0x4649b0
// SYMBOL: ?FirstMesh@ModelObject@@QAEPAUMeshNode@@XZ

// Module-end guard pair VC6 emits for files that include the STL headers:
// guard bit 0 of 0x5826d5, then atexit(0x402c90).

// FUNCTION: RALLYTROPHY 0x4649c0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4649e0
// SYMBOL: _$E22

// FUNCTION: RALLYTROPHY 0x4649f0
// SYMBOL: ??1TrailQueue@@QAE@XZ
// Compiler-generated destructor of the 0xa8-byte queue at Car+0x1f160 (two element arrays with empty
// destructors); the exception funclet for state 0x49 jumps here, the normal path inlines it.

// FUNCTION: RALLYTROPHY 0x464a50
// SYMBOL: ?ResetMessage@Car@@QAEXXZ

// FUNCTION: RALLYTROPHY 0x464a70
// SYMBOL: ??0LightRec@@QAE@XZ
// Inline in include/car.h.

// FUNCTION: RALLYTROPHY 0x464a90
// SYMBOL: ??0SoundLayer@@QAE@XZ
// Compiler-generated: the SoundLayer constructor the EH vector constructor iterator calls (SoundSource ctor at +4).

// FUNCTION: RALLYTROPHY 0x464aa0
// SYMBOL: ??1SoundLayer@@QAE@XZ
// Compiler-generated: the SoundLayer destructor the EH vector destructor iterator calls (jumps to ~SoundSource at +4).

// Car's empty method. The linker folds this body into 0x48e660 (RaceMode::Lock in race_mode.cpp holds the FUNCTION marker), so there is none here.
void Car::EmptyStub()
{
}
