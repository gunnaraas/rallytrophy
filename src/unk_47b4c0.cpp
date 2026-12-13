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

// FUNCTION: RALLYTROPHY 0x47b4c0
CarEmitterC::CarEmitterC()
{
    budget = 0.0f;
    SetFlag04(1);
    flags |= 2;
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
        boxMin[0] = p->position.x;
        boxMin[1] = p->position.y;
        boxMin[2] = p->position.z;
        boxMax[0] = p->position.x;
        boxMax[1] = p->position.y;
        boxMax[2] = p->position.z;
    } else {
        boxMin[0] = boxMin[1] = boxMin[2] = 0;
        boxMax[0] = boxMax[1] = boxMax[2] = 0;
    }
    while (p != 0) {
        Particle* next = p->next;
        if (*(int*)&p->age < *(int*)&p->lifetime) {
            ((BYTE*)&p->color)[3] = (BYTE)FloatToInt((1.0f - p->age / p->lifetime) * p->alphaScale * 255.0f);
            p->age = dt + p->age;
            AddTo(p->position, p->velocity * dt);
            if (p->position.x > boxMax[0]) {
                boxMax[0] = p->position.x;
            } else if (p->position.x < boxMin[0]) {
                boxMin[0] = p->position.x;
            }
            if (p->position.y > boxMax[1]) {
                boxMax[1] = p->position.y;
            } else if (p->position.y < boxMin[1]) {
                boxMin[1] = p->position.y;
            }
            if (p->position.z > boxMax[2]) {
                boxMax[2] = p->position.z;
            } else if (p->position.z < boxMin[2]) {
                boxMin[2] = p->position.z;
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

// NONMATCHING: RALLYTROPHY 0x47b730
// 2113 vs 2113 bytes, same structure, but stack slots/registers differ (frame 0x208 vs 0x204; the original keeps
// the camera in esi, device in edi, the view matrix only in memory) and several commutative fadd/fmul operand orders are flipped.
// Tried 2026-10-30 night: dropped the alias local for GetViewMatrix (224->170 insns), ~20 variants (camera/device locals, nearZ/farZ hoists, scale=DAT_004e1348, depth term order); still differs: original keeps device in edi/camera in esi before the virtual calls, scale lives on the FPU stack into 0.03f/scale (fld 1.0 / fdiv st,st(1)) and k in the dead camera param slot [ebp+0xc].
// Tried 2026-11-01 re-pass: 0.03125f is the global DAT_004e225c (fld K; fadd v, 170->166 insns, applied); ~25 more variants (volatile or address-taken view/viewB, camera/device locals, nearZ/farZ hoists, double k) did not move edi=device/esi=camera or the memory-resident view pointers; the register allocation follows use counts and no source form changed it.
// Tried 2026-11-13: ScenePoint (not Vec3) for all point locals/temps so the five out-of-line operator* calls are the original's (??DScenePoint), ScenePoint::operator+= added; scale = DAT_004e1348 in the else arm (218 -> 173 insns differ, size 2115 vs 2113). Still differs: device/camera registers (edi/esi at the top), k in the dead camera slot [ebp+0xc], scale kept on the FPU stack (fld/fst), lens copy load schedule, depth term order.
// Tried 2026-11-15 (round 16): removed the stale `Camera* volatile cvol`, else-arm `scale = 1.0f` (immediate store like the original, was DAT_004e1348), `view[2] * pos->x` for the last depth term, farZ read before nearZ (173 -> 161 insns, 2107 vs 2113). Reading `camera->hasLens` into a local before the GetViewMatrix call puts camera in esi and device in edi like the original (rest of the frame then nearly matches, 167 insns by raw offsets) but is an extra early read; not kept. No form found for scale on the FPU stack (fld/fst, fdiv st,st(1)); ternary scale, k=0.03f*(1/scale), decl-order moves, struct/array view pointers did nothing.
// 2026-12-08 (rung 2, Sonnet): the lens block moved into the inline LensView() helper and `k = 0.03f / (hasLens ? (scale = LensView(..)) : (cam = *view, scale = 1.0f))` as one expression: 2106 -> 2113 bytes (size now exact), insdiff --norm 150 -> 74; the lens scale stays on the x87 stack across both arms (fld/fst, fdiv st,st(1), fstp st(0)) with a single scale local. Tried without effect: ternary/if forms of scale alone, k inside the arms, double scale/k, k/scale declared earlier, pos local moved/const, u/v store orders, lens copy store orders (m15/pos first/last), depth term operand orders. Left: top store schedule (v[0] edx copy late), lens copy load rotation, depth fld/fmul operand order, pos spill.
// 2026-12-09 (iteration 117, rung 2b, ~75 compiles): kept only the u/v sum lines after the normal zero stores (2106 bytes, 1585 -> 1438 differing, insdiff --norm 66 -> 62; the original sinks the v[0].v copy store to just before GetViewMatrix). Not kept (steering): `k = 0.03f / (hasLens ? (scale = LensView(..)) : (cam = *view, scale = 1.0f))` with the sums after the normals reaches 2113 bytes, 143 differing, 16 norm lines (leftovers: lens copy load rotation, pos spill one slot early, depth fld/fmul order of the x term). Without assignments inside the ?: arms (helpers returning scale, scale as initializer, IdentityView helper, double scale/k, 0.03f*(1/scale), (float)(0.03/scale), default-then-override, DAT_004e1348 in else) the scale does not stay on the x87 stack; a nested inline (ViewScale calling LensView) spends the inline budget and LensView goes out of line (1774 bytes). Lens copy via memcpy/loop/ptr/reversed pos order, pos local moved into the block or declared outside the loop, depth term spellings: no effect.
// 2026-12-09 (iteration 121, rung 3b, ~45 compiles): on the iteration-117 ternary/LensView variant (2113 bytes) the pos spill is fixed by dropping the loop-top `pos` local: depth reads p->position.*, X87Xform args use &p->position, and `const Vec3* pos = &p->position;` is declared inside the `if (depth in range)` block for the pt/pc copies (143 -> 100 differing bytes, 16 -> 14 norm lines; the lea edi CSE temp is then spilled to the pos slot in the block like the original). Without the ternary the same pos change does nothing (70 lines, 2106 bytes); pos in the block alone or with every other use via pos changes the register ranking (view takes edi, 2118-2120 bytes). Left: lens copy load rotation (first load ecx=[+0x148] vs eax=[+0x144]; every m[] store permutation gives the same schedule) and the x depth term `fld [edi]; fmul view[2]` operand order (x*v2, v2*x, +=, accumulated, double, single-expression, local pointer, non-const view, pos declared before view: all identical). Best variant saved as scratch/best_m_2113_100bytes_14lines.cpp (steering, not kept).
// 2026-12-13 (iteration 125, rung 3, ~50 compiles): rebuilt the 117/121 steered variant (2113 bytes, 100 differing, 14 norm lines) and found that reading the lens matrix through an alias, `const float* L = lens.m;` (or `const float (&L)[16]`) for the t0/t1/t2 translation sums, flips both lens fmul operand orders AND the x depth term order AND the e/f/pc frame slot order: 2113 bytes, 96 differing, 10 norm lines; only the lens copy load rotation is left (ours loads m1,m0,m2 first and interleaves the rest; the original copies in strict source order with a three-register rotation, pos loads bunched after m15). Lens copy forms that did not change it: const float*/reference sources, M pointer destination, Camera reference, int-typed copies, memcpy, volatile source/destination, lens hoisted out of the helper, pos/m15 orders, struct-ref bases. Declaration-order permutations of e/f/pc/q, view as array reference, pp reference in the depth block: no effect. Variant saved as scratch/best_2113_96bytes_10lines.cpp (steering, not kept).
// Draws every live particle as a streak (a quad stretched along its screen-space velocity).
// 2026-12-05 (asm->inline-helper sweep): the three TRANSFORM44 blocks and the CROSS_ASM block as X87Xform/X87Cross calls with direct arguments (no in/out/mat/fwd/pra/prb locals): 1649 -> 1643 bytes, insdiff --norm 199 -> 167 (2107 vs 2113 unchanged); the same calls on the old locals are byte-identical to the macros; TRANSFORM44 dropped.
// 2026-12-06 (rung 10, Sonnet): 2107/1643 -> 2113/290 bytes (same size, insdiff --norm 165 -> 68). Levers: `Vec3* right = &camera->right; Vec3* up = &camera->up;`
// declared at the top (as ExhaustSmoke::Render does) puts camera in esi and device in edi like the original; the lens scale stored through a
// chained `scaleK = scale = ...` (both arms) keeps it on the x87 stack (fst, fdiv st,st(1), fstp st(0): the missing 6 bytes) while k = 0.03f / scaleK;
// 2026-12-06 merge review: the `scaleK = scale = ...` duplicate (2113 bytes, 68 norm lines) was NOT kept: a second copy of scale exists only to steer the x87 stack. Without it the rest of the pass is 2106 bytes, 150 norm lines (from 165), and the three swapped reloc targets are fixed. Lead: a source shape where the lens scale stays on the x87 stack across both arms for 0.03f / scale.
// atlas sums read DAT_00561d78 first (reloccheck had 3 swapped-target findings, now 0); all three depth terms read through p->position (not pos->x); e = t2 + t1; the lens translation rows summed x, z, y; nearBits read before farBits.
// Left: store schedule of the u/v chain (edx copy sits too early), lens copy load order, rows 2/3 of the lens translation load m12 first
// (original m4 first; VC6 canonicalises), pos spill one slot early, e/pc/f frame slot order, ra/rb lea order.
// Merge review 2026-12-08: the ternary form above was NOT merged (assignments inside ?: with a comma operator and a raw view cast; plain if/else with the same LensView helper stays at 150 lines, so the gain is steering for a partial match). Lead: the original keeps the lens scale on the x87 stack across the hasLens join (fld/fst, fdiv st,st(1), fstp st(0)); find a natural form that does that.
void CarEmitterC::Render(RenderDevice* device, Camera* camera)
{
    if (texture == 0 || particles == 0) {
        return;
    }
    Particle* p = particles;
    EffectVertex v[4];
    Vec3* right = &camera->right;
    Vec3* up = &camera->up;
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
    ViewMat cam;
    float scale;
    if (camera->hasLens) {
        ViewMat lens;
        lens.m[0] = camera->lensRot[0];
        lens.m[1] = camera->lensRot[1];
        lens.m[2] = camera->lensRot[2];
        lens.m[3] = camera->lensRot[3];
        lens.m[4] = camera->lensRot[4];
        lens.m[5] = camera->lensRot[5];
        lens.m[6] = camera->lensRot[6];
        lens.m[7] = camera->lensRot[7];
        lens.m[8] = camera->lensRot[8];
        lens.m[9] = camera->lensRot[9];
        lens.m[10] = camera->lensRot[10];
        lens.m[11] = camera->lensRot[11];
        lens.m[15] = camera->lensW;
        lens.m[12] = camera->lensPos[0];
        lens.m[13] = camera->lensPos[1];
        lens.m[14] = camera->lensPos[2];
        cam.SetInverseOf(lens);
        // chained x, z, y like the original (VC6 re-associates the one-line form)
        float t0 = lens.m[12] * lens.m[0];
        t0 += lens.m[14] * lens.m[2];
        t0 += lens.m[13] * lens.m[1];
        cam.m[12] = -t0;
        float t1 = lens.m[4] * lens.m[12];
        t1 += lens.m[14] * lens.m[6];
        t1 += lens.m[13] * lens.m[5];
        cam.m[13] = -t1;
        float t2 = lens.m[8] * lens.m[12];
        t2 += lens.m[14] * lens.m[10];
        t2 += lens.m[13] * lens.m[9];
        cam.m[14] = -t2;
        scale = camera->lensScale;
    } else {
        cam = *(const ViewMat*)view;
        scale = 1.0f;
    }
    float k = 0.03f / scale;
    int nearZ = camera->nearBits;
    int farZ = camera->farBits;
    for (; p; p = p->next) {
        const Vec3* pos = &p->position;
        float depth = p->position.z * view[10];
        depth = p->position.y * view[6] + depth;
        depth = view[2] * p->position.x + depth;
        depth += view[14];
        if (*(int*)&depth > nearZ && *(int*)&depth < farZ) {
            ScenePoint w1, w2, pt;
            X87Xform((float*)&w1, (const float*)pos, view);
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
                X87Cross((float*)&rb, (const float*)&camera->forward, (const float*)&ra);
            }
            ScenePoint pc, q;
            pc.x = pos->x;
            pc.y = pos->y;
            pc.z = pos->z;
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
            v[2].position.x = e.x + pc.x;
            v[2].position.y = e.y + pc.y;
            v[2].position.z = e.z + pc.z;
            v[3].position.x = f.x + pc.x;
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
