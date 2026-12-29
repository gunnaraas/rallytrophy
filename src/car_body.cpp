// CarBody (the rigid body Car::body): lifecycle, integrator, collision and contact response, 0x41ba30-0x42044f. Types: include/car_body.h.
#include "stage.h"
#include "car_body.h"
#include "mesh_list.h"
#include "hash_map.h"
// Car rigid-body integration and Vec3 helpers.
#include <string>
#include "car.h"
#include "race.h"
#include "car_body_integration.h"
#include "scene_object.h"
#include "car_body_contact.h"
#include "car_body_respond.h"
#include "car_body_impulse.h"
#include <math.h>
// 0x41d7d0: body-vs-body collision (triangle model against triangle model). Types: include/triangle_projection.h.
#include "triangle_projection.h"
#include "col_model.h"
#include "debug_log.h"

// Compiler-generated $E initialiser and atexit registration of this global.
HashMap g_edgePairs;  // 0x508510

// Hand-written x87 blocks (inline assembler in the original; the pointers live in stack locals).
// Point times a 4x4 row-vector matrix, translation in row 3.
// asm-kept: the original's hand-written x87 block: nine products, then fxch st(2); faddp st(5); faddp st(3); faddp st(1), the same instructions at 224 places
// of the binary. VC6 compiles the plain C++ sums one at a time (faddp st(1) only; control compile 2026-12-24, iteration 344).
inline void Xform(float* o, const float* p, const float* m)
{
    __asm {
        mov ecx, p
        mov edx, m
        mov eax, o
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [edx+0x30]
        fxch st(1)
        fadd dword ptr [edx+0x34]
        fxch st(2)
        fadd dword ptr [edx+0x38]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

// Vector times the rotation part of the matrix.
// asm-kept: the original's hand-written x87 block: nine products, then fxch st(2); faddp st(5); faddp st(3); faddp st(1), the same instructions at 224 places
// of the binary. VC6 compiles the plain C++ sums one at a time (faddp st(1) only; control compile 2026-12-24, iteration 344).
inline void Rot(float* o, const float* p, const float* m)
{
    __asm {
        mov ecx, p
        mov edx, m
        mov eax, o
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fstp dword ptr [eax]
        fstp dword ptr [eax+4]
        fstp dword ptr [eax+8]
    }
}

// Scales a vector in place.
static inline void Scale(Vec3& v, float k)
{
    v *= k;
}

// DOT2: the original chains dot2 z,y,x for the shA edges and x,z,y for the shB edges.
static inline float DotGroupYZ(const Vec3& a, const Vec3& b) { return a.x * b.x + (a.y * b.y + a.z * b.z); }
static inline float DotGroupXZ(const Vec3& a, const Vec3& b) { return (a.x * b.x + a.z * b.z) + a.y * b.y; }
#define RECORD(DOT_B) \
    { \
        Vec3 va = PointVel(hit); \
        Vec3 vb = other->PointVel(hit); \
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
            contactCount = contactCount + 1; \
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
                other->contactCount = other->contactCount + 1; \
            } \
        } \
        hits++; \
    }

// Point times a 3x3 row-vector matrix (rows 0x10 apart) plus translation t, as hand-written x87 (inline assembler in the original).
inline void XformT(float* o, const float* p, const float* m, const float* t)
{
    __asm {
        mov ecx, p
        mov edx, m
        mov eax, o
        mov ebx, t
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [ebx]
        fxch st(1)
        fadd dword ptr [ebx+4]
        fxch st(2)
        fadd dword ptr [ebx+8]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

// LEAD (2026-12-25, iteration 355): one test for both, or SceneSphere::Contains 0x414370 expanded: with that function's body the second test has its sum in the
// other operand order (6 of 6021 bytes), the first one needs three floats (a Vec3: 1698 bytes); as free functions both fail.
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

static inline void Z3(Vec3& v){ v.z = 0; v.y = 0; v.x = 0; }

// FUNCTION: RALLYTROPHY 0x41ba60
// Bit i is set when p lies on the negative side of plane i (6 planes of a,b,c,d).
// Index the planes as `planes + 4 * i` (no advancing pointer); `p[1] * pl[1]` operand order picks the fld order.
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

// FUNCTION: RALLYTROPHY 0x41bab0
// Zero-store groups live in inline free helpers (Z3) so they keep source position against EH-state and vtable stores.
// History: analysis/history/car_body.md

CarBody::CarBody(const ModelObject* proto, float m, const Vec3* s, const Vec3* u)
{
    float inv = 1.0f / m;
    mass = m;
    Z3(vel);
    Z3(angVel);
    Z3(linMom);
    attach = 0;
    depth = 0;
    Z3(angMom);
    invMass = inv;
    SetScale(*(const Vec3*)s);
    Vec3* pu = &centerOfMass;
    *pu = *u;
    centre = position + centerOfMass * local;
    Z3(force);
    Z3(torque);
    Z3(force2);
    dt = 0.01f;
    Z3(torque2);
    meshes.Insert((const MeshModel*)((ModelObject*)proto)->meshes.At(0), 0.0f); // MeshNode derives MeshModel at offset 0 (defined in model_triangle_cache.h)
    UpdateBoundsFromMesh();
    orientation.Init(&local);
    inertia.m[3] = 0; inertia.m[2] = 0; inertia.m[1] = 0;
    inertia.m[7] = 0; inertia.m[6] = 0; inertia.m[4] = 0;
    inertia.m[11] = 0; inertia.m[9] = 0; inertia.m[8] = 0;
    inertia.m[14] = 0; inertia.m[13] = 0; inertia.m[12] = 0;
    inertia.m[0] = inertia.m[5] = inertia.m[10] = inertia.m[15] = 1.0f;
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
    Z3(linMom);
    Z3(angMom);
    Z3(vel);
    Z3(angVel);
    Z3(force);
    Z3(torque);
    Z3(force2);
    bestWork = 0;
    maxImpact = 0;
    Z3(torque2);
    dt = 0;
    orientation.Init(&local);
    IntegrateRotation();
    contactCount = 0;
}

// FUNCTION: RALLYTROPHY 0x41bed0
void CarBody::UpdateInertia()
{
    // The inverse inertia tensor in world axes: the rotation with its rows divided by the moments of inertia (`scale`), and the
    // transposed rotation.
    inertia = local;
    inertia.right.Scale(scaleInv.x);
    inertia.up.Scale(scaleInv.y);
    inertia.forward.Scale(scaleInv.z);
    SceneTransform t;
    const float* r = local.m;
    t.m[0] = r[0];  t.m[1] = r[4];  t.m[2] = r[8];  t.m[3] = r[3];
    t.m[4] = r[1];  t.m[5] = r[5];  t.m[6] = r[9];  t.m[7] = r[7];
    t.m[8] = r[2];  t.m[9] = r[6];  t.m[10] = r[10]; t.m[11] = r[11];
    t.m[12] = r[12]; t.m[13] = r[13]; t.m[14] = r[14]; t.m[15] = r[15];
    inertia.Mul(t);
}

// Hand-written x87 block in the original (inline assembler, pointers live in stack locals, which is what gives
// Integrate its EBP frame): out = v * upper 3x3 of m, row-vector convention (see Xform in light.cpp).
inline void Rot3(float* o, const float* v, const float* m)
{
    __asm {
        mov ecx, v
        mov edx, m
        mov eax, o
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fstp dword ptr [eax]
        fstp dword ptr [eax+4]
        fstp dword ptr [eax+8]
    }
}

// FUNCTION: RALLYTROPHY 0x41c010
// Adds the forces (times dt) and the impulses (force2, torque2) to the momenta, clears them and works out the velocities.
// Scaling goes through Vec3's inline copy constructor (`Vec3 t(force)`): its dead x copy folds away, so
// x*k stays in st0 while y,z go through stack temps, as in the original. History: analysis/history/car_body.md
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
    Z3(force); Z3(torque); Z3(force2); Z3(torque2);
    vel = linMom;
    vel *= invMass;
    Rot3(&angVel.x, &angMom.x, inertia.m);
}

// FUNCTION: RALLYTROPHY 0x41c220
// Linear (a) and angular (b) damping, shares per second.
void CarBody::Damp(float a, float b)
{
    linMom -= (linMom * a) * dt;
    angMom -= (angMom * b) * dt;
    vel = linMom;
    vel *= invMass;
    Rot3(&angVel.x, &angMom.x, inertia.m);
}

// FUNCTION: RALLYTROPHY 0x41c390
void CarBody::UpdateDerived()
{
    Vec3 off;
    orientation.ToMatrix(local.m);
    Xform(&off.x, &centerOfMass.x, local.m);
    centre = position;
    centre += off;
    UpdateInertia();
    vel = linMom * invMass;
    Rot(&angVel.x, &angMom.x, inertia.m);
}

// FUNCTION: RALLYTROPHY 0x41c540
// Moves the body by one step dt: the centre of mass by the velocity, the orientation by the angular velocity; the position follows.
// Declare dq BEFORE the products (gives the original's lea ecx / EH state 2 placement).
// A single-trip for loop (folds only by constant propagation) separates the products from the k scaling.
// History: analysis/history/unk_41c390.md
void CarBody::IntegrateRotation()
{
    Vec3 w = angVel;
    Vec3 off;
    Xform(&off.x, &centerOfMass.x, local.m);
    centre = position;
    centre += vel * dt;
    centre.x = off.x + centre.x;
    centre.y = off.y + centre.y;
    centre.z = off.z + centre.z;
    Quat dq;
    Quat* qp = &orientation;
    float py, pz, pw, px;
    // fakematch: the original has a block boundary between the four products and their scaling (dq is constructed
    // first, yet the products are evaluated in place); a branch that only constant propagation removes gives it.
    // `int once = 1; if (once)` and a loop over the scaling/add/normalise statements are byte-identical.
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
    Xform(&off.x, &centerOfMass.x, local.m);
    position = centre;
    position -= off;
    centre = off + position;
    UpdateInertia();
    Rot(&angVel.x, &angMom.x, inertia.m);
}

// FUNCTION: RALLYTROPHY 0x41c920
void CarBody::SetCollision(ModelObject* part)
{
    depth = part->ownBounds.min.y;
    attach = new ColHolder(part, 0);
    DEBUG_LOG("groundlevel: %f", depth);
}

// FUNCTION: RALLYTROPHY 0x41c990
void CarBody::SetCollision2(ModelObject* part)
{
    depth = part->ownBounds.min.y;
    attach = new ColHolder(part, 0, 0);
}

// FUNCTION: RALLYTROPHY 0x41ca00
void CarBody::SetCollision3(ModelObject* part)
{
    depth = part->ownBounds.min.y;
    attach = new ColHolder(part, 0, 1);
}

// Car body vs. triangle-list collision.

// Point times the rotation rows of the matrix, plus a separate translation.
// asm-kept: the original's hand-written x87 block: nine products, then fxch st(2); faddp st(5); faddp st(3); faddp st(1), the same instructions at 224 places
// of the binary. VC6 compiles the plain C++ sums one at a time (faddp st(1) only; control compile 2026-12-24, iteration 344).
inline void Xform(float* result, const float* point, const float* matrix, const float* trans)
{
    __asm {
        mov ecx, point
        mov edx, matrix
        mov eax, result
        mov ebx, trans
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+16]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+20]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+24]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+32]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+36]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+40]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [ebx]
        fxch st(1)
        fadd dword ptr [ebx+4]
        fxch st(2)
        fadd dword ptr [ebx+8]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

static inline float DotXYZ(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// Outcode of a vertex against the six box planes, cached in the vertex's flag word (0x100 = computed).
// __forceinline, so that it still expands inside TriMask below.
// fakematch: 2026-12-25 (iteration 361, untagged until now): as plain inline 1533 bytes of Collide and 5250 of CollideWith differ.
static __forceinline unsigned int VertMask(TVert* v, const FrustumPlane* pl)
{
    // One exit, as in CollideWith's three joins (the result is in eax on both arms).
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
// The outcode bits shared by a triangle's three vertices (0 = not completely outside one plane).
// One helper for both triangle loops. The vertices are its arguments: 1.00's Collide (0x41b5e8) loads all three before the
// first mask.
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

// Moves one coordinate of the lower or upper corner by the edge component e, by e's sign bit. A macro: the edges'
// fields have to be mentioned in Collide itself, then they are numbered before ScaleEdge's width and the width stays the first factor.
#define EXTEND(e, mn, mx) { float len = e; if (NEG(e)) mn += len; else mx += len; }

// FUNCTION: RALLYTROPHY 0x41ca70
// The unwind slot of the unused object is set by the names of the locals: a named local that nothing references keeps the
// offset it gets while the locals are read, minus the sizes of all named locals listed up to and including it, in the order
// of the front end's 16-bucket name hash. So do not rename the locals.
// Collides the body's collision model with the collected track triangles: culls them by the moved box and its planes, then records the
// contacts (2 if there are any, else 0). Nothing checks their number against the 256 records.
// An entry without code takes the original's integer slot of cycle 28: the x87 copy of the edge's width. The width is the
// first factor only if its symbol number is above those of ey.y / ey.z / ez.y / ez.z, so these are mentioned in this
// function (EXTEND, not an inline function). The body of EXTEND decides the order of tc's squares.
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
    // fakematch: 2026-12-24 (iteration 338): the parentheses leave the x87 copy the note above describes (without them 6 bytes).
    ex *= (box.max.x - box.min.x);
    ey *= (box.max.y - box.min.y);
    ez *= (box.max.z - box.min.z);
    Xform(&mn.x, &box.min.x, &local.Row(0).x, &position.x);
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
    // The original's store order here (vertex marks 0x28 / 0x30 / 0x2c, edges 0x38 / 0x34) is what VC6 emits for ascending
    // source order.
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
            // Unused, as in CollideWith. The original has this object too (EH state 8, empty destructor, no other instruction);
            // 1.00 has it at the same place (0x41b170: state 3 at ebp-0x5c, after pt; also unused).
            Vec3 v;
            // The plane points add `position` itself (&this->position is operator+'s argument, no copy).
            Xform(&cc.normal.x, &box.center.x, &local.Row(0).x, &position.x);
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
            // The original calls Vec3's unary minus here as for pl[1] and pl[5] (its call at +0x62d).
            planes[3].normal = -local.Row(0);
            planes[3].d = DotXYZ(p, planes[3].normal);
            p = box.min.y * local.Row(1) + position;
            planes[4].normal = local.Row(1);
            planes[4].d = DotXYZ(p, planes[4].normal);
            p = box.max.y * local.Row(1) + position;
            planes[5].normal = -local.Row(1);
            planes[5].d = DotXYZ(p, planes[5].normal);

            // keep the triangles not entirely outside one of the planes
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
                const float* v0 = &A->v[0]->position.x;
                const float* v1 = &A->v[1]->position.x;
                const float* v2 = &A->v[2]->position.x;
                const Vec3* tn = &A->n;
                ta.Init(v0, v1, v2, &tn->x, A->d);
                for (int n = model->nTris; n != 0; n--, m++) {
                        float r = m->circle.radius + A->circle.radius;
                        float rr = r * r;
                        // The original copies the centre (y and z through the stack), 12 bytes of its frame.
                        // LEAD (2026-12-25, iteration 355): as a Vec3 the triangle pair loop differs (3448 of 3423 bytes; `Vec3 tc = a - b`: 3415).
                        RawVec3 tc;
                        tc.x = A->circle.center.x;
                        tc.y = A->circle.center.y;
                        tc.z = A->circle.center.z;
                        tc.x -= m->circle.center.x;
                        tc.y -= m->circle.center.y;
                        tc.z -= m->circle.center.z;
                        float dd = tc.z * tc.z + tc.y * tc.y + tc.x * tc.x; // original sums z,y then x
                        int touch = *(int*)&dd <= *(int*)&rr;
                        if (touch) {
                            const float* w0 = &m->v[0]->position.x;
                            const float* w1 = &m->v[1]->position.x;
                            const float* w2 = &m->v[2]->position.x;
                            if (ta.Overlap(w0, w1, w2, &m->n.x, m->d)) {
                                // Declared here, not before the loops: the original is in EH state 0x10 (not 0x11) at the loop
                                // entry and goes to 0x12 in one store.
                                Vec3 cp;
                                Vec3 nrm;
                                if (*m->e[0] != gen && ta.EdgeDist(w0, w1, &cp.x, &nrm.x) < 1.0f) {
                                    *m->e[0] = gen;
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                if (*m->e[1] != gen && ta.EdgeDist(w1, w2, &cp.x, &nrm.x) != 1.0f) {
                                    *m->e[1] = gen;
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                if (*m->e[2] != gen && ta.EdgeDist(w2, w0, &cp.x, &nrm.x) != 1.0f) {
                                    *m->e[2] = gen;
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                tb.Init(w0, w1, w2, &m->n.x, m->d);
                                if (g_edgePairs.Find((unsigned int)m, (int)A->e[0]) == 0 && tb.EdgeDist(v0, v1, &cp.x, &nrm.x) < 1.0f) {
                                    g_edgePairs.Insert((unsigned int)m, (int)A->e[0]);
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                if (g_edgePairs.Find((unsigned int)m, (int)A->e[1]) == 0 && tb.EdgeDist(v1, v2, &cp.x, &nrm.x) < 1.0f) {
                                    g_edgePairs.Insert((unsigned int)m, (int)A->e[1]);
                                    Record(hit, A, cp, *tn); cnt++;
                                }
                                if (g_edgePairs.Find((unsigned int)m, (int)A->e[2]) == 0 && tb.EdgeDist(v2, v0, &cp.x, &nrm.x) < 1.0f) {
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
// FUNCTION: RALLYTROPHY 0x41d7d0
// Collides the triangles of two bodies and returns the number of touching edges. A contact is recorded on this body, and with `flag` on
// the other one, if the bodies approach there; its velocity is shared by the inverse masses.
// The unused object's unwind slot is the original's (ebp-0x68), by the name rule above Collide 0x41ca70.
// TriMask takes the three vertices: that gives the reloads of v[0] / v[2] the original's registers (edx / ecx / ecx). A (head)
// declared before ta / tb settles the last 4 lines (found by trying). A named mask variable here costs 24 lines.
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
    XformT(&cc.center.x, &col->box.center.x, local.m, &position.x);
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
    // Each loop starts its own pointer from om->tris and steps it with the counter (the original's second pointer is the plain
    // element pointer, no offset).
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
    // A is declared before the two shapes.
    Tri* A = head;
    Tri3 ta, tb;
    // A, hit1, hit2 in the original's store order (A = head right after Init, hit1 from `this` before hit2).
    BodyContact* hit1 = contacts + contactCount;
    BodyContact* hit2 = other->contacts + other->contactCount;
    int hits = 0;
    int gen = 1;
    Vec3 v1 = vel;
    Vec3 v2 = other->vel;
    float f = 1.0f / (invMass + other->invMass);
    // Each share is the body's invMass scaled by f, the spelling of the exact sibling 0x453940 (src/car_animation.cpp,
    // `float a2 = range1; a2 *= t2;`): the original loads invMass and multiplies by the f it keeps (`fld [this+0x130];
    // fmul st,st(1)`, then `fstp st(0)`).
    float f1 = invMass;
    f1 *= f;
    float f2 = other->invMass;
    f2 *= f;
    for (; A != 0; A = A->next, gen++) {
        Tri* bt = (Tri*)tm->tris;
        float* a0 = &A->v[0]->position.x;
        float* a1 = &A->v[1]->position.x;
        float* a2 = &A->v[2]->position.x;
        float* An = &A->n.x;
        ta.Init(a0, a1, a2, An, A->d);
        for (int k = tm->nTris; k != 0; k--, bt++) {
            Tri* B = bt;
            int near2 = ((const CollideSphere&)A->circle).ContainsPoint(&B->circle.center.x, B->circle.radius);
            if (near2) {
                float* b0 = &B->v[0]->position.x;
                float* b1 = &B->v[1]->position.x;
                float* b2 = &B->v[2]->position.x;
                float* Bn = &B->n.x;
                if (ta.Overlap(b0, b1, b2, Bn, B->d)) {
                    Vec3 hit;
                    Vec3 tmp;
                    if ((int)*B->e[0] != gen && ta.EdgeDist(b0, b1, (float*)&hit, (float*)&tmp) < 1.0f) {
                        *B->e[0] = gen;
                        RECORD(DotGroupYZ)
                    }
                    if ((int)*B->e[1] != gen && ta.EdgeDist(b1, b2, (float*)&hit, (float*)&tmp) != 1.0f) {
                        *B->e[1] = gen;
                        RECORD(DotGroupYZ)
                    }
                    if ((int)*B->e[2] != gen && ta.EdgeDist(b2, b0, (float*)&hit, (float*)&tmp) != 1.0f) {
                        *B->e[2] = gen;
                        RECORD(DotGroupYZ)
                    }
                    tb.Init(b0, b1, b2, Bn, B->d);
                    if (g_edgePairs.Find((unsigned int)B, (int)A->e[0]) == 0 &&
                        tb.EdgeDist(a0, a1, (float*)&hit, (float*)&tmp) < 1.0f) {
                        g_edgePairs.Insert((unsigned int)B, (int)A->e[0]);
                        RECORD(DotGroupXZ)
                    }
                    if (g_edgePairs.Find((unsigned int)B, (int)A->e[1]) == 0 &&
                        tb.EdgeDist(a1, a2, (float*)&hit, (float*)&tmp) < 1.0f) {
                        g_edgePairs.Insert((unsigned int)B, (int)A->e[1]);
                        RECORD(DotGroupXZ)
                    }
                    if (g_edgePairs.Find((unsigned int)B, (int)A->e[2]) == 0 &&
                        tb.EdgeDist(a2, a0, (float*)&hit, (float*)&tmp) < 1.0f) {
                        g_edgePairs.Insert((unsigned int)B, (int)A->e[2]);
                        RECORD(DotGroupXZ)
                    }
                }
            }
        }
    }
    return hits;
}

// Car body contact response: turns the contact records into forces/torques on the body.

#include "cross_product.h"

#define NEG(f) (*(unsigned int*)&(f) & 0x80000000)
// Stage per-surface tables indexed by the triangle's id.
#define SID(c) ((c)->tri->surfaceId)

inline int FB(float f) { return *(int*)&f; }

// Hand-written x87 blocks (inline assembler in the original).

inline void CrossAsm(float* o, const float* a, const float* b)
{
    __asm {
        mov ecx, a
        mov edx, b
        mov eax, o
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx]
        fxch st(2)
        fsubp st(5), st
        fsubp st(3), st
        fsubp st(1), st
        fxch st(2)
        fstp dword ptr [eax]
        fstp dword ptr [eax+4]
        fstp dword ptr [eax+8]
    }
}

// Small vector helpers shared by Respond and ResolveContacts.
static inline void Zero(Vec3& v) { v.x = v.y = v.z = 0.0f; }
// One reader for the stage's per-surface tables (friction twice, elasticity).
static inline float SurfaceValue(const float* table, const BodyContact* c) { return table[c->tri->surfaceId]; }
// Component-wise scale, used by ResolveContacts (see the fakematch line there).
static inline void Scale(Vec3& v, const Vec3& s) { v.x *= s.x; v.y *= s.y; v.z *= s.z; }
// Force at a point: accumulates force and torque (Vec3 members at +0x1e4 / +0x1f0).
static inline void AddWorldForce(CarBody* b, const Vec3& f, const Vec3& pt)
{
    Vec3 arm;
    b->force += f;
    arm = pt;
    arm -= b->centre;
    b->torque += CrossProduct(f, arm);
}

// Friction force for a contact: the full force above the grip limit, scaled down below it (used by Respond).
static inline float GripForce(float force, float speed, float grip)
{
    return speed < grip ? (speed / grip) * force : force;
}
// Reciprocal per component and lower bound of a positive float; shared by Respond and ResolveContacts.
static inline void Invert(Vec3& v)
{
    v.x = 1.0f / v.x;
    v.y = 1.0f / v.y;
    v.z = 1.0f / v.z;
}
static inline void ClampAbove(float& v, float low)
{
    if (*(int*)&v < FB(low)) v = low;
}
// FUNCTION: RALLYTROPHY 0x41ef60
// Response of the body to its contact records: sums the approach velocities per axis, turns each contact into an impulse and
// a friction force on force2 / torque2 and force / torque, reports the hit to the car and leaves the strongest friction work for the sparks.
// flag: 1 = take the velocity at the point from the body, 0 = from the record.
// Nothing reads or writes unused3 (state 17, at -304; the same in 1.00's table); it stays because the
// original's unwind states count an object there.
// Its slot depends on the names of it and of the other locals (rule above Collide): with this set of named locals
// unused3's name has to fall in hash bucket 4 to 6 (tools/localslots.py): f, friction, tmp and res fit as well; m, r, v or
// arm do not. The surface's friction limit `grip` is a named value of loop 2 for that; which of the loop's values had a name
// is a guess. Names for the inverse length, the speed, the force, the denominator of k, the normal velocity and the friction
// in loop 3 change the code.
// The free helpers are right here: `v *= k` for the Scale of av, vel or F changes the code (34 lines each).
// With the triangle's id as an int (as in 1.00) this text also gives the 1.00 function 0x41d420 instruction for instruction.
// History: analysis/history/car_body.md
void CarBody::Respond(Car* car, Stage* stage, int flag)
{
    if (contactCount == 0) {
        return;
    }
    Vec3 posS, negS;
    Zero(posS); Zero(negS);
    float limit = car != 0 ? car->damageSpeedMin : 1000.0f;
    Vec3 c = vel;
    unsigned int i;
    BodyContact* ct = contacts;
    for (i = 0; i < contactCount; i++, ct++) {
        Vec3 v;
        Vec3 av;
        if (flag != 0) {
            v = c;
            v += PointVel(ct->pt);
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
    Zero(fp); Zero(fn);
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
                Xform(&bv.x, &rn.x, inertia.m);
                CrossAsm(&rn.x, &bv.x, &r.x);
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
                    // The grip limit is named: its 4 bytes give unused3 (loop 3) the original's unwind slot.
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
                        // DotXYZ() gives the original's association (z + y) + x.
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
            // Nothing reads or writes unused3; the original's unwind states count an object here.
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
            // fakematch: 2026-12-23 (iteration 314): the sum in two statements; DotXYZ(dir, m) or one expression loads the z product first.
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
            AddWorldForce(this, -g, ct->pt);
        }
    }
    Integrate();
    contactCount = 0;
}

#undef V
#undef NEG
// 0x41fc60: resolve accumulated contacts of a car body into linear/angular impulses. Types: include/car_body_impulse.h.

#include "cross_product.h"

#include <stddef.h>
typedef char ImpOffsetCheck[(offsetof(CarBody, position) == 0x14 && offsetof(CarBody, local) == 0x20 && offsetof(CarBody, invMass) == 0x130
                             && offsetof(CarBody, force2) == 0x1fc && offsetof(CarBody, torque2) == 0x208 && offsetof(CarBody, centre) == 0x224
                             && offsetof(CarBody, maxImpact) == 0x240 && offsetof(CarBody, hitPos) == 0x244 && offsetof(CarBody, hitImpulse) == 0x250
                             && offsetof(CarBody, hitNormal) == 0x25c && offsetof(Car, damageSpeedMin) == 0x1080
                             && offsetof(Stage, scene.elasticity) == 0x29c && offsetof(Stage, bodyFriction) == 0x42c
                             && offsetof(Stage, sparks) == 0x4cc) ? 1 : -1];
#define BITS(x) (*(int*)&(x))

// The point velocity against the normal in ResolveContacts, summed z, y, x like DotZYX of the exact ParallelShadow::RasteriseObject
// 0x4721b0 (src/parallel_shadow.cpp). The reference parameters put loop 1's field pointer on &c->n.z (c + 0x20) as in the original.

static inline float Dot(const Vec3& a, const Vec3& b) { return (a.z * b.z + a.y * b.y) + a.x * b.x; }

// FUNCTION: RALLYTROPHY 0x41fc60
// Response to the contacts of CollideWith (car against car or sign): a fully elastic impulse (factor 2) without friction, and the damage report.
// ln.x is a tie-break by symbol numbers: the address temporary of c->n.x must be 3 mod 4, that of c->n.y odd and of c->n.z even,
// and the row pointer of ln.x 4 or 5 mod 8. Four spellings together give that: w weighted in place as in Respond (no tx / ty / tz),
// Scale() for t and j, one counter for both loops as in Respond, no separate `imp`.
// History: analysis/history/car_body.md
void CarBody::ResolveContacts(Car* car, void* unused)
{
    if (contactCount == 0) {
        return;
    }
    Vec3 pos, neg;
    Zero(pos); Zero(neg);
    float thresh;
    if (car != 0) thresh = car->damageSpeedMin; else thresh = 1000.0f;
    BodyContact* c = contacts;
    unsigned i;
    for (i = 0; i < contactCount; i++, c++) {
        Vec3 vv(c->v);
        float dot = Dot(vv, c->n);
        if ((BITS(dot) & 0x80000000) == 0) {
            c->active = 0;
            continue;
        }
        c->active = 1;
        Vec3 t(c->n);
        Scale(t, dot);
        c->v = vv;
        c->imp = t;
        if (BITS(t.x) & 0x80000000) neg.x += t.x; else pos.x += t.x;
        if (BITS(t.y) & 0x80000000) neg.y += t.y; else pos.y += t.y;
        if (BITS(t.z) & 0x80000000) neg.z += t.z; else pos.z += t.z;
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
        if (BITS(w.x) & 0x80000000) w.x = w.x * neg.x; else w.x = w.x * pos.x;
        if (BITS(w.y) & 0x80000000) w.y = w.y * neg.y; else w.y = w.y * pos.y;
        if (BITS(w.z) & 0x80000000) w.z = w.z * neg.z; else w.z = w.z * pos.z;
        // fakematch: 2026-12-23 (iteration 315): Scale() reads c->imp through a reference, which numbers its address temporaries before c->n's; three `w.x = w.x * c->imp.x;` lines (as in Respond) swap products below.
        Scale(w, c->imp);
        float pen = -((w.y * c->n.y + w.x * c->n.x) + w.z * c->n.z);
        if (pen > 0.0f) {
        Vec3 r, rn, av;
        r = c->pt;
        r -= centre;
        rn = CrossProduct(r, c->n);
        Xform(&av.x, &rn.x, inertia.m);
        CrossAsm(&rn.x, &av.x, &r.x);
        // The parentheses keep the original's (y + z) + x before + invMass.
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
                // Contact point and normal in car axes for the damage.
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
