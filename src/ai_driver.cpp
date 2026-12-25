// AI driver, part 1 (0x49b8e0-0x49f8df): the computer players' driving logic.
// Formerly src/unk_49b8e0.cpp.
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

// 2026-12-23 (iteration 316): the player's segment on the AI path, read through a getter at every plain read in this file. Really a member of Player beside
// GetAiPath(); it stands here because any new declaration in include/unk_481390.h flips StageConfigLoader::LoadConfig 0x411600 (tie by symbol count mod 64, NOTES 199).
static inline int SegmentIndex(const Player* player) { return player->segmentIndex; }
// 2026-12-23 (iteration 318): PV (a POD twin of Vec3), its linker alias and SubV retired, no user left: UpdatePathTarget uses Vec3 itself. Previous lines:
// commit 66df2da8.
// 2026-12-21 (iteration 284): PV stays for UpdatePathTarget, where it is measured: P as a Vec3 adds an EH state (maxState 9, the
// original's 8; 2786 -> 2797 differing) and SubV through Vec3 temps (a Vec3 overload) re-associates Q's length (x87check --sym
// --resolve --locals 1 regrouped; raw insdiff 568 -> 578). The diff locals of UpdatePathTarget / FUN_0049d060 are Vec3 (identical).
__forceinline static void SetV(Vec3& d, const Vec3& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3, so the ScenePoint overload below is the Vec3 one above.
#if 0
__forceinline static void SetV(Vec3& d, const ScenePoint& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
#endif

// 2026-12-24 (iteration 345): a structure per difficulty (the table is aligned to 8 in the original, an array of int is not). Previous lines: commit 2ab26e6c.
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
extern float g_resetTimeAir;             // stuck times in seconds (0x501518..0x501528)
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
// 2026-12-24 (iteration 342): the fun_00... declarations (and their linker aliases) that nothing used are gone. Previous lines: commit 1c250117.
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
// 2026-12-24 (iteration 341): plain float zeros. Previous lines: commit a8c87605.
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
    // 2026-12-18 (iteration 271): unk17c is lookAheadSegment (previous line `unk17c = 0;`: commit da8e196).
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

// Helper keeps these three stores at their source position (flat stores sink above the zero stores).
static __forceinline void StoreTuning345(float* t) { t[3] = g_aiOversteeringStrength; t[4] = g_aiSlowDownHardness; t[5] = g_aiSlowDownStart; }
#pragma auto_inline(off)
static __forceinline void SetZero(float& f) { f = 0; }
// FUNCTION: RALLYTROPHY 0x49bb80
// 2026-12-24 (iteration 341): the path points are cleared through a float helper. Previous lines: commit a8c87605.
// Init: default tuning, clears the state and reads data/extras/ai_<car model>.ini.
// The tuning[3..5] stores are wrapped in forceinline StoreTuning345 placed after unk168 (the helper pins the store
// group).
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
    SetZero(pathPointAhead.x);
    SetZero(pathPoint.x);
    SetZero(pathPointAhead.z);
    SetZero(pathPoint.z);
    // 2026-12-18 (iteration 271): unk17c is lookAheadSegment (previous line `unk17c = 0;`: commit da8e196).
    lookAheadSegment = 0;
    curSegment = 0;
    unk560 = 0;
    unk168 = 0;
    StoreTuning345(tuning);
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
#pragma auto_inline(on)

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
// 2026-12-21 (iteration 284): forward is a Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `static __forceinline void
// Normalize(Vec3Slot& v)`.
static __forceinline void Normalize(Vec3& v)
{
    // 2026-12-24 (iteration 337): Vec3::operator*= and Length(). Previous lines: commit f36ec135.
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
            int time = g_race.netRace->m_time;
            if (time > 10000) {
                inStartPhase = 0;
            } else {
                // 2026-12-24 (iteration 345): the original divides (the constant has its own place in .rdata, 0x4e27b4: VC6 names an unrounded reciprocal differently). Previous lines: commit e4b59d99.
                startBlend = time / 10000.0f;
            }
        }
        float steer = ComputeSteer();
        CheckObstacles();
        UpdateTractionLimits();
        // 2026-12-18 (iteration 271): FUN_0049e3d0 is UpdatePredictedTarget (previous line `FUN_0049e3d0();`: commit da8e196).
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
    // 2026-12-18 (iteration 271): FUN_0049d970 is UpdateLookAheadTarget (previous line `FUN_0049d970();`: commit da8e196).
    UpdateLookAheadTarget();
    return ProportionalSteer(target);
}

// original: FUN_004a7f30 is Vec3Slot::Spline (a Catmull-Rom spline through p1..p2 with x,y,z = t, t^2, t^3).
// g_aiPathStep: the 1.25 m between the two points that give the path direction.

// unk134 as the spline parameter block: x, y, z = t, t^2, t^3 for Vec3Slot::Spline.
// 2026-12-21 (iteration 284): a free helper on the real Vec3Slot replaces the AiSpline view (a derived struct reached through
// `(AiSpline*)&unk134` casts); identical bytes in UpdatePathTarget / UpdatePredictedTarget. Old lines (commit f1e7bcc):
#if 0
struct AiSpline : Vec3Slot {
    void Set(float t)
    {
        x = t;
        y = t * t;
        z = y * t;
    }
};
#endif
// 2026-12-23 (iteration 317): z as t * t * t: same bytes at every site, but one shared expression less each, which UpdatePredictedTarget
// needs. Previous line: commit ee7ce195.
static inline void SetSpline(Vec3Slot& s, float t)
{
    s.x = t;
    s.y = t * t;
    s.z = t * t * t;
}

// v += s per component (s through a pointer register, as the original's [ebx], [ebx+4], [ebx+8]).
// 2026-12-21 (iteration 284): unk140 is a Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `static __forceinline void
// AddV(ScenePoint& v, const Vec3Slot& s)`.
static __forceinline void AddV(Vec3& v, const Vec3& s)
{
    v.x += s.x;
    v.y += s.y;
    v.z += s.z;
}

// ScenePoint (the original's vector class) with the AI code's own length helpers. As members (through `this`) they
// let VC6 keep y/z on the x87 stack when a call is CSE'd, as the original does; free helpers do not. The assignment
// from ScenePoint lets operator- results and members be assigned (the derived class hides the base operator=).
// 2026-12-21 (iteration 284): spelled Vec3 (ScenePoint is its typedef). Previous line (commit f1e7bcc): `struct AiVec3 : ScenePoint {` /
// `AiVec3& operator=(const ScenePoint& o) { ScenePoint::operator=(o); return *this; }`.
// 2026-12-23 (iteration 318): moved up from UpdatePredictedTarget, UpdatePathTarget uses it too.
// 2026-12-25 (iteration 350): left only for the grouped length of `nearest` and `n` in UpdatePathTarget; every other vector is a Vec3, whose scale is the same, and
// UpdatePredictedTarget has sqrtf(n.SquaredLength()). Previous lines: commit 136fa465.
// LEAD (2026-12-25, iteration 350): that form for n's d1 / d2 in UpdatePathTarget is 58 of 3877 bytes off: the sum is (x + y) + z there and (x + z) + y in the
// original; for `nearest` 3871 bytes, Vec3::Length() 3869.
struct AiVec3 : Vec3 {
    AiVec3& operator=(const Vec3& o) { Vec3::operator=(o); return *this; }
    // 2026-12-20 (iteration 279): n's length (the t /= n... divisors of UpdatePredictedTarget) is (x + z) + y in the original, but
    // VC6 re-associates LengthXZY there to (z + y) + x; the parenthesised copy keeps it (parentheses in LengthXZY itself break the
    // v0 / v1 / v2 sites, whose original association is the re-associated one: compared per fsqrt chain).
    // 2026-12-23 (iteration 317): LengthXZY() and LengthXZ() retired, no user left (Vec3::Length() everywhere). Previous lines: commit ee7ce195.
    float LengthXZYGrouped() const { return (float)sqrt((x * x + z * z) + y * y); }
    // 2026-12-22 (iteration 291): the vector scale (the inline `operator*=(float)` of the original's other vector classes: ColVec,
    // stage.h, unk_46d830.h), used by UpdatePredictedTarget's speed cap.
#if 0 // 2026-12-22 (iteration 294): no user left (the cap is the PhysicsStep spelling). Old line (commit c36370d):
    void operator*=(float k) { x *= k; y *= k; z *= k; }
#endif
};
#define POS (&car->body->position)
// FUNCTION: RALLYTROPHY 0x49c130
// 2026-12-23 (iteration 318): EXACT (3882 / 2786 -> 3877 / 0): written in UpdatePredictedTarget's vocabulary (Vec3 operators, Vec3::Length(), literals, unk20 read back at
// each use, t from the quotient of the lengths); two fakematch lines. Previous lines: commit 66df2da8.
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

    // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit f1e7bcc):
    // `Vec3 A; A.x = seg->control[0].x - seg->a->x; A.z = seg->control[0].z - seg->a->z; A.y = 0;`, `Vec3 C; C.x = seg->b->x -
    // seg->control[1].x; C.z = seg->b->z - seg->control[1].z; C.y = 0;`, `Vec3 D; D.x = next->control[0].x - seg->b->x; D.z =
    // next->control[0].z - seg->b->z; D.y = DAT_004e134c;`.
    // 2026-12-23 (iteration 318): the edges as Vec3 operators, Vec3::Length() and the literal 0.0f, as in the exact UpdatePredictedTarget (the notes on SubV and the
    // component sums below are about the code before that). Previous lines: commit 66df2da8.
    Vec3 A;
    A.x = seg->control[0].x - seg->startNode->position.x;
    A.z = seg->control[0].z - seg->startNode->position.z;
    A.y = 0.0f;
    float len0 = A.Length();
    // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
    // lines (commit f1e7bcc): `FUN_004b3dd0(POS, (Vec3*)seg->a, &A, &nearest);`, `FUN_004b3dd0(POS, (Vec3*)(&seg->control[0]), &B,
    // &nearest);`, `FUN_004b3dd0(POS, (Vec3*)(&seg->control[1]), &C, &nearest);`.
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

#if 0 // 2026-12-20 (iteration 282): the edge distances as repeated Length() calls (one CSE each: the original's `fld st(0)` copy of
      // |A|, `fst` of |B| and `fxch; fcomp st(1)`; see the attempt line above the function). Old lines (and the `else if` line below):
    double dA = A.Length();
    float dB = B.Length();
    float t;
    if (dA < dB && (float)sqrt(C.z * C.z + C.x * C.x) > dA) {
    } else if ((float)sqrt(C.z * C.z + C.x * C.x) > dB) {
#endif
    // 2026-12-23 (iteration 318): C.Length() too, the shorter one on the left in both tests: the original keeps |A| / |B| in a slot of their own.
    if (A.Length() < B.Length() && A.Length() < C.Length()) {
        // Nearest to the first edge (node a to the first corner point).
        splinePhase = 0;
        float inv0 = g_aiPathStep / len0;
        float inv1 = g_aiPathStep / len1;
        A += *POS;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // line (commit f1e7bcc): `A -= *(Vec3*)seg->a;`.
        A -= seg->startNode->position;
        A.y = 0.0f;
        // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit
        // f1e7bcc): `SubV((&seg->control[0]), seg->a, &nearest);`, `unk140.x = unk134.Spline(prev->control[1].x, seg->a->x,
        // seg->control[0].x, seg->control[1].x);`, `unk140.z = unk134.Spline(prev->control[1].z, seg->a->z, seg->control[0].z,
        // seg->control[1].z);`, `unk14c.x = unk134.Spline(prev->control[1].x, seg->a->x, seg->control[0].x, seg->control[1].x);`, `unk14c.z
        // = unk134.Spline(prev->control[1].z, seg->a->z, seg->control[0].z, seg->control[1].z);`, `unk14c.x = unk134.Spline(seg->a->x,
        // seg->control[0].x, seg->control[1].x, seg->b->x);`, `unk14c.z = unk134.Spline(seg->a->z, seg->control[0].z, seg->control[1].z,
        // seg->b->z);`.
        // 2026-12-23 (iteration 318): nearest = ... instead of SubV (`nearest` is an AiVec3 for the grouped length, as `n` in UpdatePredictedTarget).
        nearest = seg->control[0] - seg->startNode->position;
        float t = A.Length() / nearest.LengthXZYGrouped();
        splineParam = (int)t;
        // 2026-12-23 (iteration 318): sum, then `/= total`, in all three arms, as unk2c in UpdatePredictedTarget: the quotient of a parenthesised sum
        // leaves one x87 copy too many in the scheduling window, and here the statement gives the symbol numbers the SetSpline products need.
        segmentPos = t * len0;
        segmentPos /= total;
        SetSpline(splineParams, t);
        pathOffset = splineParams.Spline(prev->offsetControl1, seg->startNode->offset, seg->offsetControl0, seg->offsetControl1);
        pathPoint.x = splineParams.Spline(prev->control[1].x, seg->startNode->position.x, seg->control[0].x, seg->control[1].x);
        pathPoint.z = splineParams.Spline(prev->control[1].z, seg->startNode->position.z, seg->control[0].z, seg->control[1].z);
        float t2 = t + inv0;
        if (t2 <= 1.0f) {
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t2);`.
            SetSpline(splineParams, t2);
            pathPointAhead.x = splineParams.Spline(prev->control[1].x, seg->startNode->position.x, seg->control[0].x, seg->control[1].x);
            pathPointAhead.z = splineParams.Spline(prev->control[1].z, seg->startNode->position.z, seg->control[0].z, seg->control[1].z);
        } else {
            // 2026-12-23 (iteration 318): the last factor inside the SetSpline call, in all three arms: its parameter is then the value on the x87 stack.
            t2 = (t2 - 1.0f) * len0;
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t3);`.
            SetSpline(splineParams, t2 * inv1);
            pathPointAhead.x = splineParams.Spline(seg->startNode->position.x, seg->control[0].x, seg->control[1].x, seg->endNode->position.x);
            pathPointAhead.z = splineParams.Spline(seg->startNode->position.z, seg->control[0].z, seg->control[1].z, seg->endNode->position.z);
        }
    } else if (B.Length() < C.Length()) {
        // Nearest to the middle edge.
        splinePhase = 1;
        float inv1 = g_aiPathStep / len1;
        float inv2 = g_aiPathStep / len2;
        B += *POS;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // line (commit f1e7bcc): `B -= *(Vec3*)(&seg->control[0]);`.
        B -= seg->control[0];
        B.y = 0.0f;
        nearest = seg->control[1] - seg->control[0];
        float t = B.Length() / nearest.LengthXZYGrouped();
        splineParam = (int)t;
        segmentPos = t * len1 + len0;
        segmentPos /= total;
        SetSpline(splineParams, t);
        pathOffset = splineParams.Spline(seg->startNode->offset, seg->offsetControl0, seg->offsetControl1, seg->endNode->offset);
        // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit
        // f1e7bcc): `unk140.x = unk134.Spline(seg->a->x, seg->control[0].x, seg->control[1].x, seg->b->x);`, `unk140.z =
        // unk134.Spline(seg->a->z, seg->control[0].z, seg->control[1].z, seg->b->z);`, `unk14c.x = unk134.Spline(seg->a->x,
        // seg->control[0].x, seg->control[1].x, seg->b->x);`, `unk14c.z = unk134.Spline(seg->a->z, seg->control[0].z, seg->control[1].z,
        // seg->b->z);`, `unk14c.x = unk134.Spline(seg->control[0].x, seg->control[1].x, seg->b->x, next->control[0].x);`, `unk14c.z =
        // unk134.Spline(seg->control[0].z, seg->control[1].z, seg->b->z, next->control[0].z);`, `SubV(seg->b, (&seg->control[1]),
        // &nearest);`, `unk140.x = unk134.Spline(seg->control[0].x, seg->control[1].x, seg->b->x, next->control[0].x);`, `unk140.z =
        // unk134.Spline(seg->control[0].z, seg->control[1].z, seg->b->z, next->control[0].z);`, `unk14c.x =
        // unk134.Spline(seg->control[0].x, seg->control[1].x, seg->b->x, next->control[0].x);`, `unk14c.z =
        // unk134.Spline(seg->control[0].z, seg->control[1].z, seg->b->z, next->control[0].z);`, `unk14c.x =
        // unk134.Spline(seg->control[1].x, seg->b->x, next->control[0].x, next->control[1].x);`, `unk14c.z =
        // unk134.Spline(seg->control[1].z, seg->b->z, next->control[0].z, next->control[1].z);`.
        pathPoint.x = splineParams.Spline(seg->startNode->position.x, seg->control[0].x, seg->control[1].x, seg->endNode->position.x);
        pathPoint.z = splineParams.Spline(seg->startNode->position.z, seg->control[0].z, seg->control[1].z, seg->endNode->position.z);
        float t2 = t + inv1;
        if (t2 <= 1.0f) {
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t2);`.
            SetSpline(splineParams, t2);
            pathPointAhead.x = splineParams.Spline(seg->startNode->position.x, seg->control[0].x, seg->control[1].x, seg->endNode->position.x);
            pathPointAhead.z = splineParams.Spline(seg->startNode->position.z, seg->control[0].z, seg->control[1].z, seg->endNode->position.z);
        } else {
            t2 = (t2 - 1.0f) * len1;
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t3);`.
            SetSpline(splineParams, t2 * inv2);
            pathPointAhead.x = splineParams.Spline(seg->control[0].x, seg->control[1].x, seg->endNode->position.x, next->control[0].x);
            pathPointAhead.z = splineParams.Spline(seg->control[0].z, seg->control[1].z, seg->endNode->position.z, next->control[0].z);
        }
    } else {
        // Nearest to the last edge (second corner point to node b).
        splinePhase = 2;
        float inv2 = g_aiPathStep / len2;
        float inv3 = g_aiPathStep / len3;
        C += *POS;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // line (commit f1e7bcc): `C -= *(Vec3*)(&seg->control[1]);`.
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
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t2);`.
            SetSpline(splineParams, t2);
            pathPointAhead.x = splineParams.Spline(seg->control[0].x, seg->control[1].x, seg->endNode->position.x, next->control[0].x);
            pathPointAhead.z = splineParams.Spline(seg->control[0].z, seg->control[1].z, seg->endNode->position.z, next->control[0].z);
        } else {
            t2 = (t2 - 1.0f) * len2;
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t3);`.
            SetSpline(splineParams, t2 * inv3);
            pathPointAhead.x = splineParams.Spline(seg->control[1].x, seg->endNode->position.x, next->control[0].x, next->control[1].x);
            pathPointAhead.z = splineParams.Spline(seg->control[1].z, seg->endNode->position.z, next->control[0].z, next->control[1].z);
        }
    }

    // Direction from the target point to the look-ahead point, and the track width at the car.
    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unk54,
    // *(ScenePoint*)&unk14c - *(ScenePoint*)&unk140);`.
    SetV(pathDirection, pathPointAhead - pathPoint);
    // 2026-12-20 (iteration 283): w and unk20 stored from the one x87 value (`fst unk20; fstp w`, the original's two fst stores; the
    // separate `unk20 = w;` was an int copy through eax) and n declared before flat: n is the original's EH state 5 (its slot, esp+0x18,
    // is the one the edge offsets use), flat state 6. Previous lines (commit 6fad110): `float w = (DAT_004e1348 - segmentPos) *
    // seg->a->width + seg->b->width * segmentPos;`, `unk20 = w;`, `ScenePoint flat;`, `ScenePoint n;`.
    // 2026-12-23 (iteration 318): the width is read back from unk20 at every use (no local w): this gives the scale its own slot, as in the original. The
    // fakematch: the parentheses around the two products only add the one entry the scheduling window was short of. Previous lines: commit 66df2da8.
    trackHalfWidth = ((1.0f - segmentPos) * seg->startNode->halfWidth) + (seg->endNode->halfWidth * segmentPos);
    // 2026-12-21 (iteration 284): spelled Vec3 (ScenePoint is its typedef). Previous line (commit f1e7bcc): `ScenePoint n;` / `ScenePoint
    // flat;`.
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
    // 2026-12-20 (iteration 283): the whole-vector subtract (flat.y is 0, so y - 0 folds; exact for every y). The original stores x,
    // keeps y + unk140.y on the x87 stack for the length and reloads x, as this gives; the two component lines kept x on the stack.
    // Previous lines (commit 6fad110), here and at d2: `n.x -= flat.x;`, `n.z -= flat.z;`.
    n -= flat;
    float d1 = n.LengthXZYGrouped();
    leftEdgeDist = d1;
    n.x = pathDirection.z;
    n.y = 0;
    n.z = -pathDirection.x;
    n *= 1.0f / n.Length();
    n *= trackHalfWidth;
    n += pathPoint;
    // 2026-12-20 (iteration 283): as at d1 (previous lines `n.x -= flat.x;`, `n.z -= flat.z;`: commit 6fad110).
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
    float result = -(n.y * forward.y + n.z * forward.z + n.x * forward.x);
    racingLineOffset = pathOffset;
    racingLinePoint.x = n.x * racingLineOffset + pathPoint.x;
    racingLinePoint.z = n.z * racingLineOffset + pathPoint.z;

    // (tag removed 2026-12-24, iteration 344: the original's unwind states and slot show one object for both values) 2026-12-23 (iteration 318): n again for the offset from the car to the target point. The original keeps it in n's own slot (EH state 5, esp+0x18;
    // a separate object would need a ninth state), as UpdatePredictedTarget does with its n. Previous lines: commit 66df2da8.
    n = racingLinePoint - *POS;
    n.y = 0;
    // 2026-12-20 (iteration 283): Q is a copy of unk3c (the original's int copy from the &unk3c register), and its length below is
    // Q.Length(): VC6 re-associates Vec3::Length to (y*y + z*z) + x*x here and holds y, z on the x87 stack (`fld z; fld y; fld st(0)
    // ...; fstp st(2)`), the original's tree and code (the same idiom as FUN_0049d060's exact vel.Length()). Previous line (commit
    // 6fad110): `Vec3 Q(unk3c.x, unk3c.y, unk3c.z);`.
    // 2026-12-21 (iteration 284): unk3c is a Vec3. Previous line (commit f1e7bcc): `Vec3 Q = *(Vec3*)&unk3c;`.
    Vec3 Q = racingLinePoint;
    
    // 2026-12-21 (iteration 284): unk3c is a Vec3. Previous line (commit f1e7bcc): `if (lp != DAT_004e134c && ((Vec3*)&unk3c)->Length() !=
    // DAT_004e134c) {`.
    if (n.Length() != 0.0f && racingLinePoint.Length() != 0.0f) {
        n *= 1.0f / n.Length();
        // original recomputes |Q| here as (y*y + z*z) + x*x
        // 2026-12-20 (iteration 283): Q.Length() (see Q above). Previous lines (commit 6fad110): `float qs = Q.y * Q.y + Q.z * Q.z;`,
        // `qs = qs + Q.x * Q.x;`, `float iq = DAT_004e1348 / (float)sqrt(qs);`.
        // 2026-12-23 (iteration 318): the scale in the spelling of the exact Car::PhysicsStep 0x45bc20 and UpdatePredictedTarget (iq held for x).
        float iq;
        Q[0] *= (iq = 1.0f / Q.Length());
        Q[1] *= iq;
        Q[2] *= iq;
        unk30 = -(Q.y * n.y + Q.z * n.z + Q.x * n.x);
    } else {
        unk30 = 0;
    }

    if (startOffset == -1000.0f) {
        // 2026-12-20 (iteration 283): diff initialised from the operator (the result is built in diff itself, as in the original: its
        // `mov [diff.y],0` after the call is kept; through SubV the copy and the y store were dropped: -11 bytes). The (const PV&)
        // spelling is FUN_0049d060's (0x49d060, exact) `PV diff = (const PV&)(...) - (const PV&)(...)`. Previous lines (commit
        // 6fad110): `PV diff;`, `SubV(&unk3c, POS, &diff);`.
        // 2026-12-21 (iteration 284): diff is a Vec3 built by the operator from the Vec3 members (identical bytes and EH data: the
        // result is built in diff itself as before). Previous line (commit f1e7bcc): `PV diff = (const PV&)unk3c - (const PV&)*POS;`.
        Vec3 diff = racingLinePoint - *POS;
        diff.y = 0;
        // 2026-12-23 (iteration 318): unk88 stored in both arms: three paths then end in `return result`, which gives result the reference count its slot needs.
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

// Cubic basis powers (t, t^2, t^3) of the path spline; Eval is 0x4a7f30 (thiscall, ret 0x10) and returns the
// spline value for four control values.
// 2026-12-18 (iteration 271): PathSpline was a view of the Vec3Slot unk134 (Eval = Vec3Slot::Spline 0x4a7f30); UpdateLookAheadTarget
// uses the real class, so the view is retired. Old lines:
#if 0
struct PathSpline {
    float t, t2, t3;
    float Eval(float a, float b, float c, float d);
};
#endif
// 2026-12-24 (iteration 343): DriverVelocity is retired (nothing uses it; it was a partial copy of Vec3). Previous lines: commit 8124cf5a.


// 2026-12-15 (iteration 218): CarBodyV (position at 0x14) and CarBodyVelocity (velocity at 0x1cc) were views of the CarBody (SceneNode::position, CarBody::vel).
// The AI code works in Vec3, the original's one vector class that this decomp also spells ScenePoint (same operators 0x419f00 / 0x414330 / 0x40b0c0, same
// layout): AsVec3 is the single place that names the two as one. Old text:
#if 0
// The same body seen with its velocity as a Vec3.
struct CarBodyVelocity {
    BYTE unk0[0x1cc];
    Vec3 velocity;                     // 0x1cc
};

#endif
// 2026-12-15 (iteration 224): ScenePoint is a typedef of Vec3, so AsVec3 is an identity and is gone (its users name the members directly):
#if 0
static inline Vec3& AsVec3(ScenePoint& p) { return p; }
#endif

// FUNCTION: RALLYTROPHY 0x49d060
// 2026-12-24 (iteration 341): AiSegment::curve is a float. Previous lines: commit a8c87605.
// Keep an `int idx` local for the segment index and `double dz` for z*z (keeps z on the FPU stack). Chooses the
// throttle and brake from the distance to the target on the path, the skill and tuning values and the speed.
// History: analysis/history/ai_driver.md
void AIDriver::UpdatePedals()
{
    AiPath* path = player->GetAiPath();
    int idx = SegmentIndex(player);
    AiSegment* seg = path->At(idx);
    Car* car = player->car;
    Vec3 vel;
    CarBody* b = car->body;
    vel.x = b->vel.x;
    vel.y = b->vel.y;
    vel.z = b->vel.z;
    vel.y = 0;
    // the difference goes through the POD twin of Vec3 (it carries no EH state)
    // 2026-12-21 (iteration 284): diff is a Vec3 (exact, EH data identical: ehcheck; the result is built in diff itself, so the PV
    // twin was not needed here). Previous line (commit f1e7bcc): `PV diff = (const PV&)(car->body->position + unkd4) - (const
    // PV&)(car->body->position + vel);`.
    Vec3 diff = (car->body->position + toPathPoint) - (car->body->position + vel);
    double dz = diff.z;
    diff.y = 0;
    float sq = dz * dz;
    predictedOvershoot = (float)sqrt(sq + diff.x * diff.x) - predictedHalfWidth + skill[0];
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
    // 2026-12-18 (iteration 271): unk17c is the typed lookAheadSegment (previous line `AiSegment* last = (AiSegment*)unk17c;`: commit da8e196).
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
    Car* car = player->car;
    car->steerAnalog = value;
    car->analog = 1;
}

// FUNCTION: RALLYTROPHY 0x49d4b0
void AIDriver::SetCarPedals()
{
    Car* car = player->car;
    if (throttle > 1.0f) {
        throttle = 1.0f;
    }
    float t = throttle;
    car->throttle = t;
    if (brake > 1.0f) {
        brake = 1.0f;
    }
    car->SetBrake(brake);
}

// FUNCTION: RALLYTROPHY 0x49d510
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
// Finds the path segment closest to the car; stores its index in Player::unk1a7c; `full`: all, else next 5+prev.
// Every path funnels into one trailing `unk1a7c = bestIndex`; VC6 clones that store per exit as the original.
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
// Exact 2026-12-08: dir/nearest are ScenePoint (the original calls ScenePoint::operator-, whose copy-assign and
// by-member returns make VC6 read the last z straight from the result); Length() is the Vec3 one.
// The casts bridge two vector types this decomp keeps apart (ScenePoint has the original's out-of-line operator-
// 0x414330, Vec3 the inline Length() whose sqrt is recomputed per use); the original probably had one class. Not steering.
// Distance from `point` to the segment's three-part polyline: startNode -> control[0] -> control[1] -> endNode.
// History: analysis/history/ai_driver.md
float AIDriver::DistanceToSegment(Vec3* point, AiSegment* seg)
{
    // 2026-12-21 (iteration 284): spelled Vec3 (ScenePoint is its typedef). Previous line (commit f1e7bcc): `ScenePoint dir;` / `ScenePoint
    // nearest;`.
    Vec3 dir;
    Vec3 nearest;
    // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
    // lines (commit f1e7bcc): `dir = *(ScenePoint*)&seg->control[0] - *(ScenePoint*)seg->a;`, `FUN_004b3dd0(point, (Vec3*)seg->a, &dir,
    // &nearest);`, `dir = *(ScenePoint*)point - nearest;`, `dir = *(ScenePoint*)&seg->control[1] - *(ScenePoint*)&seg->control[0];`,
    // `FUN_004b3dd0(point, (Vec3*)&seg->control[0], (Vec3*)&dir, (Vec3*)&nearest);`, `dir = *(ScenePoint*)point - nearest;`, `dir =
    // *(ScenePoint*)seg->b - *(ScenePoint*)&seg->control[1];`, `FUN_004b3dd0(point, (Vec3*)&seg->control[1], (Vec3*)&dir,
    // (Vec3*)&nearest);`, `dir = *(ScenePoint*)point - nearest;`.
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
float AIDriver::ProportionalSteer(float unused)
{
    return (skill[2] + tuning[3]) * (avoidSteer - steerOffset) * steerWander;
}

__forceinline static void CopyXZ(Vec3& d, const Vec3& s) { d.x = s.x; d.z = s.z; }
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3, so the ScenePoint overload below is the Vec3 one above.
#if 0
__forceinline static void CopyXZ(ScenePoint& d, const ScenePoint& s) { d.x = s.x; d.z = s.z; }
#endif

// 2026-12-20 (iteration 281): UpdateLookAheadTarget's vector helpers. LenZXY is the length in this code's term order ((z*z + x*x) +
// y*y, the original's loads and association at all four of its sites: dir, dir2, lateral, sideways; a zero y is folded at the last
// two). Called again at every use of a piece's length (t, f1, u2), VC6 forms ONE sqrt (a CSE), stores it once (the original's
// `fst [esp+0x78]`, which was our segLen local) and makes the original's x87 copies of it (`fld st(0); fld st(1)` before t, the
// reload + fxch / fstp st(0) in the u2 arm); a named local (double sl / float segLen, as before) gives neither. CopyXZ / SubXZ
// (Vec3Slot forms of the loop's CopyXZ) copy and subtract through references: the original int-copies unk48.z, reads unk48.x
// from the member and holds &car->body->position (`add eax,0x14`), as these do.
// 2026-12-21 (iteration 284): spelled Vec3 (ScenePoint is its typedef). Previous line (commit f1e7bcc): `static inline float LenZXY(const
// ScenePoint& v) { return (float)sqrt((v.z * v.z + v.x * v.x) + v.y * v.y); }`.
// 2026-12-22 (iteration 304): the horizontal length, for the two vectors whose y is 0 (lateral, sideways). Previous lines: commit f290d75b
static inline float LenXZ(const Vec3& v) { return (float)sqrt(v.z * v.z + v.x * v.x); }
static inline float LenZXY(const Vec3& v) { return (float)sqrt((v.z * v.z + v.x * v.x) + v.y * v.y); }
// 2026-12-21 (iteration 284): lateral / sideways and unk48 are Vec3, so the Vec3Slot overloads of LenZXY / CopyXZ are the Vec3 ones above.
// Previous line (commit f1e7bcc): `static inline float LenZXY(const Vec3Slot& v) { return (float)sqrt((v.z * v.z + v.x * v.x) + v.y * v.y);
// }` / `__forceinline static void CopyXZ(Vec3Slot& d, const Vec3Slot& s) { d.x = s.x; d.z = s.z; }` / `__forceinline static void
// SubXZ(Vec3Slot& d, const Vec3& s) { d.x -= s.x; d.z -= s.z; }`.
__forceinline static void SubXZ(Vec3& d, const Vec3& s) { d.x -= s.x; d.z -= s.z; }
// 2026-12-22 (iteration 303): the racer's car through an accessor (as PlayerCar in unk_403c90.cpp), at the two tail reads of
// UpdateLookAheadTarget: 84 -> 27 differing bytes (the unkc8 / unkd4 register chain now equals the original; the direct
// `player->car->body` gives a rotated eax / ecx / edx chain). Previous lines: commit 416f2662.
static inline Car* PlayerCar(const Player* p) { return p->car; }
// 2026-12-22 (iteration 305): the interpolated path width through an accessor, at the two reads of UpdateLookAheadTarget's else arm (tag there).
// 2026-12-25 (iteration 350): pathWidth is the sideways offset of the racing line, not a width.
static inline float TargetLineOffset(const AIDriver* d) { return d->targetLineOffset; }

// FUNCTION: RALLYTROPHY 0x49d970
// 2026-12-22 (iteration 305): 18 -> 0, exact: a double length in the u2 arm and an accessor in the else arm (notes at the lines).
// ehcheck, open: the state 2 funclet destroys the never referenced `unused` at ebp-0x80, ours at ebp-0x68 (empty destructor, no effect).
// 2026-12-23 (iteration 328): closed. An unused local's slot follows from the names and sizes of the named locals (tools/localslots.py): sideways -> toTarget,
// unused -> side give ebp-0x80. The names fit the original's slot; other names do too. Names only, previous lines: commit b38ab51c.
// Previous lines: commit 43e1adac.
// History: analysis/history/ai_driver.md
float AIDriver::UpdateLookAheadTarget()
{
    // 2026-12-21 (iteration 284): the three locals are Vec3 (empty ctor / dtor: the same EH states). Previous line (commit f1e7bcc):
    // `Vec3Slot sideways;` / `Vec3Slot lateral;` / `Vec3Slot unused;`.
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
// 2026-12-18 (iteration 271): the length written out (the original's z, y, x load order; the inline Vec3::Length gives x, z, y): 1318 -> 1312.
// Previous condition `vel2.Length() > DAT_004e134c` (commit da8e196).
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
    // 2026-12-21 (iteration 284): spelled Vec3 (ScenePoint is its typedef). Previous line (commit f1e7bcc): `ScenePoint dir;` / `ScenePoint
    // dir2;`.
    Vec3 dir;
    Vec3 dir2;
    switch (phase) {
    case 0:
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // lines (commit f1e7bcc): `dir = *(ScenePoint*)&seg->control[0] - *(ScenePoint*)seg->a;`, `dir2 = *(ScenePoint*)&seg->control[1] -
        // *(ScenePoint*)&seg->control[0];`, `dir = *(ScenePoint*)&seg->control[1] - *(ScenePoint*)&seg->control[0];`, `dir2 =
        // *(ScenePoint*)seg->b - *(ScenePoint*)&seg->control[1];`, `dir = *(ScenePoint*)seg->b - *(ScenePoint*)&seg->control[1];`, `dir2 =
        // *(ScenePoint*)&next->control[0] - *(ScenePoint*)seg->b;`.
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
    double ls0 = sqrt(dir.x * dir.x + dir.z * dir.z);
    float acc = (1.0f - (float)splineParam) * ls0;
    // 2026-12-20 (iteration 281): the loop as the original's control flow shows it: the header test is not copied to the bottom
    // (it is a bool-valued condition, which VC6 does not rotate; every plain `acc < look` header was rotated, 12+ spellings in the
    // attempt lines) and the bottom has its own test that jumps back to the header (`fst acc; fcomp look; jne header`). Previous
    // lines `while (acc < look) {` and, at the bottom, `acc += (float)sqrt(dir.x * dir.x + dir.z * dir.z);` alone: commit 6c4453f.
    // 2026-12-20 (iteration 281 merge): the `(bool)` is a stand-in -- the original's exact condition is unknown (a bool variable,
    // `!= 0`, `?:` or an inline bool helper give the same bytes); what the asm fixes is only that the header test is not rotated.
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
            // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h).
            // Previous lines (commit f1e7bcc): `dir = *(ScenePoint*)&seg->control[0] - *(ScenePoint*)seg->a;`, `CopyXZ(dir2,
            // *(ScenePoint*)&seg->control[1] - *(ScenePoint*)&seg->control[0]);`, `dir = *(ScenePoint*)&seg->control[1] -
            // *(ScenePoint*)&seg->control[0];`, `CopyXZ(dir2, *(ScenePoint*)seg->b - *(ScenePoint*)&seg->control[1]);`, `dir =
            // *(ScenePoint*)seg->b - *(ScenePoint*)&seg->control[1];`, `CopyXZ(dir2, *(ScenePoint*)&next->control[0] -
            // *(ScenePoint*)seg->b);`.
            dir = seg->control[0] - seg->startNode->position;
            CopyXZ(dir2, seg->control[1] - seg->control[0]);
            break;
        case 1:
            dir = seg->control[1] - seg->control[0];
            CopyXZ(dir2, seg->endNode->position - seg->control[1]);
            break;
        case 2:
            dir = seg->endNode->position - seg->control[1];
            CopyXZ(dir2, next->control[0] - seg->endNode->position);
            break;
        }
        dir.y = 0;
        dir2.y = 0;
        acc += (float)sqrt(dir.x * dir.x + dir.z * dir.z);
        if (acc >= look) break;
    }
    // 2026-12-18 (iteration 271): unk17c is the typed lookAheadSegment (previous line `unk17c = (int)seg;`: commit da8e196).
    lookAheadSegment = seg;
    AiSegment* seg2 = path->At(index + 2);
    // 2026-12-20 (iteration 281): the piece's length as LenZXY(dir) at each use (one CSE, see the helper). Previous lines (commit 6c4453f):
    // `float slq = dir.z * dir.z; slq = dir.x * dir.x + slq; slq = dir.y * dir.y + slq;`, `double sl = sqrt(slq);`,
    // `float segLen = (float)sl;`, `float t = (float)((sl - (acc - look)) / sl);`.
    float t = (LenZXY(dir) - (acc - look)) / LenZXY(dir);
    if (t == 0.0f) {
        t = 0.0f;
    }
    switch (phase) {
    case 0:
        // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit
        // f1e7bcc): `pts[0].x = seg->a->x; pts[0].y = seg->a->z;`, `pts[3].x = seg->b->x; pts[3].y = seg->b->z;`, `pts[2].x = seg->b->x;
        // pts[2].y = seg->b->z;`, `pts[1].x = seg->b->x; pts[1].y = seg->b->z;`, `pts[4].x = next->b->x; pts[4].y = next->b->z;`, `pts[0].x
        // = seg->b->x; pts[0].y = seg->b->z;`, `pts[3].x = next->b->x; pts[3].y = next->b->z;`.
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
    case 3:
        pts[0].x = seg->endNode->position.x; pts[0].y = seg->endNode->position.z;
        pts[1].x = next->control[0].x; pts[1].y = next->control[0].z;
        pts[2].x = next->control[1].x; pts[2].y = next->control[1].z;
        pts[3].x = next->endNode->position.x; pts[3].y = next->endNode->position.z;
        pts[4].x = seg2->control[0].x; pts[4].y = seg2->control[0].z;
        w[0] = seg->endNode->offset; w[1] = next->offsetControl0;
        w[2] = next->offsetControl1; w[3] = next->endNode->offset;
        break;
    }
    // 2026-12-20 (iteration 281): LenZXY. Previous lines (commit 6c4453f): `float f1 = (float)(DAT_00500cfc / sl);`,
    // `float l2q = dir2.z * dir2.z; l2q = dir2.x * dir2.x + l2q; l2q = dir2.y * dir2.y + l2q;`, `float len2 = (float)sqrt(l2q);`.
    float f1 = g_aiPathStep / LenZXY(dir);
    float len2 = LenZXY(dir2);
    float f2 = g_aiPathStep / len2;
#if 0 // 2026-12-18 (iteration 271): the PathSpline view of unk134 is retired (unk134 is a Vec3Slot, whose Spline is 0x4a7f30: x, y, z = t, t^2, t^3). Old lines:
    unk134.x = t;
    PathSpline* spline = (PathSpline*)&unk134;
    spline->t2 = t * t;
    spline->t3 = t * t * t;
    pathWidth = spline->Eval(w[0], w[1], w[2], w[3]);
    unk140.x = spline->Eval(pts[0].x, pts[1].x, pts[2].x, pts[3].x);
    unk140.z = spline->Eval(pts[0].y, pts[1].y, pts[2].y, pts[3].y);
    float u = t + f1;
    if (u <= 1.0f) {
        spline->t = u;
        spline->t2 = u * u;
        spline->t3 = u * u * u;
        unk14c.x = spline->Eval(pts[0].x, pts[1].x, pts[2].x, pts[3].x);
        unk14c.z = spline->Eval(pts[0].y, pts[1].y, pts[2].y, pts[3].y);
    } else {
        float u2 = (u - 1.0f) * segLen * f2;
        spline->t = u2;
        spline->t2 = u2 * u2;
        spline->t3 = u2 * u2 * u2;
        unk14c.x = spline->Eval(pts[1].x, pts[2].x, pts[3].x, pts[4].x);
        unk14c.z = spline->Eval(pts[1].y, pts[2].y, pts[3].y, pts[4].y);
    }
#endif
    splineParams.x = t;
    Vec3Slot* spline = &splineParams;        // the original keeps &unk134 in a register for the stores and the Spline calls
    spline->y = t * t;
    spline->z = t * t * t;
    targetLineOffset = spline->Spline(w[0], w[1], w[2], w[3]);
    pathPoint.x = spline->Spline(pts[0].x, pts[1].x, pts[2].x, pts[3].x);
    pathPoint.z = spline->Spline(pts[0].y, pts[1].y, pts[2].y, pts[3].y);
    float u = t + f1;
    if (u <= 1.0f) {
        spline->x = u;
        spline->y = u * u;
        spline->z = u * u * u;
        pathPointAhead.x = spline->Spline(pts[0].x, pts[1].x, pts[2].x, pts[3].x);
        pathPointAhead.z = spline->Spline(pts[0].y, pts[1].y, pts[2].y, pts[3].y);
    } else {
        // 2026-12-20 (iteration 281): behaviour fix: VC6 re-associated the unparenthesised product to ((u - 1) * f2) * segLen (hidden
        // by the masked tools: the slots of segLen / f2 swap with it); the original multiplies ((u - 1) * length) * f2 (x87check
        // --sym --resolve --locals: 0 differing events); the length is LenZXY(dir) (the helper's note). Previous line
        // `float u2 = (u - 1.0f) * segLen * f2;`: commit 6c4453f.
        // 2026-12-22 (iteration 305): the length as a double, the scale by f2 in its own statement. VC6 pops a dead x87 variable at the first
        // instruction that leaves no expression value on the stack: the product then ends in a variable, so the length is popped before
        // the f2 multiply (the original's). A float len is copied into the expression and popped after it.
        // Previous lines: commit 43e1adac.
        double len = LenZXY(dir);
        float u2 = (u - 1.0f) * len;
        u2 *= f2;
        spline->x = u2;
        spline->y = u2 * u2;
        spline->z = u2 * u2 * u2;
        pathPointAhead.x = spline->Spline(pts[1].x, pts[2].x, pts[3].x, pts[4].x);
        pathPointAhead.z = spline->Spline(pts[1].y, pts[2].y, pts[3].y, pts[4].y);
    }
    predictedHalfWidth = seg->startNode->halfWidth;
    curve = seg->curve;
    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unk60,
    // *(ScenePoint*)&unk14c - *(ScenePoint*)&unk140);`.
    SetV(targetDirection, pathPointAhead - pathPoint);
    // perpendicular of the path direction, normalised in the plane
    // 2026-12-20 (iteration 283): the two y zeros written before lateral.x / z, so the lateral.z store is followed directly by its read
    // in the length: VC6 then keeps the value (`fst lateral.z; fmul lateral.z`, the original's) where it stored and reloaded it (fstp +
    // fld, the +7 bytes). Previous order (commit 6fad110): `lateral.x = unk60.z;`, `lateral.z = -unk60.x;`, `lateral.y = 0;`, `unk48.y = 0;`.
    lateral.y = 0;
    steerTarget.y = 0;
    lateral.x = targetDirection.z;
    lateral.z = -targetDirection.x;
#if 0 // 2026-12-17 (iteration 256, math-level sweep): sqrtf at the two lateral/sideways lengths 1319 -> 1318 differing. Old line:
    float len1 = (float)sqrt(lateral.z * lateral.z + lateral.x * lateral.x);
#endif
    // 2026-12-20 (iteration 281): LenZXY (lateral.y is 0: the y term folds; the z, x order is the original's). Previous line
    // `float len1 = sqrtf(lateral.z * lateral.z + lateral.x * lateral.x);` (commit 6c4453f).
    float len1 = LenXZ(lateral);
    float inv = 1.0f / len1;
    lateral.x = inv * lateral.x;
    lateral.z = inv * lateral.z;
    float m;
    if (inStartPhase != 0) {
        m = (1.0f - startBlend) * startOffset + targetLineOffset * startBlend;
        steerTarget.x = m * lateral.x + pathPoint.x;
    } else {
        // fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): the member itself, in parentheses (redundant parentheses keep the value's own x87 copy, as the inline result did). Previous lines: commit 4b5812f9.
        // Was: 2026-12-22 (iteration 305): PathWidth() here, while the blend above reads the member (through the accessor it differs by 9 lines).
        // VC6 puts a named local before a memory operand whatever the sort key says and would load lateral.x first; an inline function's result is
        // a value, so pathWidth stays first, as in the original. Previous lines: commit 43e1adac.
        steerTarget.x = (targetLineOffset) * lateral.x + pathPoint.x;
        m = targetLineOffset;
    }
    steerTarget.z = m * lateral.z + pathPoint.z;
    // 2026-12-20 (iteration 281): through CopyXZ / SubXZ (the helpers' note). Previous lines (commit 6c4453f): `sideways.x = unk48.x;`,
    // `sideways.z = unk48.z;`, `sideways.x -= car->body->position.x;`, `sideways.z -= car->body->position.z;`.
    CopyXZ(toTarget, steerTarget);
    SubXZ(toTarget, car->body->position);
    float sx = toTarget.x; toTarget.x = toTarget.z; toTarget.z = -sx;
    toTarget.y = 0; // 2026-12-22 (iteration 304): after the rotation (it was before the copy: commit f290d75b)
#if 0 // 2026-12-17 (iteration 256, math-level sweep): sqrtf at the two lateral/sideways lengths 1319 -> 1318 differing. Old line:
    float inv2 = 1.0f / (float)sqrt(sideways.z * sideways.z + sideways.x * sideways.x);
#endif
    // 2026-12-20 (iteration 281): LenZXY. Previous line `float inv2 = 1.0f / sqrtf(sideways.z * sideways.z + sideways.x * sideways.x);`
    // (commit 6c4453f).
    float inv2 = 1.0f / LenXZ(toTarget);
    toTarget.x = inv2 * toTarget.x;
    toTarget.y = inv2 * toTarget.y;
    toTarget.z = inv2 * toTarget.z;
    // 2026-12-22 (iteration 304): one expression. Previous lines: commit f290d75b
    steerOffset = toTarget.y * forward.y + toTarget.z * forward.z + toTarget.x * forward.x;
    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unkc8,
    // *(ScenePoint*)&unk3c - player->car->body->position);` / `unkc8.y = 0;` / `SetV(unkd4, *(ScenePoint*)&unk140 -
    // player->car->body->position);`.
    SetV(toRacingLine, racingLinePoint - PlayerCar(player)->body->position);
    toRacingLine.y = 0;
    SetV(toPathPoint, pathPoint - PlayerCar(player)->body->position);
    toPathPoint.y = 0;
    return 0.0f;
}



__forceinline static void Copy(Vec3& d, const Vec3& s) { d.x = s.x; d.y = s.y; d.z = s.z; }


// 2026-12-22 (iteration 294): the horizontal length as statements, x * x first (the spelling of the exact sibling 0x4a0420's
// `float sq = dir.x * dir.x; sq += dir.z * dir.z;`, src/unk_49fee0.cpp); AiVec3::LengthXZ loads z * z first here, and a direct
// `sqrt(p.x * p.x + p.z * p.z)` names p.x / p.z before the cap (NOTES "Iteration 293 (VC6 x87 operand order)").
inline float HorizontalLength(const Vec3& v)
{
    float sq = v.x * v.x;
    sq += v.z * v.z;
    return (float)sqrt(sq);
}

// Finds the point the driver aims at a little ahead on the AI path: nearest spline piece, position and width on it, then the steering line and its offset.
// FUNCTION: RALLYTROPHY 0x49e3d0
// 2026-12-23 (iteration 317): exact (3590 -> 3592 bytes, 1476 -> 0 differing). What was left was one tie: which square of a length VC6 loads first
// follows from the number of its shared-expression temp (key 192 * number mod 65536; NOTES). Vector operators, Vec3::Length(), literals
// 0.0f / 1.0f and PathWidth(this) as in the exact siblings did most of it; the lines tagged fakematch settle the numbers.
// Previous lines: commit ee7ce195.
// History: analysis/history/ai_driver.md
float AIDriver::UpdatePredictedTarget()
{
    Vec3 n;
    Vec3 side;
    // 2026-12-21 (iteration 284): spelled Vec3 (ScenePoint is its typedef). Previous line (commit f1e7bcc): `ScenePoint p;`.
    // 2026-12-22 (iteration 291): an AiVec3 like n / v0 (its operator*= scales the speed cap). Previous line (commit b6b52a8): `Vec3 p;`.
    Vec3 p;
// 2026-12-21 (iteration 284): the `sp` view macro is retired (previous line, commit f1e7bcc: `#define sp (*(AiSpline*)&unk134)`):
// the arms below read unk134 itself; their previous lines were the same with `sp.Spline(` for `unk134.Spline(` and `sp.Set(x);` for
// `SetSpline(unk134, x);`, and `cur->a->x` / `cur->b->z` for `cur->a->position.x` / `cur->b->position.z` (AiNode's position member).
    segmentPos = 0;
    Car* car = player->car;
    AiPath* path = player->GetAiPath();
    AiSegment* cur = path->At(SegmentIndex(player));
    AiSegment* next = path->At(SegmentIndex(player) + 1);
    AiSegment* prev = path->At(SegmentIndex(player) - 1);

    // Where the car will be in 1.43 seconds (horizontal speed capped at 15).
    CarBody* body = car->body;
#if 0 // 2026-12-22 (iteration 294): the velocity copied whole (Vec3::operator=, the original's int copies) from the named body, as the
      // exact sibling AIDriver 0x49fee0 does (src/unk_49fee0.cpp: `CarBody* body = car->body; .. Vec3 v(body->vel); v.y = 0;`; without
      // the local the copy goes through a base pointer, 3591 / 2965), its horizontal length through HorizontalLength (x * x first as in
      // the original, without the one-use xx). Old lines (commit c36370d):
    p.x = body->vel.x;
    float xx = p.x * p.x;
    p.y = body->vel.y;
    p.z = body->vel.z;
    p.y = 0;
    float speed = (float)sqrt(xx + p.z * p.z);
#endif
    p = body->vel;
    p.y = 0;
    float speed = HorizontalLength(p);
    if (speed > g_aiMaxPredictionSpeed) {
#if 0 // 2026-12-22 (iteration 291): the cap as one vector scale (`p *= cap / speed`, no named k): 3590 / 1519 -> 3592 / 1339 (size
      // exact); the arm itself is unchanged, the n normalise squares and the SetSpline t * t loads now come out as the original's.
      // The scaled p.y (0) is still stored as in the original. Old lines (commit b6b52a8):
        float k = DAT_00500d08 / speed;
        p.x = p.x * k;
        p.y = p.y * k; // p.y is 0: VC6 folds the product after propagation, so it stores 0 but no longer knows p.y
        p.z = p.z * k;
#endif
#if 0 // 2026-12-22 (iteration 294): the cap in the spelling of the exact sibling Car::PhysicsStep 0x45bc20 (src/unk_45ad10.cpp, `vel.x *=
      // (inv = ..); vel.y = vel.y * inv; vel.z = vel.z * inv;`): k held for x (`fld st(0); fmul p.x`), p.z loaded first, k popped
      // at the merge, as in the original. Old line (commit c36370d):
        p *= DAT_00500d08 / speed;
#endif
        float k;
        // 2026-12-23 (iteration 317): through Vec3::operator[] (x, y, z of p stay unnamed, so the arm adds below load p first). Previous lines: commit ee7ce195.
        p[0] *= (k = g_aiMaxPredictionSpeed / speed);
        p[1] = p[1] * k;
        p[2] = p[2] * k;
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

// 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous lines
// (commit f1e7bcc): `#define u0 ((Vec3*)&cur->control[0])`, `#define u1 ((Vec3*)&cur->control[1])`, `FUN_004b3dd0(&p, (Vec3*)cur->a, &v0,
// &n);`, `FUN_004b3dd0((Vec3*)&p, u0, (Vec3*)&v1, (Vec3*)&n);`, `FUN_004b3dd0((Vec3*)&p, u1, (Vec3*)&v2, (Vec3*)&n);`.
#define u0 (&cur->control[0])
#define u1 (&cur->control[1])

    // The segment is three pieces: a -> u0, u0 -> u1, u1 -> b; find the n p on each.
    Vec3 v0;
    // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit f1e7bcc):
    // `v0.x = u0->x - cur->a->x;`, `v0.z = u0->z - cur->a->z;`.
    v0.x = u0->x - cur->startNode->position.x;
    v0.z = u0->z - cur->startNode->position.z;
    v0.y = 0.0f;
    float len0 = v0.Length();
    ClosestPointOnSegment(&p, &cur->startNode->position, &v0, &n);
    // 2026-12-23 (iteration 317): Vec3::operator- and Vec3::Length() for v0, v1, v2 and the gap (y is 0). Previous lines: commit ee7ce195.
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
    // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit f1e7bcc):
    // `v2.x = cur->b->x - u1->x;`, `v2.z = cur->b->z - u1->z;`, `gap.x = next->control[0].x - cur->b->x;`, `gap.z = next->control[0].z -
    // cur->b->z;`.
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
    // squares below decide which operand loads first, and they need these counts (NOTES). Previous lines: commit ee7ce195.
    // 2026-12-24 (iteration 338): the sum is one statement again; the scopes of spline and t2 stay. Previous lines: commit 4b5812f9.
    float total = len0 + (len2 + len1);
    Vec3Slot* spline;
    float t2;

    if (v0.Length() < v1.Length() && v0.Length() < v2.Length()) {
        // Nearest to the first piece.
        float step0 = g_aiPathStep / len0;
        float step1 = g_aiPathStep / len1;
        v0 += p;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // lines (commit f1e7bcc): `v0 -= *(ScenePoint*)cur->a;`, `n = *(ScenePoint*)u0 - *(ScenePoint*)cur->a;`.
        v0 -= cur->startNode->position;
        v0.y = 0.0f;
        n = *u0 - cur->startNode->position;
        spline = &splineParams;
        float t = v0.Length();
        t /= sqrtf(n.SquaredLength());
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
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // lines (commit f1e7bcc): `v1 -= *(ScenePoint*)u0;`, `n = *(ScenePoint*)u1 - *(ScenePoint*)u0;`.
        v1 -= *u0;
        v1.y = 0.0f;
        n = *u1 - *u0;
        spline = &splineParams;
        float t = v1.Length();
        t /= sqrtf(n.SquaredLength());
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
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // lines (commit f1e7bcc): `v2 -= *(ScenePoint*)u1;`, `n = *(ScenePoint*)cur->b - *(ScenePoint*)u1;`.
        v2 -= *u1;
        v2.y = 0.0f;
        n = cur->endNode->position - *u1;
        spline = &splineParams;
        float t = v2.Length();
        t /= sqrtf(n.SquaredLength());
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
    // 2026-12-23 (iteration 317): fakematch: the blend in statements through a local (operand order). Previous line: commit ee7ce195.
    float w = 1.0f - predictedSegmentPos;
    w *= cur->startNode->halfWidth;
    w += cur->endNode->halfWidth * predictedSegmentPos;
    predictedHalfWidth = w;
    curve = cur->curve;
    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unk60,
    // *(Vec3*)&unk14c - *(Vec3*)&unk140);`.
    SetV(targetDirection, pathPointAhead - pathPoint);
    side.x = targetDirection.z;
    side.z = -targetDirection.x;
    side.y = 0;
    steerTarget.y = 0;
    float inv = 1.0f / side.Length();
    side.x = side.x * inv;
    side.z = side.z * inv;
    if (inStartPhase) {
        double lineOffset = (1.0f - startBlend) * startOffset + targetLineOffset * startBlend;
        steerTarget.x = side.x * lineOffset + pathPoint.x;
        steerTarget.z = side.z * lineOffset + pathPoint.z;
    } else {
        // 2026-12-23 (iteration 317): PathWidth(this) as in the exact UpdateLookAheadTarget. Previous lines: commit ee7ce195.
        steerTarget.x = TargetLineOffset(this) * side.x + pathPoint.x;
        steerTarget.z = TargetLineOffset(this) * side.z + pathPoint.z;
    }

    // Steering offset: the target's side of the car's heading.
    // 2026-12-21 (iteration 284): unk48 is a Vec3. Previous line (commit f1e7bcc): `n = *(ScenePoint*)&unk48;`.
    n = steerTarget;
    n -= car->body->position;
    // 2026-12-20 (iteration 283): n.y = 0 after the swap (the original's store sits between the z subtract and the px store either
    // way); written before it, VC6 kept the scaled n.z on the x87 stack for the steerOffset dot, the original stores and reloads it.
    // Previous order (commit 6fad110): `n.y = 0;` right after `n -= car->body->position;`.
    float px = n.x;
    n.x = n.z;
    n.z = -px;
    n.y = 0;
    // 2026-12-24 (iteration 337): the plain normalise (n.y is 0; scaling it keeps the original's n.y * forward.y term below). Previous lines: commit f36ec135.
    n *= 1.0f / n.Length();
    // 2026-12-20 (iteration 283): parenthesised: VC6 had re-associated the sum to (z + x) + y; the original adds (y + z) + x (x87check
    // --sym --resolve --locals: 1 regrouped -> 0 differing events; the y term is 0 * forward.y, so only signed zeros could differ).
    // Previous line (commit 6fad110): `steerOffset = n.y * forward.y + n.z * forward.z + n.x * forward.x;`.
    // 2026-12-23 (iteration 317): unparenthesised again, as in the exact UpdateLookAheadTarget: with n.Length() above VC6 keeps the original's
    // (y + z) + x. Previous line: commit ee7ce195.
    steerOffset = n.y * forward.y + n.z * forward.z + n.x * forward.x;

    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unkc8,
    // *(Vec3*)&unk3c - player->car->body->position);` / `((Vec3*)&unkc8)->y = 0;` / `SetV(unkd4, *(Vec3*)&unk140 -
    // player->car->body->position);`.
    SetV(toRacingLine, racingLinePoint - player->car->body->position);
    toRacingLine.y = 0;
    SetV(toPathPoint, pathPoint - player->car->body->position);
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

// 2026-12-22 (iteration 295): constructors added for CanOvertake's speed1 operand (an empty default one keeps a / b uninitialised as before).
// 2026-12-23 (iteration 316): the constructors are gone again; Length reads the fields through the accessors, as Vec3 has them (NOTES). Previous
// lines: commit 75ebb745.
// 2026-12-23 (iteration 333): a and b are both copied by the constructor from a Vec3, and Length reads the fields directly. The accessors X / Y / Z
// and `return (float)sqrt(X() * X() + Y() * Y() + Z() * Z());` are gone. Previous lines: commit 4063a3db.
// 2026-12-25 (iteration 350): AiVelocity is retired: a and b are Vec3 and the speeds sqrtf(SquaredLength()): sqrtf's own float parameter is the local of cause (1)
// below, which Vec3::Length() does not have (499 bytes instead of 522). Previous lines: commit 136fa465.

// by-value Length: with ax/ay as float locals, a.x stays on the FPU like the original
// 2026-12-20 (iteration 279): parentheses in Len and q1 keep the original's (z + y) + x / (y + z) + x (d8a61fb had none; VC6 re-associated both)
// 2026-12-23 (iteration 316): Len is retired, both speeds are AiVelocity::Length. Previous line: commit 75ebb745.

// FUNCTION: RALLYTROPHY 0x49f1f0
// Decides whether the driver can pass another car: compares both speeds and directions and the room beside it.
// 2026-12-23 (iteration 333): EXACT (520 / 338 before). Four causes: (1) traced, (2) the rule read in c2 and the condition computed from it, (3) inferred
// from the numbering rules and confirmed by the result, (4) read from the last difference:
// (1) y / z of speed1 as plain float copies (op 15b): in speed2 they come from pass 0x10711afa. speed2 is used once, so its statement is forwarded into
//     the division and simplified again; the reads through `this` become loads of the fields (op 15d), and the shared-expression pass gives each load
//     a temporary that it does not merge with the field reads of q2. speed1 is used three times and is not forwarded, so its squares were merged with
//     q1's. Any local inside Length() that is forwarded (the sum here) makes the same simplification happen for speed1.
// (2) y through the FPU, z through an integer register: the x87 allocator (0x1076590f) keeps only webs that nest. With z loaded first and y stored first
//     both nest; the original's z does not, so the fields are copied in the order x, y, z.
// (3) The temporaries are taken in the order of the field numbers, so a.z has to be numbered before a.y: the copy is in an inlined function
//     (its fields are numbered after those the body names) and q1 names a.z first, as q2 does.
// (4) b's x is read at [eax + 0x1cc] before the address is formed: b is copied by the same constructor, not as a block.
// History: analysis/history/ai_driver.md
int AIDriver::CanOvertake(Player* other)
{
    int result = 0;
    Player* me = player;
    Car* theirs = other->car;
    Car* mine = me->car;
    Vec3 offset = theirs->body->position - mine->body->position;
    offset.y = 0;
    double dz2 = (double)offset.z * offset.z;
    float distance = (float)sqrt(dz2 + offset.x * offset.x);
    float closeness = 15.0f - distance;
    if (closeness < 1.0f) {
        closeness = 1.0f;
    }
#if 0 // 2026-12-22 (iteration 295): a.z named before a.y (operand-order rule: q1's a.y * a.y, now the newer leaf, is loaded first as in
      // the original; also the original's load order x, z, y). Old line (commit e19f143):
    float ax = va.x; AiVelocity a; a.y = va.y; a.z = va.z;
#endif
    // 2026-12-23 (iteration 316): a.x is a field like the others (the ax local before). Previous lines: commit 75ebb745.
    // 2026-12-23 (iteration 333): a and b by the constructor. Previous lines: commit 4063a3db.
    Vec3 a(me->car->body->vel);
    Vec3 b(theirs->body->vel);
#if 0 // 2026-12-22 (iteration 295): speed1 from a constructed AiVelocity (x = ax, y / z = a.y / a.z: the values of the old
      // copy-then-override t, which also copied the never-written a.x; the one-use t is gone). Old line (commit e19f143):
    AiVelocity t = a; t.x = ax; t.y = a.y; float speed1 = Len(t);
#endif
    float speed1 = sqrtf(a.SquaredLength());
    float speed2 = sqrtf(b.SquaredLength());
    float ratio = speed1 / speed2;
    // 2026-12-23 (iteration 333): q1 is spelled as q2. Previous line: commit 4063a3db.
    float q1 = a.z * a.z + a.y * a.y + a.x * a.x;
#if 0 // 2026-12-22 (iteration 295): b.z named before b.y (rule: b.y * b.y loaded first as in the original; same (y + z) + x sum,
      // the pair commuted). Old line (commit e19f143):
    float q2 = b.y * b.y + b.z * b.z + b.x * b.x;
#endif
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
                int grip = car->stageRef.stage->reset[surface];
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
            float* v = &car->body->vel.x;
            if (v[0] * v[0] + v[1] * v[1] + v[2] * v[2] < 1.0f) {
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
void AIDriver::UpdateWander()
{
    int difficulty = g_options.difficulty;
    if (steerWander == steerWanderTarget) {
        int n = g_aiWander[difficulty].steer;
        // 2026-12-24 (iteration 345): the original divides (the constant has its own place in .rdata, 0x4e15c8: VC6 names an unrounded reciprocal differently). Previous lines: commit e4b59d99.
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
