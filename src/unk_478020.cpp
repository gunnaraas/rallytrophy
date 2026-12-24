// Exhaust smoke ExhaustSmoke (0x478020-0x47886f, vtable 0x4e20fc), an Effect
// embedded in a Car at +0x25e8. Map: analysis/range-4741a0.md section 2.8.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_478020.h"
#include "scene_object.h"
#include <math.h>
#include <stdlib.h>

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

struct SinCos { float cos, sin; };
extern SinCos g_rotationTable[1024]; // sin/cos table [0x561ec0]
extern float g_uvOffsets16[]; // 2x2 sprite offsets [0x561b98]
extern float g_uvCells16[]; // 8x8 sprite cell origins [0x561cb8]

static const float kDamp = 0.1f;                      // 0x4e20f0
static const float kFadeAt = 0.2f;                    // 0x4e20f4
static float s_fadeIn = 1.0f / kFadeAt;               // 0x561b6c
static float s_fadeOut = 1.0f / (1.0f - kFadeAt);     // 0x561b68

// Static initialisers of the two fade factors: wrapper and body of each.

// FUNCTION: RALLYTROPHY 0x478020
// SYMBOL: _$E19
typedef void Generated_478020();

// FUNCTION: RALLYTROPHY 0x478030
// SYMBOL: _$E18
typedef void Generated_478030();

// FUNCTION: RALLYTROPHY 0x478050
// SYMBOL: _$E22
typedef void Generated_478050();

// FUNCTION: RALLYTROPHY 0x478060
// SYMBOL: _$E21
typedef void Generated_478060();

// Zeroes a vector.
static inline void ClearVector(Vec3& v)
{
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
}

// FUNCTION: RALLYTROPHY 0x478080
ExhaustSmoke::ExhaustSmoke()
{
    boundsA.flags |= 1; // 2026-12-15 (iteration 237): SceneNode::boundsA.flags (Effect::flags 0xcc)
    // 2026-12-15 (iteration 237): the sphere of the SceneNode bounds (was `int* q = unkb8; q[0..2] = 0; unkc4 = 20.0f;`); the centre is
    // cleared through a pointer as before (three member stores put the vptr store after them: 6 bytes)
    // fakematch (resolved 2026-12-24, iteration 338): the centre is cleared as a Vec3 by ClearVector. Previous lines: commit 4b5812f9.
    // Was: 2026-12-15 (iteration 237 merge): the store through a pointer is the byte-matching spelling (three member stores move the vptr store: 6 bytes), not evidence.
    ClearVector(boundsA.c);
    boundsA.d = 20.0f;
}

// FUNCTION: RALLYTROPHY 0x4780c0
// SYMBOL: ??_GExhaustSmoke@@UAEPAXI@Z
typedef void Generated_4780c0();

// FUNCTION: RALLYTROPHY 0x4780e0
ExhaustSmoke::~ExhaustSmoke()
{
}

// position += delta, with the operand order the original compiled (b + a per component).
inline void MoveBy(Vec3& a, const Vec3& b)
{
    a.x = b.x + a.x;
    a.y = b.y + a.y;
    a.z = b.z + a.z;
}

// Component-wise copy (the original's three load/store pairs).
inline void Set(Vec3& a, const Vec3& b)
{
    a.x = b.x;
    a.y = b.y;
    a.z = b.z;
}

// position -= delta (component-wise, reading the temporary in place).
inline void SubBy(Vec3& a, const Vec3& b)
{
    a.x = a.x - b.x;
    a.y = a.y - b.y;
    a.z = a.z - b.z;
}

// FUNCTION: RALLYTROPHY 0x4780f0
// Ages, moves, damps and fades the particles; dead ones go back to the pool.
void ExhaustSmoke::Update(float dt)
{
    float damp = (float)pow(kDamp, dt);
    Particle* p = particles;
    particles = 0;
    while (p != 0) {
        Particle* next = p->next;
        if (*(int*)&p->age < *(int*)&p->lifetime) {
            Vec3* vel = &p->velocity;
            MoveBy(p->position, *vel * dt);
            vel->x = damp * vel->x;
            vel->y = damp * vel->y;
            vel->z = damp * vel->z;
            p->rotation = dt * p->spin + p->rotation;
            p->size = dt * p->gravity + p->size;
            float ratio = p->age / p->lifetime;
            float alpha;
            if (ratio < kFadeAt) {
                alpha = s_fadeIn * p->alphaScale * ratio;
            } else {
                alpha = (1.0f - ratio) * p->alphaScale * s_fadeOut;
            }
            ((BYTE*)&p->color)[3] = (BYTE)FloatToInt(alpha * 255.0f);
            p->next = particles;
            particles = p;
            p->age = (dt + dt) + p->age;
        } else {
            p->next = g_particlePool.head;
            g_particlePool.head = p;
        }
        p = next;
    }
}

// FUNCTION: RALLYTROPHY 0x478220
// Draws every visible live particle as a rotated camera-facing quad.
// The depth's y term reads through pp and the z and x terms through p->position; that mix decides whether the x term
// is emitted as fld pos.x / fmul m[2] or the reverse.
void ExhaustSmoke::Render(RenderDevice* device, Camera* camera)
{
    if (texture == 0 || particles == 0) {
        return;
    }
    EffectVertex v[4];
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
        Vec3* pp = &p->position;
        float depth = pp->y * m[6] + p->position.z * m[10] + p->position.x * m[2] + m[14];
        if (*(int*)&depth > nearZ && *(int*)&depth < farZ) {
            Vec3 a, b;
            int idx = FloatToInt(p->rotation) & 0x3ff;
            a = *right * (p->size * g_rotationTable[idx].cos) + *up * (p->size * g_rotationTable[idx].sin);
            b = *right * (-p->size * g_rotationTable[idx].sin) + *up * (p->size * g_rotationTable[idx].cos);
            v[0].position = (p->position - a) + b;
            v[1].position = (p->position + a) + b;
            v[2].position = (p->position + a) - b;
            v[3].position = (p->position - a) - b;
            v[0].color = p->color;
            v[1].color = p->color;
            v[2].color = p->color;
            v[3].color = p->color;
            int col = p->frame & 3;
            int row = p->frame >> 4;
            v[0].u = v[3].u = g_uvOffsets16[col * 2] + g_uvCells16[row * 2];
            v[0].v = v[1].v = g_uvOffsets16[col * 2 + 1] + g_uvCells16[row * 2 + 1];
            v[1].u = v[2].u = v[3].u + 0.0625f;
            v[2].v = v[3].v = v[1].v + 0.0625f;
            device->DrawQuad(v, texture, depth);
        }
    }
}

static const float kInv32767 = 1.0f / 32767.0f;

extern "C" void __cdecl RT_Smoke_Grow(void);
extern "C" void __cdecl RT_Smoke_CIpow(void);
extern "C" void __cdecl RT_Smoke_Scale(void);
#pragma comment(linker, "/alternatename:_RT_Smoke_Grow=?Grow@ParticlePool@@QAEXXZ")
#pragma comment(linker, "/alternatename:_RT_Smoke_CIpow=__CIpow")
#pragma comment(linker, "/alternatename:_RT_Smoke_Scale=??DVec3@@QBE?AV0@M@Z")

// FUNCTION: RALLYTROPHY 0x4786a0
// Matches with `2.0f * r3` in the spin (`fadd st,st`; `r3 + r3` leaves pop edi one slot late), velocity copied
// with Set() after `lifetime`, drag kept on the x87 stack (`drag * v->x`), size as `r1 * 0.05f + 0.05f`.
// original: FUN_004786a0
// Evidence: ev_645f0c500e94a3a1dd5ead843a64dde8d1dbb78f7bd7634c30af2623f8e75716.
// History: analysis/history/unk_478020.md
void ExhaustSmoke::Emit(const Vec3* pos, const Vec3* vel, float throttle, float step, float age)
{
    if (!g_particlePool.head) {
        g_particlePool.Grow();
    }
    Particle* p = g_particlePool.head;
    g_particlePool.head = p->next;
    float r1 = rand() * kInv32767;
    float r2 = rand() * kInv32767;
    float r3 = rand() * kInv32767;
    p->age = age;
    Set(p->position, *pos);
    p->size = r1 * 0.05f + 0.05f;
    p->lifetime = 1.0f;
    Set(p->velocity, *vel);
    Vec3* v = &p->velocity;
    p->gravity = r2 * 0.25f + 0.6f;
    p->alphaScale = throttle * 0.15f + 0.1f;
    p->frame = (rand() & 3) | 0x100;
    p->color = 0xffffffff;
    p->rotation = (float)(rand() & 0x3ff);
    p->spin = (1.0f - 2.0f * r3) * 64.0f;
    float drag = (float)pow(kDamp, age);
    v->x = drag * v->x;
    v->y = drag * v->y;
    v->z = drag * v->z;
    p->position -= p->velocity * step;
    p->next = particles;
    particles = p;
    p->size -= step * p->gravity;
}

// Module end: the STL header statics guard and its atexit registration.

// FUNCTION: RALLYTROPHY 0x478840
// SYMBOL: _$E29
typedef void Generated_478840();

// FUNCTION: RALLYTROPHY 0x478860
// SYMBOL: _$E28
typedef void Generated_478860();
