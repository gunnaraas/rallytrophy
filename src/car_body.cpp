// 2026-12-14 (iteration 175, type A): one TU with the former unk_41c390.cpp (0x41c390..): the HashMap DAT_00508510 (its `_$E` 0x41ba30, right after the pair 0x41b9f0) is referenced only from these two
// files (iteration 174). The partial `CarBody` view of unk_481390.h is hidden here by CARBODY_FULL_LAYOUT (the Stage TUs' STAGE_FULL_LAYOUT pattern); defining the full class for every user
// of unk_481390.h (reached by all files through rallytrophy.h) flips 242 functions, so the other users keep the partial view. `_$E` numbers renumbered (renum.py).
// Formerly src/unk_41b9e0.cpp.
// CarBody (Car+0x24 rigid body): lifecycle and integrator, 0x41b9e0-0x41c3?? Types: include/car_body.h.
// 2026-12-14 (TU split, iteration 172): BodyAttachRef::Update 0x41b9e0 moved to unk_41b7f0.cpp (it precedes the pair 0x41b9f0, i.e. belongs to the TU of 0x41b7f0); this file is the TU 0x41ba30..0x41c220.
#include "stage.h"
#include "car_body.h"
#include "mesh_list.h"
#include "hash_map.h"
// 2026-12-14 (iteration 168): one TU with the former unk_41ca70.cpp, unk_41ef60.cpp and unk_41fc60.cpp
// (ColBody::Collide 0x41ca70, RespBody::Respond 0x41ef60 and FUN_0041fc60 sit between SetCollision3 0x41ca00 and operator-
// 0x4203b0 of this file in the original; unk_41d7d0.cpp (0x41d7d0) is the fourth member, left separate: its header declares a
// different CTri/Plane/CContact than unk_41ca70.h, so it needs a type unification first). Xform/CrossAsm copies unified.
// 2026-12-14 (iteration 169): CTri/CHit(CContact)/CPlane(Plane) unified in unk_41ca70.h; unk_41d7d0.cpp (U40A850Body::FUN_0041d7d0
// 0x41d7d0) merged in at its address position and deleted.
// Car rigid-body integration (PhysBody) and Vec3 helpers.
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


// Compiler-generated $E initialiser and atexit registration of this global.
HashMap g_edgePairs;  // 0x508510


static inline const Vec3* Addr(const Vec3& v) { return &v; }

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

// 2026-12-22 (iteration 288): 0x41ba60 is CarBody::PlaneMask (defined below); CollideWith's cells go through VertMask. Old line:
#if 0
extern unsigned int __cdecl FUN_0041ba60(const float* planes, const float* p);   // plane outcode
#endif

// 2026-12-19 (iteration 277): BodyTail was a view of the CarBody (model = attach, contacts = elems, cnt = contactCount) and FL(p, 0x130) its
// invMass; CollideWith reads the real members now. Old text:
#if 0
struct BodyTail {                      // contact bookkeeping at the end of a body
    char u0[0x234];
    ColModel** model;                  // 0x234
    CHit* contacts;                // 0x238
    int cnt;                           // 0x23c
};
#define B1(p) ((BodyTail*)(p))
#define FL(p, o) (*(float*)((char*)(p) + (o)))
#endif

// Scales a vector in place.
// 2026-12-24 (iteration 337): only Respond and ResolveContacts still use it; CollideWith's records take Vec3::operator*=. Previous lines: commit f36ec135.
static inline void Scale(Vec3& v, float k)
{
    v.x *= k;
    v.y *= k;
    v.z *= k;
}

// DOT2: the original chains dot2 z,y,x for the shA edges and x,z,y for the shB edges.
// 2026-12-23 (iteration 314): the two sum orders as inline functions, used for both contact velocities. Previous lines (accumulating macros): commit e92556f4.
static __forceinline float DotGroupYZ(const Vec3& a, const Vec3& b) { return a.x * b.x + (a.y * b.y + a.z * b.z); }
static __forceinline float DotGroupXZ(const Vec3& a, const Vec3& b) { return (a.x * b.x + a.z * b.z) + a.y * b.y; }
// 2026-12-19 (iteration 277): RECORD calls CarBody::PointVel 0x4204f0 on this / other and counts on contactCount (were
// `((CPointVel*)this)->PointVel(hit)`, `((CPointVel*)other)->PointVel(hit)`, `B1(this)->cnt = B1(this)->cnt + 1;` and
// `B1(other)->cnt = B1(other)->cnt + 1;`: previous commit f85f30c).
// 2026-12-23 (iteration 313): point, normal and velocity as whole-vector copies, dv -= vb. Previous lines: commit ecb20a48.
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

// 2026-12-25 (iteration 355): one type on the SceneSphere for Sph and SphC (four floats each). Previous lines: commit 97095b5e.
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
// 2026-12-22 (iteration 288): CollideWith 0x41d7d0 calls Collide's VertMask(TVert*, const CPlane*) (same bytes; retires the
// `(float*)planes` / `(float*)(cell + 1)` casts and the FUN_0041ba60 alias). Old helper:
#if 0
static inline unsigned int Mask(int* cell, CPlane* planes)
{
    unsigned int m = *cell;
    if (m == 0) {
        m = FUN_0041ba60((float*)planes, (float*)(cell + 1));
        *cell = m | 0x100;
        return m;
    }
    return m & 0x3f;
}
#endif

// FUNCTION: RALLYTROPHY 0x41ba30
// SYMBOL: _$E19
// 2026-12-15 (iteration 209): was `// SYMBOL: _$E15`; static-init numbering shifted when unk_45e480.h was included (the init stub is _$E19: it calls the HashMap ctor 0x402ca0; _$E20 is the dtor stub).

// FUNCTION: RALLYTROPHY 0x41ba40
// SYMBOL: _$E21
// 2026-12-15 (iteration 209): was `// SYMBOL: _$E17`; same shift.



static __forceinline void Z3(Vec3& v){ v.z = 0; v.y = 0; v.x = 0; }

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
// 2026-12-24 (iteration 341): dt is written as 0.01f; the scale is a Vec3. Previous lines: commit a8c87605.
// Zero-store groups live in inline free helpers (Z3) so they keep source position against EH-state and vtable stores.
// History: analysis/history/car_body.md


// 2026-12-15 (iteration 218): proto is the model part (ModelObject), scale / up are RawVec3 (were `const CarBody* proto, const DWORD* s, const DWORD* u`).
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
    pu->x = u->x;
    pu->y = u->y;
    pu->z = u->z;
    centre = position + centerOfMass * local;
    Z3(force);
    Z3(torque);
    Z3(force2);
    dt = 0.01f;
    Z3(torque2);
#if 0 // 2026-12-15 (iteration 217): ModelObject::meshes (was the Meshes() view of meshHead); the old line:
    Meshes().Insert((const MeshModel*)((CarBody*)proto)->Meshes().At(0), 0.0f); // MeshNode derives MeshModel at offset 0 (defined in model_triangle_cache.h)
#endif
#if 0 // 2026-12-15 (iteration 218): proto is a ModelObject now (no CarBody cast); the old line:
    meshes.Insert((const MeshModel*)((CarBody*)proto)->meshes.At(0), 0.0f); // MeshNode derives MeshModel at offset 0 (defined in model_triangle_cache.h)
#endif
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
    // 2026-12-19 (iteration 276): d268 is bestWork (previous line `d268 = 0;`: commit bed2c18).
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
    // 2026-12-19 (iteration 276): d268 is bestWork (previous line `d268 = 0;`: commit bed2c18).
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
    // inertia = rot with rows scaled by the inverse scale, then multiplied by the rotation transpose
    inertia = local;
    float sx = scaleInv.x;
    SceneTransform* mi = &inertia;
    mi->m[0] *= sx; mi->m[1] *= sx; mi->m[2] *= sx;
    float sy = scaleInv.y;
    inertia.m[4] *= sy; inertia.m[5] *= sy; inertia.m[6] *= sy;
    float sz = scaleInv.z;
    inertia.m[8] *= sz; inertia.m[9] *= sz; inertia.m[10] *= sz;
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
// Scaling goes through ScenePoint's inline copy constructor (`ScenePoint t(force)`): its dead x copy folds away, so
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
void CarBody::Damp(float a, float b)
{
    linMom -= (linMom * a) * dt;
    angMom -= (angMom * b) * dt;
    vel = linMom;
    vel *= invMass;
    Rot3(&angVel.x, &angMom.x, inertia.m);
}

// 2026-12-15 (iteration 218): PhysBody retired: UpdateDerived / FUN_0041c540 / SetCollision* are CarBody members (pos = position, m = local.m, q = src14c,
// a / b / c = up, v224 = centre, v19c / v1a8 / v1cc / v1d8 = linMom / angMom / vel / angVel, basis = inertia.m, t130 = invMass, id230 = depth, collision =
// attach). The PhysBody code lines of these functions follow the CarBody versions, disabled (their comment lines stay above the CarBody ones).
// FUNCTION: RALLYTROPHY 0x41c390
void CarBody::UpdateDerived()
{
    Vec3 off;
    orientation.ToMatrix(local.m);
    Xform(&off.x, &centerOfMass.x, local.m);
    centre = position;
    centre.x = off.x + centre.x;
    centre.y = off.y + centre.y;
    centre.z = off.z + centre.z;
    UpdateInertia();
    vel = linMom * invMass;
    Rot(&angVel.x, &angMom.x, inertia.m);
}

// FUNCTION: RALLYTROPHY 0x41c540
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
    // 2026-12-24 (iteration 337): whole-vector subtract; with it pz needs no cast (fakematch resolved). Previous lines: commit f36ec135.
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

#if 0 // the PhysBody text of the five functions (their comments are above the CarBody versions)
void PhysBody::UpdateDerived()
{
    Vec3 off;
    q.ToMatrix(m);
    Xform(&off.x, &a, m);
    v224[0] = *(DWORD*)&pos.x;
    v224[1] = *(DWORD*)&pos.y;
    v224[2] = *(DWORD*)&pos.z;
    *(float*)&v224[0] = off.x + *(float*)&v224[0];
    *(float*)&v224[1] = off.y + *(float*)&v224[1];
    *(float*)&v224[2] = off.z + *(float*)&v224[2];
    Refresh();
    const DWORD* r = (const DWORD*)Addr(v19c * t130);
    v1cc[0] = r[0];
    v1cc[1] = r[1];
    v1cc[2] = r[2];
    Rot(&v1d8.x, &v1a8.x, basis);
}

struct QuatTmp {
    float x, y, z, w;
    ~QuatTmp() {}
};

void PhysBody::FUN_0041c540()
{
    Vec3 w = v1d8;
    Vec3 off;
    Xform(&off.x, &a, m);
    v224[0] = *(DWORD*)&pos.x;
    v224[1] = *(DWORD*)&pos.y;
    v224[2] = *(DWORD*)&pos.z;
    Vec3* V = (Vec3*)v224;
    *V += *(ScenePoint*)v1cc * dt;
    { Vec3* W = (Vec3*)v224; W->x = off.x + W->x; W->y = off.y + W->y; W->z = off.z + W->z; }
    QuatTmp dq;
    Quat* qp = &q;
    float py, pz, pw, px;
    // fakematch: the original has a block boundary between the four products and their scaling (dq is constructed
    // first, yet the products are evaluated in place); a branch that only constant propagation removes gives it.
    // `int once = 1; if (once)` and a loop over the scaling/add/normalise statements are byte-identical.
    for (int i = 0; i < 1; i++) {
        py = w.x * qp->z + w.y * qp->w - w.z * qp->x;
        pz = (float)(double)(w.y * qp->x) + w.z * qp->w - w.x * qp->y; // fakematch: the cast puts this term first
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
    float n3 = q.w, n2 = q.z, n1 = q.y, n0 = q.x;
    float n = n3 * n3 + n2 * n2 + n1 * n1 + n0 * n0;
    if (n < DAT_004e1438 || n > DAT_004e1430) {
        float s = DAT_004e1348 / (float)sqrt(n);
        float* f = &q.x;
        f[0] = s * q.x;
        f[1] = s * f[1];
        f[2] = s * f[2];
        f[3] = s * f[3];
    }
    q.ToMatrix(m);
    Vec3* pp = &pos;
    Xform(&off.x, &a, m);
    *(DWORD*)&pp->x = v224[0];
    *(DWORD*)&pp->y = v224[1];
    *(DWORD*)&pp->z = v224[2];
    pp->x -= off.x;
    pp->y -= off.y;
    pp->z -= off.z;
    const DWORD* r = (const DWORD*)&(off + pos);
    v224[0] = r[0];
    v224[1] = r[1];
    v224[2] = r[2];
    Refresh();
    Rot(&v1d8.x, &v1a8.x, basis);
}

void PhysBody::SetCollision(CollisionPart* part)
{
    id230 = part->id;
    collision = new CollisionModel(part, 0);
}

void PhysBody::SetCollision2(CollisionPart* part)
{
    id230 = part->id;
    collision = new CollisionModel(part, 0, 0);
}

void PhysBody::SetCollision3(CollisionPart* part)
{
    id230 = part->id;
    collision = new CollisionModel(part, 0, 1);
}

#endif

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

// Adds the edge e to the lower or upper corner of the box, per component, by the sign bit of e
// (the same helper as Car::FUN_004581f0's in car_collision.cpp).
inline void Extend(const Vec3& e, Vec3& mn, Vec3& mx)
{
    unsigned int sign = 0x80000000;
    unsigned int sx = *(unsigned int*)&e.x;
    float a = e.x;
    if (sign & sx) { float t = a; t = t + mn.x; mn.x = t; } else { float t = a; t = t + mx.x; mx.x = t; }
    unsigned int sy = *(unsigned int*)&e.y;
    float b = e.y;
    if (sign & sy) { float t = b; t = t + mn.y; mn.y = t; } else { float t = b; t = t + mx.y; mx.y = t; }
    unsigned int sz = *(unsigned int*)&e.z;
    float c = e.z;
    if (sign & sz) { float t = c; t = t + mn.z; mn.z = t; } else { float t = c; t = t + mx.z; mx.z = t; }
}

// Outcode of a vertex against the six box planes, cached in the vertex's flag word (0x100 = computed).
// 2026-12-23 (iteration 313): moved up from the Respond helpers; CollideWith's planes use it too.
static __forceinline float DotXYZ(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// 2026-12-23 (iteration 326): __forceinline, so that it still expands inside TriMask below. Previous line: commit 287a887f.
static __forceinline unsigned int VertMask(TVert* v, const FrustumPlane* pl)
{
    // 2026-12-23 (iteration 313): one exit, as in CollideWith's three joins (the result is in eax on both arms). Previous lines: commit ecb20a48.
    unsigned int mask;
    unsigned int c = v->pad;
    if (c == 0) {
        // 2026-12-22 (iteration 288): the real CarBody::PlaneMask 0x41ba60 (was the CPMask view, `c = CPMask::Mask(&pl[0].n.x, &v->x);`,
        // previous commit 616d4ef); Collide's bytes identical, its call now resolves to 0x41ba60.
        mask = CarBody::PlaneMask(&pl[0].normal.x, &v->position.x);
        v->pad = mask | 0x100;
    } else {
        mask = c & 0x3f;
    }
    return mask;
}
// The outcode bits shared by a triangle's three vertices (0 = not completely outside one plane).
// 2026-12-23 (iteration 326): one helper for both triangle loops. The vertices are its arguments: 1.00's Collide (0x41b5e8) loads all three
// before the first mask.
static inline unsigned int TriMask(TVert* v0, TVert* v1, TVert* v2, const FrustumPlane* pl)
{
    unsigned int c = ~0u;
    c &= VertMask(v0, pl);
    c &= VertMask(v1, pl);
    c &= VertMask(v2, pl);
    return c;
}

// 2026-12-19 (iteration 276): row i of a rotation matrix as a vector (CarBody::Collide reads the body's axes, SceneNode::local rows
// 0 / 1 / 2, where the ColBody view had Vec3 members ax / ay / az at 0x20 / 0x30 / 0x40).
#if 0 // 2026-12-20 (iteration 281): SceneTransform::Row (include/scene_object.h) is this helper; Collide reads local.Row(n). Old line:
inline Vec3& Axis(SceneTransform& m, int i) { return *(Vec3*)&m.m[i * 4]; }
#endif

#define NEG(f) (*(unsigned int*)&(f) & 0x80000000)

// 2026-12-19 (iteration 276): the records are BodyElem (was `CHit*& hit`, previous commit bed2c18).
static __forceinline void Record(BodyContact*& hit, Tri* t, const Vec3& cp, const Vec3& n)
{
    hit->tri = t;
    // 2026-12-22 (iteration 312): whole-vector copies, same bytes. Previous lines: commit 8b843699.
    hit->pt = cp;
    hit->n = n;
    hit++;
}

// 2026-12-24 (iteration 338): the edges are scaled in Collide by Vec3's operator*= (was the ScaleEdge helper, its width assigned inside the first product). Previous lines: commit 4b5812f9.

// Moves one coordinate of the lower or upper corner by the edge component e, by e's sign bit (Extend above for one field). A macro: the edges'
// fields have to be mentioned in Collide itself, then they are numbered before ScaleEdge's width and the width stays the first factor.
#define EXTEND(e, mn, mx) { float len = e; if (NEG(e)) mn += len; else mx += len; }

// original: FUN_0041ca70
// FUNCTION: RALLYTROPHY 0x41ca70
// 2026-12-23 (iteration 328): still exact; the unwind entry of the unused object now has the original's slot (ebp-0x80). Traced: a named local that
// nothing references keeps the offset it gets while the locals are read: minus the sizes of all named locals listed up to and including it, in the order
// of the front end's 16-bucket name hash. So the names of the locals decide it. Renamed to CollideWith's words: sph -> cc, pl -> planes, pt -> p, q2 -> v
// (computed before compiling). Names only; previous lines: commit 3c7de961.
// Collides the body's box with the collected track triangles: culls them by the moved box and its planes, then records the contacts.
// 2026-12-23 (iteration 327): 54 -> EXACT. Traced: in the original an entry without code takes the integer slot of cycle 28: the x87 copy of the edge's
// width (ScaleEdge above). The width is the first factor only if its symbol number is above those of ey.y / ey.z / ez.y / ez.z, so these are mentioned
// in this function (EXTEND, not the inline Extend). The body of EXTEND was chosen among nine spellings: it decides the order of tc's squares.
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
    // 2026-12-23 (iteration 327): through ScaleEdge. Previous lines: commit f7c445ca.
    // fakematch: 2026-12-24 (iteration 338): the parentheses leave the x87 copy the note above describes (without them 6 bytes). Previous lines: commit 4b5812f9.
    ex *= (box.max.x - box.min.x);
    ey *= (box.max.y - box.min.y);
    ez *= (box.max.z - box.min.z);
    Xform(&mn.x, &box.min.x, &local.Row(0).x, &position.x);
    mx = mn;
    // 2026-12-23 (iteration 327): one form for the nine edge components. Previous lines: commit f7c445ca.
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
    // 2026-12-22 (iteration 304): the original's store order here (vertex marks 0x28 / 0x30 / 0x2c, edges 0x38 / 0x34) is what VC6
    // emits for ascending source order; with `while` and one `tail = t` after the if / else: 3430 -> 3428 bytes, 2390 -> 2267 differing.
    // Previous lines: commit f290d75b.
    // 2026-12-23 (iteration 315): a for loop, with the indices in ib / ia. Previous lines: commit c9eaac7c.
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
            // (tag removed 2026-12-24, iteration 344: the original's unwind table shows this object, so it is evidence and not steering) 2026-12-23 (iteration 327): unused, as in CollideWith. The original has this object too (EH state 8, empty destructor, no other
            // instruction); 1.00 has it at the same place (0x41b170: state 3 at ebp-0x5c, after pt; also unused).
            Vec3 v;
            // 2026-12-22 (iteration 312): the plane points add `position` itself (&this->position is operator+'s argument, no copy). Previous lines: commit 8b843699.
            // LEAD, not merged: the original's unwind map has one more empty-destructor object here (state 8, ebp-0x80); what it is, is not known.
            // 2026-12-23 (iteration 315): an unused Vec3 here gives the original's state 8 and its parents, but its slot is ebp-0x14c, not
            // ebp-0x80: by the slot rule the original has only 0x64 bytes of locals before it, so it was not a plain local after pl and pt.
            // LEAD, not merged: with `Vec3 dead;` here 403 differing bytes and 390 raw lines, without it 451 and 805 (same size, 3423). Left out: the slot does not fit and the function is not exact.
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
            // 2026-12-22 (iteration 303): the original calls Vec3's unary minus here as for pl[1] and pl[5] (its call at +0x62d); calls now
            // 39 = 39, 2393 -> 2390 differing, 3416 -> 3430 bytes (original 3423). Previous lines: commit 416f2662.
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
                // 2026-12-23 (iteration 326): through TriMask. Previous lines: commit 287a887f.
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
                        // 2026-12-22 (iteration 312): the original copies the centre (y and z through the stack), 12 bytes of its frame.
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
                                // 2026-12-22 (iteration 312): declared here, not before the loops: the original is in EH state 0x10
                                // (not 0x11) at the loop entry and goes to 0x12 in one store.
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
// 2026-12-19 (iteration 276): the ColBody definition replaced above (previous commit bed2c18):
#if 0
int ColBody::Collide(TriCollector* q, int unused)
{
    CBox* b = box;
    nHits = 0;
    if (b == 0) {
        return 0;
    }
    float* bp = b->mn;
    Vec3 ex = ax;
    Vec3 ey = ay;
    Vec3 ez = az;
    Vec3 mn, mx;
    ex.x = (bp[3] - bp[0]) * ex.x;
    ex.y = (bp[3] - bp[0]) * ex.y;
    ex.z = (bp[3] - bp[0]) * ex.z;
    ey.x = (bp[4] - bp[1]) * ey.x;
    ey.y = (bp[4] - bp[1]) * ey.y;
    ey.z = (bp[4] - bp[1]) * ey.z;
    ez.x = (bp[5] - bp[2]) * ez.x;
    ez.y = (bp[5] - bp[2]) * ez.y;
    ez.z = (bp[5] - bp[2]) * ez.z;
    Xform(&mn.x, bp, &ax.x, &pos.x);
    mx = mn;
    if (NEG(ex.x)) mn.x = mn.x + ex.x; else mx.x = mn.x + ex.x;
    if (NEG(ex.y)) mn.y = mn.y + ex.y; else mx.y = mn.y + ex.y;
    if (NEG(ex.z)) mn.z = mn.z + ex.z; else mx.z = mn.z + ex.z;
    Extend(ey, mn, mx);
    Extend(ez, mn, mx);

    // keep the triangles whose box overlaps the body's box
    Tri* head = 0;
    Tri* tail = 0;
    Tri** it = q->hits.begin();
    Tri** end = q->hits.end();
    for (; it != end; it++) {
            Tri* t = *it;
            unsigned int s = t->sel;
            float yb = t->v[(s >> 4) & 3]->y;
            float ya = t->v[(s >> 6) & 3]->y;
            if (ya >= mn.y && yb <= mx.y) {
                float xb = t->v[s & 3]->x;
                float xa = t->v[(s >> 2) & 3]->x;
                if (xa >= mn.x && xb <= mx.x) {
                    float zb = t->v[(s >> 8) & 3]->z;
                    float za = t->v[(s >> 10) & 3]->z;
                    if (za >= mn.z && zb <= mx.z) {
                        t->v[0]->pad = 0;
                        t->v[2]->pad = 0;
                        t->v[1]->pad = 0;
                        *t->e[1] = 0;
                        *t->e[0] = 0;
                        *t->e[2] = 0;
                        t->next = 0;
                        if (head == 0) {
                            head = t;
                            tail = t;
                        } else {
                            tail->next = t;
                            tail = t;
                        }
                    }
                }
            }
    }
    if (head == 0) {
        return 0;
    }
    {
            CPlane sph;
            CPlane pl[6];
            ScenePoint pt;
            Vec3 pp = pos;
            Xform(&sph.n.x, bp + 6, &ax.x, &pos.x);
            sph.d = bp[9];
            pl[0].n = az;
            pt = bp[2] * az + pp;
            pl[0].d = pt.x * az.x + pt.y * az.y + pt.z * az.z;
            pt = bp[5] * az + pp;
            pl[1].n = -az;
            pl[1].d = pt.x * pl[1].n.x + pt.y * pl[1].n.y + pt.z * pl[1].n.z;
            pt = bp[0] * ax + pp;
            pl[2].n = ax;
            pl[2].d = pt.x * ax.x + pt.y * ax.y + pt.z * ax.z;
            pt = bp[3] * ax + pp;
            pl[3].n.x = -ax.x; pl[3].n.y = -ax.y; pl[3].n.z = -ax.z;
            pl[3].d = pt.x * pl[3].n.x + pt.y * pl[3].n.y + pt.z * pl[3].n.z;
            pt = bp[1] * ay + pp;
            pl[4].n = ay;
            pl[4].d = pt.x * pl[4].n.x + pt.y * pl[4].n.y + pt.z * pl[4].n.z;
            pt = bp[4] * ay + pp;
            pl[5].n = -ay;
            pl[5].d = pt.x * pl[5].n.x + pt.y * pl[5].n.y + pt.z * pl[5].n.z;

            // keep the triangles not entirely outside one of the planes
            Tri* scan = head;
            head = 0;
            tail = 0;
            while (scan != 0) {
                Tri* cur = scan;
                unsigned int c = VertMask(scan->v[0], pl);
                c &= VertMask(scan->v[1], pl);
                c &= VertMask(scan->v[2], pl);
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
            ColModel* model = box->model;
            model->Transform(&ax.x, &pos.x);
            model->ClearInts();
            DAT_00508510.Init();
            int result = 0;
            Tri3 ta, tb;
            Vec3 cp;
            CHit* hit = hits;
            Tri* mt = (Tri*)model->tris;
            int nTris = model->nTris;
            int cnt = 0;
            int gen = 1;
            for (Tri* t = head; t != 0; t = t->next, gen++) {
                Tri* m = mt;
                const float* v0 = &t->v[0]->position.x;
                const float* v1 = &t->v[1]->position.x;
                const float* v2 = &t->v[2]->position.x;
                const Vec3* tn = &t->n;
                ta.Init(v0, v1, v2, &tn->x, t->d);
                for (int n = nTris; n != 0; n--, m++) {
                        float rr = (m->r + t->r) * (m->r + t->r);
                        float dx = m->c[0] - t->c[0], dy = m->c[1] - t->c[1], dz = m->c[2] - t->c[2];
                        float dd = dz * dz + dy * dy + dx * dx; // original sums z,y then x
                        int touch = *(int*)&dd <= *(int*)&rr;
                        if (touch) {
                            const float* w0 = &m->v[0]->position.x;
                            const float* w1 = &m->v[1]->position.x;
                            const float* w2 = &m->v[2]->position.x;
                            if (ta.Overlap(w0, w1, w2, &m->n.x, m->d)) {
                                Vec3 nrm;
                                if (*m->e[0] != gen && ta.EdgeDist(w0, w1, &cp.x, &nrm.x) < DAT_004e1348) {
                                    *m->e[0] = gen;
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                if (*m->e[1] != gen && ta.EdgeDist(w1, w2, &cp.x, &nrm.x) != DAT_004e1348) {
                                    *m->e[1] = gen;
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                if (*m->e[2] != gen && ta.EdgeDist(w2, w0, &cp.x, &nrm.x) != DAT_004e1348) {
                                    *m->e[2] = gen;
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                tb.Init(w0, w1, w2, &m->n.x, m->d);
                                if (DAT_00508510.Find((unsigned int)m, (int)t->e[0]) == 0 && tb.EdgeDist(v0, v1, &cp.x, &nrm.x) < DAT_004e1348) {
                                    DAT_00508510.Insert((unsigned int)m, (int)t->e[0]);
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                if (DAT_00508510.Find((unsigned int)m, (int)t->e[1]) == 0 && tb.EdgeDist(v1, v2, &cp.x, &nrm.x) < DAT_004e1348) {
                                    DAT_00508510.Insert((unsigned int)m, (int)t->e[1]);
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                if (DAT_00508510.Find((unsigned int)m, (int)t->e[2]) == 0 && tb.EdgeDist(v2, v0, &cp.x, &nrm.x) < DAT_004e1348) {
                                    DAT_00508510.Insert((unsigned int)m, (int)t->e[2]);
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                            }
                        }
                }
            }
            if (cnt != 0) {
                result = 2;
                nHits = cnt;
            }
            return result;
    }
}
#endif
// FUNCTION: RALLYTROPHY 0x41d7d0
// 2026-12-23 (iteration 328): still exact; the unused object's unwind slot is the original's (ebp-0x68), by the name rule above Collide 0x41ca70.
// q -> v, shA / shB -> ta / tb (Collide's names), c1 / c2 -> hit1 / hit2 (here and in the macro RECORD). Names only; previous lines: commit 3c7de961.
// 2026-12-23 (iteration 326): 81 -> 0, exact. Computed: the reloads of v[0] / v[2] take edx / ecx / ecx when the pad webs outrank them, which
// needs two more webs in the block before the first mask and one fewer in the third: TriMask taking the three vertices gives both. A (head)
// declared before shA / shB settled the last 4 lines (found by trying). A named mask variable here costs 24 lines.
// History: analysis/history/car_body.md
int CarBody::CollideWith(CarBody* other, int flag)
{
    // 2026-12-22 (iteration 288): the box is read through the typed ColHolder (box.a / box.b corners, box.c centre, box.d radius); was
    // `float* bx = (float*)attach;` with bx[1..10] (bx + 7, bx[10], bx[3] / bx[6] / bx[1] / bx[4] / bx[2] / bx[5]), previous commit 616d4ef.
    // Same bytes.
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
    // 2026-12-23 (iteration 313): each loop starts its own pointer from om->tris and steps it with the counter (the original's second
    // pointer is the plain element pointer, no offset). Previous lines: commit ecb20a48.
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
                // 2026-12-22 (iteration 288): Collide's VertMask (was `c &= Mask(&t->v[k]->pad, planes);`, previous commit 616d4ef).
                // 2026-12-23 (iteration 326): through TriMask. Previous lines: commit 287a887f.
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
    // 2026-12-23 (iteration 326): A before the two shapes. Previous lines: commit 287a887f.
    Tri* A = head;
    Tri3 ta, tb;
    // 2026-12-19 (iteration 277): the records are BodyElem (were `CHit* c2 = B1(other)->contacts + B1(other)->cnt;` / `CHit* c1 =
    // B1(this)->contacts + B1(this)->cnt;`, previous commit f85f30c).
    // 2026-12-20 (iteration 281): A, c1, c2 in the original's store order (A = head right after Init, c1 from `this` before c2; previous
    // order c2, c1, v1, A: commit 6c4453f).
    BodyContact* hit1 = contacts + contactCount;
    BodyContact* hit2 = other->contacts + other->contactCount;
    int hits = 0;
    int gen = 1;
    Vec3 v1 = vel;
    Vec3 v2 = other->vel;
    // 2026-12-19 (iteration 277): invMass (was `FL(this, 0x130)` / `FL(other, 0x130)` in the three lines, previous commit f85f30c).
    float f = 1.0f / (invMass + other->invMass);
    // 2026-12-20 (iteration 278): each share is the body's invMass scaled by f, the spelling of the exact sibling 0x453940 (src/unk_452b20.cpp,
    // `float a2 = range1; a2 *= t2;`): the original loads invMass and multiplies by the f it keeps (`fld [this+0x130]; fmul st,st(1)`, then
    // `fstp st(0)`) (previous lines `float f1 = invMass * f;` / `float f2 = other->invMass * f;`: commit d3332be).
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

// 2026-12-15 (iteration 230): PV / PVm retired: unused in this file (the real Vec3::operator*(float) 0x40b0c0 is used where needed). Old text:
#if 0
struct PV { float x, y, z; };
struct PVm { float x, y, z; PV operator*(float k) const; };   // 0x40b0c0, POD result read through eax
#endif
// 2026-12-15 (iteration 207): CrossProduct is declared in include/cross_product.h.
#include "cross_product.h"
#if 0 // 2026-12-15 (iteration 207): superseded, kept for its comment
Vec3 CrossProduct(const Vec3& a, const Vec3& b); // 0x4203e0 cross product
#endif

#define NEG(f) (*(unsigned int*)&(f) & 0x80000000)
// Stage per-surface tables indexed by the triangle's id.
#if 0 // 2026-12-19 (iteration 276): the record's tri is the Tri (its id 0x10). Old line (previous commit bed2c18):
#define SID(c) (*(short*)((c)->tri + 0x10))
#endif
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

// 2026-12-22 (iteration 312): small vector helpers shared by Respond and ResolveContacts.
static inline void Zero(Vec3& v) { v.x = v.y = v.z = 0.0f; }
// 2026-12-23 (iteration 314): one reader for the stage's per-surface tables (friction twice, elasticity). Previous lines: commit e92556f4.
static inline float SurfaceValue(const float* table, const BodyContact* c) { return table[c->tri->surfaceId]; }
// 2026-12-23 (iteration 315): component-wise scale, used by ResolveContacts (see the fakematch line there).
static inline void Scale(Vec3& v, const Vec3& s) { v.x *= s.x; v.y *= s.y; v.z *= s.z; }
// Force at a point: accumulates force and torque (Vec3 members at +0x1e4 / +0x1f0).
// 2026-12-19 (iteration 276): on the CarBody (was `RespBody* b`, previous commit bed2c18).
static inline void AddWorldForce(CarBody* b, const Vec3& f, const Vec3& pt)
{
    Vec3 arm;
    b->force += f;
    arm = pt;
    arm -= b->centre;
    b->torque += CrossProduct(f, arm);
}

// 2026-12-24 (iteration 337): friction force for a contact: the full force above the grip limit, scaled down below it (used by Respond).
static inline float GripForce(float force, float speed, float grip)
{
    return speed < grip ? (speed / grip) * force : force;
}
// 2026-12-24 (iteration 337): reciprocal per component and lower bound of a positive float; shared by Respond and ResolveContacts.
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
// original: FUN_0041ef60
// FUNCTION: RALLYTROPHY 0x41ef60
// 2026-12-23 (iteration 328, code unchanged): unused3's unwind slot is -328, the original's -304. By the name rule above Collide the named locals listed
// before it are 24 bytes too many (12 if one 4-byte local precedes it in its block, 8 if it comes first there); renaming cannot remove them.
// 2026-12-23 (iteration 314): EXACT (104 -> 0 differing of 3319, x87check events 2 -> 0). What was left was symbol numbers (tools/c2trace/key.py):
// one `eps` local for the twelve 0.001f, SurfaceValue() at the three table reads (it loads elasticity before `imp`), m selected and scaled as floats
// component by component (no m2), fv copy-constructed, and the work sum split after x. unused3 (nothing reads or writes it) stays: the
// original's unwind states count an object there. Previous lines of the body: commit e92556f4.
// ehcheck: 1 definite finding stays: state 17 (unused3) is at ebp-0x130 in the original's unwind table, ebp-0x148 here; the original names 24 bytes less before it. The object is never used.
// 2026-12-23 (iteration 316): correction: the slot of an unused object depends on its name and the names of the other locals, not on the size of what is declared before it. 65 names for it give four slots
// (-0x138, -0x148, -0x154, -0x160), 234 variants with one other local renamed as well: never -0x130.
// Response of the body to its contact records (elems): sums the approach velocities per axis, turns each contact into an impulse and
// a friction force on force2 / torque2 and force / torque, reports the hit to the car and leaves the strongest friction work for the sparks.
// 2026-12-23 (iteration 332): still open. With unused3 alone in its own block (braces around m and what follows) the slot is -312 and the code exact;
// the last 8 bytes need two scalar locals fewer, and every removal tried changes the code (21 forms; `static const float eps` included).
// 2026-12-23 (iteration 334, code unchanged): the 24 bytes are explained, one numbering condition is left. grip, tg and f are ours: written as an inlined
// GripForce(force, speed, grip) called with the three products they held, the code differs only in three operand orders (12 lines), and the named locals
// before unused3 are 12 bytes fewer. With loop 3's `d` under a name of a later bucket (`dir`) localslots.py then gives unused3 -304, the original's
// slot (computed, not built). Left: about 6 more symbols (mod 8). With Scale(m, d) for the three `m *= d` lines, 6 assigned dummies are exact; with one
// helper for the sign-selected scale of `a`, 7 are. Lead, not merged: analysis/leads/respond_334_gripforce.patch.
// 2026-12-24 (iteration 335, code unchanged): the free helpers are right here: `v *= k` for the Scale of av, vel or F changes the code (34 lines each); for fv and m it is neutral.
// LEAD, not merged: GripForce plus helpers for the sign-selected scale of `a`, the clamps and the reciprocals, loop 3's `d` called `dir`: unused3 at -304 as in the original
// and one swap left (4 diff lines, the sum of loop 1's d). Condition fitted to three traces: number(v.x) - 2 * number(v.y) >= -1536 there; it is 625 - 2 * 1100 (here 662 - 2 * 1068).
// 2026-12-24 (iteration 335, second pass, code unchanged): the helpers of that lead tried in ResolveContacts: a clamp per float (`ClampAbove(pos.x, 0.001f)`) alone or with
// Invert(neg) / Invert(pos) keeps it exact; ScaleBySign does not in any of 5 signatures, and ClampAway cannot be shared (there neg.y / neg.z store the loaded DAT_004e1448, here -eps).
// With the shared two, GripForce as one ?: and `fv *= ct->f`: slot -304 and 12 diff lines left; one symbol fewer is needed between loop 1 and loop 2's `depth`.
// 2026-12-24 (iteration 337): still exact, with fewer invented locals: grip, tg, f and eps are gone (GripForce, 0.001f literals as in ResolveContacts), `limit` is one ?:, clamps and
// reciprocals are the helpers shared with ResolveContacts, loop 3's `d` is `dir`. Previous lines: commit 07a310e4. unused3 is at -300 now (was -328, original -304).
// Second witness: with the triangle's id as an int (it was one there) this text also gives the 1.00 function 0x41d420 instruction for instruction, as the previous text did;
// the 1.00 unwind table is the same as 1.01's (23 states, state 17 at -304). A second element pointer for loop 2 or loop 3 gives -304 but changes the code (30 / 38 lines).
// 2026-12-24 (iteration 338): code exact and unwind table equal: unused3 is at -304. The missing 4-byte local is a named value of loop 2; `grip` (the limit passed to GripForce),
// the surface's friction before `* 9.81f` or the surface's elasticity before `imp *` each give the original's code and slot, so which one had a name is a guess. Names for the
// inverse length, the speed, the force, the denominator of k, the normal velocity and the friction in loop 3 change the code. With this sum unused3's name has to fall in hash bucket
// 4 to 6 (tools/localslots.py): f, friction, tmp and res fit as well; m, r, v or arm do not. A selected scale as a Vec3 of its own is not optimised away, so the object is unused.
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
#if 0 // 2026-12-17 (iteration 256): copy-constructed a (its reference argument made imp.z the loop's induction base, ours +0x38)
            Vec3 a = ct->imp;
#endif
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
#if 0 // 2026-12-17 (iteration 256): v read through ct (now through the reference cv; same values)
                Vec3 vel = ct->v;
                vel -= ct->v.operator*(ct->v.x * ct->n.x + ct->v.y * ct->n.y + ct->v.z * ct->n.z);
#endif
                Vec3 vel;
                vel = ct->v;
                vel -= ct->v * DotXYZ(ct->v, ct->n);
                float t2 = vel.SquaredLength();
                if (t2 > 0.001f * 0.001f) {
                    float tl = (float)sqrt(t2);
                    Scale(vel, 1.0f / sqrtf(vel.SquaredLength()));
                    ct->len = tl;
                    ct->dir = vel;
                    // 2026-12-24 (iteration 338): the grip limit named; its 4 bytes give unused3 (loop 3) the original's unwind slot. Previous line: commit 4b5812f9.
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
                        // 2026-12-20 (iteration 279): parentheses on q.y and the three hitImpulse sums keep the original's association (z + y) + x (d8a61fb had none; VC6 re-associated them)
                        // 2026-12-22 (iteration 312): DotXYZ() gives that association without parentheses.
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
            // (tag removed 2026-12-24, iteration 344: the original's unwind table shows this object, so it is evidence and not steering) 2026-12-23 (iteration 314): nothing reads or writes unused3; the original's unwind states count an object here.
            Vec3 unused3;
            Vec3 m;
            Vec3 dir = ct->dir;
            m.x = NEG(dir.x) != 0 ? fn.x : fp.x;
            m.y = NEG(dir.y) != 0 ? fn.y : fp.y;
            m.z = NEG(dir.z) != 0 ? fn.z : fp.z;
#if 0 // 2026-12-17 (iteration 256): ct->f read three times (same values as below)
            m.x = dir.x * m.x;
            m.y = dir.y * m.y;
            m.x = ct->f * m.x;
            m.y = ct->f * m.y;
            m.z = ct->f * (m2 * dir.z);
#endif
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

// 2026-12-19 (iteration 276): the RespBody definition replaced above (previous commit bed2c18):
#if 0
void RespBody::Respond(void* car, void* stage, int flag)
{
    if (contactCount == 0) {
        return;
    }
    Vec3 posS(0.0f, 0.0f, 0.0f);
    Vec3 negS(0.0f, 0.0f, 0.0f);
    float limit;
    if (car != 0) {
        limit = ((RespCar*)car)->limit;
    } else {
        limit = 1000.0f;
    }
    Vec3 c = vel;
    unsigned int i;
    RespContact* ct = contacts;
    for (i = 0; i < contactCount; i++, ct++) {
        Vec3 v;
        Vec3 av;
        if (flag != 0) {
            v = c;
            v += FUN_004204f0(ct->pt);
        } else {
            v.x = ct->v.x;
            *(int*)&v.y = *(int*)&ct->v.y;
            *(int*)&v.z = *(int*)&ct->v.z;
        }
        float d = v.x * ct->n.x; d = v.y * ct->n.y + d; d = v.z * ct->n.z + d;
        if (NEG(d) == 0) {
            ct->active = 0;
        } else {
            ct->active = 1;
            av = ct->n;
            av.x *= d; av.y *= d; av.z *= d;
            ct->v = v;
            ct->imp.x = av.x;
            ct->imp.y = av.y;
            ct->imp.z = av.z;
            if (NEG(av.x) != 0) negS.x = negS.x + av.x; else posS.x = posS.x + av.x;
            if (NEG(av.y) != 0) negS.y = negS.y + av.y; else posS.y = posS.y + av.y;
            if (NEG(av.z) != 0) negS.z = negS.z + av.z; else posS.z = posS.z + av.z;
        }
    }
    if (*(int*)&posS.x < FB(0.001f)) posS.x = 0.001f;
    if (*(int*)&posS.y < FB(0.001f)) posS.y = 0.001f;
    if (*(int*)&posS.z < FB(0.001f)) posS.z = 0.001f;
    if (negS.x > DAT_004e1448) negS.x = -0.001f;
    if (negS.y > DAT_004e1448) negS.y = -0.001f;
    if (negS.z > DAT_004e1448) negS.z = -0.001f;
    negS.x = DAT_004e1348 / negS.x;
    negS.y = DAT_004e1348 / negS.y;
    negS.z = DAT_004e1348 / negS.z;
    posS.x = DAT_004e1348 / posS.x;
    posS.y = DAT_004e1348 / posS.y;
    posS.z = DAT_004e1348 / posS.z;
    float one = DAT_004e1348; float invDt = one / dt;

    Vec3 fp, fn;                    // accumulated impulse per axis (positive / negative parts)
    fp.x = fp.y = fp.z = 0.0f;
    fn.x = fn.y = fn.z = 0.0f;
    ct = contacts;
    for (i = 0; i < contactCount; i++, ct++) {
        if (ct->active != 0) {
#if 0 // 2026-12-17 (iteration 256): copy-constructed a (its reference argument made imp.z the loop's induction base, ours +0x38)
            Vec3 a = ct->imp;
#endif
            Vec3 a;
            a.x = ct->imp.x; a.y = ct->imp.y; a.z = ct->imp.z;
            if (NEG(a.x)) a.x = a.x * negS.x; else a.x = a.x * posS.x;
            if (NEG(a.y)) a.y = a.y * negS.y; else a.y = a.y * posS.y;
            if (NEG(a.z)) a.z = a.z * negS.z; else a.z = a.z * posS.z;
            a.x = a.x * ct->imp.x;
            a.y = a.y * ct->imp.y;
            a.z = a.z * ct->imp.z;
            float pen = a.x * ct->n.x; pen = a.z * ct->n.z + pen; pen = -(a.y * ct->n.y + pen);
            if (pen > DAT_004e134c) {
                Vec3 r = ct->pt;
                r -= centre;
                Vec3 rn;
                Vec3 bv;
                rn = CrossProduct(r, ct->n);
                Xform(&bv.x, &rn.x, inertia);
                CrossAsm(&rn.x, &bv.x, &r.x);
                float k = rn.x * ct->n.x; k = rn.z * ct->n.z + k; k = rn.y * ct->n.y + k; k = k + invInertia;
                k = DAT_004e1348 / k;
                float imp = k * pen;

                // friction direction: v - v * (v.n), parallel to v (so not tangential)
#if 0 // 2026-12-17 (iteration 256): v read through ct (now through the reference cv; same values)
                Vec3 vel = ct->v;
                vel -= ct->v.operator*(ct->v.x * ct->n.x + ct->v.y * ct->n.y + ct->v.z * ct->n.z);
#endif
                const Vec3& cv = ct->v;
                Vec3 vel = cv;
                vel -= cv.operator*(cv.x * ct->n.x + cv.y * ct->n.y + cv.z * ct->n.z);
                float t2 = vel.SquaredLength();
                if (t2 > DAT_004e1444) {
                    float tl = vel.Length();
                    float inv = DAT_004e1348 / (float)sqrt(t2);
                    vel.x = inv * vel.x;
                    vel.y = vel.y * inv;
                    vel.z = inv * vel.z;
                    ct->len = tl;
                    ct->dir = vel;
                    float grip = ((ImpStage*)stage)->grip[SID(ct)] * 9.81f;
                    float tg = tl * invDt;
                    float f = imp * invDt;
                    if (tg < grip) {
                        f = (tg / grip) * f;
                    }
                    ct->f = f;
                    Vec3 dd = ct->dir;
                    Vec3 fv;
                    fv.x = dd.x * f; fv.y = dd.y * f; fv.z = f * dd.z;
                    if (NEG(dd.x) != 0) fn.x = fn.x - fv.x; else fp.x += fv.x;
                    if (NEG(dd.y) != 0) fn.y = fn.y - fv.y; else fp.y += fv.y;
                    if (NEG(dd.z) != 0) fn.z = fn.z - fv.z; else fp.z = fp.z + fv.z;
                } else {
                    ct->active = 0;
                }
                float bounce = imp * ((ImpStage*)stage)->bounce[SID(ct)];
                Vec3 F = ct->n;
                F.x = F.x * bounce;
                F.y = F.y * bounce;
                F.z = F.z * bounce;
                {
                    Vec3 arm(ct->pt);
                    force2 += F;
                    arm -= centre;
                    torque2 += CrossProduct(F, arm);
                }
                if (car != 0) {
                    float depth = ct->imp.x * ct->n.x; depth = ct->imp.z * ct->n.z + depth; depth = -(ct->imp.y * ct->n.y + depth);
                    if (depth > limit) {
                        Vec3 l = ct->pt;
                        l -= pos;
                        Vec3 p;
                        p.x = l.x * m[0] + l.y * m[1] + l.z * m[2];
                        p.y = l.x * m[4] + l.y * m[5] + l.z * m[6];
                        p.z = l.x * m[8] + l.y * m[9] + l.z * m[10];
                        Vec3 q;
                        q.x = m[2] * ct->n.z; q.x = m[1] * ct->n.y + q.x; q.x = ct->n.x * m[0] + q.x;
                        q.y = m[6] * ct->n.z + m[5] * ct->n.y + ct->n.x * m[4];
                        q.z = m[10] * ct->n.z + m[9] * ct->n.y + ct->n.x * m[8];
                        ((Car*)car)->AddContact(&p, &q, depth);
                        float dk = depth * k;
                        if (dk > maxImpact) {
                            hitNormal[0] = ct->n.x;
                            hitNormal[1] = ct->n.y;
                            hitNormal[2] = ct->n.z;
                            hitImpulse[0] = F.z * m[2] + F.y * m[1] + F.x * m[0];
                            hitImpulse[1] = F.z * m[6] + F.y * m[5] + F.x * m[4];
                            hitPos[2] = p.z;
                            hitPos[1] = p.y;
                            hitPos[0] = p.x;
                            hitImpulse[2] = F.z * m[10] + F.y * m[9] + F.x * m[8];
                            maxImpact = dk;
                        }
                    }
                }
            } else {
                ct->active = 0;
            }
        }
    }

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
            Vec3 unused3;
            Vec3 m;
            Vec3 d = ct->dir;
            m.x = NEG(d.x) ? fn.x : fp.x;
            m.y = NEG(d.y) ? fn.y : fp.y;
            float m2 = (NEG(d.z) != 0) ? fn.z : fp.z;
#if 0 // 2026-12-17 (iteration 256): ct->f read three times (same values as below)
            m.x = d.x * m.x;
            m.y = d.y * m.y;
            m.x = ct->f * m.x;
            m.y = ct->f * m.y;
            m.z = ct->f * (m2 * d.z);
#endif
            m.x = m.x * d.x;
            m.y = m.y * d.y;
            m.z = m2 * d.z;
            Scale(m, ct->f);
            float w0 = d.x * m.x; w0 = w0 + d.z * m.z; w0 = w0 + d.y * m.y; float work = w0 * ((ImpStage*)stage)->grip[SID(ct)];
            if (((ImpStage*)stage)->surfaceActive[SID(ct)] != 0 && ct->len > DAT_004e13dc && work > bestWork) {
                bestWork = work;
                *(Vec3*)workPos = ct->pt;
                *(Vec3*)workNormal = ct->n;
            }
            Vec3 g = ct->dir;
            g.x = g.x * work;
            g.y = g.y * work;
            g.z = g.z * work;
            AddWorldForce(this, -g, ct->pt);
        }
    }
    FUN_0041c010();
    contactCount = 0;
}
#endif

// (second half: former src/unk_41fc60.cpp; it redefines V)
#undef V
#undef NEG
// 0x41fc60: resolve accumulated contacts of a car body into linear/angular impulses. Types: include/car_body_impulse.h.

#include "cross_product.h"
#if 0 // 2026-12-15 (iteration 207): superseded, kept for its comment
Vec3 CrossProduct(const Vec3& a, const Vec3& b);   // cross product
#endif

// 2026-12-15 (iteration 196): the F/SP/V raw-offset accessors are gone; U40A850Body/ImpStage members are used (offsets pinned here).
#include <stddef.h>
#if 0 // 2026-12-15 (iteration 218): the U40A850Body offsets (pos, mat) are CarBody members now
typedef char ImpOffsetCheck[(offsetof(U40A850Body, pos) == 0x14 && offsetof(U40A850Body, mat) == 0x20 && offsetof(U40A850Body, invMass) == 0x130
                             && offsetof(U40A850Body, force2) == 0x1fc && offsetof(U40A850Body, torque2) == 0x208 && offsetof(U40A850Body, centre) == 0x224
                             && offsetof(U40A850Body, maxImpact) == 0x240 && offsetof(U40A850Body, hitPos) == 0x244 && offsetof(U40A850Body, hitImpulse) == 0x250
                             && offsetof(U40A850Body, hitNormal) == 0x25c && offsetof(ImpStage, speedThreshold) == 0x1080) ? 1 : -1];
#endif
#if 0 // 2026-12-19 (iteration 277): ImpStage retired (its speedThreshold is Car::damageSpeedMin; the surface tables are Stage members). Old text:
typedef char ImpOffsetCheck[(offsetof(CarBody, position) == 0x14 && offsetof(CarBody, local) == 0x20 && offsetof(CarBody, invMass) == 0x130
                             && offsetof(CarBody, force2) == 0x1fc && offsetof(CarBody, torque2) == 0x208 && offsetof(CarBody, centre) == 0x224
                             && offsetof(CarBody, maxImpact) == 0x240 && offsetof(CarBody, hitPos) == 0x244 && offsetof(CarBody, hitImpulse) == 0x250
                             && offsetof(CarBody, hitNormal) == 0x25c && offsetof(ImpStage, speedThreshold) == 0x1080) ? 1 : -1];
#endif
typedef char ImpOffsetCheck[(offsetof(CarBody, position) == 0x14 && offsetof(CarBody, local) == 0x20 && offsetof(CarBody, invMass) == 0x130
                             && offsetof(CarBody, force2) == 0x1fc && offsetof(CarBody, torque2) == 0x208 && offsetof(CarBody, centre) == 0x224
                             && offsetof(CarBody, maxImpact) == 0x240 && offsetof(CarBody, hitPos) == 0x244 && offsetof(CarBody, hitImpulse) == 0x250
                             && offsetof(CarBody, hitNormal) == 0x25c && offsetof(Car, damageSpeedMin) == 0x1080
                             && offsetof(Stage, scene.elasticity) == 0x29c && offsetof(Stage, bodyFriction) == 0x42c
                             && offsetof(Stage, sparks) == 0x4cc) ? 1 : -1];
#define BITS(x) (*(int*)&(x))
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3, so the ScenePoint overload below is the Vec3 one at the top of the file.
#if 0
static inline void Scale(ScenePoint& v, float k) { v.x *= k; v.y *= k; v.z *= k; }
#endif
inline int Bits(const float& f) { return *(const int*)&f; }

// Plain (ctor-less) vector: copies are dword moves, like the original's by-value copies of contact vectors.
// 2026-12-24 (iteration 343): V3 is retired (nothing uses it; it was a partial copy of Vec3). Previous lines: commit 8124cf5a.
// Hand-written x87 blocks (inline assembler in the original).


// 2026-12-22 (iteration 311): the point velocity against the normal in ResolveContacts, summed z, y, x like DotZYX of the exact ParallelShadow::RasteriseObject
// 0x4721b0 (src/unk_46fdf0.cpp). The reference parameters put loop 1's field pointer on &c->n.z (c + 0x20) as in the original.

static inline float Dot(const Vec3& a, const Vec3& b) { return (a.z * b.z + a.y * b.y) + a.x * b.x; }

// FUNCTION: RALLYTROPHY 0x41fc60
// 2026-12-23 (iteration 315): EXACT (4 -> 0 of 1861). ln.x was a tie-break by symbol numbers, computed from the trace (NOTES iteration 315): the address
// temporary of c->n.x must be 3 mod 4 (it was 1), that of c->n.y odd and of c->n.z even, and the row pointer of ln.x 4 or 5 mod 8. Four spellings together give that: w
// weighted in place as in Respond (no tx / ty / tz), Scale() for t and j, one counter for both loops as in Respond, no separate `imp`. Previous lines: commit c9eaac7c.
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
    // 2026-12-24 (iteration 337): the clamps and the reciprocals through the helpers shared with Respond. Previous lines: commit 07a310e4.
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
        // 2026-12-20 (iteration 279): parentheses keep the original's (y + z) + x before + invMass (d8a61fb had none; VC6 re-associated the dot to (x + y) + z)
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
                // Rotation rows and position read through local pointers (the original multiplies `fld local; fmul member`); sums accumulated z, y, x.
                // 2026-12-22 (iteration 310): the position is subtracted as a whole vector (no position pointer). Previous lines: commit 5acfd786.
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


