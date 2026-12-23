// AI driver, part 1 (0x49b8e0-0x49f8df): the computer players' driving logic.
// This part of the file holds the path tracking and small helpers; see
// analysis/range-49b630.md for the function map.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include <stdlib.h>
#include <math.h>
#include "unk_414330.h"
#include "scene_object.h"
struct PV { float x, y, z; PV operator-(const PV& o) const; };
#pragma comment(linker, "/alternatename:??GPV@@QBE?AU0@ABU0@@Z=?Sub@S414Vec3@@QBEXPAMPBM@Z")          // POD twin of Vec3: the original's n1/n2/diff carry no EH state
static inline void SubV(const void* a, const void* b, void* out) { *(PV*)out = *(const PV*)a - *(const PV*)b; }
// 2026-12-21 (iteration 284): PV stays for UpdatePathTarget, where it is measured: P as a Vec3 adds an EH state (maxState 9, the
// original's 8; 2786 -> 2797 differing) and SubV through Vec3 temps (a Vec3 overload) re-associates Q's length (x87check --sym
// --resolve --locals 1 regrouped; raw insdiff 568 -> 578). The diff locals of UpdatePathTarget / FUN_0049d060 are Vec3 (identical).
__forceinline static void SetV(Vec3& d, const Vec3& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3, so the ScenePoint overload below is the Vec3 one above.
#if 0
__forceinline static void SetV(Vec3& d, const ScenePoint& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
#endif

extern int DAT_0050132c;               // difficulty class
extern float DAT_004e1348;
extern float DAT_004e1700, DAT_004e2674, DAT_004e164c, DAT_004e134c, DAT_004e27bc, DAT_004e1330, DAT_004e138c, DAT_004e139c;
extern int DAT_00500db8[][6];          // per difficulty: steering wander amplitudes (per mille of 1.0)
extern float DAT_00500d00;             // 1.43
extern float DAT_00500cfc;             // 1.25
extern float DAT_00500d20;             // 0.2
extern float DAT_00501518;             // stuck times in seconds (0x501518..0x501528)
extern float DAT_0050151c;
extern float DAT_00501520;
extern float DAT_00501524;
extern float DAT_00501528;
extern ConfigKey DAT_00500d38[];       // 8 keys of data/extras/ai_<n>.ini
extern float DAT_00500cf8, DAT_00500d04, DAT_00500d10, DAT_00500d14, DAT_00500d18, DAT_00500d1c;
extern float DAT_00500d78[][3];        // skill multipliers per difficulty
// Closest point of the segment a + t * dir to p (0x4b3dd0, cdecl).
void FUN_004b3dd0(const Vec3* p, const Vec3* a, const Vec3* dir, Vec3* out);
extern "C" void fun_00491e10();
extern "C" void fun_0049fe70();
extern "C" void fun_0049d720();
#pragma comment(linker, "/alternatename:_fun_00491e10=?GetAiPath@Player@@QAEPAVAiPath@@XZ")
#pragma comment(linker, "/alternatename:_fun_0049fe70=?At@AiPath@@QAEPAVAiSegment@@H@Z")
#pragma comment(linker, "/alternatename:_fun_0049d720=?FUN_0049d720@AIDriver@@QAEMPAVVec3@@PAVAiSegment@@@Z")
extern "C" void fun_00414330();
extern "C" void fun_004b3dd0();
#pragma comment(linker, "/alternatename:_fun_00414330=?Sub@S414Vec3@@QBEXPAMPBM@Z")
#pragma comment(linker, "/alternatename:_fun_004b3dd0=?FUN_004b3dd0@@YAXPBVVec3@@00PAV1@@Z")
extern "C" void fun_00419f00();
extern "C" void __ftol();
#pragma comment(linker, "/alternatename:_fun_00419f00=??HVec3@@QBE?AV0@ABV0@@Z")
// FUNCTION: RALLYTROPHY 0x49b8e0
AIDriver::AIDriver(Player* owner)
{
    player = owner;
    Init();
}

// FUNCTION: RALLYTROPHY 0x49b960
// SYMBOL: ??0Obstacle@@QAE@XZ
typedef void Generated_49b960();

// FUNCTION: RALLYTROPHY 0x49b9b0
// SYMBOL: ??1Obstacle@@QAE@XZ
typedef void Generated_49b9b0();

// FUNCTION: RALLYTROPHY 0x49ba00
AIDriver::~AIDriver()
{
}

// FUNCTION: RALLYTROPHY 0x49ba70
// Reset: clears the state of the driver between races.
void AIDriver::Reset()
{
    unk558 = 0;
    scanIndex = 0;
    stuckState = 0;
    stuckTime = 0;
    stuckCooldown = 0;
    leftEdgeDist = 0;
    rightEdgeDist = 0;
    unk78 = 0;
    unk84 = 0;
    unk174 = 0;
    unk0 = 0;
    unk178 = 0;
    unkf4 = 0;
    unkfc = 0;
    unk164 = 8;
    unk10c = 1;
    unk16c = 0;
    *(int*)&unk14c.x = 0;
    *(int*)&unk140.x = 0;
    *(int*)&unk14c.z = 0;
    *(int*)&unk140.z = 0;
    // 2026-12-18 (iteration 271): unk17c is lookAheadSegment (previous line `unk17c = 0;`: commit da8e196).
    lookAheadSegment = 0;
    curSegment = 0;
    unk560 = 0;
    unk168 = 0;
    listeners.resize(0);
    unk108 = 0;
    unk88 = -1000.0f;
    unk114 = 1;
    unk128 = unk130 = unk124 = unk12c = 1.0f;
}

// Helper keeps these three stores at their source position (flat stores sink above the zero stores).
static __forceinline void StoreTuning345(float* t) { t[3] = DAT_00500cf8; t[4] = DAT_00500d10; t[5] = DAT_00500d14; }
#pragma auto_inline(off)
// FUNCTION: RALLYTROPHY 0x49bb80
// Init: default tuning, clears the state and reads data/extras/ai_<car model>.ini.
// The tuning[3..5] stores are wrapped in forceinline StoreTuning345 placed after unk168 (the helper pins the store
// group).
// History: analysis/history/unk_49b8e0.md
void AIDriver::Init()
{
    tuning[0] = DAT_00500d1c;
    tuning[1] = DAT_00500d04;
    tuning[2] = DAT_00500d18;
    unk558 = 0;
    scanIndex = 0;
    stuckState = 0;
    stuckTime = 0;
    stuckCooldown = 0;
    leftEdgeDist = 0;
    rightEdgeDist = 0;
    unk78 = 0;
    unk84 = 0;
    unk110 = 0;
    unk174 = 0;
    unk0 = 0;
    unk178 = 0;
    unkb0 = 0;
    unkf4 = 0;
    unkfc = 0;
    unk164 = 8;
    unk10c = 1;
    unk16c = 0;
    *(int*)&unk14c.x = 0;
    *(int*)&unk140.x = 0;
    *(int*)&unk14c.z = 0;
    *(int*)&unk140.z = 0;
    // 2026-12-18 (iteration 271): unk17c is lookAheadSegment (previous line `unk17c = 0;`: commit da8e196).
    lookAheadSegment = 0;
    curSegment = 0;
    unk560 = 0;
    unk168 = 0;
    StoreTuning345(tuning);
    Config config;
    config.Define(DAT_00500d38, 8);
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
    unk128 = unk130 = unk124 = unk12c = 1.0f;
    unk88 = -1000.0f;
    unk114 = 1;
    unk108 = 0;
    unk170 = 1;
}
#pragma auto_inline(on)

// FUNCTION: RALLYTROPHY 0x49bf50
// Per-tick clear of the accumulators.
void AIDriver::ClearTick()
{
    unk568 = 0;
    unk564 = 0;
    unk100 = 0;
    unk98 = 0;
    unk9c = 0;
    unk94 = 0;
    unka0 = 0;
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
    float inv = 1.0f / (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}

// FUNCTION: RALLYTROPHY 0x49bfa0
// Heading of the car: its forward vector flattened to the ground and normalised.
// Read `c->body` in each statement from a Car* local (one CarBody* local changes the register chain).
// History: analysis/history/unk_49b8e0.md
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
        if (unk114) {
            int time = DAT_00501450->m_time;
            if (time > 10000) {
                unk114 = 0;
            } else {
                unk11c = time * 0.0001f;
            }
        }
        float steer = ComputeSteer();
        CheckObstacles();
        UpdateTractionLimits();
        // 2026-12-18 (iteration 271): FUN_0049e3d0 is UpdatePredictedTarget (previous line `FUN_0049e3d0();`: commit da8e196).
        UpdatePredictedTarget();
        FUN_0049d060();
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
// The look-ahead distance used to turn a length into a spline step (1.25 in the data section).
extern float DAT_00500cfc;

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
static inline void SetSpline(Vec3Slot& s, float t)
{
    s.x = t;
    s.y = t * t;
    s.z = s.y * t;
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

// NONMATCHING: RALLYTROPHY 0x49c130
// Target point and lateral offset along the AI path. Logic complete; instruction scheduling and stack slots
// not matched.
// Tried 2026-10-31: ~15 variants (member-wise A/B/C init 809->804, z-first init, reads, scoped/reused n1-n3, flat as floats, CopyXZ for A/B/C, D moved into last arm, dead diff removed); original (frame 0x94 vs our 0xb8, ~46 bytes longer) reloads the A/B/C components from memory for each sqrt and shares slots among the Vec3 temps, which no declaration/scoping change reproduced.
// Tried 2026-11-01 re-pass: dC is computed lazily inside the compares (inline sqrt, original has 2-comp sqrt only on the dA<dB path), 1.0f/0.0f read as DAT_004e1348/DAT_004e134c (C.y, D.y use the global 0, 3 compare/fsub sites), insns 804->777; ~20 more variants (Len2D helper, component reads, shared zero, D field order, double ls for il1-3, q0/q1 placement, total order) did not help or moved size away. Still differs: original reloads A/B/C z from memory (fstp+fld) where we fst, shares zero in st(0) across C.y/D.y, and keeps il sqrt on FPU stack (fdiv st,st(1)).
// Pass 2026-11-13: SetV member-wise copies for unk60/unkc8/unkd4 (+player->car->body for unkd4), unk134.x=t after f2, len1 local before 1/len, lateral x,z,y store order, sideways z before x: insns differ 176->144, size 2540->2588 (orig 2631); open: k1 lives in ebx (orig memory; volatile pk1 read gives 142 but rejected), vel2 spill layout, sl dup (fld st0/st1) before t, Eval arg pushes hoisted above len2.
// Tried 2026-11-01 pm: 0.0/1.0/5.0/36.0 compares as DAT_ globals (no change in insns), double ls for acc and segLen/t (matches the original's FPU-resident sqrt; fixes those sequences), k as plain int with k1 read via a pointer: 319->314; ~30 variants (declaration orders of vel/fwd/vel2/dir/dir2, phase/k, full dir2 copy, dir2.y early) no better; the original has dir/dir2/k below pts/w and acc/phase/k1 above, ours puts dir2 above w and phase low, and it reads dir.y from memory in segLen (ours folds).
// Tried 2026-11-13: q0/q1 locals removed (seg->unk28[i] CSE'd lazily like the original: this/seg registers swap, z read at seg+0x30/0x3c), A/B/C/D y stored after z (C.y init literal 0, DAT_004e134c after SubV), D by members: insns differ 652->411, bytes 3210->2899, size 3802->3819 (orig 3877); original keeps dA/dB on the FPU stack (fst/fxch/fcomp), shares the DAT zero via st(0) for C.y/D.y, and has flat as Vec3 (EH state 6; r2 variant gets size 3868 but scores 433), tail n1/n2/n3/P share one Vec3 slot.
// Pass 2026-11-16: il1-3 divide by the unrounded double sqrt (fdiv st,st(1)): insns differ 411->409, size 3819->3839 (orig 3877); tried zero-register local, player->car->body reload for flat: no gain.
// Pass 2026-12-09 (rung 2, ~61 compiles): tail n1/n2/n3/P share one ScenePoint n (Scale/+=/-=, operator- for unk54 and P), Q an AiPoint copy, unk134 via AiSpline::Set, A.y/B.y reset to the global zero, arm2 copies C.y from the car (original mov), n/flat init interleaved: size 3839->3795, bytes differ 2901->2785, insdiff 318->651 (arms now misalign in SequenceMatcher; gnu diff of listings 314->409). Left: the original keeps n.y*k and n.y*forward.y (VC6 folds them after n.y = 0; only an int-typed store `*(int*)&n.y = 0` reproduces it, steering), dead m store (fst dA / mov dB at [0x68]; m-variable forms are eliminated or add fcompp), dA kept on the FPU stack, n3 fst+dot, unk3c operand order, fxch/fdiv vs fdivr in arms.
// Merge review 2026-12-09: NOT merged (insdiff --norm 318 -> 651, size 3839 -> 3795 of 3877, differing 2901 -> 2785). Lead: the shared ScenePoint n slot (EH state 5), AiSpline::Set for unk134, the A.y/B.y zero resets and arm 2's C.y copy look like the original's shape (masked diff 222 -> 125); the blocker is VC6 folding n.y*k once n.y = 0 (only an int store keeps it, as in 0x49d970/0x49e3d0).
// 2026-12-09 (Opus, from 0x49e3d0): n1/n2/n3 now scale y with x and z (`n1.y *= il1`): VC6 propagates a stored constant 0 into later reads (0*x folded away), but a component scaled after its zero store (`v.y *= k`, as the original's full-vector normalise/scale does) is folded only after propagation: the store stays `mov [v.y],0` and later reads of v.y are kept, so n1.y*w, n2.y*w and the n3.y*forward.y term are real multiplies as in the original; unk3c.y = 0 before the n3 normalise and unk3c.x/z scaled by the just-stored unk78 (the original keeps it in st(0)). 3839 -> 3881 bytes (orig 3877), insdiff --norm 318 -> 292, gnu diff 314 -> 290, differing 2901 -> 2984. Lead: the shared-n form of 2026-12-09 should now be retried (n1.y + unk140.y stays in a register only when n2.y = 0 kills the same variable).
// 2026-12-09 (iteration 116, rung 2b, ~14 compiles): ehmap shows 8 EH states (nearest, A-D, flat, n, Q); flat and the shared tail vector n (n1/n2/n3, y scaled by il) are ScenePoint objects declared together before flat is filled, P and n3 stay POD (PV): state stores 6 (n) and 7 (Q) now sit where the original has them, size 3881 (orig 3877), insdiff --norm 292->288, differing bytes 2984->3114. Variants: n1-only ScenePoint (no flat) 3925/291; flat only 3911/285 (but state 7 at P); flat+PV P/n3 separate n1/n2/n3 3869/301; Q as ScenePoint or built later or inside the if: no gain/worse (297/395). Left: the original keeps n.y*n.y in d1s from memory (mov [n.y],0 late) and has no Q copy at P (P shares the n slot).
// 2026-12-13 (iteration 125, rung 3b, ~58 compiles): AiSpline moved above the function and unk134 set via AiSpline::Set(t) (6 sites), unk54 via SetV(operator-) (SetV declarations moved up beside SubV), d1s/d2s as one-expression sums (x,y,z / x,z,y): insdiff --norm 288 -> 224, size 3881 -> 3838 (orig 3877), differing 3114 -> 3154. Tried without gain: shared-zero as double z0 (chained or per-site C.y/D.y/A.y/B.y: zero then lives on the FPU stack as in the original, but size drops to 3862-3844 and arms misalign, gnu diff 500+; steered `double z0` + chain only gives 262 vs 266), double dA from an inline sqrt (dA stays in st(0) but the compare becomes fld st(1)/fcompp, original dups before dB), local unk140 reference/pointer (224, size 3819), t as double/split divide forms (fdivr vs original fxch+fdiv unchanged), Set through a local AiSpline reference. Left: original zero held in st(0) from C.y through the arms, dA dup + fcomp st(1), unk134 stores through ecx (lea hoisted), ebp zero register for the unk16c/unk30 stores, tail n/P slot sharing.
// Merge review 2026-12-13: merged the AiSpline Set and the SetV(unk54, unk14c - unk140) copy; the d1s/d2s one-expression sums
// were NOT merged (they change the float summation order: y + (x + z) -> (x + y) + z), so the old chained sums stay: 3838 bytes,
// 3151 differing, insdiff --norm 288 -> 234 by the merger's count (224 with the reordered sums).
// 2026-12-14 (iteration 149, rung 3b, ~40 compiles): steered variant (saved as scratch/steered_v3.cpp, NOT kept: one-use temps) gets insdiff --norm 539 -> 502, size 3838 -> 3856, differing 3151 -> 3060: `double la = X.Length(); double lb = NLEN(nearest); t = la / lb;` in the three arms (reproduces the original's `fxch st(1); fdiv st,st(1)` instead of fdivr, 539 -> 517) and a double t^2 in the arms' AiSpline::Set (`double tt = t*t; y = tt; z = t * tt`: original's `fld t; fmul st,st(1)` for z, 517 -> 502; the shared Set cannot change, 0x49e3d0 gets worse). No gain: `C.y = D.y =` chain 542, double z0 zero holder (842+), double dA/dB in any form (501-518), dC local, inline-sqrt dA/dB in x,y,z / x,z,y term orders, il1 as a one-expression `1.0 / sqrt(..)` (543-555), unk134.x/y/z through SetD in the arms 530. Left: zero held in st(0) from C.y through the arms, dA dup + fcomp st(1), unk134 stores through ecx, tail n/P slot sharing.
// 2026-12-14 (iteration 156, rung 3b, ~34 compiles): AiSpline::SetD (t^2 held as a double across the y and z stores, as in 0x49e3d0) in the six arm sites, `double pz = P.z` for lp, `double qy, qz` for the Q norm, `double dA`, d1s/d2s summed z, y, x (n.y is 0 there, so the value is unchanged; the original loads the y term second): size 3838 -> 3872 (orig 3877), differing bytes 3151 -> 3174, insdiff --norm lines (match.py then insdiff, +/- count) 236 -> 214. No gain: NLEND unrounded divisor (268), tail Vec3Slot alias for unk140 (size 3857/3835, insdiff 212/230), Q built inside the if (330), one-expression qs (233), unrounded sqrt for iq (239), double dB (229), double t (590), unk78 operand swap (same), chained unk18 = d1 (same). Left: la/lb fxch+fdiv (needs a one-use double temp), zero held on the FPU stack from C.y, unk140 via ebx, ebp zero register, P/Q slot sharing.
// 2026-12-14 merge review: kept SetD (t^2 used by two stores, as `double width` in 0x49e3d0), double dA (two compares) and the z,y,x d1s/d2s order (the original loads the y term second). Dropped the one-use `double pz` / `double qy, qz` widening copies (steering: 3872 bytes / 3174 / 214 lines, saved as leads/aidriver_49c130_doublecopies_3872.cpp). Kept state: 3838 -> 3850 of 3877, 3151 -> 2728 differing, insdiff 236 -> 217.
// 2026-12-14 (iteration 159) re-review: SetD reverted. In 0x49e3d0 the original's spline stores are exactly the plain Set sequence (SetD there makes every site worse), so the original had one Set; a double twin used only here is a context steer, not the source. Without SetD: 3838 bytes, 3153 differing, insdiff 221 (double dA and the z,y,x sums kept).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at all sites 3153 -> 3159; not kept.
// 2026-12-17 (iteration 258, ~18 compiles): kept: d1/d2 as NLEN(n) and AddV(n, unk140). The original sums the edge distances as
// 2026-12-17 (iteration 258 merge): the replaced lines (the d1/d2 sums and `n.x += unk140.x` ...) are in git commit 0b745fb (iteration 257).
// (z*z + x*x) + y*y (z on the stack, x from its slot, y = n.y + unk140.y kept on the stack: `fld st(2); fmul st,st(3)` last);
// the chained d1s/d2s gave x*x + (y*y + z*z). Same value here (n.y is 0), but NLEN is the original's tree (the 2026-12-14 line's
// `the original loads the y term second` is not what the listing shows). AddV: the original adds unk140 through ebx
// ([ebx], [ebx+4], [ebx+8]); ours read y/z as [edi+0x144]/[edi+0x148] (12 bytes of disp32): 3838 -> 3826 bytes (orig 3877),
// differing 3153 -> 3167, raw insdiff 933 -> 925, --norm 221 -> 227. Tried without gain: dropping `n.y *= il1` (the original
// has no y*il instruction, but that is VC6 folding 0 * il while keeping the y store and the later y*w read; without it 0*w
// folds too: 3806 / 3139 / raw 722 but the y store and multiply vanish, so not kept), ScaleV(n, w) helper (by value, by
// forceinline or inline, k*v or v*k: identical; the original's w param home [esp+0x10] does not appear), ScaleV for il too
// (3838 / 3150 / 933), `unk20 = w = ...` (identical), unk134.x/y/z through ((AiSpline*)&unk134) in the arms (identical; the
// original stores them through the Spline `this` in ecx). Left: w kept on the FPU across the il normalise (original
// `fst [w]; fst unk20` then the k home), x/y spill pattern in the edge blocks, la/lb fxch+fdiv, P/Q tail.
// 2026-12-20 (iteration 282, ~8 compiles): 3167 -> 2887 differing (3826 -> 3870 bytes, orig 3877), raw insdiff -/+ lines 925 -> 919, --norm
// 227 -> 221. Kept: (1) the iteration-281 shared-length lever: dA / dB as `A.Length()` / `B.Length()` written at each use in the two
// conditions (one CSE each) give the original's `fsqrt; fld st(0)` copy of |A|, `fst [dB]`, `fxch st(1); fcomp st(1); fstp st(0)` and
// the else path's `fcomp [dB]` reload: 3167 -> 2652, raw 925 -> 915 (old lines in the #if 0 block at the conditions). (2) Behaviour fix:
// `P.y *= ip` in the P normalise. The original stores the folded 0 * ip into P.y there (`mov [P.y],0` after the 1.0 load) and so keeps
// the P.y * Q.y term of unk30's dot (fmul [P.y]); ours dropped it (VC6 propagated the earlier P.y = 0), which differs when Q.y is inf /
// NaN. x87check --sym --resolve --locals: the unk30 event now equal (91 -> 90 differing events, 0 regrouped). Costs 2652 -> 2887
// differing (positional: +36 bytes, size now 7 short), raw 915 -> 919, --norm 225 -> 221. Not kept: iq = 1 / Q.Length() (Vec3's
// x, y, z order: x87check 1 regrouped, (x + y) + z where the original adds (y + z) + x; raw 913), the parenthesised one-expression
// sqrt((Q.y*Q.y + Q.z*Q.z) + Q.x*Q.x) and a file-local inline LenYZX(Q) (both identical to the chained qs: the original's [z, y]
// x87 holds do not appear). Left: the [esp+0x68] stores of |A| / |B| (the original writes the compared distance to one slot on
// both paths: an inline by-value parameter home? `LongerXZ(const Vec3&, float d)` for the two C-length compares is copy-propagated,
// identical bytes, not kept), the lp / P.z hold, the d1 / d2 tail, Q copy slots.
// 2026-12-20 (iteration 283, ~30 compiles): 3870 / 2887 -> 3882 / 2786 differing (orig 3877), raw insdiff -/+ lines 919 -> 568, --norm 221 ->
// 174; x87check --sym --resolve --locals 0 regrouped. Kept (sizegap first: the missing computation was the original's `mov [diff.y],0`):
// (1) `PV diff = (const PV&)unk3c - (const PV&)*POS;` (the operator builds into diff, its y store stays; FUN_0049d060's spelling): +8 B;
// (2) Q a copy of unk3c and iq = 1 / Q.Length(): the original's [z, y] x87 holds and (y*y + z*z) + x*x tree (iteration 282's
// regrouping came from the float-ctor Q; with the copy VC6 re-associates Length the original's way, as in FUN_0049d060's vel.Length()):
// raw 920 -> 575; (3) n declared before flat (EH states 5 / 6 = n / flat as in the original; bytes identical); (4) `n -= flat` at d1 / d2
// (y - 0 folds: x stored, y held, z held, the original's edge blocks): 2835 -> 2842 positional, size 3870 -> 3886; (5) `float w = unk20 =
// ...` (fst unk20; fstp w as float stores, no int copy): 2842 -> 2786, raw 575 -> 568. Tried, not kept: SetPV / XZ-only copy for P (P.y
// copy gone but its zero store still dropped: 3847 / 2902), memberwise P from a named PV (scalar-replaced, frame 0xb8), a pointer
// LenYZXp(&Q) (memory squares), ScaleK(n, w) with k * v (identical: the original's k home [esp+0x10] shared with il1 / il2 does not
// appear). LEAD (rule-blocked, not kept): P is the original's n slot (esp+0x18, EH state 5): `n = unk3c - *POS;
// n.y = 0;` and n for P everywhere gives the original's P.y = 0 store before the if, the dropped y copy and the stored / reloaded P.z
// (raw 568 -> 451, 3850 / 2908; with lp = n.Length() 444) -- a variable reused for a second meaning, so left to review (NOTES 283).
// Left: scalar slots (len / car / il / w homes), the zero held in st(0) from C.y, w held on the x87 stack across the il normalise with the
// scale's own home [esp+0x10], ebp as the zero register, P / lp (see the lead).
// 2026-12-21 (iteration 284, AI vector types): 3882 / 2786 unchanged (raw insdiff 568, x87check --sym --resolve --locals 0 regrouped,
// bytes and relocation targets identical) with the AIDriver / AiSegment / AiNode vectors as Vec3 and their casts retired, diff a Vec3,
// unk134 set through SetSpline. Tried, not kept: SubV through a Vec3 overload (A / B / C / nearest from Vec3 temps): 2784 differing,
// raw 578, --norm 184, Q's length regrouped (x87check 1 regrouped: a behaviour difference); P as a Vec3: maxState 9 (original 8),
// 3892 / 2797. So P and SubV stay on the POD PV.
#define POS (&car->body->position)
// original sums |nearest|^2 as (x*x + z*z) + y*y
#define NLEN(v) ((float)sqrt(((v).x * (v).x + (v).z * (v).z) + (v).y * (v).y))
float AIDriver::UpdatePathTarget()
{
    Vec3 nearest;
    segmentPos = 0;
    unk14c.y = 0;
    unk140.y = 0;
    Car* car = player->car;
    AiPath* path = player->GetAiPath();
    int index = player->segmentIndex;
    AiSegment* seg = path->At(index);
    AiSegment* next = path->At(index + 1);
    AiSegment* prev = path->At(index - 1);
    curSegment = seg;

    // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit f1e7bcc):
    // `Vec3 A; A.x = seg->control[0].x - seg->a->x; A.z = seg->control[0].z - seg->a->z; A.y = 0;`, `Vec3 C; C.x = seg->b->x -
    // seg->control[1].x; C.z = seg->b->z - seg->control[1].z; C.y = 0;`, `Vec3 D; D.x = next->control[0].x - seg->b->x; D.z =
    // next->control[0].z - seg->b->z; D.y = DAT_004e134c;`.
    Vec3 A; A.x = seg->control[0].x - seg->a->position.x; A.z = seg->control[0].z - seg->a->position.z; A.y = 0;
    float len0 = (float)sqrt(A.z * A.z + A.x * A.x);
    // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
    // lines (commit f1e7bcc): `FUN_004b3dd0(POS, (Vec3*)seg->a, &A, &nearest);`, `FUN_004b3dd0(POS, (Vec3*)(&seg->control[0]), &B,
    // &nearest);`, `FUN_004b3dd0(POS, (Vec3*)(&seg->control[1]), &C, &nearest);`.
    FUN_004b3dd0(POS, &seg->a->position, &A, &nearest);
    SubV(&nearest, POS, &A);
    A.y = 0;
    Vec3 B; B.x = seg->control[1].x - seg->control[0].x; B.z = seg->control[1].z - seg->control[0].z; B.y = 0;
    float len1 = (float)sqrt(B.z * B.z + B.x * B.x);
    FUN_004b3dd0(POS, &seg->control[0], &B, &nearest);
    SubV(&nearest, POS, &B);
    B.y = 0;
    Vec3 C; C.x = seg->b->position.x - seg->control[1].x; C.z = seg->b->position.z - seg->control[1].z; C.y = 0;
    float len2 = (float)sqrt(C.z * C.z + C.x * C.x);
    FUN_004b3dd0(POS, &seg->control[1], &C, &nearest);
    SubV(&nearest, POS, &C);
    C.y = DAT_004e134c;
    Vec3 D; D.x = next->control[0].x - seg->b->position.x; D.z = next->control[0].z - seg->b->position.z; D.y = DAT_004e134c;
    float len3 = (float)sqrt(D.z * D.z + D.x * D.x);
    float total = len2 + len1 + len0;

#if 0 // 2026-12-20 (iteration 282): the edge distances as repeated Length() calls (one CSE each: the original's `fld st(0)` copy of
      // |A|, `fst` of |B| and `fxch; fcomp st(1)`; see the attempt line above the function). Old lines (and the `else if` line below):
    double dA = A.Length();
    float dB = B.Length();
    float t;
    if (dA < dB && (float)sqrt(C.z * C.z + C.x * C.x) > dA) {
    } else if ((float)sqrt(C.z * C.z + C.x * C.x) > dB) {
#endif
    float t;
    if (A.Length() < B.Length() && (float)sqrt(C.z * C.z + C.x * C.x) > A.Length()) {
        // Nearest to the first edge (node a to the first corner point).
        unkc0 = 0;
        float inv0 = DAT_00500cfc / len0;
        float inv1 = DAT_00500cfc / len1;
        A += *POS;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // line (commit f1e7bcc): `A -= *(Vec3*)seg->a;`.
        A -= seg->a->position;
        A.y = 0;
        // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit
        // f1e7bcc): `SubV((&seg->control[0]), seg->a, &nearest);`, `unk140.x = unk134.Spline(prev->control[1].x, seg->a->x,
        // seg->control[0].x, seg->control[1].x);`, `unk140.z = unk134.Spline(prev->control[1].z, seg->a->z, seg->control[0].z,
        // seg->control[1].z);`, `unk14c.x = unk134.Spline(prev->control[1].x, seg->a->x, seg->control[0].x, seg->control[1].x);`, `unk14c.z
        // = unk134.Spline(prev->control[1].z, seg->a->z, seg->control[0].z, seg->control[1].z);`, `unk14c.x = unk134.Spline(seg->a->x,
        // seg->control[0].x, seg->control[1].x, seg->b->x);`, `unk14c.z = unk134.Spline(seg->a->z, seg->control[0].z, seg->control[1].z,
        // seg->b->z);`.
        SubV((&seg->control[0]), &seg->a->position, &nearest);
        t = A.Length() / NLEN(nearest);
        unkc4 = (int)t;
        unk134.x = t;
        segmentPos = t * len0 / total;
        unk134.y = t * t;
        unk134.z = t * t * t;
        pathOffset = unk134.Spline(prev->offsetControl1, seg->a->offset, seg->offsetControl0, seg->offsetControl1);
        unk140.x = unk134.Spline(prev->control[1].x, seg->a->position.x, seg->control[0].x, seg->control[1].x);
        unk140.z = unk134.Spline(prev->control[1].z, seg->a->position.z, seg->control[0].z, seg->control[1].z);
        float t2 = t + inv0;
        if (t2 <= DAT_004e1348) {
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t2);`.
            SetSpline(unk134, t2);
            unk14c.x = unk134.Spline(prev->control[1].x, seg->a->position.x, seg->control[0].x, seg->control[1].x);
            unk14c.z = unk134.Spline(prev->control[1].z, seg->a->position.z, seg->control[0].z, seg->control[1].z);
        } else {
            float t3 = t2 - DAT_004e1348;
            t3 = t3 * len0;
            t3 = t3 * inv1;
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t3);`.
            SetSpline(unk134, t3);
            unk14c.x = unk134.Spline(seg->a->position.x, seg->control[0].x, seg->control[1].x, seg->b->position.x);
            unk14c.z = unk134.Spline(seg->a->position.z, seg->control[0].z, seg->control[1].z, seg->b->position.z);
        }
    } else if ((float)sqrt(C.z * C.z + C.x * C.x) > B.Length()) {
        // Nearest to the middle edge.
        unkc0 = 1;
        float inv1 = DAT_00500cfc / len1;
        float inv2 = DAT_00500cfc / len2;
        B += *POS;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // line (commit f1e7bcc): `B -= *(Vec3*)(&seg->control[0]);`.
        B -= seg->control[0];
        B.y = 0;
        SubV((&seg->control[1]), (&seg->control[0]), &nearest);
        t = B.Length() / NLEN(nearest);
        unkc4 = (int)t;
        unk134.x = t;
        segmentPos = (t * len1 + len0) / total;
        unk134.y = t * t;
        unk134.z = t * t * t;
        pathOffset = unk134.Spline(seg->a->offset, seg->offsetControl0, seg->offsetControl1, seg->b->offset);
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
        unk140.x = unk134.Spline(seg->a->position.x, seg->control[0].x, seg->control[1].x, seg->b->position.x);
        unk140.z = unk134.Spline(seg->a->position.z, seg->control[0].z, seg->control[1].z, seg->b->position.z);
        float t2 = t + inv1;
        if (t2 <= DAT_004e1348) {
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t2);`.
            SetSpline(unk134, t2);
            unk14c.x = unk134.Spline(seg->a->position.x, seg->control[0].x, seg->control[1].x, seg->b->position.x);
            unk14c.z = unk134.Spline(seg->a->position.z, seg->control[0].z, seg->control[1].z, seg->b->position.z);
        } else {
            float t3 = t2 - DAT_004e1348;
            t3 = t3 * len1;
            t3 = t3 * inv2;
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t3);`.
            SetSpline(unk134, t3);
            unk14c.x = unk134.Spline(seg->control[0].x, seg->control[1].x, seg->b->position.x, next->control[0].x);
            unk14c.z = unk134.Spline(seg->control[0].z, seg->control[1].z, seg->b->position.z, next->control[0].z);
        }
    } else {
        // Nearest to the last edge (second corner point to node b).
        unkc0 = 2;
        float inv2 = DAT_00500cfc / len2;
        float inv3 = DAT_00500cfc / len3;
        C += *POS;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // line (commit f1e7bcc): `C -= *(Vec3*)(&seg->control[1]);`.
        C -= seg->control[1];
        C.y = DAT_004e134c;
        SubV(&seg->b->position, (&seg->control[1]), &nearest);
        t = C.Length() / NLEN(nearest);
        unkc4 = (int)t;
        unk134.x = t;
        segmentPos = (t * len2 + len1 + len0) / total;
        unk134.y = t * t;
        unk134.z = t * t * t;
        pathOffset = unk134.Spline(seg->offsetControl0, seg->offsetControl1, seg->b->offset, next->offsetControl0);
        unk140.x = unk134.Spline(seg->control[0].x, seg->control[1].x, seg->b->position.x, next->control[0].x);
        unk140.z = unk134.Spline(seg->control[0].z, seg->control[1].z, seg->b->position.z, next->control[0].z);
        float t2 = t + inv2;
        if (t2 <= DAT_004e1348) {
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t2);`.
            SetSpline(unk134, t2);
            unk14c.x = unk134.Spline(seg->control[0].x, seg->control[1].x, seg->b->position.x, next->control[0].x);
            unk14c.z = unk134.Spline(seg->control[0].z, seg->control[1].z, seg->b->position.z, next->control[0].z);
        } else {
            float t3 = t2 - DAT_004e1348;
            t3 = t3 * len2;
            t3 = t3 * inv3;
            // 2026-12-21 (iteration 284): SetSpline (the AiSpline view retired). Previous line (commit f1e7bcc):
            // `((AiSpline*)&unk134)->Set(t3);`.
            SetSpline(unk134, t3);
            unk14c.x = unk134.Spline(seg->control[1].x, seg->b->position.x, next->control[0].x, next->control[1].x);
            unk14c.z = unk134.Spline(seg->control[1].z, seg->b->position.z, next->control[0].z, next->control[1].z);
        }
    }

    // Direction from the target point to the look-ahead point, and the track width at the car.
    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unk54,
    // *(ScenePoint*)&unk14c - *(ScenePoint*)&unk140);`.
    SetV(unk54, unk14c - unk140);
    // 2026-12-20 (iteration 283): w and unk20 stored from the one x87 value (`fst unk20; fstp w`, the original's two fst stores; the
    // separate `unk20 = w;` was an int copy through eax) and n declared before flat: n is the original's EH state 5 (its slot, esp+0x18,
    // is the one the edge offsets use), flat state 6. Previous lines (commit 6fad110): `float w = (DAT_004e1348 - segmentPos) *
    // seg->a->width + seg->b->width * segmentPos;`, `unk20 = w;`, `ScenePoint flat;`, `ScenePoint n;`.
    float w = unk20 = (DAT_004e1348 - segmentPos) * seg->a->width + seg->b->width * segmentPos;
    // 2026-12-21 (iteration 284): spelled Vec3 (ScenePoint is its typedef). Previous line (commit f1e7bcc): `ScenePoint n;` / `ScenePoint
    // flat;`.
    Vec3 n;
    Vec3 flat;
    flat.x = POS->x; flat.y = 0; flat.z = POS->z;

    // Distances from the car to the two edges of the track at the target point.
    n.x = -unk54.z; n.y = 0; n.z = unk54.x;
    double s1 = sqrt(n.z * n.z + n.x * n.x); float il1 = DAT_004e1348 / s1; // unrounded sqrt stays on the FPU stack
    n.x *= il1;
    n.y *= il1; // 0 * il1: scaled anyway, so VC6 no longer treats n.y as 0 and keeps n.y * w
    n.z *= il1;
    n.x *= w;
    n.y = n.y * w; // original multiplies the stored 0
    n.z *= w;
    AddV(n, unk140);
    // 2026-12-20 (iteration 283): the whole-vector subtract (flat.y is 0, so y - 0 folds; exact for every y). The original stores x,
    // keeps y + unk140.y on the x87 stack for the length and reloads x, as this gives; the two component lines kept x on the stack.
    // Previous lines (commit 6fad110), here and at d2: `n.x -= flat.x;`, `n.z -= flat.z;`.
    n -= flat;
    float d1 = NLEN(n);
    leftEdgeDist = d1;
    n.x = unk54.z; n.y = 0; n.z = -unk54.x;
    double s2 = sqrt(n.x * n.x + n.z * n.z); float il2 = DAT_004e1348 / s2; // unrounded sqrt stays on the FPU stack
    n.x *= il2;
    n.y *= il2;
    n.z *= il2;
    n.x *= w;
    n.y = n.y * w; // original multiplies the stored 0
    n.z *= w;
    AddV(n, unk140);
    // 2026-12-20 (iteration 283): as at d1 (previous lines `n.x -= flat.x;`, `n.z -= flat.z;`: commit 6fad110).
    n -= flat;
    float d2 = NLEN(n);
    rightEdgeDist = d2;
    float w2 = w + w;
    if (d2 > w2 || d1 > w2) {
        unk16c = 1;
    } else {
        unk16c = 0;
    }
    if (d2 > w2) {
        leftEdgeDist = -d1;
    } else if (d1 > w2) {
        rightEdgeDist = -d2;
    }

    PV P;
    // Unit sideways vector; the result is the (negated) heading component along it.
    n.x = unk54.z;
    n.y = 0;
    n.z = -unk54.x;
    unk3c.y = 0;
    double s3 = sqrt(n.x * n.x + n.z * n.z); float il3 = DAT_004e1348 / s3; // unrounded sqrt stays on the FPU stack
    n.x *= il3;
    n.y *= il3;
    n.z *= il3;
    // original keeps the n.y (= 0) term
    float rs = n.z * forward.z; rs = n.y * forward.y + rs; rs = n.x * forward.x + rs;
    float result = -rs;
    unk78 = pathOffset;
    unk3c.x = n.x * unk78 + unk140.x;
    unk3c.z = n.z * unk78 + unk140.z;

    SubV(&unk3c, POS, &P);
    P.y = 0;
    // 2026-12-20 (iteration 283): Q is a copy of unk3c (the original's int copy from the &unk3c register), and its length below is
    // Q.Length(): VC6 re-associates Vec3::Length to (y*y + z*z) + x*x here and holds y, z on the x87 stack (`fld z; fld y; fld st(0)
    // ...; fstp st(2)`), the original's tree and code (the same idiom as FUN_0049d060's exact vel.Length()). Previous line (commit
    // 6fad110): `Vec3 Q(unk3c.x, unk3c.y, unk3c.z);`.
    // 2026-12-21 (iteration 284): unk3c is a Vec3. Previous line (commit f1e7bcc): `Vec3 Q = *(Vec3*)&unk3c;`.
    Vec3 Q = unk3c;
    float lp = (float)sqrt(P.z * P.z + P.x * P.x);
    // 2026-12-21 (iteration 284): unk3c is a Vec3. Previous line (commit f1e7bcc): `if (lp != DAT_004e134c && ((Vec3*)&unk3c)->Length() !=
    // DAT_004e134c) {`.
    if (lp != DAT_004e134c && unk3c.Length() != DAT_004e134c) {
        float ip = DAT_004e1348 / lp;
        P.x *= ip;
        P.y *= ip; // 2026-12-20 (iteration 282): 0 * ip, as n.y *= il1 above: the original stores the folded 0 here and keeps P.y * Q.y in us
        P.z *= ip;
        // original recomputes |Q| here as (y*y + z*z) + x*x
        // 2026-12-20 (iteration 283): Q.Length() (see Q above). Previous lines (commit 6fad110): `float qs = Q.y * Q.y + Q.z * Q.z;`,
        // `qs = qs + Q.x * Q.x;`, `float iq = DAT_004e1348 / (float)sqrt(qs);`.
        float iq = DAT_004e1348 / Q.Length();
        Q.x *= iq;
        Q.y *= iq;
        Q.z *= iq;
        float us = Q.z * P.z; us = Q.y * P.y + us; us = Q.x * P.x + us;
        unk30 = -us;
    } else {
        unk30 = 0;
    }

    if (unk88 == -1000.0f) {
        // 2026-12-20 (iteration 283): diff initialised from the operator (the result is built in diff itself, as in the original: its
        // `mov [diff.y],0` after the call is kept; through SubV the copy and the y store were dropped: -11 bytes). The (const PV&)
        // spelling is FUN_0049d060's (0x49d060, exact) `PV diff = (const PV&)(...) - (const PV&)(...)`. Previous lines (commit
        // 6fad110): `PV diff;`, `SubV(&unk3c, POS, &diff);`.
        // 2026-12-21 (iteration 284): diff is a Vec3 built by the operator from the Vec3 members (identical bytes and EH data: the
        // result is built in diff itself as before). Previous line (commit f1e7bcc): `PV diff = (const PV&)unk3c - (const PV&)*POS;`.
        Vec3 diff = unk3c - *POS;
        diff.y = 0;
        float v = (rand() % 3000) * 0.00033333333f + 2.0f;
        if (leftEdgeDist < rightEdgeDist) {
            v = -v;
        }
        unk88 = v;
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
struct DriverVelocity {
    float Length() const { return (float)sqrt(x * x + y * y + z * z); }
    float x, y, z;
};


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
// Keep an `int idx` local for the segment index and `double dz` for z*z (keeps z on the FPU stack). Chooses the
// throttle and brake from the distance to the target on the path, the skill and tuning values and the speed.
// History: analysis/history/unk_49b8e0.md
void AIDriver::FUN_0049d060()
{
    AiPath* path = player->GetAiPath();
    int idx = player->segmentIndex;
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
    Vec3 diff = (car->body->position + unkd4) - (car->body->position + vel);
    double dz = diff.z;
    diff.y = 0;
    float sq = dz * dz;
    unka0 = (float)sqrt(sq + diff.x * diff.x) - unk24 + skill[0];
    float limit = skill[1] + tuning[5];
    if (unka0 < limit) {
        unka0 = limit;
    }
    if (seg->unk8 && car->body->vel.Length() > 5.0f) {
        throttle = 1.2f / ((unka0 - limit) * tuning[4] + 1.0f) * unk128;
        int ia = (int)unka0;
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
    throttle = (1.0f - unkb4) * throttle;
    if (throttle == 0.0f && unkb4 == 1.0f) {
        throttle = 0.1f;
    }
    if (unkb8 > 0.0f) {
        if (brake > 0.0f) {
            brake = brake / (1.0f + unkb8);
        }
        throttle = 0.5f * unkb8 + throttle;
    }
    if (unk9c > 0.0f) {
        throttle = throttle / unk9c;
    }
    // 2026-12-18 (iteration 271): unk17c is the typed lookAheadSegment (previous line `AiSegment* last = (AiSegment*)unk17c;`: commit da8e196).
    AiSegment* last = lookAheadSegment;
    float curve = *(float*)&last->unk14;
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
    if (DAT_0050132c == 0) {
        float cap = 1.0f - DAT_00500d20;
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
    float value = steer / ((car->lockRight + car->lockLeft) * 0.5f);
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
// History: analysis/history/unk_49b8e0.md
void AIDriver::FindNearestSegment(int full)
{
    Car* car = player->car;
    float best = 10000.0f;
    int bestIndex = -1;
    AiPath* path = player->GetAiPath();
    Vec3 pos = car->body->position;
    if (!full) {
        for (int i = 0; i < 5; i++) {
            unsigned index = player->segmentIndex + i;
            if (index >= path->m_segments.size()) {
                index -= path->m_segments.size();
            }
            float d = FUN_0049d720(&pos, path->At(index));
            if (d < best) {
                best = d;
                bestIndex = index;
            }
        }
        int previous = player->segmentIndex - 1;
        if (previous < 0) {
            previous += path->m_segments.size();
        }
        if (FUN_0049d720(&pos, path->At(previous)) < best) {
            bestIndex = previous;
        }
    } else {
        for (unsigned i = 0; i < player->GetAiPath()->m_segments.size(); i++) {
            float d = FUN_0049d720(&pos, player->GetAiPath()->m_segments[i]);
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
// Distance from `point` to the segment's three-part polyline: node a -> unk28[0] -> unk28[1] -> node b.
// History: analysis/history/unk_49b8e0.md
float AIDriver::FUN_0049d720(Vec3* point, AiSegment* seg)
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
    dir = seg->control[0] - seg->a->position;
    FUN_004b3dd0(point, &seg->a->position, &dir, &nearest);
    dir = *point - nearest;
    float best = dir.Length();
    dir = seg->control[1] - seg->control[0];
    FUN_004b3dd0(point, &seg->control[0], &dir, &nearest);
    dir = *point - nearest;
    if (dir.Length() < best) {
        best = dir.Length();
    }
    dir = seg->b->position - seg->control[1];
    FUN_004b3dd0(point, &seg->control[1], &dir, &nearest);
    dir = *point - nearest;
    if (dir.Length() < best) {
        best = dir.Length();
    }
    return best;
}

// FUNCTION: RALLYTROPHY 0x49d950
float AIDriver::ProportionalSteer(float unused)
{
    return (skill[2] + tuning[3]) * (unk110 - steerOffset) * unk124;
}

__forceinline static void CopyXZ(Vec3& d, const Vec3& s) { d.x = s.x; d.z = s.z; }
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3, so the ScenePoint overload below is the Vec3 one above.
#if 0
__forceinline static void CopyXZ(ScenePoint& d, const ScenePoint& s) { d.x = s.x; d.z = s.z; }
#endif

extern float DAT_004e1348, DAT_004e27c0;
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

// NONMATCHING: RALLYTROPHY 0x49d970
// Now 2612 vs 2631 bytes (2026-12-09 iteration 119 line below). Older note:
// 2560 vs 2631 bytes; logic complete (racing-line target: spline point, look-ahead point, lateral target, steer
// inputs unk34/unkc8/unkd4). Differences: stack layout of the Vec3 locals (vel/fwd/vel2 at +0xb0/+0xa4/+0x88 in the
// original), the original copies only x and z into dir2 and keeps dir.y/dir2.y in the length sums (the build folds the
// zero stores away), and keeps the look-ahead sums in memory instead of the FPU stack.
// Tried 2026-10-30 night: ~50 variants; CopyXZ for dir2 (tail-merges the three operator- calls like the original), volatile k (separate k1) gave 372->319; original keeps phase/k1/acc/dir2 spill slots above pts and car above fwd (frame 0xe8 vs 0xf0) and no declaration order/volatile combination reproduced that layout.
// Tried 2026-11-01 re-pass: 13 variants making dir.y/dir2.y zero stores and the segLen/len2 y terms volatile (keeps the 3-term sums, builds 2520 vs 2631 bytes) all scored 383-415 insns differ vs 319 for the base because the shifted spill layout misaligns the rest; float sum orders (look, segLen z+x+y, len2, dots) match the original.
// 2026-11-16 r29: Sub/Eval call sites already match structurally (only the callee symbol differs); SubV/PV for dir/dir2/unk60/unkc8/unkd4 (all combos), t/len2 reorders, unk48 temps all 145-490 insns vs 144; kept sideways.z negated after the subtract (144 -> 140 insns).
// 2026-12-06 rung 10 (Sonnet, ~55 compiles): 2600 -> 2608 bytes (orig 2631), differing bytes 2113 -> 1631: the blend `m` is now computed in the if arm with the x store in each arm and the z store shared (`m = unk80` in the else), the original's tail-merged shape (the 31-byte shortfall was mostly this); `sideways.x/z = unk48.x/z` copies then `-=` pos (aligns the frame slots with the original: car/pts/vel2 offsets now agree). Not fixed: original keeps sl on the FPU with two dead `fld st(0)` copies and stores t then reloads (all-float/double split/order variants tried, 8 forms), stores f1 after the Eval arg pushes, loads unk80 before lateral.x in the else arm (operand order is canonicalised), copies only unk48.z into sideways (a `float sx` local for the x difference breaks the frame alignment; reusing inv/len1/t/u too), k1 in ecx not ebx (non-volatile/index+1/k+1 forms are far worse), statement order of f1/len2/spline stores (6 permutations, current best).
// 2026-12-08 steering cleanup: removed `int* pk = &k` + volatile k1 read (k1 gone, next = At(k + 1)), the volatile .y reads in the dir/dir2 squared lengths and the u34 dot; plain code 2608 -> 2572 bytes, 1631 -> 1777 differing bytes (the steering bought ~146 bytes and 36 of size). Tried: single-expression sums, x,z,y order, k1 = index + 1 / declared earlier, AiLenSq/AiDot helpers (1781): no change. Follow-up (~25 compiles): the volatile .y reads only mattered because VC6 folds y*y once it has seen dir.y = 0 (the original keeps all three products); AiVec3 with converting ctor/operator= and a LenSq() member (1780), dir.y/dir2.y zeros read from DAT_004e134c (1825-1856, worse), k1 declared after acc (1779) all fail to defeat the fold; dropping the dir.y = 0 stores gives 1742 but changes behaviour, so not kept.
// 2026-12-08 (ScenePoint lever, Sonnet, ~55 compiles): dir/dir2/vel/fwd/vel2/sideways and the unk60/unkc8/unkd4 differences now go through ScenePoint::operator- (0x414330): call targets match the original except one extra call in the loop switch (the original tail-merges all three dir2 calls, ours merges two) and SplineCoefficients::Eval vs PathSpline::Eval (symbol only); `index` is advanced in the loop instead of a copy `k` (insdiff --norm 553 -> 340 lines, 2572 -> 2580 bytes, differing bytes 1777 -> 1847); unkc8 reads player->car->body like unkd4. Tried without gain: Step/StepXZ forceinline helpers (13 calls, +40..70 bytes), u0/u1 pointer locals for the shared lea (no CSE into ebx), switch case orders/default/y zeros inside cases, k1 variable forms (k1 = k+1, k1++, early/late; 800+ lines or no change), DAT_004e134c for sideways.y/unk48.y/unkc8.y/unkd4.y (+16..32 bytes, same lines), ScenePoint for lateral/sideways/vel/fwd/vel2 (identical output). Left: loop dir2 tail merge, shared `lea ebx` CSE of the seg pointer, the 3-term y sums for segLen/len2/u34 (VC6 folds y*y), original keeps k1 in memory.
// 2026-12-09 (Opus, from 0x49e3d0): `sideways.y = inv2 * sideways.y` keeps the sideways.y*forward.y term (a component scaled after its zero store is folded only after constant propagation, so it is stored as 0 but not known as 0): 2580 -> 2596 bytes, 1855 -> 1847 differing, insdiff 247 -> 245. The dir/dir2 y*y terms after the loop are a different case (no scale between the zero and the use; not solved).
// 2026-12-09 (iteration 119, rung 3b, Sonnet, ~68 compiles): 2596 -> 2612 bytes (orig 2631), differing 1847 -> 1309, insdiff --norm 245 -> 100 lines. Register-candidate lever: the original keeps `index` (and path, phase, k1, acc) in memory with ebx free, so the `&seg->unk28[n]` lea is CSE'd into ebx in both dir/dir2 switches and the loop (the single dir2 tail merge and 19+ bytes of size gap); ours gave ebx to `index`. At(owner->unk1a7c) / At(owner->unk1a7c + 1) read the member instead of a local (as 0x49e3d0 does) and `int index = owner->unk1a7c` is a second read right before `phase` (the original stores index there, after the car loads): index is no longer a register candidate. `int k1 = index + 1` after the dir.y/dir2.y zero stores (the original stores k1 after them). Tried without gain: seg2 = At(k1 + 1) (path takes ebx, 2616/554), dir2 declared before pts/at the top (slot layout does not follow declaration order; frame 0xe0 vs 0xe8, dir2 after acc instead of before pts), chained dir2.y = dir.y = 0, AiVec3 dir/dir2 with LengthXZY(), pointer/reference reads of dir for the sums, vel2 assignment permutations (5), look declared before vel/vel2/body, lateral/sideways double temps (lx/lz/sz, 6 forms), unk80/unk11c operand swaps (canonicalised), the unk48->sideways copy forms (z int copy, x = unk48.x - pos.x: 2596/113), t as `double over`/two-step (b: 1284 bytes, 2620, one dead copy instead of the original's two). Leads: (1) the y*y terms of sl and len2 (original keeps all three products; ours folds them once dir.y = 0 is stored): `*(int*)&dir.y = 0` keeps them (2608 bytes) but VC6 then shares one `xor ecx,ecx` for the int zeros (original: separate immediates) and the frame/order gets worse (1668 bytes, 462 lines), so it is not kept; (2) the else arm of u: `double segLenD = segLen; u2 = (u - 1.0f) * segLenD` reproduces the original's `fld segLen; fxch; fsub 1.0; fmul st,st(1); fxch; fstp st(0)` (insdiff 100 -> 86, 2620 bytes, 1323) but is a steering duplicate, so not kept; (3) frame: original dir2 sits right after index (before pts) and the frame is 8 bytes larger.
// 2026-12-13 (iteration 137, rung 3b, ~8 compiles): unchanged 2612 / 1309 / insdiff --norm 100. Tried without gain: dir/dir2 declaration order, index/phase order, spare 8-byte locals before pts or after w (dropped as unused, no frame change), sl as one expression x,z,y (179 insns raw, same bytes), seg2 = At(index + 2) moved after segLen (2620 bytes, worse). Left: unchanged leads (y*y terms of sl/len2 folded, frame 8 bytes, k1 in memory).
// 2026-12-14 (iteration 146, rung 3b, ~35 compiles): vel2 = struct copy of body->velocity (`*(Vec3*)&body->vel`, int moves like the original), fwd kept as x,z,y member stores (a struct copy of fwd is worse: x,y,z order): insdiff --norm 100 -> 94, differing 1309 -> 1287, size 2612 unchanged; everything before the sl sum now matches. Tried without gain: vel2/fwd/vel ctor forms (2576-2604 bytes, 227+ lines), do-while loop shape (identical), unkd4 = AsSlot(operator- result) Vec3Slot struct assign (89 lines but 2608 bytes, 1289 differing, extra lea base for the stores; unkc8/unk60 the same way worse), sl as float segLen only (101), sideways = unk48 struct copies (102-108), lateral store order, unk48.y late, unk28/seg2/k1 placement, spline t store order (no change). Left: y*y terms of sl/len2 (the same fold also keeps dir2 below pts/w in the frame), sl dups before t.
// Merge review 2026-12-14 (iteration 146): `Vec3 vel2 = *(Vec3*)&body->vel;` kept as the file's existing float[3]-as-Vec3 view idiom (26 such casts here); the clean fix is typing CarBody::velocity as a 3-float struct in the shared headers (about 30 uses, not done).
// 2026-12-14 (iteration 146, rung 3b, ~35 compiles): vel2 = struct copy of body->velocity (`*(Vec3*)body->velocity`, int moves like the original), fwd kept as x,z,y member stores (a struct copy of fwd is worse: x,y,z order): insdiff --norm 100 -> 94, differing 1309 -> 1287, size 2612 unchanged; everything before the sl sum now matches. Tried without gain: vel2/fwd/vel ctor forms (2576-2604 bytes, 227+ lines), do-while loop shape (identical), unkd4 = AsSlot(operator- result) Vec3Slot struct assign (89 lines but 2608 bytes, 1289 differing, extra lea base for the stores; unkc8/unk60 the same way worse), sl as float segLen only (101), sideways = unk48 struct copies (102-108), lateral store order, unk48.y late, unk28/seg2/k1 placement, spline t store order (no change). Left: y*y terms of sl/len2 (the same fold also keeps dir2 below pts/w in the frame), sl dups before t.
// Merge review 2026-12-14 (iteration 146): `Vec3 vel2 = *(Vec3*)body->velocity;` kept as the file's existing float[3]-as-Vec3 view idiom (26 such casts here); the clean fix is typing CarBody::velocity as a 3-float struct in the shared headers (about 30 uses, not done).
// 2026-12-14 (iteration 179): the two lines above refer to the CarBody `velocity` float[3] used through casts; since the single CarBody definition (include/unk_41b9e0.h) the member is typed (`vel`), the code was edited accordingly.
// 2026-12-14 (iteration 155, rung 3b, ~34 compiles): u2 as one expression `(u - 1.0f) * segLen * f2` (same association): 2612 -> 2616 bytes (orig 2631), insdiff --norm 94 -> 92, differing 1287 -> 1319 (the 4-byte shift moves later code; the else arm now only differs in scheduling). Tried without gain: the join fold of the y*y terms is the whole size gap (-10 bytes each in sl and len2): it only breaks when ONE path stores y as an int (`*(int*)&dir.y = 0` in the loop alone keeps both sums, insdiff 99, but VC6 shares one `xor ecx,ecx` for the two int zeros where the original has immediates; volatile float, float*, forceinline ZeroY, zeros placed after acc/ls0, no zero on either path: all fold or worse); CopyXZ for the pre-loop dir2 (identical), lateral.z via double (identical), else-arm unk48.x operand orders/`m = unk80` first/pointer read (canonicalised or 123 lines), SetV in x,z,y order for unkc8 (identical), sideways.x = unk48.x - pos.x with z copied (2604/104: z stays on the FPU via fst, original int-copies it), `double segLen` (QWORD spill, 1881), (u-1)*(segLen*f2) (2620/1292/92, re-association), 1-3 initialised unused locals (lever s: no effect). Left: y*y terms, t dups (`fld st(0); fld st(1)`, fstp+fld before the compare), lateral.z fst vs fstp+fld, sideways z int copy, unkc8 store order x,z,y.
// 2026-12-14 merge review: kept the one-expression u2 (same association as the two statements): size 2612 -> 2616 toward 2631, insdiff 94 -> 92; differing bytes 1287 -> 1319 only from the 4-byte shift. The loop-only int pun on dir.y/dir2.y (y*y terms back) is steering and was not kept.
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at the lateral/sideways lengths (963, 982) kept (1319 -> 1318); at 880/931 neutral; in the shared AiVec3 helpers 49e3d0 gets worse (1526 -> 2332).
// 2026-12-18 (iteration 271): named UpdateLookAheadTarget (previous line `float AIDriver::FUN_0049d970()`: commit da8e196). Evidence: ComputeSteer
// 0x49c100 calls it between UpdatePathTarget and ProportionalSteer (0x49d950), which steers by (unk110 - steerOffset); it walks the
// path pieces from the current one (phase unkc0) until their summed length reaches look = forward speed * 1.43 + 1 (at least 5, at
// most 36 while unk170), stores that segment (unk17c: FUN_0049d060 brakes when its curve value unk14 exceeds 70), evaluates the
// racing line there (unk140) and 1.25 further (unk14c), offsets the target sideways by the path width (unk48) and sets steerOffset
// to the heading's component along the unit perpendicular of (target - car). Its float result (0) is discarded.
// 2026-12-18 (iteration 271, ~35 compiles): 2616 bytes, 1318 -> 1312 differing, raw insdiff 348 -> 340 -/+ lines. Kept: the PathSpline view
// of unk134 retired (a typed `Vec3Slot* spline = &unk134` with Vec3Slot::Spline: identical bytes; through the member directly 2632 B / 1321, the
// original keeps &unk134 in ebp for the stores and the calls); no-op casts dropped (`*(float*)&seg->a->offset` etc. on float members, 8 lines;
// previous text: commit da8e196); vel2's length written out (`sqrt(x*x + y*y + z*z)` gives the original's z, y, x loads, the inline
// Vec3::Length x, z, y; 1318 -> 1312; the other five term orders 1316-1318, SquaredLength 1318). Probe: 1-7 and 9 typedefs before the function
// (symbol count): no change at all, so the remaining hunks are not a symbol-count tie. Finding: the frame differs only by dir2's place (the
// original puts its 12 bytes before pts, ours after acc: pts / w / acc 12 bytes lower); dir2 (and dir) gain weight in the original from the
// unfolded y*y reads of sl / len2, so the y*y fold is the one cause of both the size gap and the frame shift. Note: the original's last dir.y
// zero store and the sl read are separated by the At(index + 2) call; an address-taken dir would be reloaded there (not found in source).
// 2026-12-19 (iteration 276, ~25 compiles): no kept change (2616 B, 1312 differing). Finding: the original's loop is not the inverted
// while VC6 makes of ours: its bottom test `jne 0x49dc54` jumps back to the header test (fld acc; fcomp look; je exit), which the pre-loop
// path also falls into; ours jumps past it to the body (0x49dc67). So in the original the header test is a real loop header joined by
// the back edge, and the post-loop block is reached from it: with constant propagation that does not iterate over the back edge, dir.y /
// dir2.y are unknown there, which would keep the y*y terms of sl / len2 (ours: exits only from the pre-loop test and the bottom, both
// after a zero store). Every loop spelling tried is threaded to the body the same way (identical bytes): `for (;;) { if (!(acc < look))
// break; ...}`, an extra `if (acc >= look) break;` at the bottom, `if (acc < look) continue; break;`, a label + `if (acc < look) goto`.
// Also identical (y*y still folded): `dir[1]` (Vec3::operator[]) for the zero stores and the sl / len2 reads, `dir2.y = dir.y` in the
// loop, a Vec3Slot view of dir for the sl read, dir / dir2 as Vec3Slot with whole-struct copies (probe; the y terms stay folded, only the
// frame moves), 40 / 200 extra float locals before dir (probe: not a candidate-count limit). `#pragma optimize("g", off)`: 4626 B (no).
// `(segLen - (acc - look)) / sl` (1283 / 342) reads the rounded segLen back from memory: a different computation, not kept. The int pun
// on dir.y in the loop alone keeps both sums but shares an `xor ecx,ecx` with dir2.y's zero (original: immediates).
// Also tried: the bottom test on the value of the assignment, `if ((acc += len) >= look) break;` (in the while and in `for (;;)`
// with a header `if (acc >= look) break;`): VC6 keeps that test AND adds its own copy of the header test jumping to the body (2628 B,
// 1543 / 654), y*y still folded; a volatile read of acc in the while condition: identical (the copy at the bottom compares the x87 value).
// 2026-12-20 (iteration 281, ~45 compiles): 1312 -> 406 differing, raw insdiff -/+ lines 340 -> 64; match.py's built size 2616 ->
// 2656 counts the switch table: the code up to `ret` is 2597 -> 2638 B (original 2631). The first 560 instructions are now the
// original's; EH: states 3 / 8 at the original's frame offsets (left: a hint on the never-referenced `unused` Vec3Slot, no bytes).
// (1) Loop: a bool-valued header (`while ((bool)(acc < look))`) is not rotated by VC6 (a plain relational header is copied to the
// bottom and the back edge threaded into the body, as every spelling of iteration 276 was), and the bottom's own `if (acc >= look)
// break;` becomes the original's `fst acc; fcomp look; jne header` (1312 -> 1251, raw 340 -> 114). Without the bottom break the bool
// header gives `fstp acc; jmp header` (1647); the bottom break with a plain header gives three tests (iteration 276). With the post-loop
// block reached from the real header, the y*y terms of the length sums are kept and dir2 takes the original's slot (0x2c): the
// iteration 271 / 276 diagnosis confirmed. Identical bytes: `(acc < look) != 0`, `acc < look ? true : false`, an inline `bool
// Short(float, float)`; not it: `while (look > acc)` (rotated, 1331), `while (!(acc >= look))` + bottom break (rotated, 1312), a `bool
// more` flag (1285 / 345), `for (; acc < look; acc += ..)` (rotated), `do { if (!(acc < look)) break; ... } while (acc < look)`
// (rotated), the same do-while with the bottom test on `(acc += ..) < look` (1543: VC6 adds its own header copy). The `(bool)` is a
// stand-in: the original's header was some non-plain condition (its spelling is unknown); flagged for review. (2) Behaviour fix: u2's
// product parenthesised (VC6 had re-associated it). (3) The piece length as LenZXY(dir) at each use (t, f1, u2: one CSE, the original's
// x87 copies and segLen slot; 1250 -> 422, raw 115 -> 78), LenZXY for dir2 / lateral / sideways too (the original's z, x, y order at
// all four; it also restores m's operand order). (4) sideways through CopyXZ / SubXZ (Vec3Slot forms): the original's z int copy,
// x from the member and the &position pointer (422 -> 406, raw 78 -> 64; CopyXZ alone 65). Tried, no gain: `(segLen * (u - 1.0f)) *
// f2` / `f2 * ((u - 1.0f) * segLen)` (1250), unparenthesised `segLen * (u - 1.0f) * f2` (re-associated, 1251); `unk11c * pathWidth`
// (canonicalised); sl as float (1288; float sl + segLen = sl: 1287), `float segLen = sqrt; double sl = segLen` (identical), `double
// over = acc - look` (1259: one copy, the original has two), an inline Fraction(double, double) for t (identical: parameters are
// propagated), a double-returning LenZXY with segLen kept (556 / 100: the copies right, not the u2 arm), the double LenZXY with no
// segLen (1876: the CSE spills as a QWORD, frame shifts); sideways = unk48 struct copy (958 / 155 lines), sideways.x = unk48.x - pos.x
// with z copied first (134 lines), `const Vec3& pos` for the subtracts (369 / 82 lines), SubXZ alone (82 lines); lateral through a
// PerpXZ(d, s) helper (444 / 78), `lateral.y = 0` first (identical), z before x (448 / 102). Left: lateral.z kept by `fst` and squared
// against its memory copy in the original (ours fstp + fld: the +7 bytes), the u2 arm's fxch / fstp st(0) after the f2 multiply,
// pathWidth * lateral.x load order in the else arm, unkc8 / unkd4 copy registers, the epilogue's `pop edi` placement.
// 2026-12-20 (iteration 283, ~20 compiles): 2656 / 406 -> 2648 / 84 differing (match.py size now the original's; code to `ret` 2631 B),
// raw insdiff -/+ lines 64 -> 52; x87check 0 differing events. Kept: `lateral.y = 0; unk48.y = 0;` before lateral.x / z: the lateral.z
// store then directly precedes its read in LenZXY and VC6 keeps it (`fst; fmul [z]`, the original's; the +7 bytes and the u2-arm shift).
// unk48.y moved alone (before lateral.x) is not it (450). Tried, no gain: `lateral.x * pathWidth` / `m = pathWidth` first in the else arm
// (canonicalised / 313), u2 as two statements `u2 = (u - 1) * len; u2 *= f2` and `f2 * (...)` (identical), a SetPowers(spline, t) helper
// for the arms (535), SetXZY / a temp Vec3 / SubV for unkc8 (84 / 314 / 128), `unkd4 = ...` through Vec3::operator= (identical),
// `return DAT_004e134c` (2197: the global is CSE'd from the t test), 1-8 typedefs before the function (identical: no symbol-count tie).
// Left: the u2 arm pops the length copy after the f2 multiply (original before it), `pathWidth * lateral.x` loads lateral.x first
// (the original pathWidth; UpdatePredictedTarget has the same else-arm hunk), the unkc8 / unkd4 address chain is a register rotation
// (car eax -> ecx, body ecx -> edx, temp edx -> eax; UpdatePredictedTarget's identical SetV lines match), the epilogue fld placement.
// 2026-12-21 (iteration 284, AI vector types): 2648 / 84 unchanged (bytes and relocation targets identical) with sideways / lateral /
// unused as Vec3 (were Vec3Slot), the members' casts retired, dir / dir2 spelled Vec3 and the Vec3Slot overloads of LenZXY / CopyXZ gone.
// 2026-12-21 (iteration 285, ~25 compiles): 2648 / 84 unchanged (raw insdiff 52), nothing kept. u2 arm (pop of the length copy after
// the f2 multiply): `(LenZXY(dir) * (u - 1.0f)) * f2`, `f2 * (...)`, `(float)((u - 1.0f) * LenZXY(dir)) * f2`, a float or double `len`
// local in the arm: identical (double len 88); `(double)LenZXY(dir)` in the product 2640 B / 554, cast back to float 2652 / 553 (the
// arm's pop moves to the original's place but adds `fld st(1); fmulp` and flips the if arm's pathWidth * unk11c order: the operand
// tie-break is count-sensitive here); the f2 quotient inline (a different association, 265). Else arm (`pathWidth * lateral.x` loads
// lateral.x): `unk140.x + pathWidth * lateral.x`, `lateral.x *= inv` normalise: identical; `m = pathWidth` first 2644 / 327; 1 unused
// initialised int (probe, lever s): identical, 2-3: 2656 / 407; `(&pathOffset)[1]` probe: identical (folded to the same tree). unkc8 /
// unkd4 (the original stores the first copy x, z, y and rotates eax / ecx / edx the other way): `unkc8 = ...` and both through Vec3's
// operator=: identical (not kept: operator= is a header lead to retire). Epilogue fld: pts / w and the body in an inner block ending
// before `return 0.0f` (probe): identical. Left as before: the four hunks.
// 2026-12-22 (iteration 298, ~45 compiles, operand-order rule of NOTES iterations 293 / 295): 2648 / 84 unchanged, nothing kept.
// Else arm (`pathWidth * lateral.x` loads lateral.x; the original pathWidth): the rule ranks the frame leaf lateral.x above the
// this-leaf pathWidth, so the original read pathWidth THERE through an inline function: probe `WidthOf(this) * lateral.x` with a
// file-local `inline float WidthOf(const AIDriver* d) { return d->pathWidth; }` gives the original's `fld [esi+0x80]; fmul
// lateral.x` (84 -> 77, raw 52 -> 48), the m reload unchanged. Not kept: a one-use helper for one arm is steering (no exact
// result); all three reads through it 2644 / 374 (m becomes register-held); lateral[0] everywhere (inline-only lateral.x ranks
// higher still: 2644 / 408); `(m = pathWidth) * lateral.x` (f-form, m held: 2632 / 325). Header lead: an inline accessor of
// pathWidth on AIDriver (UpdatePredictedTarget's else arm has the same pathWidth-first adds). If arm `pathWidth * unk11c`: a tie
// on redundant float parentheses (NOTES 297): + 0 / 1 pairs (look line, f1 line, lateral.x scale) right, + 2 / 3 flip (period 4
// at f1: 1..7 pairs = 77 81 81 77 77 81 81). u2 arm pop: 7 spellings (two statements, `*=`, f2 first, float temp, len first,
// predeclared u2, double L) identical or worse, and paren pairs at look / t / f1 / ls0 / LenZXY (window lever) never move it.
// unkc8 / unkd4 registers: one eax / ecx / edx round-robin chain (the call's copy registers follow the last register handed
// out before it); pairs in the tail block (unk48.z line 1..8, inv2, u34, lateral.z) move only the last block's schedule (the
// epilogue fld lands at the original's place with 1 or 7 pairs), never the chain. Left: the four hunks.
// 2026-12-22 (iteration 299, header accessor, not kept): `float PathWidth() const { return pathWidth; }` on AIDriver at every read of
// the file (3 here, 3 in UpdatePredictedTarget): 84 -> 374 (2644 B): an inline-only read is loaded at the head of its block, so
// the if arm's `PathWidth() * unk11c` read is hoisted above the `je` with the else arm's and m is register-held (no reload after
// the unk48.x store). Per read: if arm direct + else arm through it = 77 (the m read either way); if arm through it alone 357.
// Blend spellings in the arm (operand swaps, parentheses: all 374). `const float& PathWidth()`: identical to direct (84). A
// two-use member `BlendedWidth()` for the (1 - unk11c) * unk88 + pathWidth * unk11c of both functions + PathWidth() at the else
// reads: 77 here (the original's else arm; the blend reads stay in order), but UpdatePredictedTarget 1330 -> 1357 at best (its
// note), so not kept. A setter for the writes: 77 / 1547. Left: the u2 pop, the unkc8 / unkd4 register chain, the epilogue fld.
// 2026-12-22 (iteration 304, scheduler rules): 27 -> 18 differing, natural code; the epilogue hunk is gone. VC6 schedules windows of 81 instructions, x87
// copies without code included. The original's last window ends at `mov fs:0`, so the block before it holds no such copy: the length without
// the y term (-1) and the dot as one expression (-2). The dot then needs sideways.y numbered after x / z: y = 0 after the rotation.
// Left: the u2 pop, and `pathWidth * lateral.x` (operand sort: pathWidth, key 18007, sorts second; key of lateral.x not read).
float AIDriver::UpdateLookAheadTarget()
{
    // 2026-12-21 (iteration 284): the three locals are Vec3 (empty ctor / dtor: the same EH states). Previous line (commit f1e7bcc):
    // `Vec3Slot sideways;` / `Vec3Slot lateral;` / `Vec3Slot unused;`.
    Vec3 sideways;
    Vec3 lateral;
    Vec3 unused;
    unk14c.y = 0;
    unk140.y = 0;
    Vec2 pts[5];
    float w[4];
    segmentPos = 0;
    Player* owner = player;
    Car* car = owner->car;
    AiPath* path = owner->GetAiPath();
    AiSegment* seg = path->At(owner->segmentIndex);
    AiSegment* next = path->At(owner->segmentIndex + 1);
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
    if ((float)sqrt(vel2.x * vel2.x + vel2.y * vel2.y + vel2.z * vel2.z) > DAT_004e134c) {
        look = (vel2.y * fwd.y + vel2.z * fwd.z + vel2.x * fwd.x) * DAT_00500d00 + DAT_004e1348;
        if (look < DAT_004e1700) {
            look = 5.0f;
        }
    }
    if (unk170 != 0) {
        if (look > DAT_004e27c0) {
            look = 36.0f;
        }
    }
    int index = owner->segmentIndex;
    int phase = unkc0;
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
        dir = seg->control[0] - seg->a->position;
        dir2 = seg->control[1] - seg->control[0];
        break;
    case 1:
        dir = seg->control[1] - seg->control[0];
        dir2 = seg->b->position - seg->control[1];
        break;
    case 2:
        dir = seg->b->position - seg->control[1];
        dir2 = next->control[0] - seg->b->position;
        break;
    }
    dir.y = 0;
    dir2.y = 0;
    int k1 = index + 1;
    double ls0 = sqrt(dir.x * dir.x + dir.z * dir.z);
    float acc = (DAT_004e1348 - (float)unkc4) * ls0;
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
            dir = seg->control[0] - seg->a->position;
            CopyXZ(dir2, seg->control[1] - seg->control[0]);
            break;
        case 1:
            dir = seg->control[1] - seg->control[0];
            CopyXZ(dir2, seg->b->position - seg->control[1]);
            break;
        case 2:
            dir = seg->b->position - seg->control[1];
            CopyXZ(dir2, next->control[0] - seg->b->position);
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
    if (t == DAT_004e134c) {
        t = 0.0f;
    }
    switch (phase) {
    case 0:
        // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit
        // f1e7bcc): `pts[0].x = seg->a->x; pts[0].y = seg->a->z;`, `pts[3].x = seg->b->x; pts[3].y = seg->b->z;`, `pts[2].x = seg->b->x;
        // pts[2].y = seg->b->z;`, `pts[1].x = seg->b->x; pts[1].y = seg->b->z;`, `pts[4].x = next->b->x; pts[4].y = next->b->z;`, `pts[0].x
        // = seg->b->x; pts[0].y = seg->b->z;`, `pts[3].x = next->b->x; pts[3].y = next->b->z;`.
        pts[0].x = seg->a->position.x; pts[0].y = seg->a->position.z;
        pts[1].x = seg->control[0].x; pts[1].y = seg->control[0].z;
        pts[2].x = seg->control[1].x; pts[2].y = seg->control[1].z;
        pts[3].x = seg->b->position.x; pts[3].y = seg->b->position.z;
        pts[4].x = next->control[0].x; pts[4].y = next->control[0].z;
        w[0] = seg->a->offset; w[1] = seg->offsetControl0;
        w[2] = seg->offsetControl1; w[3] = seg->b->offset;
        break;
    case 1:
        pts[0].x = seg->control[0].x; pts[0].y = seg->control[0].z;
        pts[1].x = seg->control[1].x; pts[1].y = seg->control[1].z;
        pts[2].x = seg->b->position.x; pts[2].y = seg->b->position.z;
        pts[3].x = next->control[0].x; pts[3].y = next->control[0].z;
        pts[4].x = next->control[1].x; pts[4].y = next->control[1].z;
        w[0] = seg->offsetControl0; w[1] = seg->offsetControl1;
        w[2] = seg->b->offset; w[3] = next->offsetControl0;
        break;
    case 2:
        pts[0].x = seg->control[1].x; pts[0].y = seg->control[1].z;
        pts[1].x = seg->b->position.x; pts[1].y = seg->b->position.z;
        pts[2].x = next->control[0].x; pts[2].y = next->control[0].z;
        pts[3].x = next->control[1].x; pts[3].y = next->control[1].z;
        pts[4].x = next->b->position.x; pts[4].y = next->b->position.z;
        w[0] = seg->offsetControl1; w[1] = seg->b->offset;
        w[2] = next->offsetControl0; w[3] = next->offsetControl1;
        break;
    case 3:
        pts[0].x = seg->b->position.x; pts[0].y = seg->b->position.z;
        pts[1].x = next->control[0].x; pts[1].y = next->control[0].z;
        pts[2].x = next->control[1].x; pts[2].y = next->control[1].z;
        pts[3].x = next->b->position.x; pts[3].y = next->b->position.z;
        pts[4].x = seg2->control[0].x; pts[4].y = seg2->control[0].z;
        w[0] = seg->b->offset; w[1] = next->offsetControl0;
        w[2] = next->offsetControl1; w[3] = next->b->offset;
        break;
    }
    // 2026-12-20 (iteration 281): LenZXY. Previous lines (commit 6c4453f): `float f1 = (float)(DAT_00500cfc / sl);`,
    // `float l2q = dir2.z * dir2.z; l2q = dir2.x * dir2.x + l2q; l2q = dir2.y * dir2.y + l2q;`, `float len2 = (float)sqrt(l2q);`.
    float f1 = DAT_00500cfc / LenZXY(dir);
    float len2 = LenZXY(dir2);
    float f2 = DAT_00500cfc / len2;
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
    unk134.x = t;
    Vec3Slot* spline = &unk134;        // the original keeps &unk134 in a register for the stores and the Spline calls
    spline->y = t * t;
    spline->z = t * t * t;
    pathWidth = spline->Spline(w[0], w[1], w[2], w[3]);
    unk140.x = spline->Spline(pts[0].x, pts[1].x, pts[2].x, pts[3].x);
    unk140.z = spline->Spline(pts[0].y, pts[1].y, pts[2].y, pts[3].y);
    float u = t + f1;
    if (u <= 1.0f) {
        spline->x = u;
        spline->y = u * u;
        spline->z = u * u * u;
        unk14c.x = spline->Spline(pts[0].x, pts[1].x, pts[2].x, pts[3].x);
        unk14c.z = spline->Spline(pts[0].y, pts[1].y, pts[2].y, pts[3].y);
    } else {
        // 2026-12-20 (iteration 281): behaviour fix: VC6 re-associated the unparenthesised product to ((u - 1) * f2) * segLen (hidden
        // by the masked tools: the slots of segLen / f2 swap with it); the original multiplies ((u - 1) * length) * f2 (x87check
        // --sym --resolve --locals: 0 differing events); the length is LenZXY(dir) (the helper's note). Previous line
        // `float u2 = (u - 1.0f) * segLen * f2;`: commit 6c4453f.
        float u2 = ((u - 1.0f) * LenZXY(dir)) * f2;
        spline->x = u2;
        spline->y = u2 * u2;
        spline->z = u2 * u2 * u2;
        unk14c.x = spline->Spline(pts[1].x, pts[2].x, pts[3].x, pts[4].x);
        unk14c.z = spline->Spline(pts[1].y, pts[2].y, pts[3].y, pts[4].y);
    }
    unk24 = seg->a->width;
    unkec = seg->unk14;
    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unk60,
    // *(ScenePoint*)&unk14c - *(ScenePoint*)&unk140);`.
    SetV(unk60, unk14c - unk140);
    // perpendicular of the path direction, normalised in the plane
    // 2026-12-20 (iteration 283): the two y zeros written before lateral.x / z, so the lateral.z store is followed directly by its read
    // in the length: VC6 then keeps the value (`fst lateral.z; fmul lateral.z`, the original's) where it stored and reloaded it (fstp +
    // fld, the +7 bytes). Previous order (commit 6fad110): `lateral.x = unk60.z;`, `lateral.z = -unk60.x;`, `lateral.y = 0;`, `unk48.y = 0;`.
    lateral.y = 0;
    unk48.y = 0;
    lateral.x = unk60.z;
    lateral.z = -unk60.x;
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
    if (unk114 != 0) {
        m = (1.0f - unk11c) * unk88 + pathWidth * unk11c;
        unk48.x = m * lateral.x + unk140.x;
    } else {
        unk48.x = pathWidth * lateral.x + unk140.x;
        m = pathWidth;
    }
    unk48.z = m * lateral.z + unk140.z;
    // 2026-12-20 (iteration 281): through CopyXZ / SubXZ (the helpers' note). Previous lines (commit 6c4453f): `sideways.x = unk48.x;`,
    // `sideways.z = unk48.z;`, `sideways.x -= car->body->position.x;`, `sideways.z -= car->body->position.z;`.
    CopyXZ(sideways, unk48);
    SubXZ(sideways, car->body->position);
    float sx = sideways.x; sideways.x = sideways.z; sideways.z = -sx;
    sideways.y = 0; // 2026-12-22 (iteration 304): after the rotation (it was before the copy: commit f290d75b)
#if 0 // 2026-12-17 (iteration 256, math-level sweep): sqrtf at the two lateral/sideways lengths 1319 -> 1318 differing. Old line:
    float inv2 = 1.0f / (float)sqrt(sideways.z * sideways.z + sideways.x * sideways.x);
#endif
    // 2026-12-20 (iteration 281): LenZXY. Previous line `float inv2 = 1.0f / sqrtf(sideways.z * sideways.z + sideways.x * sideways.x);`
    // (commit 6c4453f).
    float inv2 = 1.0f / LenXZ(sideways);
    sideways.x = inv2 * sideways.x;
    sideways.y = inv2 * sideways.y;
    sideways.z = inv2 * sideways.z;
    // 2026-12-22 (iteration 304): one expression. Previous lines: commit f290d75b
    steerOffset = sideways.y * forward.y + sideways.z * forward.z + sideways.x * forward.x;
    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unkc8,
    // *(ScenePoint*)&unk3c - player->car->body->position);` / `unkc8.y = 0;` / `SetV(unkd4, *(ScenePoint*)&unk140 -
    // player->car->body->position);`.
    SetV(unkc8, unk3c - PlayerCar(player)->body->position);
    unkc8.y = 0;
    SetV(unkd4, unk140 - PlayerCar(player)->body->position);
    unkd4.y = 0;
    return 0.0f;
}


extern float DAT_00500d08;

__forceinline static void Copy(Vec3& d, const Vec3& s) { d.x = s.x; d.y = s.y; d.z = s.z; }

// ScenePoint (the original's vector class) with the AI code's own length helpers. As members (through `this`) they
// let VC6 keep y/z on the x87 stack when a call is CSE'd, as the original does; free helpers do not. The assignment
// from ScenePoint lets operator- results and members be assigned (the derived class hides the base operator=).
// 2026-12-21 (iteration 284): spelled Vec3 (ScenePoint is its typedef). Previous line (commit f1e7bcc): `struct AiVec3 : ScenePoint {` /
// `AiVec3& operator=(const ScenePoint& o) { ScenePoint::operator=(o); return *this; }`.
struct AiVec3 : Vec3 {
    AiVec3& operator=(const Vec3& o) { Vec3::operator=(o); return *this; }
    float LengthXZY() const { return (float)sqrt(x * x + z * z + y * y); } // Length() in this code's term order
    // 2026-12-20 (iteration 279): n's length (the t /= n... divisors of UpdatePredictedTarget) is (x + z) + y in the original, but
    // VC6 re-associates LengthXZY there to (z + y) + x; the parenthesised copy keeps it (parentheses in LengthXZY itself break the
    // v0 / v1 / v2 sites, whose original association is the re-associated one: compared per fsqrt chain).
    float LengthXZYGrouped() const { return (float)sqrt((x * x + z * z) + y * y); }
    float LengthXZ() const { return (float)sqrt(x * x + z * z); }        // horizontal length
    // 2026-12-22 (iteration 291): the vector scale (the inline `operator*=(float)` of the original's other vector classes: ColVec,
    // stage.h, unk_46d830.h), used by UpdatePredictedTarget's speed cap.
#if 0 // 2026-12-22 (iteration 294): no user left (the cap is the PhysicsStep spelling). Old line (commit c36370d):
    void operator*=(float k) { x *= k; y *= k; z *= k; }
#endif
};

// 2026-12-22 (iteration 294): the horizontal length as statements, x * x first (the spelling of the exact sibling 0x4a0420's
// `float sq = dir.x * dir.x; sq += dir.z * dir.z;`, src/unk_49fee0.cpp); AiVec3::LengthXZ loads z * z first here, and a direct
// `sqrt(p.x * p.x + p.z * p.z)` names p.x / p.z before the cap (NOTES "Iteration 293 (VC6 x87 operand order)").
inline float HorizontalLength(const Vec3& v)
{
    float sq = v.x * v.x;
    sq += v.z * v.z;
    return (float)sqrt(sq);
}

// NONMATCHING: RALLYTROPHY 0x49e3d0
// 3680 vs 3592 bytes; logic complete (control flow, calls and constants checked against the disassembly; not tuned). Finds the AiSegment the car is on from the p 1.43 s
// ahead of it, evaluates the racing line (Catmull-Rom through the segment's nodes/corner points) at the car and 1.25
// units ahead, offsets the p sideways by the road width and derives the steering offset (unk34).
// Tried 2026-11-01 re-pass: lazy dist2 sqrt inside the && compares and 0.0f read as DAT_004e134c for v0/v1/v2/gap/unk14c .y (787->698 insns, 3502->3543 bytes vs 3592); ~30 variants (other .y sites, p.y, unk28, dist order, local pointer/declaration order) no better; still differs: original keeps player in edi/path in ebp (ours ebp/ebx) so the whole register allocation and several fst/fstp reloads of the n/v components differ.
// Pass 2026-11-13: 720 -> 594 insns differ (3545 -> 3532 bytes vs 3592): u0/u1 as #define expressions not locals (-55), body cached via CarBody* + int-copied velocity, p.y=0 in the cap branch, v0.y/v1.y literal 0.0f at two sites, t2<=1 branch order in cases 1-2. Not fixed: player/index register split (index reloaded from player->unk1a7c; orig keeps it in ebx), x87 preloads in dist0/dist1 Length.
// Pass 2026-11-16 (L1): 594 -> 564 insns differ (3532 -> 3537 bytes vs 3592): case-3 t2<=1 as the if arm with unk14c.y=0 only in the t2>1 arm (orig jumps over the store), .y zeros as immediates at v1 init/gap/unk14c, v1 init y via DAT, separate lenN/kN for the final normalisation. Ctor forms of v0/v1/v2/gap, pair flips of the other .y sites: worse.
// 2026-12-05 (math.h f-wrapper sweep): 2797 -> 2789 bytes (3537 vs 3592), 839 -> 837 insdiff lines: `sqrtf` at two of twelve sites (the 1074/1110 lengths); the other ten singles were neutral or worse.
// 2026-12-06 (rung 10, Sonnet, ~80 compiles): 3537 -> 3601 bytes (orig 3592), differing bytes 2789 -> 2307, register-normalised diff lines 1081 -> 457. Levers that worked: `v.y = 0.0f` stored AFTER v.z (the scheduler hoists the immediate; it also kills the fst CSE of z, so the original's fstp z / fld z reload appears: v0/v1/v2 init, gap), v0/v1 post-SubV y as literal 0.0f; dist0/dist1 as `double y,z` locals with `sqrt((z*z + y*y) + x*x)` (the original's fld y; fld z; fld st(0)... preloads, fstp st(2) leaving the result on the FPU); Len2D(x, double z) for the lazy dist2 compares (fld z; fld x; fmul x; fld st(1)); `double zero = DAT_004e134c` shared by v2.y and gap.y (zero kept in st(0) like the original's fld/fst); `float xx = p.x*p.x` before p.y/p.z are read (fld x scheduled before the int copies); `Car* car` after `unk28 = 0`; side: `float sx` + `double sz = -unk60.x` (squares from the FPU copies, side.z fst); `double width` (the original keeps width in st(0) for both arm stores, pop at arm end); n: `float px = n.x; n.x = n.z; double nz = -px` same shape; unk60/unkc8/unkd4 via SetV(Vec3-minus) with player->car->body re-read for each. Not fixed: the speed-cap arm (original keeps k in st(0) and pops at the merge: float/double k, local outside the if, `speed = cap/speed` all give fmul-consuming + jmp; double speed breaks the fcom), case-body nl/n copies (original copies n y/z twice, by-value PV sum 3635 bytes), v0.x/z + p operand order (compiler canonicalises), zero reused for later .y stores (3573-3593 bytes, worse).
// 2026-12-06 (merge review): the double field reads (dist0/dist1), `double zero` holder, Len2D double parameter and double sz/nz/width temps were dropped as steering for a partial gain; merged without them: 3568 bytes (orig 3592), 2789 -> 2525 differing, insdiff --norm 839 -> 781 changed lines. The agent's full version (2307 bytes, 3601) used them.
// 2026-12-08 (rung 10, Opus, ~105 compiles): 2525 -> 2258 differing (3568 -> 3537 bytes vs 3592), insdiff --norm 779 -> 733 lines, raw diff 967 -> 733; typed only. Worked: the later .y zeros read DAT_004e134c (the .rdata 0.0f; VC6 CSEs the global load and holds it in st(0) from v2.y through every case like the original's fld/fst, no holder variable needed); dist0/dist1 as repeated member calls in the conditions (`v0.LengthXZY() < v1.LengthXZY() && v0.LengthXZY() < ...`: a CSE'd inline member keeps y/z on the x87 stack, `fld y; fld z; fld st(0)...`, a named dist local or a free/static helper does not) with the original's x,z,y term order, which matches dist0 and dist1 exactly; a file-local `AiVec3 : Vec3` with LengthXZY()/LengthXZ() members for the vectors (same members added to Vec3 in unk_481390.h changed SaveGame::LoadSlot and SnowFall::SnowFall elsewhere, so they stay local); LengthXZ() for every 2D length (side and n normalise now exact: `fst side.z; fld st(1); fmul st,st(2)`), n swap as `px = n.x; n.x = n.z; n.z = -px`; AiSpline (now a Vec3Slot with an inline Set(t): unk134 goes through ebx as in the original; Spline replaces the duplicate Eval declaration); typed unk2c/unk24/unk80/unkec; case 3 `v2.y = p.y` int copy; the two volatiles removed. Hypotheses that failed: float locals/accessors/by-value PV or scalar helpers for y,z (VC6 copy-propagates plain float copies of stack memory; only conversions or member-call CSEs survive), zyx-order free Length, ScaleXZ member / CSE'd `cap / speed` / LengthXZ in the speed test (k still consumed by `fmul [p.z]` + jmp), width written twice (identical code). `double width` reproduces the original arm exactly (`fld side.x; fmul st,st(1)`, pop at the end, no tail merge) and so does a QWORD `1.0` (wrong constant), so width and k are double-held in the original. Left: speed-cap arm, width arm, case-body n copies (original fld's n.y and spills y/z to two temps in z,y order), lazy v2 compare consumes z (`fmulp`; original keeps it, `fstp st(1)`), n.y*forward.y term folded without the volatile (original reloads n.y), frame slots (n at -132 vs -124, len0/len1 above it).
// 2026-12-09 (rung 2, Opus, ~95 compiles): 3537 -> 3569 bytes (orig 3592), 2258 -> 1731 differing, gnu diff of normalised listings 587 -> 400 (insdiff --norm 683 -> 754: SequenceMatcher pairs the three near-identical arms one arm off, hunks -327,8/+326,227 and -375,224/+593,4). The n.y*forward.y fold: VC6 propagates a stored constant 0 into later reads (0*x folded away), but a component scaled after its zero store (`v.y *= k`, as the original's full-vector normalise/scale does) is folded only after propagation: the store stays `mov [v.y],0` and later reads of v.y are kept; n.y *= kN reproduces the tail, p.y *= k the cap arm's second zero store. `n = unk48` through ScenePoint::operator= (a reference read of this->unk48 is not matched to the earlier unk48.y = 0 store, so n.y - pos.y is computed as in the original); the arms' n = u0 - a etc. through ScenePoint::operator- (0x414330; restores the frame slots the copy moved); AiVec3 now derives from ScenePoint, p is a ScenePoint (operator* 0x40b0c0 / operator+ 0x419f00 as called). Tried without gain: v0/v1/v2 = n - p instead of SubV (1740), cap-arm statement orders and k*p forms (k still consumed), lenN inlined, pz swap form. Left: speed-cap/width arms (k/width kept on the FPU), case-body n copies, frame slots.
// 2026-12-09 (iteration 120, rung 3b, ~40 compiles): 3569 -> 3573 bytes (orig 3592), 1731 -> 1633 differing, insdiff --norm 754 -> 86 (the old figure was mostly SequenceMatcher pairing arms one off). Kept: the next-segment index in a named local before the cur/next shuffle (`int following = player->unk1a7c + i + 2;` then At(following): the three arms line up again, -98 bytes differing) and unk48.y = 0 written after side.y (4 bytes closer). Tried without gain: p.z/p.y order and `k` as double, repeated `p.x * (cap / speed)` (1726 differing, same arm), speed as double (+19 bytes, 2241), `double width` (3580 bytes but 1695 differing, steering), loop as for(;;) with break (2985), index forms i + 2 + unk1a7c (canonicalised), side.y = 0.0f / side stores in other orders, LengthXZ with double/float locals or z-first order (worse), n.LengthXZY() as a local / expanded sqrt in the three term orders (worse). Left: speed-cap arm keeps k on the FPU in the original (fld p.z; fmul st,st(1); pop at the merge), the x87 squares of side/n/v2 (original keeps z live, `fstp st(1)`), arm-1 n term order (ours y,z,x vs original x,z,y) and frame slots one dword off.
// Merge review 2026-12-09: the one-use `following` temp is steering (not exact) and was NOT merged; without it: 3573 bytes, 1667
// differing (was 1731), insdiff --norm 750 (the 86-line figure needs the temp: it re-pairs the three arms).
// 2026-12-14 (iteration 148, rung 3b, ~30 compiles): 3573 -> 3590 bytes (orig 3592), 1667 -> 1523 differing, insdiff --norm 750 -> 725. Kept (natural): `double width` (the original holds it on the FPU for both arm stores: -141 differing) and the unk34 dot as an accumulated sum `u34 = n.y*fy; u34 = n.z*fz + u34; u34 = n.x*fx + u34` (the file's idiom; -3 bytes, -9 lines). No gain: double inv/kN/lenN/speed/k, kN without lenN, 1-4 initialised unused locals (lever s: 3584 bytes/1729 differing, worse), swapped operand spellings in the width/else arms (canonicalised), return forms (0.0f/gap.y/v2.y), total and unk24 term orders.
// Merge review 2026-12-14 (iteration 148): kept `double width` only (the original keeps width on the FPU for both arm stores). The accumulated `float u34` for unk34 was NOT kept: a local only to swap operand order (steering while not exact).
// 2026-12-14 (iteration 159, rung 3b, ~30 compiles): no kept change (3586 of 3592, 1526 differing, insdiff --norm 736). AiSpline::SetD at the nine sp.Set sites: all 3610/2252/810, t sites only 3596/2039/759, t2 arms only 3590/1957/764, else arms only 3590/2054/802 (the original's Set stores are already the plain Set instruction sequence: fld t; fmul t; fst y; fmul t; fstp z, only the scheduling of the next call's argument loads differs, so SetD is not the original shape here). unk34 term permutations (6) are canonicalised; accumulated float u34 3590/1523/727 (steering, not kept); unk80 operand swap / const float& / accumulated store in the else arm unchanged; unk80 in a one-use local m (z line only) 1519/732 (steering). Left: the speed-cap arm (original keeps k in st(0), final fld p.z; fmul st,st(1), pop after the merge; ours fmul consumes k + jmp: +4 bytes), arm tails.
// 2026-12-18 (iteration 271): named UpdatePredictedTarget (previous line `float AIDriver::FUN_0049e3d0()`: commit da8e196). Evidence: AIDriver::Update
// 0x49c020 calls it right before FUN_0049d060 (throttle / brake), which reads the unkd4 (= unk140 - car position) and unk24 it sets;
// the point is the car's position 1.43 s ahead (DAT_00500d00) with the horizontal speed capped at 15 (DAT_00500d08), the segment is
// advanced while the next one is closer to that point (FUN_0049d720), and the racing line is evaluated at it (unk140, unk2c = the
// position along the segment) and 1.25 further (unk14c). Its float result (0) is discarded.
// 2026-12-18 (iteration 271, ~25 compiles): 3586 / 1526 unchanged (raw insdiff 546, --norm 734). Kept: no-op casts dropped
// (`((Vec3*)cur->a)->x`, `((Vec3*)cur->b)->x`, `((Vec3*)&next->control[0])->x` are `cur->a->x`, `cur->b->x`, `next->control[0].x`; 22 lines,
// identical bytes; previous text: commit da8e196). Tried: speed-cap statement orders x,z,y / z,x,y / y,x,z and `speed = cap / speed` with
// x,z,y (1526-1529: the p.y * k fold happens before the allocation, so k is still consumed by the z multiply); 1-16 typedefs before the
// function (symbol count): identical every time, so the eax/ecx/edx rotation from the segment-index sum on is not a symbol-count tie.
// 2026-12-19 (iteration 276, ~6 compiles): no kept change (3586 / 1526). The speed-cap arm: the original keeps ONE value on the x87
// stack on both paths into the merge (speed on the else path, k = cap / speed after the fdivr on the if path) and pops it there, so z's
// multiply cannot consume it (`fld p.z; fmul st,st(1)`); `speed = cap / speed` reusing speed for k, and x, z, y order: identical to
// the k form (consumed + jmp). The register rotation from the segment-index sum on is a consistent eax -> ecx -> edx -> eax renaming
// (scratch choice, LRU-like); `segmentIndex + 2 + i` / `2 + i + segmentIndex`: canonicalised (identical).
// 2026-12-20 (iteration 279, ~4 compiles): behaviour fix: with relocations resolved (x87check --sym --resolve, fsqrt chains compared)
// the three `t /= n.LengthXZY()` divisors add (x + z) + y in the original; VC6 had re-associated ours to (z + y) + x. They call the
// parenthesised AiVec3::LengthXZYGrouped now; the v0 / v1 / v2 lengths keep LengthXZY (their chains already matched; parentheses
// in LengthXZY itself broke them: 2167 differing). 1526 -> 1518 differing (3586 bytes). Left: steerOffset's dot adds (x + z) + y
// where the original adds (y + z) + x, but its y term is 0 * forward.y (n.y = 0): the same value, a tie.
// 2026-12-20 (iteration 281, no compile): checked against the iteration 281 levers of UpdateLookAheadTarget: its do-while already has
// the original's shape (bottom test back to the body top, 0x49e571), x87check --sym --resolve --locals: 1 differing event (the
// steerOffset tie above), its lengths go through AiVec3 helpers already; no new lever applies, still parked.
// 2026-12-20 (iteration 283, ~5 compiles): 3586 / 1518 -> 3590 / 1519 differing (orig 3592), raw insdiff -/+ lines 520 -> 503; x87check
// --sym --resolve --locals 1 regrouped -> 0 differing events. Kept: steerOffset's dot parenthesised (VC6 re-associated it to (z + x) +
// y; the original adds (y + z) + x: the iteration-279 "tie" line above), 1518 -> 1514, raw 512; `n.y = 0` after the swap: the scaled
// n.z is stored and reloaded for the dot as in the original (raw 512 -> 503, +5 positional, size 3586 -> 3590). Tried: `kN = 1 /
// n.LengthXZ()` inline (identical). Left: n's squares (the original keeps z, x on the x87 stack: `fld st(1); fmul st,st(2)` ... `fstp
// st(1)`; ours consumes z, `fld st(0); fmulp`, though side's identical-looking LengthXZ matches), the else arm's pathWidth operand order.
// 2026-12-21 (iteration 284, AI vector types): 3590 / 1519 unchanged (bytes and relocation targets identical) with the casts retired
// (members, control points, AiNode position, the sp / AiSpline view: SetSpline(unk134, t)). Tried, not kept: `v0 = n - p;` (and v1,
// v2) in place of SubV: 3588 / 1738 (SubV through a Vec3 overload was identical here).
// 2026-12-22 (iteration 291, ~25 compiles): 3590 / 1519 -> 3592 / 1339 differing (size now the original's), raw insdiff 503 -> 486 -/+
// lines; x87check --sym --resolve --locals 0 differing events before and after (no regrouped or swapped float expression left).
// Kept: the speed cap as one vector scale, `p *= DAT_00500d08 / speed;` through a new inline AiVec3::operator*=(float) (p is an
// AiVec3 like n and v0; the named k is gone). Same value: x, y, z each times cap / speed. The arm's own bytes are unchanged (k still
// consumed by the z multiply + jmp); the gain is elsewhere: the n normalise squares (`fld st(1); fmul st,st(2)` ... `fstp st(1)`)
// and the three SetSpline t * t loads now come out as in the original. It is a tie, not proof of the spelling: one or two unused
// int locals (diagnostic only) give 1519 / 1738, `v0 += p` (and v1) gives 1519 again, a named `float k = cap / speed; p *= k;` 1519,
// `speed = cap / speed; p *= speed;` 1339 (same as kept). Operator body `x *= k` / `x = k * x` / returning AiVec3&: identical.
// Tried, not kept: `n *= kN` for the n scale (1519); `float kN = 1 / n.LengthXZ()` without lenN (identical); `next = path->At(i +
// player->segmentIndex + 2)` (identical); side declared before n (identical); `p = car->body->vel; p.y = 0;` with an inline
// sqrt (3589 / 2992); `const Vec3& vel = car->body->vel` for body (3591 / 2965); speed as `p.LengthXZ()` without xx (3590 / 1557); no `body` local (car->body read three times: 3597 / 3021,
// but the eax/ecx/edx rotation after the loop then matches the original, so it too is tie-driven). Left: the cap arm (k kept to the
// merge), the v2.LengthXZ compares and arm 3's v2.LengthXZY (original x * x first with z kept on the stack; ours z * z first: same
// value), pathWidth * side operand order in the else arm, the integer register rotation from the loop's segment-index sum on.
// 2026-12-22 (iteration 292, ~70 compiles): no kept change (3592 / 1339). Every x87 difference left is a commutative operand order:
// the cap arm keeps k only because p.z is loaded first (`fld p.z; fmul st,st(1)`), the v2.LengthXZ / arm-3 sites keep z only because
// x * x is evaluated first; plus the eax/ecx/edx rotation. Naming lever (measured): the arms' `v.x = p.x + v.x` load p first (x, z) and
// v first (y) in the original; ours loads v first for all three as long as p.x / p.z are named directly before the arms. `p =
// body->vel; p.y = 0; float speed = p.LengthXZ();` (no xx; body kept: the copy stays at direct offsets [eax+0x1cc..0x1d4]) gives all
// six adds in the original's order, so the original did not name p.x / p.z before the arms; but it loses the top's x * x-first schedule
// and the n-normalise tie: 3590 / 1561 (raw 483); with `float k = cap / speed; p *= k;` the cap arm matches too (3590 / 1557, raw 481,
// register-renamed diff 140 -> 135 lines) but p.x * k flips. Not kept (byte loss; the rest is the tie). Same tie in either family:
// `p.Length()` (y folded), LengthXZ as `z * z + x * x` (canonicalised, identical), speed declared at the top, v0 / v1 += p (1519).
// Tie location: one dead store (int or float, any value) anywhere before arm 1's inner-else SetSpline flips it (1519), two or more
// 1738 at any count up to 48 (not a mod-64 count); after that SetSpline, or an unused uninitialised local, nothing. Arm locals at
// function scope (t / t2, steps): 2571 / 2733. xx removed (`sqrt(p.x * p.x + p.z * p.z)`): 1377, same tie state, only the top's
// x-first schedule lost; copies in z, y, x order give x first but store in that order (1380). `SetSpline(unk134, (t2 - 1) * len0 *
// step1)` for the reused t2: arm 1 only 1339 (raw 488), all three arms 1539. Body-free `p = car->body->vel`: base-pointer copy (2992).
// 2026-12-22 (iteration 294, ~18 compiles): 3592 / 1339 -> 3592 / 1330 differing, raw insdiff 486 -> 480 -/+ lines; x87check --sym
// --resolve --locals 0 differing, --resolve --hidden empty, ehcheck same structure. Kept: `p = body->vel; p.y = 0; speed =
// HorizontalLength(p);` (a statement sum: x * x first without naming p.x / p.z, the one-use xx gone) and the cap as Car::PhysicsStep
// 0x45bc20's `p.x *= (k = cap / speed); p.y = p.y * k; p.z = p.z * k;`: the cap arm and the merge `fstp st(0)` are now the original's
// (AiVec3::operator*= retired). The six arm adds stay v-first (the cap names p.x / p.z before the arms). Finding (not kept, 3590 B):
// the same cap through Vec3::operator[] (`p[0] *= (k = ..); p[1] = p[1] * k; p[2] = p[2] * k;`, or `p[1] *= k`) leaves p's fields
// unnamed: the top, the cap AND all six adds come out as the original's (p, v, p / p, v, p / p, p), but the late-leaf ties at the n
// normalise squares and the v2 length sites flip (3590 / 1514, raw 473): the first spelling found that satisfies top + cap + arms.
// Also measured: free ScaleW(Vec3&, const float& k) for the cap 3592 / 1339, raw 460 (adds and cap z right, cap x loads p.x first);
// AiVec3::operator*=(const float&) 3590 / 1523; the f-form inside a helper with its own k (z consumes k, 3590 / 1527); LengthXZ
// (z * z first, 1561); `a = x*x; c = z*z; sqrt(a + c)` or `(c + a)` (an fxch / fadd form, 3596 / 2900); a member statement length
// (2397 / 2401); AiVec3::LengthXZ itself as statements (3578 / 2666: the CSE'd y / z holds elsewhere are lost); no body local (3591 /
// 2965). The integer rotation after the loop: not changed (tie-driven, iteration 291).
// 2026-12-22 (iteration 299, header accessor, not kept): an inline AIDriver::PathWidth() at the two else-arm reads gives the
// original's pathWidth-first adds, but ANY by-value inline read of pathWidth in this function (one else read, both, the if arm,
// a probe store at the top or the end) flips the late-leaf order of the three n length sums (n.x vs the CSE'd n.z copy at [esp+0x10])
// and the n normalise (3590 / 1496); typedefs before the body do not move it, two dummy int locals do (a temp / IL tie, not a
// symbol count). `const float&` accessor: identical to direct. Restoring n: LengthXZYGrouped as `s = x*x; s += z*z; sqrt(s + y*y)`
// (same association) fixes the three sums, lenN through it (n.y is 0: the y term folds, 3592 B) fixes the normalise, but the
// v2 length site (third arm), the SetSpline stores' schedule in the third arm and the blend's operand order (BlendedWidth member) or
// the epilogue move: best 3592 / 1353 (if arm written out, inconsistent with UpdateLookAheadTarget) / 1357 (BlendedWidth in both);
// the same two length changes without the accessor 1371. Not kept (1330 holds). SetPathWidth() for the writes 1547.
float AIDriver::UpdatePredictedTarget()
{
    AiVec3 n;
    AiVec3 side;
    // 2026-12-21 (iteration 284): spelled Vec3 (ScenePoint is its typedef). Previous line (commit f1e7bcc): `ScenePoint p;`.
    // 2026-12-22 (iteration 291): an AiVec3 like n / v0 (its operator*= scales the speed cap). Previous line (commit b6b52a8): `Vec3 p;`.
    AiVec3 p;
// 2026-12-21 (iteration 284): the `sp` view macro is retired (previous line, commit f1e7bcc: `#define sp (*(AiSpline*)&unk134)`):
// the arms below read unk134 itself; their previous lines were the same with `sp.Spline(` for `unk134.Spline(` and `sp.Set(x);` for
// `SetSpline(unk134, x);`, and `cur->a->x` / `cur->b->z` for `cur->a->position.x` / `cur->b->position.z` (AiNode's position member).
    segmentPos = 0;
    Car* car = player->car;
    AiPath* path = player->GetAiPath();
    AiSegment* cur = path->At(player->segmentIndex);
    AiSegment* next = path->At(player->segmentIndex + 1);
    AiSegment* prev = path->At(player->segmentIndex - 1);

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
    if (speed > DAT_00500d08) {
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
        p.x *= (k = DAT_00500d08 / speed);
        p.y = p.y * k;
        p.z = p.z * k;
    }
    p = car->body->position + p * DAT_00500d00;
    p.y = 0;

    // Advance while the next segment is closer than the current one.
    int i = 0;
    float dCur;
    float dNext;
    do {
        dCur = FUN_0049d720(&p, cur);
        dNext = FUN_0049d720(&p, next);
        if (dCur > dNext) {
            prev = cur;
            cur = next;
            next = path->At(player->segmentIndex + i + 2);
        }
        i++;
    } while (dCur > dNext);

// 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous lines
// (commit f1e7bcc): `#define u0 ((Vec3*)&cur->control[0])`, `#define u1 ((Vec3*)&cur->control[1])`, `FUN_004b3dd0(&p, (Vec3*)cur->a, &v0,
// &n);`, `FUN_004b3dd0((Vec3*)&p, u0, (Vec3*)&v1, (Vec3*)&n);`, `FUN_004b3dd0((Vec3*)&p, u1, (Vec3*)&v2, (Vec3*)&n);`.
#define u0 (&cur->control[0])
#define u1 (&cur->control[1])

    // The segment is three pieces: a -> u0, u0 -> u1, u1 -> b; find the n p on each.
    AiVec3 v0;
    // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit f1e7bcc):
    // `v0.x = u0->x - cur->a->x;`, `v0.z = u0->z - cur->a->z;`.
    v0.x = u0->x - cur->a->position.x;
    v0.z = u0->z - cur->a->position.z;
    v0.y = 0.0f;
    float len0 = v0.LengthXZ();
    FUN_004b3dd0(&p, &cur->a->position, &v0, &n);
    SubV(&n, &p, &v0);
    v0.y = 0.0f;
    AiVec3 v1;
    v1.x = u1->x - u0->x;
    v1.z = u1->z - u0->z;
    v1.y = 0.0f;
    float len1 = v1.LengthXZ();
    FUN_004b3dd0(&p, u0, &v1, &n);
    SubV(&n, &p, &v1);
    v1.y = 0.0f;
    AiVec3 v2;
    // 2026-12-21 (iteration 284): AiNode's position is the Vec3 member `position` (include/unk_481390.h). Previous lines (commit f1e7bcc):
    // `v2.x = cur->b->x - u1->x;`, `v2.z = cur->b->z - u1->z;`, `gap.x = next->control[0].x - cur->b->x;`, `gap.z = next->control[0].z -
    // cur->b->z;`.
    v2.x = cur->b->position.x - u1->x;
    v2.z = cur->b->position.z - u1->z;
    v2.y = 0.0f;
    float len2 = v2.LengthXZ();
    FUN_004b3dd0(&p, u1, &v2, &n);
    SubV(&n, &p, &v2);
    v2.y = DAT_004e134c;

    // Gap between this segment's end and the next segment's first corner.
    AiVec3 gap;
    gap.x = next->control[0].x - cur->b->position.x;
    gap.z = next->control[0].z - cur->b->position.z;
    gap.y = DAT_004e134c;
    float lenGap = gap.LengthXZ();
    float total = len2 + len1 + len0;

    if (v0.LengthXZY() < v1.LengthXZY() && v0.LengthXZY() < v2.LengthXZ()) {
        // Nearest to the first piece.
        float step0 = DAT_00500cfc / len0;
        float step1 = DAT_00500cfc / len1;
        v0.x = p.x + v0.x;
        v0.y = p.y + v0.y;
        v0.z = p.z + v0.z;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // lines (commit f1e7bcc): `v0 -= *(ScenePoint*)cur->a;`, `n = *(ScenePoint*)u0 - *(ScenePoint*)cur->a;`.
        v0 -= cur->a->position;
        v0.y = DAT_004e134c;
        n = *u0 - cur->a->position;
        float t = v0.LengthXZY();
        t /= n.LengthXZYGrouped();
        unk2c = t * len0 / total;
        SetSpline(unk134, t);
        pathWidth = unk134.Spline(prev->offsetControl1, cur->a->offset, cur->offsetControl0, cur->offsetControl1);
        unk140.x = unk134.Spline(prev->control[1].x, cur->a->position.x, u0->x, u1->x);
        unk140.z = unk134.Spline(prev->control[1].z, cur->a->position.z, u0->z, u1->z);
        float t2 = t + step0;
        if (t2 <= DAT_004e1348) {
            SetSpline(unk134, t2);
            unk14c.x = unk134.Spline(prev->control[1].x, cur->a->position.x, u0->x, u1->x);
            unk14c.z = unk134.Spline(prev->control[1].z, cur->a->position.z, u0->z, u1->z);
        } else {
            t2 = (t2 - DAT_004e1348) * len0; // original chains ((t2-1)*len)*step through one temp
            t2 = t2 * step1;
            SetSpline(unk134, t2);
            unk14c.x = unk134.Spline(cur->a->position.x, u0->x, u1->x, cur->b->position.x);
            unk14c.z = unk134.Spline(cur->a->position.z, u0->z, u1->z, cur->b->position.z);
        }
    } else if (v2.LengthXZ() > v1.LengthXZY()) {
        // Nearest to the middle piece.
        float step1 = DAT_00500cfc / len1;
        float step2 = DAT_00500cfc / len2;
        v1.x = p.x + v1.x;
        v1.y = p.y + v1.y;
        v1.z = p.z + v1.z;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // lines (commit f1e7bcc): `v1 -= *(ScenePoint*)u0;`, `n = *(ScenePoint*)u1 - *(ScenePoint*)u0;`.
        v1 -= *u0;
        v1.y = DAT_004e134c;
        n = *u1 - *u0;
        float t = v1.LengthXZY();
        t /= n.LengthXZYGrouped();
        unk2c = (t * len1 + len0) / total;
        SetSpline(unk134, t);
        pathWidth = unk134.Spline(cur->a->offset, cur->offsetControl0, cur->offsetControl1, cur->b->offset);
        unk140.x = unk134.Spline(cur->a->position.x, u0->x, u1->x, cur->b->position.x);
        unk140.z = unk134.Spline(cur->a->position.z, u0->z, u1->z, cur->b->position.z);
        float t2 = t + step1;
        if (t2 <= DAT_004e1348) {
            SetSpline(unk134, t2);
            unk14c.x = unk134.Spline(cur->a->position.x, u0->x, u1->x, cur->b->position.x);
            unk14c.z = unk134.Spline(cur->a->position.z, u0->z, u1->z, cur->b->position.z);
        } else {
            t2 = (t2 - DAT_004e1348) * len1; // original chains ((t2-1)*len)*step through one temp
            t2 = t2 * step2;
            SetSpline(unk134, t2);
            unk14c.x = unk134.Spline(u0->x, u1->x, cur->b->position.x, next->control[0].x);
            unk14c.z = unk134.Spline(u0->z, u1->z, cur->b->position.z, next->control[0].z);
        }
    } else {
        // Nearest to the last piece.
        float step2 = DAT_00500cfc / len2;
        float stepGap = DAT_00500cfc / lenGap;
        v2.x = p.x + v2.x;
        v2.y = p.y; // the original copies p.y here; v2.y is reset below
        v2.z = p.z + v2.z;
        // 2026-12-21 (iteration 284): casts retired (AiNode's position and the control points are Vec3: include/unk_481390.h). Previous
        // lines (commit f1e7bcc): `v2 -= *(ScenePoint*)u1;`, `n = *(ScenePoint*)cur->b - *(ScenePoint*)u1;`.
        v2 -= *u1;
        v2.y = DAT_004e134c;
        n = cur->b->position - *u1;
        float t = v2.LengthXZY();
        t /= n.LengthXZYGrouped();
        unk2c = (t * len2 + len1 + len0) / total;
        SetSpline(unk134, t);
        pathWidth = unk134.Spline(cur->offsetControl0, cur->offsetControl1, cur->b->offset, next->offsetControl0);
        unk140.x = unk134.Spline(u0->x, u1->x, cur->b->position.x, next->control[0].x);
        unk140.z = unk134.Spline(u0->z, u1->z, cur->b->position.z, next->control[0].z);
        float t2 = t + step2;
        if (t2 <= DAT_004e1348) {
            SetSpline(unk134, t2);
            unk14c.x = unk134.Spline(u0->x, u1->x, cur->b->position.x, next->control[0].x);
            unk14c.z = unk134.Spline(u0->z, u1->z, cur->b->position.z, next->control[0].z);
        } else {
            t2 = (t2 - DAT_004e1348) * len2; // original chains ((t2-1)*len)*step through one temp
            t2 = t2 * stepGap;
            SetSpline(unk134, t2);
            unk14c.x = unk134.Spline(u1->x, cur->b->position.x, next->control[0].x, next->control[1].x);
            unk14c.z = unk134.Spline(u1->z, cur->b->position.z, next->control[0].z, next->control[1].z);
        unk14c.y = 0.0f;
        }
    }

    // Blend the node values and take the line direction.
    unk24 = (DAT_004e1348 - unk2c) * cur->a->width + cur->b->width * unk2c;
    unkec = cur->unk14;
    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unk60,
    // *(Vec3*)&unk14c - *(Vec3*)&unk140);`.
    SetV(unk60, unk14c - unk140);
    side.x = unk60.z;
    side.z = -unk60.x;
    side.y = 0;
    unk48.y = 0;
    float inv = DAT_004e1348 / side.LengthXZ();
    side.x = side.x * inv;
    side.z = side.z * inv;
    if (unk114) {
        double width = (DAT_004e1348 - unk11c) * unk88 + pathWidth * unk11c;
        unk48.x = side.x * width + unk140.x;
        unk48.z = side.z * width + unk140.z;
    } else {
        unk48.x = pathWidth * side.x + unk140.x;
        unk48.z = pathWidth * side.z + unk140.z;
    }

    // Steering offset: the target's side of the car's heading.
    // 2026-12-21 (iteration 284): unk48 is a Vec3. Previous line (commit f1e7bcc): `n = *(ScenePoint*)&unk48;`.
    n = unk48;
    n -= car->body->position;
    // 2026-12-20 (iteration 283): n.y = 0 after the swap (the original's store sits between the z subtract and the px store either
    // way); written before it, VC6 kept the scaled n.z on the x87 stack for the steerOffset dot, the original stores and reloads it.
    // Previous order (commit 6fad110): `n.y = 0;` right after `n -= car->body->position;`.
    float px = n.x;
    n.x = n.z;
    n.z = -px;
    n.y = 0;
    float lenN = n.LengthXZ();
    float kN = DAT_004e1348 / lenN;
    n.x = n.x * kN;
    n.y = n.y * kN; // n.y is 0; scaling it anyway is what keeps the original's n.y * forward.y term below
    n.z = n.z * kN;
    // 2026-12-20 (iteration 283): parenthesised: VC6 had re-associated the sum to (z + x) + y; the original adds (y + z) + x (x87check
    // --sym --resolve --locals: 1 regrouped -> 0 differing events; the y term is 0 * forward.y, so only signed zeros could differ).
    // Previous line (commit 6fad110): `steerOffset = n.y * forward.y + n.z * forward.z + n.x * forward.x;`.
    steerOffset = (n.y * forward.y + n.z * forward.z) + n.x * forward.x;

    // 2026-12-21 (iteration 284): the members are Vec3, the casts retired. Previous line (commit f1e7bcc): `SetV(*(Vec3*)&unkc8,
    // *(Vec3*)&unk3c - player->car->body->position);` / `((Vec3*)&unkc8)->y = 0;` / `SetV(unkd4, *(Vec3*)&unk140 -
    // player->car->body->position);`.
    SetV(unkc8, unk3c - player->car->body->position);
    unkc8.y = 0;
    SetV(unkd4, unk140 - player->car->body->position);
    unkd4.y = 0;
    return DAT_004e134c;
}
#undef u0
#undef u1


// FUNCTION: RALLYTROPHY 0x49f1e0
void AIDriver::UpdateStuck()
{
    UpdateStuckState(lastDt);
}

// 2026-12-22 (iteration 295): constructors added for CanOvertake's speed1 operand (an empty default one keeps a / b uninitialised as before).
struct AiVelocity {
    AiVelocity() {}
    AiVelocity(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    float Length() const { return (float)sqrt(x * x + y * y + z * z); }
    float x, y, z;
};

// by-value Length: with ax/ay as float locals, a.x stays on the FPU like the original
// 2026-12-20 (iteration 279): parentheses in Len and q1 keep the original's (z + y) + x / (y + z) + x (d8a61fb had none; VC6 re-associated both)
static __forceinline float Len(AiVelocity v) { return (float)sqrt((v.z * v.z + v.y * v.y) + v.x * v.x); }

// NONMATCHING: RALLYTROPHY 0x49f1f0
// 2026-11-17: 58 -> 53 insns (496 bytes vs 522; insdiff 114 -> 104 lines): a from float locals ax/ay + by-value Len(a) (a.x stays on the FPU
// as in the original); b side now matches. Residual: original loads a.y via fld and stores it twice ([34], temp [14]) and a.z via int to
// [38] then [10]; ours moves y with ints. Older tries: x*x temps, double y/z locals, sqrt(expr), ref copies, Len for b too (514 bytes).
// 2026-11-18: 64 -> 41 insdiff lines (534 bytes): Player* me=player then other->car (prologue order matches); AiVelocity t=a; t.y=ay before Len(t) (y fld'd, stored twice); q1 uses a.y.
// Round 2: chained t.y = a.y = ay = 43 lines/+7 bytes; Sq/Len2 helpers for distance, b-copy reorders, Len term orders, unshared ax: no gain (43-53).
// 2026-11-18 round 3: float dz2 = dz*dz local in distance: raw 81 -> 77 (norm 39 unchanged, still 534 bytes). Failed: Len3(z,y,x) floats (full CSE, 109 raw), LenYZ(AiYZ,x) / *(AiYZ*)&a.y (y,z CSE'd with q1), t.x=ax variants (87), q1 via t.x/a.x (87-120), shared xx local (92), distance orderings (no change).
// 2026-12-06 (rung 10): distance as `double dz2 = (double)offset.z * offset.z;` gives the original's `fld z; fld st(0); fmulp` square (the double-product lever; float dz/Sq/LenC/sqrtf/offset.Length() all give `fmul [mem]`): 313 -> 305 differing bytes, still 534 vs 522. The a-part is the 12-byte gap: the original never stores a.x (x*x is one CSE shared by speed1 and q1, `fld st(0); fmulp`), fld's a.y once and stores it to its home and to a temp, int-copies a.z home -> temp, and squares y/z for speed1 from those temps (not CSE'd with q1). Tried: natural `AiVelocity a = *(AiVelocity*)va` + Len(a)/a.Length() (533/495 bytes), per-field a.x/y/z assigns in all 6 orders x Len z,y,x / x,y,z orders (470-496 bytes: a fully scalarised, y*y/z*z CSE'd with q1), speed1 = Len(*(AiVelocity*)va) before/after a (514-533), double xx = (double)a.x * a.x shared or in a LenD helper (485-544): none better.
// 2026-12-09 (rung 2, ~75 compiles): 534 -> 522 bytes (size exact), differing 305 -> 163, insdiff --norm 70 -> 60 lines: `AiVelocity a` gets only y/z (x stays the float local ax, never stored), `t = a; t.x = ax; t.y = a.y` (the copy-then-override form; y fld+fst/fstp as the original). Left: the original loads y on the FPU with x and squares y/z of speed1 from the temps, not CSE'd with q1 (ours shares y*y+z*z). The call to 0x414330 differs only by symbol name (alias of ScenePoint::operator-): typing offset as ScenePoint adds EH state (562 bytes), so Sub stays. Tried: ctor-built a/t, LenX(x,v) helper, per-field orders, q1/q2 term orders and positions (VC6 canonicalises), a from *(AiVelocity*)va, float ay locals (524-528).
// 2026-12-09 (rung 1, ~65 compiles): 522 bytes / 163 differing / insdiff 36 unchanged. Original: y fld+fst [t.y]+fstp [Len param y], z int-copied home -> param, q1 reads the homes (not CSE'd with speed1). Tried: Len(float x, v) / AiYZ helpers (471 bytes, 54 lines), Len by ref, t built from va directly (521-538), ay float local variants (528-541), b member-wise/reordered/Len(b), t/b declaration orders, t=a without t.y=a.y (528 bytes but 25 lines: no CSE of y/z with q1, but y/z int-copied via extra slots; not kept, size gap).
// 2026-12-09 (rung 3, ~60 compiles): zero-fold does not apply (offset.y = 0 is never scaled; nothing here scales a vector). AiVelocity operator= (inline ScenePoint-style) makes q1 share y*y+z*z more (496 bytes, 41 lines); ScenePoint itself adds a dtor/EH state. A ctor AiVelocity(x,y,z) with `Len(AiVelocity(ax, a.y = ay, a.z))` (ay a float local) gets the original's fld/fst/fstp for y and drops insdiff 36 -> 24, but the param slots land at [40]/[44] not [10]/[14] and size is 519 (334 differing): not kept. Declaration positions of t, Len by const ref/non-inline: no change.
// Merge review 2026-12-09: a.x is deliberately never written (the original never stores it either; ax is used directly), so `t = a` copies an unset x that `t.x = ax` overwrites at once: results unchanged.
// 2026-12-13 (iteration 137, rung 3b, ~28 compiles): 522 bytes / 163 differing / insdiff --norm 36 unchanged. Tried without gain: x as double local, q1 term orders, AiVelocity built with aggregate init / per-field assigns in 3 orders / t member-wise in 3 orders then Len(t) (496 bytes, 302 differing, y/z CSE'd with q1), declaration order of b vs a, ctor AiVelocity(x,y,z) with Len(AiVelocity(ax, a.y = ay, a.z)) in 3 declaration orders (516-519 bytes, 323-334 differing, 32-34 insns). Left: y fld+fst+fstp and z int-copy param slots at [10]/[14] vs ours [44]/[40].
// 2026-12-13 (iteration 139, rung 3b, ~45 compiles): lever (s) sweep, N = 1..12 initialised unused int locals at the top: 522 bytes / 163 differing / insdiff --norm 36 for every N (no reaction at all; also 9 more variants: before result, after me, float/int after ratio, N=3/8); same on the ctor variant Len(AiVelocity(ax, a.y = ay, a.z)) for N = 0..8 (519 bytes / 334 differing / 24 lines, constant). This function has no count-sensitive operand order; the gap is the y/z home and param slots, not an x87 order flip.
// 2026-12-13 (iteration 142, rung 3b, ~85 compiles): 522 bytes / 163 differing / insdiff --norm 36 unchanged (nothing kept). Original frame read: a = [30..38] in memory with a.x never written, speed1's y/z operands are separate scalar temps [14]/[10] (not a struct: z sits below y; they share slots with q2/bxx and speed1), x stays on the FPU. Tried: scalar Len3(x,y,z) with a.y/a.z, `a.y = ay` chains or ay/az locals (a fully scalarised, y*y/z*z CSE'd with q1: 471 bytes); a 2x2x2x2x2 grid of ay/az local defs x order x Len3 vs memberwise t (471-520 bytes, 314-336 differing); a with a user ctor (non-POD) + ctor-built or memberwise temp, Len by value/const ref/member Length (499-522, 159-334; the temp keeps the y fst/fstp and no CSE but lands in offset's slot [40]/[44] as a struct); t = a; t.y = a.y = va[1] / = ay (522-528). Finding: a stays in memory only when a second struct temp exists (c1/k2 shapes); the missing piece is a temp that is scalarised (fields in [10]/[14]) yet not copy-propagated into a's homes.
// 2026-12-14 (iteration 181, 2 compiles): 522 bytes / 163 differing / 36 unchanged baseline. q1 from va[1]/va[2] directly: 533 bytes / 324 differing; q1 from t.y/t.z/t.x: 521 bytes / 342 differing. Both worse, reverted; remaining levers are the ones listed above (y/z param slots).
// 2026-12-17 (iteration 252, ~85 compiles): kept (typing only, bytes unchanged 522 / 163): `Vec3 offset = theirs->body->position - mine->body->position;` (the real Vec3::operator- 0x414330; no EH state: no call while it is alive) replaces the S414Vec3::Sub cast, and `const Vec3& va = me->car->body->vel` replaces the float* view. Tried without gain: real `Vec3 a(vel)` / `Vec3 b(vel)` copies with a.Length() / b.Length() / SquaredLength (477-499 bytes: a fully scalarised on the FPU, no a homes), Vec3 a with LenVec(Vec3 v) by value (570), Vec3(a).Length() (499), Vec3(ax, ay, az).Length() temporaries from float locals or POD members (471-497, y*y / z*z CSE'd with q1), accessor reads va.X()/Y()/Z() (no effect, 163 / 496), POD a + Len(a) by value in five body spellings (member Length, sqrt, local copy, `float r`, const param, plain inline: all 471, the param copy is propagated), AiVel with a component-wise copy ctor (LenV is then called out of line, 516-519), Len3(va.x, va.y, va.z) or va.Length() before / after the a copy (498), Sq(const AiVelocity&) for q1 (496), `t.y = va.y` instead of a.y (538: the aggregate t copy kills the vel.y load CSE), b as Vec3 or member-wise copy with the t hack (525).
// Finding (iteration 252): the original's a is a memory struct (a.x slot 0x30 never written, as POD a + Len(a) by value gives: c01 shape, 496 bytes), but its speed1 operands y / z are scalar temps at [0x10] / [0x14] (z below y: not a struct), y forwarded from the vel.y fld and z reloaded from a.z, so the param copy is materialised and not copy-propagated; no source form found that keeps the by-value copy from being propagated.
// 2026-12-18 (iteration 267, 7 compiles, nothing kept, 522 / 163): the speed1 y / z temps sit in the 4-byte temporary group ([0x10] shares with speed1, [0x14]
// with b.x*b.x), so tried them as an inline helper's LOCALS (lever: helper locals share call temporaries' slots): LenL(const AiVelocity& v, float x) /
// LenL(AiVelocity v, float x) / LenL(float x, const AiVelocity& v) with `float y = v.y, z = v.z` in both orders: all 471 B / 336 (copy-propagated into
// a.y / a.z, y*y and z*z CSE'd with q1, as the Len3 params before); helpers that write their parameters (`y *= y; z *= z;` in both orders 504 B / 295,
// by-value v with v.y *= v.y 540 B / 334) keep them apart but lose the shape.
// Name lead (iteration 267, for the owner of include/unk_481390.h:80 and src/unk_49fee0.cpp:484/490): CanOvertake(Player* other). It returns 1 when our
// squared speed beats the other car's by 2.5x (1.5x when the other is the local player within 12 m), and stores in unk9c an overtake push of
// (speed ratio * closeness + 1) * 2 when ratio >= 1 and (speed1 > 5, speed1 > 2 with unk114 == 1, or the other is local), x1.25 on a hit. Its caller
// AIDriver::FUN_004a0420 (src/unk_49fee0.cpp) clamps unk110 to +-0.1 when it returns 0 or the other player is not local.
// 2026-12-18 (iteration 268): renamed FUN_0049f1f0 -> CanOvertake here, in include/unk_481390.h and at the two calls in src/unk_49fee0.cpp (previous text: commit fcea41e).
// 2026-12-20 (iteration 279, ~5 compiles): behaviour fix: Len (speed1) and q1 were re-associated by VC6 to (x + z) + y; the original
// adds (z + y) + x / (y + z) + x as written: parentheses keep it. 163 -> 310 differing, 522 -> 528 bytes (all of it from Len; a
// statement-chain Len and x-first parentheses cost the same); differing x87 events 6 -> 0.
// 2026-12-21 (iteration 284, AI vector types, 1 compile): `Vec3 b = theirs->body->vel;` in place of the AiVelocity view: 534 / 326
// (528 / 310 before), not kept: the AiVelocity POD (no destructor) and its cast stay.
// 2026-12-22 (iteration 295, ~50 compiles): 528 / 310 -> 520 / 333 differing (positional; size now 2 under), raw insdiff 92 -> 61,
// --norm 34 -> 25; x87check 0 regrouped (its 2 built-only events are the constructed operand's stores of va.y / va.z: same values);
// --resolve --hidden empty before and after. Operand-order rule (NOTES iteration 293): a.z named before a.y and q2 written
// `b.z * b.z + b.y * b.y + ..` -- both PREDICTED (the y squares are then the newer leaves and load first, as in the original; 6 raw
// lines each); with `t.y = a.y` dropped everything after speed1 is the original's but the shifted jump targets. speed1 now takes a
// constructed AiVelocity(ax, a.y, a.z) (x never stored, as in the original). Left: the a block. The original fld's va.y and stores it
// to a.y (fst) and to a scalar temp [0x14], int-copies a.z to [0x10] (a materialised, scalarised copy not CSE'd with q1); ours
// int-copies a.y and builds the constructed operand at [0x40] / [0x44] by fld / fstp. No gain: `t.y = a.y = va.y` chained (y on the
// FPU as the original, but y*y CSE'd with q1: 525 / raw 102), member-wise t before or after b (scalarised and CSE'd, 493),
// Len(a) with a.x (471-479), LenX(v, x) helpers (493, or identical when nested), `t = a` before b (526 / raw 87), the constructor by
// const float& (493) or storing z, y, x (raw 63), Len's pair y first (speed1's squares flip, norm 29).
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
    if (closeness < DAT_004e1348) {
        closeness = 1.0f;
    }
    const Vec3& va = me->car->body->vel;
#if 0 // 2026-12-22 (iteration 295): a.z named before a.y (operand-order rule: q1's a.y * a.y, now the newer leaf, is loaded first as in
      // the original; also the original's load order x, z, y). Old line (commit e19f143):
    float ax = va.x; AiVelocity a; a.y = va.y; a.z = va.z;
#endif
    float ax = va.x; AiVelocity a; a.z = va.z; a.y = va.y;
    AiVelocity b = *(AiVelocity*)&theirs->body->vel;
#if 0 // 2026-12-22 (iteration 295): speed1 from a constructed AiVelocity (x = ax, y / z = a.y / a.z: the values of the old
      // copy-then-override t, which also copied the never-written a.x; the one-use t is gone). Old line (commit e19f143):
    AiVelocity t = a; t.x = ax; t.y = a.y; float speed1 = Len(t);
#endif
    float speed1 = Len(AiVelocity(ax, a.y, a.z));
    float speed2 = b.Length();
    float ratio = speed1 / speed2;
    float q1 = (a.y * a.y + a.z * a.z) + ax * ax;
#if 0 // 2026-12-22 (iteration 295): b.z named before b.y (rule: b.y * b.y loaded first as in the original; same (y + z) + x sum,
      // the pair commuted). Old line (commit e19f143):
    float q2 = b.y * b.y + b.z * b.z + b.x * b.x;
#endif
    float q2 = b.z * b.z + b.y * b.y + b.x * b.x;
    if (q1 * 2.5f > q2 || other->local && distance < 12.0f && q1 * 1.5f > q2) {
        result = 1;
    }
    float factor = 0.0f;
    if (speed1 > 5.0f || (speed1 > 2.0f && unk114 == 1) || other->local) {
        if (ratio >= 1.0f) {
            factor = (ratio * closeness + 1.0f) * 2.0f;
        }
    }
    if (result) {
        factor *= 1.25f;
    }
    unk9c = factor;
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
        if (wheel->touching && wheel->active) {
            float v = car->wheel[i].value;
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
        unkb4 = 0;
        return;
    }
    if (max > 0.2f) {
        unkb4 = max - 0.2f;
    } else {
        unkb4 = 0;
    }
    if (unkb4 < 0.0f) {
        unkb4 = 0;
    } else if (unkb4 > 1.0f) {
        unkb4 = 1.0f;
    }
    if (min < -0.2f && !(min < -1.0f)) {
        unkb8 = -(min + 0.2f);
    } else {
        unkb8 = 0;
    }
    if (unkb8 < 0.0f) {
        unkb8 = 0;
    } else if (unkb8 > 1.0f) {
        unkb8 = 1.0f;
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
                int grip = ((CarSub*)car->stageRef.stage)->surface[surface];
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
        } else if (active == 0 && car->airborne == 0) {
            stuckState = 1;
            stuckTime += dt;
        } else {
            float* v = &car->body->vel.x;
            if (v[0] * v[0] + v[1] * v[1] + v[2] * v[2] < 1.0f) {
                if (car->airborne != 0) {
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
        if (stuckState == 1 && DAT_00501518 * 1000.0f < stuckTime
            || stuckState == 2 && DAT_0050151c * 1000.0f < stuckTime
            || stuckState == 3 && DAT_00501520 * 1000.0f < stuckTime
            || (float)stuckState == 4000.0f && (stuckTime > DAT_00501524 || rough != 0 && stuckTime > DAT_00501528)) {
            DAT_00501450->Slot13(player);
            stuckCooldown = 1000.0f;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x49f790
// SetSkill: copies the three skill multipliers of a difficulty.
void AIDriver::SetSkill(int stage)
{
    skill[0] = DAT_00500d78[stage][0];
    skill[1] = DAT_00500d78[stage][1];
    skill[2] = DAT_00500d78[stage][2];
}

// FUNCTION: RALLYTROPHY 0x49f7d0
void AIDriver::UpdateWander()
{
    int difficulty = DAT_0050132c;
    if (unk124 == unk12c) {
        int n = DAT_00500db8[difficulty][0];
        unk12c = (rand() % (2 * n) - n) * 0.01f + 1.0f;
    } else if (unk12c > unk124) {
        unk124 += 0.0001f;
    } else {
        unk124 -= 0.0001f;
    }
    if (unk128 == unk130) {
        int n = DAT_00500db8[difficulty][2];
        unk130 = (rand() % (2 * n) - n) * 0.01f + 1.0f;
    } else if (unk130 > unk128) {
        unk128 += 0.0001f;
    } else {
        unk128 -= 0.0001f;
    }
}

// FUNCTION: RALLYTROPHY 0x49f8e0
// SYMBOL: _$E23
typedef void Generated_49f8e0();

// FUNCTION: RALLYTROPHY 0x49f900
// SYMBOL: _$E22
typedef void Generated_49f900();
