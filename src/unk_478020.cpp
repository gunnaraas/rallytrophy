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

// Float to int with the x87 default rounding (inline assembler, as in the original).
inline int FloatToInt(float f)
{
    int i;
    __asm {
        fld f
        fistp i
    }
    return i;
}

struct SinCos { float cos, sin; };
extern SinCos DAT_00561ec0[1024]; // sin/cos table
extern float DAT_00561b98[]; // 2x2 sprite offsets
extern float DAT_00561cb8[]; // 8x8 sprite cell origins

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

// FUNCTION: RALLYTROPHY 0x478080
ExhaustSmoke::ExhaustSmoke()
{
    flags |= 1;
    int* q = unkb8;
    q[0] = 0;
    q[1] = 0;
    q[2] = 0;
    unkc4 = 20.0f;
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
            p->next = DAT_0056ae90.head;
            DAT_0056ae90.head = p;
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
    Vec3* right = &camera->right;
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
    Vec3* up = &camera->up;
    const float* m = device->GetViewMatrix();
    int nearZ = camera->nearBits;
    int farZ = camera->farBits;
    for (Particle* p = particles; p; p = p->next) {
        Vec3* pp = &p->position;
        float depth = pp->y * m[6] + p->position.z * m[10] + p->position.x * m[2] + m[14];
        if (*(int*)&depth > nearZ && *(int*)&depth < farZ) {
            Vec3 a, b;
            int idx = FloatToInt(p->rotation) & 0x3ff;
            a = *right * (p->size * DAT_00561ec0[idx].cos) + *up * (p->size * DAT_00561ec0[idx].sin);
            b = *right * (-p->size * DAT_00561ec0[idx].sin) + *up * (p->size * DAT_00561ec0[idx].cos);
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
            v[0].u = v[3].u = DAT_00561b98[col * 2] + DAT_00561cb8[row * 2];
            v[0].v = v[1].v = DAT_00561b98[col * 2 + 1] + DAT_00561cb8[row * 2 + 1];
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
#pragma comment(linker, "/alternatename:_RT_Smoke_Scale=??DScenePoint@@QBE?AU0@M@Z")

// NONMATCHING: RALLYTROPHY 0x4786a0
// 405 vs 405 bytes; 3 differing bytes (was 415 / ~260, then 407 / 192): only `pop edi` comes one slot late (after the first
// `fsub [eax]` after the operator* call instead of before it).
// Was: 407 vs 405 bytes; 192 differing bytes (was 415 / ~260). Original scales velocity as `fld st0; fmul [edi]` (drag kept on the x87 stack as an
// expression temp) and interleaves the pos/vel int copies differently; we reload velocity first and use an extra ebp.
// Tried: ScenePoint copies (fld/fst), Vec3 copies, Vec3* v cursor, drag*v / v*drag, pow() repeated per component, double drag.
// original: FUN_004786a0
// Evidence: ev_645f0c500e94a3a1dd5ead843a64dde8d1dbb78f7bd7634c30af2623f8e75716.
// 2026-12-04: float drag with `drag * v->x` (keeps drag on the x87 stack: `fld st0; fmul [edi]` now matches), position copied per
// component (drops the extra lea/ebx/ebp), inline literals instead of kSmoke* statics (fixes fld/fadd operand order). Left: velocity
// copy goes through ecx=edi (extra mov), operator*/push order, a few stack-store schedule differences. Tried ~70 variants: statement
// order permutations, Vec3/ScenePoint/component copies, helper scale fns, double/long double drag, const r locals.
// 2026-12-05 (rung 10): 407/192 -> 405/3. Position and velocity copied with the file's Set() helper, velocity AFTER `lifetime` (stores
// through edi, no `mov ecx,edi`, no forwarding into the drag multiply), size as `r1 * 0.05f + 0.05f` (VC6 factors it to
// the original's fadd 1 / fmul 0.05 but schedules it like the original), alphaScale's 0.1f is the pooled literal 0x4e139c,
// not kDamp. pop edi resisted: tail statement orders, SubBy/-=/ScenePoint/named temps, dummy stores, v reference/pointer.
// 2026-12-05 (math.h f-wrapper sweep): powf instead of (float)pow: 3 -> 26 bytes; not kept.
// 2026-12-06 (rung 10, fresh eyes): still 405/3. Also no effect: plain p->velocity.x per component (no v cursor; 11 differ), named Vec3 temp / const ref / declare-then-assign of the scaled velocity (409/64, 469/300), `(*v) * step`, v->operator*(step), SubBy(position, *v * step) (all 3).
// 2026-12-08 (rung 1, iteration 65-69 levers, ~24 compiles): still 405/3. No effect: block scopes around the drag / position update, `*v * step` / pointer / reference Vec3 targets, SubBy helper, const Particle* p, popped-head local, pow(kDamp, p->age), step copied to a local, tail orders (size before/after the list link: 3, or 53-100 worse), color store moved. `pop edi` stays one slot late.
// 2026-12-08 (rung 2, NOTES 73/74/77/78 levers, ~30 compiles): still 405/3. No effect: int-indexed SubAt/Sub3/SubV helpers for the position update (whole or per component: 3, 9 or 58-66), first-component temps (px/x/dx: 77-103), Damp/Advance/Grav inline helpers, `size = size - ...` forms, SubXY/SubZ split, const-ref temp, update moved after the list link (65). `pop edi` stays one slot late.
void ExhaustSmoke::Emit(const Vec3* pos, const Vec3* vel, float throttle, float step, float age)
{
    if (!DAT_0056ae90.head) {
        DAT_0056ae90.Grow();
    }
    Particle* p = DAT_0056ae90.head;
    DAT_0056ae90.head = p->next;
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
    p->spin = (1.0f - (r3 + r3)) * 64.0f;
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
