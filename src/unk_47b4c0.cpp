// Ballistic car particle emitter CarEmitterC (0x47b4c0-0x47c3cf, vtable 0x4e2260),
// embedded in a Car at +0x2488. Map: analysis/range-478870.md.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_47b4c0.h"
#include "scene_object.h"
#include "x87_xform.h"
#include "x87_cross.h"
#include <math.h>
#include <stdlib.h>
extern float DAT_004e225c, DAT_004e1348, DAT_004e134c, DAT_004e13ec, DAT_004e1ec8, DAT_004e228c, DAT_004e1eb8, DAT_004e1eac;
extern "C" void fun_00478960();
extern "C" void fun_004c1998();
extern "C" void fun_0040b0c0();
#pragma comment(linker, "/alternatename:_fun_00478960=?Grow@ParticlePool@@QAEXXZ")
#pragma comment(linker, "/alternatename:_fun_004c1998=_rand")
#pragma comment(linker, "/alternatename:_fun_0040b0c0=??DVec3@@QBE?AV0@M@Z")

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// FUNCTION: RALLYTROPHY 0x47b4c0
CarEmitterC::CarEmitterC()
{
    budget = 0.0f;
    SetFlag04(1);
    boundsA.flags |= 2; // 2026-12-15 (iteration 237): SceneNode::boundsA.flags (Effect::flags 0xcc)
}

// FUNCTION: RALLYTROPHY 0x47b530
// SYMBOL: ??_GCarEmitterC@@UAEPAXI@Z
typedef void Generated_47b530();

// FUNCTION: RALLYTROPHY 0x47b550
CarEmitterC::~CarEmitterC()
{
}

// position += delta with the x87 operand order of the original (position loaded first).
static __forceinline void AddTo(Vec3& a, const Vec3& b)
{
    float x = a.x;
    a.x = x + b.x;
    a.y = a.y + b.y;
    a.z = a.z + b.z;
}

// FUNCTION: RALLYTROPHY 0x47b560
// original: FUN_0047b560
// Evidence: ev_27a2d8ad32636283d00b95ea2b308f322150e36a81c01426369e98981315993d
// Ages, moves and recycles the particles under gravity; keeps their bounding box.
void CarEmitterC::Update(float dt)
{
    float g = dt * -6.81f;
    Particle* p = particles;
    particles = 0;
    if (p != 0) {
        // 2026-12-15 (iteration 237): boundsA.a / .b are the particle box (Effect::boxMin / boxMax with the SceneNode base)
        boundsA.a.x = p->position.x;
        boundsA.a.y = p->position.y;
        boundsA.a.z = p->position.z;
        boundsA.b.x = p->position.x;
        boundsA.b.y = p->position.y;
        boundsA.b.z = p->position.z;
    } else {
        boundsA.a.x = boundsA.a.y = boundsA.a.z = 0;
        boundsA.b.x = boundsA.b.y = boundsA.b.z = 0;
    }
    while (p != 0) {
        Particle* next = p->next;
        if (*(int*)&p->age < *(int*)&p->lifetime) {
            ((BYTE*)&p->color)[3] = (BYTE)FloatToInt((1.0f - p->age / p->lifetime) * p->alphaScale * 255.0f);
            p->age = dt + p->age;
            AddTo(p->position, p->velocity * dt);
            if (p->position.x > boundsA.b.x) {
                boundsA.b.x = p->position.x;
            } else if (p->position.x < boundsA.a.x) {
                boundsA.a.x = p->position.x;
            }
            if (p->position.y > boundsA.b.y) {
                boundsA.b.y = p->position.y;
            } else if (p->position.y < boundsA.a.y) {
                boundsA.a.y = p->position.y;
            }
            if (p->position.z > boundsA.b.z) {
                boundsA.b.z = p->position.z;
            } else if (p->position.z < boundsA.a.z) {
                boundsA.a.z = p->position.z;
            }
            p->next = particles;
            particles = p;
            p->velocity.y = g + p->velocity.y;
        } else {
            p->next = DAT_0056ae90.head;
            DAT_0056ae90.head = p;
        }
        p = next;
    }
}

static const float kInv32767 = 1.0f / 32767.0f;

// Component-wise copy (the original's three load/store pairs).
inline void Set(Vec3& a, const Vec3& b)
{
    a.x = b.x;
    a.y = b.y;
    a.z = b.z;
}

// Cross product r = a x b as a hand-written x87 block (the original's inline assembler).
#define CROSS_ASM(A, B, R) \
    __asm mov ecx, A \
    __asm mov edx, B \
    __asm mov eax, R \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx] \
    __asm fxch st(2) \
    __asm fsubp st(5), st \
    __asm fsubp st(3), st \
    __asm fsubp st(1), st \
    __asm fxch st(2) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+4] \
    __asm fstp dword ptr [eax+8]

extern float DAT_00561bb8[]; // sprite atlas tables
extern float DAT_00561d78[];

// The camera lens as a matrix: the constructor copies the rotation rows and w, SetPos the position
// (built by a constructor, so the EH state store follows the copy as in the original).
struct LensMat : SceneTransform {
    __forceinline LensMat(const Camera* camera)
    {
        m[0] = camera->previous.m[0];
        m[1] = camera->previous.m[1];
        m[2] = camera->previous.m[2];
        m[3] = camera->previous.m[3];
        m[4] = camera->previous.m[4];
        m[5] = camera->previous.m[5];
        m[6] = camera->previous.m[6];
        m[7] = camera->previous.m[7];
        m[8] = camera->previous.m[8];
        m[9] = camera->previous.m[9];
        m[10] = camera->previous.m[10];
        m[11] = camera->previous.m[11];
        m[15] = camera->previous.m[15];
    }
    __forceinline void SetPos(const float* p)
    {
        m[12] = p[0];
        m[13] = p[1];
        m[14] = p[2];
    }
};

// fakematch: helper so the lens scale stays on the x87 stack across the ?: arms
static __forceinline float LensView(const Camera* camera, SceneTransform& cam)
{
    LensMat lens(camera);
    lens.SetPos(&camera->previousPosition.x);
    cam.SetInverseOf(lens);
    // chained x, z, y like the original (VC6 re-associates the one-line form)
    const float (&L)[16] = lens.m; // fakematch: alias ranks the translation loads first (x87 operand order)
    float t0 = L[12] * L[0];
    t0 += L[14] * L[2];
    t0 += L[13] * L[1];
    cam.m[12] = -t0;
    float t1 = L[4]; // fakematch: split product keeps m4 before m12
    t1 *= L[12];
    t1 += L[14] * L[6];
    t1 += L[13] * L[5];
    cam.m[13] = -t1;
    float t2 = L[8]; // fakematch: split product keeps m8 before m12
    t2 *= L[12];
    t2 += L[14] * L[10];
    t2 += L[13] * L[9];
    cam.m[14] = -t2;
    return camera->frameTime;
}

// FUNCTION: RALLYTROPHY 0x47b730
// Why it matches: the lens is constructor-built (EH state after the copy); the rest is fakematch steering of VC6 operand ranks.
// Draws every live particle as a streak (a quad stretched along its screen-space velocity).
// History: analysis/history/unk_47b4c0.md
void CarEmitterC::Render(RenderDevice* device, Camera* camera)
{
    if (texture == 0 || particles == 0) {
        return;
    }
    Particle* p = particles;
    EffectVertex v[4];
    Vec3* right = &camera->Right();
    Vec3* up = &camera->Up();
    v[0].u = v[3].u = DAT_00561d78[0] + DAT_00561bb8[0];
    v[0].normal.x = 0;
    v[0].normal.y = 0;
    v[0].normal.z = 0;
    v[1].normal.x = 0;
    v[1].normal.y = 0;
    v[1].normal.z = 0;
    v[2].normal.x = 0;
    v[2].normal.y = 0;
    v[2].normal.z = 0;
    v[3].normal.x = 0;
    v[3].normal.y = 0;
    v[3].normal.z = 0;
    v[0].v = v[1].v = DAT_00561d78[1] + DAT_00561bb8[1];
    v[1].u = v[2].u = v[3].u + DAT_004e225c;
    v[2].v = v[3].v = v[1].v + DAT_004e225c;
    const float* view = (const float*)device->GetViewMatrix();
    const float* viewB = device->GetMatrixB();
    SceneTransform cam;
    float scale;
#if 0 // 2026-12-15 (iteration 233): ViewMat is SceneTransform
    float k = 0.03f / (camera->hasLens ? (scale = LensView(camera, cam)) : (cam = *(const ViewMat*)view, scale = 1.0f)); // fakematch: scale assigned inside ?: arms
#endif
#if 0 // 2026-12-15 (iteration 236): the camera class names hasLens hasPrevious (include/view_object.h)
    float k = 0.03f / (camera->hasLens ? (scale = LensView(camera, cam)) : (cam = *(const SceneTransform*)view, scale = 1.0f)); // fakematch: scale assigned inside ?: arms
#endif
    float k = 0.03f / (camera->hasPrevious ? (scale = LensView(camera, cam)) : (cam = *(const SceneTransform*)view, scale = 1.0f)); // fakematch: scale assigned inside ?: arms
    int nearZ = *(int*)&camera->nearPlane;
    int farZ = *(int*)&camera->farPlane;
    for (; p; p = p->next) {
        float depth = p->position.z * view[10];
        depth = p->position.y * view[6] + depth;
        depth = view[2] * p->position.x + depth;
        depth += view[14];
        if (*(int*)&depth > nearZ && *(int*)&depth < farZ) {
            const ScenePoint* pos = (const ScenePoint*)&p->position; // fakematch: ScenePoint view of the position, so pc is copied with operator=
            ScenePoint w1, w2, pt;
            X87Xform((float*)&w1, (const float*)&p->position, view);
            pt.x = pos->x;
            pt.y = pos->y;
            pt.z = pos->z;
            pt -= (*(const ScenePoint*)&p->velocity) * scale;
            X87Xform((float*)&w2, (const float*)&pt, (const float*)&cam);
            float dx = (w1.x - w2.x) * k;
            float dy = (w1.y - w2.y) * k;
            float dz = (w1.z - w2.z) * k;
            w2.x = w1.x - dx;
            w2.y = w1.y - dy;
            w2.z = w1.z - dz;
            ScenePoint ra, rb;
            float len2 = dy * dy + dx * dx;
            if (len2 < 0.0001f) {
                ra.x = right->x;
                ra.y = right->y;
                ra.z = right->z;
                rb.x = up->x;
                rb.y = up->y;
                rb.z = up->z;
            } else {
                float inv = 1.0f / (float)sqrt(len2);
                float nx = inv * dx;
                float ny = inv * dy;
                ra = (*(const ScenePoint*)right) * nx;
                ra += (*(const ScenePoint*)up) * ny;
                X87Cross((float*)&rb, (const float*)&camera->Forward(), (const float*)&ra);
            }
            ScenePoint pc, q;
            pc = *pos;
            X87Xform((float*)&q, (const float*)&w2, viewB);
            float size = p->size;
            ScenePoint t1 = rb * size;
            ScenePoint t2 = ra * size;
            ScenePoint e, f;
            e.x = t2.x + t1.x;
            e.y = t2.y + t1.y;
            e.z = t2.z + t1.z;
            f.x = t2.x - t1.x;
            f.y = t2.y - t1.y;
            f.z = t2.z - t1.z;
            v[0].position.x = q.x - e.x;
            v[0].position.y = q.y - e.y;
            v[0].position.z = q.z - e.z;
            v[1].position.x = q.x - f.x;
            v[1].position.y = q.y - f.y;
            v[1].position.z = q.z - f.z;
            v[2].position.x = e.x; // fakematch: accumulated x sums load e.x / f.x first
            v[2].position.x += pc.x;
            v[2].position.y = e.y + pc.y;
            v[2].position.z = e.z + pc.z;
            v[3].position.x = f.x;
            v[3].position.x += pc.x;
            v[3].position.y = f.y + pc.y;
            v[3].position.z = f.z + pc.z;
            v[0].color = p->color;
            v[1].color = p->color;
            ((BYTE*)&v[0].color)[3] = ((BYTE*)&p->color)[3] >> 1;
            ((BYTE*)&v[1].color)[3] = ((BYTE*)&p->color)[3] >> 1;
            v[2].color = p->color;
            v[3].color = p->color;
            device->DrawQuad(v, texture, depth);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x47bf80
// original: FUN_0047bf80
// Evidence: ev_6cd376f8f02dfcb4c7be8fbd57457638b3627275747285be1ae683443bd1619c
// Sets up the emission frame (two axes perpendicular to dir) and emits the first two particles.
void CarEmitterC::Emit(const Vec3* pos, const Vec3* d, float scale, float age)
{
    // The integer is dead before the cross products reuse this destination slot.
    union { float* pointer; int integer; } scratch;
    const float* pa;
    int ax = (int)fabs(d->x);
    scratch.integer = (int)fabs(d->y);
    int az = (int)fabs(d->z);
    int index;
    if (ax < scratch.integer) {
        index = ax < az ? 0 : 2;
    } else {
        index = scratch.integer >= az ? 2 : 1;
    }
    Vec3 axis;
    axis.x = axis.y = axis.z = 0;
    switch (index) {
    case 0:
        axis.x = 1.0f;
        break;
    case 1:
        axis.y = 1.0f;
        break;
    case 2:
        axis.z = 1.0f;
        break;
    }
    Vec3 u;
    pa = (const float*)&axis;
    scratch.pointer = (float*)&u;
    CROSS_ASM(pa, d, scratch.pointer);
    float inv = 1.0f / u.Length();
    u.x = u.x * inv;
    u.y = u.y * inv;
    u.z = u.z * inv;
    scratch.pointer = (float*)&u;
    pa = (const float*)&axis;
    CROSS_ASM(scratch.pointer, d, pa);
    Set(origin, *pos);
    Set(axisA, axis);
    Set(axisB, u);
    Set(dir, *d);
    budget = 0.1f;
    SpawnOne(0.0f, scale, age);
    SpawnOne(0.0f, scale, age);
}

// fakematch: the first sideways term is added through local copies of each component; the extra
// scheduled-then-removed copies place the next call's argument push where the original has it.
static __forceinline void AddToViaLocals(Vec3& a, const Vec3& b)
{
    float x = a.x;
    x += b.x;
    a.x = x;
    float y = b.y;
    float ay = a.y;
    y += ay;
    a.y = y;
    float z = b.z;
    float az = a.z;
    z += az;
    a.z = z;
}

// FUNCTION: RALLYTROPHY 0x47c1a0
// Emits one particle: a random direction in a cone around dir, widened sideways along axisA/axisB.
// Lifetime store before Set(p->position, origin); the first sideways add goes through AddToViaLocals, the second
// is plain Vec3::operator+=.
// History: analysis/history/unk_47b4c0.md
void CarEmitterC::SpawnOne(float cost, float scale, float age)
{
    if (!(budget > 0.0f)) {
        return;
    }
    budget -= cost;
    if (!DAT_0056ae90.head) {
        DAT_0056ae90.Grow();
    }
    Particle* p = DAT_0056ae90.head;
    DAT_0056ae90.head = p->next;
    p->age = age;
    p->lifetime = 1.0f;
    Set(p->position, origin);
    p->size = 0.015f;
    p->gravity = -6.81f;
    p->alphaScale = 1.0f;
    p->frame = 0;
    p->color = 0xffffffff;
    p->rotation = 0.0f;
    p->spin = 0.0f;
    float azimuth = rand() * kInv32767 * 6.2831855f;
    float tilt = rand() * kInv32767 * 0.7853982f;
    Set(p->velocity, dir * ((float)cos(tilt) * (rand() * kInv32767) * 2.5f));
    float s = (float)sin(tilt);
    AddToViaLocals(p->velocity, axisA * ((float)cos(azimuth) * s * 1.8f));
    p->velocity += axisB * ((float)sin(azimuth) * s * 1.8f);
    p->velocity.y += 1.0f;
    p->position -= p->velocity * scale;
    p->next = particles;
    particles = p;
}

// FUNCTION: RALLYTROPHY 0x47c3a0
// SYMBOL: _$E23
typedef void Generated_47c3a0();

// FUNCTION: RALLYTROPHY 0x47c3c0
// SYMBOL: _$E22
typedef void Generated_47c3c0();
