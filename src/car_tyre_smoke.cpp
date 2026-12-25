// Car wheel/slide emitter CarEmitterB (0x479170-0x47b48f, vtable 0x4e2204). Map:
// Formerly src/unk_479170.cpp.
// analysis/range-478870.md section 2.3.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "effect_tables.h"           // EffectTables
#include "wheel.h"           // 2026-12-20 (iteration 280): Wheel (the spawners' s_wheel)
#include "car_tyre_smoke.h"
#include <math.h>
#include <stdlib.h>

// Statics set by Spawn and read by the spawn cores.
#if 0 // 2026-12-20 (iteration 280): the Wheel (position 0x14, slipA / slipB 0x288 / 0x28c, tireRadius 0x264; EmitEffects passes the Car's wheel)
      // and the CarBody (position 0x14, local 0x20, vel 0x1cc, PointVel 0x4204f0). Old lines:
static ParticleCar* s_car;   // 0x563f40
static ParticleBody* s_body; // 0x563f3c
#endif
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
static int s_tablesReady;  // 0x563f44


// Per sprite row 0x11..0x15: velocity damping base per second, fade-in fraction.
static const float DAMP_BASE[5] = { 0.5f, 0.5f, 0.35f, 0.5f, 0.3f }; // 0x4e2150
static const float FADE_AT[5] = { 0.1f, 0.1f, 0.1f, 0.1f, 0.25f };    // 0x4e2164
extern const float g_particleCellSizes[5] = {0.0625f, 0.0625f, 0.125f, 0.0625f, 0.125f};  // 0x4e2178: quad width per sprite row 0x11..0x15

static Wheel* s_wheel;   // 0x563f40
static CarBody* s_body; // 0x563f3c
static float s_fadeIn[5];  // 0x563f28: 1 / FADE_AT
static float s_fadeOut[5]; // 0x563f14: 1 / (1 - FADE_AT)

// FUNCTION: RALLYTROPHY 0x479170
TyreSmoke::TyreSmoke()
{
    SetBaked(1);
    ownBounds.flags |= 2; // 2026-12-15 (iteration 237): SceneNode::boundsA.flags (Effect::flags 0xcc)
    if (!s_tablesReady) {
        s_tablesReady = 1;
        for (int i = 0; i < 5; i++) {
            s_fadeIn[i] = 1.0f / FADE_AT[i];
            s_fadeOut[i] = 1.0f / (1.0f - FADE_AT[i]);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x479220
// SYMBOL: ??_GTyreSmoke@@UAEPAXI@Z
// CarEmitterB scalar deleting destructor

// FUNCTION: RALLYTROPHY 0x479240
TyreSmoke::~TyreSmoke()
{
}

// FUNCTION: RALLYTROPHY 0x479250
// Exact 564-byte match; target evidence: ev_800fbf6b258e5b69ddabeac3f9e79bd350789cf724f68c1239eec27da32c2333.
// Ages, moves, damps and fades the particles; keeps their bounding box.
void TyreSmoke::Update(float dt)
{
    float damp[5];
    for (int i = 0; i < 5; i++) {
        damp[i] = (float)pow(DAMP_BASE[i], dt);
    }
    Particle* p = particles;
    particles = 0;
    if (p != 0) {
        // 2026-12-15 (iteration 237): boundsA.a / .b are the particle box (Effect::boxMin / boxMax with the SceneNode base)
        ownBounds.min.x = p->position.x;
        ownBounds.min.y = p->position.y;
        ownBounds.min.z = p->position.z;
        ownBounds.max.x = p->position.x;
        ownBounds.max.y = p->position.y;
        ownBounds.max.z = p->position.z;
    } else {
        ownBounds.min.x = ownBounds.min.y = ownBounds.min.z = 0;
        ownBounds.max.x = ownBounds.max.y = ownBounds.max.z = 0;
    }
    while (p != 0) {
        Particle* next = p->next;
        if (FloatBelow(p->age, p->lifetime)) {
            Vec3* vel = &p->velocity;
            p->position += *vel * dt;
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
            int row = (p->frame >> 4) - 0x11;
            float d = damp[row];
            vel->x = d * vel->x;
            vel->y = d * vel->y;
            vel->z = d * vel->z;
            p->rotation = dt * p->spin + p->rotation;
            p->size = dt * p->gravity + p->size;
            float ratio = p->age / p->lifetime;
            float alpha;
            if (ratio < FADE_AT[row]) {
                alpha = s_fadeIn[row] * p->alphaScale * ratio;
            } else {
                alpha = (1.0f - ratio) * s_fadeOut[row] * p->alphaScale;
            }
            ((BYTE*)&p->color)[3] = (BYTE)FloatToInt(alpha * 255.0f);
            p->next = particles;
            particles = p;
            p->age += dt + dt;
        } else {
            p->next = g_particlePool.head;
            g_particlePool.head = p;
        }
        p = next;
    }
}

#if 0 // 2026-12-20 (iteration 280): the fourth argument is the wheel (Car::EmitEffects passes the Car's wheel). Old lines:
float CarEmitterB::Spawn(int type, float scale, float age, Car* car, CarBody* body)
{
    s_car = (ParticleCar*)car;
    s_body = (ParticleBody*)body;
#endif
// FUNCTION: RALLYTROPHY 0x479490
// Emits particles of the given kind (0..4); returns the emission ratio of the core.
float TyreSmoke::Spawn(int type, float scale, float age, Wheel* wheel, CarBody* body)
{
    s_wheel = wheel;
    s_body = body;
    switch (type) {
    case 0:
        return SpawnCore1(scale, age);
    case 1:
        return SpawnCore2(scale, age);
    case 2:
        return SpawnCore3(scale, age);
    case 3:
        return SpawnCore4(scale, age);
    case 4:
        return SpawnCore5(scale, age);
    }
    return 0.0f;
}

// FUNCTION: RALLYTROPHY 0x479530
// Evidence: ev_5b4d48f9ab52efad57ec064c262bdb82f9becfd1de97d3481bb7a5c1be9901b1
// Separate size locals for the sine products preserve the original x87 operand order.
// Draws every visible live particle as a rotated camera-facing quad.
void TyreSmoke::Render(RenderDevice* device, Camera* camera)
{
    if (particles == 0 || texture == 0) {
        return;
    }
    SceneVertex v[4];
    Vec3* right = &camera->Right();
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
    v[0].u2 = v[0].v2 = 0;
    v[1].u2 = v[1].v2 = 0;
    v[2].u2 = v[2].v2 = 0;
    v[3].u2 = v[3].v2 = 0;
    Vec3* up = &camera->Up();
    const float* m = device->GetViewMatrix();
    int nearZ = *(int*)&camera->nearPlane;
    int farZ = *(int*)&camera->farPlane;
    for (Particle* p = particles; p; p = p->next) {
        if (((BYTE*)&p->color)[3] == 0) {
            continue;
        }
        float depth = ((m[10] * p->position.z) + (m[6] * p->position.y)) + (m[2] * p->position.x) + m[14];
        if (*(int*)&depth > nearZ && *(int*)&depth < farZ) {
            Vec3 a, b;
            int idx = FloatToInt(p->rotation) & 0x3ff;
            a = *right * (p->size * EffectTables::sinCos[idx].x);
            float sineSizeA = p->size;
            a += *up * (sineSizeA * EffectTables::sinCos[idx].y);
            float sineSizeB = p->size;
            b = *right * -(sineSizeB * EffectTables::sinCos[idx].y);
            b += *up * (p->size * EffectTables::sinCos[idx].x);
            Vec3 c, d;
            c.x = a.x + b.x;
            c.y = a.y + b.y;
            c.z = a.z + b.z;
            d.x = a.x - b.x;
            d.y = a.y - b.y;
            d.z = a.z - b.z;
            v[0].position.x = p->position.x;
            v[0].position.y = p->position.y;
            v[0].position.z = p->position.z;
            v[0].position -= d;
            v[1].position.x = p->position.x;
            v[1].position.y = p->position.y;
            v[1].position.z = p->position.z;
            v[1].position += c;
            v[2].position.x = p->position.x;
            v[2].position.y = p->position.y;
            v[2].position.z = p->position.z;
            v[2].position += d;
            v[3].position.x = p->position.x;
            v[3].position.y = p->position.y;
            v[3].position.z = p->position.z;
            v[3].position -= c;
            v[0].color = p->color;
            v[1].color = p->color;
            v[2].color = p->color;
            v[3].color = p->color;
            int col = p->frame & 3;
            int row = p->frame >> 4;
            if (row == 0x13 || row == 0x15) {
                v[0].u = v[3].u = EffectTables::uv4x4a[13].x + EffectTables::uv2x2b[col].x;
                v[0].v = v[1].v = EffectTables::uv4x4a[13].y + EffectTables::uv2x2b[col].y;
            } else {
                v[0].u = v[3].u = EffectTables::uv2x2a[col].x + EffectTables::uv8x8[row].x;
                v[0].v = v[1].v = EffectTables::uv2x2a[col].y + EffectTables::uv8x8[row].y;
            }
            
            v[1].u = v[2].u = v[3].u + g_particleCellSizes[row - 0x11];
            v[2].v = v[3].v = v[1].v + g_particleCellSizes[row - 0x11];
            device->DrawQuad(v, texture, depth);
        }
    }
}

// Core 1 thresholds (the guarded function statics below are 1 / (hi - lo)).
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e218c..0x4e2204). Previous lines: commit e4b59d99.
static const float C1_SLIP_LO = 1.0f;  // 0x4e218c
static const float C1_SLIP_HI = 4.0f;  // 0x4e2190
static const float C1_SPEED_LO = 5.0f;  // 0x4e2194
static const float C1_SPEED_HI = 40.0f;  // 0x4e2198
static const float C1_SLIP2_LO = 4.0f;  // 0x4e219c
static const float C1_SLIP2_HI = 35.0f;  // 0x4e21a0
static const float C2_lo0 = 1.0f;  // 0x4e21a4
static const float C2_hi0 = 4.0f;  // 0x4e21a8
static const float C2_lo1 = 5.0f;  // 0x4e21ac
static const float C2_hi1 = 40.0f;  // 0x4e21b0
static const float C2_lo2 = 4.0f;  // 0x4e21b4
static const float C2_hi2 = 35.0f;  // 0x4e21b8
static const float C3_lo0 = 1.0f;  // 0x4e21bc
static const float C3_hi0 = 4.0f;  // 0x4e21c0
static const float C3_lo1 = 5.0f;  // 0x4e21c4
static const float C3_hi1 = 30.0f;  // 0x4e21c8
static const float C3_lo2 = 1.0f;  // 0x4e21cc
static const float C3_hi2 = 5.0f;  // 0x4e21d0
static const float F4_lo0 = 1.0f;  // 0x4e21d4
static const float F4_hi0 = 5.0f;  // 0x4e21d8
static const float F4_lo1 = 5.0f;  // 0x4e21dc
static const float F4_hi1 = 30.0f;  // 0x4e21e0
static const float F4_lo2 = 2.0f;  // 0x4e21e4
static const float F4_hi2 = 8.0f;  // 0x4e21e8
static const float F5_lo0 = 1.0f;  // 0x4e21ec
static const float F5_hi0 = 4.0f;  // 0x4e21f0
static const float F5_lo1 = 2.0f;  // 0x4e21f4
static const float F5_hi1 = 30.0f;  // 0x4e21f8
static const float F5_lo2 = 1.0f;  // 0x4e21fc
static const float F5_hi2 = 4.0f;  // 0x4e2200

// local point -> world: point * rotation (rows at matrix) + trans, a hand-written x87 block in the original
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define TRANSFORM_POINT() \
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

// FUNCTION: RALLYTROPHY 0x4799f0
// Spawn core 1: emits one particle with a probability from the slips and the body speed.
// slip/speed/lat are ONE float scratch `v` (as in SpawnCore2); separate floats change the slot order.
// History: analysis/history/car_tyre_smoke.md
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
float TyreSmoke::SpawnCore1(float scale, float age)
{
    static float kSlip = 1.0f / (C1_SLIP_HI - C1_SLIP_LO);
    static float kSpeed = 1.0f / (C1_SPEED_HI - C1_SPEED_LO);
    static float kSlip2 = 1.0f / (C1_SLIP2_HI - C1_SLIP2_LO);
    int n1 = 0;
    int n2 = 0;
    int n3 = 0;
    float sv = (float)fabs(s_wheel->lonSlipVelocity);
    if (sv < C1_SLIP_HI) {
        if (sv > C1_SLIP_LO) {
            n1 = FloatToInt((sv - C1_SLIP_LO) * kSlip * 256.0f);
        }
    } else {
        n1 = 256;
    }
    sv = s_body->vel.Length();
    if (sv < C1_SPEED_HI) {
        if (sv > C1_SPEED_LO) {
            n2 = FloatToInt((sv - C1_SPEED_LO) * kSpeed * 256.0f);
        }
    } else {
        n2 = 256;
    }
    sv = (float)fabs(s_wheel->latSlipVelocity);
    if (sv < C1_SLIP2_HI) {
        if (sv > C1_SLIP2_LO) {
            n3 = FloatToInt((sv - C1_SLIP2_LO) * kSlip2 * 256.0f);
        }
    } else {
        n3 = 256;
    }
    int t2 = n3 + n2;
    int total = t2 + n1;
    if (total > 256) {
        total = 256;
    }
    float count = (float)total;
    // 2026-12-24 (iteration 345): the original divides (the constant has its own place in .rdata, 0x4e200c: VC6 names an unrounded reciprocal differently). Previous lines: commit e4b59d99.
    float ratio = count / 255.0f;
    if (!((rand() & 0xff) < total / 2)) {
        return ratio;
    }
    int r = t2;
    if (n1 > 256) {
        n1 = 256;
    }
    if (r > 256) {
        r = 256;
    }
    float alpha = (float)n1 * 0.0017578124534f;
    alpha = (float)r * 0.0020703123882f + alpha;
    alpha = alpha * 0.5f;
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = age;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&age;
    g_particlePool.head = nx;
    *(int*)&p->age = ab;
    p->unk0 = 0;
    p->lifetime = 3.5f;
    Vec3 local = s_wheel->position;
    float jx = (rand() & 0xff) * 0.00039062500582f;
    if (s_wheel->position.x > 0.0f) {
        jx = -jx;
    }
    local.x += jx;
    const float* trans = (const float*)&s_body->position;
    const float* matrix = s_body->local.m;
    const float* point = (const float*)&local;
    float* result = (float*)&p->position;
    TRANSFORM_POINT();
    Vec3 v = s_body->vel * 0.85f;
    v += s_body->PointVel(p->position) * 0.85f;
    Vec3* vel = &p->velocity;
    vel->x = v.x;
    vel->y = v.y;
    vel->z = v.z;
    float sl = s_wheel->lonSlipVelocity;
    *vel -= s_body->Forward() * sl * 0.15f;
    float yv = p->velocity.y * 0.5f;
    p->velocity.y = yv;
    float j1 = (float)((rand() & 0x3fff) - 0x1fff) * 9.1552734375e-5f;
    double j2 = (float)((rand() & 0x3fff) - 0x1fff) * 6.103515625e-5f;
    p->velocity.x = j1 + p->velocity.x;
    p->velocity.y = yv + j2;
    p->velocity.y = yv + j2; // duplicate store pins j1/j2 at their definitions (VC6 drops the second store)
    p->velocity.z += (float)((rand() & 0x3fff) - 0x1fff) * 9.1552734375e-5f;
    p->size = 0.2f;
    p->gravity = (rand() & 0x3ff) * 9.765625145519e-5f + 0.5f;
    p->frame = (rand() & 3) | 0x110;
    p->color = 0xffffffff;
    p->alphaScale = alpha;
    p->rotation = (float)(rand() & 0x3ff);
    p->spin = (1.0f - (rand() & 0x3ff) * 0.001953125f) * count;
    p->position -= p->velocity * scale;
    p->next = particles;
    particles = p;
    p->size = p->size - scale * p->gravity;
    return ratio;
}

static const float kInv32767 = 1.0f / 32767.0f;

// Core 2 constants (.rdata 0x4e21a4..0x4e21b8, 0x4e222c..0x4e2240).
// 2026-12-24 (iteration 345): cores 2 and 3 read the shared literals of the other cores, so these are macros; 1 / 255 is a division in every core. Previous lines: commit e4b59d99.
#define C_inv512 (1.0f / 512.0f)                      // 0x4e222c
#define C_spinScale (1.0f / 10240.0f)                 // 0x4e2230
#define C_jit 9.1552734375e-5f                      // 0x4e2234
#define C_off (1.0f / 2560.0f)                        // 0x4e2238
#define C2_mixB 0.00207031239f                      // 0x4e223c
#define C2_mixA 0.00175781245f                      // 0x4e2240


// Core 3 constants (.rdata 0x4e21bc..0x4e21d0, 0x4e2244..0x4e2250).
#define C3_grav 0.000683593738f                     // 0x4e2244
#define C3_jit 3.0517578125e-5f                     // 0x4e2248
#define C3_mixB 0.00253906241f                      // 0x4e224c
#define C3_mixA 0.00134765625f                      // 0x4e2250

// 2026-12-14 (iteration 187, reloccheck): the scale is the pooled literal 256.0 (0x4e14e0), applied after the static reciprocal.
// FUNCTION: RALLYTROPHY 0x479f60
// Spawn core 2 (tyre-slip dust): emission amount from slip, speed and lateral slip, one particle.
// Plain float j1, double j2, and the velocity.y store written twice so j1/j2 are evaluated at their definitions.
// History: analysis/history/car_tyre_smoke.md
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
float TyreSmoke::SpawnCore2(float a, float b)
{
    static float inv0 = 1.0f / (C2_hi0 - C2_lo0);
    static float inv1 = 1.0f / (C2_hi1 - C2_lo1);
    static float inv2 = 1.0f / (C2_hi2 - C2_lo2);
    float v;
    int n0 = 0, n1 = 0, n2 = 0;
    v = (float)fabs(s_wheel->lonSlipVelocity);
    if (v < C2_hi0) {
        if (v > C2_lo0) {
            n0 = FloatToInt((v - C2_lo0) * inv0 * 256.0f);
        }
    } else {
        n0 = 0x100;
    }
    v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
    if (v < C2_hi1) {
        if (v > C2_lo1) {
            n1 = FloatToInt((v - C2_lo1) * inv1 * 256.0f);
        }
    } else {
        n1 = 0x100;
    }
    v = (float)fabs(s_wheel->latSlipVelocity);
    if (v < C2_hi2) {
        if (v > C2_lo2) {
            n2 = FloatToInt((v - C2_lo2) * inv2 * 256.0f);
        }
    } else {
        n2 = 0x100;
    }
    int t2 = n2 + n1;
    int total = t2 + n0;
    if (total > 0x100) {
        total = 0x100;
    }
    float totalF;
    float ret = (totalF = (float)total) / 255.0f;
    if ((rand() & 0xff) >= total / 2) {
        return ret;
    }
    int r = t2;
    if (n0 > 0x100) {
        n0 = 0x100;
    }
    if (r > 0x100) {
        r = 0x100;
    }
    float mix = n0 * C2_mixA;
    mix = r * C2_mixB + mix;
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = b;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&b;
    g_particlePool.head = nx;
    *(int*)&p->age = ab;
    p->unk0 = 0;
    p->lifetime = 3.5f;
    Vec3 local = s_wheel->position;
    float off = (float)(rand() & 0xff) * C_off;
    if (s_wheel->position.x > 0.0f) {
        off = -off;
    }
    local.x = local.x + off;
    const Vec3* trans = &s_body->position;
    const float* matrix = s_body->local.m;
    const Vec3* point = &local;
    Vec3* result = &p->position;
    TRANSFORM_POINT();
    Vec3 vel = s_body->vel * 0.85f;
    vel += s_body->PointVel(p->position) * 0.85f;
    Vec3* pv = &p->velocity;
    pv->x = vel.x;
    pv->y = vel.y;
    pv->z = vel.z;
    float slip = s_wheel->lonSlipVelocity;
    p->velocity -= s_body->Forward() * slip * 0.15f;
    float yv = p->velocity.y + 0.1f;
    p->velocity.y = yv;
    float j1 = (float)((rand() & 0x3fff) - 0x1fff) * C_jit;
    double j2 = (float)((rand() & 0x3fff) - 0x1fff) * 6.103515625e-5f;
    p->velocity.x = j1 + p->velocity.x;
    p->velocity.y = yv + j2;
    p->velocity.y = yv + j2;   // duplicate store pins j1/j2 at their definitions (VC6 drops the second store)
    p->velocity.z = (float)((rand() & 0x3fff) - 0x1fff) * C_jit + p->velocity.z;
    p->size = 0.2f;
    p->gravity = (float)(rand() & 0x3ff) * C_spinScale + 0.3f;
    p->frame = (rand() & 3) | 0x120;
    p->color = 0xffffffff;
    p->alphaScale = mix;
    p->rotation = (float)(rand() & 0x3ff);
    p->spin = (1.0f - (float)(rand() & 0x3ff) * C_inv512) * totalF;
    p->position -= p->velocity * a;
    p->next = particles;
    particles = p;
    p->size = p->size - a * p->gravity;
    return ret;
}

// 2026-12-14 (iteration 187, reloccheck): the scale is the pooled literal 256.0 (0x4e14e0), applied after the static reciprocal.
// FUNCTION: RALLYTROPHY 0x47a4c0
// Spawn core 3: like core 2 with longer slow particles (size 0.5, no y jitter).
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
float TyreSmoke::SpawnCore3(float a, float b)
{
    static float inv0 = 1.0f / (C3_hi0 - C3_lo0);
    static float inv1 = 1.0f / (C3_hi1 - C3_lo1);
    static float inv2 = 1.0f / (C3_hi2 - C3_lo2);
    float v;
    int n0 = 0, n1 = 0, n2 = 0;
    v = (float)fabs(s_wheel->lonSlipVelocity);
    if (v < C3_hi0) {
        if (v > C3_lo0) {
            n0 = FloatToInt((v - C3_lo0) * inv0 * 256.0f);
        }
    } else {
        n0 = 0x100;
    }
    v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
    if (v < C3_hi1) {
        if (v > C3_lo1) {
            n1 = FloatToInt((v - C3_lo1) * inv1 * 256.0f);
        }
    } else {
        n1 = 0x100;
    }
    v = (float)fabs(s_wheel->latSlipVelocity);
    if (v < C3_hi2) {
        if (v > C3_lo2) {
            n2 = FloatToInt((v - C3_lo2) * inv2 * 256.0f);
        }
    } else {
        n2 = 0x100;
    }
    int t2 = n2 + n1;
    int total = t2 + n0;
    if (total > 0x100) {
        total = 0x100;
    }
    float totalF;
    float ret = (totalF = (float)total) / 255.0f;
    if ((rand() & 0xff) >= total / 2) {
        return ret;
    }
    int r = t2;
    if (n0 > 0x100) {
        n0 = 0x100;
    }
    if (r > 0x100) {
        r = 0x100;
    }
    float mix = n0 * C3_mixA;
    mix = r * C3_mixB + mix;
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = b;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&b;
    g_particlePool.head = nx;
    *(int*)&p->age = ab;
    p->unk0 = 0;
    p->lifetime = 2.0f;
    Vec3 local = s_wheel->position;
    float off = (float)(rand() & 0xff) * C_off;
    if (s_wheel->position.x > 0.0f) {
        off = -off;
    }
    local.x = local.x + off;
    const Vec3* trans = &s_body->position;
    const float* matrix = s_body->local.m;
    const Vec3* point = &local;
    Vec3* result = &p->position;
    TRANSFORM_POINT();
    Vec3 vel = s_body->vel * 0.85f;
    vel += s_body->PointVel(p->position) * 0.85f;
    Vec3* pv = &p->velocity;
    pv->x = vel.x;
    pv->y = vel.y;
    pv->z = vel.z;
    float slip = s_wheel->lonSlipVelocity;
    p->velocity -= s_body->Forward() * slip * 0.15f;
    p->velocity.y = p->velocity.y * 0.1f;
    p->velocity.x = (float)((rand() & 0x3fff) - 0x1fff) * C3_jit + p->velocity.x;
    p->velocity.z = (float)((rand() & 0x3fff) - 0x1fff) * C3_jit + p->velocity.z;
    p->size = 0.5f;
    p->gravity = (float)(rand() & 0x3ff) * C3_grav + 1.0f;
    p->frame = (rand() & 3) | 0x130;
    p->color = 0xffffffff;
    p->alphaScale = mix;
    p->rotation = (float)(rand() & 0x3ff);
    p->spin = (1.0f - (float)(rand() & 0x3ff) * C_inv512) * totalF;
    p->position -= p->velocity * a;
    p->next = particles;
    particles = p;
    p->size = p->size - a * p->gravity;
    return ret;
}

// Cores 4 and 5 were drafted against the ParticleWheel view of the car state.
#if 0 // 2026-12-20 (iteration 280): s_wheel is the Wheel itself. Old line:
#define WCAR ((ParticleWheel*)s_car)
#endif


// 2026-12-14 (iteration 187, reloccheck): inv1 is initialised before inv2 (0x4e21dc 5.0 comes ahead of 0x4e21e4 2.0).
// The scale is the pooled literal 256.0 (0x4e14e0) and comes after the static reciprocal: `(v - lo) * inv * 256.0f`.
// FUNCTION: RALLYTROPHY 0x47aa00
// Spawn core 4: decides from wheel slip and body speed whether to emit; fills a particle.
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
float TyreSmoke::SpawnCore4(float a, float b)
{
    static float inv0 = 1.0f / (F4_hi0 - F4_lo0);
    static float inv1 = 1.0f / (F4_hi1 - F4_lo1);
    static float inv2 = 1.0f / (F4_hi2 - F4_lo2);
    int c0 = 0, c1 = 0, c2 = 0;
    float v = (float)fabs(s_wheel->lonSlipVelocity);
    if (v < F4_hi0) {
        if (v > F4_lo0) {
            c0 = FloatToInt((v - F4_lo0) * inv0 * 256.0f);
        }
    } else {
        c0 = 256;
    }
    v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
    if (v < F4_hi1) {
        if (v > F4_lo1) {
            c1 = FloatToInt((v - F4_lo1) * inv1 * 256.0f);
        }
    } else {
        c1 = 256;
    }
    v = (float)fabs(s_wheel->latSlipVelocity);
    if (v < F4_hi2) {
        if (v > F4_lo2) {
            c2 = FloatToInt((v - F4_lo2) * inv2 * 256.0f);
        }
    } else {
        c2 = 256;
    }
    int bc = c2 + c1;
    int total = bc + c0;
    if (total > 256) {
        total = 256;
    }
    float ratio = (float)total / 255.0f;
    if ((rand() & 0xff) >= total / 2) {
        return ratio;
    }
    int m2 = bc;
    if (c0 > 256) {
        c0 = 256;
    }
    if (256 < bc) {
        m2 = 256;
    }
    float alpha = c0 * 0.0013476562f;
    alpha = 0.0025390624f * m2 + alpha;
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = b;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&b;
    g_particlePool.head = nx;
    *(int*)&p->age = ab;
    p->unk0 = 0;
    p->lifetime = 1.0f;
    Vec3 local = s_wheel->position;
    local.y -= s_wheel->TireRadius();
    float side = (float)(rand() & 0xff) * 0.00039062501f;
    if (s_wheel->position.x > 0) {
        side = -side;
    }
    local.x += side;
    const Vec3* trans = &s_body->position;
    const float* matrix = s_body->local.m;
    const Vec3* point = &local;
    Vec3* result = &p->position;
    TRANSFORM_POINT();
    Vec3 vel = s_body->vel * 0.85f;
    vel += s_body->PointVel(p->position) * 0.85f;
    Vec3* pv = &p->velocity;
    pv->x = vel.x;
    pv->y = vel.y;
    pv->z = vel.z;
    p->velocity -= s_body->Forward() * s_wheel->LonSlipVelocity() * 0.15f;
    p->velocity.y *= 0.05f;
    p->velocity.x += (float)((rand() & 0x3fff) - 0x1fff) * 3.0517578e-5f;
    p->velocity.z += (float)((rand() & 0x3fff) - 0x1fff) * 3.0517578e-5f;
    p->size = 0.3f;
    p->gravity = (float)(rand() & 0x3ff) * 0.00029296876f + 0.6f;
    p->frame = (rand() & 3) | 0x140;
    p->color = 0xffffffff;
    p->alphaScale = alpha;
    p->rotation = (float)(rand() & 0x3ff);
    p->spin = (1.0f - (float)(rand() & 0x3ff) * 0.001953125f) * (float)total;
    p->position -= p->velocity * a;
    p->next = particles;
    particles = p;
    p->size = p->size - a * p->gravity;
    return ratio;
}


// 2026-12-14 (iteration 187, reloccheck): the scale is the pooled literal 256.0 (0x4e14e0), applied after the static reciprocal.
// FUNCTION: RALLYTROPHY 0x47af50
// Spawn core 5: decides from wheel slip and body speed whether to emit; fills a particle.
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
float TyreSmoke::SpawnCore5(float a, float b)
{
    static float inv0 = 1.0f / (F5_hi0 - F5_lo0);
    static float inv1 = 1.0f / (F5_hi1 - F5_lo1);
    static float inv2 = 1.0f / (F5_hi2 - F5_lo2);
    int c0 = 0, c1 = 0, c2 = 0;
    float v = (float)fabs(s_wheel->lonSlipVelocity);
    if (v < F5_hi0) {
        if (v > F5_lo0) {
            c0 = FloatToInt((v - F5_lo0) * inv0 * 256.0f);
        }
    } else {
        c0 = 256;
    }
    v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
    if (v < F5_hi1) {
        if (v > F5_lo1) {
            c1 = FloatToInt((v - F5_lo1) * inv1 * 256.0f);
        }
    } else {
        c1 = 256;
    }
    v = (float)fabs(s_wheel->latSlipVelocity);
    if (v < F5_hi2) {
        if (v > F5_lo2) {
            c2 = FloatToInt((v - F5_lo2) * inv2 * 256.0f);
        }
    } else {
        c2 = 256;
    }
    int bc = c2 + c1;
    int total = bc + c0;
    if (total > 256) {
        total = 256;
    }
    float ratio = (float)total / 255.0f;
    if ((rand() & 0xff) >= total / 2) {
        return ratio;
    }
    int m2 = bc;
    if (c0 > 256) {
        c0 = 256;
    }
    if (bc > 256) {
        m2 = 256;
    }
    float alpha = c0 * 0.0013476562f;
    alpha = 0.0025390624f * m2 + alpha;
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = b;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&b;
    g_particlePool.head = nx;
    *(int*)&p->age = ab;
    p->unk0 = 0;
    p->lifetime = 2.0f;
    Vec3 local = s_wheel->position;
    float side = (float)(rand() & 0xff) * 0.00039062501f;
    if (s_wheel->position.x > 0) {
        side = -side;
    }
    local.x += side;
    const Vec3* trans = &s_body->position;
    const float* matrix = s_body->local.m;
    const Vec3* point = &local;
    Vec3* result = &p->position;
    TRANSFORM_POINT();
    Vec3 vel = s_body->vel * 0.85f;
    vel += s_body->PointVel(p->position) * 0.85f;
    Vec3* pv = &p->velocity;
    pv->x = vel.x;
    pv->y = vel.y;
    pv->z = vel.z;
    p->velocity -= s_body->Forward() * s_wheel->LonSlipVelocity() * 0.15f;
    p->velocity.y *= 0.1f;
    p->velocity.x += (float)((rand() & 0x3fff) - 0x1fff) * 3.0517578e-5f;
    p->velocity.z += (float)((rand() & 0x3fff) - 0x1fff) * 3.0517578e-5f;
    p->size = 0.5f;
    p->gravity = (float)(rand() & 0x3ff) * 0.00078125001f + 1.1f;
    p->frame = (rand() & 3) | 0x150;
    p->color = 0xffffffff;
    p->alphaScale = alpha;
    p->rotation = (float)(rand() & 0x3ff);
    p->spin = (1.0f - (float)(rand() & 0x3ff) * 0.001953125f) * (float)total;
    p->position -= p->velocity * a;
    p->next = particles;
    particles = p;
    p->size = p->size - a * p->gravity;
    return ratio;
}

// Module-end guard pair VC6 emits for files that include the STL headers:
// guard bit 0 of 0x5826d5, then atexit(0x402c90).

// FUNCTION: RALLYTROPHY 0x47b490
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x47b4b0
// SYMBOL: _$E33

