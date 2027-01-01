// CarBody, the rigid body of a car: lifecycle, integrator, collision detection and contact response.
#include "stage.h"
#include "car_body.h"
#include "mesh_list.h"
#include "hash_map.h"
#include <string>
#include "car.h"
#include "race.h"
#include "scene_object.h"
#include "car_body_contact.h"
#include <math.h>
// Body against body collision.
#include "triangle_projection.h"
#include "col_model.h"
#include "debug_log.h"
#include "x87_xform.h"
#include "x87_cross.h"
#include "float_bits.h"
#include "dot_product.h"

HashMap g_edgePairs;  // 0x508510

// Scales a vector in place.
static inline void Scale(Vec3& v, float k)
{
    v *= k;
}

// The order of the sums in these dot products matters for the match.
// History: analysis/history/car_body.md
static inline float DotGroupYZ(const Vec3& a, const Vec3& b) { return a.x * b.x + (a.y * b.y + a.z * b.z); }
#define RECORD(DOT_B) \
    { \
        Vec3 va = SpinVelocityAt(hit); \
        Vec3 vb = other->SpinVelocityAt(hit); \
        va.x = v1.x + va.x; va.y = v1.y + va.y; va.z = v1.z + va.z; \
        vb.x = v2.x + vb.x; vb.y = v2.y + vb.y; vb.z = v2.z + vb.z; \
        Vec3 dv = va; \
        dv -= vb; \
        float dot = DotGroupYZ(dv, A->n); \
        if (*(unsigned int*)&dot & 0x80000000) { \
            hit1->tri = A; \
            hit1->pt = hit; \
            hit1->n = A->n; \
            hit1->v = dv; \
            hit1->v *= f1; \
            hit1++; \
            contactCount++; \
        } \
        if (flag != 0) { \
            dv = -dv; \
            float dot2 = DOT_B(dv, B->n); \
            if (*(unsigned int*)&dot2 & 0x80000000) { \
                hit2->tri = B; \
                hit2->pt = hit; \
                hit2->n = B->n; \
                hit2->v = dv; \
                hit2->v *= f2; \
                hit2++; \
                other->contactCount++; \
            } \
        } \
        hits++; \
    }

// History: analysis/history/car_body.md
struct CollideSphere : SceneSphere {
    // The first test, of the body's box sphere: |centre - p| <= radius + extra.
    int Contains(const float* p, float extra) const
    {
        float rr = extra + radius;
        float rr2 = rr * rr;
        float dx = center.x - p[0];
        float dy = center.y - p[1];
        float dz = center.z - p[2];
        float d2 = dx * dx; d2 = dz * dz + d2; d2 = dy * dy + d2;
        return *(int*)&d2 <= *(int*)&rr2;
    }
    // The same test between two triangles.
    int ContainsPoint(const float* p, float extra) const
    {
        float rr = extra + radius;
        float rr2 = rr * rr;
        Vec3 d(center);
        d.x -= p[0];
        d.y -= p[1];
        d.z -= p[2];
        float d2 = d.x * d.x; d2 = d.z * d.z + d2; d2 = d.y * d.y + d2;
        return *(int*)&d2 <= *(int*)&rr2;
    }
};

// FUNCTION: RALLYTROPHY 0x41ba30
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x41ba40
// SYMBOL: _$E21

// Returns a mask with bit i set if p is on the negative side of plane i (6 planes a, b, c, d).
// The indexing and operand order matter for the match.
// FUNCTION: RALLYTROPHY 0x41ba60
// History: analysis/history/car_body.md
unsigned int CarBody::PlaneMask(const float* planes, const float* p)
{
    unsigned int mask = 0;
    unsigned int bit = 1;
    for (int i = 0; i < 6; i++) {
        const float* pl = planes + 4 * i;
        float d = pl[0] * p[0] + pl[2] * p[2] + p[1] * pl[1] - pl[3];
        if (*(DWORD*)&d & 0x80000000)
            mask |= bit;
        bit <<= 1;
    }
    return mask;
}

// Zeroing with Vec3::Clear matters for the match.
// FUNCTION: RALLYTROPHY 0x41bab0
// History: analysis/history/car_body.md

CarBody::CarBody(const ModelObject* proto, float m, const Vec3* s, const Vec3* u)
{
    float inv = 1.0f / m;
    mass = m;
    vel.Clear();
    angVel.Clear();
    linMom.Clear();
    attach = 0;
    depth = 0;
    angMom.Clear();
    invMass = inv;
    SetPrincipalInertia(*(const Vec3*)s);
    Vec3* pu = &centerOfMass;
    *pu = *u;
    centre = position + centerOfMass * local;
    force.Clear();
    torque.Clear();
    force2.Clear();
    dt = 0.01f;
    torque2.Clear();
    // MeshNode derives from MeshModel at offset 0
    meshes.Insert((const MeshModel*)((ModelObject*)proto)->meshes.At(0), 0.0f);
    UpdateBoundsFromMesh();
    orientation.Init(&local);
    invInertiaWorld.m[3] = 0; invInertiaWorld.m[2] = 0; invInertiaWorld.m[1] = 0;
    invInertiaWorld.m[7] = 0; invInertiaWorld.m[6] = 0; invInertiaWorld.m[4] = 0;
    invInertiaWorld.m[11] = 0; invInertiaWorld.m[9] = 0; invInertiaWorld.m[8] = 0;
    invInertiaWorld.m[14] = 0; invInertiaWorld.m[13] = 0; invInertiaWorld.m[12] = 0;
    invInertiaWorld.m[0] = invInertiaWorld.m[5] = invInertiaWorld.m[10] = invInertiaWorld.m[15] = 1.0f;
    UpdateInertia();
    contacts = new BodyContact[0x100];
    hitPos.z = 0;
    maxImpact = 0;
    hitPos.y = 0;
    hitPos.x = 0;
    bestWork = 0;
    contactCount = 0;
    lightMask = -1;
}

// FUNCTION: RALLYTROPHY 0x41bd50
// SYMBOL: ??_GCarBody@@UAEPAXI@Z
// CarBody scalar deleting destructor

// FUNCTION: RALLYTROPHY 0x41bd70
CarBody::~CarBody()
{
    delete attach;
    delete[] contacts;
}

// FUNCTION: RALLYTROPHY 0x41be00
void CarBody::Reset()
{
    linMom.Clear();
    angMom.Clear();
    vel.Clear();
    angVel.Clear();
    force.Clear();
    torque.Clear();
    force2.Clear();
    bestWork = 0;
    maxImpact = 0;
    torque2.Clear();
    dt = 0;
    orientation.Init(&local);
    IntegrateRotation();
    contactCount = 0;
}

// FUNCTION: RALLYTROPHY 0x41bed0
void CarBody::UpdateInertia()
{
    // The inverse inertia tensor in world axes: the rotation with its rows divided by the principal moments, times the
    // transposed rotation.
    invInertiaWorld = local;
    invInertiaWorld.right.Scale(invPrincipalInertia.x);
    invInertiaWorld.up.Scale(invPrincipalInertia.y);
    invInertiaWorld.forward.Scale(invPrincipalInertia.z);
    SceneTransform t;
    const float* r = local.m;
    t.m[0] = r[0];  t.m[1] = r[4];  t.m[2] = r[8];  t.m[3] = r[3];
    t.m[4] = r[1];  t.m[5] = r[5];  t.m[6] = r[9];  t.m[7] = r[7];
    t.m[8] = r[2];  t.m[9] = r[6];  t.m[10] = r[10]; t.m[11] = r[11];
    t.m[12] = r[12]; t.m[13] = r[13]; t.m[14] = r[14]; t.m[15] = r[15];
    invInertiaWorld.Mul(t);
}

// Adds the forces (times dt) and the impulses (force2, torque2) to the momenta, clears them and computes the
// velocities.
// Scaling through a copy (Vec3 t(force)) matters for the match.
// FUNCTION: RALLYTROPHY 0x41c010
// History: analysis/history/car_body.md
void CarBody::Integrate()
{
    {
        Vec3 t(force);
        float k = dt;
        t.x *= k; t.y *= k; t.z *= k;
        linMom += t;
    }
    linMom += force2;
    {
        Vec3 t(torque);
        float k = dt;
        t.x *= k; t.y *= k; t.z *= k;
        angMom += t;
    }
    angMom += torque2;
    force.Clear(); torque.Clear(); force2.Clear(); torque2.Clear();
    vel = linMom;
    vel *= invMass;
    X87Rotate(&angVel.x, &angMom.x, invInertiaWorld.m);
}

// Damps the linear (a) and angular (b) momentum; shares per second.
// FUNCTION: RALLYTROPHY 0x41c220
void CarBody::Damp(float a, float b)
{
    linMom -= (linMom * a) * dt;
    angMom -= (angMom * b) * dt;
    vel = linMom;
    vel *= invMass;
    X87Rotate(&angVel.x, &angMom.x, invInertiaWorld.m);
}

// FUNCTION: RALLYTROPHY 0x41c390
void CarBody::UpdateDerived()
{
    Vec3 off;
    orientation.ToMatrix(local.m);
    X87Xform(&off.x, &centerOfMass.x, local.m);
    centre = position;
    centre += off;
    UpdateInertia();
    vel = linMom * invMass;
    X87Rotate(&angVel.x, &angMom.x, invInertiaWorld.m);
}

// Moves the body by one step dt: the center of mass by the velocity, the orientation by the angular velocity; the
// position follows.
// Declaring dq before the products matters for the match.
// FUNCTION: RALLYTROPHY 0x41c540
// History: analysis/history/unk_41c390.md
void CarBody::IntegrateRotation()
{
    Vec3 w = angVel;
    Vec3 off;
    X87Xform(&off.x, &centerOfMass.x, local.m);
    centre = position;
    centre += vel * dt;
    centre.x = off.x + centre.x;
    centre.y = off.y + centre.y;
    centre.z = off.z + centre.z;
    Quat dq;
    Quat* qp = &orientation;
    float py, pz, pw, px;
    // fakematch: a loop that runs once; without this block boundary between the products and their scaling the code
    // differs.
    // History: analysis/history/car_body.md
    for (int i = 0; i < 1; i++) {
        py = w.x * qp->z + w.y * qp->w - w.z * qp->x;
        pz = w.y * qp->x + w.z * qp->w - w.x * qp->y;
        pw = -(w.x * qp->x) - w.y * qp->y - w.z * qp->z;
        px = w.z * qp->y + w.x * qp->w - w.y * qp->z;
    }
    float k = dt * 0.5f;
    dq.x = k * px;
    dq.y = k * py;
    dq.z = k * pz;
    dq.w = k * pw;
    qp->x = dq.x + qp->x;
    qp->y = dq.y + qp->y;
    qp->z = dq.z + qp->z;
    qp->w = dq.w + qp->w;
    float n3 = orientation.w, n2 = orientation.z, n1 = orientation.y, n0 = orientation.x;
    float n = n3 * n3 + n2 * n2 + n1 * n1 + n0 * n0;
    if (n < 0.9999 || n > 1.0001) {
        float s = 1.0f / (float)sqrt(n);
        float* f = &orientation.x;
        f[0] = s * orientation.x;
        f[1] = s * f[1];
        f[2] = s * f[2];
        f[3] = s * f[3];
    }
    orientation.ToMatrix(local.m);
    X87Xform(&off.x, &centerOfMass.x, local.m);
    position = centre;
    position -= off;
    centre = off + position;
    UpdateInertia();
    X87Rotate(&angVel.x, &angMom.x, invInertiaWorld.m);
}

// FUNCTION: RALLYTROPHY 0x41c920
void CarBody::SetCollision(ModelObject* part)
{
    depth = part->ownBounds.min.y;
    attach = new ColHolder(part, 0);
    DEBUG_LOG("groundlevel: %f", depth);
}

// FUNCTION: RALLYTROPHY 0x41c990
void CarBody::SetSignCollision(ModelObject* part)
{
    depth = part->ownBounds.min.y;
    attach = new ColHolder(part, 0, 0);
}

// FUNCTION: RALLYTROPHY 0x41ca00
void CarBody::SetCheckpointCollision(ModelObject* part)
{
    depth = part->ownBounds.min.y;
    attach = new ColHolder(part, 0, 1);
}

// Car body against a list of triangles.

// fakematch: 2026-12-25: __forceinline; as plain inline, 1533 bytes of Collide and 5250 of CollideWith differ.
static __forceinline unsigned int VertMask(TVert* v, const FrustumPlane* pl)
{
    // A single exit matters for the match.
    unsigned int mask;
    unsigned int c = v->pad;
    if (c == 0) {
        mask = CarBody::PlaneMask(&pl[0].normal.x, &v->position.x);
        v->pad = mask | 0x100;
    } else {
        mask = c & 0x3f;
    }
    return mask;
}
// Returns the outcode bits shared by a triangle's three vertices (0 = not completely outside one plane).
// Taking the vertices as arguments matters for the match.
static inline unsigned int TriMask(TVert* v0, TVert* v1, TVert* v2, const FrustumPlane* pl)
{
    unsigned int c = ~0u;
    c &= VertMask(v0, pl);
    c &= VertMask(v1, pl);
    c &= VertMask(v2, pl);
    return c;
}

#define NEG(f) (*(unsigned int*)&(f) & 0x80000000)

static inline void Record(BodyContact*& hit, Tri* t, const Vec3& cp, const Vec3& n)
{
    hit->tri = t;
    hit->pt = cp;
    hit->n = n;
    hit++;
}

// Moves one coordinate of the lower or upper corner by the edge component e, by the sign of e.
// It must stay a macro for the match.
// History: analysis/history/car_body.md
#define EXTEND(e, mn, mx) { float len = e; if (NEG(e)) mn += len; else mx += len; }

// Collides the body's collision model with the collected track triangles: culls them by the moved box and its planes,
// then records the contacts. Returns 2 if there are any, else 0. Nothing checks their number against the 256 records.
// Don't rename the locals: their names decide stack offsets. The EXTEND macro and its body matter for the match.
// FUNCTION: RALLYTROPHY 0x41ca70
// History: analysis/history/car_body.md
int CarBody::Collide(TriCollector* q, int unused)
{
    ColHolder* b = attach;
    contactCount = 0;
    if (b == 0) {
        return 0;
    }
    const SceneBounds& box = b->box;
    Vec3 ex = local.Row(0);
    Vec3 ey = local.Row(1);
    Vec3 ez = local.Row(2);
    Vec3 mn, mx;
    // fakematch: 2026-12-24: the parentheses keep an x87 copy; without them 6 bytes differ.
    ex *= (box.max.x - box.min.x);
    ey *= (box.max.y - box.min.y);
    ez *= (box.max.z - box.min.z);
    X87XformT(&mn.x, &box.min.x, &local.Row(0).x, &position.x);
    mx = mn;
    EXTEND(ex.x, mn.x, mx.x);
    EXTEND(ex.y, mn.y, mx.y);
    EXTEND(ex.z, mn.z, mx.z);
    EXTEND(ey.x, mn.x, mx.x);
    EXTEND(ey.y, mn.y, mx.y);
    EXTEND(ey.z, mn.z, mx.z);
    EXTEND(ez.x, mn.x, mx.x);
    EXTEND(ez.y, mn.y, mx.y);
    EXTEND(ez.z, mn.z, mx.z);

    // keep the triangles whose box overlaps the body's box
    Tri* head = 0;
    Tri* tail = 0;
    Tri** it = q->hits.begin();
    Tri** end = q->hits.end();
    // The order of these stores matters for the match.
    for (; it != end; it++) {
        Tri* t = *it;
        unsigned int s = t->sel;
        unsigned int ib = (s >> 4) & 3, ia = (s >> 6) & 3;
        float yb = t->v[ib]->position.y;
        float ya = t->v[ia]->position.y;
        if (ya >= mn.y && yb <= mx.y) {
            ib = s & 3;
            ia = (s >> 2) & 3;
            float xb = t->v[ib]->position.x;
            float xa = t->v[ia]->position.x;
            if (xa >= mn.x && xb <= mx.x) {
                ib = (s >> 8) & 3;
                ia = (s >> 10) & 3;
                float zb = t->v[ib]->position.z;
                float za = t->v[ia]->position.z;
                if (za >= mn.z && zb <= mx.z) {
                    t->v[0]->pad = 0;
                    t->v[1]->pad = 0;
                    t->v[2]->pad = 0;
                    *t->e[0] = 0;
                    *t->e[1] = 0;
                    *t->e[2] = 0;
                    t->next = 0;
                    if (head == 0) {
                        head = t;
                    } else {
                        tail->next = t;
                    }
                    tail = t;
                }
            }
        }
    }
    if (head == 0) {
        return 0;
    }
            FrustumPlane cc;
            FrustumPlane planes[6];
            Vec3 p;
            // Unused, but the original has this object too.
            Vec3 v;
            // the plane points add `position` itself
            X87XformT(&cc.normal.x, &box.center.x, &local.Row(0).x, &position.x);
            cc.d = box.radius;
            p = box.min.z * local.Row(2) + position;
            planes[0].normal = local.Row(2);
            planes[0].d = DotXYZ(p, planes[0].normal);
            p = box.max.z * local.Row(2) + position;
            planes[1].normal = -local.Row(2);
            planes[1].d = DotXYZ(p, planes[1].normal);
            p = box.min.x * local.Row(0) + position;
            planes[2].normal = local.Row(0);
            planes[2].d = DotXYZ(p, planes[2].normal);
            p = box.max.x * local.Row(0) + position;
            // the unary minus matters for the match
            planes[3].normal = -local.Row(0);
            planes[3].d = DotXYZ(p, planes[3].normal);
            p = box.min.y * local.Row(1) + position;
            planes[4].normal = local.Row(1);
            planes[4].d = DotXYZ(p, planes[4].normal);
            p = box.max.y * local.Row(1) + position;
            planes[5].normal = -local.Row(1);
            planes[5].d = DotXYZ(p, planes[5].normal);

            // keep the triangles not completely outside one of the planes
            Tri* scan = head;
            head = 0;
            tail = 0;
            while (scan != 0) {
                Tri* cur = scan;
                unsigned int c = TriMask(scan->v[0], scan->v[1], scan->v[2], planes);
                scan = scan->next;
                if (c == 0) {
                    cur->next = 0;
                    if (head == 0) {
                        head = cur;
                    } else {
                        tail->next = cur;
                    }
                    tail = cur;
                }
            }

            if (head == 0) {
                return 0;
            }
            ColModel* model = attach->model;
            model->Transform(local, position);
            model->ClearInts();
            g_edgePairs.Init();
            int result = 0;
            Tri* A = head;
            Tri3 ta, tb;
            BodyContact* hit = contacts;
            int cnt = 0;
            int gen = 1;
            for (; A != 0; A = A->next, gen++) {
                Tri* m = (Tri*)model->tris;
                const Vec3* v0 = &A->v[0]->position;
                const Vec3* v1 = &A->v[1]->position;
                const Vec3* v2 = &A->v[2]->position;
                const Vec3* tn = &A->n;
                ta.Init(v0, v1, v2, tn, A->d);
                for (int n = model->nTris; n != 0; n--, m++) {
                        float r = m->circle.radius + A->circle.radius;
                        float rr = r * r;
                        // History: analysis/history/car_body.md
                        RawVec3 tc;
                        tc.x = A->circle.center.x;
                        tc.y = A->circle.center.y;
                        tc.z = A->circle.center.z;
                        tc.x -= m->circle.center.x;
                        tc.y -= m->circle.center.y;
                        tc.z -= m->circle.center.z;
                        float dd = tc.z * tc.z + tc.y * tc.y + tc.x * tc.x; // sums z, y, x as the original
                        int touch = *(int*)&dd <= *(int*)&rr;
                        if (touch) {
                            const Vec3* w0 = &m->v[0]->position;
                            const Vec3* w1 = &m->v[1]->position;
                            const Vec3* w2 = &m->v[2]->position;
                            if (ta.Overlap(w0, w1, w2, &m->n, m->d)) {
                                // Declaring cp here matters for the match.
                                Vec3 cp;
                                Vec3 nrm;
                                if (*m->e[0] != gen && ta.SegmentHit(w0, w1, &cp, &nrm) < 1.0f) {
                                    *m->e[0] = gen;
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                if (*m->e[1] != gen && ta.SegmentHit(w1, w2, &cp, &nrm) != 1.0f) {
                                    *m->e[1] = gen;
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                if (*m->e[2] != gen && ta.SegmentHit(w2, w0, &cp, &nrm) != 1.0f) {
                                    *m->e[2] = gen;
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                tb.Init(w0, w1, w2, &m->n, m->d);
                                if (g_edgePairs.Find((unsigned int)m, (int)A->e[0]) == 0 && tb.SegmentHit(v0, v1, &cp, &nrm) < 1.0f) {
                                    g_edgePairs.Insert((unsigned int)m, (int)A->e[0]);
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                if (g_edgePairs.Find((unsigned int)m, (int)A->e[1]) == 0 && tb.SegmentHit(v1, v2, &cp, &nrm) < 1.0f) {
                                    g_edgePairs.Insert((unsigned int)m, (int)A->e[1]);
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                if (g_edgePairs.Find((unsigned int)m, (int)A->e[2]) == 0 && tb.SegmentHit(v2, v0, &cp, &nrm) < 1.0f) {
                                    g_edgePairs.Insert((unsigned int)m, (int)A->e[2]);
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                            }
                        }
                }
            }
            if (cnt != 0) {
                result = 2;
                contactCount = cnt;
            }
            return result;
}
// Collides the triangles of two bodies and returns the number of touching edges. Records a contact on this body, and
// with `flag` on the other one, if the bodies approach there; the velocity is shared by the inverse masses.
// The locals, their names and their order matter for the match.
// FUNCTION: RALLYTROPHY 0x41d7d0
// History: analysis/history/car_body.md
int CarBody::CollideWith(CarBody* other, int flag)
{
    ColHolder* col = attach;
    if (col == 0) {
        return 0;
    }
    CollideSphere cc;
    FrustumPlane planes[6];
    Vec3 p;
    Vec3 v;
    X87XformT(&cc.center.x, &col->box.center.x, local.m, &position.x);
    cc.radius = col->box.radius;
    {
        const Vec3& m = local.Row(2);
        p = col->box.min.z * m + position;
        planes[0].normal = m;
        planes[0].d = DotXYZ(p, planes[0].normal);
    }
    {
        const Vec3& m = local.Row(2);
        p = col->box.max.z * m + position;
        planes[1].normal = -m;
        planes[1].d = DotXYZ(p, planes[1].normal);
    }
    {
        const Vec3& m = local.Row(0);
        p = col->box.min.x * m + position;
        planes[2].normal = m;
        planes[2].d = DotXYZ(p, planes[2].normal);
    }
    {
        const Vec3& m = local.Row(0);
        p = col->box.max.x * m + position;
        planes[3].normal = -m;
        planes[3].d = DotXYZ(p, planes[3].normal);
    }
    {
        const Vec3& m = local.Row(1);
        p = col->box.min.y * m + position;
        planes[4].normal = m;
        planes[4].d = DotXYZ(p, planes[4].normal);
    }
    {
        const Vec3& m = local.Row(1);
        p = col->box.max.y * m + position;
        planes[5].normal = -m;
        planes[5].d = DotXYZ(p, planes[5].normal);
    }

    // cull the other body's triangles against this body's box
    ColModel* om = other->attach->model;
    om->Transform(other->local, other->position);
    // Each loop steps its own pointer from om->tris.
    int i;
    Tri* z = (Tri*)om->tris;
    i = 0;
    if (om->nTris > 0) {
        do {
            z->v[0]->pad = 0; z->v[1]->pad = 0; z->v[2]->pad = 0;
            *z->e[0] = 0; *z->e[1] = 0; *z->e[2] = 0;
            i++;
            z++;
        } while (i < om->nTris);
    }
    int ntris = om->nTris;
    Tri* head = 0;
    Tri* tail = 0;
    Tri* t = (Tri*)om->tris;
    i = 0;
    if (ntris > 0) {
        do {
            int near1 = cc.Contains(&t->circle.center.x, t->circle.radius);
            if (near1) {
                if (TriMask(t->v[0], t->v[1], t->v[2], planes) == 0) {
                    t->next = 0;
                    if (head == 0) {
                        head = t;
                    } else {
                        tail->next = t;
                    }
                    tail = t;
                }
            }
            i++;
            t++;
        } while (i < ntris);
    }
    if (head == 0) {
        return 0;
    }

    // this body's triangles against the surviving ones
    ColModel* tm = attach->model;
    tm->Transform(local, position);
    tm->ClearInts();
    g_edgePairs.Init();
    // The declaration order matters for the match.
    Tri* A = head;
    Tri3 ta, tb;
    // The store order matters for the match.
    BodyContact* hit1 = contacts + contactCount;
    BodyContact* hit2 = other->contacts + other->contactCount;
    int hits = 0;
    int gen = 1;
    Vec3 v1 = vel;
    Vec3 v2 = other->vel;
    float f = 1.0f / (invMass + other->invMass);
    // The spelling of the two shares matters for the match.
    // History: analysis/history/car_body.md
    float f1 = invMass;
    f1 *= f;
    float f2 = other->invMass;
    f2 *= f;
    for (; A != 0; A = A->next, gen++) {
        Tri* bt = (Tri*)tm->tris;
        const Vec3* a0 = &A->v[0]->position;
        const Vec3* a1 = &A->v[1]->position;
        const Vec3* a2 = &A->v[2]->position;
        const Vec3* An = &A->n;
        ta.Init(a0, a1, a2, An, A->d);
        for (int k = tm->nTris; k != 0; k--, bt++) {
            Tri* B = bt;
            int near2 = ((const CollideSphere&)A->circle).ContainsPoint(&B->circle.center.x, B->circle.radius);
            if (near2) {
                const Vec3* b0 = &B->v[0]->position;
                const Vec3* b1 = &B->v[1]->position;
                const Vec3* b2 = &B->v[2]->position;
                const Vec3* Bn = &B->n;
                if (ta.Overlap(b0, b1, b2, Bn, B->d)) {
                    Vec3 hit;
                    Vec3 tmp;
                    if ((int)*B->e[0] != gen && ta.SegmentHit(b0, b1, &hit, &tmp) < 1.0f) {
                        *B->e[0] = gen;
                        RECORD(DotGroupYZ)
                    }
                    if ((int)*B->e[1] != gen && ta.SegmentHit(b1, b2, &hit, &tmp) != 1.0f) {
                        *B->e[1] = gen;
                        RECORD(DotGroupYZ)
                    }
                    if ((int)*B->e[2] != gen && ta.SegmentHit(b2, b0, &hit, &tmp) != 1.0f) {
                        *B->e[2] = gen;
                        RECORD(DotGroupYZ)
                    }
                    tb.Init(b0, b1, b2, Bn, B->d);
                    if (g_edgePairs.Find((unsigned int)B, (int)A->e[0]) == 0 &&
                        tb.SegmentHit(a0, a1, &hit, &tmp) < 1.0f) {
                        g_edgePairs.Insert((unsigned int)B, (int)A->e[0]);
                        RECORD(DotXZY)
                    }
                    if (g_edgePairs.Find((unsigned int)B, (int)A->e[1]) == 0 &&
                        tb.SegmentHit(a1, a2, &hit, &tmp) < 1.0f) {
                        g_edgePairs.Insert((unsigned int)B, (int)A->e[1]);
                        RECORD(DotXZY)
                    }
                    if (g_edgePairs.Find((unsigned int)B, (int)A->e[2]) == 0 &&
                        tb.SegmentHit(a2, a0, &hit, &tmp) < 1.0f) {
                        g_edgePairs.Insert((unsigned int)B, (int)A->e[2]);
                        RECORD(DotXZY)
                    }
                }
            }
        }
    }
    return hits;
}

// Response to contacts: turns the contact records into forces and torques on the body.

#include "cross_product.h"

// stage per-surface tables indexed by the triangle's id
#define SID(c) ((c)->tri->surfaceId)

// Hand-written x87 blocks (inline assembler in the original).

// Reads one of the stage's per-surface tables.
static inline float SurfaceValue(const float* table, const BodyContact* c) { return table[c->tri->surfaceId]; }
// Scales component by component.
static inline void Scale(Vec3& v, const Vec3& s) { v.x *= s.x; v.y *= s.y; v.z *= s.z; }

// Returns the friction force of a contact: the full force above the grip limit, scaled down below it.
static inline float GripForce(float force, float speed, float grip)
{
    return speed < grip ? (speed / grip) * force : force;
}
// Inverts a vector component by component.
static inline void Invert(Vec3& v)
{
    v.x = 1.0f / v.x;
    v.y = 1.0f / v.y;
    v.z = 1.0f / v.z;
}
static inline void ClampAbove(float& v, float low)
{
    if (*(int*)&v < FloatValueBits(low)) v = low;
}
// Responds to the contact records: sums the approach velocities per axis, turns each contact into an impulse on force2
// / torque2 and a friction force on force / torque, reports the hit to the car and keeps the strongest friction work
// for the sparks. flag: 1 = take the velocity at the point from the body, 0 = from the record.
// The unused local unused3, the names of the locals and the helpers matter for the match.
// FUNCTION: RALLYTROPHY 0x41ef60
// History: analysis/history/car_body.md
void CarBody::Respond(Car* car, Stage* stage, int flag)
{
    if (contactCount == 0) {
        return;
    }
    Vec3 posS, negS;
    posS.Clear(); negS.Clear();
    float limit = car != 0 ? car->damageSpeedMin : 1000.0f;
    Vec3 c = vel;
    unsigned int i;
    BodyContact* ct = contacts;
    for (i = 0; i < contactCount; i++, ct++) {
        Vec3 v;
        Vec3 av;
        if (flag != 0) {
            v = c;
            v += SpinVelocityAt(ct->pt);
        } else {
            v = ct->v;
        }
        float d = DotXYZ(v, ct->n);
        if (NEG(d) == 0) {
            ct->active = 0;
            continue;
        }
        {
            ct->active = 1;
            av = ct->n;
            Scale(av, d);
            ct->v = v;
            ct->imp = av;
            if (NEG(av.x) != 0) negS.x += av.x; else posS.x += av.x;
            if (NEG(av.y) != 0) negS.y += av.y; else posS.y += av.y;
            if (NEG(av.z) != 0) negS.z += av.z; else posS.z += av.z;
        }
    }
    ClampAbove(posS.x, 0.001f);
    ClampAbove(posS.y, 0.001f);
    ClampAbove(posS.z, 0.001f);
    if (negS.x > -0.001f) negS.x = -0.001f;
    if (negS.y > -0.001f) negS.y = -0.001f;
    if (negS.z > -0.001f) negS.z = -0.001f;
    Invert(negS);
    Invert(posS);
    float invDt = 1.0f / dt;

    Vec3 fp, fn;                    // accumulated impulse per axis (positive / negative parts)
    fp.Clear(); fn.Clear();
    for (i = 0, ct = contacts; i < contactCount; i++, ct++) {
        if (ct->active != 0) {
            Vec3 a(ct->imp);
            if (NEG(a.x)) a.x = a.x * negS.x; else a.x = a.x * posS.x;
            if (NEG(a.y)) a.y = a.y * negS.y; else a.y = a.y * posS.y;
            if (NEG(a.z)) a.z = a.z * negS.z; else a.z = a.z * posS.z;
            a.x = a.x * ct->imp.x;
            a.y = a.y * ct->imp.y;
            a.z = a.z * ct->imp.z;
            float pen = -DotXYZ(a, ct->n);
            if (pen > 0.0f) {
                Vec3 r, rn, bv;
                r = ct->pt;
                r -= centre;
                rn = CrossProduct(r, ct->n);
                X87Xform(&bv.x, &rn.x, invInertiaWorld.m);
                X87Cross(&rn.x, &bv.x, &r.x);
                float k = 1.0f / (DotXYZ(rn, ct->n) + invMass);
                float imp = k * pen;

                // friction direction: v - v * (v.n), parallel to v (so not tangential)
                Vec3 vel;
                vel = ct->v;
                vel -= ct->v * DotXYZ(ct->v, ct->n);
                float t2 = vel.SquaredLength();
                if (t2 > 0.001f * 0.001f) {
                    float tl = (float)sqrt(t2);
                    Scale(vel, 1.0f / sqrtf(vel.SquaredLength()));
                    ct->len = tl;
                    ct->dir = vel;
                    // The named grip limit matters for the match.
                    float grip = SurfaceValue(stage->bodyFriction, ct) * 9.81f;
                    ct->f = GripForce(imp * invDt, tl * invDt, grip);
                    Vec3 dd = ct->dir;
                    Vec3 fv = dd;
                    fv *= ct->f;
                    if (NEG(dd.x) != 0) fn.x -= fv.x; else fp.x += fv.x;
                    if (NEG(dd.y) != 0) fn.y -= fv.y; else fp.y += fv.y;
                    if (NEG(dd.z) != 0) fn.z -= fv.z; else fp.z += fv.z;
                } else {
                    ct->active = 0;
                }
                float bounce = imp * SurfaceValue(stage->scene.elasticity, ct);
                Vec3 F = ct->n;
                Scale(F, bounce);
                {
                    Vec3 arm;
                    force2 += F;
                    arm = ct->pt;
                    arm -= centre;
                    torque2 += CrossProduct(F, arm);
                }
                if (car != 0) {
                    float depth = -DotXYZ(ct->n, ct->imp);
                    if (depth > limit) {
                        Vec3 l, p;
                        l = ct->pt;
                        l -= position;
                        p.x = DotXYZ(local.Row(0), l);
                        p.y = DotXYZ(local.Row(1), l);
                        p.z = DotXYZ(local.Row(2), l);
                        Vec3 q;
                        // sums (z + y) + x
                        q.x = DotXYZ(local.Row(0), ct->n);
                        q.y = DotXYZ(local.Row(1), ct->n);
                        q.z = DotXYZ(local.Row(2), ct->n);
                        car->AddContact(&p, &q, depth);
                        float dk = depth * k;
                        if (dk > maxImpact) {
                            hitNormal = ct->n;
                            hitImpulse.x = DotXYZ(local.Row(0), F);
                            hitImpulse.y = DotXYZ(local.Row(1), F);
                            hitImpulse.z = DotXYZ(local.Row(2), F);
                            hitPos = p;
                            maxImpact = dk;
                        }
                    }
                }
            } else {
                ct->active = 0;
            }
        }
    }

    // The friction of all contacts together is at most the weight of the body, per axis and sign.
    float cap = mass * 9.81f;
    if (*(int*)&fp.x > *(int*)&cap) fp.x = cap / fp.x; else fp.x = 1.0f;
    if (*(int*)&fp.y > *(int*)&cap) fp.y = cap / fp.y; else fp.y = 1.0f;
    if (*(int*)&fp.z > *(int*)&cap) fp.z = cap / fp.z; else fp.z = 1.0f;
    if (*(int*)&fn.x > *(int*)&cap) fn.x = cap / fn.x; else fn.x = 1.0f;
    if (*(int*)&fn.y > *(int*)&cap) fn.y = cap / fn.y; else fn.y = 1.0f;
    if (*(int*)&fn.z > *(int*)&cap) fn.z = cap / fn.z; else fn.z = 1.0f;

    ct = contacts;
    for (i = 0; i < contactCount; i++, ct++) {
        if (ct->active != 0) {
            // Unused, but needed for the match.
            Vec3 unused3;
            Vec3 m;
            Vec3 dir = ct->dir;
            m.x = NEG(dir.x) != 0 ? fn.x : fp.x;
            m.y = NEG(dir.y) != 0 ? fn.y : fp.y;
            m.z = NEG(dir.z) != 0 ? fn.z : fp.z;
            m.x *= dir.x;
            m.y *= dir.y;
            m.z *= dir.z;
            Scale(m, ct->f);
            // fakematch: 2026-12-23: the sum in two statements; one expression loads the z product first.
            float work = dir.x * m.x;
            work += dir.y * m.y + dir.z * m.z;
            work *= SurfaceValue(stage->bodyFriction, ct);
            if (stage->sparks[SID(ct)] != 0 && ct->len > 3.0f && work > bestWork) {
                bestWork = work;
                workPos = ct->pt;
                workNormal = ct->n;
            }
            Vec3 g;
            g = ct->dir;
            g.x = g.x * work;
            g.y = g.y * work;
            g.z = g.z * work;
            AddForceAt(-g, ct->pt);
        }
    }
    Integrate();
    contactCount = 0;
}

#undef V
// Resolves the accumulated contacts of a car body into linear and angular impulses.

#include <stddef.h>
typedef char ImpOffsetCheck[(offsetof(CarBody, position) == 0x14 && offsetof(CarBody, local) == 0x20 && offsetof(CarBody, invMass) == 0x130
                             && offsetof(CarBody, force2) == 0x1fc && offsetof(CarBody, torque2) == 0x208 && offsetof(CarBody, centre) == 0x224
                             && offsetof(CarBody, maxImpact) == 0x240 && offsetof(CarBody, hitPos) == 0x244 && offsetof(CarBody, hitImpulse) == 0x250
                             && offsetof(CarBody, hitNormal) == 0x25c && offsetof(Car, damageSpeedMin) == 0x1080
                             && offsetof(Stage, scene.elasticity) == 0x29c && offsetof(Stage, bodyFriction) == 0x42c
                             && offsetof(Stage, sparks) == 0x4cc) ? 1 : -1];

// Dot product summed z, y, x.
// It is a separate copy of DotZYX because the shared one changes 54 bytes of ResolveContacts.
// History: analysis/history/car_body.md
static inline float Dot(const Vec3& a, const Vec3& b) { return (a.z * b.z + a.y * b.y) + a.x * b.x; }

// Responds to the contacts of CollideWith (car against car or sign): an elastic impulse (factor 2) without friction,
// and the damage report.
// The spellings of the locals matter for the match.
// FUNCTION: RALLYTROPHY 0x41fc60
// History: analysis/history/car_body.md
void CarBody::ResolveContacts(Car* car, void* unused)
{
    if (contactCount == 0) {
        return;
    }
    Vec3 pos, neg;
    pos.Clear(); neg.Clear();
    float thresh;
    if (car != 0) thresh = car->damageSpeedMin; else thresh = 1000.0f;
    BodyContact* c = contacts;
    unsigned i;
    for (i = 0; i < contactCount; i++, c++) {
        Vec3 vv(c->v);
        float dot = Dot(vv, c->n);
        if (NEG(dot) == 0) {
            c->active = 0;
            continue;
        }
        c->active = 1;
        Vec3 t(c->n);
        Scale(t, dot);
        c->v = vv;
        c->imp = t;
        if (NEG(t.x)) neg.x += t.x; else pos.x += t.x;
        if (NEG(t.y)) neg.y += t.y; else pos.y += t.y;
        if (NEG(t.z)) neg.z += t.z; else pos.z += t.z;
    }
    ClampAbove(pos.x, 0.001f);
    ClampAbove(pos.y, 0.001f);
    ClampAbove(pos.z, 0.001f);
    if (neg.x > -0.001f) neg.x = -0.001f;
    if (neg.y > -0.001f) neg.y = -0.001f;
    if (neg.z > -0.001f) neg.z = -0.001f;
    Invert(neg);
    Invert(pos);

    for (i = 0, c = contacts; i < contactCount; i++, c++) {
        if (c->active != 0) {
        Vec3 w(c->imp);
        if (NEG(w.x)) w.x = w.x * neg.x; else w.x = w.x * pos.x;
        if (NEG(w.y)) w.y = w.y * neg.y; else w.y = w.y * pos.y;
        if (NEG(w.z)) w.z = w.z * neg.z; else w.z = w.z * pos.z;
        // fakematch: 2026-12-23: Scale() reads c->imp through a reference; three per-component lines swap products
        // below.
        Scale(w, c->imp);
        float pen = -((w.y * c->n.y + w.x * c->n.x) + w.z * c->n.z);
        if (pen > 0.0f) {
        Vec3 r, rn, av;
        r = c->pt;
        r -= centre;
        rn = CrossProduct(r, c->n);
        X87Xform(&av.x, &rn.x, invInertiaWorld.m);
        X87Cross(&rn.x, &av.x, &r.x);
        // The parentheses keep the order (y + z) + x before + invMass.
        float inv = 1.0f / ((rn.y * c->n.y + rn.z * c->n.z) + rn.x * c->n.x + invMass);
        float jj = inv * pen * 2.0f;
        Vec3 j(c->n);
        Scale(j, jj);
        {
        Vec3 r2;
        force2 += j;
        r2 = c->pt;
        r2 -= centre;
        torque2 += CrossProduct(j, r2);
        }
        if (car != 0) {
            float spd = -DotXYZ(c->n, c->imp);
            if (spd > thresh) {
                Vec3 d, lp;
                d = c->pt;
                // contact point and normal in car axes, for the damage
                d -= position;
                lp.x = DotXYZ(local.Row(0), d);
                lp.y = DotXYZ(local.Row(1), d);
                lp.z = DotXYZ(local.Row(2), d);
                Vec3 ln;
                ln.x = DotXYZ(local.Row(0), c->n);
                ln.y = DotXYZ(local.Row(1), c->n);
                ln.z = DotXYZ(local.Row(2), c->n);
                car->AddContact(&lp, &ln, spd);
                if (maxImpact < spd * inv) {
                    hitNormal = c->n;
                    hitImpulse.x = DotXYZ(local.Row(0), j);
                    hitImpulse.y = DotXYZ(local.Row(1), j);
                    hitImpulse.z = DotXYZ(local.Row(2), j);
                    hitPos = lp;
                    maxImpact = spd * inv;
                }
            }
        }
        }
        }
    }
    Integrate();
    contactCount = 0;
}

// FUNCTION: RALLYTROPHY 0x4203b0
// SYMBOL: ??GVec3@@QBE?AV0@XZ
Vec3 Vec3::operator-() const
{
    return Vec3(-x, -y, -z);
}

// FUNCTION: RALLYTROPHY 0x4203e0
Vec3 CrossProduct(const Vec3& a, const Vec3& b)
{
    return Vec3(b.z * a.y - a.z * b.y, a.z * b.x - b.z * a.x, b.y * a.x - b.x * a.y);
}

// FUNCTION: RALLYTROPHY 0x420430
// SYMBOL: ??D@YA?AVVec3@@MABV0@@Z
Vec3 operator*(float k, const Vec3& v)
{
    return v * k;
}
