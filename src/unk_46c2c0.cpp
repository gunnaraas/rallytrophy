// Wheel (0x46c2c0-0x46d6ef, vtable 0x4e1ee8): one tyre of a Car. Map: analysis/range-46a8a0.md section 4.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "x87_xform.h"
#include "x87_cross.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_46a8a0.h"
#include "unk_46c2c0.h"
#include "unk_41b9e0.h"
#include <math.h>
#include <string.h>

extern float DAT_004e1348;
extern float DAT_004e134c;
extern float DAT_004e138c;

// The Car as IntegrateSpin sees it: the drivetrain at +0xdb8.
struct WheelCar {
    BYTE unk0[0xdb8];
    Drivetrain drive;
};

// From the tyre-force draft:
// Wheel (0x46c2c0-0x46d6ef): the tyre force model. Map: analysis/range-46a8a0.md section 4.
// Only UpdateForces (0x46c790) and the Pacejka helper (0x46d590) are written here; the other functions of the file
// live in the same source in the original (address order).
typedef char AssertWheelLoad[offsetof(Wheel, load) == 0x2ac ? 1 : -1];
typedef char AssertWheelF32c[offsetof(Wheel, driveShare) == 0x32c ? 1 : -1];
typedef char AssertWheelF264[offsetof(Wheel, tireRadius) == 0x264 ? 1 : -1];
typedef char AssertWheelF28c[offsetof(Wheel, slipB) == 0x28c ? 1 : -1];
typedef char AssertBodyCentre[offsetof(WheelBody, centre) == 0x224 ? 1 : -1];
typedef char AssertBodyTorque[offsetof(WheelBody, torque) == 0x1f0 ? 1 : -1];
extern float DAT_00509418;             // runtime friction scale (.data, written elsewhere)
extern float DAT_0050941c;             // runtime relaxation scale
static const float kMinLoad = 0.01f;   // 0x4e1edc
static const float kMinLengthSq = 0.0001f; // 0x4e1ee0
static const float kLoadScale = 0.001f;    // 0x4e1ee4
// The Pacejka "magic formula" (0x46d590, cdecl).
static float Pacejka(float x, float B, float C, float D, float E);
// x87 transform of the vector *point by the 3x3 part of *matrix (row vectors) plus *trans, written to *result; the
// original is hand-written assembler whose pointer operands live in stack locals.
// 2026-12-23 (iteration 318): the contact point uses the shared X87XformT; the WHEEL_XFORM_ADD macro is gone. Previous lines: commit 66df2da8.
// The same without a translation, outputs stored x, y, z.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define WHEEL_XFORM() \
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
// 2026-12-23 (iteration 318): the block as a call; each use has its own operand homes, as in the original.
static inline void X87Rotate(float* result, const float* point, const float* matrix) 
{
    WHEEL_XFORM()
}

// 2026-12-23 (iteration 313): one dot helper for every z, y, x sum of the file (camber, camber sign, stiction inertia and
// ground projections, Normalize). Previous lines: commit ecb20a48.
static inline float DotZYX(const Vec3& a, const Vec3& b) { return a.z * b.z + a.y * b.y + a.x * b.x; }

// Scales v to unit length unless it is shorter than 1e-5; returns the length it had.
// 2026-12-23 (iteration 318): v is copied to out after its length is taken (the original reads slip, not dir, for the length;
// Vec3::Length() rounds it before the compare). Was Normalize(Vec3& v). Previous lines: commit 66df2da8.
static inline float NormalizeTo(Vec3& out, const Vec3& v)
{
    float len = v.Length();
    out = v;
    if (len > 0.00001f) {
        float inv = 1.0f / len;
        out.x *= inv;
        out.y *= inv;
        out.z *= inv;
    }
    return len;
}

// Whole-vector stores in inline helpers: VC6 keeps each group in order (flat stores get rescheduled around pop edi).
static inline void SetVector(Vec3& v, float x, float y, float z)
{
    v.x = x;
    v.z = z;
    v.y = y;
}
static inline void ClearVector(Vec3& v)
{
    v.z = 0;
    v.y = 0;
    v.x = 0;
}

// FUNCTION: RALLYTROPHY 0x46c2c0
// normal is set by one SetVector(v, x, y, z) helper (x, z, y) and forceA by ClearVector (z, y, x); both are needed.
// History: analysis/history/unk_46c2c0.md
Wheel::Wheel()
{
    // 2026-12-15 (iteration 237): SceneNode::AttachTo / id (were the TireObject view's SetParent / flags), name and id of the base
    // (were Name() and unk8)
    tire.AttachTo(this);
    tire.id = 0x7f;
// 2026-12-15 (iteration 222): plain std::string assignment (was a WheelNameString view: strlen, out-of-line Grow, memcpy,
// terminator); VC6 keeps _Grow out of line and expands the rest exactly as the original.
    name = "tire null obj";
    id = 0;
    invFfCenteringLoad = invFfFrictionLoad = 0.0004f;
    ffFrictionOffset = 1.5f;
    ffCenteringOffset = 2.0f;
    friction = 0;
    Reset();
    SetVector(normal, 0, 1.0f, 0);
    touching = 0;
    active = 0;
    ClearVector(forceA);
    surface = 0;
    brakeDamage = 0;
    steer = 0;
    radius = 0.3f;
}

// FUNCTION: RALLYTROPHY 0x46c400
// SYMBOL: ??_GWheel@@UAEPAXI@Z
typedef void Generated_46c400();

// FUNCTION: RALLYTROPHY 0x46c420
Wheel::~Wheel()
{
}

// FUNCTION: RALLYTROPHY 0x46c480
// 2026-12-15 (iteration 237): the argument is the tyre mesh (was `const char* name`): MeshList::Insert(mesh, 0) of the tire ModelObject
// (was TireMeshes::Load), its slot 2 (was vf2) and SceneNode::name (was Name()).
void Wheel::LoadModel(const MeshModel* mesh)
{
    tire.meshes.Insert(mesh, 0);
    tire.Slot2();
    tire.name = "tire mesh";
}

static inline float WrapAngle(float x) { return (float)fmod(x, 6.2831854820251465); }

// FUNCTION: RALLYTROPHY 0x46c550
// The volatile pre-fmod store and nested result assignment preserve the target store order; see
// docs/analysis/wheel-spin-matrix.md.
void Wheel::UpdateSpinMatrix(float dt)
{
    *(volatile float*)&angle = dt * spin + angle;
    float a;
    angle = (a = WrapAngle(angle));
    RawMatrix steerMatrix;
    RawMatrix spinMatrix;
    steerMatrix.SetIdentity();
    steerMatrix.FromAxisAngle(Vec3(0, 0, 1.0f), steer * 0.0872664675116539f);
    spinMatrix.FromEuler(a, 0, 0);
    tire.local.Multiply(&steerMatrix, &spinMatrix); // 2026-12-15 (iteration 237): SceneNode::local (was the view's matrix)
}

// FUNCTION: RALLYTROPHY 0x46c6b0
// original: FUN_0046c6b0
// Evidence: ev_0c15dff8d085af1e417247cb7b4733d3841de445d06b0ae4852cb5506bd89e1e
// Pin the first three stores before the shared 1.0f constant load.
void Wheel::Reset()
{
    *(volatile int*)&forceA.z = 0;
    *(volatile int*)&forceA.y = 0;
    *(volatile int*)&forceA.x = 0;
    torqueB.z = 0;
    torqueB.y = 0;
    torqueB.x = 0;
    unk27c = 0;
    extraTorque = 0;
    spin = 0;
    slipA = 0;
    slipB = 0;
    load = 0;
    angle = 0;
    active = 0;
    gripForce = 0;
    params.z = 0;
    driveShare = 1.0f;
    normal.x = 0;
    normal.y = 1.0f;
    normal.z = 0;
    surface = 0;
    unk30c = 0;
    unk310 = 0;
    unk314 = 0;
    latSlipState = 0;
    lonSlipState = 0;
    lastLonVel = 0;
    value = 0;
    slipAngle = 0;
    lonSlipSpeed = 0;
    latSlipSpeed = 0;
    params.x = 0.005f;
    params.y = 2.0f;
}

// The bits of a float through a by-value parameter (the same helper as unk_4b5920.cpp's): VC6 stores the parameter home and
// compares a register copy, as at the original's load and spin tests.
// |x| as a float (2026-12-23, iteration 318). The products with |lonVel| use it, the two quotients take the double fabs: the
// original evaluates fabs(lonVel) again at both divisions.
static inline float Abs(float x) { x = (float)fabs(x); return x; }
static inline int FloatBits(float f) { return *(int*)&f; }
// The force f applied at the world point p: added to the body force, and f x (p - centre) to the torque (the shape of
// W5_AddForceAt in unk_45ad10.cpp and AddWorldForce in unk_41b9e0.cpp; arm is the helper's own local).
// 2026-12-23 (iteration 313): on the CarBody with vector operators (was WheelBody float arrays and a WheelAddTorque helper, same bytes). Previous lines: commit ecb20a48.
static inline void WheelAddForceAt(CarBody* b, const Vec3& f, const Vec3& p)
{
    Vec3 arm;
    b->force += f;
    arm = p;
    arm -= b->centre;
    b->torque += CrossProduct(f, arm);
}
// NONMATCHING: RALLYTROPHY 0x46c790
// 2026-11-18 (not kept): lon normalise in the double-held form (double zv/yv before the lon compare, l = yv*yv + zv*zv + lx2, zv = sqrt(l), double k / float kf): norm 779 -> 744 and 3509 -> 3512 bytes, but raw 1190 -> 1200 and lonLen2 would be compared at double precision; same form on lat is worse (818-841). Largest size hunks: torque add (orig has no fstp [ebp-0xc4] group / EH state 0xd store), peakLat2 fstp+fld vs fst.
// original: FUN_0046c790
// Pass 2026-11-16 (L1): lon sqrt argument written as y*y+z*z+lx2 (not CSE'd with lonLen2, which is z*z+y*y then +lx2; same sums, commuted operands); 388->385 insns differ, 3501->3509 bytes. Tried: lat sqrt recompute (insns 387-391, bytes 3525), g4 reassociated sum (rejected, changes order).
// Pass 2026-11-13: ld assigned inside the && condition, torque add via inline WheelAddTorque(FUN_004203e0(...)) (uses the returned eax), arm built as a Vec3 argument temp; 412->388 insns differ, 3511->3501 bytes.
// Re-pass 2026-11-01: float-sum audit vs original fadd order; fixed latVel/lonVel (x,z,y chain), latLen2 (y,x,z chain), blendSpeed and slip relax (K before unk2ec); all other sums and field reads already agree; 420->414 insns differ, rest is frame size 0xfc vs 0xe4 and x87 lifetimes.
// Tried 2026-10-30 night: ~16 variants (load int local 433->420, vel field-wise, Vec3/array localPos, decl order, volatile S/ld, slip copy, fy/L2 split); remaining diff is frame size 0xfc vs 0xe4 (asm pointer temps share float slots in the original), missing EH-state store timing, and x87 lifetimes.
// 3506 vs 3573 bytes (2843 differing bytes). Stiction vector declaration groups reproduce target EH transitions 8,
// 0xb and 0xd before the scale, subtraction, and output stages (REA Evidence
// ev_e435fac9d046ad9215a458d11ef7434b9660e6fc42ca1f6de1e8904630099a6d). Remaining differences include stack slots
// (target asm pointer temporaries share slots with float locals), x87 lifetimes, and store scheduling.
// Tyre forces of one wheel: contact patch velocity, relaxed slip ratio/angle, Pacejka lateral and longitudinal
// force with a friction-circle limit, low-speed stiction, and the reaction applied to the car body.
// 2026-12-05 (math.h f-wrapper sweep): 2857 -> 2847 bytes, size 3509 -> 3505 (orig 3573), 553 -> 545 insdiff lines: sqrtf/sinf/cosf/atanf for 11 of 12 `(float)sqrt/sin/cos/atan(..)` sites (greedy over singles; the remaining (float)atan site stayed). Not exact.
// 2026-12-05 (asm->inline-helper sweep): inertia transform and cross as X87Xform/X87Cross calls with direct arguments (the point2/matrix2/result2 and a/b/result pointer locals were the hand-written parameter homes): insdiff --norm 547 -> 491 lines, 2847 bytes / 3505 size unchanged; WHEEL_XFORM_ROW/WHEEL_CROSS macros dropped. Not kept: X87XformT for the contact point (547, 3508), a file-local rotation helper for axle/forward (490 lines but 2854 bytes).
// 2026-12-06 (structure pass): 2847 -> 2526 bytes, size 3505 -> 3515 (orig 3573), insdiff --norm 691 -> 578 lines. Worked: `vel` and `arm` declared at first use (EH state 4 now stored right before the FUN_004204f0 call, as in the original; states 4/6/8/0xb/0xd at the original sites), `arm` as a fieldwise Vec3 declared before the body->force adds (orig sequential x,y,z stores), `ld` as an address-taken float local (original keeps the load in a stack slot; the int form is 2851 bytes). Not kept: lon z held in a float local / ref temp (lon z is read straight from the call result in the original, never stored; every form gave 2524-2827 bytes but larger size), POD arm (EH state 0xc), WheelBody::velocity as Vec3, forceinline Vec3-returning arm helper (not inlined by MSVC6), Vec3 lon at first use (extra EH state), fabs CSE variants (original re-reads fabs(lonVel) in the slip-ratio division), params.z/rest/lonN operand-order variants (no change). Left: frame 0xf0 vs 0xe4 (arm is a separate slot; the original's arm shares the hidden-return temp slot), lon z kept in the x87 stack, localPos load order, fabs(lonVel) sharing.
// 2026-12-06 (merge review): the agent's address-taken `float ld` pun (2526 bytes) was dropped as steering for a partial gain; merged without it: 3510 bytes, 2851 differing (positional), insdiff --norm 491 -> 390 changed lines.
// 2026-12-09 (iteration 105, rung 2, ~70 compiles): calls.py's three `!` rows are name-only (same addresses 0x4204f0, 0x4b5850, 0x414330); retyping r = contact - centre to ScenePoint gave 3488 bytes / insdiff 269 (worse, not kept). Kept: `lonN = (g * slipRatio) / h` (insdiff --norm 258 -> 250, bytes unchanged). Not kept (steering): a one-use `float gg = g * g` (or `ll = lonN * lonN`) puts g on the x87 stack as in the original (246/247 lines, 3512 bytes): VC6 gives the register to lonN otherwise; the original keeps g in st and lonN in [ebp-0x10]. No effect: declaration order of r/axis/tmp (all 6 orders), F/arm in own scopes, effInv/k spellings, `S->latScale * load` orders, absLon local, const-ref lon temp (297 lines). Left: lon.z read from the call result and never stored (x87 only), frame 0xf0 vs 0xe4 (original: tmp shares arm's slot at -0xcc, r/axis at -0xe4/-0xd8, operator- temp at -0xf0), ld store at [ebp-0x24], fabs(lonVel) re-read in the slip-ratio division.
// 2026-12-13 (iteration 124, rung 3b, ~75 compiles): `ld` is now a float snapshot of `load` taken inside the && condition (`*(const int*)&(ld = load) > ...`, so the load happens after the active test as in the original) and read through `ld` at 5 sites (params.z, invLoad, lonForce, latForce, k); the other 8 reads stay on the member (greedy per-site pick): 3510 -> 3499 bytes (orig 3573), 2851 -> 2512 differing, insdiff --norm 250 -> 238 lines. Mixed ld/load use is the greedy optimum, not a derived rule; it may count as steering at merge (fallback = the pre-iteration source). No effect: lon length sum spellings (3513), slipRatio/blendSpeed/relax spellings, peakLat2 operand order, (double)(float)fabs in the lat relax (325, worse). Left: localPos load/store register order, lon z in x87, frame 0xf0 vs 0xe4, fabs(lonVel) re-read.
// Merge review 2026-12-13: the `ld` snapshot assigned inside the condition and read at 5 of 13 sites chosen greedily is
// steering (cf. the 2026-12-06 review); NOT merged, source unchanged (3510 bytes, 2851 differing, 250 lines).
// 2026-12-13 (iteration 135, rung 3b, ~84 compiles): 3510 -> 3547 bytes (orig 3573), 2851 -> 2477 differing, insdiff --norm 250 -> 160 lines. Kept (natural): the load test as FloatBits(load) (an inline by-value helper: its parameter home is the original's [ebp-0x24] store, which the merged `int ld` never made); member reads of load/unk26c/body->mass/body->invMass through file-local inline getters WheelLoad/WheelUnk26c/BodyMass/BodyInvMass (the getter result is loaded first and held in st, as at every original site: params.z, unk314, latForce, effInv/k; all 11 load sites, 3542 bytes / 197 lines alone); `u = u * u; unk310 = 1.0f - u`; `(load * unk31c) * unk310 * peakLat2` (same tree, the explicit group stops VC6 reordering the chain; a direct `load` read there gives the same); `dir = slip` after the lq/len lines and `dir.x *= inv` (orig loads slip.y/z then fmul st,st(1)). No effect / worse: localPos copy spellings, fabs(lonVel) forms (fabsf/double/absLon/fabs(unk2f0): VC6 CSEs every form; the original recomputes it in the slip-ratio division and the lat relax), float ld snapshot at all sites (296-304), volatile load reads (231), Vec3 X()/Y()/Z() getters (no effect on locals), Square()/roll-product helpers, limLon inlined, effInv accumulation forms. Not kept: FloatBits(spin) in the aligning-torque sign test (reproduces the orig [ebp-0x44] store but misses its `mov eax,edx` copy and shifts later scratch registers: 197 -> 206), lon length as one expression `z*z + y*y + lx2` (175-177 lines but 12 bytes smaller: the sqrt then reuses the sum). Left: lon.z/lat.z held in x87 (orig [z,y,z] stack), fabs(lonVel) re-reads, len fstp/fld reload, held spin product in the final torque, localPos load order.
// Merge review 2026-12-13: the one-use FloatBits/BodyMass/BodyInvMass/WheelUnk26c helpers are steering and were not merged; the load getter became the member Wheel::Load() (all 11 reads). Merged: 250 -> 179 lines (3510 -> 3536 bytes); the agent's full form was 160.
// 2026-12-14 (iteration 149, rung 3b, ~12 compiles): lon length as `lx2 = x*x; lonLen2 = y*y + z*z + lx2` in one expression (sqrt argument spelling has no effect): 3536 -> 3524 bytes (orig 3573), 2853 -> 2826 differing, insdiff --norm 179 -> 176 lines (373 -> 370 raw). Not kept (steering): double zv/yv for the compare (3548 bytes, 2795 differing, 373 lines), also in the sqrt/scale (3541, 2775, 376); lat length as one expression (373 lines). Left: lon.z/lon.y held in x87 straight from the call result, ld copy store at the load test, u/spin hunks.
// Merge review 2026-12-14 (iteration 149): NOT merged. Folding the lonLen2 assignment chain into one expression moves the size away from the original (3536 -> 3524 vs 3573) for 3 fewer lines.
// 2026-12-14 (iteration 158, rung 3b, ~42 compiles): size gap -37 -> -20: double locals for the lon components the original keeps on the FPU (`double zz = lon.z; double yy = lon.y; double xx = lon.x`, used in the lonLen2 compare only; the sqrt/normalise keep float reads), and `matrix = body->rotation;` repeated before the forward-axis WHEEL_XFORM (the original re-stores its matrix home for each block): 3536 -> 3553 bytes (orig 3573), 2853 -> 2589 differing, insdiff --norm 179 -> 169 lines. No further XFORM blocks in the original (its 4 x87 blocks are the 3 macro uses + X87Xform). Not kept: double f4 for unk2f4 in the lat relax (3531, 163 lines), fabs(-lonVel) in the slip-ratio division (reproduces the re-fabs but adds an fchs: 3541), double xx also in the sqrt (3548, 2515 differing, 171), zz/yy in the sqrt/normalise (3538-3555, 170-207 lines), u-expression operand orders (canonicalised, no effect), const-ref/field-wise lon copies (EH state change). Left: z copy store before the compare (orig reads z straight from the call result), ld store at the load test, fabs(lonVel) re-reads in slip-ratio and lat relax, spin sign-test copy, u den-first order.
// 2026-12-14 merge review: kept the per-block `matrix = body->rotation;` re-store (the original re-homes the matrix before each asm block, as the existing code already does for the second block): 3536 -> 3539, 2853 -> 2821, insdiff 179 -> 176. Dropped the one-use `double zz/yy/xx` widening copies (steering; 3553 / 2589 / 169 saved as leads/wheel_updateforces_doublecopies_3553.cpp).
// 2026-12-17 (iteration 256, math-level sweep): the seven sqrtf sites back to (float)sqrt kept (2870 -> 2845, 3532 -> 3536 B); fabsf at the eleven (float)fabs sites: no change.
// 2026-12-17 (iteration 257, structure, ~50 compiles + ~30 testbed compiles): 3536 -> 3553 B (orig 3573), 2845 -> 2280 differing, raw insdiff -/+ lines 577 -> 512, --norm 129 -> 108. Kept: (1) FloatBits(Load()) at the load test and FloatBits(spin) at the aligning-torque sign test (both sites now the original's instructions and homes: [ebp-0x24] / [ebp-0x44] stores plus the register copy); (2) the force/torque update as WheelAddForceAt(body, F, contact) (the W5_AddForceAt / AddWorldForce shape of the other body TUs): arm is the helper's own local, so it shares -0xcc with the call temporaries and tmp, r/axis/op- temp land at -0xe4/-0xd8/-0xf0 and the frame is the original's 0xe4 (was 0xf0); (3) `contact` declared after localPos (EH states 2/3 now in the original's slot order; same bytes); (4) the stiction length/scale through a file-local Normalize(dir) returning the length (fixes the dir.y/dir.z `fld; fmul st,st(1)` form and the late `fstp st(0)` of inv; costs the slip.z `fst` -> fstp/fld). Not kept: FloatBits(rest) (2381 -> 2402); limLon assigned inside the compare (`fabs(..) < (limLon = ..)`, 2373, fcompp form); bool declaration order (no effect: the latStick/lonStick bytes stay swapped, a slot tie); Scale(dir, inv) or a DivideBy(dir, len) helper (no change); SpinMomentum(this) getter for the final torque product (steer term then loads first, 2364, worse); sqrtf at the len site (no change). Lead (not kept, raw worse): all three asm blocks as per-call homes (X87XformT for the contact point + a WheelRotate(result, point, matrix) helper around WHEEL_XFORM, or the same as scoped locals: identical bytes) -- the original's blocks do have their own homes (block 1 matrix/trans/point/result at -0x34/-0x24/-0x14/-0x20, blocks 2/3 at -0x20/-0x34/-0x24) and with Normalize this gives 3565 B / 1861 differing with --norm 108, but the small-slot groups then tie differently (frame 0xe8, latStick splits to -0x21) and raw rises to 748. Lon block lead: `(double)lon.z * lon.z + (double)lon.y * lon.y + lon.x * lon.x < 0.0001f` with the sqrt on float products reproduces the original's [z,y,z] stack, the x*x temp at [ebp-0x14] and the recomputed sqrt sum exactly (3554 B, 1786 differing) but compares against a QWORD constant (orig `fcomp DWORD` 0x4e1ee0); every float-typed spelling tried in a VC6 testbed (casts, float/double Sq helpers, `(t = ..) < k`, static/extern const operand) either pops the conversion temps before the compare or merges the products: not kept (wrong constant). Data: 0x4e1edc 0.01 / 0x4e1ee0 0.0001 / 0x4e1ee4 0.001 are named constants of this TU (0.0001 also exists as this TU's literal at 0x4e1f24, 0.001 as the shared literal 0x4e1398). Left: lon block, fabs(lonVel) recomputed in the slip-ratio division and the lat blend (testbed: VC6 CSEs every fabs spelling, named local, inline helper and the address-taken form), lat relax `fst` member hold, u (1.5707964 - limit) computed first and held, unk26c loaded first, localPos y-first copy, final spin product held to the end, bool slot tie.
// 2026-12-23 (iteration 313): DotZYX at the camber, camber-sign and stiction dots: 3561 bytes unchanged, 1800 -> 1799
// differing, raw insdiff 472 -> 460, x87check unchanged (8 differ). Open, by size (-12): fabs(lonVel) recomputed by the
// original in both divisions (-5, -4), body->mass / invMass and len (fstp; fld) loaded / held earlier in the stiction block,
// the steer product held to the end (-2). Same code as base: Scale for the normalisations, effInv / torqueB / Normalize
// spellings.
// 2026-12-20 (iteration 282, 1 compile, not kept): the shared-length lever on the lon block: `lon.SquaredLength()` in the compare
// and in the sqrt (the matched AIDriver::FUN_0049d720's repeated dir.Length() gives the original's spilled x*x and held [y, z]): here
// VC6 CSEs the whole sum (no recompute in the else arm, the x*x spill and [z, y, z] holds do not appear): 2280 -> 2388 differing,
// 3553 -> 3539 B, raw 512 -> 513. x87check unchanged (0 regrouped).
// 2026-12-23 (iteration 313): the body is the CarBody (include/unk_41b9e0.h; was the WheelBody view, same bytes), and both fabs(alpha) of the limit block are doubles (no float cast):
// 3561 -> 3567 bytes (original 3573); x87check unchanged (8 differ). Previous lines: commit ecb20a48. Refused: the sums latLen2, blendSpeed and the lonSlipState step as single expressions
// (x87check 8 -> 14); fabs(lonVel) as a double in slipRatio and blendSpeed (3565 bytes, but x87check 11); `latVel / (fabs(lonVel) + 0.01f)` without the float cast (3555, x87check 9).
// 2026-12-23 (iteration 318): 3567 -> 3563 bytes (original 3573), 1839 -> 1278 differing, raw insdiff 463 -> 115, frame 0xe4, x87check 8 -> 0 of 80.
// Previous lines: commit 66df2da8. The 8 x87check events were one tree with other local names (--locals: only the store order of
// 0x304). What moved it: Abs() in the products against double fabs() in the quotients; the slip states kept unrounded (no float
// cast on the relaxation target); own operand homes per x87 block; lonN / rest merged into lonForce / latForce; peakLon * 9.81f
// written twice; the length of slip taken before the copy; sqrtf at all seven sites again (its extra copy entry puts
// `mov edx,[comb]` before the fcomp, traced), which was worse while the rest was wrong.
// Merged in review (same day): CarBody::Mass() / InvMass(), and the locals target / range / lonSlipForce listed below: the original computes these values ahead of the expressions that use them and
// holds range on the x87 stack to the end, so they are statements of their own. 3573 bytes (the exact size), 41 differing.
// LEAD: a third getter, Wheel::InvRadius(), gives 27, but three new declarations in these headers flip FUN_004a2440 (src/winmain.cpp, tie by symbol count; any two do not).
// Leads, measured, as the agent reported them:
// - Getters Wheel::InvRadius(), CarBody::Mass(), CarBody::InvMass() (headers): the loads of the stiction block and of the lateral force.
// - One-use locals: `float target` (the relaxation target), `float range = 1.5707964f - limit`, `float lonSlipForce`.
//   With the getters and all three: 3573 bytes (the exact size), 27 differing, raw insdiff 38, every stack slot the original's.
// - Left then: the two x87 pops of the lon test come before the fcomp (the float conversion ends an expression; without it the
//   compare is `fld k; fcompp`, or has a QWORD constant), and operand-order ties that move with the symbol numbers.
void Wheel::UpdateForces()
{
    rollRadius = tireRadius;
    CarBody* body = car->body;
    value = 0.0f;
    slipAngle = 0.0f;
    lonSlipSpeed = 0.0f;
    latSlipSpeed = 0.0f;
#if 0 // 2026-12-17 (iteration 257): the load test reads the bits through FloatBits (its by-value parameter home is the original's [ebp-0x24] store and `mov ecx,edx` copy). Old lines:
    int ld;
    if (active != 0 && (ld = *(const int*)&load) > *(const int*)&kMinLoad) {
#endif
    if (active != 0 && FloatBits(Load()) > *(const int*)&kMinLoad) {
#if 0 // 2026-12-17 (iteration 257): contact is declared after localPos (ehcheck: the original's EH state 2 is localPos at -0xc0, state 3 contact at -0x98). Old line:
        Vec3 lat, lon, contact;
#endif
        Vec3 lat, lon;

        // Contact point and its velocity in world space.
        Vec3 localPos, contact;
        localPos = position; // 2026-12-15 (iteration 237): SceneNode::position (was `*(Vec3*)position`)
        X87XformT(&contact.x, &localPos.x, body->local.m, &body->position.x);
        Vec3 vel = body->vel;
        vel += body->PointVel(contact);

        // Wheel axle and forward axis in world space.
        Vec3 axleW, forwardW;
        X87Rotate(&axleW.x, Axle(), body->local.m); // 2026-12-15 (iteration 237): the rows of SceneNode::local (were the axle / forward / up arrays)
        X87Rotate(&forwardW.x, Forward(), body->local.m);

        // Ground-plane directions: longitudinal = axle x normal, lateral = normal x forward.
        lon = CrossProduct(axleW, normal);
        // 2026-12-22 (iteration 312): y and z held as doubles for the compare, as the exact TriCollector normalisations (src/unk_418760.cpp); the square root sums the members again:
        // the original's [z, y, z] x87 stack and x * x temp at [ebp-0x14]. 3553 -> 3561 bytes (original 3573), 2280 -> 1800 differing. Open: the original pops
        // the two held values after the fcomp, this one before it. Previous lines: commit 8b843699.
        // 2026-12-23 (iteration 318): the held doubles are the converted operands themselves. Still open: the two pops.
        if ((float)((double)lon.z * lon.z + (double)lon.y * lon.y + lon.x * lon.x) < kMinLengthSq) {
            lon = forwardW;
        } else {
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt at the seven sqrtf sites (iteration 43 had sqrtf): 3532 -> 3536 B (orig 3573), 2870 -> 2845 differing. Old line:
            float inv = 1.0f / sqrtf(lon.y * lon.y + lon.z * lon.z + lx2);
#endif
            float inv = 1.0f / sqrtf(lon.y * lon.y + lon.z * lon.z + lon.x * lon.x);
            lon.x = inv * lon.x;
            lon.y = inv * lon.y;
            lon.z = inv * lon.z;
        }
        lat = CrossProduct(normal, forwardW);
        float latLen2; latLen2 = lat.y * lat.y; latLen2 = lat.x * lat.x + latLen2; latLen2 = latLen2 + lat.z * lat.z;
        if (latLen2 < kMinLengthSq) {
            lat = *(Vec3*)Up() * body->local;
        } else {
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt at the seven sqrtf sites (iteration 43 had sqrtf): 3532 -> 3536 B (orig 3573), 2870 -> 2845 differing. Old line:
            float inv = 1.0f / sqrtf(latLen2);
#endif
            float inv = 1.0f / sqrtf(latLen2);
            lat.x = inv * lat.x;
            lat.y = inv * lat.y;
            lat.z = inv * lat.z;
        }

        // Camber sine (signed) from the axle against the ground lateral direction.
        float cq = DotZYX(axleW, lat);
        float c = (float)fabs(cq);
        if (!(c < 1.0f)) {
            c = 1.0f;
        }
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt at the seven sqrtf sites (iteration 43 had sqrtf): 3532 -> 3536 B (orig 3573), 2870 -> 2845 differing. Old line:
        float camber = sqrtf(1.0f - c * c);
#endif
        float camber = sqrtf(1.0f - c * c);
        if (DotZYX(axleW, normal) > 0.0f) {
            camber = -camber;
        }

        // Load dependent tyre coefficients from the surface block.
        WheelTyreSurface* S = surface;
        float L = Load() * kLoadScale;
        float L2 = L * L;
        float stiffLat = L2 * S->p10 + L * S->p14;
        float peakLat = sinf(2.0 * atan(L / S->loadRef)) * S->peakScale;
        float stiffLon = L2 * S->p28 + L * S->p2c;
        float peakLon = L * S->p34 + S->p30;
        float peakLat2 = L * S->p3c + S->p38;
        params.z = (peakLat2 + peakLon) * Load() * 0.5f;
        float ratio = peakLon * peakLat / (peakLat2 * stiffLat);
        float invLoad = 1.0f / (Load() * peakLat2);

        // Contact velocity along the ground directions.
        float latVel; latVel = vel.x * lat.x; latVel = vel.z * lat.z + latVel; latVel = vel.y * lat.y + latVel;
        float lonVel; lonVel = vel.x * lon.x; lonVel = vel.z * lon.z + lonVel; lonVel = vel.y * lon.y + lonVel;
        slipB = latVel;
        latSlipSpeed = latVel;
        float wheelSpeed = spin * rollRadius;
        float slipSpeed0 = wheelSpeed - lonVel;
        slipA = slipSpeed0;

        // Slip ratio: direct at speed, relaxed (first order) below the stiction speed.
        float blendSpeed; blendSpeed = Abs(lonVel) * DAT_0050941c; blendSpeed = blendSpeed * lonRelaxRate; blendSpeed = blendSpeed * 2.0f;
        float slipRatio;
        if (!(blendSpeed < 1.0f)) {
            slipRatio = slipSpeed0 / fabs(lonVel);
            lonSlipState = -slipRatio;
        } else {
            if (((*(int*)&lastLonVel ^ *(int*)&lonVel) & 0x80000000) != 0) {
                lonSlipState = lonSlipState * -0.7f;
            }
            float dd = ((lonVel - wheelSpeed) - Abs(lonVel) * lonSlipState); dd = dd * DAT_0050941c; dd = dd * lonRelaxRate; lonSlipState = dd + lonSlipState;
            if (lonSlipState > 10.0f) {
                lonSlipState = 10.0f;
            } else if (lonSlipState < -10.0f) {
                lonSlipState = -10.0f;
            }
            slipRatio = -lonSlipState;
        }
        lastLonVel = lonVel;
        lonSlipSpeed = slipSpeed0;
        value = slipRatio;
        float slipRatioN = slipRatio * stiffLat / (Load() * peakLon);

        // Lateral slip tangent, relaxed in the same way.
        latSlipState = (latVel - latSlipState * Abs(lonVel)) * latRelaxRate * DAT_0050941c + latSlipState;
        if (blendSpeed < 1.0f) {
            float target = latVel / (fabs(lonVel) + 0.01f);
            latSlipState = (1.0f - blendSpeed) * target + latSlipState * blendSpeed; // the original's double is (double)0.01f
        }
        float slipTan = latSlipState;
        float alpha = atanf(slipTan);
        float latSlipN = slipTan * invLoad * peakLat;
        slipAngle = alpha;

        float t = camber * (invLoad * stiffLon);
        if (alpha >= 0.0f) {
            t = 1.0f - t;
        } else {
            t = t + 1.0f;
        }
        float latSlip;
        if (t < 0.0001f) {
            latSlip = latSlipN * 10000.0f;
        } else {
            latSlip = latSlipN / t;
        }

        float fy = Pacejka(latSlipN * S->lonPeakScale, 0.852f, 2.3f, 0.51f, -2.75f);
        if (side >= 2) {
            fy = -fy;
        }
        fy = Load() * S->latScale * fy * peakLat2;

        // Combined slip, friction circle.
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt at the seven sqrtf sites (iteration 43 had sqrtf): 3532 -> 3536 B (orig 3573), 2870 -> 2845 differing. Old line:
        float comb = sqrtf(latSlip * latSlip + slipRatioN * slipRatioN);
#endif
        float comb = sqrtf(latSlip * latSlip + slipRatioN * slipRatioN);
        combinedSlip = comb;
        float blend;
        if (comb > 6.2831855f) {
            blend = 1.0f;
        } else {
            blend = (float)((ratio + 1.0f) * 0.5f - (0.5f - ratio * 0.5f) * cos(comb * 0.5f));
        }
        float g = Pacejka(comb, 0.714f, 1.4f, 1.0f, -0.2f);
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt at the seven sqrtf sites (iteration 43 had sqrtf): 3532 -> 3536 B (orig 3573), 2870 -> 2845 differing. Old line:
        float h = sqrtf(blend * blend * slipTan * slipTan + slipRatio * slipRatio);
#endif
        float h = sqrtf(blend * blend * slipTan * slipTan + slipRatio * slipRatio);
        if (h < 0.001f) {
            h = 0.001f;
        }
        // 2026-12-23 (iteration 318): the unit components and the forces they become are the same two variables (one stack slot
        // each in the original; separate ones give a frame of 0xe8 instead of 0xe4).
        float lonForce = (g * slipRatio) / h;
        float latForce = g * g - lonForce * lonForce;
        if ((*(int*)&latForce & 0x80000000) != 0) {
            latForce = 0.0f;
        } else {
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt at the seven sqrtf sites (iteration 43 had sqrtf): 3532 -> 3536 B (orig 3573), 2870 -> 2845 differing. Old line:
            latN = sqrtf(rest);
#endif
            latForce = sqrtf(latForce);
        }
        if (!(alpha < 0.0f)) {
            latForce = -latForce;
        }
        lonForce = Load() * lonForce * peakLon;
        latForce = Load() * latForce * peakLat2 + invRadius * fy;

        // Weakens the rolling resistance terms for large slip angles.
        float limit = params.x * 1.5707964f;
        if ((float)fabs(alpha) < limit) {
            unk310 = 1.0f;
        } else {
            float range = 1.5707964f - limit; // computed before the rest of the expression in the original and held to its end
            float u = (float)fabs(latVel) * (((float)fabs(alpha) - limit) / range) / params.y;
            u = u * u;
            unk310 = 1.0f - u;
        }
        unk310 = (Load() * invFfCenteringLoad) * unk310 * peakLat2;
        unk314 = friction * invFfFrictionLoad * Load() * peakLon;
        torqueB.z = (float)fabs(sin(alpha) * latForce) * S->alignScale;
#if 0 // 2026-12-17 (iteration 257): sign test through FloatBits like the load test (the original's [ebp-0x44] home and `mov eax,edx` copy, now exact). Old line:
        if ((*(int*)&spin & 0x80000000) != 0) {
#endif
        if ((FloatBits(spin) & 0x80000000) != 0) {
            torqueB.z = -torqueB.z;
        }
        torqueB.x = 0.0f;
        torqueB.y = 0.0f;

        // Static friction at very low speed: pull the sliding velocity to zero, limited by the car's inertia.
        if (blendSpeed < 1.0f) {
            bool latStick = (float)fabs(latVel * DAT_00509418) < peakLat2 * 9.81f;
            float lonSlipForce = slipSpeed0 * DAT_00509418; // computed before the limit in the original
            bool lonStick = (float)fabs(lonSlipForce) < peakLon * 9.81f;
            if (latStick || lonStick) {
                Vec3 slip, dir;
                slip = latVel * lat;
                slip += slipSpeed0 * lon;
#if 0 // 2026-12-17 (iteration 257): length and scaling through the file-local Normalize (the original holds inv until after the z store and
      // loads dir.y/dir.z before multiplying, as the inline helper does). Old lines:
                float lq = slip.z * slip.z; lq = slip.y * slip.y + lq; lq = slip.x * slip.x + lq;
                dir = slip;
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt at the seven sqrtf sites (iteration 43 had sqrtf): 3532 -> 3536 B (orig 3573), 2870 -> 2845 differing. Old line:
                float len = sqrtf(lq);
#endif
                float len = (float)sqrt(lq);
                if (len > 0.00001f) {
                    float inv = 1.0f / len;
                    dir.x *= inv;
                    dir.y *= inv;
                    dir.z *= inv;
                }
#endif
                float len = NormalizeTo(dir, slip);
                Vec3 r, axis, tmp;
                r = contact - body->centre;
                axis = CrossProduct(r, dir);
                X87Xform((float*)&tmp, (const float*)&axis, body->inertia.m);
                X87Cross((float*)&axis, (const float*)&tmp, (const float*)&r);
                float effInv = body->InvMass() + DotZYX(axis, dir);
                float k = Load() * len / (body->Mass() * effInv * 9.81f);
                if (latStick) {
                    latForce = latForce * blendSpeed - DotZYX(dir, lat) * (1.0f - blendSpeed) * k * DAT_00509418;
                }
                if (lonStick) {
                    float r2 = (float)fabs(slipSpeed0 * DAT_00509418) / (peakLon * 9.81f);
                    float y = DotZYX(dir, lon) * k * DAT_00509418;
                    lonForce = r2 * lonForce + (1.0f - r2) * y;
                }
            }
        }

        // Output force in wheel axes and its reaction on the car body.
        forceA.x = latForce;
        forceA.y = 0.0f;
        forceA.z = lonForce;
        Vec3 F;
        F.x = lat.x * latForce + lon.x * lonForce;
        F.y = lat.y * latForce + lon.y * lonForce;
        F.z = lat.z * latForce + lon.z * lonForce;
#if 0 // 2026-12-17 (iteration 257): the body force/torque update is WheelAddForceAt (arm is the helper's local, so it shares the original's
      // -0xcc slot with the call temporaries and tmp; frame 0xf0 -> 0xe4 as the original). Old lines:
        Vec3 arm;
        body->force[0] = F.x + body->force[0];
        body->force[1] = F.y + body->force[1];
        body->force[2] = F.z + body->force[2];
        arm.x = contact.x - body->centre[0];
        arm.y = contact.y - body->centre[1];
        arm.z = contact.z - body->centre[2];
        WheelAddTorque(body->torque, CrossProduct(F, arm));
#endif
        WheelAddForceAt(body, F, contact);
        gripForce = Load() * S->grip;
    } else {
        latSlipState = lonSlipState = unk314 = unk310 = unk30c = params.z = torqueB.x = torqueB.y = torqueB.z = gripForce = forceA.x = forceA.y = forceA.z = 0.0f;
    }
    // 2026-12-23 (iteration 318): the original's constants (1 ulp above 0.981f / 0.00981f) are 0.1f * 9.81f and 0.001f * 9.81f = 0.1 g and 0.001 g; was one sum with long literals.
    float momentum = spin * tireMass * tireRadius;
    torqueB.z += steer * (0.1f * 9.81f) * momentum;
    torqueB.z += 0.001f * 9.81f * momentum;
}

// FUNCTION: RALLYTROPHY 0x46d590
// original: FUN_0046d590
static float Pacejka(float x, float B, float C, float D, float E)
{
    float bx = x * B;
    float y = (float)(E * atan(bx) + (1.0f - E) * bx);
    return (float)(sin(C * atan(y)) * D);
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// original: FUN_0046d5d0
// FUNCTION: RALLYTROPHY 0x46d5d0
// ((WheelCar*)car)->drive is used directly at both calls (no Drivetrain local); `I = 1.0f / I` reuses the inertia
// local.
// The in-branch drivetrain term adds to the inertia I, not to wheelTorque.
// History: analysis/history/unk_46c2c0.md
void Wheel::IntegrateSpin(float dt)
{
    float brakeTorque = extraTorque;
    float I = inertia;
    float wheelTorque = (torqueB.z + forceA.z) * -rollRadius;
    float driveTorque = 0.0f;
    if (touching) {
        I += ((WheelCar*)car)->drive.GetReactionTorque() * driveShare * 0.5f; // drivetrain load adds to the inertia
        driveTorque = ((WheelCar*)car)->drive.GetDriveTorque() * driveShare * 0.5f;
    }
    I = 1.0f / I;
    spin = (driveTorque + wheelTorque) * I * dt + spin;
    float f = (gripForce * rollRadius + brakeTorque) * I * dt;
    float af = (float)fabs(f);
    float as = (float)fabs(spin);
    if (af > as)
        spin = 0.0f;
    else if (*(unsigned int*)&spin & 0x80000000)
        spin = spin + f;
    else
        spin = spin - f;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x46d6f0
// SYMBOL: _$E23
typedef void Generated_46d6f0();

// FUNCTION: RALLYTROPHY 0x46d710
// SYMBOL: _$E22
typedef void Generated_46d710();
