// 2026-12-14 (iteration 175, type A): one TU with the former unk_41c390.cpp (0x41c390..): the HashMap DAT_00508510 (its `_$E` 0x41ba30, right after the pair 0x41b9f0) is referenced only from these two
// files (iteration 174). The partial `CarBody` view of unk_481390.h is hidden here by CARBODY_FULL_LAYOUT (the Stage TUs' STAGE_FULL_LAYOUT pattern); defining the full class for every user
// of unk_481390.h (reached by all files through rallytrophy.h) flips 242 functions, so the other users keep the partial view. `_$E` numbers renumbered (renum.py).
// CarBody (Car+0x24 rigid body): lifecycle and integrator, 0x41b9e0-0x41c3?? Types: include/unk_41b9e0.h.
// 2026-12-14 (TU split, iteration 172): BodyAttachRef::Update 0x41b9e0 moved to unk_41b7f0.cpp (it precedes the pair 0x41b9f0, i.e. belongs to the TU of 0x41b7f0); this file is the TU 0x41ba30..0x41c220.
#include "stage.h"
#include "unk_41b9e0.h"
#include "mesh_list.h"
#include "unk_402d70.h"
// 2026-12-14 (iteration 168): one TU with the former unk_41ca70.cpp, unk_41ef60.cpp and unk_41fc60.cpp
// (ColBody::Collide 0x41ca70, RespBody::Respond 0x41ef60 and FUN_0041fc60 sit between SetCollision3 0x41ca00 and operator-
// 0x4203b0 of this file in the original; unk_41d7d0.cpp (0x41d7d0) is the fourth member, left separate: its header declares a
// different CTri/Plane/CContact than unk_41ca70.h, so it needs a type unification first). Xform/CrossAsm copies unified.
// 2026-12-14 (iteration 169): CTri/CHit(CContact)/CPlane(Plane) unified in unk_41ca70.h; unk_41d7d0.cpp (U40A850Body::FUN_0041d7d0
// 0x41d7d0) merged in at its address position and deleted.
// Car rigid-body integration (PhysBody) and Vec3 helpers.
#include <string>
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_41c390.h"
#include "scene_object.h"
#include "unk_41ca70.h"
#include "unk_41ef60.h"
#include "unk_41fc60.h"
#include <math.h>
// 0x41d7d0: body-vs-body collision (triangle model against triangle model). Types: include/unk_41d7d0.h.
#include "unk_41d7d0.h"
#include "unk_419f00.h"

extern float DAT_004e1348;

// Compiler-generated $E initialiser and atexit registration of this global.
HashMap DAT_00508510;

extern float DAT_004e138c;
extern double DAT_004e1438; // 0.9999
extern double DAT_004e1430; // 1.0001
extern float DAT_004e1348;

static inline const Vec3* Addr(const Vec3& v) { return &v; }

// Hand-written x87 blocks (inline assembler in the original; the pointers live in stack locals).
// Point times a 4x4 row-vector matrix, translation in row 3.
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

extern float DAT_004e1348;
extern HashMap DAT_00508510;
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
            c1->tri = A; \
            c1->pt = hit; \
            c1->n = A->n; \
            c1->v = dv; \
            Scale(c1->v, f1); \
            c1++; \
            contactCount = contactCount + 1; \
        } \
        if (flag != 0) { \
            dv = -dv; \
            float dot2 = DOT_B(dv, B->n); \
            if (*(unsigned int*)&dot2 & 0x80000000) { \
                c2->tri = B; \
                c2->pt = hit; \
                c2->n = B->n; \
                c2->v = dv; \
                Scale(c2->v, f2); \
                c2++; \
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

struct Sph {
    float x, y, z, r;
    int Contains(const float* p, float extra) const
    {
        float rr = extra + r;
        struct V { int x; float y, z; } c;
        *(int*)&c.y = *(int*)&y;
        float rr2 = rr * rr;
        float dx = x - p[0];
        *(int*)&c.z = *(int*)&z;
        float dy = c.y - p[1];
        float dz = c.z - p[2];
        float d2 = dx * dx; d2 = dz * dz + d2; d2 = dy * dy + d2;
        return *(int*)&d2 <= *(int*)&rr2;
    }
};
struct SphC {
    float x, y, z, r;
    ~SphC() {}
    int Contains(const float* p, float extra) const
    {
        float rr = extra + r;
        float rr2 = rr * rr;
        float dx = x - p[0];
        float dy = y - p[1];
        float dz = z - p[2];
        float d2 = dx * dx; d2 = dz * dz + d2; d2 = dy * dy + d2;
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
void Anchor41ba30();

// FUNCTION: RALLYTROPHY 0x41ba40
// SYMBOL: _$E21
// 2026-12-15 (iteration 209): was `// SYMBOL: _$E17`; same shift.
void Anchor41ba40();



static __forceinline void Z3(ScenePoint& v){ v.z = 0; v.y = 0; v.x = 0; }

// FUNCTION: RALLYTROPHY 0x41ba60
// Bit i is set when p lies on the negative side of plane i (6 planes of a,b,c,d).
// Index the planes as `planes + 4 * i` (no advancing pointer); `p[1] * pl[1]` operand order picks the fld order.
// History: analysis/history/unk_41b9e0.md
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
// History: analysis/history/unk_41b9e0.md


// 2026-12-15 (iteration 218): proto is the model part (ModelObject), scale / up are RawVec3 (were `const CarBody* proto, const DWORD* s, const DWORD* u`).
CarBody::CarBody(const ModelObject* proto, float m, const RawVec3* s, const RawVec3* u)
{
    float inv = DAT_004e1348 / m;
    mass = m;
    Z3(vel);
    Z3(angVel);
    Z3(linMom);
    attach = 0;
    depth = 0;
    Z3(angMom);
    invMass = inv;
    SetScale(*(const DV3*)s);
    Vec3* pu = &up;
    pu->x = u->x;
    pu->y = u->y;
    pu->z = u->z;
    centre = position + up * local;
    Z3(force);
    Z3(torque);
    Z3(force2);
    *(DWORD*)&dt = 0x3c23d70a;
    Z3(torque2);
#if 0 // 2026-12-15 (iteration 217): ModelObject::meshes (was the Meshes() view of meshHead); the old line:
    Meshes().Insert((const MeshModel*)((CarBody*)proto)->Meshes().At(0), 0.0f); // MeshNode derives MeshModel at offset 0 (defined in model_triangle_cache.h)
#endif
#if 0 // 2026-12-15 (iteration 218): proto is a ModelObject now (no CarBody cast); the old line:
    meshes.Insert((const MeshModel*)((CarBody*)proto)->meshes.At(0), 0.0f); // MeshNode derives MeshModel at offset 0 (defined in model_triangle_cache.h)
#endif
    meshes.Insert((const MeshModel*)((ModelObject*)proto)->meshes.At(0), 0.0f); // MeshNode derives MeshModel at offset 0 (defined in model_triangle_cache.h)
    UpdateBoundsFromMesh();
    src14c.Init(&local);
    inertia.m[3] = 0; inertia.m[2] = 0; inertia.m[1] = 0;
    inertia.m[7] = 0; inertia.m[6] = 0; inertia.m[4] = 0;
    inertia.m[11] = 0; inertia.m[9] = 0; inertia.m[8] = 0;
    inertia.m[14] = 0; inertia.m[13] = 0; inertia.m[12] = 0;
    inertia.m[0] = inertia.m[5] = inertia.m[10] = inertia.m[15] = 1.0f;
    UpdateInertia();
    elems = new BodyElem[0x100];
    hitPos.z = 0;
    maxImpact = 0;
    hitPos.y = 0;
    hitPos.x = 0;
    // 2026-12-19 (iteration 276): d268 is bestWork (previous line `d268 = 0;`: commit bed2c18).
    bestWork = 0;
    contactCount = 0;
    id = -1;
}

// FUNCTION: RALLYTROPHY 0x41bd50
// SYMBOL: ??_GCarBody@@UAEPAXI@Z
// CarBody scalar deleting destructor
typedef void Generated_41bd50();


// FUNCTION: RALLYTROPHY 0x41bd70
CarBody::~CarBody()
{
    delete attach;
    delete[] elems;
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
    src14c.Init(&local);
    FUN_0041c540();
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
// Integrate its EBP frame): out = v * upper 3x3 of m, row-vector convention (see Xform in unk_4ba440.cpp).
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
// x*k stays in st0 while y,z go through stack temps, as in the original. History: analysis/history/unk_41b9e0.md
void CarBody::Integrate()
{
    {
        ScenePoint t(force);
        float k = dt;
        t.x *= k; t.y *= k; t.z *= k;
        linMom += t;
    }
    linMom += force2;
    {
        ScenePoint t(torque);
        float k = dt;
        t.x *= k; t.y *= k; t.z *= k;
        angMom += t;
    }
    angMom += torque2;
    Z3(force); Z3(torque); Z3(force2); Z3(torque2);
    vel = linMom;
    ScaleBy(*(IV*)&vel, invMass);
    Rot3(&angVel.x, &angMom.x, inertia.m);
}

// FUNCTION: RALLYTROPHY 0x41c220
void CarBody::Damp(float a, float b)
{
    linMom -= (linMom * a) * dt;
    angMom -= (angMom * b) * dt;
    vel = linMom;
    ScaleBy(*(IV*)&vel, invMass);
    Rot3(&angVel.x, &angMom.x, inertia.m);
}

// 2026-12-15 (iteration 218): PhysBody retired: UpdateDerived / FUN_0041c540 / SetCollision* are CarBody members (pos = position, m = local.m, q = src14c,
// a / b / c = up, v224 = centre, v19c / v1a8 / v1cc / v1d8 = linMom / angMom / vel / angVel, basis = inertia.m, t130 = invMass, id230 = depth, collision =
// attach). The PhysBody code lines of these functions follow the CarBody versions, disabled (their comment lines stay above the CarBody ones).
// FUNCTION: RALLYTROPHY 0x41c390
void CarBody::UpdateDerived()
{
    ScenePoint off;
    src14c.ToMatrix(local.m);
    Xform(&off.x, &up.x, local.m);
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
void CarBody::FUN_0041c540()
{
    ScenePoint w = angVel;
    ScenePoint off;
    Xform(&off.x, &up.x, local.m);
    centre = position;
    centre += vel * dt;
    centre.x = off.x + centre.x;
    centre.y = off.y + centre.y;
    centre.z = off.z + centre.z;
    Quat dq;
    Quat* qp = &src14c;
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
    float n3 = src14c.w, n2 = src14c.z, n1 = src14c.y, n0 = src14c.x;
    float n = n3 * n3 + n2 * n2 + n1 * n1 + n0 * n0;
    if (n < DAT_004e1438 || n > DAT_004e1430) {
        float s = DAT_004e1348 / (float)sqrt(n);
        float* f = &src14c.x;
        f[0] = s * src14c.x;
        f[1] = s * f[1];
        f[2] = s * f[2];
        f[3] = s * f[3];
    }
    src14c.ToMatrix(local.m);
    Xform(&off.x, &up.x, local.m);
    position = centre;
    ScenePoint* pp = &position;
    pp->x -= off.x;
    pp->y -= off.y;
    pp->z -= off.z;
    centre = off + position;
    UpdateInertia();
    Rot(&angVel.x, &angMom.x, inertia.m);
}

// FUNCTION: RALLYTROPHY 0x41c920
void CarBody::SetCollision(ModelObject* part)
{
    depth = part->boundsA.a.y;
    attach = new ColHolder(part, 0);
}

// FUNCTION: RALLYTROPHY 0x41c990
void CarBody::SetCollision2(ModelObject* part)
{
    depth = part->boundsA.a.y;
    attach = new ColHolder(part, 0, 0);
}

// FUNCTION: RALLYTROPHY 0x41ca00
void CarBody::SetCollision3(ModelObject* part)
{
    depth = part->boundsA.a.y;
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

extern float DAT_004e1348;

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
// (the same helper as Car::FUN_004581f0's in unk_4581f0.cpp).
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
static inline unsigned int VertMask(TVert* v, const CPlane* pl)
{
    // 2026-12-23 (iteration 313): one exit, as in CollideWith's three joins (the result is in eax on both arms). Previous lines: commit ecb20a48.
    unsigned int mask;
    unsigned int c = v->pad;
    if (c == 0) {
        // 2026-12-22 (iteration 288): the real CarBody::PlaneMask 0x41ba60 (was the CPMask view, `c = CPMask::Mask(&pl[0].n.x, &v->x);`,
        // previous commit 616d4ef); Collide's bytes identical, its call now resolves to 0x41ba60.
        mask = CarBody::PlaneMask(&pl[0].n.x, &v->x);
        v->pad = mask | 0x100;
    } else {
        mask = c & 0x3f;
    }
    return mask;
}

// 2026-12-19 (iteration 276): row i of a rotation matrix as a vector (CarBody::Collide reads the body's axes, SceneNode::local rows
// 0 / 1 / 2, where the ColBody view had Vec3 members ax / ay / az at 0x20 / 0x30 / 0x40).
#if 0 // 2026-12-20 (iteration 281): SceneTransform::Row (include/scene_object.h) is this helper; Collide reads local.Row(n). Old line:
inline Vec3& Axis(SceneTransform& m, int i) { return *(Vec3*)&m.m[i * 4]; }
#endif

#define NEG(f) (*(unsigned int*)&(f) & 0x80000000)

// 2026-12-19 (iteration 276): the records are BodyElem (was `CHit*& hit`, previous commit bed2c18).
static __forceinline void Record(BodyElem*& hit, Tri* t, const Vec3& cp, const Vec3& n)
{
    hit->tri = t;
    // 2026-12-22 (iteration 312): whole-vector copies, same bytes. Previous lines: commit 8b843699.
    hit->pt = cp;
    hit->n = n;
    hit++;
}

// original: FUN_0041ca70
// NONMATCHING: RALLYTROPHY 0x41ca70
// 2026-11-16 r27 (not kept): literal `return 0` early exits + late `result` gave 695 -> 683 insns but left the exact size (3423 -> 3408) and +6 bytes. Original has 4 ret: its first exit reuses the entry `xor eax,eax` zero in eax, so its epilogue differs and is not merged; ours keeps zero in edx, exits merge (2 ret). Lever: get the entry zero into eax.
// NONMATCHING: size now equal (3423) but frame is 8 bytes smaller (0x170 vs 0x178) and register roles differ (original keeps &ax in edi and &pos in a spill slot, t in memory, hit in esi)
// 2026-11-13: flat `while (it != end)` + `if (head == 0) return 0;` (early epilogue now inline like the original), mask pass fixed (c0/c1 = Mask result, `while (cur)`), top-level `int result`, hit/mt/nTris/t/cnt/gen decl order: +47 -> 0 bytes, 711 -> 695 insns differ; pl[] stays at -0xfc vs -0x100, op*/op+ plane code still differs
// Tried 2026-10-31: base pointer bp=&box->mn for mn/mx/ctr/rad (b+4 as in the original), mn/mx select-then-store form, extra Vec3 (EH state 5 before pl), decl-order sweeps of mn/mx/ex/ey/ez/bp; 772->752 insns; still differs: frame 12 bytes smaller (original keeps sphR, one more spill, locals at different slots), early b==0 return is an inline epilogue (original has 4 separate return epilogues, ours merges them).
// 2026-11-04: EH stores/calls now identical to the original: sph is a CPlane (sph.d = bp[9] is kept), Tri3 has an empty ctor/dtor + Init() so ta/tb are states 15/16 declared before the loop, pt is a ScenePoint (operator+ = 0x419f00 ScenePoint), `if (head == 0) return 0;` before the model pass. Remaining: frame 0x170 vs 0x178 (result/cnt/t slot reuse), epilogue/register roles.
// Tried 2026-11-01 re-pass: overlap test as `a >= lo && b <= hi` through a forceinline In() (752->751, +13 bytes); the original preloads the second vertex value (fld tv4->y; fld tv6->y; jb pops it) which no helper signature, temp pair, double args, & or ! forms reproduced; ey/ez chains (original hoists fld ey before the sign test, mov ecx,[ey]) unchanged by float/unsigned temps; x87 mnemonic streams otherwise agree.
// 2026-12-06 (agent t2, ~45 compiles, not kept unless noted): kept `nHits = 0; if (b == 0) return nHits; int result = 0;` (2810 -> 2806 bytes, size equal). Not kept: literal `return 0` on every exit + flat while loop + `if (head == 0) return 0;` (3410 bytes; same code as nested form); literal early exits + late `int result` after Init (3463 bytes, +40, but then both ehvec_dtor calls and the early b==0 epilogue line up with the original: the original returns result only at the end, from a spilled zero at [ebp-0x104]); wrapping pl/sph in an inner scope (3385 bytes; dtor lands before the head test but the final dtor disappears); `Vec3& AX = ax` alias, `const Vec3& tn = t->n` hoist, head/tail decl moves (no effect or worse). Open: the original keeps the entry zero in eax and &ax in edi (lea edi,[ecx+0x20]) and `t` in the dead q slot [ebp+8] with &t->n in ebx; ours puts the zero in edx.
// 2026-12-09 (loop 97, rung 1, structural, ~75 compiles): insdiff --norm 1472 -> 1131 lines (size 3423 -> 3383, 2806 -> 2915 bytes: the size moved, judge by lines). BEHAVIOUR FIX: both list appends did `tail = t; tail->next = t` (t->next = t, a self-loop); now `if (head == 0) head = t; else tail->next = t; tail = t;` as the original (pass 1 duplicates `tail = t` into both arms). Structure now as the original: literal `return 0` exits, sph then pl declared after the head test (EH 5 -> ehvec), `int result` after HashMap::Init, `mx = mn` before the ex selects, ey/ez through the Extend helper of unk_4581f0.cpp (sign word + loaded edge; a plain `a + mn.x` body is 1239), box test as preloaded x87 locals `yb`/`ya` in nested ifs (as TriCollector::Contact 0x419770), mask pass with a VertMask() helper (same as 0x41d7d0's Mask) iterating `scan` and relinking a saved `cur`, plane d as `pt.x * n.x + ...` (gives the original's n.z-first loads), `int touch = dd <= rr` (setle, as 0x419770), memberwise hit stores (a Vec3 `hit->pt = cp` made three strength-reduced hit pointers), `tn = &t->n` (ebx as the original), for loops with `t = t->next, gen++`, `result = 2` before `nHits = cnt`. CPMask::Mask / Tri3::Init are 0x41ba60 / 0x4b5920 (CarBody::PlaneMask / CShape::Init): names only. Left (register map, not structure): edi holds &pos where the original keeps &ax (so the entry zero lands in edx and the plane code differs); the first-loop `it` gets ebx where the original spills it to [ebp+8]; in the main loop t wins edi and m is spilled (biased +4) where the original spills t to [ebp+8] and keeps m in edi (a probe without the six `hit->tri = t` stores flips it; e-key, w0..w2, loop-form, copy-variable, decl-order variants do not). Not kept: ScenePoint/POD copies of t->c (EH state 0x11 / hoisted), Vec3& or float* alias for ax (spilled), by-value ScenePoint sphere helper (not inlined), unsigned index loop (jbe), two-return VertMask (c spilled).
// 2026-12-09 (loop 98, rung 2, ~80 compiles): insdiff --norm 789 -> 706 (size 3383 -> 3394 of 3423). Kept: `Vec3 cp` declared once before the loops (after ta/tb) while `Vec3 nrm` stays in the Overlap block: the original's frame (0x178) has nrm in its own slot at ebp-0xa0 instead of sharing the plane temporaries' slot, cp shares; `pl[0].n = az` before the plane-0 `pt =` (n-first for plane 0 only: 750 -> 706; other planes worse); first loop caches `end` in a local. Steering lead, NOT kept (not exact): `pl[3].d = -(pt.x * ax.x + pt.y * ax.y + pt.z * ax.z)` (or `pt.x * -ax.x + ...`) raises ax's use count so VC6 keeps &ax in edi and the entry zero in eax as the original (first 370 lines then match): 706 -> 672/666 lines; the same for az/ay planes, or d via az for plane 0/1, is worse. Open register map: the original keeps &az in ebx for planes 0-1 and &pos spilled at [ebp+8] (ours: &pos in ebx, &az spilled); in the first loop `it`/`end` both spilled ([ebp+8], [ebp-0x30]) and in the main loop t spilled / m in edi (ours the reverse): these cost ~9/14/12 bytes at the Find/Init/Overlap calls. No effect: Vec3 alias or `const ScenePoint& P` for pos/az, `&pos.x` vs `&pos` spelling, `return nHits`/zero locals for the entry zero, do-while mask loop (the original keeps the entry test), c0/c1/c2 mask locals, TVert* locals, AxisPlanes helper (911+), address-taken t, m/gen declaration moves.
// Merge review 2026-12-09: the old `Vec3 dead;` steering local (EH state 8) removed: insdiff --norm (autojunk off, fixed tool) 825 -> 789 without it, base was 1202. The list-append self-loop fix verified against the original (no `mov [reg+0x14],reg` self store).
// 2026-12-09 (iteration 122, rung 3b, ~60 compiles): insdiff --norm 706 -> 628 lines (size 3394 -> 3389 of 3423, 2927 -> 2484 differing bytes). Kept (all natural, behaviour-neutral): `pl[0].d` and `pl[3].n` written through az.x / -ax.x member reads (more source references to ax/az: VC6 then keeps &ax in edi and the entry zero in eax as the original, the earlier `-(...)` steering without its fchs); `dx/dy/dz = m->c - t->c` (m first); one-expression `VertMask(v0) & VertMask(v1) & VertMask(v2)`. Tried, no gain: the same member-read form for pl[1]/pl[2]/pl[4]/pl[5] n or d (+10..+90 lines), pl[0].n after pl[0].d, a Record() forceinline helper for the six hit stores (same bytes: no t-count change), e0/e1/e2 locals for t->e (+4), m as `&mt[n]` index, while/do-while outer loop (same), end() in the loop test (same), rr via float/double temp or swapped (same), c0/c1 separate mask locals. Open: &az is not an address candidate (az.x reads are this+off), so pos wins ebx and &az is spilled where the original keeps &az in ebx and &pos at [ebp+8]; original accumulates `c = M0; c &= M1; c &= M2` in ebx with each inline result in eax/ecx, ours keeps c in memory in the one-expression form (lines fewer, structure worse); main loop still has t in edi and m spilled.
// Merge review 2026-12-09: kept the statement form `c = M0; c &= M1; c &= M2;` (the original's structure; 638 lines, 3385 bytes,
// 2481 differing) instead of the one-expression mask (628 lines, 2484 differing); the Record() helper is kept (byte-neutral, six uses).
// 2026-12-13 (iteration 135, rung 3b, ~50 compiles): insdiff --norm 638 -> 574 lines (size 3385 -> 3401 of 3423, differing bytes 2481 -> 2898: shifted, judge by lines). Kept: `pl[3].n = -ax` (the original has the unary-minus call there: call count now 39 = 39), VertMask with two returns (mask loop now matches the original's c-in-ebx shape), `te1 = t->e[1]` hoisted (two uses; te0/te2/all three are worse). Tried, no gain: t/m register flip via tc/tr/td/tcx/mc locals, `tail == 0` for the second head test (loop test at top, +9 bytes, 582), pl[0]/pl[2]/pl[3] n/d spellings (597-664), first-loop it/end/decl-order variants, inner loop forms (572-584). Cause of the remaining -22 bytes: the original keeps t spilled in [ebp+8] and m in edi, with the outer loop entered by `jmp` to a bottom test (head != 0 not elided); ours keeps t in edi, no entry jmp.
// Merge review 2026-12-13: `int* te1` (only e[1] hoisted out of the loop) is steering and was not merged; without it `pl[3].n = -ax` is worse (652 lines), so only the VertMask two-return form is kept: 638 -> 623 lines, 3385 -> 3381 bytes.
// 2026-12-14 (iteration 148, rung 3b, ~38 compiles): insdiff --norm 623 -> 544 lines (size 3381 -> 3401 of 3423, differing bytes 2482 -> 2805: shifted, judge by lines). Kept: `int e1 = (int)t->e[1]` hoisted out of the inner loop (two uses, Find+Insert; e[0] alone 577, e[2] 617, e[0]+e[2] 553, all three 619, e[1] declared inside the Overlap block 623; position among the loop-top locals is irrelevant) and `int result = 0` declared at the top (544 vs 545; result after the entry zeros). Tried, no gain: shared `CTri* t` for the first/main/mask loops (548-627), me0..me2 hoists of m->e (same), end() in the first loop test, nTris/mt inline (620), VertMask(t, i, pl) index form (identical code: VC6 CSEs v), pl[3].n = -ax / pl[1] / pl[5] memberwise / pl[0].d via pl[0].n (574-772), `int c`, `!c`, cur declared with c (same). Left: mask loop keeps c in memory because v takes ebx (original: c in ebx, v re-read from scan->v[i] after each call); main loop still t in edi / m spilled, no entry jmp.
// Merge review 2026-12-14 (iteration 148): NOT merged. The `int e1 = (int)t->e[1]` hoist is asymmetric (only edge 1 of three; like the rejected te1 hoist) and raised differing bytes (2482 -> 2805); the `int result = 0` move alone is 2481 bytes / 622 lines, not worth moving the declaration away from its use.
// 2026-12-14 (iteration 162, rung 3b, ~13 compiles): nothing kept; insdiff --norm stays 961 lines (size 3381 of 3423, 2482 differing). Tried: index loop `list[i]` for the first pass (3388 bytes, 963 lines: sub/sar count test, not the original's pointer compare), `while (it != end) t = *it++` (3379, 964), `tail == 0` for the second head test (3393, 981; fewer-line only with the old baseline), `pl[3].n = -ax` (3383, 1042), w0..w2 as inline `&m->v[i]->x` (1022), `touch` local removed (3376, 972), `Vec3 mn, mx` declared before ex/ey/ez (984), `tn` local removed (identical). Still open: original keeps `it` in [ebp+8]/`end` in [ebp-0x30] in the first loop (ours: it in ebx) and &pos in ebx for planes 2-5 (ours &pos spilled to [ebp+8], this copy in ebx).
// 2026-12-15 (iteration 220, ehcheck --nonmatching): the original's unwind map has a state 8 (a Vec3-sized object at ebp-0x80, empty dtor) between pt (7) and the six operator* temporaries (9..14, their parent is 8, ours 7); built had 18 states, original 19. Kept: `Vec3 pp = pos;` declared after pt, the six plane points use `+ pp` (EH structure now equals the original's: 19 states, parents equal). Size 3381 -> 3421 of 3423, differing bytes 2482 -> 2407 (1 compile).
// 2026-12-19 (iteration 276): defined on CarBody (the ColBody view of include/unk_41ca70.h is retired): box = attach (the ColHolder: mn =
// box.a, model = p), ax / ay / az = the rows of SceneNode::local (references to local.m[0] / [4] / [8], as CollideWith's), pos =
// position, hits = elems (BodyElem is the contact record), nHits = contactCount. The old definition follows the new one in a dated `#if 0`.
// 2026-12-20 (iteration 281, 2 compiles): the axes as local.Row(0 / 1 / 2) (were Axis(local, n), the retired helper above; previous
// text: commit 6c4453f): bytes identical (3416 / 2393).
// 2026-12-22 (iteration 287, probe only, nothing kept): CPlane::n as a trivially assignable 3-float base of Vec3 (`struct Vec3Pod
// { float x, y, z; }; class Vec3 : public Vec3Pod`, include/ scratch copy; the CollideWith lead): 3416 / 2393 -> 3421 / 2407, raw insdiff
// 1259 -> 1242 lines, --norm 725 -> 690. Locally contradicted: `pl[0].n = local.Row(2)` becomes a block copy hoisted above the k * v call,
// while the original copies the positive rows z / y / x interleaved with the d products (member-wise shape, as CollideWith's planes 0 / 2 / 4).
// 2026-12-22 (iteration 288, shared-cause check for CollideWith's frame layout, no compile of its own): Collide's plane copies are not
// count-sensitive the way CollideWith's are (iteration 286: its negated normals as block copies change nothing). Kept, same bytes: VertMask
// calls the real CarBody::PlaneMask (was the CPMask view; the call now resolves to 0x41ba60). 3416 / 2393, raw insdiff 1259 unchanged.
// 2026-12-22 (iteration 312): 3428 / 2267 -> 3426 / 2258 bytes / differing, raw insdiff 1248 -> 815 lines (683 with the lead at pl[]),
// x87check 1 -> 0. Every plane d reads its own pl[i].n; points add `position`; SceneBounds instead of the float view; no `mt` local (m in
// edi and t spilled as the original); cp beside nrm; centre distance as t - m. Open: the first loop's `it` gets ebx (colouring priority
// 41, the original leaves it in [ebp+8]); the mask loop keeps c in memory (original: ebx); our centre copy is hoisted out of the inner
// loop (original: inside); hit store order. Previous lines of the body: commit 8b843699.
// 2026-12-23 (iteration 313): 2258 -> 2290 differing, raw insdiff 813 -> 885 from VertMask's one exit (it brings CollideWith to its exact size).
// The state-8 object (ebp-0x80): no instruction uses it, its slot is shared with scalars, as with CollideWith's q. Used forms tried in its place: a
// normal n copied into the pl[].n (positive, negated or all six rows), the centre copy tc, the difference d, cp and nrm: all contradict
// the original's unwind map or its stores, or are worse than an unused object. Not merged.
// 2026-12-23 (iteration 314): the vertex masks start from ~0u and the six plane distances use DotXYZ, both as in CollideWith (the first: raw
// insdiff 883 -> 813, 2290 -> 2258 bytes; the second: same bytes). Previous lines: commit e92556f4.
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
    ex.x = (box.b.x - box.a.x) * ex.x;
    ex.y = (box.b.x - box.a.x) * ex.y;
    ex.z = (box.b.x - box.a.x) * ex.z;
    ey.x = (box.b.y - box.a.y) * ey.x;
    ey.y = (box.b.y - box.a.y) * ey.y;
    ey.z = (box.b.y - box.a.y) * ey.z;
    ez.x = (box.b.z - box.a.z) * ez.x;
    ez.y = (box.b.z - box.a.z) * ez.y;
    ez.z = (box.b.z - box.a.z) * ez.z;
    Xform(&mn.x, &box.a.x, &local.Row(0).x, &position.x);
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
    // 2026-12-22 (iteration 304): the original's store order here (vertex marks 0x28 / 0x30 / 0x2c, edges 0x38 / 0x34) is what VC6
    // emits for ascending source order; with `while` and one `tail = t` after the if / else: 3430 -> 3428 bytes, 2390 -> 2267 differing.
    // Previous lines: commit f290d75b.
    while (it != end) {
            Tri* t = *it++;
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
    {
            CPlane sph;
            CPlane pl[6];
            ScenePoint pt;
            // 2026-12-22 (iteration 312): the plane points add `position` itself (&this->position is operator+'s argument, no copy). Previous lines: commit 8b843699.
            // LEAD, not merged: the original's unwind map has one more empty-destructor object here (state 8, ebp-0x80); what it is, is not known.
            Xform(&sph.n.x, &box.c.x, &local.Row(0).x, &position.x);
            sph.d = box.d;
            pt = box.a.z * local.Row(2) + position;
            pl[0].n = local.Row(2);
            pl[0].d = DotXYZ(pt, pl[0].n);
            pt = box.b.z * local.Row(2) + position;
            pl[1].n = -local.Row(2);
            pl[1].d = DotXYZ(pt, pl[1].n);
            pt = box.a.x * local.Row(0) + position;
            pl[2].n = local.Row(0);
            pl[2].d = DotXYZ(pt, pl[2].n);
            pt = box.b.x * local.Row(0) + position;
            // 2026-12-22 (iteration 303): the original calls Vec3's unary minus here as for pl[1] and pl[5] (its call at +0x62d); calls now
            // 39 = 39, 2393 -> 2390 differing, 3416 -> 3430 bytes (original 3423). Previous lines: commit 416f2662.
            pl[3].n = -local.Row(0);
            pl[3].d = DotXYZ(pt, pl[3].n);
            pt = box.a.y * local.Row(1) + position;
            pl[4].n = local.Row(1);
            pl[4].d = DotXYZ(pt, pl[4].n);
            pt = box.b.y * local.Row(1) + position;
            pl[5].n = -local.Row(1);
            pl[5].d = DotXYZ(pt, pl[5].n);

            // keep the triangles not entirely outside one of the planes
            Tri* scan = head;
            head = 0;
            tail = 0;
            while (scan != 0) {
                Tri* cur = scan;
                unsigned int c = ~0u; // outcode bits shared by all three vertices
                c &= VertMask(scan->v[0], pl);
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
            ColModel* model = attach->p;
            model->Transform(&local.Row(0).x, &position.x);
            model->ClearInts();
            DAT_00508510.Init();
            int result = 0;
            Tri3 ta, tb;
            BodyElem* hit = elems;
            int nTris = model->nTris;
            int cnt = 0;
            int gen = 1;
            for (Tri* t = head; t != 0; t = t->next, gen++) {
                Tri* m = (Tri*)model->tris;
                const float* v0 = &t->v[0]->x;
                const float* v1 = &t->v[1]->x;
                const float* v2 = &t->v[2]->x;
                const Vec3* tn = &t->n;
                ta.Init(v0, v1, v2, &tn->x, t->d);
                for (int n = nTris; n != 0; n--, m++) {
                        float rr = (m->r + t->r) * (m->r + t->r);
                        // 2026-12-22 (iteration 312): the original copies the centre (y and z through the stack), 12 bytes of its frame.
                        RawVec3 tc;
                        tc.x = t->c[0];
                        tc.y = t->c[1];
                        tc.z = t->c[2];
                        float dx = tc.x - m->c[0], dy = tc.y - m->c[1], dz = tc.z - m->c[2];
                        float dd = dz * dz + dy * dy + dx * dx; // original sums z,y then x
                        int touch = *(int*)&dd <= *(int*)&rr;
                        if (touch) {
                            const float* w0 = &m->v[0]->x;
                            const float* w1 = &m->v[1]->x;
                            const float* w2 = &m->v[2]->x;
                            if (ta.Overlap(w0, w1, w2, &m->n.x, m->d)) {
                                // 2026-12-22 (iteration 312): declared here, not before the loops: the original is in EH state 0x10
                                // (not 0x11) at the loop entry and goes to 0x12 in one store.
                                Vec3 cp;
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
                contactCount = cnt;
            }
            return result;
    }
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
                const float* v0 = &t->v[0]->x;
                const float* v1 = &t->v[1]->x;
                const float* v2 = &t->v[2]->x;
                const Vec3* tn = &t->n;
                ta.Init(v0, v1, v2, &tn->x, t->d);
                for (int n = nTris; n != 0; n--, m++) {
                        float rr = (m->r + t->r) * (m->r + t->r);
                        float dx = m->c[0] - t->c[0], dy = m->c[1] - t->c[1], dz = m->c[2] - t->c[2];
                        float dd = dz * dz + dy * dy + dx * dx; // original sums z,y then x
                        int touch = *(int*)&dd <= *(int*)&rr;
                        if (touch) {
                            const float* w0 = &m->v[0]->x;
                            const float* w1 = &m->v[1]->x;
                            const float* w2 = &m->v[2]->x;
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
// NONMATCHING: RALLYTROPHY 0x41d7d0
// NONMATCHING: centre-point Xform x87 block (box+0x1c through mat, pos) now inline asm like the original; frame matches; rest (plane build, triangle loop, register/stack allocation) differs (5502 of 6021 bytes, 5419 differing).
// Tried 2026-10-31: plane n/d via Vec3 view with the original d sum load order, Vec3 cc/p + 2 dead Vec3 (EH state 3), rad next to cc, cull compare as int bits (dx*dx+dz*dz+dy*dy) 1399->1348 insns; still differs: this/box register roles (orig ebx/esi), EH state-0 store before plane ctor, temps at -0xd0/-0xe0, loop induction vars, frame 0x284.
// Tried 2026-11-01 re-pass: x87 stream now identical to the original (532 ops): contact dots are z,y,x order, plane2 d is x,y,z, both cull sums are x,z,y chained, dd compare as int bits, dv built field-wise with dot chained, v1/v2 velocities copied as ints; 1348->1323 insns; still differs: this/box register roles, frame 0x284 vs 0x278, EH states, temps at -0xd0/-0xe0, loop induction vars.
// Pass 2026-11-13: this=ebx/box=esi via direct this->mat/pos paths (no row/pos aliases); dv = -dv in place (6 unary-minus temps like the original); A->n kept in An; contact v/pt copied int/member-wise (struct copies made &c->pt induction vars); no cx/cy/cz locals; tmp declared after q. 1348 -> 1058 insns differ, size 5700 -> 5842 of 6021. Still differs: An/B-pointer register roles (orig edi=An, ebx=c1, esi=c2, B pointers on stack), plane-stage load scheduling, frame 0x278 vs 0x284.
// Pass 2026-11-16: inlined Sph/SphC::Contains (setle returns, S414Sphere form) for both sphere culls, Edge `!= DAT` on shA e[1]/e[2], c1 declared after v1/v2, Mask() helper for the vertex-mask cells; 1058 -> 874 insns differ, size 5842 -> 5898 of 6021. Still differs: cull loop counts down (orig keeps i + ntris spilled), c1/c2 register roles, EH state store before plane ctor.
// Pass 2026-12-09 (rung 2, ~95 compiles): EH map now the original's (SphC gets an empty dtor = state 0; tmp/hit inside the Test block = states 14/15; v1/v2 declared after shA/shB), member-wise plane normals through a `m` row reference with parenthesised d sums (x87check: plane trees equal the original), Bn = B->n local (IV base +0x20 like the original), c1++ before the count increment; insdiff 1100 -> 952, size 5898 -> 5895. Open: (1) the original's c1/c2 velocity is stored then scaled from memory (int copies give that, but then the B induction pointer takes edi from An: insdiff 1530; float copies for both give c1=ebx/c2=esi/An=edi but size 5787, insdiff 762); (2) both cull loops count up in the original (ntris reloaded from a slot; ours count down: om->nTris bound, t++ and shared-counter forms all reversed); (3) va += v1 fadd operand order; (4) frame 0x280 vs 0x284.
// 2026-12-13 (iteration 123, rung 3b, ~45 compiles): cull loop 2 as `while (i < ntris) { t = &tris[i]; i++; }` (counts up like the original; differing bytes 5174 -> 4649), c2 declared before c1 (insdiff 1259 -> 1212 lines, size 5895 -> 5917). No effect: const float* row/pos pointers for the plane build (lever g), int copies of c2 pt/n, unsigned/!= bounds, om->nTris bound, declaration swaps of hits/gen/head/tail/f1/f2, k-count-up inner loop (worse). Worse: int copy of c2->v (insdiff 2050), Mask as a j-loop (size 5835, 1254), float copies of c1->v (size 5787 but insdiff 1222, drops the stored-then-scaled reload the original has). Open: loop 1 (zeroing) still counts down while the original keeps ntris in a stack slot and counts up; c1/c2/An register roles.
// Merge review 2026-12-13: merged only the up-counting cull loop 2 and c2 declared before c1 (natural): 5917 bytes, 4782
// differing, insdiff --norm 941 -> 908 by the merger's count. The agent's int-bit copies of c2->pt/n (puns) and the mp/pp row
// pointers were NOT merged (not exact).
// 2026-12-14 (iteration 150, rung 3b, ~65 compiles): size 5917 -> 6016 of 6021 (-104 -> -5), insdiff --norm 1212 -> 923 lines, differing bytes 4782 -> 4780. Kept (natural): contact velocities copied as floats then scaled in place by a file-local Scale(Vec3&, float) (the original stores v then fmuls it from memory: closes the -18 bytes per c2 record and drops the c1 int puns; c1 pt/v puns removed too, same code), c1 record in the c2 order tri/pt/n/v (c1 stores now as the original), `va += v1` (same code), v1/v2 by Vec3 copy of the typed vel field and Transform(&mat[0][0], pos) (no FL offsets left but 0x130), Mask() in the sibling VertMask two-return form with `c = M0; c &= M1; c &= M2;` (orig: one c slot, `and` test). Alternative (not kept, size farther): `CTri* A = head;` plus c1 declared before c2 (the original computes A, c1, c2 in that order): 6000 bytes, 917 lines, 4461 differing, but `other` then leaves esi during the cull (-27 bytes there). Tried, no gain: `c2->v = dv` / `c2->pt = hit` / `c1->v = dv` struct copies (strength-reduced &c->v IVs, 6085+), int copy of c2->v (Bn takes edi), shB.Init/Test via B->n, no Bn/An locals, a2..a0 declaration order, cnt++ before c2++, mass sum commuted (same code), plane-0 term orders (VC6 still loads the z term first), `(c & M2) == 0` (test instead of and), int Mask. Probe: passing &ntris to a call makes both cull loops count up with ntris reloaded each pass exactly like the original, so the original's ntris looks address-taken/escaped (an inline `int&` helper or a volatile pointer does not do it). Left: cull loops count down, plane d term order, c2 record store schedule, mask result merge (orig converges in eax and stores c after the join), tm/this register roles in the setup.
// 2026-12-14 (iteration 151, rung 3b, ~65 compiles): size 6016 -> 6018 of 6021 (-5 -> -3), differing bytes 4780 -> 3697, insdiff --norm 923 -> 810 lines. Kept (natural): plane d as accumulated sums `d = N.x * p.x; d += ...; d += ...` (lever c; every plane now loads the x term first like the original, and plane 4 is (x + z) + y as its instructions show; alone 923 -> 807 lines), `CTri* A = head;` declared after v1 with `for (; A != 0; ...)` (the original copies head to A before hits/gen: frame slots of the Bn IV/f2 now as the original, 3697 bytes). ntris escape (lead 1): no visible `&ntris` in the original (its slot -0x58 is shared with b2), but synthetic probes show VC6 keeps a count-up loop with ntris reloaded each pass ONLY when ntris's address escapes to a real call, and a dead one is enough: `if (0) Probe(&ntris);` gives the original's zero loop instruction for instruction (inline out-param helpers, references, asm reads, struct members, redefinitions, i used after the loop all still reverse). Best steered variant (scratch/v_probe.cpp in the iteration-151 workspace): that dead escape plus `CTri* A = head;` and c1 before c2 ahead of the contact pointers: 6031 bytes, 621 lines (cull loop and t=ebx/other=esi roles as the original; for-loop or t++ cull forms are worse there). Tried, no gain: single-exit Mask (m or separate r), `(M0 & M1 & M2) == 0`, reversed Mask branch, `int c`, c1/c2 record store orders (4 each), hits/gen swap, A = head at other positions, c1 before c2 (6000 bytes). Left: the natural source of the ntris escape, c2 record store schedule (31 lines x6), mask merge register, head shares hits (orig: gen), this slot -0x24 vs -0x20.
// Merge review 2026-12-14 (iteration 151): merged. The plane-d accumulated sums are one uniform form for all six planes (the file's own d2 accumulator idiom), and their x, z, y grouping follows the original's instructions (plane 4 regroups from x + (z + y) to (x + z) + y as the original computes it). The dead `if (0) Probe(&ntris)` variant (621 lines) is a lead only: scratchpad leads/u40a850body_41d7d0_probe_621.cpp.
// 2026-12-14 (iteration 155, rung 3b, ~12 compiles): no gain, nothing kept. ntris escape: the original's ntris load/store happens right after om->Transform and its slot is shared with b2, so no real call takes its address; tried `const int`, `int* pn = &ntris` bound read through the pointer, ntris read before Transform, zero loop as `while (i < ntris) { z = &tris[i]; i++; }` and as `for (...; i++, z++)` with a separate z pointer, separate for-scoped i/j for the two loops (size 6001, insdiff 433 lines vs 461 but bytes 4612: farther from 6021, not kept), hits/gen declaration swap: the zero loop still counts down. Slot finding: the original keeps hits at ebp-0x38 and head shares gen's slot (-0x3c); ours puts head with hits at -0x1c and A in -0x34, which pushes f1/f2 and this one slot down (this -0x24 vs -0x20). Left: the ntris source, this slot, head/gen sharing.
// 2026-12-15 (iteration 244, ~40 compiles): kept (natural loop shape, same behaviour): both cull loops as `i = 0; if (ntris > 0) do { ...; i++; } while (i < ntris);` -> both count UP with ntris spilled and reloaded exactly like the original (the for/while forms are reversed by VC6; no &ntris escape needed). insdiff raw lines 955 -> 789 (difflib, slot offsets included), --norm 810 -> 812, size 6018 unchanged, differing bytes 3697 -> 4948 (positional: the main-loop entry moved from -9 to +3 bytes against the original; judge by lines). Left in the cull: other in ebx / om,t in esi (orig esi / ebx), t biased +4 (orig unbiased), mask result merged per branch. Frame finding: the original's top of frame (f1 -0x1c, this -0x20, hit -0x2c, A -0x30, bt -0x34, hits -0x38, head+gen -0x3c) is reached as soon as the cull's `c` is no longer merged into gen's slot: removing c (one-expression test) or a single-exit Mask fixes every top slot except an f2/this swap, because head (5 refs) then shares gen's slot instead of hits'; ours c counts 5+ (store sunk into both Mask arms, `and [c]`), the original's c 4 (one store after an eax join). Both of those probes cost more in the mask code (raw 838-844; single-exit Mask spills m, 823). No gain: A = head before c2 / after Init / right after the head test (A then above hit, raw 1835), hits or gen before the copy (head merges with A, -0x14), for-init A, explicit t++ pointer (same code), int-returning Mask (899), Mask re-reading *cell (same code), `(c & M2) == 0` (same), `c = M0 & M1` (838), ntris read before tris (same), loop 1 as for with loop 2 do-while (loop 1 reverses again), c1 before c2 (other loses its register, size 6007). Lead: a Mask/caller form whose result joins in eax and is stored once (the original's `mov eax,ecx` in the else arm).
// 2026-12-17 (iteration 254, ~55 compiles): kept (natural, same behaviour): the cull mask as `unsigned int c = ~0u; c &= M0; c &= M1; c &= M2;` (the all-ones start folds away; c's first store now follows the Mask join, the original's single `mov [ebp-0x4c],eax`, and c counts 4 refs like the original instead of 5): c leaves gen's slot, head joins gen, and the frame top is the original's (f1 -0x1c, hit -0x2c, A -0x30, bt -0x34, hits -0x38, head+gen -0x3c, c -0x4c, i -0x50) except an f2/this swap; and the RECORD velocity sums as `va.x = v1.x + va.x` (component form: the original's `fld va; fadd v1` in all 36 sums, `va += v1` loads v1 first). Raw insdiff -/+ lines 1278 -> 762, --norm 454 unchanged (it masks stack offsets), size 6018 -> 6023 (orig 6021; the moved slots change disp8/disp32 encodings), differing bytes 4948 -> 5249 (positional). Tried, no gain: one-expression mask test (frame top right, raw 1125, both temps stored in the arms), c0/c1 split (1118, M0 stored in both arms), `c = c & M` / `(c & M2) == 0` (same as before), Mask with a separate call-result r, inverted test or one exit (the join stays in ecx; the original joins in eax), Scale(Vec3&, const float&) or written out (same slots), `cnt++` (same), f2 computed before f1 (same slots), c1 before c2 (raw 736 but 6013 bytes and the cull registers worse), `Tri* A = head` before c2 (same), plane d products as `p.z * N.z` (identical: VC6 canonicalises the operand order). Left: f2/this slot swap (final counts 19 / 18), Mask join register (ecx vs eax) and `and [c],ecx` (orig load/and/store), cull other/t in ebx/esi (orig esi/ebx), t biased +4, a0/a1/a2 and dv slots in the main loop, tm in a register (orig memory).
// 2026-12-19 (iteration 272): named CollideWith (previous line `int CarBody::FUN_0041d7d0(CarBody* other, int flag)`: commit 3ac94a9). Evidence: it
// clips the other body's collision triangles (other->attach->p, transformed to world) against this body's box planes and sphere, tests them
// against this body's own triangles (CShape::Test / Edge) and for each touching point records a contact (triangle, point, normal, relative
// point velocity) in this body's contact array (elems / contactCount) and, when `flag` is set, the mirrored one in the
// other's; it returns the number of hits. Callers: Car::CollideWithCar 0x458590 (flag = 1, counts the hit on both cars) and the tumbling
// prop (src/unk_40a640.cpp); Car::ApplyCarCollisions then resolves the contacts (ResolveContacts 0x41fc60). The model reads go through the
// real ColHolder (`attach->p`, was `*B1(x)->model`: same bytes); the contact array stays the BodyTail view (CarBody::elems is the opaque
// BodyElem, CHit the contact layout). Retyped lines' previous text: 3ac94a9.
// 2026-12-19 (iteration 277, ~6 compiles): BodyTail / B1 / FL / CPointVel retired (elems, contactCount, invMass, PointVel): 6023 / 5249 -> 6019 / 5284, raw 764 -> 768, only the invMass block differs (register tie: this ecx / other edx, original edx / ecx). Tried: `f * invMass` operand orders, `other->invMass + invMass` (canonicalised, identical), m1 / m2 locals (6026, raw 827).
// 2026-12-20 (iteration 278, ~5 compiles): 6019 / 5284 -> 6023 / 5249 (raw 768 lines): f1 / f2 as `float f1 = invMass; f1 *= f;` (the exact sibling 0x453940's copy-then-scale; the invMass block now has the original's instruction shape, `this` in ecx vs the original's edx and the f2 / this slots -0x20 / -0x18 swapped remain). Tried: the shares with the common factor written out twice (CSE'd to the same code as f), c1 declared before c2 (6013 / 5258).
// 2026-12-20 (iteration 281): the six plane rows as `const Vec3& m = local.Row(n);` (were `*(Vec3*)&local.m[4 * n]` casts; previous text:
// commit 6c4453f): bytes identical (6023 / 5249).
// 2026-12-20 (iteration 281, ~10 compiles): 6023 / 5249 -> 6013 / 5248, raw insdiff 768 -> 736 lines (--norm 460 -> 454): `Tri* A = head;` then c1
// before c2 (the original's order: it stores A first and builds c1 from `this` in ebx before c2 from `other` in esi). With it `this` is
// in the original's slot (-0x20, f2 at -0x18) and the invMass block has the original's registers (this edx, other ecx). Left: `other` is
// no longer held in esi across the cull loops (reloaded from [ebp+8] for c2; the original keeps it in esi with om / ntris in ebx), tris
// in esi (original edx -> ebx), 8 bytes short. No effect / worse: `ColModel* om;` declared at the top (identical), the cull section in
// its own block with head / tail before it (6030 / 4938, raw 771), `contactCount++` (identical), A first with c2 before c1 (6023,
// raw 768), 1..8 typedefs before the function (identical: not a symbol-count tie).
// 2026-12-21 (iteration 286, ~20 compiles): which copies the iteration-285 probe (no user Vec3::operator=: 5248 -> 4664, raw insdiff
// 734 -> 488) moves. Per-group probes with a scratch POD block copy (`*(PodV3*)&x = (const PodV3&)y`, not kept): the six `p = bx[k] * m
// + position` and the six `dv = -dv`: 734 (no effect); the three negated plane normals `N = -m` (planes 1 / 3 / 5): 488, the whole
// probe result. No assignment in the original is a rep movsd or a base-pointer mov run: every Vec3 copy reads the operator result
// through [eax] into the destination's own slots under both operator= forms, and what moves is the frame layout (XformT argument homes
// -0xc8 / -0x58 -> the original's -0x54 / -0x5c, the operator temp -0xd4 -> -0xd0) and the cull-loop registers. The effect is
// cumulative: one or two of the three normals as block copies give 734 / 738, all three 488. Member-wise copies in every spelling give
// 734: `planes[k].n = -m` without the N reference, void AssignV(Vec3&, const Vec3&), Vec3&-returning AssignR, float* source, PodV3*
// destination with Vec3 source reads. So the original assigned the three negated rows through a trivially assignable type, while
// Vec3 keeps its proven user operator= (iteration 285) and the implicit operator= of a struct holding a Vec3 (CPlane) would still call it.
// Not landed: 0x4203b0's result is Vec3 and no honest local type gives the block copy. Lead: the class of 0x4203b0 / 0x4203e0 / 0x420430
// (iteration 223: these were the pre-merge Vec3's, which had no user operator=; ScenePoint had it) for CPlane::n and the negated rows.
// 2026-12-22 (iteration 287, ~20 compiles + 1 full probe run): the plane-normal type lead, decided: no second class, nothing kept. Evidence:
// 0x4203b0 stores the never-read return flag (`mov [esp],0`), so its result class has a destructor, and its 33 call sites (Collide,
// CollideWith x9, Respond, ViewManager::UpdatePose, the mirror camera, CarLight / CityLight, ParallelShadow::Prepare, SnowFall `-Up() * s`
// into 0x40b0c0, DrawNameTagWide, ReadCamera2) all use it as today's Vec3 (dv = -dv here, Vec3 rows elsewhere); the six exact callers are
// indifferent to the user operator=. CPlane has no other user than Collide / CollideWith. A trivial CPlane::n is only reachable without
// casts as a POD base of Vec3 (`class Vec3 : public Vec3Pod`, CPlane::n a Vec3Pod; scratch probe): here 5248 -> 4664 (6017 B, raw 488),
// Collide lines better but its positive copies locally wrong; full run: every other function identical, two reactors flip
// (FUN_004a2440, LoadConfig) and the asm-kept 0x4b5850 does not compile (`fstp r.x` cannot name an inherited member in VC6 inline asm).
// The original's copies of the negated rows are the same instructions under both operator= forms (iteration 286), so the gain is a
// frame / register basin, not a copy shape: no type landed. NOTES iteration 287.
// 2026-12-22 (iteration 288, ~95 single-file compiles in a scratch copy): the frame layout of the POD probe, without changing the copy type.
// Finding: it follows the NUMBER of block copies into planes[], not which ones and not the copy instructions: with any three of the six
// plane normals as block copies (scratch casts: planes 1 / 3 / 5, or 0 + 1 + 3, or 0 + 4 + 5, or 0 / 2 / 4) the XformT homes go to the
// original's -0x54 / -0x5c, the operator temp to -0xd0 and `other` to esi (planes 0 + 4 + 5: 6021 B / 2266, raw 548; 1 / 3 / 5: raw 488);
// one or two copies change nothing, four to six keep only other = esi. Dropping six reads of planes[] elsewhere (probe: d of planes 0 / 2
// from m) also gives other = esi, so the lever is the IL reference count of planes[] (refs through `Vec3& N`, a `CPlane*` pointer or
// helper parameters are counted the same after propagation). No natural spelling with Vec3's user operator= removes them: identical
// (734): `N = m` for the positive rows, no N references, one function-scope d, a `CPlane* box = planes` pointer for the masks, a
// WorldSphere(SphC&, ...) wrapper around XformT (reference, SceneBounds and pointer forms), Mask as VertMask(TVert*) or reading t->v[k]
// (VC6 keeps the cell in ebx across the call; the original re-reads [ebx+0x28] only because t holds ebx), t / c / i / tm declared at
// function scope, 0..8 temporaries in a function compiled before this one (not a TU-level count). Worse: `Vec3 neg = -m; N = neg;`
// (2162), `q = -m; N = q;` (q is not the negated row: 1604), copy before p (880), d as one expression (786), head / tail first (722
// raw but 6017 B / 5298), the masks in one TriMask(t, planes) helper (952). So the original's three negated normals are block copies
// (their local shape equals the member-wise one, the positive rows' does not), i.e. the copy type is the cause; see NOTES iteration 288.
// Kept (same bytes and relocations): the box read through the typed ColHolder (`col->box.a / b / c / d`, no float* cast or raw
// indices) and Collide's VertMask for the cell masks.
// 2026-12-23 (iteration 313): 6013 / 5248 -> 6021 (size exact) / 299 bytes, raw insdiff --resolve 736 -> 102 lines, x87check 64 -> 0 of 133. Kept:
// the contact records as whole-vector copies (RECORD); planes N = m; each cull loop with its own element pointer taken from om->tris (a
// pointer copied from another local gets the loop optimiser's +4 base, one loaded from the member does not: combine pass 0x10746a2f);
// `if (head == 0)`; hits / gen before v1; An after a0..a2; VertMask with one exit. Previous lines: commit ecb20a48.
// Left: operand order (N or p loaded first) of three plane products; the scratch register rotor is one step off from the first mask on
// (traced: the original gives the first vertex edx and the third ecx, ours the reverse), which also orders c1 / c2; `A = head` is stored later.
// The six plane distances are one spelling, DotXYZ(p, planes[k].n) (the third sum's different order came from VC6, not from the source): 299 -> 252 bytes, planes 0 and 1 match,
// x87check still 0 of 133. Previous lines: commit ef69630f. 252 block forms scanned (setter helpers, m by row or accessor, p per block, N by reference): none better.
// The original's unwind state 3 (q, ebp-0x68, the slot of v1) is never read or written; Collide's state 8 is the same case.
// 2026-12-23 (iteration 314): the contact dots through inline functions: planes 0 to 5 and the contact blocks now equal the original (the
// twelve calls add twelve symbols: planes[2].n.y becomes the last number of its block of 32, planes[2].n.z starts a new block; computed
// from the trace first, confirmed with 12 dummy variables). A single plain DotXYZ gives the planes too, but sums the shA contacts x, z, y.
// Left: only the scratch rotor from the first vertex mask to c1 / c2. Traced: the reload of t->v[0] after PlaneMask must be coloured after the
// first `c = v->pad` web (ours: priority 80 against 68), the reload of t->v[2] before the third one (80 against 84). Then v[0] avoids ecx,
// the first mask gets ecx and every later scratch register follows. About 450 cull-loop, VertMask and declaration forms: none.
int CarBody::CollideWith(CarBody* other, int flag)
{
    // 2026-12-22 (iteration 288): the box is read through the typed ColHolder (box.a / box.b corners, box.c centre, box.d radius); was
    // `float* bx = (float*)attach;` with bx[1..10] (bx + 7, bx[10], bx[3] / bx[6] / bx[1] / bx[4] / bx[2] / bx[5]), previous commit 616d4ef.
    // Same bytes.
    ColHolder* col = attach;
    if (col == 0) {
        return 0;
    }
    SphC cc;
    CPlane planes[6];
    ScenePoint p;
    Vec3 q;
    XformT(&cc.x, &col->box.c.x, local.m, &position.x);
        cc.r = col->box.d;
    {
        const Vec3& m = local.Row(2);
        p = col->box.a.z * m + position;
        planes[0].n = m;
        planes[0].d = DotXYZ(p, planes[0].n);
    }
    {
        const Vec3& m = local.Row(2);
        p = col->box.b.z * m + position;
        planes[1].n = -m;
        planes[1].d = DotXYZ(p, planes[1].n);
    }
    {
        const Vec3& m = local.Row(0);
        p = col->box.a.x * m + position;
        planes[2].n = m;
        planes[2].d = DotXYZ(p, planes[2].n);
    }
    {
        const Vec3& m = local.Row(0);
        p = col->box.b.x * m + position;
        planes[3].n = -m;
        planes[3].d = DotXYZ(p, planes[3].n);
    }
    {
        const Vec3& m = local.Row(1);
        p = col->box.a.y * m + position;
        planes[4].n = m;
        planes[4].d = DotXYZ(p, planes[4].n);
    }
    {
        const Vec3& m = local.Row(1);
        p = col->box.b.y * m + position;
        planes[5].n = -m;
        planes[5].d = DotXYZ(p, planes[5].n);
    }

    // cull the other body's triangles against this body's box
    ColModel* om = other->attach->p;
    om->Transform(other->local.m, &other->position.x);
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
            int near1 = cc.Contains(t->c, t->r);
            if (near1) {
                unsigned int c = ~0u; // outcode bits shared by all three vertices
                // 2026-12-22 (iteration 288): Collide's VertMask (was `c &= Mask(&t->v[k]->pad, planes);`, previous commit 616d4ef).
                c &= VertMask(t->v[0], planes);
                c &= VertMask(t->v[1], planes);
                c &= VertMask(t->v[2], planes);
                if (c == 0) {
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
    ColModel* tm = attach->p;
    tm->Transform(local.m, &position.x);
    tm->ClearInts();
    DAT_00508510.Init();
    CShape shA, shB;
    // 2026-12-19 (iteration 277): the records are BodyElem (were `CHit* c2 = B1(other)->contacts + B1(other)->cnt;` / `CHit* c1 =
    // B1(this)->contacts + B1(this)->cnt;`, previous commit f85f30c).
    // 2026-12-20 (iteration 281): A, c1, c2 in the original's store order (A = head right after Init, c1 from `this` before c2; previous
    // order c2, c1, v1, A: commit 6c4453f).
    Tri* A = head;
    BodyElem* c1 = elems + contactCount;
    BodyElem* c2 = other->elems + other->contactCount;
    int hits = 0;
    int gen = 1;
    Vec3 v1 = vel;
    Vec3 v2 = other->vel;
    // 2026-12-19 (iteration 277): invMass (was `FL(this, 0x130)` / `FL(other, 0x130)` in the three lines, previous commit f85f30c).
    float f = DAT_004e1348 / (invMass + other->invMass);
    // 2026-12-20 (iteration 278): each share is the body's invMass scaled by f, the spelling of the exact sibling 0x453940 (src/unk_452b20.cpp,
    // `float a2 = range1; a2 *= t2;`): the original loads invMass and multiplies by the f it keeps (`fld [this+0x130]; fmul st,st(1)`, then
    // `fstp st(0)`) (previous lines `float f1 = invMass * f;` / `float f2 = other->invMass * f;`: commit d3332be).
    float f1 = invMass;
    f1 *= f;
    float f2 = other->invMass;
    f2 *= f;
    for (; A != 0; A = A->next, gen++) {
        Tri* bt = (Tri*)tm->tris;
        float* a0 = &A->v[0]->x;
        float* a1 = &A->v[1]->x;
        float* a2 = &A->v[2]->x;
        float* An = &A->n.x;
        shA.Init(a0, a1, a2, An, A->d);
        for (int k = tm->nTris; k != 0; k--, bt++) {
            Tri* B = bt;
            int near2 = ((Sph*)A)->Contains(B->c, B->r);
            if (near2) {
                float* b0 = &B->v[0]->x;
                float* b1 = &B->v[1]->x;
                float* b2 = &B->v[2]->x;
                float* Bn = &B->n.x;
                if (shA.Test(b0, b1, b2, Bn, B->d)) {
                    Vec3 hit;
                    Vec3 tmp;
                    if ((int)*B->e[0] != gen && shA.Edge(b0, b1, (float*)&hit, (float*)&tmp) < DAT_004e1348) {
                        *B->e[0] = gen;
                        RECORD(DotGroupYZ)
                    }
                    if ((int)*B->e[1] != gen && shA.Edge(b1, b2, (float*)&hit, (float*)&tmp) != DAT_004e1348) {
                        *B->e[1] = gen;
                        RECORD(DotGroupYZ)
                    }
                    if ((int)*B->e[2] != gen && shA.Edge(b2, b0, (float*)&hit, (float*)&tmp) != DAT_004e1348) {
                        *B->e[2] = gen;
                        RECORD(DotGroupYZ)
                    }
                    shB.Init(b0, b1, b2, Bn, B->d);
                    if (DAT_00508510.Find((unsigned int)B, (int)A->e[0]) == 0 &&
                        shB.Edge(a0, a1, (float*)&hit, (float*)&tmp) < DAT_004e1348) {
                        DAT_00508510.Insert((unsigned int)B, (int)A->e[0]);
                        RECORD(DotGroupXZ)
                    }
                    if (DAT_00508510.Find((unsigned int)B, (int)A->e[1]) == 0 &&
                        shB.Edge(a1, a2, (float*)&hit, (float*)&tmp) < DAT_004e1348) {
                        DAT_00508510.Insert((unsigned int)B, (int)A->e[1]);
                        RECORD(DotGroupXZ)
                    }
                    if (DAT_00508510.Find((unsigned int)B, (int)A->e[2]) == 0 &&
                        shB.Edge(a2, a0, (float*)&hit, (float*)&tmp) < DAT_004e1348) {
                        DAT_00508510.Insert((unsigned int)B, (int)A->e[2]);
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
extern float DAT_004e1348;
extern float DAT_004e1448;
extern float DAT_004e134c;
extern float DAT_004e1444;
extern float DAT_004e1440;
extern float DAT_004e13dc;

#define NEG(f) (*(unsigned int*)&(f) & 0x80000000)
// Stage per-surface tables indexed by the triangle's id.
#if 0 // 2026-12-19 (iteration 276): the record's tri is the Tri (its id 0x10). Old line (previous commit bed2c18):
#define SID(c) (*(short*)((c)->tri + 0x10))
#endif
#define SID(c) ((c)->tri->id)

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
static inline float Grip(const Stage* s, const BodyElem* c) { return s->bodyFriction[c->tri->id]; }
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

// original: FUN_0041ef60
// NONMATCHING: RALLYTROPHY 0x41ef60
// Tried 2026-10-30 night: first loop rewritten with Vec3 v/c locals, direct PointVel pointer use, sign-branch order and negS compare flipped, 24 declaration-order permutations of posS/negS/limit/c (740->734 insns); loops 2-3 differ structurally (original has inlined Vec3 helper/normalize/operator* temps, 3319 vs our 3079 bytes), not reachable by local variants.
// Tried 2026-11-01 re-pass: re-derived every float sum association from the original x87 (pen, k denominator, dn, t2, p/q/F projections, work, first-loop d), fixed the depth test to read h[12..14] (n*d) not h[9..11]; e0..e2 now (a*s)*h[12] via a Vec3 copy; 740->712 insns, 3122 of 3319 bytes; still differs structurally (inlined Vec3 helper temps, per-axis select copies through int slots).
// 2026-11-16 round 29: no gain (589 insns, 3345/3319); tried loop counter spill/address-taken/volatile, h/c/limit decl orders, second-sqrt for inv (CSE'd back), n=h+8 bias pointer, arm/r/l as direct Vec3(h[i]-BF()) (arm: 3321 bytes, 113 hunks but 597 insns), none lowered insns.
// NONMATCHING: Xform (this+0x15c) and cross-product x87 blocks now inline asm like the original; frame matches; remaining diffs are register/stack allocation and statement order (3107 of 3319 bytes, 2990 differing).
// 2026-12-06 (rung 10, Sonnet): 3345 -> 3287 bytes (orig 3319), 2692 -> 2758 differing (byte count worse only because the code no longer happens to align; matching instruction lines 572 -> 684 of 933). Levers: cross product declared as returning Vec3 so `V(0x208) += FUN_004203e0(F, arm)` and the AddWorldForce helper (`-g` temp, force + torque) read the result through eax like the original; `if (depth * k > maxImpact)` / `(depth = -(..)) > limit` compare shapes; if/else on the sign instead of a ternary (keeps `fld a.x` before the branch); typed RespBody members (m[12], contacts, hitPos...) because operand order follows how a field is spelled; typed RespContact records, with the first loop using a walking pointer for the fields plus `contacts[i].active` (gives the original's two pointer induction variables and the loop counter in a stack slot). Still open: original zeroes through edx and keeps ebx = record pointer / edi = record + 0x20 (loop 2: 0x28, loop 3: 0x44; ours picks +0x18/+0x38/+0x48), so our prologue pushes ebx first; frame slot order of posS/negS/fp/fn is swapped.
// 2026-12-09 (rung 2, Sonnet, ~70 compiles): insdiff --norm 492 -> 366, 3287 -> 3298 bytes (orig 3319), 2758 -> 2729 differing. Levers: friction vector as ScenePoint (`vel -= n->operator*(dot)` reads the 0x40b0c0 result through eax), `tl` float used only for len and a separate `tg = tl * invDt` (tl stays an x87 value), `inv` from a second sqrt(t2), dir re-read as a Vec3 copy with fx/fy/fz all computed before the sign branches (fn arm first), cap tests written `fp.x > cap`. No gain: ct->active in loop 1 (3271 bytes, insdiff 359, 2946 differing: one induction pointer instead of the original's ebx/edi pair), double tl, declaration-order permutations of posS/negS/fp/fn/c/limit (no effect), explicit Vec3 add helper for the two cross-product accumulations (original: x = this + c at V(0x208), x = c + this in AddWorldForce), operand spelling of the q/m products. Open: zero kept in edx (ours ebx, so ebx is pushed at entry), the second sqrt is CSE'd back into tl, frame 0x10c vs 0x100.
// 2026-12-09 (iteration 118, rung 3b, ~70 compiles): no gain kept (best stays 3298 bytes, insdiff 366). Found: (a) `double t2d` accumulated z,y,x (`t2d = z*z; t2d += y*y; t2d += x*x`) + `if ((float)t2d > K)` + `float t2 = (float)t2d` + `double tl = sqrt(t2d)` + second `sqrt(t2)` stops the sqrt CSE and gives the original's `fst [vz]; fmul [vz]`, `fst [t2]; fcom K`, two fsqrt, tl on the x87 stack (needs `ct->len = (float)tl`; `ct->dir[2] = vel.z = inv * vel.z` gives the `fst`/`fstp` z pair); but every spelling that fixed that block moved later hunks and the total went 366 -> 378..435. (b) v.x as a `double vx` (original holds v.x on the x87 stack across the flag if/else, `fstp [ct->v[0]]` at the store) is the right shape for the flag arm (insdiff 428 with the (a) block, 464 alone). (c) Dead ends: single `float ff = ct->f` in loop 3 (386/392), `fp.x = fx + fp.x` / `+=` spellings (VC6 re-commutes: no change), union Vec3 member for dir, ct->active / `ct = &contacts[i]` per-iteration pointer in loop 1 (one induction pointer, 3275-3285 bytes), removing/adding reads in loop 3 (IV base stays dir[2]=0x48). Open: the IV bases (orig 0x20/0x28/0x44, ours 0x18/0x38/0x48) do not follow the first/last/only-read field of the loop in any of ~8 probes; fp/fn fz add keeps `fadd [mem]` (commuted) where the original has `fld fp.z; fadd st,st(1)`.
// 2026-12-13 (iteration 133, rung 3b, ~58 compiles): insdiff --norm 684 -> 655, 3298 -> 3295 bytes (orig 3319), 2729 -> 2721 differing. Kept (natural): `depth > limit` instead of `limit < depth` (-6 lines), and k's invInertia add as its own statement `k = k + invInertia;` (-23 lines). Probe results: (1) a local `RespContact* base = contacts` with `base[i].active` in loop 1 gives the original's ebx/edi pair (ebx = record, edi = record+const) but costs a spilled base slot and shifts zero to edi when declared late (v8: 830) or pushes ebx early when declared at the top (v9: 734; zero then lands in edx like the original); every placement was worse overall, saved in scratch/v9.cpp. (2) IV base offsets (orig 0x20/0x28/0x44, ours 0x18/0x38/0x48) did not move with dot/av statement order. (3) Original frame is 0xc larger: it has one more distinct Vec3 hidden-return temp (-0x118,-0x10c,-0x100,-0xf4 vs ours 3), so every temp after the first FUN_004204f0 call is 12 bytes off; scope moves of v/av/F/rn/bv to function scope did not add it. (4) No effect: operand commutation of imp/f/tg/bounce/dk/cap (canonicalised), `double` for depth/bounce/imp/k (worse), `(depth = -(..)) > limit`, chained vs separate zero stores, flipped compares of grip/maxImpact/t2/pen. Open: mass*K operand order in cap (orig fld mass; fmul K), fp/fn fz add (orig `fld fp.z; fadd st,st(1)`), the third/fourth hidden Vec3 temp.
// 2026-12-14 (iteration 149, rung 3b, ~32 compiles): 3295 -> 3319 bytes (size gap closed), 2721 -> 2696 differing, insdiff --norm 655 -> 655. Kept (natural): declaration order limit, c, posS, negS (the zero stores and Vec3 c copy now sit where the original has them in size). No gain: reusing r for the 0x208 cross (3232 bytes, 752 lines: the original recomputes arm), r built per component (759), arm without its brace scope (655, 3298), cap = K * mass / local K (canonicalised / 671), SurfaceGrip inline accessor for SF(0x42c..) at both or one site (665-674), float cf = ct->f in loop 3 (719; the original keeps f on the x87 stack across the m.* stores, ours reloads it), cf*(d*m) one-expression forms (660), double cf (683), posS/negS/limit other orders (656-659). Open: zero in edx (ours ebx pushed first), the fourth hidden Vec3 temp (orig -0x118, ours -0x10c), original's second fsqrt keeping tl on x87.
// 2026-12-14 (iteration 159, rung 3b, ~30 compiles): 3319 bytes kept, 2696 -> 2695 differing, insdiff --norm lines 341 -> 337. Kept (natural): q.y/q.z written as one-expression sums (fld m; fmul n order like the original), `Vec3 arm` built before `V(0x1fc) += F`. No gain: zero stores before limit/c (3295 bytes), ct->imp[] instead of av in the sign sums (369), explicit vel component subtract through a pointer (360), cap = mass; cap *= K (349), per-loop counters (361), i = 0 at top (353), arm copy after the first force add (353), base pointer for active (488, 3307), double w0 / sg temp / SF*w0 (354-365), fz inline (402). Open: zero in edx (ours ebx), original loads fld mass; fmul K, ct->f held on x87 in loop 3, IV bases.
// 2026-12-15 (iteration 232, rung 3, 2 compiles, no change): the FUN_004204f0 result as a by-value `Vec3 w2` copy (3329 bytes, 2958 differing) or copied into a `Vec3 hold` before the adds (3339, 2971) does not add the missing fourth hidden Vec3 frame temp; both worse than 3319 / 2692.
// 2026-12-17 (iteration 253, ~100 compiles): 3319 -> 3313 bytes, 2692 -> 1764 differing, raw insdiff 975 -> 365 lines (--norm 351 -> 211). The iteration-232 body is in git (7fa64c6) for comparison.
// 2026-12-17 (iteration 253) behaviour fix: the friction step now subtracts v * dot(v, n) (`ct->v.operator*(..)`); the old body passed ct->n as `this`, but the original calls 0x40b0c0 with ecx = &ct->v (lea ecx,[edi-0x4] at 0x41f4af).
// 2026-12-17 (iteration 253) kept: `Vec3 posS(0,0,0)` / `Vec3 negS(0,0,0)` through the 3-float constructor (2649 -> 1764: EH states 0/1 and the slot groups now line up; only the z,y,x store order of the zeroes is left); `ct->active` in loop 1 (original prologue: zero in edx, ebx = record, edi = record + 0x20, ebx/edi pushed after the c copy); `v += FUN_004204f0(ct->pt)` in the flag arm (no int-pun temps); `ct->v = v` as a whole-Vec3 store; `av = ct->n; av.x *= d ...`; a/F/tx temps dropped from the sign selects; workPos/workNormal as Vec3 copies; dot product spelled x,y,z; float literal 9.81f in grip and cap (puts the constant second like the original: fld grip; fmul K / fld mass; fmul K); p as natural x,y,z sums; RespContact pt/n/v/imp/dir typed as Vec3 (no byte change, removes the (Vec3*) casts).
// 2026-12-17 (iteration 253) no gain: plain `v.y = ct->v[1]` stores in the else arm (+10..+16), `v = *(Vec3*)ct->v` (+73), `ct->imp = av` (-8 bytes but norm 211 -> 227), fp/fn via the 3-float constructor (2389), posS ctor + negS chain or the reverse (1766/1774), `(t2 = ..) > K` / `K < t2` (2302/2310), 1e-6f literal (no change), `*(Vec3*)ct->v * dot` spelled operator (1784), dot computed into its own local first (1848), q as natural sums (1785) or all three accumulated (1819), `*=` spellings of vel/F/g/a scaling (no change), hitNormal as Vec3 copy (+3), pen/depth natural sums (+1/+4), inlining `one` (1787) or `dk` (1783), tx/ty/tz removal undone, base[i].active (3320 bytes, 2816).
// 2026-12-17 (iteration 253) finding: the never-stored Vec3 `unused3` (EH state 17, original -0x130) gets a frame offset beyond the frame that moves 4 bytes per named scalar local declared before it, and commutative operand order (torque2 += cross, depth terms) flips when the set of named locals changes: symbol-set ties, so removing or adding a named local moves unrelated hunks. Open: posS/negS zero stores z,y,x after the car compare (ours x,y,z before it), the per-axis sign sums `fld acc; fadd tmp` (ours hoists the tmp load), IV bases of loops 2/3 (orig +0x28/+0x44, ours +0x38/+0x48), F/arm scheduling (the 0x10c frame and the -0x118 temp now match).
// 2026-12-17 (iteration 256, ~150 compiles incl. ~45 probes): 3313 -> 3318 bytes (orig 3319), raw insdiff -/+ lines 363 -> 325, --norm 209 -> 205; differing bytes 1764 -> 1882 (positional: the loop-2 slots and jumps shift with the size). Kept (natural, same values): loop-2 `a` copied per component and the friction step reading v through `const Vec3& cv = ct->v` (together they move the loop-2 induction base to the original's ct+0x28; alone 0x44 / 0x2c); loop 3 as `m.x = m.x * d.x` (the original's fld d; fmul m), `m.z = m2 * d.z; Scale(m, ct->f);` (f loaded once and kept on the x87 stack across the m stores, exactly the original's block).
// 2026-12-17 (iteration 256) finding: the strength-reduced pointer of a loop is (in a small testbed) the last component of the first copy-constructed Vec3 whose reference argument is a field of the record (`Vec3 a = ct->imp` -> imp.z); component copies do not create one. In this function other address uses shift it (loop 3 stays dir.y), so probe the base after each loop-2 copy change.
// 2026-12-17 (iteration 256) no gain: dot product term orders / `ct->v * dot` (canonicalised, 377), `fp.x = fv.x + fp.x` forms (canonicalised), k typedefs (1..8) or unused / dead-initialised locals before the body (no or +-4 lines), copy ctor a + cv (0x2c base), `Vec3 a(imp.x, imp.y, imp.z)` (930), `a = ct->imp` (409), float local f (381-393), `float work = grip[..]; ... work = work * w0;` (307, but only by flipping commutative operand orders in loop 2 (friction dot, depth, q products), the work hunk itself unchanged: a tie effect, not kept), float ternaries for m.x/m.y (identical before the Scale change, +4 after), m.z selected into m itself (318-322), `float grip` local (300: grip loaded before the dot as in the original, not kept: a one-use temp), file-local Dot(a, b) (313), grip * (sum) one-expression forms (canonicalised z,y,x: 304-331), fv via the 3-float ctor (650) or declared before dd (same). Left: posS/negS zero store order, the loop-1 imp.x / v.x store schedule, loop-2 a copy schedule (fld a.x before the a.z store), vel copy schedule, sqrt `fcom; fst` (ours fld st0; fst; fcomp), fp sums `fld fp; fadd fv` (ours fv first), bounce / F / arm / l schedules, depth `fld imp.x; fmul n.x` (ours n first since the base change), hitImpulse/hitPos schedule, d.z*m.z operand order and the grip load (orig first) in work, AddWorldForce force add operand order (orig fld force; fadd result).
// 2026-12-19 (iteration 276): defined on CarBody (the RespBody view of include/unk_41ef60.h is retired): contacts = elems (BodyElem is the
// contact record), m = SceneNode::local, pos = position, invInertia = invMass (the 1 / m term of the impulse denominator), inertia =
// CarBody::inertia (its m), hitPos / hitImpulse / hitNormal = the ScenePoint members, bestWork / workPos / workNormal = CarBody's 0x268 /
// 0x26c / 0x278 (were d268 / g26c / g278), FUN_004204f0 = PointVel, FUN_0041c010 = Integrate; the car is the Car (limit = damageSpeedMin
// 0x1080, the RespCar view retired); the stage stays the ImpStage view (its surface tables are not yet Stage members). The old definition
// follows the new one in a dated `#if 0`.
// 2026-12-19 (iteration 277): the stage is the Stage (ImpStage retired, include/unk_41fc60.h): bounce = scene.elasticity (Stage + 0x29c), grip =
// bodyFriction (0x42c), surfaceActive = sparks (0x4cc): the stage ini's per-surface Elasticity / BodyFriction / Sparks values, indexed by the
// triangle's surface id. Previous lines (commit f85f30c): `void CarBody::Respond(Car* car, void* stage, int flag)`,
// `float grip = ((ImpStage*)stage)->grip[SID(ct)] * 9.81f;`, `float bounce = imp * ((ImpStage*)stage)->bounce[SID(ct)];`,
// `... float work = w0 * ((ImpStage*)stage)->grip[SID(ct)];`, `if (((ImpStage*)stage)->surfaceActive[SID(ct)] != 0 && ...`.
// 2026-12-20 (iteration 279, 1 compile): behaviour fix: x87check --sym --resolve showed VC6 had re-associated q.y and the three hitImpulse
// sums (z + y) + x to (z + x) + y; parentheses keep the original's association. 1883 -> 1884 differing (3318 bytes), differing events 8 -> 4.
// 2026-12-20 (iteration 282, 4 compiles, nothing kept, 3318 / 1884, raw insdiff 293): the shared-length lever on the friction
// normalise (the original: `fcom K; fst [t2]`, tl = fsqrt of the held sum, then `fld [t2]; fsqrt` again and `fld st(0); fmul v.x`).
// `if (vel.SquaredLength() > K)` with `sqrt(vel.SquaredLength())` for inv: the compare is the original's fcom, but tl and inv then
// share ONE sqrt (3309 B, 1966); `float t2; if ((t2 = vel.SquaredLength()) > K)`: 3319 B (size exact), 1745 differing, but raw
// 293 -> 523 (fst / fld / fcomp, and the fn / fp frame block 4 bytes off); `if (DAT_004e1444 < t2)`: 3319 / 1747, raw 511 (fld K;
// fcomp [t2]); inv unnamed at its three uses (`(DAT_004e1348 / (float)sqrt(t2)) * vel.x` ...): 3318 / 1886, raw 315.
// 2026-12-22 (iteration 310): 3318 / 3319, 1884 -> 1864 differing (masked diff 145 -> 135). posS / negS declared, then assigned (the
// zero stores), q's rotation rows read through a local m as in ResolveContacts. No gain: copies / Scale() of v, av, imp, a, F, g,
// hitPos, literals for the DAT_ constants, continue, fp += spellings. Open: the fp / torque2 add order, `fcom; fst t2`. Previous lines: commit 5acfd786.
// 2026-12-22 (iteration 312): 3318 -> 3319 bytes (size exact), 1864 -> 104 differing, x87check events 4 -> 2. Same spelling as ResolveContacts:
// Zero(), vectors declared then assigned, DotXYZ() with the rotation row first, continue in loop 1, loops that step ct, `x += v` arms, the arm
// vector in its own scope; AddWorldForce adds with +=. Previous lines: commit 8b843699. The parentheses of the work sum keep the original's
// (x + z) + y; DotXYZ(d, m) there is re-associated to (z + y) + x. Left: operand order, and `depth`, which VC6 sums (z + y) + x where the
// original has (z + x) + y (the two events).
void CarBody::Respond(Car* car, Stage* stage, int flag)
{
    if (contactCount == 0) {
        return;
    }
    Vec3 posS, negS;
    Zero(posS); Zero(negS);
    float limit;
    if (car != 0) {
        limit = car->damageSpeedMin;
    } else {
        limit = 1000.0f;
    }
    Vec3 c = vel;
    unsigned int i;
    BodyElem* ct = elems;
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
    float invDt = DAT_004e1348 / dt;

    Vec3 fp, fn;                    // accumulated impulse per axis (positive / negative parts)
    Zero(fp); Zero(fn);
    for (i = 0, ct = elems; i < contactCount; i++, ct++) {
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
            if (pen > DAT_004e134c) {
                Vec3 r, rn, bv;
                r = ct->pt;
                r -= centre;
                rn = CrossProduct(r, ct->n);
                Xform(&bv.x, &rn.x, inertia.m);
                CrossAsm(&rn.x, &bv.x, &r.x);
                float k = DAT_004e1348 / (DotXYZ(rn, ct->n) + invMass);
                float imp = k * pen;

                // tangential (friction) direction: velocity minus its normal component
#if 0 // 2026-12-17 (iteration 256): v read through ct (now through the reference cv; same values)
                Vec3 vel = ct->v;
                vel -= ct->v.operator*(ct->v.x * ct->n.x + ct->v.y * ct->n.y + ct->v.z * ct->n.z);
#endif
                Vec3 vel;
                vel = ct->v;
                vel -= ct->v * DotXYZ(ct->v, ct->n);
                float t2 = vel.SquaredLength();
                if (t2 > DAT_004e1444) {
                    float tl = (float)sqrt(t2);
                    Scale(vel, DAT_004e1348 / sqrtf(vel.SquaredLength()));
                    ct->len = tl;
                    ct->dir = vel;
                    float grip = Grip(stage, ct) * 9.81f;
                    float tg = tl * invDt;
                    float f = imp * invDt;
                    if (tg < grip) {
                        f = (tg / grip) * f;
                    }
                    ct->f = f;
                    Vec3 dd = ct->dir;
                    Vec3 fv;
                    fv = dd;
                    Scale(fv, f);
                    if (NEG(dd.x) != 0) fn.x -= fv.x; else fp.x += fv.x;
                    if (NEG(dd.y) != 0) fn.y -= fv.y; else fp.y += fv.y;
                    if (NEG(dd.z) != 0) fn.z -= fv.z; else fp.z += fv.z;
                } else {
                    ct->active = 0;
                }
                float bounce = imp * stage->scene.elasticity[SID(ct)];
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

    ct = elems;
    for (i = 0; i < contactCount; i++, ct++) {
        if (ct->active != 0) {
            Vec3 unused3;
            Vec3 m;
            Vec3 d = ct->dir;
            *(int*)&m.x = NEG(d.x) != 0 ? *(int*)&fn.x : *(int*)&fp.x;
            *(int*)&m.y = NEG(d.y) != 0 ? *(int*)&fn.y : *(int*)&fp.y;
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
            float work = ((d.x * m.x + d.z * m.z) + d.y * m.y) * Grip(stage, ct);
            if (stage->sparks[SID(ct)] != 0 && ct->len > DAT_004e13dc && work > bestWork) {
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

                // tangential (friction) direction: velocity minus its normal component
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
            *(int*)&m.x = NEG(d.x) != 0 ? *(int*)&fn.x : *(int*)&fp.x;
            *(int*)&m.y = NEG(d.y) != 0 ? *(int*)&fn.y : *(int*)&fp.y;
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
// 0x41fc60: resolve accumulated contacts of a car body into linear/angular impulses. Types: include/unk_41fc60.h.

extern float DAT_004e134c, DAT_004e1348, DAT_004e1448;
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
struct V3 { float x, y, z; };
// Hand-written x87 blocks (inline assembler in the original).


// 2026-12-22 (iteration 311): the point velocity against the normal in ResolveContacts, summed z, y, x like DotZYX of the exact ParallelShadow::RasteriseObject
// 0x4721b0 (src/unk_46fdf0.cpp). The reference parameters put loop 1's field pointer on &c->n.z (c + 0x20) as in the original.

static inline float Dot(const Vec3& a, const Vec3& b) { return (a.z * b.z + a.y * b.y) + a.x * b.x; }

// NONMATCHING: RALLYTROPHY 0x41fc60
// NONMATCHING: Xform (this+0x15c) and cross-product x87 blocks now inline asm like the original (shape matches); frame already matched; first loop/EH-state structure and slot allocation still differ (1719 of 1861 bytes, 1634 differing).
// Tried 2026-10-30 night: 17 variants (function-scope Vec3 for EH state 1, v write-back in loop 1, Vec3 copies of n/v/imp/pt, n passed as *(Vec3*)c->n, dot/decl/loop-form changes) only moved 393 to 387-402 insns; original keeps loop-1 accumulators on the FPU stack, copies n/v/imp/pt through Vec3 temps (EH states 5,7,0xa) and is 185 bytes larger, needs a whole-function Vec3-operator rewrite.
// Tried 2026-11-01 re-pass: fixed dot/pen/denominator/lp/ln/torque sums and the spd data (imp, not v) to the original's fadd order and fields, n passed as c->n; 10 more loop-1 v-copy/writeback variants (Vec3 copies, int-routed v1/v2, holder Vec3, volatile reads) stayed at 379-393 insns; still needs the whole-function Vec3 rewrite (built 1677 vs 1861 bytes).
// Tried 2026-11-13 pass: kept neg.y = neg.z = DAT and lp/ln as constructed Vec3(x,y,z) (397 -> 385 insns, 1732 -> 1727 bytes); r2/j as Vec3 copy of pt/n then scaled in place gives bigger size (1749-1755) but 408+ insns; rejected loop-count forms (i = cnt; i--), k<cnt loop 2, Vec3 copy of v, unsigned/int/float-compare tests on dot, k134c local (all 393-404 insns).
// Tried 2026-11-16 pass (r31): reorder.py hill climb on the pos/neg reciprocal stores (385 -> 382 insns, 1727 -> 1738 bytes); scalar px..nz accumulators, V3i (copy-ctor-less Vec3) copies of v/n in loop 1 stayed or got worse (385-421 insns).
// Tried 2026-12-06 (iteration 58, Sonnet, rung 10): 1737 -> 1796 bytes (original 1861), 284 -> 306 of 564 instructions aligned. Levers: Vec3 compound ops for the original's `fld x; fsub; int-copy y,z` shape (`Vec3 r(pt); r -= pos;`, `d -= pos14`, `*(Vec3*)(this+0x1fc) += j`, `+= FUN_004203e0(j, r2)` with no named temp); a plain V3 copy of c->v in loop 1 (v.x stays on the FPU stack, v.y/v.z go through dword temps; also moves the loop counter to a stack slot like the original); `if ((pen = -pen) > DAT)` / `if ((spd = -spd) > thresh)` for the original's `fchs; fst; fcomp`; lp/ln assigned per component. No 1.00 twin exists (v100.py finds none). Still open: the original holds the loop-2 contact pointer in a stack slot with edi = &c->imp, accumulates only three of the six sums on the FPU, and keeps the last d component on the FPU (`fsub; fst; fmul`).
// 2026-12-06 merge review: the agent's separate `float vx = c->v[0]` next to the V3 copy (306 of 564 original insns aligned) was NOT kept (a second read of the same field to steer x87 use); with vv.x the pass is 1790 bytes, 1605 differing, 299 of 564 aligned (from 284). The Vec3 field casts use the V(this, off) accessor next to F().
// 2026-12-09 (iteration 105, rung 2, ~90 compiles): 1790 -> 1846 bytes (original 1861), differing 1605 -> 1543, insdiff --norm 515 -> 296 lines. Levers: ScenePoint copy-ctor locals (vv, t, j: the x copy folds, y/z go through dword temps; t/j scaled in place per component), write-back of the unchanged c->v after the scale (the original stores v.x/y/z back; behaviour-neutral), neg.z then neg.y loaded from DAT separately (keeps both on the FPU), `neg.x > DAT` compare direction, reciprocals in x,y,z / neg,pos order, Bits(const float&) helper (the constant lands in a temp like the original), w products as `tx = w.x; if (sign) tx *= neg.x; else tx *= pos.x` (fld before the test), `c = base + i` in the for step (loop 1 then keeps the counter in memory like the original). Still open: original keeps cnt in edi and base in ebx (we swap them), neg.y/z/pos.y/z arms use `fxch; fadd mem; fxch` and `test [t.y],edx` (we hoist fld + faddp), thresh is an int copy in the original, r/r2 copy scheduling, `V += cross` operand order (original: result + this), loop-2 pointer setup (edi = c+0x34, ebx = c). No header edits needed except possibly ImpStage float member at 0x1080.
// 2026-12-09 (iteration 119, rung 3b, ~60 compiles): 1846 -> 1841 bytes (original 1861), differing 1543 -> 1563, insdiff --norm 296 -> 216 lines. Worked: reading the rotation rows (this+0x20) and position (this+0x14) through local float pointers m/p flips VC6's operand order for `local * member` to the original's `fld local; fmul member`, and `(d.z -= p[2]) * m[2]` gives the original's `fst`; sums accumulated z,y,x (`a = ..; a += ..`) for lp and the 0x250/0x254/0x258 stores; `spd * inv > F(this,0x240)` gives the original's `fcom mem; jne`. No effect or worse: base declared before cnt (321), k < cnt in loop 2 (302, 1834 bytes), c = base + k in loop 2 (1862 bytes but 331), separate dz copy, component-wise d (fsubr order), second pointer vp = c->v (292), re-reading base for loop 2 (232), BITS test/mask spellings, volatile reads of t, AccV `+=` operand order (VC6 canonicalises result+this to this+result), thresh as int pun and q pointer for 0x240 (-4 lines each, dropped as steering). Still open: cnt/base registers (edi/ebx swapped), the loop-1/loop-2 second induction pointers (orig edi = c+0x34 in loop 2, ours c+0x38), `fadd mem` accumulate arms (ours hoists fld t.y above the sign test), EH state 7 store position.
// Merge review 2026-12-09: kept with `d.z -= p[2]` as its own statement (natural; 219 lines, 1844 bytes, 1550 differing) instead of the
// in-expression `(d.z -= p[2]) * m[2]` (216 lines); the pointer locals and accumulated sums are kept as natural (no fakematch tag).
// 2026-12-13 (iteration 134, rung 3b, ~42 compiles): 1844 -> 1842 bytes (original 1861), differing 1550 -> 1544, insdiff --norm 402 -> 392 lines. Kept (natural): `F(this, 0x240) < spd * inv` and Bits(t.x/y/z) in the loop-1 sign tests. The -17 byte gap is 8 missing fxch: the original accumulates the y/z arms as `fxch st(k); fadd [t.y]; fxch st(k)` with `test [t.y],edx` (constant kept in edx), ours hoists one shared `fld t.y` above the sign test and uses faddp (VC6 head-merges the identical arm loads); operand order (t.y + neg.y), += form, int-array pun, const float* tp, volatile read of t.y in one arm, unsigned >> 31 and `< 0` tests all gave the same hoist or worse. No effect or worse: reversed 0x25c/0x260/0x264 store order (414), lp stores before the 0x258 sum, AddRev(d, s) with `s + d` (canonicalised to this + result, so the original's `fld [eax]; fadd this` for V += cross stays open), const ref to the cross result (reads a stack temp, 423), `k < cnt` in loop 2 (409), `c++`/byte-offset step in loop 1 (437), base re-read for loop 2 (443), Bits(dot) (402), Bits(w.x) in loop 2 (neutral). Still open: edi/ebx cnt/base swap, thresh as int copy (steering), `fld x; fsub; int-copy y,z` for r/r2, the loop-1 fxch accumulate arms.
// 2026-12-14 (iteration 147, rung 3b, ~42 compiles): no natural gain, source unchanged (1842 bytes, 1544 differing, 392 lines). Steps loop 2 as `c = base + k` gives 1858 bytes / 1509 differing but 459 lines (edi = c, original edi = c+0x34 with c kept in a stack slot), so not kept. No effect: ternary thresh (402), `for (i = 0, c = base; ...)`, c declared inside loop 1 (451), `ScenePoint& vr` for v (509), loop-1 bound read from this+0x23c (416), `n` pointer local in loop 2 (451), `ScenePoint r(pt.x - p.x, pt.y, pt.z)` (443), mixed `+=`/`x = x + t` accumulate arms and swapped spd/ln operands (canonicalised, identical), BITS() on t.y/t.z or t.x (402/392), lp stores moved between the 0x250/0x254/0x258 sums (identical; VC6 schedules them), `spd * inv > F(0x240)` (1844 bytes). Steered but not kept: `Vec3 tq = cross; V.x = tq.x + V.x ...` for the 0x208 add gives 1852 bytes / 1526 differing but 423 lines. Still open: cnt/base edi/ebx, loop-2 induction pointers, thresh int copy, loop-1 fxch arms, inv frame slot (orig ebp-0x20, ours -0x30).
// 2026-12-14 (iteration 153, rung 3b, ~42 compiles): 1842 bytes (original 1861), differing 1544 -> 1549, insdiff --norm 392 -> 377 lines. Kept (natural): file-local Scale(ScenePoint&, float) for the loop-1 impulse t (copy of n scaled in place; 392 -> 380 together with ip) and for j, and `const float* ip = c->imp` in loop 2 for the imp reads (387 alone; lever g). Steered, not kept: thresh as a one-float struct copy (F1) gives the original's int copy of st+0x1080 (hunk closes, but 380 -> 390 lines without Scale; 380 with it). No effect or worse: base[i]/base[k] indexing in either loop (441-451), Scale on c->imp in place with t re-read (1857 bytes but 518 lines), double accumulators for pos/neg (1926), sign-test spellings (u, +=, t + neg, aliases, z-first order), initialised dummy locals (no effect), n/v/ip+1 pointer locals in loops, np pointer in loop 2 (394-434), accumulated dot. Still open: cnt/base edi/ebx, loop-1 IV (orig eax = c+0x20), loop-1 fxch accumulate arms and `test mem,edx` with the constant held in edx, loop-2 edi = c+0x34.
// 2026-12-19 (iteration 272): named ResolveContacts (previous line `void CarBody::FUN_0041fc60(void* stage, void* unused)`: commit 3ac94a9). Evidence:
// loop 1 keeps the recorded contacts (elems / contactCount, filled by CollideWith 0x41d7d0 and ColBody::Collide) whose point velocity
// runs into the normal and sums their normal impulses per axis and sign; loop 2 scales each by the reciprocal of those sums, turns it
// into an impulse through the inverse inertia ((r x n) I^-1 x r . n + invMass) and adds it to force2 / torque2, reports contacts faster
// than the car's car.ini damage speed (Car::damageSpeedMin, 0x1080; 1000 without a car) to Car::AddContact 0x459890 and keeps the
// strongest one (maxImpact / hitPos / hitImpulse / hitNormal); then Integrate 0x41c010 and contactCount = 0. Callers: Car::ApplyCarCollisions
// 0x458690 (this Car) and the tumbling prop (src/unk_40a640.cpp, no car). The first argument was read through the ImpStage view
// (`ImpStage* st = (ImpStage*)stage;`, st->speedThreshold, st->AddContact(&lp.x, &ln.x, spd)); it is the real Car now. Previous text of
// the retyped lines (`st` is `car` now): 3ac94a9.
// 2026-12-20 (iteration 279, 1 compile): behaviour fix: the impulse denominator's dot (r x n) I^-1 x r . n was re-associated by VC6 to
// (x + y) + z; the original adds (y + z) + x, as written: parentheses keep it. 1539 -> 1535 differing (1840 bytes), differing events 10 -> 4.
// 2026-12-22 (iteration 310): 1840 -> 1846 bytes (1861), 1535 -> 1390 differing (masked diff 136 -> 121). pos = Vec3(0, 0, 0),
// `continue` in loop 1, d -= position. Open: cnt / base registers (ebx / edi), loop 1's second pointer &c->v (orig eax = c+0x20), its
// accumulate arms (`fxch; fadd mem; fxch`), loop 2's edi = c+0x34. Previous lines: commit 5acfd786.
// 2026-12-22 (iteration 311): 1846 -> 1860 bytes (1861), raw insdiff -/+ 527 -> 190 lines, 56 with slots masked, x87check --sym --resolve --locals 2 -> 0
// differ; the positional byte count rises 1390 -> 1575 (code one byte short, frame slots below -0x6c still permuted). Previous lines: commit 80d23ce6. What did it: both
// loops walk `c = elems` with c++ against contactCount (no base / cnt locals: with them c is computed from base + i and the second pointer never
// forms); Dot by reference in loop 1; r, rn, av and d, lp declared before they are filled (EH markers are barriers), r2 before force2 += j, ln
// after lp; pen and spd as one negated expression (fewer references: inv shares the loop counter's slot as in the original); lp in one expression.
// Left: neg.y / neg.z add arms (traced in ours: neg is symbol 12 / 10, t 26 / 30; inferred: the original numbers neg above t); r2 must rank below rn / thresh / k (slot -0x90, ours -0x78); hitNormal / hitPos schedule.
// 2026-12-22 (iteration 312): 1860 -> 1861 bytes (size exact), 1575 -> 4 differing. Zero() by reference, `neg.x += t.x` arms, loop 2 steps c,
// r2 in its own scope (the asm use sets no longer count it twice), rows first in DotXYZ(), no ip / m pointers. Previous lines: commit 8b843699.
// Left: the torque2.x add loads [esi+0x208] first; the original loads the cross product's x first.
// After the merge with Collide's changes (same iteration) torque2.x matches and one product is left: ln.x loads the row first, the original c->n.x. Diagnosed with 1 to 16 assigned dummy
// variables at six places: the operand orders repeat every 8 symbols and no count gives torque2.x, ln.x, ln.y and ln.z together, so the spacing between the inlined calls differs. One rotate helper
// for lp / ln / hitImpulse (48 forms): pointer arguments 14 raw lines, others 30 and more, against 4 here; 313 pairs of declaration and spelling variants: none.
void CarBody::ResolveContacts(Car* car, void* unused)
{
    if (contactCount == 0) {
        return;
    }
    Vec3 pos, neg;
    Zero(pos); Zero(neg);
    float thresh;
    if (car != 0) thresh = car->damageSpeedMin; else thresh = 1000.0f;
    BodyElem* c = elems;
    for (unsigned i = 0; i < contactCount; i++, c++) {
        ScenePoint vv(c->v);
        float dot = Dot(vv, c->n);
        if ((BITS(dot) & 0x80000000) == 0) {
            c->active = 0;
            continue;
        }
        c->active = 1;
        ScenePoint t(c->n);
        t.x *= dot; t.y *= dot; t.z *= dot;
        c->v = vv;
        c->imp = t;
        if (Bits(t.x) & 0x80000000) neg.x += t.x; else pos.x += t.x;
        if (Bits(t.y) & 0x80000000) neg.y += t.y; else pos.y += t.y;
        if (Bits(t.z) & 0x80000000) neg.z += t.z; else pos.z += t.z;
    }
    if (BITS(pos.x) < Bits(0.001f)) pos.x = 0.001f;
    if (BITS(pos.y) < Bits(0.001f)) pos.y = 0.001f;
    if (BITS(pos.z) < Bits(0.001f)) pos.z = 0.001f;
    if (neg.x > DAT_004e1448) neg.x = -0.001f;
    if (neg.y > DAT_004e1448) neg.y = DAT_004e1448;
    if (neg.z > DAT_004e1448) neg.z = DAT_004e1448;
    neg.x = DAT_004e1348 / neg.x;
    neg.y = DAT_004e1348 / neg.y;
    neg.z = DAT_004e1348 / neg.z;
    pos.x = DAT_004e1348 / pos.x;
    pos.y = DAT_004e1348 / pos.y;
    pos.z = DAT_004e1348 / pos.z;

    unsigned k;
    for (k = 0, c = elems; k < contactCount; k++, c++) {
        if (c->active != 0) {
        Vec3 w(c->imp);
        float tx = w.x; if ((BITS(w.x) & 0x80000000) != 0) tx *= neg.x; else tx *= pos.x;
        float ty = w.y; if ((BITS(w.y) & 0x80000000) != 0) ty *= neg.y; else ty *= pos.y;
        float tz = w.z; if ((BITS(w.z) & 0x80000000) != 0) tz *= neg.z; else tz *= pos.z;
        w.x = tx * c->imp.x; w.y = ty * c->imp.y; w.z = tz * c->imp.z;
        float pen = -((w.y * c->n.y + w.x * c->n.x) + w.z * c->n.z);
        if (pen > DAT_004e134c) {
        Vec3 r, rn, av;
        r = c->pt;
        r -= centre;
        rn = CrossProduct(r, c->n);
        Xform(&av.x, &rn.x, inertia.m);
        CrossAsm(&rn.x, &av.x, &r.x);
        // 2026-12-20 (iteration 279): parentheses keep the original's (y + z) + x before + invMass (d8a61fb had none; VC6 re-associated the dot to (x + y) + z)
        float inv = DAT_004e1348 / ((rn.y * c->n.y + rn.z * c->n.z) + rn.x * c->n.x + invMass);
        float imp = inv * pen;
        float jj = imp + imp;
        ScenePoint j(c->n);
        j.x *= jj; j.y *= jj; j.z *= jj;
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


