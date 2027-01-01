// Collisions of a car: the stage geometry near it, and contacts with other cars.
// The full Stage first: Car::stage calls Stage::CollectNearSphere.
#include "stage.h"
#include "car.h"
#include "race.h"
#include "snow_fall.h"
#include "col_model.h"   // ColHolder (the body box is its SceneBounds)
#include "x87_xform.h"

// Adds the edge `e` to the lower or upper corner of the box, per component, by the sign bit of `e`.
// Each arm must stay the plain sum `a + corner` for the match.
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

// Collects the stage geometry near the car into nearbyQuery: takes the body's local box, enlarged by 1 on each side and
// by 1.5 below, rotates it into the world, and queries the stage with its bounding sphere and corners.
// FUNCTION: RALLYTROPHY 0x4581f0
// History: analysis/history/car_collision.md
void Car::CollectNearbyGeometry()
{
    CarBody* body = this->body;
    const SceneTransform* matrix = &body->local;
    ColHolder* box = body->attach;
    Vec3 lo(box->box.min);
    Vec3 hi(box->box.max);
    lo.x -= 1.0f;
    // fakematch: 2026-12-22: redundant parentheses; they move the end of a scheduling window to where the original has
    // it, before `ay[1] *=`.
    lo.y = (lo.y - 1.5f);
    lo.z -= 1.0f;
    hi.x += 1.0f;
    hi.y += 1.0f;
    hi.z += 1.0f;
    Vec3 ax(matrix->Row(0));
    Vec3 ay(matrix->Row(1));
    Vec3 az(matrix->Row(2));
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
    X87XformT(&mn.x, &lo.x, matrix->m, &body->position.x);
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
    q->hits.erase(q->hits.begin(), q->hits.end());
    q->limit = 0x11;
    nearbyQuery.SetSphere(&sphere);
    q->mn = mn;
    q->mx = mx;
    stage->CollectNearSphere(q, &sphere);
}

// Tests this car against `other`: when the bodies are at most 31.6 m apart (1000 is the square), their boxes overlap
// and CarBody::CollideWith finds contacts, both cars count a hit. Always returns 0.
// `a` must be declared before `b` for the match.
// FUNCTION: RALLYTROPHY 0x458590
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

// Resolves the contacts of the hits counted since the last call, and moves the body on.
// FUNCTION: RALLYTROPHY 0x458690
void Car::ApplyCarCollisions()
{
    if (bodyHits > 0) {
        hitCarOrSign = 1;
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
