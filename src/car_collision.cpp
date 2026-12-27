// Car collision broadphase members (0x4581f0-0x4586cf, module end pair 0x4586d0/0x4586f0).
// Formerly src/unk_4581f0.cpp.
// Map: analysis/range-4563e0.md section 2.
// 2026-12-15 (iteration 234): the full Stage first (Car::stage calls Stage::CollectNearPoint; the M2_Stage view is retired).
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
#include "col_model.h"   // 2026-12-19 (iteration 274): ColHolder (the body box is its SceneBounds)


// 2026-12-15 (iteration 203): the file-local QuerySphere (Vec3 center; float radius) is QuerySphere (include/unk_472c90.h).
// The terrain/stage object at Car+0x14fc: collects the surface triangles inside a sphere.

// 2026-12-15 (iteration 233): M2_Query is TriCollector (Car::vec1464, include/unk_418570.h; mode = limit) and the query sphere is SceneSphere
// (QuerySphere has its members: Vec3 center, float radius).
// 2026-12-15 (iteration 234): M2_Stage is the Stage (Collect = Stage::CollectNearPoint 0x4114c0).

// 2026-12-19 (iteration 274): retired: the box is the body's ColHolder SceneBounds (CarBody::attach->box: a / b at holder + 4 / + 0x10), the
// body the CarBody (position, local, attach; CollideWith 0x41d7d0 is CarBody::CollideWith, the M2_Body declaration was a phantom), the car
// the Car (body, stageRef.hits / applied / stage; vec1464 the query).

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
// 2026-12-22 (iteration 298): each arm is the plain sum `a + corner` (same value: the old `t = a; t = t + corner` adds the same two
// floats). The old t copy ranked the edge first in every sum (an inline local outranks the fields), also in the ax step whose
// two arms VC6 merges into one hoisted sum (mx starts as a copy of mn); the original loads mn first there (NOTES iteration 298).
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

// 2026-12-25 (iteration 361): Scale is gone, nothing called it (same bytes). Previous lines: commit a957b479.

// Registers the car's world box (the body's local box, enlarged, rotated into the world) with the stage.
// FUNCTION: RALLYTROPHY 0x4581f0
// 2026-12-22 (iteration 309): 24 -> 0, exact (923 bytes), one fakematch. Traced: the first scheduling window (81 entries from the start of the
// function) ended at the fld of ay[1] but already held trans's add and store. In the original both come after that fld and issue in the
// idle integer slots behind `fmul [ebp-0x48]` in the next window. So the operand pointers belong to the transform, and the window needs two more entries
// without code before ay[1]: h's EH marker (declared with mn and mx) and one x87 copy (op 162), here from the parentheses in the lo.y line.
// Previous lines: commit ce65cf7e.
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
    // window, so that it ends at the fld before `ay[1] *=` as in the original (comment above). Previous line: commit ce65cf7e.
    lo.y = (lo.y - 1.5f);
    lo.z -= 1.0f;
    hi.x += 1.0f;
    hi.y += 1.0f;
    hi.z += 1.0f;
    Vec3 ax(matrix->Row(0));
    Vec3 ay(matrix->Row(1));
    Vec3 az(matrix->Row(2));
    // 2026-12-22 (iteration 309): mn, mx and h declared together here, the operands of the transform just before it.
    // Previous lines: commit ce65cf7e.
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
    // 2026-12-22 (iteration 308): the limit after the erase, sphere and box through the query's setters (include/unk_418570.h): 67 -> 24 differing
    // bytes, the whole query tail now equals the original. Previous lines: commit a913c86d.
    q->hits.erase(q->hits.begin(), q->hits.end());
    q->limit = 0x11;
    nearbyQuery.SetSphere(&sphere);
    // 2026-12-22 (iteration 309): the corners are Vec3 members now and assigned here (through SetBox: 911 bytes). Previous line: commit ce65cf7e.
    q->mn = mn;
    q->mx = mx;
    stage->CollectNearPoint(q, &sphere);
}

// Tests this car against another: when the bodies are close enough and their boxes overlap, both count a hit.
// original: FUN_00458590
// FUNCTION: RALLYTROPHY 0x458590
// Box locals are typed `M2_Box*` (the +4 comes from passing `box->lo`), and `a` is declared before `b`.
// History: analysis/history/car_collision.md
// 2026-12-19 (iteration 274): the bodies are the Cars' CarBody, the boxes the holders' SceneBounds, the counts Car::stageRef.hits (M2_Car /
// M2_Body / M2_Box retired; previous lines `M2_Car* v = (M2_Car*)this;`, `M2_Body* a = v->body;`, `M2_Body* b = ((M2_Car*)other)->body;`,
// `Vec3 d = *(Vec3*)a->pos;`, `d -= *(Vec3*)b->pos;`, `M2_Box* boxA = a->box;`, `M2_Box* boxB = b->box;`,
// `if (FUN_004ad1d0(boxA->lo, boxB->lo, a->mat[0], b->mat[0], a->pos, b->pos)) {`, `v->hits++;`, `((M2_Car*)other)->hits++;`: commit 893319e).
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
            // 2026-12-19 (iteration 272): CollideWith (previous line `if (a->FUN_0041d7d0(b, 1)) {`: commit 3ac94a9).
            if (a->CollideWith(b, 1)) {
                bodyHits++;
                other->bodyHits++;
            }
        }
    }
    return 0;
}

// Applies the collisions counted since the last call to the body.
// FUNCTION: RALLYTROPHY 0x458690
// original: FUN_00458690
// 2026-12-19 (iteration 274): Car::stageRef (M2_Car retired; previous lines `M2_Car* v = (M2_Car*)this;`, `if (v->hits > 0) {`,
// `v->applied = 1;`, `body->ResolveContacts(this, v->stage);`, `v->hits = 0;`: commit 893319e).
void Car::ApplyCarCollisions()
{
    if (bodyHits > 0) {
        hitsApplied = 1;
        CarBody* body = this->body;
        // 2026-12-19 (iteration 272): ResolveContacts (previous line `body->FUN_0041fc60(this, v->stage);`: commit 3ac94a9).
        body->ResolveContacts(this, stage);
        body->Integrate();
        bodyHits = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4586d0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4586f0
// SYMBOL: _$E22
