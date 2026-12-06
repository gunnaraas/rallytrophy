// CityLight (0x46eec0-0x46fa7f): street-lamp glow and lens flare sprites of the city stages.
// Map: analysis/range-46d830.md section 6.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_47b4c0.h"
#include "unk_474c50.h"
#include "unk_46eec0.h"
#include "scene_object.h"
#include <math.h>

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

__forceinline void CopyV(Vec3& d, const Vec3& s)
{
    int x = *(const int*)&s.x, y = *(const int*)&s.y, z = *(const int*)&s.z;
    *(int*)&d.x = x;
    *(int*)&d.y = y;
    *(int*)&d.z = z;
}

// fakematch: the volatile stores keep the three translation stores the original overwrites (16 sequential
// load/store pairs, then position x/y on top); a plain copy lets VC6 drop them.
struct TmpLV : public ViewMat {
    TmpLV(LightSource* c) {
        m[0] = c->matrix.m[0];
        m[1] = c->matrix.m[1];
        m[2] = c->matrix.m[2];
        m[3] = c->matrix.m[3];
        m[4] = c->matrix.m[4];
        m[5] = c->matrix.m[5];
        m[6] = c->matrix.m[6];
        m[7] = c->matrix.m[7];
        m[8] = c->matrix.m[8];
        m[9] = c->matrix.m[9];
        m[10] = c->matrix.m[10];
        m[11] = c->matrix.m[11];
        *(volatile float*)&m[12] = c->matrix.translation.x;
        *(volatile float*)&m[13] = c->matrix.translation.y;
        *(volatile float*)&m[14] = c->matrix.translation.z;
        *(volatile float*)&m[15] = c->matrix.w;
        m[12] = c->position.x;
        *(volatile float*)&m[13] = c->position.y;
    }
};

// FUNCTION: RALLYTROPHY 0x46eec0
// Was: NONMATCHING, 1044/1044 bytes with 30 differing (history below).
// The original copies the child matrix with 16 strictly sequential ecx load/store pairs and keeps three
// overwritten translation stores. Volatile destination stores preserve those three, and scalar translation
// copies avoid three indirect stores; current candidate is 975/1044 bytes with 630 differing bytes. The
// corner helper still uses a different register schedule.
// Tried 2026-10-31: CopyV int copy for corner stores plus this->corner[k] for corners 1-3 (c only for corner 0) took 101->~19 insns; kind/flags barriers and load permutations done; still differs in EH state store placement (early vs just before Concat), flags/position14 register choice, and x87 operand order of the first corner add.
// Tried 2026-10-31 re-pass: local ViewMat-derived TmpLV with inline copy ctor (EH state 2 now lands before Concat as in the original) and tmp.m[14] stored after it took 19->14 insns; sweeps of flags/position14 load order, glow/flare/matrix store order, volatile tmp stores, and AddRC/AddCR x87 operand helpers did not move the remaining diffs (add esi,0x20 slot, edx/eax roles for position14/flags, first-component fld order of corners 0 and 1).
// Tried 2026-11-15 (r14): 144 load/store/flags-load permutations of the position14 copy, flags written as f/f|1 forms, glow/flare/unk8 store reorders: none below 14 insns (px lands in eax, original edx; the 1 byte size gap is and al,0xfd vs and dl,0xfd).
// 2026-11-17: matrix source pointer hoisted before the glow store (add esi,0x20 hunk fixed, 14 -> 13 insns); remaining hunk: px/pz/py land in eax/ecx/edx, original edx/ecx/eax (dl vs al flags byte = the 1 byte); decl-order, helper, f/g split forms all equal.
// Tried 2026-11-16: position/flags/initial-position inline helpers and interleaved forms; direct-argument CopyPosFlags reaches 12 insns but is still 1043 vs 1044 bytes and 558 differing bytes, so it was not merged.
// 2026-11-18: ~60 compiles, all 534 B / 1043 or worse: 24 load-order x flags-position permutations (flags position is irrelevant, only xzy store order gives 534), member-direct flags (&=/|= forms 534-596), int-typed flags, Point3 struct copy (768), mixed float/int copy, pointer-indexed copy, reuse names; removing the kind/flags volatiles worsens (561/565). Corners already match; only the px/pz/py + flags register hunk remains.
// 2026-12-03: 3 more interleaved px/pz/py + flags orderings (store px before flags load, reversed loads): 534-537 B, no gain; still 1043 vs 1044.
// 2026-12-03 (ehmap): ebp-0x70/-0x64 are LOCAL ScenePoints (up/right), not members; corner[] is now ScenePoint[4] and up/right are `ScenePoint x = *(ScenePoint*)&m[..]` declared after `size = 1.5f` (ScenePoint operator* calls now match): 534 -> 531 differing bytes. Left: flags/px reg roles, EH state-3/4 stores land after the arg pushes, and first fld/fadd operand order of one corner (AddRev accumulator helper tried: no gain).
// 2026-12-03 (loop, rung 2): ~40 new compiles, none better than 1043 B / 16 insns: 24 decl-order permutations of px/pz/py/f (split declare-then-assign), int* / int[3] / unsigned / float copies, interleaved flag stores, g-only volatile, flags loaded first, py-first loads, f|1 direct; tools/reorder.py on the block found no improvement. px stays in eax (original edx), so flags use al (and al,0xfd = 2 bytes vs and dl,0xfd = 3).
// 2026-12-05 (rung 10): 1043 -> 1044 bytes, 536 -> 30 differing. The double flags store is two RMWs through inline helpers taking `BYTE&` (ClearBit/SetBitOn; VC6 does not let a store through an inlined reference kill/be killed by another store, but still forwards the value), with plain float copies of position14 (x/z/y then land in edx/ecx/eax, flags in dl). `bias = 0` before up/right (bias store hunk), and AddTo/SubFrom reference helpers for the corner sums (x87 operand tie-break of corner[0].x). Left: the y store (eax) sinks past both flag stores to just before `mov eax,3.0`; tried ~1500 variants: copy orders/forms (ScenePoint, int, CopyPoint ref/ptr helpers, accessor-returned pointers), flag forms (pointer/Self()/SetTo/one helper merge to one store), placements, clear/unkb8 orders, reorder.py: none pins it.
// 2026-12-05 (rung 10, CullSphere): exact. Loose members b8..cc replaced by the shared `CullSphere bounds` (include/unk_46e880.h) and every store group written as an inline member of its sub-object: `position14.Set(matrix.translation); matrix.translation.Clear(); bounds.SetSphere(3.0f); bounds.Enable();` (Point3::Set/Clear are new). Plain x/y/z copies of position14 leave the y store late whatever the flag form (30 B); Set() alone with BYTE& flag helpers 24 B; all four as members exact. With the members the corner sums are plain ScenePoint `+=`/`-=` (the AddTo/SubFrom and ClearBit/SetBitOn reference helpers are gone; corner[0] and corner[1] must be `+=`, with AddTo there the fld/fadd tie-break flips). ~700 compiles.
CityLight::CityLight(LightSource* source, TextureLoader* loader, Sprite* glowSprite, Sprite* flareSprite)
{
    unk8 = 0;
    Name() = source->Name();
    const LightMatrix* sm = &source->matrix;
    glow = glowSprite;
    flare = flareSprite;
    matrix = *sm;
    matrix.translation.x = source->position.x;
    // fakematch: the int copy of y and the volatile kind store pin `kind = 5` between the y load and store
    // (plain forms or Point3::Set move it and flip a corner fld/fadd order, 6-38 B).
    int ty = *(int*)&source->position.y;
    *(volatile int*)&kind = 5;
    *(int*)&matrix.translation.y = ty;
    matrix.translation.z = source->position.z;
    LightSource* child = source->child;
    if (child) {
        TmpLV tmp(child);
        tmp.m[14] = child->position.z;
        ((LightView*)&matrix)->Concat(tmp);
    }
    position14.Set(matrix.translation);
    matrix.translation.Clear();
    bounds.SetSphere(3.0f);
    bounds.Enable();
    if (loader) {
        if (glow && glow->texture == 0) {
            glow->texture = loader->Load("data/global/flares/cityglow.tga", 0x40);
        }
        if (flare && flare->texture == 0) {
            flare->texture = loader->Load("data/global/flares/cityflare.tga", 0x40);
        }
    }
    exponent = 1.0f;
    scale = 1.0f;
    size = 1.5f;
    bias = 0;
    ScenePoint up = *(ScenePoint*)&matrix.m[4];
    ScenePoint right = *(ScenePoint*)&matrix.m[0];
    corner[0] = up * -0.75f;
    corner[3] = up * -0.75f;
    corner[1] = up * 0.75f;
    corner[2] = up * 0.75f;
    corner[0] += right * 1.5f;
    corner[1] += right * 1.5f;
    corner[2] -= right * 1.5f;
    corner[3] -= right * 1.5f;
}

// FUNCTION: RALLYTROPHY 0x46f2e0
// SYMBOL: ??_GCityLight@@UAEPAXI@Z
typedef void Generated_46f2e0();

// FUNCTION: RALLYTROPHY 0x46f300
CityLight::~CityLight()
{
}

inline void ScaleVec(Vec3& v, float k)
{
    v.x = k * v.x;
    v.y = v.y * k;
    v.z = v.z * k;
}

inline float Dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Rotated texture coordinates of the flare quad: the unit square turned by (c, s) about its centre.
inline void FlareUV(EffectVertex* v, float c, float s)
{
    float ms = -s;
    v[0].u = 0.5f - c - s;
    v[0].v = 0.5f - ms - c;
    v[1].u = c + 0.5f - s;
    v[1].v = ms + 0.5f - c;
    v[2].u = s + c + 0.5f;
    v[2].v = ms + c + 0.5f;
    v[3].u = s + (0.5f - c);
    v[3].v = c + (0.5f - ms);
}

inline EffectVertex* FlareSet(EffectVertex* quad, const Vec3& d, Camera* camera, float& cs, float& sn)
{
    float rightAngle = (d.z * camera->right.z + d.y * camera->right.y + d.x * camera->right.x) * 0.7f;
    float upAngle = (d.z * camera->up.z + d.y * camera->up.y + d.x * camera->up.x) * 0.7f;
    float ang = rightAngle + upAngle;
    ang = ang * 3.1415927f;
    cs = (float)cos(ang) * 0.5f;
    sn = (float)sin(ang) * 0.5f;
    FlareUV(quad, cs, sn);
    return quad;
}

inline float ViewDepth(const float* m, const Vec3& p)
{
    return p.z * m[10] + p.y * m[6] + m[2] * p.x + m[14];
}

// NONMATCHING: RALLYTROPHY 0x46f360
// 1777 vs 1767 bytes. The eye-relative vector follows the target's component load/subtract/store order; separately
// named right/up flare-angle contributions preserve their scale-before-add sequence. Volatile flare intermediates
// remain at different stack slots, and projection, normalization, and UV code still differ.
// Tried 2026-10-30 night: shared float temp/bit-compare for near plane, pos*m operand order, forceinline ScaleVec for normalise and R/U, Vec3 d*inv, double inv, quad normal x,y,z order, local declaration order (204 insns, only the inline inv multiply changed); still differs: original keeps inv on the FPU stack (fld y; fmul st,st(1)), frame is 4 bytes larger (extra 8-byte slot before depth), depth/near compare via [ebp+0xc] float copy, return-path layout.
// Tried 2026-11-01 re-pass: 17 more variants (depth operand order pos*m, sqrt as double 1.0/ls, volatile/shared nearZ, nearZ in dead camera param slot, sign-test branch flip, dead float/volatile locals for the extra frame slot); none under 204 insns differ. The 4-byte larger frame and nearZ in [ebp+0xc] are not reproduced; permuter not run (far over 10 insns).
// 2026-11-13 pass: 205 -> 190 insns differ (1777 -> 1765 vs 1767 bytes): c -= ScenePoint operator*(1.0f) (0x40b0c0, call now matches), per-component corner positions then += corner[j], int dz copy for the near clamp. Remaining: nearZ dead store to [ebp+0xc] + 4-byte larger frame, inv kept on the FPU stack, R/U scale (size loaded once, fstp st(0)), angle math with DrawQuad args pushed early, return-path layout of the f sign test.
// 2026-11-15 pass: 190 -> 179 insns differ (1765 vs 1767): everything after the alpha clamp nested under if (bits(a) >= 0) with the else-if return kept; sibling forms (sign test nested, a>0.001 nest, per-component R/U scale, Dot/depth operand swaps, d*=inv variants) were equal or worse.
// 2026-12-05 (math.h f-wrapper sweep): sqrtf/powf/cosf/sinf, each single or all: 1198 -> 1199 bytes, 303 -> 307 insdiff lines; not kept.
// 2026-12-06 rung 10 (Sonnet): 1198 -> 444 differing bytes (1765 -> 1758 vs 1767), insdiff --norm 280 -> 132 lines. Levers: the near-plane compare reads the near bits through an inlined by-value helper `FloatBits(*(float*)&camera->nearBits)` (its param temp lands in the dead camera slot [ebp+0xc], reproducing the dead store, the mov ecx/cmp ecx,eax and mov edx,eax of the clamp); the view-matrix depth in a ViewDepth(m, p) helper; ls as one expression; R copied per component (x through the FPU, so ScaleVec's first multiply becomes `fld k; fmul st,st(1)` as in the original); inv as double with a float copy for x (original keeps inv on the FPU stack and pops it); the volatile on FlareUV's `ms` removed (CSE temps now match). Left: z/y operand order of the depth sum (VC6 commutes every source spelling), normal store order x,y,z (source order has no effect), R.y/R.z operand order, hoisting of the -sn temp across the first DrawQuad (the original computes -sn once before DrawQuad #1 and keeps it in a param temp; `float nsn = -sn` before the first call gave 1762 bytes but the same insdiff count).
// 2026-12-06 merge review: the two steers above (the FloatBits(*(float*)&nearBits) round trip and `double inv` + `float k`) were NOT kept: no steering in an inexact function. Without them (nearZ int copy, float inv) the rest of the pass is 1747 vs 1767 bytes, 1284 differing, but insdiff --norm 305 -> 159 lines; the untagged volatile on FlareUV's ms is gone.
void CityLight::Render(RenderDevice* device, Camera* camera)
{
    Vec3 d;
    d.x = position.x;
    d.y = position.y;
    d.z = position.z;
    d -= camera->eyePosition;
    float nearF = *(float*)&camera->nearBits;
    if (d.x * camera->forward.x + d.y * camera->forward.y + d.z * camera->forward.z <= nearF) {
        return;
    }
    const float* m = device->GetViewMatrix();
    float depth = ViewDepth(m, *(Vec3*)&position) - size;
    int dz = *(int*)&depth;
    int nearZ = camera->nearBits;
    if (dz <= nearZ) {
        *(int*)&depth = nearZ;
    }
    float ls = d.x * d.x + d.z * d.z + d.y * d.y;
    float inv = 1.0f / (float)sqrt(ls);
    d.x *= inv;
    d.y *= inv;
    d.z *= inv;
    EffectVertex quad[4];
    Vec3 c = *(Vec3*)&position;
    c -= *(Vec3*)&(*(ScenePoint*)&d * 1.0f);
    for (int i = 0; i < 4; i++) {
        quad[i].normal.x = axis.x;
        quad[i].normal.z = axis.z;
        quad[i].normal.y = axis.y;
        quad[i].v2 = quad[i].u2 = 0;
        quad[i].position.x = c.x;
        quad[i].position.y = c.y;
        quad[i].position.z = c.z;
        quad[i].color = -1;
    }
    quad[0].u = quad[3].u = quad[0].v = quad[1].v = 0;
    quad[1].u = quad[2].u = quad[2].v = quad[3].v = 1.0f;
    Vec3 R;
    R.x = camera->right.x;
    R.y = camera->right.y;
    R.z = camera->right.z;
    Vec3 U = camera->up;
    ScaleVec(R, size);
    ScaleVec(U, size);
    quad[0].position -= R;
    quad[0].position += U;
    quad[1].position += R;
    quad[1].position += U;
    quad[2].position += R;
    quad[2].position -= U;
    quad[3].position -= R;
    quad[3].position -= U;
    device->DrawQuad(quad, glow, depth);
    float f = Dot(*(Vec3*)&axis, -d);
    if (*(unsigned*)&f & 0x80000000) {
        return;
    }
    if (*(int*)&f < 0) {
        f = 0;
    } else if (*(int*)&f > 0x3f800000) {
        f = 1.0f;
    }
    float e = exponent;
    float a = (float)pow(f, e) * scale + bias;
    if (*(int*)&a >= 0) {
        if (*(int*)&a > 0x3f800000) {
            a = 1.0f;
        } else if (a <= 0.001f) {
        return;
        }
        c = *(Vec3*)&position;
        int v = FloatToInt(a * 255.0f) & 0xff;
        DWORD col = (v << 8) | v;
        col = col | (col << 16);
        for (int j = 0; j < 4; j++) {
            quad[j].position.x = c.x;
            quad[j].position.y = c.y;
            quad[j].position.z = c.z;
            quad[j].position += *(Vec3*)&corner[j];
        }
        quad[0].color = col;
        quad[1].color = col;
        quad[2].color = col;
        quad[3].color = col;
        float rightAngle = (d.z * camera->right.z + d.y * camera->right.y + d.x * camera->right.x) * 0.7f;
        float upAngle = (d.z * camera->up.z + d.y * camera->up.y + d.x * camera->up.x) * 0.7f;
        float ang = rightAngle + upAngle;
        ang = ang * 3.1415927f;
        float cs = (float)cos(ang) * 0.5f;
        float sn = (float)sin(ang) * 0.5f;
        FlareUV(quad, cs, sn);
        device->DrawQuad(quad, flare, depth);
        FlareUV(quad, cs, -sn);
        device->DrawQuad(quad, flare, depth);
    }
}

// Module end: the STL header statics guard and its atexit registration (the stub of this file).

// FUNCTION: RALLYTROPHY 0x46fa50
// SYMBOL: _$E23
typedef void Generated_46fa50();

// FUNCTION: RALLYTROPHY 0x46fa70
// SYMBOL: _$E22
typedef void Generated_46fa70();
