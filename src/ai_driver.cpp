// AI driver, part 1 (0x49b8e0-0x49f8df): the computer players' driving logic.
// This part of the file holds the path tracking and small helpers; see
// analysis/range-49b630.md for the function map.
#include "car.h"
#include "stage.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include <stdlib.h>
#include <math.h>
#include "sprite_list.h"
#include "scene_object.h"
#include "config_type.h"
#include "game_options.h"

// The player's segment on the AI path, read through a getter at every plain read in this file. Really a member of Player beside
// GetAiPath(); it stands here because any new declaration in include/race.h flips StageConfigLoader::LoadConfig 0x411600 (tie by symbol count mod 64, NOTES-log.md iteration 199).
static inline int SegmentIndex(const Player* player) { return player->segmentIndex; }

// A structure per difficulty (the table is aligned to 8 in the original, an array of int is not).
struct AIWander {
    int steer;              // per cent of 1.0
    int unk4;               // nothing reads it
    int throttle;           // per cent of 1.0
    int unkC, unk10, unk14; // nothing reads them
};
extern AIWander g_aiWander[];          // [0x500db8]
extern float g_aiLookAheadTime;             // 1.43 [0x500d00]
extern float g_aiPathStep;             // 1.25 [0x500cfc]
extern float g_aiNoviceThrottleCut;             // 0.2 [0x500d20]
// Limits of UpdateStuckState, in seconds (0x501518..0x501528).
extern float g_resetTimeAir;             // 0x501518
extern float g_resetTimeJam;  // 0x50151c
extern float g_resetTimeOutOfTrack;  // 0x501520
extern float g_resetTimeIllegal1;  // 0x501524
extern float g_resetTimeIllegal2;  // 0x501528
float g_aiOversteeringStrength = 0.8f;  // 0x500cf8
float g_aiPathStep = 1.25f;  // 0x500cfc
float g_aiLookAheadTime = 1.43f;  // 0x500d00: seconds
float g_aiBrakingHardness = 1.0f;  // 0x500d04
float g_aiMaxPredictionSpeed = 15.0f;  // 0x500d08
float g_aiUnusedSpeed = 15.0f;  // 0x500d0c: nothing reads it
float g_aiSlowDownHardness = 8.0f;  // 0x500d10
float g_aiSlowDownStart = 3.0f;  // 0x500d14
float g_aiBrakingStart = 4.0f;  // 0x500d18
float g_aiBrakingEnd = 6.0f;  // 0x500d1c
float g_aiNoviceThrottleCut = 0.2f;  // 0x500d20
// Nothing reads these five.
float g_aiUnusedTuning0 = 0.08f;  // 0x500d24
float g_aiUnusedTuning1 = 0.1f;  // 0x500d28
float g_aiUnusedTuning2 = 0.15f;  // 0x500d2c
float g_aiUnusedTuning3 = 32.0f;  // 0x500d30
float g_aiUnusedTuning4 = 16.0f;  // 0x500d34
ConfigKey g_aiKeys[8] = {   // 0x500d38
    { "DriverName", CONFIG_STRING },
    { "DriverNationality", CONFIG_INT },
    { "BrakingStart", CONFIG_FLOAT },
    { "BrakingEnd", CONFIG_FLOAT },
    { "BrakingHardness", CONFIG_FLOAT },
    { "OversteeringStrength", CONFIG_FLOAT },
    { "SlowDownStart", CONFIG_FLOAT },
    { "SlowDownHardness", CONFIG_FLOAT },
};
// Added to the overshoot, to SlowDownStart and to OversteeringStrength (UpdatePedals, ProportionalSteer).
float g_aiSkillOffsets[5][3] = {   // 0x500d78: values that are added (none is a factor), a row per rally
    {1.0f, 0.0f, 1.0f},
    {1.0f, 0.0f, 1.0f},
    {1.0f, 0.0f, 1.0f},
    {1.5f, 1.0f, 1.5f},
    {1.0f, 0.0f, 1.0f},
};
AIWander g_aiWander[3] = {   // 0x500db8: per enum Difficulty, per cent
    {90, 20, 90, 20, 5000, 10000},
    {25, 10, 25, 5, 8000, 14000},
    {15, 10, 15, 10, 10000, 20000},
};
// Closest point of the segment a + t * dir to p (0x4b3dd0, cdecl).
void ClosestPointOnSegment(const Vec3* p, const Vec3* a, const Vec3* dir, Vec3* out);
extern "C" void __ftol();
// FUNCTION: RALLYTROPHY 0x49b8e0
AIDriver::AIDriver(Player* owner)
{
    player = owner;
    Init();
}

// FUNCTION: RALLYTROPHY 0x49b960
// SYMBOL: ??0Obstacle@@QAE@XZ

// FUNCTION: RALLYTROPHY 0x49b9b0
// SYMBOL: ??1Obstacle@@QAE@XZ

// FUNCTION: RALLYTROPHY 0x49ba00
AIDriver::~AIDriver()
{
}

// FUNCTION: RALLYTROPHY 0x49ba70
// Reset: clears the state of the driver between races.
void AIDriver::Reset()
{
    avoidSide = 0;
    scanIndex = 0;
    stuckState = 0;
    stuckTime = 0;
    stuckCooldown = 0;
    leftEdgeDist = 0;
    rightEdgeDist = 0;
    racingLineOffset = 0;
    unk84 = 0;
    unk174 = 0;
    unk0 = 0;
    unk178 = 0;
    unkf4 = 0;
    unkfc = 0;
    unk164 = 8;
    unk10c = 1;
    offTrack = 0;
    pathPointAhead.x = 0;
    pathPoint.x = 0;
    pathPointAhead.z = 0;
    pathPoint.z = 0;
    lookAheadSegment = 0;
    curSegment = 0;
    unk560 = 0;
    unk168 = 0;
    opponents.resize(0);
    unk108 = 0;
    startOffset = -1000.0f;
    inStartPhase = 1;
    throttleWander = throttleWanderTarget = steerWander = steerWanderTarget = 1.0f;
}

// FUNCTION: RALLYTROPHY 0x49bb80
// Init: default tuning, clears the state and reads data/extras/ai_<car model>.ini.
// History: analysis/history/ai_driver.md
void AIDriver::Init()
{
    tuning[0] = g_aiBrakingEnd;
    tuning[1] = g_aiBrakingHardness;
    tuning[2] = g_aiBrakingStart;
    avoidSide = 0;
    scanIndex = 0;
    stuckState = 0;
    stuckTime = 0;
    stuckCooldown = 0;
    leftEdgeDist = 0;
    rightEdgeDist = 0;
    racingLineOffset = 0;
    unk84 = 0;
    avoidSteer = 0;
    unk174 = 0;
    unk0 = 0;
    unk178 = 0;
    lastAvoidSteer = 0;
    unkf4 = 0;
    unkfc = 0;
    unk164 = 8;
    unk10c = 1;
    offTrack = 0;
    pathPointAhead.x = 0;
    pathPoint.x = 0;
    pathPointAhead.z = 0;
    pathPoint.z = 0;
    lookAheadSegment = 0;
    curSegment = 0;
    unk560 = 0;
    unk168 = 0;
    tuning[3] = g_aiOversteeringStrength;
    tuning[4] = g_aiSlowDownHardness;
    tuning[5] = g_aiSlowDownStart;
    Config config;
    config.Define(g_aiKeys, 8);
    char number[32];
    int id = player->carModel;
    _itoa(id, number, 10);
    std::string path("data/extras/ai_");
    path += number;
    path += ".ini";
    config.Load(path.c_str(), true, false, 0);
    tuning[0] += config.GetFloat("BrakingEnd");
    tuning[1] += config.GetFloat("BrakingHardness");
    tuning[2] += config.GetFloat("BrakingStart");
    tuning[3] += config.GetFloat("OversteeringStrength");
    tuning[4] += config.GetFloat("SlowDownHardness");
    tuning[5] += config.GetFloat("SlowDownStart");
    throttleWander = throttleWanderTarget = steerWander = steerWanderTarget = 1.0f;
    startOffset = -1000.0f;
    inStartPhase = 1;
    unk108 = 0;
    limitLookAhead = 1;
}

// FUNCTION: RALLYTROPHY 0x49bf50
// Per-tick clear of the accumulators.
void AIDriver::ClearTick()
{
    forwardSpeed = 0;
    unk564 = 0;
    unk100 = 0;
    unk98 = 0;
    overtakeFactor = 0;
    unk94 = 0;
    predictedOvershoot = 0;
    brake = 0;
    unk10c = 0;
    int n = unk108 - 1;
    unk120 = 1.0f;
    unk108 = n;
}

// Scales a heading to unit length (the members are re-read after each store, as in the original).
static inline void Normalize(Vec3& v)
{
    v *= 1.0f / v.Length();
}

// FUNCTION: RALLYTROPHY 0x49bfa0
// Heading of the car: its forward vector flattened to the ground and normalised.
// Read `c->body` in each statement from a Car* local (one CarBody* local changes the register chain).
// History: analysis/history/ai_driver.md
void AIDriver::UpdateForward()
{
    Car* c = player->car;
    forward.x = c->body->local.m[8];
    forward.y = 0;
    forward.z = c->body->local.m[10];
    Normalize(forward);
}

// FUNCTION: RALLYTROPHY 0x49c020
// One step of the driver, dt in ms. For a computer player: steering, obstacles, pedals and the stuck test. For a local human
// (`local`) only the place on the path is worked out, not the controls.
void AIDriver::Update(float dt, int local)
{
    lastDt = dt;
    ClearTick();
    if (player->segmentIndex == -1) {
        FindNearestSegment(1);
    } else {
        FindNearestSegment(0);
    }
    UpdateForward();
    if (!local) {
        UpdateWander();
        if (inStartPhase) {
            // In the first 10 s the car moves over from its place on the grid (startOffset) to the racing line.
            int time = g_race.netRace->m_time;
            if (time > 10000) {
                inStartPhase = 0;
            } else {
                // The original divides (the constant has its own place in .rdata, 0x4e27b4: VC6 names an unrounded reciprocal differently).
                startBlend = time / 10000.0f;
            }
        }
        float steer = ComputeSteer();
        CheckObstacles();
        UpdateTractionLimits();
        UpdatePredictedTarget();
        UpdatePedals();
        SetCarSteering(steer);
        SetCarPedals();
        UpdateStuck();
        return;
    }
    UpdatePathTarget();
}

// FUNCTION: RALLYTROPHY 0x49c100
float AIDriver::ComputeSteer()
{
    float target = UpdatePathTarget();
    UpdateLookAheadTarget();
    return ProportionalSteer(target);
}

// Vec3Slot::Spline 0x4a7f30 is a Catmull-Rom spline from p1 to p2; the object holds x, y, z = t, t^2, t^3.
// g_aiPathStep: the 1.25 m between the two points that give the path direction.

// splineParams: x, y, z = t, t^2, t^3 for Vec3Slot::Spline.
// z as t * t * t: same bytes at every site, but one shared expression less each, which UpdatePredictedTarget needs.
static inline void SetSpline(Vec3Slot& s, float t)
{
    s.x = t;
    s.y = t * t;
    s.z = t * t * t;
}

// Vec3 with the AI code's own length helper. As a member (through `this`) it lets VC6 keep y/z on the x87 stack when a call
// is CSE'd, as the original does; free helpers do not. The assignment from Vec3 lets operator- results and members be
// assigned (the derived class hides the base operator=). Only the grouped length of `nearest` and `n` in UpdatePathTarget
// needs this class; UpdatePredictedTarget has sqrtf(n.SquaredLength()).
// LEAD (2026-12-28): with sqrtf(SquaredLength()) for n's d1 / d2 58 of 3877 bytes differ (the sum is (x + y) + z there and (x + z) + y in the original), with
// Vec3::Length() 32; for `nearest` 3871 bytes and 92 differing bytes.
struct AiVec3 : Vec3 {
    AiVec3& operator=(const Vec3& o) { Vec3::operator=(o); return *this; }
    // The length summed (x + z) + y, as the original has it; VC6 re-associates an unparenthesised sum here.
    // fakematch: 2026-12-25 (iteration 361, untagged until now): the class and the parenthesised sum are ours; with Vec3::Length() for n 32 bytes of UpdatePathTarget differ, for nearest 92.
    float LengthXZYGrouped() const { return (float)sqrt((x * x + z * z) + y * y); }
};
#define POS (&car->body->position)
// FUNCTION: RALLYTROPHY 0x49c130
// Finds the car's place on the AI path: nearest spline piece, the target and look-ahead points, the distances to both track edges, and the heading errors.
// History: analysis/history/ai_driver.md
float AIDriver::UpdatePathTarget()
{
    AiVec3 nearest;
    segmentPos = 0;
    pathPointAhead.y = 0;
    pathPoint.y = 0;
    Car* car = player->car;
    AiPath* path = player->GetAiPath();
    AiSegment* seg = path->At(SegmentIndex(player));
    AiSegment* next = path->At(SegmentIndex(player) + 1);
    AiSegment* prev = path->At(SegmentIndex(player) - 1);
    curSegment = seg;

    Vec3 A;
    A.x = seg->control[0].x - seg->startNode->position.x;
    A.z = seg->control[0].z - seg->startNode->position.z;
    A.y = 0.0f;
    float len0 = A.Length();
    ClosestPointOnSegment(POS, &seg->startNode->position, &A, &nearest);
    A = nearest - *POS;
    A.y = 0.0f;
    Vec3 B;
    B.x = seg->control[1].x - seg->control[0].x;
    B.z = seg->control[1].z - seg->control[0].z;
    B.y = 0.0f;
    float len1 = B.Length();
    ClosestPointOnSegment(POS, &seg->control[0], &B, &nearest);
    B = nearest - *POS;
    B.y = 0.0f;
    Vec3 C;
    C.x = seg->endNode->position.x - seg->control[1].x;
    C.z = seg->endNode->position.z - seg->control[1].z;
    C.y = 0.0f;
    float len2 = C.Length();
    ClosestPointOnSegment(POS, &seg->control[1], &C, &nearest);
    C = nearest - *POS;
    C.y = 0.0f;
    Vec3 D;
    D.x = next->control[0].x - seg->endNode->position.x;
    D.z = next->control[0].z - seg->endNode->position.z;
    D.y = 0.0f;
    float len3 = D.Length();
    float total = len2 + len1 + len0;

    // The shorter one on the left in both tests: the original keeps |A| / |B| in a slot of their own.
    if (A.Length() < B.Length() && A.Length() < C.Length()) {
        // Nearest to the first piece (startNode to control[0]).
        splinePhase = 0;
        float inv0 = g_aiPathStep / len0;
        float inv1 = g_aiPathStep / len1;
        A += *POS;
        A -= seg->startNode->position;
        A.y = 0.0f;
        // `nearest` is an AiVec3 for the grouped length.
        nearest = seg->control[0] - seg->startNode->position;
        float t = A.Length() / nearest.LengthXZYGrouped();
        // t is 0..1 on the piece, so splineParam is 0 except at its very end (all three arms).
        splineParam = (int)t;
        // Sum, then `/= total`, in all three arms: the quotient of a parenthesised sum leaves one x87 copy too many in the
        // scheduling window, and the statement gives the symbol numbers the SetSpline products need.
        segmentPos = t * len0;
        segmentPos /= total;
        SetSpline(splineParams, t);
        pathOffset = splineParams.Spline(prev->offsetControl1, seg->startNode->offset, seg->offsetControl0, seg->offsetControl1);
        pathPoint.x = splineParams.Spline(prev->control[1].x, seg->startNode->position.x, seg->control[0].x, seg->control[1].x);
        pathPoint.z = splineParams.Spline(prev->control[1].z, seg->startNode->position.z, seg->control[0].z, seg->control[1].z);
        float t2 = t + inv0;
        if (t2 <= 1.0f) {
            SetSpline(splineParams, t2);
            pathPointAhead.x = splineParams.Spline(prev->control[1].x, seg->startNode->position.x, seg->control[0].x, seg->control[1].x);
            pathPointAhead.z = splineParams.Spline(prev->control[1].z, seg->startNode->position.z, seg->control[0].z, seg->control[1].z);
        } else {
            // The last factor is inside the SetSpline call, in all three arms: its parameter is then the value on the x87 stack.
            t2 = (t2 - 1.0f) * len0;
            SetSpline(splineParams, t2 * inv1);
            pathPointAhead.x = splineParams.Spline(seg->startNode->position.x, seg->control[0].x, seg->control[1].x, seg->endNode->position.x);
            pathPointAhead.z = splineParams.Spline(seg->startNode->position.z, seg->control[0].z, seg->control[1].z, seg->endNode->position.z);
        }
    } else if (B.Length() < C.Length()) {
        // Nearest to the middle piece (control[0] to control[1]).
        splinePhase = 1;
        float inv1 = g_aiPathStep / len1;
        float inv2 = g_aiPathStep / len2;
        B += *POS;
        B -= seg->control[0];
        B.y = 0.0f;
        nearest = seg->control[1] - seg->control[0];
        float t = B.Length() / nearest.LengthXZYGrouped();
        splineParam = (int)t;
        segmentPos = t * len1 + len0;
        segmentPos /= total;
        SetSpline(splineParams, t);
        pathOffset = splineParams.Spline(seg->startNode->offset, seg->offsetControl0, seg->offsetControl1, seg->endNode->offset);
        pathPoint.x = splineParams.Spline(seg->startNode->position.x, seg->control[0].x, seg->control[1].x, seg->endNode->position.x);
        pathPoint.z = splineParams.Spline(seg->startNode->position.z, seg->control[0].z, seg->control[1].z, seg->endNode->position.z);
        float t2 = t + inv1;
        if (t2 <= 1.0f) {
            SetSpline(splineParams, t2);
            pathPointAhead.x = splineParams.Spline(seg->startNode->position.x, seg->control[0].x, seg->control[1].x, seg->endNode->position.x);
            pathPointAhead.z = splineParams.Spline(seg->startNode->position.z, seg->control[0].z, seg->control[1].z, seg->endNode->position.z);
        } else {
            t2 = (t2 - 1.0f) * len1;
            SetSpline(splineParams, t2 * inv2);
            pathPointAhead.x = splineParams.Spline(seg->control[0].x, seg->control[1].x, seg->endNode->position.x, next->control[0].x);
            pathPointAhead.z = splineParams.Spline(seg->control[0].z, seg->control[1].z, seg->endNode->position.z, next->control[0].z);
        }
    } else {
        // Nearest to the last piece (control[1] to endNode).
        splinePhase = 2;
        float inv2 = g_aiPathStep / len2;
        float inv3 = g_aiPathStep / len3;
        C += *POS;
        C -= seg->control[1];
        C.y = 0.0f;
        nearest = seg->endNode->position - seg->control[1];
        float t = C.Length() / nearest.LengthXZYGrouped();
        splineParam = (int)t;
        segmentPos = t * len2 + len1 + len0;
        segmentPos /= total;
        SetSpline(splineParams, t);
        pathOffset = splineParams.Spline(seg->offsetControl0, seg->offsetControl1, seg->endNode->offset, next->offsetControl0);
        pathPoint.x = splineParams.Spline(seg->control[0].x, seg->control[1].x, seg->endNode->position.x, next->control[0].x);
        pathPoint.z = splineParams.Spline(seg->control[0].z, seg->control[1].z, seg->endNode->position.z, next->control[0].z);
        float t2 = t + inv2;
        if (t2 <= 1.0f) {
            SetSpline(splineParams, t2);
            pathPointAhead.x = splineParams.Spline(seg->control[0].x, seg->control[1].x, seg->endNode->position.x, next->control[0].x);
            pathPointAhead.z = splineParams.Spline(seg->control[0].z, seg->control[1].z, seg->endNode->position.z, next->control[0].z);
        } else {
            t2 = (t2 - 1.0f) * len2;
            SetSpline(splineParams, t2 * inv3);
            pathPointAhead.x = splineParams.Spline(seg->control[1].x, seg->endNode->position.x, next->control[0].x, next->control[1].x);
            pathPointAhead.z = splineParams.Spline(seg->control[1].z, seg->endNode->position.z, next->control[0].z, next->control[1].z);
        }
    }

    // Direction from the target point to the look-ahead point, and the track width at the car.
    pathDirection = pathPointAhead - pathPoint;
    // fakematch: the parentheses around the two products only add the one entry the scheduling window was short of.
    trackHalfWidth = ((1.0f - segmentPos) * seg->startNode->halfWidth) + (seg->endNode->halfWidth * segmentPos);
    AiVec3 n;
    Vec3 flat;
    flat = *POS;
    flat.y = 0;

    // Distances from the car to the two edges of the track at the target point.
    n.x = -pathDirection.z;
    n.y = 0;
    n.z = pathDirection.x;
    n *= 1.0f / n.Length();
    n *= trackHalfWidth;
    n += pathPoint;
    // The whole-vector subtract (flat.y is 0, so y - 0 folds). The original stores x, keeps y on the x87 stack for the
    // length and reloads x, as this gives; two component lines kept x on the stack.
    n -= flat;
    float d1 = n.LengthXZYGrouped();
    leftEdgeDist = d1;
    n.x = pathDirection.z;
    n.y = 0;
    n.z = -pathDirection.x;
    n *= 1.0f / n.Length();
    n *= trackHalfWidth;
    n += pathPoint;
    n -= flat;
    float d2 = n.LengthXZYGrouped();
    rightEdgeDist = d2;
    float w2 = trackHalfWidth + trackHalfWidth;
    if (d2 > w2 || d1 > w2) {
        offTrack = 1;
    } else {
        offTrack = 0;
    }
    if (d2 > w2) {
        leftEdgeDist = -d1;
    } else if (d1 > w2) {
        rightEdgeDist = -d2;
    }

    // Unit sideways vector; the result is the (negated) heading component along it.
    n.x = pathDirection.z;
    n.y = 0;
    n.z = -pathDirection.x;
    racingLinePoint.y = 0;
    n *= 1.0f / n.Length();
    // original keeps the n.y (= 0) term
    float result = -n.Dot(forward);
    racingLineOffset = pathOffset;
    racingLinePoint.x = n.x * racingLineOffset + pathPoint.x;
    racingLinePoint.z = n.z * racingLineOffset + pathPoint.z;

    // n again for the offset from the car to the target point: the original keeps it in n's own slot (EH state 5, esp+0x18;
    // a separate object would need a ninth state), as UpdatePredictedTarget does with its n.
    n = racingLinePoint - *POS;
    n.y = 0;
    // Q is a copy of racingLinePoint (the original's int copy). VC6 re-associates Q.Length() to (y*y + z*z) + x*x here and
    // holds y, z on the x87 stack, as the original does.
    Vec3 Q = racingLinePoint;
    
    if (n.Length() != 0.0f && racingLinePoint.Length() != 0.0f) {
        n *= 1.0f / n.Length();
        Q *= 1.0f / Q.Length();
        unk30 = -n.Dot(Q);
    } else {
        unk30 = 0;
    }

    if (startOffset == -1000.0f) {
        // diff is initialised from the operator: the result is built in diff itself, as in the original.
        Vec3 diff = racingLinePoint - *POS;
        diff.y = 0;
        // startOffset is stored in both arms: three paths then end in `return result`, which gives result the reference count its slot needs.
        float v = (rand() % 3000) * 0.00033333333f + 2.0f;
        if (leftEdgeDist < rightEdgeDist) {
            startOffset = -v;
        } else {
            startOffset = v;
        }
    }
    return result;
}
#undef POS

// FUNCTION: RALLYTROPHY 0x49d060
// Chooses throttle and brake. The overshoot is how far the car will be from the predicted path point in one second (its
// velocity added to its position), less half the track width there; the more it exceeds SlowDownStart, the less throttle.
// The brake grows from BrakingStart and is 0 again from BrakingEnd on. Then wheel spin, locked wheels, the car to be passed,
// sharp curves (over 70) and the difficulty change both.
// History: analysis/history/ai_driver.md
void AIDriver::UpdatePedals()
{
    AiPath* path = player->GetAiPath();
    int idx = SegmentIndex(player);
    AiSegment* seg = path->At(idx);
    Car* car = player->car;
    Vec3 vel;
    CarBody* b = car->body;
    vel = b->vel;
    vel.y = 0;
    Vec3 diff = (car->body->position + toPathPoint) - (car->body->position + vel);
    diff.y = 0;
    predictedOvershoot = diff.Length() - predictedHalfWidth + skill[0];
    float limit = skill[1] + tuning[5];
    if (predictedOvershoot < limit) {
        predictedOvershoot = limit;
    }
    if (seg->brakingAllowed && car->body->vel.Length() > 5.0f) {
        throttle = 1.2f / ((predictedOvershoot - limit) * tuning[4] + 1.0f) * throttleWander;
        int ia = (int)predictedOvershoot;
        if ((float)ia < tuning[2]) {
            ia = (int)tuning[2];
        }
        float v = (float)ia;
        if (v < tuning[0]) {
            brake = (v - tuning[2]) / (4.0f / tuning[1]);
        } else {
            brake = 0;
        }
    } else {
        throttle = 1.0f;
        brake = 0;
    }
    throttle = (1.0f - wheelSpin) * throttle;
    if (throttle == 0.0f && wheelSpin == 1.0f) {
        throttle = 0.1f;
    }
    if (wheelLock > 0.0f) {
        if (brake > 0.0f) {
            brake = brake / (1.0f + wheelLock);
        }
        throttle = 0.5f * wheelLock + throttle;
    }
    if (overtakeFactor > 0.0f) {
        throttle = throttle / overtakeFactor;
    }
    AiSegment* last = lookAheadSegment;
    float curve = last->curve;
    if (curve < 0.0f) {
        curve = -curve;
    }
    if (curve > 70.0f && curSegment != last) {
        if (vel.Length() > 10.0f) {
            throttle = 0;
            brake = 1.0f;
        }
    }
    if (unkf0 > 1) {
        brake = unk98 + brake;
        if (brake > 1.0f) {
            brake = 1.0f;
        }
    } else if (unkf0 == 1) {
        if (throttle > 0.1f) {
            if (unk98 > 1.0f) {
                throttle = throttle / unk98;
                if (throttle < 0.1f) {
                    throttle = 0.1f;
                }
            }
        }
    }
    if (g_options.difficulty == DIFFICULTY_NOVICE) {
        float cap = 1.0f - g_aiNoviceThrottleCut;
        if (cap < throttle) {
            throttle = cap;
        }
    }
    if (throttle < 0.5f) {
        if (vel.Length() < 5.0f) {
            throttle = 0.5f;
            brake = 0;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x49d480
void AIDriver::SetCarSteering(float steer)
{
    float value = SteerToAxis(steer);
    player->car->SetSteering(value);
}

// FUNCTION: RALLYTROPHY 0x49d4b0
void AIDriver::SetCarPedals()
{
    Car* car = player->car;
    if (throttle > 1.0f) {
        throttle = 1.0f;
    }
    car->SetThrottle(throttle);
    if (brake > 1.0f) {
        brake = 1.0f;
    }
    car->SetBrake(brake);
}

// FUNCTION: RALLYTROPHY 0x49d510
// Steering angle to the steering input -1..1: divided by the mean of the two full lock angles.
float AIDriver::SteerToAxis(float steer)
{
    Car* car = player->car;
    float value = steer / ((car->lockOut + car->lockIn) * 0.5f);
    if (value < -1.0f) {
        return -1.0f;
    }
    if (value > 1.0f) {
        return 1.0f;
    }
    return value;
}

// FUNCTION: RALLYTROPHY 0x49d560
// Finds the path segment closest to the car and stores its index in Player::segmentIndex. `full`: tests all segments, else the
// current one, the four after it and the one before it.
// Every path ends in the one trailing `segmentIndex = bestIndex`; VC6 clones that store per exit as the original.
// History: analysis/history/ai_driver.md
void AIDriver::FindNearestSegment(int full)
{
    Car* car = player->car;
    float best = 10000.0f;
    int bestIndex = -1;
    AiPath* path = player->GetAiPath();
    Vec3 pos = car->body->position;
    if (!full) {
        for (int i = 0; i < 5; i++) {
            unsigned index = SegmentIndex(player) + i;
            if (index >= path->m_segments.size()) {
                index -= path->m_segments.size();
            }
            float d = DistanceToSegment(&pos, path->At(index));
            if (d < best) {
                best = d;
                bestIndex = index;
            }
        }
        int previous = SegmentIndex(player) - 1;
        if (previous < 0) {
            previous += path->m_segments.size();
        }
        if (DistanceToSegment(&pos, path->At(previous)) < best) {
            bestIndex = previous;
        }
    } else {
        for (unsigned i = 0; i < player->GetAiPath()->m_segments.size(); i++) {
            float d = DistanceToSegment(&pos, player->GetAiPath()->m_segments[i]);
            if (d < best) {
                best = d;
                bestIndex = i;
            }
        }
    }
    player->segmentIndex = bestIndex;
}

// FUNCTION: RALLYTROPHY 0x49d720
// Distance from `point` to the segment's three-part polyline: startNode -> control[0] -> control[1] -> endNode.
// History: analysis/history/ai_driver.md
float AIDriver::DistanceToSegment(Vec3* point, AiSegment* seg)
{
    Vec3 dir;
    Vec3 nearest;
    dir = seg->control[0] - seg->startNode->position;
    ClosestPointOnSegment(point, &seg->startNode->position, &dir, &nearest);
    dir = *point - nearest;
    float best = dir.Length();
    dir = seg->control[1] - seg->control[0];
    ClosestPointOnSegment(point, &seg->control[0], &dir, &nearest);
    dir = *point - nearest;
    if (dir.Length() < best) {
        best = dir.Length();
    }
    dir = seg->endNode->position - seg->control[1];
    ClosestPointOnSegment(point, &seg->control[1], &dir, &nearest);
    dir = *point - nearest;
    if (dir.Length() < best) {
        best = dir.Length();
    }
    return best;
}

// FUNCTION: RALLYTROPHY 0x49d950
// Steering angle: gain (OversteeringStrength + skill) times the offset from the target, with the wander factor.
float AIDriver::ProportionalSteer(float unused)
{
    return (skill[2] + tuning[3]) * (avoidSteer - steerOffset) * steerWander;
}

// The length of UpdateLookAheadTarget's second piece, summed (z*z + x*x) + y*y as in the original.
// fakematch: 2026-12-25 (iteration 361, untagged until now): the order of the sum is for the bytes only; with Vec3::Length(), as for the first piece, 4 bytes
// differ: dir2.y has a lower symbol number than x and z, and the sort key wraps between them (c2trace).
static inline float LenZXY(const Vec3& v) { return (float)sqrt((v.z * v.z + v.x * v.x) + v.y * v.y); }

// FUNCTION: RALLYTROPHY 0x49d970
// Finds the point to steer for: goes along the path by the look-ahead distance (forward speed * 1.43 + 1 m, at least 5 and,
// with limitLookAhead, at most 36), takes the point of the racing line there and stores its sideways part as steerOffset. Always returns 0.
// The names of the locals fix the frame slots (tools/localslots.py): the unused one must be at the original's ebp-0x80.
// History: analysis/history/ai_driver.md
float AIDriver::UpdateLookAheadTarget()
{
    Vec3 toTarget;
    Vec3 lateral;
    Vec3 side;
    pathPointAhead.y = 0;
    pathPoint.y = 0;
    Vec2 pts[5];
    float w[4];
    segmentPos = 0;
    Player* owner = player;
    Car* car = owner->car;
    AiPath* path = owner->GetAiPath();
    AiSegment* seg = path->At(SegmentIndex(owner));
    AiSegment* next = path->At(SegmentIndex(owner) + 1);
    CarBody* body = car->body;
    Vec3 vel;
    vel.x = body->vel.x;
    vel.z = body->vel.z;
    vel.y = 0;
    Vec3 fwd;
    fwd.x = body->local.m[8];
    fwd.z = body->local.m[10];
    fwd.y = body->local.m[9];
    Vec3 vel2 = body->vel;
    float look = 5.0f;
// The length written out: the original loads z, y, x, the inline Vec3::Length gives x, z, y.
    if ((float)sqrt(vel2.x * vel2.x + vel2.y * vel2.y + vel2.z * vel2.z) > 0.0f) {
        look = (vel2.y * fwd.y + vel2.z * fwd.z + vel2.x * fwd.x) * g_aiLookAheadTime + 1.0f;
        if (look < 5.0f) {
            look = 5.0f;
        }
    }
    if (limitLookAhead != 0) {
        if (look > 36.0f) {
            look = 36.0f;
        }
    }
    int index = SegmentIndex(owner);
    int phase = splinePhase;
    Vec3 dir;
    Vec3 dir2;
    switch (phase) {
    case 0:
        dir = seg->control[0] - seg->startNode->position;
        dir2 = seg->control[1] - seg->control[0];
        break;
    case 1:
        dir = seg->control[1] - seg->control[0];
        dir2 = seg->endNode->position - seg->control[1];
        break;
    case 2:
        dir = seg->endNode->position - seg->control[1];
        dir2 = next->control[0] - seg->endNode->position;
        break;
    }
    dir.y = 0;
    dir2.y = 0;
    int k1 = index + 1;
    // fakematch: 2026-12-25 (iteration 361, untagged until now): the double and the sum without y are for the stack only; `* dir.Length()` gives the same code, but
    // the unwind code of one temporary then names another slot (tools/ehcheck.py: [ebp-0x78], the original has [ebp-0x80]).
    double ls0 = sqrt(dir.x * dir.x + dir.z * dir.z);
    float acc = (1.0f - (float)splineParam) * ls0;
    // The loop as the original's control flow shows it: the header test is not copied to the bottom (a bool-valued condition,
    // which VC6 does not rotate) and the bottom has its own test that jumps back to the header. The `(bool)` is a stand-in:
    // the original's exact condition is unknown (a bool variable, `!= 0`, `?:` or an inline bool helper give the same bytes).
    // fakematch: 2026-12-25 (iteration 361, untagged until now): the cast means nothing to a reader; without it 2636 bytes instead of 2648 (the loop is rotated).
    while ((bool)(acc < look)) {
        phase++;
        if (phase > 2) {
            phase = 0;
            index++;
            k1++;
            seg = path->At(index);
            next = path->At(k1);
        }
        switch (phase) {
        case 0:
            dir = seg->control[0] - seg->startNode->position;
            dir2 = seg->control[1] - seg->control[0];
            break;
        case 1:
            dir = seg->control[1] - seg->control[0];
            dir2 = seg->endNode->position - seg->control[1];
            break;
        case 2:
            dir = seg->endNode->position - seg->control[1];
            dir2 = next->control[0] - seg->endNode->position;
            break;
        }
        dir.y = 0;
        dir2.y = 0;
        acc += (float)sqrt(dir.x * dir.x + dir.z * dir.z);
        if (acc >= look) break;
    }
    lookAheadSegment = seg;
    AiSegment* seg2 = path->At(index + 2);
    float t = (dir.Length() - (acc - look)) / dir.Length();
    if (t == 0.0f) {
        t = 0.0f;
    }
    switch (phase) {
    case 0:
        pts[0].x = seg->startNode->position.x; pts[0].y = seg->startNode->position.z;
        pts[1].x = seg->control[0].x; pts[1].y = seg->control[0].z;
        pts[2].x = seg->control[1].x; pts[2].y = seg->control[1].z;
        pts[3].x = seg->endNode->position.x; pts[3].y = seg->endNode->position.z;
        pts[4].x = next->control[0].x; pts[4].y = next->control[0].z;
        w[0] = seg->startNode->offset; w[1] = seg->offsetControl0;
        w[2] = seg->offsetControl1; w[3] = seg->endNode->offset;
        break;
    case 1:
        pts[0].x = seg->control[0].x; pts[0].y = seg->control[0].z;
        pts[1].x = seg->control[1].x; pts[1].y = seg->control[1].z;
        pts[2].x = seg->endNode->position.x; pts[2].y = seg->endNode->position.z;
        pts[3].x = next->control[0].x; pts[3].y = next->control[0].z;
        pts[4].x = next->control[1].x; pts[4].y = next->control[1].z;
        w[0] = seg->offsetControl0; w[1] = seg->offsetControl1;
        w[2] = seg->endNode->offset; w[3] = next->offsetControl0;
        break;
    case 2:
        pts[0].x = seg->control[1].x; pts[0].y = seg->control[1].z;
        pts[1].x = seg->endNode->position.x; pts[1].y = seg->endNode->position.z;
        pts[2].x = next->control[0].x; pts[2].y = next->control[0].z;
        pts[3].x = next->control[1].x; pts[3].y = next->control[1].z;
        pts[4].x = next->endNode->position.x; pts[4].y = next->endNode->position.z;
        w[0] = seg->offsetControl1; w[1] = seg->endNode->offset;
        w[2] = next->offsetControl0; w[3] = next->offsetControl1;
        break;
    case 3: // never reached: phase is 0..2
        pts[0].x = seg->endNode->position.x; pts[0].y = seg->endNode->position.z;
        pts[1].x = next->control[0].x; pts[1].y = next->control[0].z;
        pts[2].x = next->control[1].x; pts[2].y = next->control[1].z;
        pts[3].x = next->endNode->position.x; pts[3].y = next->endNode->position.z;
        pts[4].x = seg2->control[0].x; pts[4].y = seg2->control[0].z;
        w[0] = seg->endNode->offset; w[1] = next->offsetControl0;
        w[2] = next->offsetControl1; w[3] = next->endNode->offset;
        break;
    }
    float f1 = g_aiPathStep / dir.Length();
    float len2 = LenZXY(dir2);
    float f2 = g_aiPathStep / len2;
    Vec3Slot* spline = &splineParams;        // the original keeps &splineParams in a register for the stores and the Spline calls
    SetSpline(splineParams, t);
    targetLineOffset = spline->Spline(w[0], w[1], w[2], w[3]);
    pathPoint.x = spline->Spline(pts[0].x, pts[1].x, pts[2].x, pts[3].x);
    pathPoint.z = spline->Spline(pts[0].y, pts[1].y, pts[2].y, pts[3].y);
    float u = t + f1;
    if (u <= 1.0f) {
        SetSpline(*spline, u);
        pathPointAhead.x = spline->Spline(pts[0].x, pts[1].x, pts[2].x, pts[3].x);
        pathPointAhead.z = spline->Spline(pts[0].y, pts[1].y, pts[2].y, pts[3].y);
    } else {
        // The original multiplies ((u - 1) * length) * f2. The length is a double and the scale by f2 its own statement: VC6
        // pops a dead x87 variable at the first instruction that leaves no expression value on the stack, so the length is
        // popped before the f2 multiply.
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the double and the separate `u2 *= f2` are for the bytes only; one statement gives 16 differing bytes, a float len 11.
        double len = dir.Length();
        float u2 = (u - 1.0f) * len;
        u2 *= f2;
        SetSpline(*spline, u2);
        pathPointAhead.x = spline->Spline(pts[1].x, pts[2].x, pts[3].x, pts[4].x);
        pathPointAhead.z = spline->Spline(pts[1].y, pts[2].y, pts[3].y, pts[4].y);
    }
    predictedHalfWidth = seg->startNode->halfWidth;
    curve = seg->curve;
    targetDirection = pathPointAhead - pathPoint;
    // perpendicular of the path direction, normalised in the plane
    // The two y zeros are written before lateral.x / z, so the lateral.z store is followed directly by its read in the
    // length: VC6 then keeps the value (`fst lateral.z; fmul lateral.z`, the original's).
    lateral.y = 0;
    steerTarget.y = 0;
    lateral.x = targetDirection.z;
    lateral.z = -targetDirection.x;
    float inv = 1.0f / lateral.Length();
    lateral.x = inv * lateral.x;
    lateral.z = inv * lateral.z;
    float m;
    if (inStartPhase != 0) {
        m = (1.0f - startBlend) * startOffset + targetLineOffset * startBlend;
        steerTarget.x = m * lateral.x + pathPoint.x;
    } else {
        // Through the accessor, as in the else arm of the prediction below.
        steerTarget.x = GetTargetLineOffset() * lateral.x + pathPoint.x;
        m = GetTargetLineOffset();
    }
    steerTarget.z = m * lateral.z + pathPoint.z;
    toTarget = steerTarget;
    toTarget -= car->body->position;
    float sx = toTarget.x; toTarget.x = toTarget.z; toTarget.z = -sx;
    toTarget.y = 0;
    toTarget *= 1.0f / toTarget.Length();
    steerOffset = toTarget.y * forward.y + toTarget.z * forward.z + toTarget.x * forward.x;
    toRacingLine = racingLinePoint - player->GetCar()->body->position;
    toRacingLine.y = 0;
    toPathPoint = pathPoint - player->GetCar()->body->position;
    toPathPoint.y = 0;
    return 0.0f;
}





// The path point, track width, racing line point and steerOffset for the place where the car will be in 1.43 s (at most 15 m/s), on the nearest
// spline piece there. Always returns 0.
// FUNCTION: RALLYTROPHY 0x49e3d0
// Which square of a length VC6 loads first follows from the number of its shared-expression temp (key 192 * number
// mod 65536; NOTES); the lines tagged fakematch settle the numbers.
// History: analysis/history/ai_driver.md
float AIDriver::UpdatePredictedTarget()
{
    Vec3 n;
    Vec3 side;
    Vec3 p;
    segmentPos = 0;
    Car* car = player->car;
    AiPath* path = player->GetAiPath();
    AiSegment* cur = path->At(SegmentIndex(player));
    AiSegment* next = path->At(SegmentIndex(player) + 1);
    AiSegment* prev = path->At(SegmentIndex(player) - 1);

    // Where the car will be in 1.43 seconds (horizontal speed capped at 15).
    CarBody* body = car->body;
    p = body->vel;
    p.y = 0;
    float speed = p.Length();
    if (speed > g_aiMaxPredictionSpeed) {

        p *= g_aiMaxPredictionSpeed / speed;
    }
    p = car->body->position + p * g_aiLookAheadTime;
    p.y = 0;

    // Advance while the next segment is closer than the current one.
    int i = 0;
    float dCur;
    float dNext;
    do {
        dCur = DistanceToSegment(&p, cur);
        dNext = DistanceToSegment(&p, next);
        if (dCur > dNext) {
            prev = cur;
            cur = next;
            next = path->At(SegmentIndex(player) + i + 2);
        }
        i++;
    } while (dCur > dNext);

#define u0 (&cur->control[0])
#define u1 (&cur->control[1])

    // The segment is three pieces: startNode -> u0, u0 -> u1, u1 -> endNode; find the point nearest to p on each.
    Vec3 v0;
    v0.x = u0->x - cur->startNode->position.x;
    v0.z = u0->z - cur->startNode->position.z;
    v0.y = 0.0f;
    float len0 = v0.Length();
    ClosestPointOnSegment(&p, &cur->startNode->position, &v0, &n);
    v0 = n - p;
    v0.y = 0.0f;
    Vec3 v1;
    v1.x = u1->x - u0->x;
    v1.z = u1->z - u0->z;
    v1.y = 0.0f;
    float len1 = v1.Length();
    ClosestPointOnSegment(&p, u0, &v1, &n);
    v1 = n - p;
    v1.y = 0.0f;
    Vec3 v2;
    v2.x = cur->endNode->position.x - u1->x;
    v2.z = cur->endNode->position.z - u1->z;
    v2.y = 0.0f;
    float len2 = v2.Length();
    ClosestPointOnSegment(&p, u1, &v2, &n);
    v2 = n - p;
    v2.y = 0.0f;

    // Gap between this segment's end and the next segment's first corner.
    Vec3 gap;
    gap.x = next->control[0].x - cur->endNode->position.x;
    gap.z = next->control[0].z - cur->endNode->position.z;
    gap.y = 0.0f;
    float lenGap = gap.Length();
    // 2026-12-23 (iteration 317): fakematch: the sum in two statements, spline and t2 at function scope: the shared-expression numbers of the
    // squares below decide which operand loads first, and they need these counts (NOTES).
    // 2026-12-24 (iteration 338): the sum is one statement again; the scopes of spline and t2 stay.
    float total = len0 + (len2 + len1);
    Vec3Slot* spline;
    float t2;

    if (v0.Length() < v1.Length() && v0.Length() < v2.Length()) {
        // Nearest to the first piece.
        float step0 = g_aiPathStep / len0;
        float step1 = g_aiPathStep / len1;
        v0 += p;
        v0 -= cur->startNode->position;
        v0.y = 0.0f;
        n = *u0 - cur->startNode->position;
        spline = &splineParams;
        float t = v0.Length() / sqrtf(n.SquaredLength());
        predictedSegmentPos = t * len0 / total;
        SetSpline(*spline, t);
        targetLineOffset = spline->Spline(prev->offsetControl1, cur->startNode->offset, cur->offsetControl0, cur->offsetControl1);
        pathPoint.x = spline->Spline(prev->control[1].x, cur->startNode->position.x, u0->x, u1->x);
        pathPoint.z = spline->Spline(prev->control[1].z, cur->startNode->position.z, u0->z, u1->z);
        t2 = t + step0;
        if (t2 <= 1.0f) {
            SetSpline(*spline, t2);
            pathPointAhead.x = spline->Spline(prev->control[1].x, cur->startNode->position.x, u0->x, u1->x);
            pathPointAhead.z = spline->Spline(prev->control[1].z, cur->startNode->position.z, u0->z, u1->z);
        } else {
            t2 = (t2 - 1.0f) * len0; // original chains ((t2-1)*len)*step through one temp
            t2 = t2 * step1;
            SetSpline(*spline, t2);
            pathPointAhead.x = spline->Spline(cur->startNode->position.x, u0->x, u1->x, cur->endNode->position.x);
            pathPointAhead.z = spline->Spline(cur->startNode->position.z, u0->z, u1->z, cur->endNode->position.z);
        }
    } else if (v2.Length() > v1.Length()) {
        // Nearest to the middle piece.
        float step1 = g_aiPathStep / len1;
        float step2 = g_aiPathStep / len2;
        v1 += p;
        v1 -= *u0;
        v1.y = 0.0f;
        n = *u1 - *u0;
        spline = &splineParams;
        float t = v1.Length() / sqrtf(n.SquaredLength());
        predictedSegmentPos = t * len1 + len0;
        predictedSegmentPos /= total;
        SetSpline(*spline, t);
        targetLineOffset = spline->Spline(cur->startNode->offset, cur->offsetControl0, cur->offsetControl1, cur->endNode->offset);
        pathPoint.x = spline->Spline(cur->startNode->position.x, u0->x, u1->x, cur->endNode->position.x);
        pathPoint.z = spline->Spline(cur->startNode->position.z, u0->z, u1->z, cur->endNode->position.z);
        t2 = t + step1;
        if (t2 <= 1.0f) {
            SetSpline(*spline, t2);
            pathPointAhead.x = spline->Spline(cur->startNode->position.x, u0->x, u1->x, cur->endNode->position.x);
            pathPointAhead.z = spline->Spline(cur->startNode->position.z, u0->z, u1->z, cur->endNode->position.z);
        } else {
            t2 = (t2 - 1.0f) * len1; // original chains ((t2-1)*len)*step through one temp
            t2 = t2 * step2;
            SetSpline(*spline, t2);
            pathPointAhead.x = spline->Spline(u0->x, u1->x, cur->endNode->position.x, next->control[0].x);
            pathPointAhead.z = spline->Spline(u0->z, u1->z, cur->endNode->position.z, next->control[0].z);
        }
    } else {
        // Nearest to the last piece.
        float step2 = g_aiPathStep / len2;
        float stepGap = g_aiPathStep / lenGap;
        v2 += p; // v2.y is 0: the original copies p.y here; v2.y is reset below
        v2 -= *u1;
        v2.y = 0.0f;
        n = cur->endNode->position - *u1;
        spline = &splineParams;
        float t = v2.Length() / sqrtf(n.SquaredLength());
        predictedSegmentPos = t * len2 + len1 + len0;
        predictedSegmentPos /= total;
        SetSpline(*spline, t);
        targetLineOffset = spline->Spline(cur->offsetControl0, cur->offsetControl1, cur->endNode->offset, next->offsetControl0);
        pathPoint.x = spline->Spline(u0->x, u1->x, cur->endNode->position.x, next->control[0].x);
        pathPoint.z = spline->Spline(u0->z, u1->z, cur->endNode->position.z, next->control[0].z);
        t2 = t + step2;
        if (t2 <= 1.0f) {
            SetSpline(*spline, t2);
            pathPointAhead.x = spline->Spline(u0->x, u1->x, cur->endNode->position.x, next->control[0].x);
            pathPointAhead.z = spline->Spline(u0->z, u1->z, cur->endNode->position.z, next->control[0].z);
        } else {
            t2 = (t2 - 1.0f) * len2; // original chains ((t2-1)*len)*step through one temp
            t2 = t2 * stepGap;
            SetSpline(*spline, t2);
            pathPointAhead.x = spline->Spline(u1->x, cur->endNode->position.x, next->control[0].x, next->control[1].x);
            pathPointAhead.z = spline->Spline(u1->z, cur->endNode->position.z, next->control[0].z, next->control[1].z);
        pathPointAhead.y = 0.0f;
        }
    }

    // Blend the node values and take the line direction.
    // 2026-12-25 (iteration 358): fakematch: the parentheses around the first product add the one entry the scheduling window is short of (as at trackHalfWidth
    // above); without them 2 bytes. The blend in statements through a local is gone: its operand order came from targetLineOffset read without the accessor below.
    predictedHalfWidth = ((1.0f - predictedSegmentPos) * cur->startNode->halfWidth) + cur->endNode->halfWidth * predictedSegmentPos;
    curve = cur->curve;
    targetDirection = pathPointAhead - pathPoint;
    side.x = targetDirection.z;
    side.y = 0;
    side.z = -targetDirection.x;
    side *= 1.0f / side.Length();
    steerTarget.y = 0;
    if (inStartPhase) {
        // fakematch: 2026-12-25 (iteration 361, untagged until now): a double only for the bytes; as a float the function is 3572 bytes instead of 3592.
        double lineOffset = (1.0f - startBlend) * startOffset + GetTargetLineOffset() * startBlend;
        steerTarget.x = side.x * lineOffset + pathPoint.x;
        steerTarget.z = side.z * lineOffset + pathPoint.z;
    } else {
        steerTarget.x = GetTargetLineOffset() * side.x + pathPoint.x;
        steerTarget.z = GetTargetLineOffset() * side.z + pathPoint.z;
    }

    // Steering offset: the target's side of the car's heading.
    n = steerTarget;
    n -= car->body->position;
    // n.y = 0 after the swap (the original's store sits between the z subtract and the px store); written before it, VC6 kept
    // the scaled n.z on the x87 stack for the steerOffset dot, the original stores and reloads it.
    float px = n.x;
    n.x = n.z;
    n.z = -px;
    n.y = 0;
    // The plain normalise (n.y is 0; scaling it keeps the original's n.y * forward.y term below).
    n *= 1.0f / n.Length();
    // The original adds (y + z) + x; with n.Length() above VC6 gives that order.
    steerOffset = n.y * forward.y + n.z * forward.z + n.x * forward.x;

    toRacingLine = racingLinePoint - player->car->body->position;
    toRacingLine.y = 0;
    toPathPoint = pathPoint - player->car->body->position;
    toPathPoint.y = 0;
    return 0.0f;
}
#undef u0
#undef u1


// FUNCTION: RALLYTROPHY 0x49f1e0
void AIDriver::UpdateStuck()
{
    UpdateStuckState(lastDt);
}

// FUNCTION: RALLYTROPHY 0x49f1f0
// Decides whether the driver can pass another car: 1 if its squared speed times 2.5 is above the other's (times 1.5 is enough for a
// local human closer than 12 m). Also sets overtakeFactor, the divisor of the throttle behind that car: 0 (no effect) unless
// this car is at least as fast; it grows with the ratio of the speeds and as the distance falls below 15 m.
// EXACT. What makes it match: the speeds are sqrtf(SquaredLength()) (with Vec3::Length() 499 bytes instead of 522), a and b
// are copied by the Vec3 constructor (the original copies x, y, z), and q1 names a.z first, as q2 does.
// History: analysis/history/ai_driver.md
int AIDriver::CanOvertake(Player* other)
{
    int result = 0;
    Player* me = player;
    Car* theirs = other->car;
    Car* mine = me->car;
    Vec3 offset = theirs->body->position - mine->body->position;
    offset.y = 0;
    float distance = sqrtf(offset.SquaredLength());
    float closeness = 15.0f - distance;
    if (closeness < 1.0f) {
        closeness = 1.0f;
    }
    Vec3 a(me->car->body->vel);
    Vec3 b(theirs->body->vel);
    float speed1 = sqrtf(a.SquaredLength());
    float speed2 = sqrtf(b.SquaredLength());
    float ratio = speed1 / speed2;
    float q1 = a.z * a.z + a.y * a.y + a.x * a.x;
    float q2 = b.z * b.z + b.y * b.y + b.x * b.x;
    if (q1 * 2.5f > q2 || other->local && distance < 12.0f && q1 * 1.5f > q2) {
        result = 1;
    }
    float factor = 0.0f;
    if (speed1 > 5.0f || (speed1 > 2.0f && inStartPhase == 1) || other->local) {
        if (ratio >= 1.0f) {
            factor = (ratio * closeness + 1.0f) * 2.0f;
        }
    }
    if (result) {
        factor *= 1.25f;
    }
    overtakeFactor = factor;
    return result;
}

// FUNCTION: RALLYTROPHY 0x49f400
// wheelSpin and wheelLock (0..1): how far the largest slip ratio of the driven wheels on the ground is above 0.2, and the
// smallest below -0.2. A slip below -1 gives no wheelLock.
void AIDriver::UpdateTractionLimits()
{
    float sum = 0.0f;
    float min = 1.0f;
    float max = -1.0f;
    int count = 0;
    Car* car = player->car;
    for (int i = 0; i < 4; i++) {
        Wheel* wheel = &car->wheel[i];
        if (wheel->driven && wheel->active) {
            float v = car->wheel[i].lonSlipRatio;
            count++;
            sum += v;
            if (v > max) {
                max = v;
            }
            if (v < min) {
                min = v;
            }
        }
    }
    if (count == 0) {
        wheelSpin = 0;
        return;
    }
    if (max > 0.2f) {
        wheelSpin = max - 0.2f;
    } else {
        wheelSpin = 0;
    }
    if (wheelSpin < 0.0f) {
        wheelSpin = 0;
    } else if (wheelSpin > 1.0f) {
        wheelSpin = 1.0f;
    }
    if (min < -0.2f && !(min < -1.0f)) {
        wheelLock = -(min + 0.2f);
    } else {
        wheelLock = 0;
    }
    if (wheelLock < 0.0f) {
        wheelLock = 0;
    } else if (wheelLock > 1.0f) {
        wheelLock = 1.0f;
    }
}

// FUNCTION: RALLYTROPHY 0x49f560
// Counts how long (ms) the car is stuck, puts it back on the track after the limit and then waits 1000 ms. stuckState: 1 no wheel and
// no body contact, 2 stands still on its body, 3 stands still with a wheel off the surfaces 0..4, 4 a wheel on a surface with a reset flag.
// Bug of the original: the test for state 4 compares the state with 4000, so state 4 never resets the car.
void AIDriver::UpdateStuckState(float dt)
{
    int active = 0;
    int inRange = 0;
    int surfaced = 0;
    int rough = 0;
    if (!(stuckCooldown < 0.0f)) {
        stuckCooldown -= dt;
    }
    if (stuckCooldown < 0.0f) {
        Car* car = player->car;
        for (int i = 0; i < 4; i++) {
            if (car->wheel[i].active) {
                active++;
                int surface = car->wheelSurface[i];
                if (surface < 5) {
                    inRange++;
                }
                int grip = car->stage->reset[surface];
                if (grip) {
                    surfaced++;
                    if (grip > 1) {
                        rough++;
                    }
                }
            }
        }
        if (surfaced > 0) {
            stuckState = 4;
            stuckTime += dt;
        } else if (active == 0 && car->bodyContact == 0) {
            stuckState = 1;
            stuckTime += dt;
        } else {
            if (car->body->vel.SquaredLength() < 1.0f) {
                if (car->bodyContact != 0) {
                    stuckState = 2;
                    stuckTime += dt;
                } else if (inRange < 4) {
                    stuckState = 3;
                    stuckTime += dt;
                }
            } else {
                stuckState = 0;
                stuckTime = 0;
                return;
            }
        }
        if (stuckState == 1 && g_resetTimeAir * 1000.0f < stuckTime
            || stuckState == 2 && g_resetTimeJam * 1000.0f < stuckTime
            || stuckState == 3 && g_resetTimeOutOfTrack * 1000.0f < stuckTime
            || (float)stuckState == 4000.0f && (stuckTime > g_resetTimeIllegal1 || rough != 0 && stuckTime > g_resetTimeIllegal2)) {
            g_race.netRace->RespawnPlayer(player);
            stuckCooldown = 1000.0f;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x49f790
// SetSkill: copies the three skill values of a rally.
void AIDriver::SetSkill(int rally)
{
    skill[0] = g_aiSkillOffsets[rally][0];
    skill[1] = g_aiSkillOffsets[rally][1];
    skill[2] = g_aiSkillOffsets[rally][2];
}

// FUNCTION: RALLYTROPHY 0x49f7d0
// Moves the random factors of steering and throttle toward their targets by 0.0001 per call. A new target (1 +- n per cent) is
// drawn only when the factor is exactly equal to the old one.
void AIDriver::UpdateWander()
{
    int difficulty = g_options.difficulty;
    if (steerWander == steerWanderTarget) {
        int n = g_aiWander[difficulty].steer;
        // The original divides (the constant has its own place in .rdata, 0x4e15c8: VC6 names an unrounded reciprocal differently).
        steerWanderTarget = (rand() % (2 * n) - n) / 100.0f + 1.0f;
    } else if (steerWanderTarget > steerWander) {
        steerWander += 0.0001f;
    } else {
        steerWander -= 0.0001f;
    }
    if (throttleWander == throttleWanderTarget) {
        int n = g_aiWander[difficulty].throttle;
        throttleWanderTarget = (rand() % (2 * n) - n) / 100.0f + 1.0f;
    } else if (throttleWanderTarget > throttleWander) {
        throttleWander += 0.0001f;
    } else {
        throttleWander -= 0.0001f;
    }
}

// FUNCTION: RALLYTROPHY 0x49f8e0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x49f900
// SYMBOL: _$E22
