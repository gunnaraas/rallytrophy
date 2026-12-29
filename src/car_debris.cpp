// The sparks of a car, class CarSparks (0x47b4c0-0x47c3cf, vtable 0x4e2260),
// embedded in a Car at +0x2488. Map: analysis/range-478870.md.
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

#include "float_to_int.h"

// FUNCTION: RALLYTROPHY 0x47b4c0
CarSparks::CarSparks()
{
    budget = 0.0f;
    SetBaked(1);
    ownBounds.flags |= 2;
}

// FUNCTION: RALLYTROPHY 0x47b530
// SYMBOL: ??_GCarSparks@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x47b550
CarSparks::~CarSparks()
{
}

// FUNCTION: RALLYTROPHY 0x47b560
// Ages, moves and recycles the particles under a gravity of 6.81 m/s2; keeps their bounding box. dt in seconds.
// The alpha falls evenly to 0 over the lifetime.
void CarSparks::Update(float dt)
{
    float g = dt * -6.81f;
    Particle* p = particles;
    particles = 0;
    if (p != 0) {
        ownBounds.min = p->position;
        ownBounds.max = p->position;
    } else {
        ownBounds.min.x = ownBounds.min.y = ownBounds.min.z = 0;
        ownBounds.max.x = ownBounds.max.y = ownBounds.max.z = 0;
    }
    while (p != 0) {
        Particle* next = p->next;
        if (FloatBelow(p->age, p->lifetime)) {
            ((BYTE*)&p->color)[3] = (BYTE)FloatToInt((1.0f - p->age / p->lifetime) * p->alphaScale * 255.0f);
            p->age = dt + p->age;
            p->position += p->velocity * dt;
            ownBounds.Extend(p->position);
            p->next = particles;
            particles = p;
            p->velocity.y += g;
        } else {
            p->next = g_particlePool.head;
            g_particlePool.head = p;
        }
        p = next;
    }
}

// In the original this is the constant of stage_sounds.cpp (0x4e13ec), not one of this file: rand() / (float)RAND_MAX (only a division is not folded with
// the factor behind it). In that form SpawnOne has the original's 500 bytes, but 20 of them differ (the schedule of the first sideways add), so the named
// constant stays: 4 bytes too many in .rdata.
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


// The camera's previous matrix as a SceneTransform: the constructor copies the rotation rows and w, Render sets the position
struct PreviousCameraMatrix : SceneTransform {
    PreviousCameraMatrix(const Camera* camera)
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


// FUNCTION: RALLYTROPHY 0x47b730
// Why it matches: the lens is constructor-built (EH state after the copy), and the loop reads the position through one reference.
// Draws every live particle as a streak: a quad stretched along its way relative to the camera in 0.03 s. With the camera's previous
// matrix that way is measured over the last frame, without it from the speed of the particle alone.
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
    // fakematch: 2026-12-28 (iteration 364): the second copy of the frame time; with `0.03f / scale` Render is 2106 bytes long instead of 2113 (the original keeps the divisor on
    // the x87 stack where the two arms join, and stores the scale in each arm).
    float frames;
    if (camera->hasPrevious) {
        PreviousCameraMatrix lens(camera);
        lens.position = camera->previousPosition;
        cam.SetInverseOf(lens);
        // chained x, z, y like the original (VC6 re-associates the one-line form)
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
        scale = camera->frameTime;
        frames = scale;
    } else {
        cam = *(const SceneTransform*)view;
        scale = 1.0f;
        frames = 1.0f;
    }
    float k = 0.03f / frames;
    int nearZ = *(int*)&camera->nearPlane;
    int farZ = *(int*)&camera->farPlane;
    for (; p; p = p->next) {
        const Vec3& pos = p->position;
        float depth = pos.z * view[10];
        depth += pos.y * view[6];
        depth += pos.x * view[2];
        depth += view[14];
        if (*(int*)&depth > nearZ && *(int*)&depth < farZ) {
            Vec3 w1, w2, pt;
            X87Xform((float*)&w1, (const float*)&p->position, view);
            pt = pos;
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
            pc = pos;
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
// Starts sparks at `pos` in the direction `d`: sets up two axes perpendicular to d and emits the first two particles. `scale` is the
// time in seconds by which a particle is set back on its way, `age` its age at the start.
// The components of d are cut to whole numbers before they are compared, so for a unit vector the helper axis is z unless one is +-1.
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
// Only that push is left: `a.x = a.x + b.x` per component gives the original's operand orders (`+=` does not), but 10 lines differ then.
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
// Emits one particle: a random direction around dir, plus 1 m/s upwards. `cost` is taken from the budget, which Emit
// sets to 0.1; nothing is emitted when it is used up.
// Lifetime store before Set(p->position, origin); the first sideways add goes through AddToViaLocals, the second
// is plain Vec3::operator+=.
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
