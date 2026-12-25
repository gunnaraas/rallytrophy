// Car particle emitter CarParticles (0x47c460-0x47ef4f, vtable 0x4e237c): the
// wheel dust / smoke / gravel effects embedded in a Car. Map:
// Formerly src/unk_47c460.cpp.
// analysis/range-47c460.md. The GameSpy CD-key SDK after 0x47ef80 is out of
// scope here.
#include "x87_xform.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "wheel.h"           // 2026-12-20 (iteration 280): Wheel (the spawners' s_wheel)
#include <math.h>
#include <stdlib.h>

// Statics set by Spawn and read by the spawn cores.
#if 0 // 2026-12-20 (iteration 280): the Wheel (position 0x14, tireRadius 0x264, slipA / slipB 0x288 / 0x28c, the wheel index side 0x2a8;
      // EmitEffects passes the Car's wheel) and the CarBody (position 0x14, local 0x20, vel 0x1cc, PointVel 0x4204f0). Old lines:
static ParticleWheel* s_car; // 0x563fdc
static ParticleBody* s_body; // 0x563fd8
#endif
static Wheel* s_wheel; // 0x563fdc
static CarBody* s_body; // 0x563fd8

// original: sin/cos table filled elsewhere; [i*2] = sin, [i*2+1] = cos
// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e22b4..0x4e237c). Previous lines: commit e4b59d99.
static const float kInv32767 = 1.0f / 32767.0f;  // 0x4e22b4
static const float SIZE_SMALL = 0.02f;                 // 0x4e22b8
static const float SIZE_LARGE = 0.05f;                 // 0x4e22bc
static const float kDampingBase = 1.0f;   // 0x004e22c0
static const float SCALE_A = 256.0f;                   // 0x4e22c4
static const float SLIP_A_LO = 1.0f;  // 0x4e22c8
static const float SLIP_A_HI = 4.0f;  // 0x4e22cc
static const float SPEED_A_LO = 10.0f;  // 0x4e22d0
static const float SPEED_A_HI = 60.0f;  // 0x4e22d4
static const float SLIP2_A_LO = 4.0f;  // 0x4e22d8
static const float SLIP2_A_HI = 15.0f;  // 0x4e22dc
// 2026-12-24 (iteration 348): this block and UNUSED2 below have the shape of the others, but nothing in the image reads them: the spawn functions they
// belong to were dropped by the linker. `extern` keeps them without a reader.
extern const float SLIP_UNUSED1_LO = 0.5f;  // 0x4e22e0
extern const float SLIP_UNUSED1_HI = 2.0f;  // 0x4e22e4
extern const float SPEED_UNUSED1_LO = 10.0f;  // 0x4e22e8
extern const float SPEED_UNUSED1_HI = 60.0f;  // 0x4e22ec
extern const float SLIP2_UNUSED1_LO = 4.0f;  // 0x4e22f0
extern const float SLIP2_UNUSED1_HI = 10.0f;  // 0x4e22f4
static const float SLIP_B_LO = 1.0f;  // 0x4e22f8
static const float SLIP_B_HI = 3.0f;  // 0x4e22fc
static const float SPEED_B_LO = 10.0f;  // 0x4e2300
static const float SPEED_B_HI = 80.0f;  // 0x4e2304
static const float SLIP2_B_LO = 5.0f;  // 0x4e2308
static const float SLIP2_B_HI = 15.0f;  // 0x4e230c
extern const float SLIP_UNUSED2_LO = 1.0f;  // 0x4e2310
extern const float SLIP_UNUSED2_HI = 4.0f;  // 0x4e2314
extern const float SPEED_UNUSED2_LO = 10.0f;  // 0x4e2318
extern const float SPEED_UNUSED2_HI = 60.0f;  // 0x4e231c
extern const float SLIP2_UNUSED2_LO = 4.0f;  // 0x4e2320
extern const float SLIP2_UNUSED2_HI = 15.0f;  // 0x4e2324
static const float SCALE_C = 256.0f;                         // 0x4e2328
static const float SLIP_C_LO = 1.0f;  // 0x4e232c
static const float SLIP_C_HI = 4.0f;  // 0x4e2330
static const float SPEED_C_LO = 5.0f;  // 0x4e2334
static const float SPEED_C_HI = 30.0f;  // 0x4e2338
static const float SLIP2_C_LO = 1.0f;  // 0x4e233c
static const float SLIP2_C_HI = 4.0f;  // 0x4e2340
static const float D_k256 = 256.0f;  // 0x4e2344
static const float D_lo0 = 1.0f;  // 0x4e2348
static const float D_hi0 = 5.0f;  // 0x4e234c
static const float D_lo1 = 5.0f;  // 0x4e2350
static const float D_hi1 = 30.0f;  // 0x4e2354
static const float D_lo2 = 2.0f;  // 0x4e2358
static const float D_hi2 = 8.0f;  // 0x4e235c
static const float E_k256 = 256.0f;  // 0x4e2360
static const float E_lo0 = 1.0f;  // 0x4e2364
static const float E_hi0 = 4.0f;  // 0x4e2368
static const float E_lo1 = 2.0f;  // 0x4e236c
static const float E_hi1 = 25.0f;  // 0x4e2370
static const float E_lo2 = 1.0f;  // 0x4e2374
static const float E_hi2 = 4.0f;  // 0x4e2378
#include "effect_tables.h"           // EffectTables

// FUNCTION: RALLYTROPHY 0x47c460
CarParticles::CarParticles()
{
    SetBaked(1);
    ownBounds.flags |= 2; // 2026-12-15 (iteration 237): SceneNode::boundsA.flags (Effect::flags 0xcc)
}

// FUNCTION: RALLYTROPHY 0x47c4c0
// SYMBOL: ??_GCarParticles@@UAEPAXI@Z
// CarParticles scalar deleting destructor

// FUNCTION: RALLYTROPHY 0x47c4e0
CarParticles::~CarParticles()
{
}

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// FUNCTION: RALLYTROPHY 0x47c4f0
// Sets the particle colour from an RGB triple in 0..1.
void CarParticles::SetColor(const Vec3* rgb)
{
    int r = FloatToInt(rgb->x * 255.0f);
    int g = FloatToInt(rgb->y * 255.0f);
    int b = FloatToInt(rgb->z * 255.0f);
    if (r < 0) {
        r = 0;
    } else if (r > 255) {
        r = 255;
    }
    if (g < 0) {
        g = 0;
    } else if (g > 255) {
        g = 255;
    }
    if (b < 0) {
        b = 0;
    } else if (b > 255) {
        b = 255;
    }
    color.r = r;
    color.g = g;
    color.b = b;
    color.a = 255;
}

// Compares two non-negative floats as integers (their bit patterns order the same way).
inline bool FloatBelow(const float& a, const float& b)
{
    return *(const int*)&a < *(const int*)&b;
}

// a = b + a, b * a per component (the operand order the original compiled).
// 2026-12-24 (iteration 337): only Update's position step still needs it (`position += velocity * dt` there swaps one add); the other four sums are Vec3::operator+=. Previous lines: commit f36ec135.
inline void AddTo(Vec3& a, const Vec3& b)
{
    a.x = b.x + a.x;
    a.y = b.y + a.y;
    a.z = b.z + a.z;
}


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

// Body-local point -> world: point * rotation rows (m, row vectors) + translation.
inline void BodyTransform(Vec3* out, const Vec3* in, const float* m, const Vec3* t)
{
    out->x = in->x * m[0] + in->y * m[4] + in->z * m[8] + t->x;
    out->y = in->x * m[1] + in->y * m[5] + in->z * m[9] + t->y;
    out->z = in->x * m[2] + in->y * m[6] + in->z * m[10] + t->z;
}

// Cores A-C were drafted against these views of the two file statics.
#if 0 // 2026-12-20 (iteration 280): the statics are the Wheel / CarBody themselves (no views). Old lines:
#define PCAR ((ParticleCar*)s_car)
#define PBODY ((CarBody*)s_body)
#endif

// Body-relative vectors: right axis (0x20), forward axis (0x40), velocity (0x1cc).
#if 0 // 2026-12-20 (iteration 280): through s_body (PBODY retired). Old lines:
#define BODY_RIGHT (*(Vec3*)PBODY->local.m)
#define BODY_FORWARD (*(Vec3*)&PBODY->local.m[8])
#define BODY_VELOCITY (PBODY->vel)
#endif
#if 0 // 2026-12-20 (iteration 281): the rows through SceneTransform::Row (include/scene_object.h). Old lines:
#define BODY_RIGHT (*(Vec3*)s_body->local.m)
#define BODY_FORWARD (*(Vec3*)&s_body->local.m[8])
#endif
#define BODY_RIGHT (s_body->local.Row(0))
#define BODY_FORWARD (s_body->local.Row(2))
#define BODY_VELOCITY (s_body->vel)

// VC6 loads const float objects from memory instead of folding them, which
// the guarded function statics below (1 / (hi - lo)) rely on.
// RAND_SCALE (1.0f / 32767.0f, 0x4e22b4) is kInv32767: one static serves both (iteration 188).
// 2026-12-24 (iteration 345): SPEED_SCALE_C (0x4e23a4) is a division by 35 in the three cores that read it. Previous lines: commit e4b59d99.

// Same block as X87XformT (include/x87_xform.h); kept only for SpawnCoreC, where the helper call schedules differently.
// Transforms the vector in ECX-load order by the 3x3 rows at ptr EDX and adds the vector at EBX.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define BODY_TRANSFORM() \
    __asm mov ecx, in \
    __asm mov edx, mat \
    __asm mov eax, out \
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



// FUNCTION: RALLYTROPHY 0x47c5a0
// Ages, moves and recycles the particles; keeps their bounding box.
void CarParticles::Update(float dt)
{
    float damping = (float)pow(kDampingBase, dt);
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
            // 2026-12-24 (iteration 337): Vec3::operator*=; the free helper Scale is gone. Previous lines: commit f36ec135.
            p->velocity *= damping;
            p->velocity.y = dt * p->gravity + p->velocity.y;
            p->rotation = dt * p->spin + p->rotation;
        } else {
            p->next = g_particlePool.head;
            g_particlePool.head = p;
        }
        p = next;
    }
}

#if 0 // 2026-12-20 (iteration 280): the fourth argument is the wheel (Car::EmitEffects passes the Car's wheel). Old lines:
void CarParticles::Spawn(int type, float a, float b, Car* car, CarBody* body)
{
    s_car = (ParticleWheel*)car;
    s_body = (ParticleBody*)body;
#endif
// FUNCTION: RALLYTROPHY 0x47c790
// Emits particles of the given kind (4 and 5 emit nothing).
void CarParticles::Spawn(int type, float a, float b, Wheel* wheel, CarBody* body)
{
    s_wheel = wheel;
    s_body = body;
    switch (type) {
    case 0:
        Kind0(a, b);
        break;
    case 1:
        Kind1(a, b);
        break;
    case 2:
        Kind2(a, b);
        break;
    case 3:
        Kind3(a, b);
        break;
    case 6:
        Kind6(a, b);
        break;
    case 7:
        Kind7(a, b);
        break;
    case 8:
        Kind8(a, b);
        break;
    case 9:
        Kind9(a, b);
        break;
    case 10:
        Kind10(a, b);
        break;
    case 11:
        Kind11(a, b);
        break;
    }
}

// FUNCTION: RALLYTROPHY 0x47c8a0
// Draws every live particle as a camera-facing quad (4 vertices) through the renderer.
void CarParticles::Render(RenderDevice* device, Camera* camera)
{
    if (texture == 0 || particles == 0) {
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
        float depth = p->position.y * m[6] + p->position.z * m[10]; depth += p->position.x * m[2]; depth += m[14];
        if (*(int*)&depth > nearZ && *(int*)&depth < farZ) {
            Vec3 a, b;
            int idx = FloatToInt(p->rotation) & 0x3ff;
            a = *right * (EffectTables::sinCos[idx].x * p->size);
            a += *up * (EffectTables::sinCos[idx].y * p->size);
            b = *right * -(EffectTables::sinCos[idx].y * p->size);
            b += *up * (EffectTables::sinCos[idx].x * p->size);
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
            int col = p->frame & 0xf;
            float u0, v0, cell;
            int row = p->frame >> 4;
            if (row < 9) {
                u0 = EffectTables::uv4x4b[col].x;
                cell = 0.03125f;
                v0 = EffectTables::uv4x4b[col].y;
            } else {
                col = p->frame & 3;
                u0 = EffectTables::uv2x2a[col].x;
                v0 = EffectTables::uv2x2a[col].y;
                cell = 0.0625f;
            }
            v[0].u = v[3].u = u0 + EffectTables::uv8x8[row].x;
            v[0].v = v[1].v = v0 + EffectTables::uv8x8[row].y;
            v[1].u = v[2].u = v[3].u + cell;
            v[2].v = v[3].v = v[1].v + cell;
            device->DrawQuad(v, texture, depth);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x47cd60
// Spawn core A: emits a particle with probability from the slips and speed.
// One shared float t for slip/speed/lat fixes the stack homes; copy-constructing local from the car position
// (not three field stores) places the delayed push edi.
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
Particle* CarParticles::SpawnCoreA(float rate)
{
    static float kSlip = 1.0f / (SLIP_A_HI - SLIP_A_LO);
    static float kSpeed = 1.0f / (SPEED_A_HI - SPEED_A_LO);
    static float kSlip2 = 1.0f / (SLIP2_A_HI - SLIP2_A_LO);
    float t;
    float chance = 0.0f;
    t = fabsf(s_wheel->lonSlipVelocity);
    if (t < SLIP_A_HI) {
        if (t > SLIP_A_LO) {
            chance = (t - SLIP_A_LO) * SCALE_A * kSlip;
        }
        t = BODY_VELOCITY.Length();
        if (t < SPEED_A_HI) {
            if (t > SPEED_A_LO) {
                chance += (t - SPEED_A_LO) * SCALE_A * kSpeed;
            }
            t = fabsf(s_wheel->latSlipVelocity);
            if (t < SLIP2_A_HI) {
                if (t > SLIP2_A_LO) {
                    chance += (t - SLIP2_A_LO) * SCALE_A * kSlip2;
                }
            } else {
                chance = SCALE_A;
            }
        } else {
            chance = SCALE_A;
        }
    } else {
        chance = SCALE_A;
    }
    float rr = (float)(rand() & 0xff);
    if (!(rr < chance * rate)) {
        return 0;
    }
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    g_particlePool.head = p->next;
    Vec3 local = s_wheel->position;
    float h = s_wheel->tireRadius;
    local.y -= h;
    local.x += 0.05f - (rand() & 0xff) * 0.000390625f;
    const float* trans = &s_body->position.x;
    const float* mat = s_body->local.m;
    const float* in = (const float*)&local;
    float* out = (float*)&p->position;
    X87XformT(out, in, mat, trans);
    Vec3 v = BODY_VELOCITY * ((rand() * kInv32767) * 0.25f + 0.7f);
    // 2026-12-19 (iteration 275): CarBody::PointVel (previous line `v += PBODY->FUN_004204f0(p->position);`: commit 495f1c4).
    v += s_body->PointVel(p->position);
    p->velocity.x = v.x;
    p->velocity.y = v.y;
    p->velocity.z = v.z;
    float r1 = rand() * kInv32767;
    float r2 = rand() * kInv32767;
    rand();
    float lon = s_wheel->lonSlipVelocity;
    p->velocity -= BODY_FORWARD * lon * 0.2f * r1;
    float lat = s_wheel->latSlipVelocity;
    p->velocity += BODY_RIGHT * lat * 0.3f * r2;
    p->velocity.y += 2.5f;
    float j1 = (float)((rand() & 0x3fff) - 0x1fff) * 9.1552734375e-5f;
    float j2 = (float)((rand() & 0x3fff) - 0x1fff) * 9.1552734375e-5f;
    Vec3 jit;
    jit.x = j1;
    jit.y = j2;
    p->velocity.x += jit.x;
    p->velocity.y += jit.y;
    p->velocity.z += (float)((rand() & 0x3fff) - 0x1fff) * 9.1552734375e-5f;
    return p;
}

// FUNCTION: RALLYTROPHY 0x47d240
void CarParticles::Kind0(float scale, float age)
{
    Particle* p = SpawnCoreA(0.3f);
    if (p) {
        p->age = age;
        p->lifetime = 1.0f;
        p->size = 0.0175f;
        p->gravity = -9.0f;
        p->frame = rand() & 0xf;
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = 0.0f;
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}

// FUNCTION: RALLYTROPHY 0x47d2f0
void CarParticles::Kind1(float scale, float age)
{
    Particle* p = SpawnCoreA(0.3f);
    if (p) {
        p->age = age;
        p->lifetime = 1.0f;
        p->size = 0.0175f;
        p->gravity = -9.0f;
        p->frame = (rand() & 0xf) | 0x10;
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = 0.0f;
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}

// FUNCTION: RALLYTROPHY 0x47d3a0
void CarParticles::Kind2(float scale, float age)
{
    Particle* p = SpawnCoreA(0.3f);
    if (p) {
        p->age = age;
        p->lifetime = 1.0f;
        p->size = 0.0175f;
        p->gravity = -9.0f;
        p->frame = (rand() & 0xf) | 0x20;
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = 0.0f;
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}

// FUNCTION: RALLYTROPHY 0x47d450
void CarParticles::Kind3(float scale, float age)
{
    Particle* p = SpawnCoreA(0.8f);
    if (p) {
        p->age = age;
        p->lifetime = 1.0f;
        p->size = 0.0125f;
        p->gravity = -9.0f;
        p->frame = (rand() & 0xf) | 0x30;
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = 0.0f;
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}

// FUNCTION: RALLYTROPHY 0x47d500
// Spawn core B: like core A with an integer 0..256 chance and no rate argument.
// Uses the same BODY_TRANSFORM() x87 block as core A (not BodyTransform); `(float)fabs` puts `xor esi,esi` before the
// first compare; AddTo(v, ...) gives the original fld order. local is copy-constructed from the car position.
// History: analysis/history/car_particles.md
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
Particle* CarParticles::SpawnCoreB(float rate)
{
    static float kSlip = 1.0f / (SLIP_B_HI - SLIP_B_LO);
    static float kSpeed = 1.0f / (SPEED_B_HI - SPEED_B_LO);
    static float kSlip2 = 1.0f / (SLIP2_B_HI - SLIP2_B_LO);
    int chance = 0;
    float slip = (float)fabs(s_wheel->lonSlipVelocity);
    if (slip < SLIP_B_HI) {
        if (slip > SLIP_B_LO) {
            slip = (slip - SLIP_B_LO) * kSlip * 256.0f;
            chance = FloatToInt(slip);
        }
        float speed = s_body->vel.Length();
        if (!(speed < SPEED_B_HI)) {
            chance = 0x100;
        } else {
            if (speed > SPEED_B_LO) {
                float t = (speed - SPEED_B_LO) * kSpeed * 256.0f;
                chance += FloatToInt(t);
            }
            float lat = fabsf(s_wheel->latSlipVelocity);
            if (lat < SLIP2_B_HI) {
                if (lat > SLIP2_B_LO) {
                    float t = (lat - SLIP2_B_LO) * kSlip2 * 256.0f;
                    chance += FloatToInt(t);
                }
            } else {
                chance = 0x100;
            }
        }
    } else {
        chance = 0x100;
    }
    if ((rand() & 0xff) >= chance) {
        return 0;
    }
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    g_particlePool.head = p->next;
    Vec3 local = s_wheel->position;
    float h = s_wheel->TireRadius();
    local.y -= h;
    local.x += 0.05f - (rand() & 0xff) * 0.000390625f;
    const float* trans = (const float*)&s_body->position;
    const float* mat = s_body->local.m;
    const float* in = (const float*)&local;
    float* out = (float*)&p->position;
    X87XformT(out, in, mat, trans);
    Vec3 v = s_body->vel * 0.9f;
    // 2026-12-24 (iteration 337): whole-vector operators. Previous lines: commit f36ec135.
    v += s_body->PointVel(p->position) * 0.9f;
    p->velocity = v;
    float lon = s_wheel->lonSlipVelocity;
    // fakematch (resolved 2026-12-24: with the velocity copied as a whole vector the accessors are exact): 2026-12-20 (iteration 281): the body's forward / right rows read as s_body->local.Row(2) / Row(0) (were s_body->Forward() /
    // Right(), commit 6c4453f): since CarBody::Right / Forward return local.Row(n) the extra inline level flips the x add of the `+=` (4 bytes).
    p->velocity -= s_body->Forward() * lon * 0.1f;
    float lat = s_wheel->latSlipVelocity;
    p->velocity += s_body->Right() * lat * 0.1f;
    p->velocity.y = p->velocity.y + 1.0f;
    float j1 = (float)((rand() & 0x3fff) - 0x1fff) * 9.1552734375e-5f;
    Vec3 jit;
    float j2 = (float)(rand() & 0x3fff) * 9.1552734375e-5f;
    jit.x = j1;
    jit.y = j2;
    p->velocity.x += jit.x;
    p->velocity.y += jit.y;
    p->velocity.z += (float)((rand() & 0x3fff) - 0x1fff) * 6.103515625e-5f;
    return p;
}

// FUNCTION: RALLYTROPHY 0x47d970
void CarParticles::Kind6(float scale, float age)
{
    Particle* p = SpawnCoreB(0.0f);
    if (p) {
        p->age = age;
        p->lifetime = 0.6f;
        p->frame = (rand() & 0xf) | 0x60;
        if ((p->frame & 0xf) >= 12) {
            p->gravity = -9.0f;
            p->size = SIZE_SMALL;
        } else {
            p->gravity = -4.0f;
            p->size = SIZE_LARGE;
        }
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = (float)((rand() & 0x3ff) - 0x200);
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}

// FUNCTION: RALLYTROPHY 0x47da50
void CarParticles::Kind7(float scale, float age)
{
    Particle* p = SpawnCoreB(0.0f);
    if (p) {
        p->age = age;
        p->lifetime = 0.6f;
        p->frame = (rand() & 0xf) | 0x70;
        if ((p->frame & 0xf) >= 12) {
            p->gravity = -9.0f;
            p->size = SIZE_SMALL;
        } else {
            p->gravity = -4.0f;
            p->size = SIZE_LARGE;
        }
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = (float)((rand() & 0x3ff) - 0x200);
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}

// FUNCTION: RALLYTROPHY 0x47db30
void CarParticles::Kind8(float scale, float age)
{
    Particle* p = SpawnCoreB(0.0f);
    if (p) {
        p->age = age;
        p->lifetime = 0.6f;
        p->frame = (rand() & 0xf) | 0x80;
        if ((p->frame & 0xf) >= 12) {
            p->gravity = -9.0f;
            p->size = SIZE_SMALL;
        } else {
            p->gravity = -4.0f;
            p->size = SIZE_LARGE;
        }
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = (float)((rand() & 0x3ff) - 0x200);
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}

// FUNCTION: RALLYTROPHY 0x47dc10
// Spawn core C. local is copy-constructed from the car position (places the delayed push edi); side is
// accumulated (side = slipLat; side *= r2; side *= 0.15f), which loads slipLat before r2.
// 2026-12-14 (iteration 179): with the single CarBody definition the `p->velocity += BODY_RIGHT * side` operand order flipped (4 bytes); a no-op store to velocity.y restores it (fakematch, see NOTES iteration 179).
// 2026-12-14 (iteration 180, ~15 compiles): original adds x as `fld vel.x; fadd o.x` but y,z as `fld o.y; fadd vel.y` (mixed). Natural forms tried without removing the no-op, all keep the 4-byte flip: Vec3& alias for the whole velocity chain, `s_body->Right()` / cast inline for BODY_RIGHT (also with s_body->Forward()), r3 after the side block, `kind` before `side`, lon inlined (worse). The fakematch stays.
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
Particle* CarParticles::SpawnCoreC(float rate)
{
    static float kSlip = 1.0f / (SLIP_C_HI - SLIP_C_LO);
    static float kSpeed = 1.0f / (SPEED_C_HI - SPEED_C_LO);
    static float kSlip2 = 1.0f / (SLIP2_C_HI - SLIP2_C_LO);
    float v;
    float chance = 0.0f;
    v = fabsf(s_wheel->lonSlipVelocity);
    if (v < SLIP_C_HI) {
        if (v > SLIP_C_LO) {
            chance = (v - SLIP_C_LO) * SCALE_C * kSlip;
        }
        v = BODY_VELOCITY.Length();
        if (v < SPEED_C_HI) {
            if (v > SPEED_C_LO) {
                chance += (v - SPEED_C_LO) * SCALE_C * kSpeed;
            }
            v = fabsf(s_wheel->latSlipVelocity);
            if (v < SLIP2_C_HI) {
                if (v > SLIP2_C_LO) {
                    chance += (v - SLIP2_C_LO) * SCALE_C * kSlip2;
                }
            } else {
                chance = SCALE_C;
            }
        } else {
            chance = SCALE_C;
        }
    } else {
        chance = SCALE_C;
    }
    float rr = (float)(rand() & 0xff);
    if (!(rr < chance * rate)) {
        return 0;
    }
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    g_particlePool.head = nx;
    Vec3 local = s_wheel->position;
    float h = s_wheel->tireRadius;
    local.y -= h;
    local.x += 0.05f - (rand() & 0xff) * 0.000390625f;
    const float* trans = &s_body->position.x;
    const float* mat = s_body->local.m;
    const float* in = (const float*)&local;
    float* out = (float*)&p->position;
    BODY_TRANSFORM(); // the X87XformT helper builds 4 bytes off here (2026-12-06); A and B use the helper
    Vec3 vv = BODY_VELOCITY * ((rand() * kInv32767) * 0.25f + 0.7f);
    // 2026-12-19 (iteration 275): CarBody::PointVel (previous line `vv += PBODY->FUN_004204f0(p->position);`: commit 495f1c4).
    vv += s_body->PointVel(p->position);
    p->velocity.x = vv.x;
    p->velocity.y = vv.y;
    p->velocity.z = vv.z;
    float r1 = rand() * kInv32767;
    float r2 = rand() * kInv32767;
    float r3 = rand() * kInv32767;
    float push = BODY_VELOCITY.Length() / 35.0f;
    if (*(int*)&push < 0) {
        push = 0.0f;
    } else if (*(int*)&push > 0x3f800000) {
        push = 1.0f;
    }
    float lon = s_wheel->lonSlipVelocity;
    p->velocity -= BODY_FORWARD * lon * 0.15f * r1;
    float side = 0.0f;
    int kind = s_wheel->index;
    if (!(kind == 1 || kind == 2)) {
        if (s_wheel->latSlipVelocity < 0.0f) { side = s_wheel->latSlipVelocity; side *= r2; side *= 0.15f; }
    } else if (s_wheel->latSlipVelocity > 0.0f) {
        side = s_wheel->latSlipVelocity; side *= r2; side *= 0.15f;
    }
    // 2026-12-24 (iteration 337): the no-op store `p->velocity.y = p->velocity.y;` (fakematch of iteration 179) is gone; not needed any more. Previous lines: commit f36ec135.
    p->velocity += BODY_RIGHT * side;
    p->velocity.y = (fabsf(s_wheel->latSlipVelocity) * 0.2f + push * 4.0f) * r3 + p->velocity.y + 3.0f;
    float j1 = (float)((rand() & 0x3fff) - 0x1fff) * 3.0517578125e-5f;
    float j2 = (float)((rand() & 0x3fff) - 0x1fff) * 3.0517578125e-5f;
    Vec3 jit;
    jit.x = j1;
    jit.y = j2;
    p->velocity.x += jit.x;
    p->velocity.y += jit.y;
    p->velocity.z += (float)((rand() & 0x3fff) - 0x1fff) * 3.0517578125e-5f;
    return p;
}


// FUNCTION: RALLYTROPHY 0x47e190
void CarParticles::Kind9(float scale, float age)
{
    Particle* p = SpawnCoreC(0.5f);
    if (p) {
        p->age = age;
        p->lifetime = 3.0f;
        p->size = 0.25f;
        p->gravity = -13.0f;
        p->frame = (rand() & 3) | 0x90;
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = 0.0f;
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}

// FUNCTION: RALLYTROPHY 0x47e240
// Spawn core D. The body speed is accumulated in f itself from three named component locals (vz, vy, vx;
// f = vz*vz; f += vx*vx; f += vy*vy; then sqrt in place): this keeps x and y on the FPU stack across fsqrt as
// the original does. The x/y jitter goes through a Vec3 jit local as in cores A, C and E.
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
Particle* CarParticles::SpawnCoreD(float rate)
{
    static float inv0 = 1.0f / (D_hi0 - D_lo0);
    static float inv1 = 1.0f / (D_hi1 - D_lo1);
    static float inv2 = 1.0f / (D_hi2 - D_lo2);
    float v;
    float chance = 0;
    v = fabsf(s_wheel->lonSlipVelocity);
    if (v < D_hi0) {
        if (v > D_lo0) {
            chance = (v - D_lo0) * D_k256 * inv0;
        }
        v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
        if (v < D_hi1) {
            if (v > D_lo1) {
                chance += (v - D_lo1) * D_k256 * inv1;
            }
            v = fabsf(s_wheel->latSlipVelocity);
            if (v < D_hi2) {
                if (v > D_lo2) {
                    chance += (v - D_lo2) * D_k256 * inv2;
                }
            } else {
                chance = D_k256;
            }
        } else {
            chance = D_k256;
        }
    } else {
        chance = D_k256;
    }
    float rr = (float)(rand() & 0xff);
    if (!(rr < chance * rate)) {
        return 0;
    }
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    g_particlePool.head = p->next;
    Vec3 local = s_wheel->position;
    local.y -= s_wheel->TireRadius();
    local.x += 0.05f - (float)(rand() & 0xff) * 3.9062500582e-4f;
    const Vec3* trans = &s_body->position;
    const float* matrix = s_body->local.m;
    const Vec3* point = &local;
    Vec3* result = &p->position;
    TRANSFORM_POINT();
    float r1 = (float)rand() * kInv32767;
    float r2 = (float)rand() * kInv32767;
    float r3 = (float)rand() * kInv32767;
    float r4 = (float)rand() * kInv32767;
    Vec3 vel0 = s_body->vel * (r1 * 0.25f + 0.7f);
    vel0 += s_body->PointVel(p->position);
    vel0.y *= 0.2f;
    p->velocity.x = vel0.x;
    p->velocity.y = vel0.y;
    p->velocity.z = vel0.z;
    float vz = s_body->vel.z;
    float vy = s_body->vel.y;
    float vx = s_body->vel.x;
    float f = vz * vz; f += vx * vx; f += vy * vy;
    f = (float)sqrt(f) / 35.0f;
    if (*(int*)&f < 0) {
        f = 0;
    } else if (*(int*)&f > 0x3f800000) {
        f = 1.0f;
    }
    p->velocity -= s_body->Forward() * s_wheel->LonSlipVelocity() * 0.1f;
    p->velocity -= s_body->Forward() * s_wheel->LonSlipVelocity() * 0.15f * r2;
    float lat = 0;
    if (!(s_wheel->index == 1 || s_wheel->index == 2)) {
        if (s_wheel->latSlipVelocity < 0) {
            lat = s_wheel->LatSlipVelocity() * r3 * 0.15f;
        }
    } else {
        if (s_wheel->latSlipVelocity > 0) {
            lat = s_wheel->LatSlipVelocity() * r3 * 0.15f;
        }
    }
    p->velocity += s_body->Right() * lat;
    p->velocity.y = (fabsf(s_wheel->latSlipVelocity) * 0.05f + f * 1.5f) * r4 + p->velocity.y + 2.0f;
    float j1 = (float)((rand() & 0x3fff) - 0x1fff) * (1.0f / 20480.0f);
    float j2 = (float)((rand() & 0x3fff) - 0x1fff) * (1.0f / 20480.0f);
    Vec3 jit;
    jit.x = j1;
    jit.y = j2;
    p->velocity.x += jit.x;
    p->velocity.y += jit.y;
    p->velocity.z += (float)((rand() & 0x3fff) - 0x1fff) * (1.0f / 20480.0f);
    return p;
}


// FUNCTION: RALLYTROPHY 0x47e820
void CarParticles::Kind10(float scale, float age)
{
    Particle* p = SpawnCoreD(0.9f);
    if (p) {
        p->age = age;
        p->lifetime = 1.0f;
        p->size = 0.2f;
        p->gravity = -15.0f;
        p->frame = (rand() & 3) | 0xa0;
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = (float)((rand() & 0x3ff) - 0x200);
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}



// FUNCTION: RALLYTROPHY 0x47e8f0
// Spawn core E (dust-like variant of D, no y damping and no second force term).
// The x/y jitter goes through a Vec3 jit local as in cores A and C: that keeps the x jitter spilled across the
// second rand() and also flips the AddTo x operand order to the original's.
// 2026-12-20 (iteration 280): s_wheel / s_body are the Wheel / CarBody (the ParticleWheel / ParticleCar / ParticleBody views retired); previous lines: commit 9fed5b1.
Particle* CarParticles::SpawnCoreE(float rate)
{
    float v;
    static float inv0 = 1.0f / (E_hi0 - E_lo0);
    static float inv1 = 1.0f / (E_hi1 - E_lo1);
    static float inv2 = 1.0f / (E_hi2 - E_lo2);
    float chance = 0;
    v = fabsf(s_wheel->lonSlipVelocity);
    if (v < E_hi0) {
        if (v > E_lo0) {
            chance = (v - E_lo0) * E_k256 * inv0;
        }
        v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
        if (v < E_hi1) {
            if (v > E_lo1) {
                chance += (v - E_lo1) * E_k256 * inv1;
            }
            v = fabsf(s_wheel->latSlipVelocity);
            if (v < E_hi2) {
                if (v > E_lo2) {
                    chance += (v - E_lo2) * E_k256 * inv2;
                }
            } else {
                chance = E_k256;
            }
        } else {
            chance = E_k256;
        }
    } else {
        chance = E_k256;
    }
    float rr = (float)(rand() & 0xff);
    if (!(rr < chance * rate)) {
        return 0;
    }
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    g_particlePool.head = p->next;
    Vec3 local = s_wheel->position;
    local.y -= s_wheel->TireRadius();
    local.x += 0.05f - (float)(rand() & 0xff) * 3.9062500582e-4f;
    const Vec3* trans = &s_body->position;
    const float* matrix = s_body->local.m;
    const Vec3* point = &local;
    Vec3* result = &p->position;
    TRANSFORM_POINT();
    Vec3 vel0 = s_body->vel * ((float)rand() * kInv32767 * 0.25f + 0.7f);
    vel0 += s_body->PointVel(p->position);
    p->velocity.x = vel0.x;
    p->velocity.y = vel0.y;
    p->velocity.z = vel0.z;
    float r2 = (float)rand() * kInv32767;
    float r3 = (float)rand() * kInv32767;
    float r4 = (float)rand() * kInv32767;
    float f = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z) / 35.0f;
    if (*(int*)&f < 0) {
        f = 0;
    } else if (*(int*)&f > 0x3f800000) {
        f = 1.0f;
    }
    p->velocity -= s_body->Forward() * s_wheel->LonSlipVelocity() * 0.15f * r2;
    float lat = 0;
    if (!(s_wheel->index == 1 || s_wheel->index == 2)) {
        if (s_wheel->latSlipVelocity < 0) {
            lat = s_wheel->LatSlipVelocity() * r3 * 0.2f;
        }
        lat = lat - f;
    } else {
        if (s_wheel->latSlipVelocity > 0) {
            lat = s_wheel->LatSlipVelocity() * r3 * 0.2f;
        }
        lat = f + lat;
    }
    p->velocity += s_body->Right() * lat;
    p->velocity.y = (fabsf(s_wheel->latSlipVelocity) * 0.2f + f * 4.0f) * r4 + p->velocity.y + 3.0f;
    float j1 = (float)((rand() & 0x3fff) - 0x1fff) * (1.0f / 32768.0f);
    float j2 = (float)((rand() & 0x3fff) - 0x1fff) * (1.0f / 32768.0f);
    Vec3 jit;
    jit.x = j1;
    jit.y = j2;
    p->velocity.x += jit.x;
    p->velocity.y += jit.y;
    p->velocity.z += (float)((rand() & 0x3fff) - 0x1fff) * (1.0f / 32768.0f);
    return p;
}

// FUNCTION: RALLYTROPHY 0x47ee80
void CarParticles::Kind11(float scale, float age)
{
    Particle* p = SpawnCoreE(0.5f);
    if (p) {
        p->age = age;
        p->lifetime = 3.0f;
        p->size = 0.2f;
        p->gravity = -10.0f;
        p->frame = (rand() & 3) | 0xb0;
        p->color = color.value;
        p->rotation = (float)(rand() & 0x3ff);
        p->spin = (float)((rand() & 0xff) - 0x80);
        p->position -= p->velocity * scale;
        p->next = particles;
        particles = p;
    }
}

// FUNCTION: RALLYTROPHY 0x47ef50
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x47ef70
// SYMBOL: _$E33
