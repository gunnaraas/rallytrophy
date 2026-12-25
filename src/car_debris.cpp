// Ballistic car particle emitter CarEmitterC (0x47b4c0-0x47c3cf, vtable 0x4e2260),
// embedded in a Car at +0x2488. Map: analysis/range-478870.md.
// Formerly src/unk_47b4c0.cpp.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "effect_tables.h"           // EffectTables
#include "car_debris.h"
#include "scene_object.h"
#include "x87_xform.h"
#include "x87_cross.h"
#include <math.h>
#include <stdlib.h>
static const float kSpriteCell = 0.03125f;   // 0x004e225c
// 2026-12-24 (iteration 342): the fun_00... declarations (and their linker aliases) that nothing used are gone. Previous lines: commit 1c250117.

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// FUNCTION: RALLYTROPHY 0x47b4c0
CarSparks::CarSparks()
{
    budget = 0.0f;
    SetBaked(1);
    ownBounds.flags |= 2; // 2026-12-15 (iteration 237): SceneNode::boundsA.flags (Effect::flags 0xcc)
}

// FUNCTION: RALLYTROPHY 0x47b530
// SYMBOL: ??_GCarSparks@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x47b550
CarSparks::~CarSparks()
{
}

// position += delta with the x87 operand order of the original (position loaded first).
// fakematch: 2026-12-25 (iteration 363, untagged until now): Vec3::operator+= with the operands swapped; with += or `a.x = a.x + b.x` 4 bytes of Update differ.
static inline void AddTo(Vec3& a, const Vec3& b)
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
void CarSparks::Update(float dt)
{
    float g = dt * -6.81f;
    Particle* p = particles;
    particles = 0;
    if (p != 0) {
        // 2026-12-15 (iteration 237): boundsA.a / .b are the particle box (Effect::boxMin / boxMax with the SceneNode base)
        ownBounds.min = p->position;
        ownBounds.max = p->position;
    } else {
        ownBounds.min.x = ownBounds.min.y = ownBounds.min.z = 0;
        ownBounds.max.x = ownBounds.max.y = ownBounds.max.z = 0;
    }
    while (p != 0) {
        Particle* next = p->next;
        if (*(int*)&p->age < *(int*)&p->lifetime) {
            ((BYTE*)&p->color)[3] = (BYTE)FloatToInt((1.0f - p->age / p->lifetime) * p->alphaScale * 255.0f);
            p->age = dt + p->age;
            AddTo(p->position, p->velocity * dt);
            if (p->position.x > ownBounds.max.x) {
                ownBounds.max.x = p->position.x;
            } else if (p->position.x < ownBounds.min.x) {
                ownBounds.min.x = p->position.x;
            }
            if (p->position.y > ownBounds.max.y) {
                ownBounds.max.y = p->position.y;
            } else if (p->position.y < ownBounds.min.y) {
                ownBounds.min.y = p->position.y;
            }
            if (p->position.z > ownBounds.max.z) {
                ownBounds.max.z = p->position.z;
            } else if (p->position.z < ownBounds.min.z) {
                ownBounds.min.z = p->position.z;
            }
            p->next = particles;
            particles = p;
            p->velocity.y = g + p->velocity.y;
        } else {
            p->next = g_particlePool.head;
            g_particlePool.head = p;
        }
        p = next;
    }
}

// 2026-12-24 (iteration 348): in the original this is no constant of this file but the one of stage_sounds.cpp (0x4e13ec), so rand() / (float)RAND_MAX:
// only a division is not folded with the factor behind it. In that form SpawnOne has the original's 500 bytes, but 20 of them differ (the schedule of
// the first sideways add), so the named constant stays for now: 4 bytes too many in .rdata.
static const float kInv32767 = 1.0f / 32767.0f;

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


// The camera lens as a matrix: the constructor copies the rotation rows and w, SetPos the position
// (built by a constructor, so the EH state store follows the copy as in the original).
struct PreviousCameraMatrix : SceneTransform {
    // fakematch: 2026-12-25 (iteration 363, untagged until now): __forceinline: without it Render is 1973 bytes long instead of 2113.
    __forceinline PreviousCameraMatrix(const Camera* camera)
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
};

// fakematch: helper so the lens scale stays on the x87 stack across the ?: arms
// fakematch: 2026-12-25 (iteration 363, untagged until now): its __forceinline; without it Render is 2095 bytes long instead of 2113.
static __forceinline float PreviousCameraView(const Camera* camera, SceneTransform& cam)
{
    PreviousCameraMatrix lens(camera);
    lens.position = camera->previousPosition;
    cam.SetInverseOf(lens);
    // chained x, z, y like the original (VC6 re-associates the one-line form)
    // 2026-12-24 (iteration 344): the products are plain since the position is assigned as a vector; two split products and an array reference (all tagged) are gone. Previous lines: commit fe3d8011.
    const float* L = lens.m;
    float t0 = L[12] * L[0];
    t0 += L[14] * L[2];
    t0 += L[13] * L[1];
    cam.m[12] = -t0;
    float t1 = L[12] * L[4];
    t1 += L[14] * L[6];
    t1 += L[13] * L[5];
    cam.m[13] = -t1;
    float t2 = L[12] * L[8];
    t2 += L[14] * L[10];
    t2 += L[13] * L[9];
    cam.m[14] = -t2;
    return camera->frameTime;
}

// FUNCTION: RALLYTROPHY 0x47b730
// Why it matches: the lens is constructor-built (EH state after the copy); the rest is fakematch steering of VC6 operand ranks.
// Draws every live particle as a streak (a quad stretched along its screen-space velocity).
// History: analysis/history/car_debris.md
void CarSparks::Render(RenderDevice* device, Camera* camera)
{
    if (texture == 0 || particles == 0) {
        return;
    }
    Particle* p = particles;
    SceneVertex v[4];
    Vec3* right = &camera->Right();
    Vec3* up = &camera->Up();
    v[0].u = v[3].u = EffectTables::uv8x8[24].x + EffectTables::uv4x4b[0].x;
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
    v[0].v = v[1].v = EffectTables::uv8x8[24].y + EffectTables::uv4x4b[0].y;
    v[1].u = v[2].u = v[3].u + kSpriteCell;
    v[2].v = v[3].v = v[1].v + kSpriteCell;
    const float* view = (const float*)device->GetViewMatrix();
    const float* viewB = device->GetCameraToWorldMatrix();
    SceneTransform cam;
    float scale;
#if 0 // 2026-12-15 (iteration 233): ViewMat is SceneTransform
    float k = 0.03f / (camera->hasLens ? (scale = LensView(camera, cam)) : (cam = *(const ViewMat*)view, scale = 1.0f));
#endif
#if 0 // 2026-12-15 (iteration 236): the camera class names hasLens hasPrevious (include/view_object.h)
    float k = 0.03f / (camera->hasLens ? (scale = LensView(camera, cam)) : (cam = *(const SceneTransform*)view, scale = 1.0f));
#endif
    float k = 0.03f / (camera->hasPrevious ? (scale = PreviousCameraView(camera, cam)) : (cam = *(const SceneTransform*)view, scale = 1.0f)); // fakematch: scale assigned inside ?: arms
    int nearZ = *(int*)&camera->nearPlane;
    int farZ = *(int*)&camera->farPlane;
    for (; p; p = p->next) {
        float depth = p->position.z * view[10];
        depth = p->position.y * view[6] + depth;
        depth = view[2] * p->position.x + depth;
        depth += view[14];
        if (*(int*)&depth > nearZ && *(int*)&depth < farZ) {
            // 2026-12-24 (iteration 337): the position is read as the Vec3 it is, the corners are whole-vector sums: exact only together (two fakematches resolved). Previous lines: commit f36ec135.
            Vec3 w1, w2, pt;
            X87Xform((float*)&w1, (const float*)&p->position, view);
            pt = p->position;
            pt -= p->velocity * scale;
            X87Xform((float*)&w2, (const float*)&pt, (const float*)&cam);
            float dx = (w1.x - w2.x) * k;
            float dy = (w1.y - w2.y) * k;
            float dz = (w1.z - w2.z) * k;
            w2.x = w1.x - dx;
            w2.y = w1.y - dy;
            w2.z = w1.z - dz;
            Vec3 ra, rb;
            float len2 = dy * dy + dx * dx;
            if (len2 < 0.0001f) {
                ra = *right;
                rb = *up;
            } else {
                float inv = 1.0f / (float)sqrt(len2);
                float nx = inv * dx;
                float ny = inv * dy;
                ra = *right * nx;
                ra += *up * ny;
                X87Cross((float*)&rb, (const float*)&camera->Forward(), (const float*)&ra);
            }
            Vec3 pc, q;
            pc = p->position;
            X87Xform((float*)&q, (const float*)&w2, viewB);
            float size = p->size;
            Vec3 t1 = rb * size;
            Vec3 t2 = ra * size;
            Vec3 e, f;
            e = t2;
            e += t1;
            f = t2;
            f -= t1;
            v[0].position = q;
            v[0].position -= e;
            v[1].position = q;
            v[1].position -= f;
            v[2].position = e;
            v[2].position += pc;
            v[3].position = f;
            v[3].position += pc;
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
void CarSparks::Emit(const Vec3* pos, const Vec3* d, float scale, float age)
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
    u *= inv;
    scratch.pointer = (float*)&u;
    pa = (const float*)&axis;
    CROSS_ASM(scratch.pointer, d, pa);
    origin = *pos;
    axisA = axis;
    axisB = u;
    dir = *d;
    budget = 0.1f;
    SpawnOne(0.0f, scale, age);
    SpawnOne(0.0f, scale, age);
}

// fakematch: the first sideways term is added through local copies of each component; the extra
// scheduled-then-removed copies place the next call's argument push where the original has it.
// 2026-12-25 (iteration 361): only that push is left. `a.x = a.x + b.x` per component gives the original's operand orders (`+=` does not), 10 lines differ then.
static inline void AddToViaLocals(Vec3& a, const Vec3& b)
{
    float x = a.x;
    x += b.x;
    a.x = x;
    float y = b.y;
    float ay = a.y;
    y += ay;
    a.y = y;
    float z = b.z;
    z += a.z;
    a.z = z;
}

// FUNCTION: RALLYTROPHY 0x47c1a0
// Emits one particle: a random direction in a cone around dir, widened sideways along axisA/axisB.
// Lifetime store before Set(p->position, origin); the first sideways add goes through AddToViaLocals, the second
// is plain Vec3::operator+=.
// 2026-12-25 (iteration 361): the vectors are assigned whole (was a helper Set) and the sine is written in both terms (was a local). Previous lines: commit a957b479.
// History: analysis/history/car_debris.md
void CarSparks::SpawnOne(float cost, float scale, float age)
{
    if (!(budget > 0.0f)) {
        return;
    }
    budget -= cost;
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    g_particlePool.head = p->next;
    p->age = age;
    p->lifetime = 1.0f;
    p->position = origin;
    p->size = 0.015f;
    p->gravity = -6.81f;
    p->alphaScale = 1.0f;
    p->frame = 0;
    p->color = 0xffffffff;
    p->rotation = 0.0f;
    p->spin = 0.0f;
    float azimuth = rand() * kInv32767 * 6.2831855f;
    float tilt = rand() * kInv32767 * 0.7853982f;
    p->velocity = dir * ((float)cos(tilt) * (rand() * kInv32767) * 2.5f);
    AddToViaLocals(p->velocity, axisA * ((float)cos(azimuth) * (float)sin(tilt) * 1.8f));
    p->velocity += axisB * ((float)sin(azimuth) * (float)sin(tilt) * 1.8f);
    p->velocity.y += 1.0f;
    p->position -= p->velocity * scale;
    p->next = particles;
    particles = p;
}

// FUNCTION: RALLYTROPHY 0x47c3a0
// SYMBOL: _$E29

// FUNCTION: RALLYTROPHY 0x47c3c0
// SYMBOL: _$E28
