// Car collision broadphase members (0x4581f0-0x4586cf, module end pair 0x4586d0/0x4586f0).
// Map: analysis/range-4563e0.md section 2.
// The full Stage first: Car::stage calls Stage::CollectNearPoint.
#include "net_session.h"   // before rallytrophy.h (stage.h includes it): the full NetSession
#include "stage.h"
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "car_particles.h"
#include "car_debris.h"
#include "snow_fall.h"
#include "rain_effect.h"
#include "rallytrophy.h"
#include "col_model.h"   // ColHolder (the body box is its SceneBounds)

// Transforms *point by the rotation *matrix (rows 0x10 apart), adds *trans and stores the result in *result.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define M2_TRANSFORM_ADD() \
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

// Adds the edge e to the lower or upper corner of the box, per component, by the sign bit of e.
// Each arm is the plain sum `a + corner`: a copy (`t = a; t = t + corner`) would rank the edge first in every sum, also in
// the ax step whose two arms VC6 merges into one hoisted sum; the original loads mn first there (NOTES-log.md, iteration 298).
inline void Extend(const Vec3& e, Vec3& mn, Vec3& mx)
{
    unsigned int sign = 0x80000000;
    unsigned int sx = *(unsigned int*)&e.x;
    float a = e.x;
    if (sign & sx) mn.x = a + mn.x; else mx.x = a + mx.x;
    unsigned int sy = *(unsigned int*)&e.y;
    float b = e.y;
    if (sign & sy) mn.y = b + mn.y; else mx.y = b + mx.y;
    unsigned int sz = *(unsigned int*)&e.z;
    float c = e.z;
    if (sign & sz) mn.z = c + mn.z; else mx.z = c + mx.z;
}

// Registers the car's world box (the body's local box, enlarged, rotated into the world) with the stage.
// FUNCTION: RALLYTROPHY 0x4581f0
// Exact (923 bytes), one fakematch; the first scheduling window needs two more entries without code before ay[1]: h's EH
// marker (declared with mn and mx) and one x87 copy, from the parentheses in the lo.y line.
// History: analysis/history/car_collision.md
void Car::CollectNearbyGeometry()
{
    CarBody* body = this->body;
    const SceneTransform* matrix = &body->local;
    ColHolder* box = body->attach;
    Vec3 lo(box->box.min);
    Vec3 hi(box->box.max);
    lo.x -= 1.0f;
    // fakematch: 2026-12-22 (iteration 309): `lo.y -= 1.5f;` with redundant parentheses. They leave one x87 copy entry in the scheduling
    // window, so that it ends at the fld before `ay[1] *=` as in the original (comment above).
    lo.y = (lo.y - 1.5f);
    lo.z -= 1.0f;
    hi.x += 1.0f;
    hi.y += 1.0f;
    hi.z += 1.0f;
    Vec3 ax(matrix->Row(0));
    Vec3 ay(matrix->Row(1));
    Vec3 az(matrix->Row(2));
    // mn, mx and h are declared together here, the operands of the transform just before it.
    Vec3 mn, mx, h;
    ax.x *= hi.x - lo.x;
    ax.y *= hi.x - lo.x;
    ax.z *= hi.x - lo.x;
    ay[0] *= hi.y - lo.y;
    ay[1] *= hi.y - lo.y;
    ay[2] *= hi.y - lo.y;
    az[0] *= hi.z - lo.z;
    az[1] *= hi.z - lo.z;
    az[2] *= hi.z - lo.z;
    const float* trans = &body->position.x;
    const float* point = (const float*)&lo;
    float* result = (float*)&mn;
    {
        M2_TRANSFORM_ADD();
    }
    mx = mn;
    Extend(ax, mn, mx);
    Extend(ay, mn, mx);
    Extend(az, mn, mx);
    h.x = mx.x - mn.x;
    h.y = mx.y - mn.y;
    h.z = mx.z - mn.z;
    h *= 0.5f;
    float r = h.Length();
    h += mn;
    SceneSphere sphere;
    sphere.center = h;
    sphere.radius = (float)r;
    TriCollector* q = &nearbyQuery;
    // The limit after the erase, sphere and box through the query's setters.
    q->hits.erase(q->hits.begin(), q->hits.end());
    q->limit = 0x11;
    nearbyQuery.SetSphere(&sphere);
    // The corners are Vec3 members, assigned here (through SetBox: 911 bytes).
    q->mn = mn;
    q->mx = mx;
    stage->CollectNearPoint(q, &sphere);
}

// Tests this car against another: when the bodies are less than 31.6 m apart (1000 = its square), their boxes overlap and
// CarBody::CollideWith finds contacts, both count a hit. Always returns 0.
// FUNCTION: RALLYTROPHY 0x458590
// `a` is declared before `b`.
// History: analysis/history/car_collision.md
int Car::CollideWithCar(Car* other)
{
    CarBody* a = body;
    CarBody* b = other->body;
    Vec3 d = a->position;
    d -= b->position;
    float q = d.z * d.z;
    q = d.y * d.y + q;
    q = d.x * d.x + q;
    if (q <= 1000.0f) {
        ColHolder* boxA = a->attach;
        ColHolder* boxB = b->attach;
        if (BoxesOverlap(&boxA->box.min.x, &boxB->box.min.x, a->local.m, b->local.m, &a->position.x, &b->position.x)) {
            if (a->CollideWith(b, 1)) {
                bodyHits++;
                other->bodyHits++;
            }
        }
    }
    return 0;
}

// Resolves the contacts that the hits counted since the last call left, and moves the body on.
// FUNCTION: RALLYTROPHY 0x458690
void Car::ApplyCarCollisions()
{
    if (bodyHits > 0) {
        hitsApplied = 1;
        CarBody* body = this->body;
        body->ResolveContacts(this, stage);
        body->Integrate();
        bodyHits = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4586d0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4586f0
// SYMBOL: _$E22
