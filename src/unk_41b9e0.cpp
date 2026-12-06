// CarBody (Car+0x24 rigid body): lifecycle and integrator, 0x41b9e0-0x41c3?? Types: include/unk_41b9e0.h.
#include "unk_41b9e0.h"
#include "unk_402d70.h"

extern float DAT_004e1348;

// Compiler-generated $E initialiser and atexit registration of this global.
HashMap DAT_00508510;

// FUNCTION: RALLYTROPHY 0x41ba30
// SYMBOL: _$E14
void Anchor41ba30();

// FUNCTION: RALLYTROPHY 0x41ba40
// SYMBOL: _$E16
void Anchor41ba40();


// FUNCTION: RALLYTROPHY 0x41b9e0
void BodyAttachRef::Update()
{
    if (p != 0) {
        p->Update();
    }
}

static __forceinline void Z3(ScenePoint& v){ v.z = 0; v.y = 0; v.x = 0; }

// FUNCTION: RALLYTROPHY 0x41ba60
// 75/75 bytes, 6 differ: plane term p[1]*q[0] loads in the other fld/fmul order and the sign temp sits in the planes slot (esp+0xc) instead of esp+0x10; ~12 source shapes tried.
// Today: 24 operand-order/accumulate forms are all identical (6 bytes); a dummy `const float* r = p;` with `r[1] * q[0]` fixes the fmul order (2 bytes left, only the sign temp slot esp+0xc vs 0x10) but is a steering copy, not kept; decl-order/loop-form/planes++ variants leave the slot unchanged.
// Later 2026-12-03: ~30 more forms (float copies of p, sign copy locals, extra locals, planes/p reassigned): none fix the slot. The original's sign temp is p's dead arg slot (esp+0x10 after 2 pushes), ours reuses planes' slot (esp+0xc).
// Bit i is set when p lies on the negative side of plane i (6 planes of a,b,c,d).
// 2026-12-03 (late): advancing `planes` itself (planes++, planes += 4) instead of a q pointer fixes the fmul order: 6 -> 2.
// Left: the sign temp lands in planes' dead arg slot [esp+0xc]; the original uses p's [esp+0x10]. Tried d declared outside
// the loop, mask/bit order, countdown loop, `>> 31` / `(int) < 0` / byte sign tests: no slot change.
// 2026-12-04: EXACT. Indexing the planes as `planes + 4 * i` (no advancing pointer) gives the biased pointer, the p[1] fmul order and the sign temp in p's slot; `p[1] * pl[1]` operand order picks the fld order.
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
    d268 = 0;
    d240.x = 0;
    Z3(torque2);
    dt = 0;
    src14c.Init(&rot);
    FUN_0041c540();
    d23c = 0;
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

static __forceinline IV ScaledCopy(IV v, float k) { v.x *= k; v.y *= k; v.z *= k; return v; }

// NONMATCHING: RALLYTROPHY 0x41c010
// built 517 vs original 523 bytes (~420 differ; EBP frame and the Rot3 block match). Left: the original reads force/torque.x straight into st0
// and copies only y,z to stack temps with k=dt in a stack slot, and its zero stores sit after the angMom adds; ours keeps x in a temp and hoists the
// stores. Tried Scale/ScaleBy/by-value/AddScaled/pointer helper shapes.
// 2026-12-04 (rung 3): ~60 more forms (float x,y,z locals, t.y/t.z-only temps, k-first/by-value/reference helper params, ZA/ZB zero helpers, int-aliased k):
// none beat 422 without a DWORD alias on k (`*(DWORD*)&k = *(DWORD*)&dt` + t.y/t.z copies + zero-store helper + `m.x = t.x + m.x` gives 523 bytes, 352 differ, but is steering-only and not exact, so not kept). x*k always goes through a temp, never stays in st0.
// 2026-12-06 (rung 10): out-of-line Vec3::operator* (`linMom += force * dt`) 483 bytes, 482 differ: worse (it adds calls); reverted.
void CarBody::Integrate()
{
    *(IV*)&linMom += ScaledCopy(*(IV*)&force, dt);
    linMom += force2;
    *(IV*)&angMom += ScaledCopy(*(IV*)&torque, dt);
    angMom += torque2;
    force.x = 0; torque.x = 0; force2.x = 0; torque2.x = 0;
    force.y = 0; torque.y = 0; force2.y = 0; torque2.y = 0;
    force.z = 0; torque.z = 0; force2.z = 0; torque2.z = 0;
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

// FUNCTION: RALLYTROPHY 0x41bed0
void CarBody::FUN_0041bed0()
{
    // inertia = rot with rows scaled by the inverse scale, then multiplied by the rotation transpose
    inertia = rot;
    float sx = scaleInv.x;
    Mat4* mi = &inertia;
    mi->m[0] *= sx; mi->m[1] *= sx; mi->m[2] *= sx;
    float sy = scaleInv.y;
    inertia.m[4] *= sy; inertia.m[5] *= sy; inertia.m[6] *= sy;
    float sz = scaleInv.z;
    inertia.m[8] *= sz; inertia.m[9] *= sz; inertia.m[10] *= sz;
    Mat4 t;
    const float* r = rot.m;
    t.m[0] = r[0];  t.m[1] = r[4];  t.m[2] = r[8];  t.m[3] = r[3];
    t.m[4] = r[1];  t.m[5] = r[5];  t.m[6] = r[9];  t.m[7] = r[7];
    t.m[8] = r[2];  t.m[9] = r[6];  t.m[10] = r[10]; t.m[11] = r[11];
    t.m[12] = r[12]; t.m[13] = r[13]; t.m[14] = r[14]; t.m[15] = r[15];
    inertia.Mul(t);
}

// FUNCTION: RALLYTROPHY 0x41bd70
CarBody::~CarBody()
{
    delete attach;
    delete[] elems;
}


// FUNCTION: RALLYTROPHY 0x41bab0
// Matched 2026-11-16: zero-store groups live in inline free helpers (Z3), so they keep source position against the EH-state and vtable stores.


CarBody::CarBody(const CarBody* proto, float m, const DWORD* s, const DWORD* u)
{
    float inv = DAT_004e1348 / m;
    mass = m;
    Z3(vel);
    Z3(angVel);
    Z3(linMom);
    attach = 0;
    d230 = 0;
    Z3(angMom);
    invMass = inv;
    SetScale(*(DV3*)s);
    DWORD* pu = (DWORD*)&up;
    pu[0] = u[0];
    pu[1] = u[1];
    pu[2] = u[2];
    centre = pos + up.Rot(&rot);
    Z3(force);
    Z3(torque);
    Z3(force2);
    *(DWORD*)&dt = 0x3c23d70a;
    Z3(torque2);
    mesh.Insert(((CarBody*)proto)->mesh.At(0), 0.0f);
    CopyMeshTransform();
    src14c.Init(&rot);
    inertia.m[3] = 0; inertia.m[2] = 0; inertia.m[1] = 0;
    inertia.m[7] = 0; inertia.m[6] = 0; inertia.m[4] = 0;
    inertia.m[11] = 0; inertia.m[9] = 0; inertia.m[8] = 0;
    inertia.m[14] = 0; inertia.m[13] = 0; inertia.m[12] = 0;
    inertia.m[0] = inertia.m[5] = inertia.m[10] = inertia.m[15] = 1.0f;
    FUN_0041bed0();
    elems = new BodyElem[0x100];
    d24c = 0;
    d240.x = 0;
    d240.z = 0;
    d240.y = 0;
    d268 = 0;
    d23c = 0;
    id = -1;
}

// FUNCTION: RALLYTROPHY 0x41bd50
// SYMBOL: ??_GCarBody@@UAEPAXI@Z
// CarBody scalar deleting destructor
typedef void Generated_41bd50();
