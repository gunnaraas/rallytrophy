// Drivetrain (0x46a8a0-0x46bb5f): engine, clutch, gearbox and differential of a Car.
// Formerly src/unk_46a8a0.cpp.
// Map: analysis/range-46a8a0.md section 2. File A of four (0x46bb90 CarSnapshot, 0x46c2c0 Wheel and
// 0x46d720 SpringFollower follow in their own files).
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "drivetrain.h"
// 2026-12-15 (iteration 241): DAT_0056b0c8 is the Game (was the GameView view): the Game class and its remaining prerequisite headers.
#include "menu_screen.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "slot_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"
#include "config_type.h"
#include <math.h>
#include <string.h>
#include <stddef.h>

// 2026-12-24 (iteration 345): constants of this file (the literals 0.5f and 9.549296f have other places in .rdata). Previous lines: commit e4b59d99.
static const float kClutchEngaged = 0.5f;        // 0x4e1ec0
static const float kRadPerSecToRpm = 9.549296f;  // 0x4e1ec4

// File-local view of the Game singleton (DAT_0056b0c8): the game.ini TorqueMultiplier (Game::torqueMultiplier in
// game.h).
// 2026-12-15 (iteration 200): the members of the former CarGameView now live in GameView (include/unk_481390.h):
//     float torqueMultiplier;            // 0x13948c
// 2026-12-15 (iteration 241): was `typedef char AssertCarGameTorque[offsetof(GameView, torqueMultiplier) == 0x13948c ? 1 : -1];` (GameView is Game).
#ifdef RT_LAYOUT_CHECKS
typedef char AssertCarGameTorque[offsetof(Game, torqueMultiplier) == 0x13948c ? 1 : -1];
#endif

// Keys of the car engine ini (0x4fdf30, 58 entries).
ConfigKey DrivetrainKeys[58] = {
    { "InertiaEngine", CONFIG_FLOAT },
    { "InertiaDriveShaft", CONFIG_FLOAT },
    { "EngineFriction", CONFIG_FLOAT },
    { "DifferentialBias", CONFIG_FLOAT },
    { "DifferentialLock", CONFIG_FLOAT },
    { "ClutchReleaseTime", CONFIG_FLOAT },
    { "GearShiftTime", CONFIG_FLOAT },
    { "ClutchEngageTime", CONFIG_FLOAT },
    { "NumGears", CONFIG_INT },
    { "GearRRatio", CONFIG_VECTOR3 },
    { "GearRInertia", CONFIG_FLOAT },
    { "Gear1Ratio", CONFIG_VECTOR3 },
    { "Gear1Inertia", CONFIG_FLOAT },
    { "Gear2Ratio", CONFIG_VECTOR3 },
    { "Gear2Inertia", CONFIG_FLOAT },
    { "Gear3Ratio", CONFIG_VECTOR3 },
    { "Gear3Inertia", CONFIG_FLOAT },
    { "Gear4Ratio", CONFIG_VECTOR3 },
    { "Gear4Inertia", CONFIG_FLOAT },
    { "Gear5Ratio", CONFIG_VECTOR3 },
    { "Gear5Inertia", CONFIG_FLOAT },
    { "Gear6Ratio", CONFIG_VECTOR3 },
    { "Gear6Inertia", CONFIG_FLOAT },
    { "EndRatio", CONFIG_FLOAT },
    { "Gear1ShiftUp", CONFIG_FLOAT },
    { "Gear2ShiftUp", CONFIG_FLOAT },
    { "Gear3ShiftUp", CONFIG_FLOAT },
    { "Gear4ShiftUp", CONFIG_FLOAT },
    { "Gear5ShiftUp", CONFIG_FLOAT },
    { "Gear2ShiftDown", CONFIG_FLOAT },
    { "Gear3ShiftDown", CONFIG_FLOAT },
    { "Gear4ShiftDown", CONFIG_FLOAT },
    { "Gear5ShiftDown", CONFIG_FLOAT },
    { "Gear6ShiftDown", CONFIG_FLOAT },
    { "IdleRpm", CONFIG_FLOAT },
    { "TorqueMax", CONFIG_FLOAT },
    { "TorqueCurveParams", CONFIG_INT },
    { "Torque00", CONFIG_VECTOR2 },
    { "Torque01", CONFIG_VECTOR2 },
    { "Torque02", CONFIG_VECTOR2 },
    { "Torque03", CONFIG_VECTOR2 },
    { "Torque04", CONFIG_VECTOR2 },
    { "Torque05", CONFIG_VECTOR2 },
    { "Torque06", CONFIG_VECTOR2 },
    { "Torque07", CONFIG_VECTOR2 },
    { "Torque08", CONFIG_VECTOR2 },
    { "Torque09", CONFIG_VECTOR2 },
    { "Torque10", CONFIG_VECTOR2 },
    { "Torque11", CONFIG_VECTOR2 },
    { "Torque12", CONFIG_VECTOR2 },
    { "Torque13", CONFIG_VECTOR2 },
    { "Torque14", CONFIG_VECTOR2 },
    { "Torque15", CONFIG_VECTOR2 },
    { "Torque16", CONFIG_VECTOR2 },
    { "Torque17", CONFIG_VECTOR2 },
    { "Torque18", CONFIG_VECTOR2 },
    { "Torque19", CONFIG_VECTOR2 },
    { "ExhaustPeakRpm", CONFIG_FLOAT },
};

// The writable key buffer of the Torque00..Torque19 loop (0x4fe100).
static char torqueKey[] = "Torque00";

// FUNCTION: RALLYTROPHY 0x46a8a0
Drivetrain::Drivetrain()
{
    car = 0;
    Reset();
}

// FUNCTION: RALLYTROPHY 0x46a900
Drivetrain::~Drivetrain()
{
}

inline void SetRatio(Vec3* dst, const Vec3& v)
{
    dst->x = v.x;
    dst->y = v.y;
    dst->z = v.z;
}

// FUNCTION: RALLYTROPHY 0x46a920
void Drivetrain::LoadConfig(const char* path, unsigned int checksum)
{
    Config config;
    config.Define(DrivetrainKeys, 58);
    config.Load(path, true, true, checksum);
    inertiaEngine = config.GetFloat("InertiaEngine");
    inertiaDriveShaft = config.GetFloat("InertiaDriveShaft");
    differentialBias = config.GetFloat("DifferentialBias");
    differentialLock = config.GetFloat("DifferentialLock");
    clutchReleaseTime = config.GetFloat("ClutchReleaseTime");
    clutchEngageTime = config.GetFloat("ClutchEngageTime");
    gearShiftTime = config.GetFloat("GearShiftTime");
    numGears = config.GetInt("NumGears");
    SetRatio(&rawRatio[0], config.GetVector3("GearRRatio"));
    SetRatio(&rawRatio[1], config.GetVector3("Gear1Ratio"));
    SetRatio(&rawRatio[2], config.GetVector3("Gear1Ratio"));
    SetRatio(&rawRatio[3], config.GetVector3("Gear2Ratio"));
    SetRatio(&rawRatio[4], config.GetVector3("Gear3Ratio"));
    SetRatio(&rawRatio[5], config.GetVector3("Gear4Ratio"));
    SetRatio(&rawRatio[6], config.GetVector3("Gear5Ratio"));
    SetRatio(&rawRatio[7], config.GetVector3("Gear6Ratio"));
    gearInertia[0] = config.GetFloat("GearRInertia");
    gearInertia[1] = config.GetFloat("Gear1Inertia");
    gearInertia[2] = config.GetFloat("Gear1Inertia");
    gearInertia[3] = config.GetFloat("Gear2Inertia");
    gearInertia[4] = config.GetFloat("Gear3Inertia");
    gearInertia[5] = config.GetFloat("Gear4Inertia");
    gearInertia[6] = config.GetFloat("Gear5Inertia");
    gearInertia[7] = config.GetFloat("Gear6Inertia");
    shiftUp[0] = 0;
    shiftUp[1] = 0;
    shiftUp[2] = config.GetFloat("Gear1ShiftUp");
    shiftUp[3] = config.GetFloat("Gear2ShiftUp");
    shiftUp[4] = config.GetFloat("Gear3ShiftUp");
    shiftUp[5] = config.GetFloat("Gear4ShiftUp");
    shiftUp[6] = config.GetFloat("Gear5ShiftUp");
    shiftUp[7] = 9999999.0f;
    shiftDown[0] = 0;
    shiftDown[1] = 0;
    shiftDown[2] = 1.0f;
    shiftDown[3] = config.GetFloat("Gear2ShiftDown");
    shiftDown[4] = config.GetFloat("Gear3ShiftDown");
    shiftDown[5] = config.GetFloat("Gear4ShiftDown");
    shiftDown[6] = config.GetFloat("Gear5ShiftDown");
    shiftDown[7] = config.GetFloat("Gear6ShiftDown");
    endRatio = config.GetFloat("EndRatio");
    gearing = -1;
    idleRpm = config.GetFloat("IdleRpm");
    float powerScale = g_game->torqueMultiplier;
    torqueMax = config.GetFloat("TorqueMax") * powerScale;
    curvePoints = config.GetInt("TorqueCurveParams");
    engineFriction = config.GetFloat("EngineFriction");
    TorquePoint t;
    for (int i = 0; i < 20; i++) {
        torqueKey[6] = (char)(i / 10 + '0');
        torqueKey[7] = (char)(i % 10 + '0');
        const Vec2& v = config.GetVector2(torqueKey);
        t.rpm = v.x;
        t.torque = v.y;
        curve[i].rpm = t.rpm;
        curve[i].torque = t.torque;
    }
    exhaustPeakRpm = config.GetFloat("ExhaustPeakRpm");
    SetGearing(2);
}

// FUNCTION: RALLYTROPHY 0x46adc0
void Drivetrain::Reset()
{
    effectiveThrottle = 0;
    throttle = 0;
    clutch = 0;
    engineTorque = 0;
    engineSpeed = 0;
    idleRpm = 1200.0f;
    clutchReleaseTime = 0.1f;
    clutchEngageTime = 0.1f;
    gearShiftTime = 0.1f;
    gear = 0;
    targetGear = 0;
    inertiaAtWheels = 0;
    engineFriction = 0.015f;
    shiftState = 0;
}

// FUNCTION: RALLYTROPHY 0x46ae30
void Drivetrain::ResetState()
{
    engineSpeed = idleRpm;
    engineTorque = 0;
    effectiveThrottle = 0;
    throttle = 0;
    clutch = 0;
    targetGear = 0;
    gear = 0;
    shiftState = 0;
}

// 2026-12-24 (iteration 342): the fun_00... declarations (and their linker aliases) that nothing used are gone. Previous lines: commit 1c250117.

// original: FUN_0046ae70
// Vec3Slot built from its three values. The original constructed the spline parameter in one step:
// stores made during construction stay ahead of the Spline argument loads (plain member stores sink to the call).
// File-local because a constructor added to Vec3Slot in race.h shifts SnowFall::SnowFall (snow_fall.cpp).
struct SplineParam : Vec3Slot {
    SplineParam(float a, float b, float c) { x = a; y = b; z = c; }
};

// FUNCTION: RALLYTROPHY 0x46ae70
// Build u with a three-float constructor `SplineParam u(x, x * x, x * x * x)` (file-local; on Vec3Slot it breaks
// SnowFall::SnowFall). `float x = ...;` is declared before `u`.
// History: analysis/history/drivetrain.md
float Drivetrain::TorqueAtRpm(float rpm)
{
    int last = curvePoints - 1;
    int i = 0;
    while (i < last - 1 && curve[i + 1].rpm < rpm)
        i++;
    float t;
    if (i == 0) {
        t = rpm / curve[1].rpm * (curve[1].torque - curve[0].torque) + curve[0].torque;
    } else {
        if (i >= last - 1) {
            t = (rpm - curve[last - 1].rpm) / (curve[last].rpm - curve[last - 1].rpm) * (curve[last].torque - curve[last - 1].torque) + curve[last - 1].torque;
        } else {
            float x = (rpm - curve[i].rpm) / (curve[i + 1].rpm - curve[i].rpm);
            SplineParam u(x, x * x, x * x * x);
            t = u.Spline(curve[i - 1].torque, curve[i].torque, curve[i + 1].torque, curve[i + 2].torque);
        }
    }
    t = (1.0f - car->damageEngine * 0.2f) * t;
    return t * torqueMax;
}

// original: FUN_0046afb0

// FUNCTION: RALLYTROPHY 0x46afb0
float Drivetrain::GetDriveTorque()
{
    float t = ratio[gear + 1] * engineTorque * clutch * endRatio;
    return t * (1.0f - car->damageDriveshaft * 0.2f);
}

// original: FUN_0046aff0

// FUNCTION: RALLYTROPHY 0x46aff0
float Drivetrain::GetInertiaAtWheels()
{
    return inertiaAtWheels;
}

// original: FUN_0046b000

// FUNCTION: RALLYTROPHY 0x46b000
int Drivetrain::GetEngagedGear()
{
    int g = 0;
    if (clutch > 0.5f)
        g = gear;
    return g;
}

// original: FUN_0046b020

// FUNCTION: RALLYTROPHY 0x46b020
// Evidence: ev_38a455eebb45bb71b016327f3427b840f47c2138b5826dc4d3e93599a7c8e104.
// Copy construction and dot-product source order preserve VC6 copy/EH scheduling.
int Drivetrain::SelectGear()
{
    CarBody* b = car->body;
    Vec3 v(*(const Vec3*)&b->vel);
    // 2026-12-20 (iteration 281): the forward row through CarBody::Forward() (was `(const Vec3*)&b->local.m[8]`, commit 6c4453f).
    const Vec3* fwd = &b->Forward();
    float dot = v.x * fwd->x + v.y * fwd->y + v.z * fwd->z;
    if (*(unsigned*)&dot & 0x80000000)
        v -= *fwd * dot;
    float w = v.Length() * 60.0f / (car->wheel[0].tireRadius * 6.2831855f);
    int g = targetGear;
    if (g <= 0)
        g = 1;
    float r = ratio[g + 1] * endRatio;
    r *= w;
    while (g > 1 && r <= shiftDown[g + 1]) {
        r = ratio[g];
        r *= endRatio;
        r *= w;
        if (r > shiftUp[g])
            break;
        g--;
    }
    r = ratio[g + 1] * endRatio;
    r *= w;
    while (g < numGears && r >= shiftUp[g + 1]) {
        r = ratio[g + 2];
        r *= endRatio;
        r *= w;
        if (r < shiftDown[g + 2])
            break;
        g++;
    }
    return g;
}

// original: FUN_0046b1a0

// FUNCTION: RALLYTROPHY 0x46b1a0
float Drivetrain::GetRpmFraction()
{
    float f = engineSpeed / exhaustPeakRpm;
    if (f > 1.0f)
        f = 1.0f;
    return f;
}

// original: FUN_0046b1d0

// FUNCTION: RALLYTROPHY 0x46b1d0
float Drivetrain::GetShiftProgress()
{
    float r = 0.0f;
    switch (shiftState) {
    case 1:
        if (shiftTimer >= clutchReleaseTime)
            r = 1.0f;
        else
            r = shiftTimer / clutchReleaseTime;
        break;
    case 2:
        r = 1.0f;
        break;
    case 3:
        if (shiftTimer >= clutchEngageTime)
            r = 0.0f;
        else
            r = 1.0f - shiftTimer / clutchEngageTime;
        break;
    }
    return r;
}

// original: FUN_0046b250

// FUNCTION: RALLYTROPHY 0x46b250
void Drivetrain::SetThrottle(float v)
{
    throttle = v;
    if (shiftState == 0)
        effectiveThrottle = v;
}

// original: FUN_0046b280

// FUNCTION: RALLYTROPHY 0x46b280
void Drivetrain::ShiftBy(int delta)
{
    int top = numGears;
    if (car->damageGearbox >= 0.9f)
        top--;
    int g;
    switch (shiftState) {
    case 0:
        g = gear + delta;
        if (g > top || g < -1)
            return;
        shiftTimer = 0.0f;
        targetGear = g;
        shiftState = 1;
        return;
    case 1:
        g = gear;
        goto retarget;
    case 2:
        g = targetGear;
    retarget:
        g += delta;
        if (g > top || g < -1)
            return;
        targetGear = g;
        return;
    case 3:
        g = gear + delta;
        if (g > top || g < -1)
            return;
        targetGear = g;
        shiftState = 1;
        shiftTimer = (1.0f - shiftTimer / clutchEngageTime) * clutchReleaseTime;
        return;
    }
}

// original: FUN_0046b360

// FUNCTION: RALLYTROPHY 0x46b360
void Drivetrain::ShiftTo(int g)
{
    if (g < -1 || g > numGears || g == targetGear)
        return;
    if (g == numGears && car->damageGearbox >= 0.9f)
        return;
    targetGear = g;
    if (shiftState != 0) {
        if (shiftState == 3) {
            shiftState = 1;
            shiftTimer = (1.0f - shiftTimer / clutchEngageTime) * clutchReleaseTime;
        }
    } else {
        shiftTimer = 0.0f;
        shiftState = 1;
    }
}

// original: FUN_0046b3f0

// FUNCTION: RALLYTROPHY 0x46b3f0
void Drivetrain::ComputeEngineTorque()
{
    float x = engineSpeed;
    if (x < idleRpm)
        x = idleRpm;
    float f = -(x * engineFriction);
    engineTorque = (TorqueAtRpm(x) - f) * effectiveThrottle + f;
    float r = ratio[gear + 1] * endRatio;
    float rr = r * r;
    float ee = endRatio * endRatio;
    float a = ee * inertiaDriveShaft + rr * gearInertia[gear + 1];
    float b = (1.0f - car->damageDriveshaft * 0.2f) * clutch * inertiaEngine * rr;
    inertiaAtWheels = a + b;
}

// original: FUN_0046ba60

// FUNCTION: RALLYTROPHY 0x46b4b0
// Splits the drive between the wheels of the driven axles by their spin speeds.
void Drivetrain::DistributeDifferential(int driveType)
{
    if (driveType == 3) {
        Car* c = car;
        float a = (float)fabs(c->wheel[0].spin) + differentialBias;
        float b = (float)fabs(c->wheel[1].spin) + differentialBias;
        float inv = 1.0f / (b + a);
        c->wheel[0].driveShare = inv * a;
        c->wheel[1].driveShare = inv * b;
        a = (float)fabs(c->wheel[3].spin) + differentialBias;
        b = (float)fabs(c->wheel[2].spin) + differentialBias;
        inv = 1.0f / (b + a);
        c->wheel[3].driveShare = inv * a;
        c->wheel[2].driveShare = inv * b;
        return;
    }
    Wheel* p;
    Wheel* q;
    if (driveType == 2) {
        p = &car->wheel[0];
        q = &car->wheel[1];
    } else {
        p = &car->wheel[3];
        q = &car->wheel[2];
    }
    float a = (float)fabs(p->spin) + differentialBias;
    float b = (float)fabs(q->spin) + differentialBias;
    float inv = 1.0f / (b + a);
    p->driveShare = inv * a * 2;
    q->driveShare = inv * b * 2;
}

// FUNCTION: RALLYTROPHY 0x46b5b0
// Advances the shift state machine, integrates the engine against the driven wheels and limits
// their spin to what the differential allows.
void Drivetrain::Update(int driveType, float dt)
{
    if (shiftState != 0) {
        float t = dt + shiftTimer;
        shiftTimer = t;
        switch (shiftState) {
        case 1:
            if (t >= clutchReleaseTime) {
                clutch = 0;
                effectiveThrottle = 0;
                shiftTimer = 0;
                shiftState = 2;
            } else {
                clutch = 1.0f - t / clutchReleaseTime;
                effectiveThrottle = clutch * throttle;
                if (gear == 0)
                    clutch = 0;
            }
            break;
        case 2:
            if ((car->damageGearbox * 2.25f + 1.0f) * gearShiftTime <= t) {
                gear = targetGear;
                effectiveThrottle = 0;
                clutch = 0;
                shiftTimer = 0;
                shiftState = 3;
            }
            break;
        case 3:
            if (t >= clutchEngageTime) {
                shiftState = 0;
                effectiveThrottle = throttle;
                clutch = 1.0f;
                if (gear == 0)
                    clutch = 0;
            } else {
                clutch = t / clutchEngageTime;
                effectiveThrottle = clutch * throttle;
                if (gear == 0)
                    clutch = 0;
            }
            break;
        }
    } else {
        effectiveThrottle = throttle;
    }
    float* wa;
    float* wb;
    float sum;
    if (driveType == 3) {
        wb = &car->wheel[2].spin;
        wa = &car->wheel[3].spin;
        sum = car->wheel[1].spin;
        sum += car->wheel[0].spin;
        sum += *wb;
        sum += *wa;
        sum *= 0.5f;
    } else {
        Wheel* p;
        Wheel* q;
        if (driveType == 2) {
            p = &car->wheel[0];
            q = &car->wheel[1];
        } else {
            p = &car->wheel[3];
            q = &car->wheel[2];
        }
        sum = q->spin;
        wb = &q->spin;
        wa = &p->spin;
        sum += *wa;
    }
    if (clutch > kClutchEngaged) {
        if (gear == -1) {
            if (sum > 0)
                sum = 0;
        } else if (gear > 0) {
            if (sum < 0)
                sum = 0;
        }
    }
    float r = IntegrateEngineSpeed(dt, sum * 0.5f) * 2;
    if (clutch > kClutchEngaged) {
        if (gear == -1) {
            if (r > 0)
                r = 0;
        } else if (gear > 0) {
            if (r < 0)
                r = 0;
        }
    }
    float q = r / (2.0f - differentialLock);
    float q2 = (1.0f - differentialLock) * q;
    if ((float)fabs(*wa) > (float)fabs(q))
        *wa = q;
    else if ((float)fabs(*wa) < (float)fabs(q2))
        *wa = q2;
    if ((float)fabs(*wb) > (float)fabs(q))
        *wb = q;
    else if ((float)fabs(*wb) < (float)fabs(q2))
        *wb = q2;
    if (driveType == 3) {
        Car* c = car;
        if ((float)fabs(c->wheel[0].spin) > (float)fabs(q))
            c->wheel[0].spin = q;
        else if ((float)fabs(c->wheel[0].spin) < (float)fabs(q2))
            c->wheel[0].spin = q2;
        if ((float)fabs(c->wheel[1].spin) > (float)fabs(q))
            c->wheel[1].spin = q;
        else if ((float)fabs(c->wheel[1].spin) < (float)fabs(q2))
            c->wheel[1].spin = q2;
    }
}

// FUNCTION: RALLYTROPHY 0x46b940
// Moves the engine speed toward the speed the wheels impose through the clutch; returns the wheel speed the engine
// speed corresponds to.
// History: analysis/history/drivetrain.md
float Drivetrain::IntegrateEngineSpeed(float dt, float wheelSpeed)
{
    float result = wheelSpeed;
    float x = wheelSpeed * 9.549296f;
    x *= endRatio;
    x *= ratio[gear + 1];
    if (clutch < 1.0f) {
        float inertia;
        if (clutch < 0.001f) {
            inertia = inertiaEngine;
        } else {
            float g = endRatio;
            g *= ratio[gear + 1];
            float g2 = g * g;
            float e2 = endRatio * endRatio;
            inertia = (e2 * inertiaDriveShaft + g2 * gearInertia[gear + 1] + car->wheel[0].inertia * 2) * clutch / g2 + inertiaEngine;
        }
        float drive = (1.0f - clutch) * engineTorque * kRadPerSecToRpm;
        engineSpeed = drive * dt / inertia + (x - engineSpeed) * clutch + engineSpeed;
        if (*(unsigned int*)&engineSpeed & 0x80000000)
            engineSpeed = 0;
        if (gear != 0) {
            float d = endRatio;
            d *= ratio[gear + 1];
            result = engineSpeed / d * 0.10471976f;
        }
    } else {
        engineSpeed = x;
    }
    if (*(unsigned int*)&engineSpeed & 0x80000000)
        engineSpeed = 0;
    return result;
}

// Module end: static initialiser pieces of the STL header statics and the guard stub.

// FUNCTION: RALLYTROPHY 0x46ba60
float Drivetrain::GetSmoothedRpm()
{
    float lim = idleRpm * 1.5f;
    float r = engineSpeed;
    if (r < lim) {
        float t = r / lim;
        float tt = t * t;
        r = tt * (lim - idleRpm) + idleRpm;
    }
    return r;
}

// original: FUN_0046baa0

// FUNCTION: RALLYTROPHY 0x46baa0
void Drivetrain::SetGearing(int s)
{
    if (s == gearing)
        return;
    gearing = s;
    float a = 0.0f, b = 0.0f, c = 0.0f;
    switch (s) {
    case 0:
        a = 1.0f;
        break;
    case 1:
        a = 0.5f;
        c = 0.5f;
        break;
    case 2:
        c = 1.0f;
        break;
    case 3:
        b = 0.5f;
        c = 0.5f;
        break;
    case 4:
        b = 1.0f;
        break;
    }
    for (int i = 0; i < 8; i++)
        ratio[i] = (a * rawRatio[i].x + b * rawRatio[i].z + c) * rawRatio[i].y;
}

// FUNCTION: RALLYTROPHY 0x46bb60
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x46bb80
// SYMBOL: _$E22
