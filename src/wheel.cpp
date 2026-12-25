// Wheel (0x46c2c0-0x46d6ef, vtable 0x4e1ee8): one tyre of a Car. Map: analysis/range-46a8a0.md section 4.
// Formerly src/unk_46c2c0.cpp.
#include "car.h"
#include "race.h"
#include "x87_xform.h"
#include "x87_cross.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "drivetrain.h"
#include "wheel.h"
#include "cross_product.h"
#include "car_body.h"
#include <math.h>
#include <string.h>


// The Car as IntegrateSpin sees it: the drivetrain at +0xdb8.
// 2026-12-24 (iteration 343): WheelCar was the Car. Previous lines: commit 8124cf5a.

// From the tyre-force draft:
// Wheel (0x46c2c0-0x46d6ef): the tyre force model. Map: analysis/range-46a8a0.md section 4.
// Only UpdateForces (0x46c790) and the Pacejka helper (0x46d590) are written here; the other functions of the file
// live in the same source in the original (address order).
#ifdef RT_LAYOUT_CHECKS
typedef char AssertWheelLoad[offsetof(Wheel, load) == 0x2ac ? 1 : -1];
typedef char AssertWheelF32c[offsetof(Wheel, driveShare) == 0x32c ? 1 : -1];
typedef char AssertWheelF264[offsetof(Wheel, tireRadius) == 0x264 ? 1 : -1];
typedef char AssertWheelF28c[offsetof(Wheel, latSlipVelocity) == 0x28c ? 1 : -1];
#endif
// 2026-12-24 (iteration 345): defined here (were in unk_45ad10.cpp, which writes them; the .bss order says this unit). Previous lines: commit e4b59d99.
float g_physicsStep;                    // 0x50941c: runtime relaxation scale
float g_physicsRate;                    // 0x509418: runtime friction scale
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
// 2026-12-23 (iteration 319): summed x, y, z as Vec3::SquaredLength() does (VC6 orders the terms by symbol number; z, y, x gives the
// wrong load order at the camber sign). Was DotZYX. Previous lines: commit 73a3db46.
static inline float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// 2026-12-23 (iteration 319): squared length through the accessors, the spelling of the exact Car::UpdateCheckpoints (src/unk_468720.cpp).
// Each accessor result is a value of its own: the original holds y and z on the x87 stack until after the compare. Read directly
// (v.x * v.x ...) the products are shared with the square root's sum and the held values are gone.
// fakematch: 2026-12-25 (iteration 361, untagged until now): the accessors are used for the bytes only; with Vec3::SquaredLength() UpdateForces is 3567 bytes long and 2127 differ.
static inline float LengthSq(const Vec3& v) { return v.X() * v.X() + v.Y() * v.Y() + v.Z() * v.Z(); }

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

// 2026-12-25 (iteration 361): SetVector is gone, a plain Vec3 assignment (same bytes). Previous lines: commit a957b479.
// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours and used once, for the order z, y, x; `tireForce = Vec3(0, 0, 0)` gives 2 differing bytes.
static inline void ClearVector(Vec3& v)
{
    v.z = 0;
    v.y = 0;
    v.x = 0;
}

// FUNCTION: RALLYTROPHY 0x46c2c0
// tireForce is cleared by ClearVector (z, y, x).
// History: analysis/history/wheel.md
Wheel::Wheel()
{
    // 2026-12-15 (iteration 237): SceneNode::AttachTo / id (were the TireObject view's SetParent / flags), name and id of the base
    // (were Name() and unk8)
    tire.AttachTo(this);
    tire.lightMask = 0x7f;
// 2026-12-15 (iteration 222): plain std::string assignment (was a WheelNameString view: strlen, out-of-line Grow, memcpy,
// terminator); VC6 keeps _Grow out of line and expands the rest exactly as the original.
    name = "tire null obj";
    lightMask = 0;
    invFfCenteringLoad = invFfFrictionLoad = 0.0004f;
    ffFrictionOffset = 1.5f;
    ffCenteringOffset = 2.0f;
    roughness = 0;
    Reset();
    normal = Vec3(0, 1.0f, 0);
    driven = 0;
    active = 0;
    ClearVector(tireForce);
    surface = 0;
    brakeDamage = 0;
    steerDamage = 0;
    groundClearance = 0.3f;
}

// FUNCTION: RALLYTROPHY 0x46c400
// SYMBOL: ??_GWheel@@UAEPAXI@Z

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
    tire.UpdateBoundsFromMesh();
    tire.name = "tire mesh";
}

static inline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }
static inline float WrapAngle(float x) { return (float)fmod(x, 6.2831854820251465); }

// FUNCTION: RALLYTROPHY 0x46c550
// 2026-12-24 (iteration 341): plain sums on the member (was a volatile store). Previous lines: commit a8c87605.
// The volatile pre-fmod store and nested result assignment preserve the target store order; see
// docs/analysis/wheel-spin-matrix.md.
void Wheel::UpdateSpinMatrix(float dt)
{
    angle += dt * spin;
    angle = WrapAngle(angle);
    RawMatrix steerMatrix;
    RawMatrix spinMatrix;
    steerMatrix.SetIdentity();
    steerMatrix.FromAxisAngle(Vec3(0, 0, 1.0f), steerDamage * 0.0872664675116539f);
    spinMatrix.FromEuler(angle, 0, 0);
    tire.local.Multiply(&steerMatrix, &spinMatrix); // 2026-12-15 (iteration 237): SceneNode::local (was the view's matrix)
}

// FUNCTION: RALLYTROPHY 0x46c6b0
// 2026-12-24 (iteration 341): the vectors are cleared and set as Vec3 (was a volatile store). Previous lines: commit a8c87605.
// original: FUN_0046c6b0
// Evidence: ev_0c15dff8d085af1e417247cb7b4733d3841de445d06b0ae4852cb5506bd89e1e
// Pin the first three stores before the shared 1.0f constant load.
void Wheel::Reset()
{
    // 2026-12-24 (iteration 340): only the x store needs the volatile cast. Previous lines: commit 2e8ec187.
    SetZero(tireForce);
    SetZero(dragForce);
    unk27c = 0;
    brakingTorque = 0;
    spin = 0;
    lonSlipVelocity = 0;
    latSlipVelocity = 0;
    load = 0;
    angle = 0;
    active = 0;
    rollingResistance = 0;
    params.z = 0;
    driveShare = 1.0f;
    normal = Vec3(0, 1.0f, 0);
    surface = 0;
    unk30c = 0;
    ffCentering = 0;
    ffFriction = 0;
    latSlipState = 0;
    lonSlipState = 0;
    lastLonVel = 0;
    lonSlipRatio = 0;
    slipAngle = 0;
    lonSlipSpeed = 0;
    latSlipSpeed = 0;
    params.x = 0.005f;
    params.y = 2.0f;
}

// The bits of a float through a by-value parameter (the same helper as triangle_projection.cpp's): VC6 stores the parameter home and
// compares a register copy, as at the original's load and spin tests.
// |x| as a float (2026-12-23, iteration 318). The products with |lonVel| use it, the two quotients take the double fabs: the
// original evaluates fabs(lonVel) again at both divisions.
static inline float Abs(float x) { x = (float)fabs(x); return x; }
static inline int FloatBits(float f) { return *(int*)&f; }
// result = a * s + b * t. The components are read before the first store, so result may be a or b.
// fakematch: 2026-12-23 (iteration 319): used once. The original loads lat / lon before the forces in all three sums, so their operands are
// not the numbered fields of lat / lon but copies; the plain expression per component gives 28 differing lines instead of 0.
static inline void Combine(Vec3& result, const Vec3& a, float s, const Vec3& b, float t)
{
    float ax = a.x, ay = a.y, az = a.z;
    float bx = b.x, by = b.y, bz = b.z;
    result.x = ax * s + bx * t;
    result.y = ay * s + by * t;
    result.z = az * s + bz * t;
}
// The force f applied at the world point p: added to the body force, and f x (p - centre) to the torque (the shape of
// W5_AddForceAt in car_physics.cpp and AddWorldForce in car_body.cpp; arm is the helper's own local).
// 2026-12-23 (iteration 313): on the CarBody with vector operators (was WheelBody float arrays and a WheelAddTorque helper, same bytes). Previous lines: commit ecb20a48.
static inline void WheelAddForceAt(CarBody* b, const Vec3& f, const Vec3& p)
{
    Vec3 arm;
    b->force += f;
    arm = p;
    arm -= b->centre;
    b->torque += CrossProduct(f, arm);
}
// FUNCTION: RALLYTROPHY 0x46c790
// Tyre forces of one wheel: contact patch velocity, relaxed slip ratio/angle, Pacejka lateral and longitudinal
// force with a friction-circle limit, low-speed stiction, and the reaction applied to the car body.
// original: FUN_0046c790
// 2026-12-23 (iteration 319): EXACT (3573 bytes, 41 -> 0). Previous lines: commit 73a3db46. The lon test goes through LengthSq() (accessors), lon's
// length is summed into a local before the reciprocal, as lat's is; one Dot() in x, y, z order; F through Combine(); invRadius through a getter.
// Traced: own symbols are numbered in order of first mention, declarations included. `float inv = 1 / sqrt(lon...)` gave inv a number below
// lon's fields, so lon.x was loaded before inv; the length local puts the fields first, and z before y in its sum gives y the larger number.
// History: analysis/history/wheel.md
void Wheel::UpdateForces()
{
    rollRadius = tireRadius;
    CarBody* body = car->body;
    lonSlipRatio = 0.0f;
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
        X87Rotate(&axleW.x, &local.Row(0).x, body->local.m); // 2026-12-15 (iteration 237): the rows of SceneNode::local (were the axle / forward / up arrays)
        X87Rotate(&forwardW.x, &local.Row(2).x, body->local.m);

        // Ground-plane directions: longitudinal = axle x normal, lateral = normal x forward.
        lon = CrossProduct(axleW, normal);
        // 2026-12-22 (iteration 312): y and z held as doubles for the compare, as the exact TriCollector normalisations (src/unk_418760.cpp); the square root sums the members again:
        // the original's [z, y, z] x87 stack and x * x temp at [ebp-0x14]. 3553 -> 3561 bytes (original 3573), 2280 -> 1800 differing. Open: the original pops
        // the two held values after the fcomp, this one before it. Previous lines: commit 8b843699.
        // 2026-12-23 (iteration 318): the held doubles are the converted operands themselves. Still open: the two pops.
        // 2026-12-23 (iteration 319): solved: the held values are the accessor results in LengthSq().
        if (LengthSq(lon) < kMinLengthSq) {
            lon = forwardW;
        } else {
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt at the seven sqrtf sites (iteration 43 had sqrtf): 3532 -> 3536 B (orig 3573), 2870 -> 2845 differing. Old line:
            float inv = 1.0f / sqrtf(lon.y * lon.y + lon.z * lon.z + lx2);
#endif
            float lonLen2 = lon.z * lon.z + lon.y * lon.y + lon.x * lon.x;
            float inv = 1.0f / sqrtf(lonLen2);
            lon.x = inv * lon.x;
            lon.y = inv * lon.y;
            lon.z = inv * lon.z;
        }
        lat = CrossProduct(normal, forwardW);
        float latLen2; latLen2 = lat.y * lat.y; latLen2 = lat.x * lat.x + latLen2; latLen2 = latLen2 + lat.z * lat.z;
        if (latLen2 < kMinLengthSq) {
            lat = local.Row(1) * body->local;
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
        float cq = Dot(axleW, lat);
        float c = (float)fabs(cq);
        if (!(c < 1.0f)) {
            c = 1.0f;
        }
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt at the seven sqrtf sites (iteration 43 had sqrtf): 3532 -> 3536 B (orig 3573), 2870 -> 2845 differing. Old line:
        float camber = sqrtf(1.0f - c * c);
#endif
        float camber = sqrtf(1.0f - c * c);
        if (Dot(axleW, normal) > 0.0f) {
            camber = -camber;
        }

        // Load dependent tyre coefficients from the surface block.
        WheelTyreSurface* S = surface;
        float L = Load() * kLoadScale;
        float L2 = L * L;
        float stiffLon = L2 * S->lonStiffnessSquare + L * S->lonStiffnessLinear;
        float stiffLat = sinf(2.0 * atan(L / S->latStiffnessLoad)) * S->latStiffnessMax;
        float stiffCamber = L2 * S->camberStiffnessSquare + L * S->camberStiffnessLinear;
        float frictionLon = L * S->lonFrictionPerLoad + S->lonFriction;
        float frictionLat = L * S->latFrictionPerLoad + S->latFriction;
        params.z = (frictionLat + frictionLon) * Load() * 0.5f;
        float ratio = frictionLon * stiffLat / (frictionLat * stiffLon);
        float invLoad = 1.0f / (Load() * frictionLat);

        // Contact velocity along the ground directions.
        float latVel; latVel = vel.x * lat.x; latVel = vel.z * lat.z + latVel; latVel = vel.y * lat.y + latVel;
        float lonVel; lonVel = vel.x * lon.x; lonVel = vel.z * lon.z + lonVel; lonVel = vel.y * lon.y + lonVel;
        latSlipVelocity = latVel;
        latSlipSpeed = latVel;
        float wheelSpeed = spin * rollRadius;
        float slipSpeed0 = wheelSpeed - lonVel;
        lonSlipVelocity = slipSpeed0;

        // Slip ratio: direct at speed, relaxed (first order) below the stiction speed.
        float blendSpeed; blendSpeed = Abs(lonVel) * g_physicsStep; blendSpeed = blendSpeed * lonRelaxRate; blendSpeed = blendSpeed * 2.0f;
        float slipRatio;
        if (!(blendSpeed < 1.0f)) {
            slipRatio = slipSpeed0 / fabs(lonVel);
            lonSlipState = -slipRatio;
        } else {
            if (((*(int*)&lastLonVel ^ *(int*)&lonVel) & 0x80000000) != 0) {
                lonSlipState = lonSlipState * -0.7f;
            }
            float dd = ((lonVel - wheelSpeed) - Abs(lonVel) * lonSlipState); dd = dd * g_physicsStep; dd = dd * lonRelaxRate; lonSlipState = dd + lonSlipState;
            if (lonSlipState > 10.0f) {
                lonSlipState = 10.0f;
            } else if (lonSlipState < -10.0f) {
                lonSlipState = -10.0f;
            }
            slipRatio = -lonSlipState;
        }
        lastLonVel = lonVel;
        lonSlipSpeed = slipSpeed0;
        lonSlipRatio = slipRatio;
        float slipRatioN = slipRatio * stiffLon / (Load() * frictionLon);

        // Lateral slip tangent, relaxed in the same way.
        latSlipState = (latVel - latSlipState * Abs(lonVel)) * latRelaxRate * g_physicsStep + latSlipState;
        if (blendSpeed < 1.0f) {
            float target = latVel / (fabs(lonVel) + 0.01f);
            latSlipState = (1.0f - blendSpeed) * target + latSlipState * blendSpeed; // the original's double is (double)0.01f
        }
        float slipTan = latSlipState;
        float alpha = atanf(slipTan);
        float latSlipN = slipTan * invLoad * stiffLat;
        slipAngle = alpha;

        float t = camber * (invLoad * stiffCamber);
        if (alpha >= 0.0f) {
            t = 1.0f - t;
        } else {
            t = t + 1.0f;
        }
        float latSlip;
        if (t < 0.0001f) {
            // 2026-12-24 (iteration 345): the original divides (the constant has its own place in .rdata, 0x4e1f20: VC6 names an unrounded reciprocal differently). Previous lines: commit e4b59d99.
            latSlip = latSlipN / 0.0001f;
        } else {
            latSlip = latSlipN / t;
        }

        float fy = Pacejka(latSlipN * S->pneumaticOffset, 0.852f, 2.3f, 0.51f, -2.75f);
        if (index >= 2) {
            fy = -fy;
        }
        fy = Load() * S->pneumaticTrail * fy * frictionLat;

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
        lonForce = Load() * lonForce * frictionLon;
        latForce = Load() * latForce * frictionLat + InvRadius() * fy;

        // Computes ffCentering (force feedback only): weakened for large slip angles.
        float limit = params.x * 1.5707964f;
        if ((float)fabs(alpha) < limit) {
            ffCentering = 1.0f;
        } else {
            float range = 1.5707964f - limit; // computed before the rest of the expression in the original and held to its end
            float u = (float)fabs(latVel) * (((float)fabs(alpha) - limit) / range) / params.y;
            u = u * u;
            ffCentering = 1.0f - u;
        }
        ffCentering = (Load() * invFfCenteringLoad) * ffCentering * frictionLat;
        ffFriction = roughness * invFfFrictionLoad * Load() * frictionLon;
        dragForce.z = (float)fabs(sin(alpha) * latForce) * S->inducedDrag;
#if 0 // 2026-12-17 (iteration 257): sign test through FloatBits like the load test (the original's [ebp-0x44] home and `mov eax,edx` copy, now exact). Old line:
        if ((*(int*)&spin & 0x80000000) != 0) {
#endif
        if ((FloatBits(spin) & 0x80000000) != 0) {
            dragForce.z = -dragForce.z;
        }
        dragForce.x = 0.0f;
        dragForce.y = 0.0f;

        // Static friction at very low speed: pull the sliding velocity to zero, limited by the car's inertia.
        if (blendSpeed < 1.0f) {
            bool latStick = (float)fabs(latVel * g_physicsRate) < frictionLat * 9.81f;
            float lonSlipForce = slipSpeed0 * g_physicsRate; // computed before the limit in the original
            bool lonStick = (float)fabs(lonSlipForce) < frictionLon * 9.81f;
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
                float effInv = body->InvMass() + Dot(axis, dir);
                float k = Load() * len / (body->Mass() * effInv * 9.81f);
                if (latStick) {
                    latForce = latForce * blendSpeed - Dot(dir, lat) * (1.0f - blendSpeed) * k * g_physicsRate;
                }
                if (lonStick) {
                    float r2 = (float)fabs(slipSpeed0 * g_physicsRate) / (frictionLon * 9.81f);
                    float y = Dot(dir, lon) * k * g_physicsRate;
                    lonForce = r2 * lonForce + (1.0f - r2) * y;
                }
            }
        }

        // Output force in wheel axes and its reaction on the car body.
        tireForce.x = latForce;
        tireForce.y = 0.0f;
        tireForce.z = lonForce;
        Vec3 F;
        Combine(F, lat, latForce, lon, lonForce);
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
        rollingResistance = Load() * S->rollingResistance;
    } else {
        latSlipState = lonSlipState = ffFriction = ffCentering = unk30c = params.z = dragForce.x = dragForce.y = dragForce.z = rollingResistance = tireForce.x = tireForce.y = tireForce.z = 0.0f;
    }
    // 2026-12-23 (iteration 318): the original's constants (1 ulp above 0.981f / 0.00981f) are 0.1f * 9.81f and 0.001f * 9.81f = 0.1 g and 0.001 g; was one sum with long literals.
    float momentum = spin * tireMass * tireRadius;
    dragForce.z += steerDamage * (0.1f * 9.81f) * momentum;
    dragForce.z += 0.001f * 9.81f * momentum;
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
// car->drivetrain is used directly at both calls (no Drivetrain local); `I = 1.0f / I` reuses the inertia
// local.
// The in-branch drivetrain term adds to the inertia I, not to wheelTorque.
// History: analysis/history/wheel.md
void Wheel::IntegrateSpin(float dt)
{
    float brakeTorque = brakingTorque;
    float I = inertia;
    float wheelTorque = (dragForce.z + tireForce.z) * -rollRadius;
    float driveTorque = 0.0f;
    if (driven) {
        I += car->drivetrain.GetInertiaAtWheels() * driveShare * 0.5f; // drivetrain load adds to the inertia
        driveTorque = car->drivetrain.GetDriveTorque() * driveShare * 0.5f;
    }
    I = 1.0f / I;
    spin = (driveTorque + wheelTorque) * I * dt + spin;
    float f = (rollingResistance * rollRadius + brakeTorque) * I * dt;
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

// FUNCTION: RALLYTROPHY 0x46d710
// SYMBOL: _$E22
