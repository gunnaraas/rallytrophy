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

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

__forceinline void CopyV(Vec3& d, const Vec3& s)
{
    int x = *(const int*)&s.x, y = *(const int*)&s.y, z = *(const int*)&s.z;
    *(int*)&d.x = x;
    *(int*)&d.y = y;
    *(int*)&d.z = z;
}

// 2026-12-19 (iteration 276): the source is the SceneNode (its local matrix 0x20, position 0x14); the struct below reads
// c->local.m[] where it read c->matrix (LightSource view, include/unk_46eec0.h). Old struct (previous commit bed2c18):
#if 0
// fakematch: the volatile stores keep the three translation stores the original overwrites (16 sequential
// load/store pairs, then position x/y on top); a plain copy lets VC6 drop them.
struct TmpLV : public SceneTransform {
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

#endif
// fakematch: the volatile stores keep the three translation stores the original overwrites (16 sequential
// load/store pairs, then position x/y on top); a plain copy lets VC6 drop them.
struct TmpLV : public SceneTransform {
    TmpLV(SceneNode* c) {
        m[0] = c->local.m[0];
        m[1] = c->local.m[1];
        m[2] = c->local.m[2];
        m[3] = c->local.m[3];
        m[4] = c->local.m[4];
        m[5] = c->local.m[5];
        m[6] = c->local.m[6];
        m[7] = c->local.m[7];
        m[8] = c->local.m[8];
        m[9] = c->local.m[9];
        m[10] = c->local.m[10];
        m[11] = c->local.m[11];
        *(volatile float*)&m[12] = c->local.m[12];
        *(volatile float*)&m[13] = c->local.m[13];
        *(volatile float*)&m[14] = c->local.m[14];
        *(volatile float*)&m[15] = c->local.m[15];
        m[12] = c->position.x;
        *(volatile float*)&m[13] = c->position.y;
    }
};

// 2026-12-19 (iteration 276): fakematch: the CityLight's store groups as inline helpers (the inline-helper lever), as the
// exact constructor had them through the Point3 / CullSphere members of the old view (include/unk_46eec0.h `#if 0`). Measured
// on SceneNode: plain stores, Vec3::operator=, SceneBounds::SetOriginSphere (an out-of-line Vec3 assignment here) or a helper
// on the SceneBounds alone move the y store of the position copy or the first flags store (2-38 B); the culling helper needs
// the centre as its own reference (the old CullSphere sub-object began at the centre, 0xb8), the translation copy reads the
// matrix (not translation()) and the clear goes through a float pointer; with all four the constructor is exact.
inline void CopyTranslation(Vec3& d, const SceneTransform& t) { d.x = t.m[12]; d.y = t.m[13]; d.z = t.m[14]; }
inline void ClearTriple(float* p) { p[0] = p[1] = p[2] = 0; }
inline void SetCullSphere(SceneBounds& b, Vec3& centre, float r)
{
    b.flags &= ~2;
    centre.x = 0;
    centre.y = 0;
    centre.z = 0;
    b.d = r;
    b.e = r;
}
inline void EnableCull(SceneBounds& b) { b.flags |= 1; }

// FUNCTION: RALLYTROPHY 0x46eec0
// Shared `CullSphere bounds` (include/unk_46e880.h); every store group is an inline member of its sub-object
// (position14.Set, matrix.translation.Clear, bounds.SetSphere, bounds.Enable); the double flags store is two RMWs
// through inline helpers taking `BYTE&` (ClearBit/SetBitOn); plain float copies of position14.
// History: analysis/history/unk_46eec0.md
// 2026-12-19 (iteration 276): on the SceneNode (EffectBase / LightSource views retired) the four store groups are the file's
// inline helpers above (CopyTranslation, ClearTriple, SetCullSphere(bounds, centre), EnableCull: tagged there); the name copy is the
// std::string the SceneName stands in for (`name = source->name` through SceneName::operator= puts the source address in edx and
// swaps the glow / flare stores, 25 B). Exact, EH unchanged (the SceneNode members are the base constructor's states).
CityLight::CityLight(SceneNode* source, TextureLoader* loader, Sprite* glowSprite, Sprite* flareSprite)
{
    id = 0;
    // fakematch: SceneName (the std::string stand-in) copied as the string it stands for (see above).
    *(std::string*)&name = *(const std::string*)&source->name;
    const SceneTransform* sm = &source->local;
    glow = glowSprite;
    flare = flareSprite;
    local = *sm;
    local.m[12] = source->position.x;
    // fakematch: the int copy of y and the volatile kind store pin `kind = 5` between the y load and store
    // (plain forms or Point3::Set move it and flip a corner fld/fadd order, 6-38 B).
    int ty = *(int*)&source->position.y;
    *(volatile int*)&type = 5;
    *(int*)&local.m[13] = ty;
    local.m[14] = source->position.z;
    SceneNode* above = source->parent;
    if (above) {
        TmpLV tmp(above);
        tmp.m[14] = above->position.z;
        local.Multiply(&tmp);
    }
    CopyTranslation(position, local);
    ClearTriple(&local.m[12]);
    SetCullSphere(boundsA, boundsA.c, 3.0f);
    EnableCull(boundsA);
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
    ScenePoint up = *(ScenePoint*)&local.m[4];
    ScenePoint right = *(ScenePoint*)&local.m[0];
    corner[0] = up * -0.75f;
    corner[3] = up * -0.75f;
    corner[1] = up * 0.75f;
    corner[2] = up * 0.75f;
    corner[0] += right * 1.5f;
    corner[1] += right * 1.5f;
    corner[2] -= right * 1.5f;
    corner[3] -= right * 1.5f;
}

// 2026-12-19 (iteration 276): the constructor on the SceneNode (kind / unk8 = type / id, matrix = local, position14 = position,
// bounds = boundsA's c / d / e / flags, Name() = name, the source's child = its parent). Old definition (previous commit bed2c18):
#if 0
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
        ((SceneTransform*)&matrix)->Multiply(&tmp);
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
#endif

// FUNCTION: RALLYTROPHY 0x46f2e0
// SYMBOL: ??_GCityLight@@UAEPAXI@Z
typedef void Generated_46f2e0();

// FUNCTION: RALLYTROPHY 0x46f300
CityLight::~CityLight()
{
}

#if 0 // 2026-12-22 (iteration 293): no user left (Render scales U in place). Old lines (commit 9d51646):
inline void ScaleVec(Vec3& v, float k)
{
    v.x = k * v.x;
    v.y = v.y * k;
    v.z = v.z * k;
}
#endif

inline float Dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// 2026-12-22 (iteration 293): the length summed x, z, y as statements (the original's order and association in Render's normalise;
// the squared sum is the exact sibling 0x4a0420's `float sq = dir.x * dir.x; sq += dir.z * dir.z; sq += dir.y * dir.y;`, src/unk_49fee0.cpp).
#if 0 // 2026-12-22 (iteration 294): no user left (Render's normalise takes the sqrt of SquaredLengthXZY). Old lines (commit c36370d):
inline float LengthXZY(const Vec3& v)
{
    float sq = v.x * v.x;
    sq += v.z * v.z;
    sq += v.y * v.y;
    return (float)sqrt(sq);
}
#endif

// 2026-12-22 (iteration 294): the squared length in the spelling of the exact sibling Car::PhysicsStep 0x45bc20 (src/unk_45ad10.cpp,
// W5_LengthSqN: x and z squared into locals, then y * y + (x + z)); the same sum, (x + z) + y, as LengthXZY above (x87check: 0 regrouped).
inline float SquaredLengthXZY(const Vec3& v)
{
    float a = v.x * v.x;
    float c = v.z * v.z;
    return v.y * v.y + (a + c);
}

// Rotated texture coordinates of the flare quad: the unit square turned by (c, s) about its centre.
// 2026-12-19 (iteration 275): ms by const reference: both calls pass the same caller variable, so `0.5f - ms` is one
// expression (one CSE temp, one slot: the original's [ebp-0x38] in both calls). Old line:
#if 0
inline void FlareUV(EffectVertex* v, float c, const float& s, float ms)
#endif
inline void FlareUV(EffectVertex* v, float c, const float& s, const float& ms)
{
    v[0].u = 0.5f - c - s;
    v[0].v = 0.5f - ms - c;
    v[1].u = c + 0.5f - s;
    v[1].v = ms + 0.5f - c;
    v[2].u = s + c + 0.5f;
    v[2].v = ms + c + 0.5f;
    v[3].u = s + (0.5f - c);
    v[3].v = c + (0.5f - ms);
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
// 2026-12-09 rung 2 size gap (Sonnet, ~90 compiles): 1747 -> 1758 vs 1767 bytes, differing 1284 -> 374, insdiff --norm 79 -> 46 lines, all plain code. Levers: the near clamp as the sibling's idiom (`float n = nearBits; if (bits(depth) <= bits(n)) depth = n;`: n takes the dead camera slot [ebp+0xc], reproducing the dead store, mov ecx/cmp ecx,eax and mov edx,eax; no helper, no round trip); the normalise through yy/zz copies (`d.x = inv * d.x; d.y = yy * inv; d.z = zz * inv`, inv now popped like the original); ls as `(x*x + z*z) + y*y`; normal stores in x,y,z order; R/U copied with the early `float rx = camera->right.x` before the uv constants and `Vec3 R/U` after them, then `s = size; R.x = s * rx; R.y *= s; R.z *= s`. Left: normal base register (VC6 puts the loop pointer on the 2nd stored member, the original on the 3rd: source order only moves it), U scale `fld st(0); fmul U.x` form (u2/u3 `k` locals 50/56 lines), Dot operand order (the fld lands on the -d temp in every spelling, incl. the sibling's Dot formula), corner-loop fld placement, FlareUV: the original stores -sn to two temps (ms and the second call's arg) and pops it, ours keeps it on the FPU (nsn local / ms parameter / sn = -sn: 102 / 74 / 50 lines). Rejected: ClampMin int helper (81), FloatBits round trip.
// Merge review 2026-12-09: merged without the single-use `zz`/`yy` copies in the normalise and the `rx` duplicate of R.x (steering in a non-exact function): 1750 bytes, insdiff 79 -> 66 (the agent's form: 1758 / 374 differing / 46 lines, a lead if the rest goes exact).
// 2026-12-09 iteration 121 rung 3b (Sonnet, ~65 compiles): re-applied the rung-2 lead (yy/zz, rx: 1758 / 374 differing / 46 lines) and tried on top of it: FlareUV `ms` as a separate parameter (-sn computed at the call), `float nsn = -sn` before the first call or after it, `sn = -sn` between the calls, `0 - sn` / `sn * -1.0f` second argument, `double sn` (1766 bytes, 49 lines, but -sn is then stored as a double), `double cs`; all 8 operand orders of the U scale with and without a `k` local, a member-function ScaleVec, `*=` forms; Dot(-d, axis), nd local, hand-written sums, const Vec3& nd. None beat 46 lines. Finding: the original stores -sn twice (fst A; fstp B) before the first DrawQuad (B = the first call's ms, A = the second call's s), so the 9-byte size gap is the two spills across the call; every spelling here keeps -sn on the FPU or in one slot. Left: that spill pair, `fld st(0); fmul U.x` form of the U scale (VC6 commutes every spelling), Dot operand order, normal base register.
// 2026-12-13 (iteration 134, rung 3b, ~400 compiles incl. sweeps): 1750 -> 1759 vs 1767 bytes, insdiff --norm 66 -> 42 lines (differing bytes 1200 -> 1208). FlareUV takes `const float& s` and an explicit `ms`; caller `float nsn = -sn; FlareUV(quad, cs, sn, nsn); ... FlareUV(quad, cs, -sn, -nsn);`: the second call's s/ms now come from memory like the original. With `float s` by value the first call matches the original exactly (fst A; fstp B) but the second call copies A through ecx into [ebp+8] (47-56 lines, 1768 bytes); const ref drops A (frame 4 bytes small, the original's t2 sits at [ebp-0x38], ours at the dead param slot [ebp+8]). Also tried: 5x4x10 sweep of s/ms by-value/ref/internal x call arg forms (nsn, s2, -sn, -nsn), R/U as Vec3& locals (lever i), s/k locals for U scale, v[3] operand spellings: none beat 42. Left: A spill slot, R/U `fld y; fmul st,st(1)` form, normal base register, int-copy scheduling.
// 2026-12-14 (iteration 145, rung 3b, ~45 compiles): no gain, 1759 / 1208 differing / 42 lines unchanged. Tried: ScaleVec for R too, all four ScaleVec operand spellings, split s/s2 locals for R/U (42 each); R scale through `double s` (135); 1-5 initialised float locals before quad (46, lever s); pointer loop for the quad init (139); 12 random group-order shuffles of the init loop body (47-66); nsn as double (69), second call `-sn, sn` (125) or `nsn, sn` (94). Finding: the original's -sn temp A sits at a normal slot [ebp-0x38] below c (-0x44..-0x3c), our nsn takes the dead device param slot [ebp+8], which is what makes the frame 4 bytes small and shifts every slot; nothing natural keeps it out of [ebp+8].
// 2026-12-14 (iteration 152, rung 3b, ~75 compiles): no gain, 1759 / 1208 differing / 42 lines unchanged. Tried: R/U scale in 7 spellings (size direct, s local, ScaleVec for both: 75-124 insns), Dot operand order (2 argument orders x 14 term spellings in a file-local helper, const-ref/pointer/local -d and axis: Vec3 nd locals grow the frame to 1791-1809), ls in all 6 term orders as one expression and as accumulated sums (best q: x,z,y accumulated: 71 insns but 44 insdiff lines, worse), Vec3::Length/SquaredLength for the normalise, exponent/ang/col/depth spellings, second FlareUV call as (nsn, sn) (1728 bytes, 215). Left: inv popped via `fld mem; fmul st,st(1)` in the normalise (VC6 keeps `fld st(0)` for y/z without yy/zz copies), A spill slot, Dot loads the -d temp first.
// 2026-12-14 (iteration 160, rung 3b, ~35 compiles): no gain, 1759 / 1208 differing / 42 lines unchanged. Tried: R/U scale with s/size/separate t locals and direct camera->up reads (42-138 lines; ScaleVec(U) form is still best), indexed/reference quad-init loops (42), Dot via `const Vec3& nd = -d` as inline sums in 4 term orders and double (45-49, frame grows 24 bytes), ang in 4 spellings (42-50), 5 orders of the eight quad[].position +=/-= statements (52-94). Left: unchanged from iteration 152.
// 2026-12-17 (iteration 256, math-level sweep): cosf at the cos site kept (1208 -> 1204); sinf alone 1204; both 1207; powf: no change.
// 2026-12-18 (iteration 263, ~17 compiles): kept the one-use `ls` folded into inv's sqrt (quality rule; same sum): 1204 differing unchanged
// (1759 / 1767 B), raw insdiff -/+ lines 156 -> 152, --norm 54 -> 50 (a commutative tie in the corner loop's += flips to the original's
// `fld [eax-0x2c]; fadd [edx-0xc]`). Size gap read: the 8 missing bytes are exactly two keep-and-pop sites, the normalise (orig
// `fld d.y; fmul st,st(1)` / `fld d.z; fmul st,st(1)` then `fstp st(0)`) and R.x (orig `fld s; fmul st,st(1)` then `fstp st(0)`):
// in both the original multiplies memory-first and keeps the x87 operand, ours puts the register operand first and consumes it at its
// last use; the same commutative tie as the ls sum (orig x*x first, ours z*z), Dot and depth orders (cf. TraceNodeSweep iteration 263,
// where retyping one unrelated local flipped two product sites). No change: ScaleVec(d, inv) and ScaleVec(d, 1.0f / sqrt(..)) (inlined
// to the same code), `d.y *= inv; d.z *= inv`, `float inv` declared before d, ls as `y*y + (z*z + x*x)` (VC6 still loads z*z first),
// `float s` before R/U (1731 / 1200 but raw 224). Worse: pow(f, exponent) without the e local (1729 / 290 lines: e's memory copy is
// the original's), the near test against camera->nearPlane without nearF (1752 / 161).
// 2026-12-19 (iteration 275, ~45 compiles): 1204 -> 1200 differing (1759 / 1767 B), raw insdiff 152 -> 102, the FRAME NOW MATCHES
// (every slot from -0x10 to -0x54 at the original's offset; c -0x44, depth -0x48, the `0.5f - ms` temp -0x38). Kept, plain code:
// (1) the flare's second call through the same variables (`sn = -sn; nsn = -nsn; FlareUV(quad, cs, sn, nsn);`) with FlareUV's ms by
// const reference: both inline expansions then read one symbol, so `0.5f - ms` is one CSE temp with one slot (the original's -0x38 in
// both calls; ours had the second call's temp in the dead device slot [ebp+8], the frame 4 bytes small and every slot shifted);
// (2) the squared length as statements in the spelling of the exact sibling 0x4a0420 (unk_49fee0.cpp `float sq = dir.x * dir.x;
// sq += dir.z * dir.z; sq += dir.y * dir.y;`): loads x, z, y as the original (152 -> 144 alone; it flips the corner loop's += tie back,
// 4 lines, still a net gain). Header lead (probe with a cast, not kept): the quad normal as one Vec3 store (`quad[i].normal = <axis as
// Vec3>`) puts the init loop pointer on &normal.z as the original (102 -> 72 raw): axis (0x80) is SceneNode::world row 2 and position
// (0x90) the world translation, so CityLight on the real SceneNode (`normal = Forward()`) is the fix; Point3 -> Vec3 members alone
// break the ctor (Vec3's destructor adds EH state). No effect or worse: `d.Length()` and `(y*y + z*z) + x*x` (VC6 loads z, y, x),
// `double inv` (y/z get the original's keep-and-pop but x flips, 1023 B / raw 146 at the old frame; type steering, not kept), the
// exact sibling 0x45bc20's `d.x *= (inv = 1.0f / ..)` (no change), 1/sqrt(sq) written at each use (CSE, same consume), a named `hm`
// in FlareUV (stored, worse), 1-8 unused locals or 1, 2, 3, 5, 8 typedefs before the function (no keep-and-pop; insensitive), FlareUV c / s
// by value or by reference (identical), `quad[i].position = c` (98 lines but the loop pointer moves to position.x), the corner loop's
// `quad[j].position = c` (100 / 1201), ScaleVec(R, size) (102 / 1201), `float s` + ScaleVec(R, s) (106). Left (8-byte size gap): the
// two keep-and-pop sites (normalise y/z `fld d.y; fmul st,st(1)` ... `fstp st(0)` and R.x `fld s; fmul st,st(1)` ... `fstp st(0)`):
// the original keeps every operand in source order there (also U.x `fld st(0); fmul U.x` and the Dot's first two terms), ours puts the
// x87-held value first and consumes it at its last use; then the corner loop fadd tie and the second FlareUV call's push schedule.
// 2026-12-19 (iteration 276, ~6 compiles): CityLight on the real SceneNode (include/unk_46eec0.h): axis (0x80) / position (0x90) are
// Forward() / Position() (world row 2 / translation), and the quad normal is one Vec3 store, `quad[i].normal = Forward();` (was three
// float copies): the init loop pointer is on &normal.z as in the original; raw insdiff 102 -> 68 -/+ lines (70 counting the header
// lines), 1200 differing unchanged (1759 / 1767 B: the 8-byte gap is still the two keep-and-pop sites, every later byte shifted).
// 2026-12-20 (iteration 283, 1 compile): R / U read through camera->Right() / Up() (Camera's row accessors, SceneTransform::Row) instead of
// the CameraAxes view, which is retired (include/view_object.h): 1200 differing, raw insdiff identical (68 -/+ lines), x87check --sym
// --resolve --locals 0 differing events; no byte cost (the iteration-236 note's 1209 was measured before the frame and Row changes).
// 2026-12-22 (iteration 292, ~20 compiles): no gain, 1759 / 1200 differing, raw insdiff 68 unchanged; --resolve --hidden: no call or
// global the original has and we lack (the 8 bytes are the two keep-and-pop sites, no missing code); x87check 0 differing. Reading:
// at every site left the original evaluates commutative operands in source order (normalise `inv * d.x`, `d.y * inv`, `d.z * inv`
// = ScaleVec's order; `s * R.x`; ScaleVec(U)'s `k * U.x`; Step 0x40a850's `ay.x + mn.x` corner updates the same) and pops the held
// value afterwards, ours swaps the pair so the held value is consumed (or, for U.x, loads U.x first). Tried: k = 4, 13, 21, 32, 47,
// 58 typedefs before the function (identical: not the mod-64 symbol tie), ScaleVec(d, 1.0f / sqrt(sq)) (1201 / 72), a file-local
// ScaleVec with `const float& k` for the normalise (1201 / 72), `const float inv`, `const float s` (identical), `#pragma optimize`
// "a" off / "w" on (1741 / 97), "t" off (1494), "y" off (identical).
// 2026-12-22 (iteration 293, ~12 compiles): 1759 / 1200 -> 1767 / 96 differing (size now the original's), raw insdiff 68 -> 40 -/+ lines,
// --norm 50 -> 38; x87check --sym --resolve --locals 0 differing / 0 regrouped, --resolve --hidden empty. Lever (NOTES iteration 293):
// VC6 loads the NEWER leaf of a commutative pair first, a struct field counting from its first DIRECT naming (accesses inside inline
// functions / members do not name it). The original's keep-and-pop sites (x: held value first, y / z: memory first, then `fstp st(0)`)
// are the `v.x *= (k = ..); v.y = v.y * k; v.z = v.z * k;` form (exact sibling Car::PhysicsStep 0x45bc20) over a vector whose y / z
// were not named before: d built and tested through Vec3 operations (`d = Position(); d -= ..; Dot(d, camera->Forward())`), the length
// through an inline x, z, y statement sum (the original's order and association: SquaredLength() regroups it, x87check); R and U scaled
// the same way (`R.x *= (s = size)`, `U.x *= (k = size)`; ScaleVec in `#if 0`). Measured on the way: the normalise alone 1763 / 990,
// + R 1767 / 90 (U through ScaleVec: U.x hunk left), sqrt(d.SquaredLength()) 90 but regrouped (behaviour), d.Length() 96 / 54, one-
// expression (x*x + z*z) + y*y helper 94 / 52 (z loaded first), the statement sum inside the old direct spelling 1204 (y / z named before
// inv). Left: the corner-update schedule after `+= R` (mov / push / fstp placement), Dot(Forward(), -d)'s operand order (the -d temp
// loaded first; both indirect), the sq sum's faddp one push early, one jl target.
// 2026-12-22 (iteration 294, ~46 compiles): 1767 / 96 -> 1767 / 82 differing, raw insdiff 40 -> 30 -/+ lines; x87check --sym --resolve
// --locals 0 differing, --resolve --hidden empty. Kept, in order: (1) `Dot(-d, Forward())`, the argument order of the exact sibling
// CarLight::Render 0x46ea20: the x term loads the -d temporary first as in the original (96 -> 90); (2) a clamped as f is (`< 0` -> 0,
// `> 1` -> 1) and one `a <= 0.001f` return: the original's a < 0 test jumps to that return's cleanup block (VC6 threads the stored 0
// into the test), the jl target now matches (90 -> 89; same behaviour: a < 0 and a <= 0.001 return, a > 1 becomes 1; the rest of the
// body is no longer nested); (3) the corner loop's centre copy as one Vec3 store, `quad[j].position = c;` (the corner fld follows the
// x store, 89 -> 85); (4) the normalise line of Car::PhysicsStep 0x45bc20, `1.0f / (float)sqrt(SquaredLengthXZY(d))` with its
// W5_LengthSqN spelling (x * x, z * z into locals, y * y + (a + c); the same (x + z) + y sum): the sq faddp after the constructor's
// last push (85 -> 82). Left: the first DrawQuad's argument pushes / fstp interleave after `+= R` (two slots), the flare Dot's z / y
// terms (the original loads Forward() first; the argument order moves only the x term; Dot bodies in 12 spellings, by-value / pointer
// helpers, Forward() named in the init loop or not at all: no change or worse), the second flare call's mov / pushes one slot early.
// No gain: LengthXZY bodies (`sq = sq + ..`, sqrtf, `sqrt(sq + y*y)`, one-expression `x*x + z*z` then `+= y*y`: 89-95),
// world.translation() for Position() at any of the four sites (identical), `nsn = -nsn` before `sn = -sn` (1776 / 231), the init loop's
// `quad[i].position = c` (91), the near test as Dot(camera->Forward(), d) (identical), `if (a < 0) return;` early-return forms (217).
// 2026-12-22 (iteration 296, ~40 compiles, nothing kept: 1767 / 82, raw insdiff 30). Refined operand-order rule (NOTES iteration 295)
// applied to the flare Dot: both operands are indirect (the -d temporary through the operator's eax result, Forward() through this).
// Finding: with the init loop's `quad[i].normal = Forward();` removed (probe) the Dot's x term flips to Forward() first, y / z stay
// temporary-first: the loop's inline-only read gives Forward().x (offset 0 of the row) an age, as point 1 says for frame fields, here
// through a this-relative reference too; the y / z terms are the unordered late class. Same 82 / identical Dot: body spellings
// `a.x * b.x + b.y * a.y + b.z * a.z` and CarLight's `(a.y * b.y + a.z * b.z) + b.x * a.x`; `world.Row(2)` / `*(const Vec3*)&world.m[8]`
// for Forward(); Dot(Forward(), -d) (88: x Forward() first, y / z still temporary-first); `quad[0].normal` as the second argument (87:
// frame leaf ranks first at y / z, but it reads the quad copy). Inline locals of b in the helper (`float bz = b.z, by = b.y;`, rule:
// inline locals rank above late fields) DO load Forward().y / .z first, but VC6 hoists both loads ahead of the products (fxch, 1769 /
// 676; one local only 672 / 673; statement-chain form 667): steering, not kept. `const Vec3& nd = -d;` with a written sum copies the
// temporary into the frame (1799 / 792). Typedef counts 1, 3, 6, 9, 14, 19, 24, 29, 35, 40, 45, 50, 55, 61 before ViewDepth: all
// 82 / raw 30 (no tie). Second flare call: `FlareUV(quad, cs, sn, -nsn)` 116, `FlareUV(quad, cs, sn = -sn, nsn = -nsn)` 1776 / 224,
// `sn = -sn; FlareUV(quad, cs, sn, nsn = -nsn);` identical. The two schedule hunks: in both our block issues its integer argument
// work (depth / glow / vtable loads, pushes) one x87 instruction earlier than the original; the x87 streams are identical.
// 2026-12-22 (iteration 299, ~10 compiles, nothing kept: 1767 / 82, raw 30). Dot z / y terms again under the refined rule (an inline-only
// `this` read outranks a named frame leaf): the -d operand is not a frame leaf but the out-of-line operator-() result read through eax, so
// that clause does not apply; naming Forward()'s fields in the init loop (`quad[i].normal.x = Forward().x; ...` in x, y, z or z, y, x
// order: 98 / 99, the loop moves its pointer base) leaves the Dot temporary-first at y / z. Scheduling window: the first DrawQuad's integer
// work starts 2 instructions early with identical instruction streams before it, so a window boundary would be an IL-count fact; IL-only
// respellings before it do not move it: the chained u / v stores split (95 / 114, the hunk stays), `v2 = u2 = 0` split (identical),
// 1-3 redundant parenthesis pairs in ViewDepth (82, 82, 86: the hunk stays).
void CityLight::Render(RenderDevice* device, Camera* camera)
{
    Vec3 d;
    // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
    d.x = position.x;
    d.y = position.y;
    d.z = position.z;
#endif
#if 0 // 2026-12-22 (iteration 293): d is built and tested through Vec3 operations, so its fields are first named at the normalise
      // (NOTES "Iteration 293 (VC6 x87 operand order)"). Old lines (commit 9d51646):
    d.x = Position().x;
    d.y = Position().y;
    d.z = Position().z;
    d -= camera->world.translation();
    float nearF = camera->nearPlane;
    if (d.x * camera->Forward().x + d.y * camera->Forward().y + d.z * camera->Forward().z <= nearF) {
        return;
    }
#endif
    d = Position();
    d -= camera->world.translation();
    float nearF = camera->nearPlane;
    if (Dot(d, camera->Forward()) <= nearF) {
        return;
    }
    const float* m = device->GetViewMatrix();
    // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
    float depth = ViewDepth(m, *(Vec3*)&position) - size;
#endif
    float depth = ViewDepth(m, Position()) - size;
    float n = camera->nearPlane;
    if (*(int*)&depth <= *(int*)&n) {
        depth = n;
    }
#if 0 // 2026-12-18 (iteration 263): ls was a one-use temp. Old lines:
    float ls = (d.x * d.x + d.z * d.z) + d.y * d.y;
    float inv = 1.0f / (float)sqrt(ls);
#endif
#if 0 // 2026-12-19 (iteration 275): the squared length as statements, the spelling of the exact sibling 0x4a0420
      // (src/unk_49fee0.cpp: `float sq = dir.x * dir.x; sq += dir.z * dir.z; sq += dir.y * dir.y;`); it loads x, z, y as
      // the original. Old line:
    float inv = 1.0f / (float)sqrt((d.x * d.x + d.z * d.z) + d.y * d.y);
#endif
#if 0 // 2026-12-22 (iteration 293): the normalise in the exact sibling Car::PhysicsStep 0x45bc20's spelling (src/unk_45ad10.cpp,
      // `vel.x *= (inv = 1.0f / ..); vel.y = vel.y * inv; vel.z = vel.z * inv;`) over LengthXZY(d). Old lines (commit 9d51646):
    float sq = d.x * d.x;
    sq += d.z * d.z;
    sq += d.y * d.y;
    float inv = 1.0f / (float)sqrt(sq);
    d.x = inv * d.x;
    d.y = d.y * inv;
    d.z = d.z * inv;
#endif
    float inv;
#if 0 // 2026-12-22 (iteration 294): the normalise line of the exact sibling Car::PhysicsStep 0x45bc20 (`vel.x *= (inv = 1.0f / (float)sqrt(
      // W5_LengthSqN(vel)));`): the sq sum's faddp now sits after the quad constructor's last push as in the original. Old line (commit c36370d):
    d.x *= (inv = 1.0f / LengthXZY(d));
#endif
    // 2026-12-22 (iteration 309): sqrtf, and Dot(Forward(), -d) at the flare test below (together 68 -> 48 differing, 1767 B; neither
    // alone). Previous lines: commit ce65cf7e.
    d.x *= (inv = 1.0f / sqrtf(SquaredLengthXZY(d)));
    d.y = d.y * inv;
    d.z = d.z * inv;
    EffectVertex quad[4];
    // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
    Vec3 c = *(Vec3*)&position;
#endif
    Vec3 c = Position();
    c -= d * 1.0f;
    for (int i = 0; i < 4; i++) {
        // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
        quad[i].normal.x = axis.x;
        quad[i].normal.y = axis.y;
        quad[i].normal.z = axis.z;
#endif
        quad[i].normal = Forward();
        quad[i].v2 = quad[i].u2 = 0;
        quad[i].position.x = c.x;
        quad[i].position.y = c.y;
        quad[i].position.z = c.z;
        quad[i].color = -1;
    }
    quad[0].u = quad[3].u = quad[0].v = quad[1].v = 0;
    quad[1].u = quad[2].u = quad[2].v = quad[3].v = 1.0f;
    // 2026-12-15 (iteration 236): interim view: the axes as direct Vec3 members of the camera (CameraAxes, include/view_object.h: with
    // camera->Right() / Up() 1209 instead of 1208 differing bytes); was `camera->right` / `camera->up` of the retired Camera field view.
#if 0 // 2026-12-20 (iteration 283): the camera's own row accessors (Camera::Right / Up, SceneTransform::Row); CameraAxes is retired.
      // Old lines (6fad110):
    Vec3 R = ((CameraAxes*)camera)->right;
    Vec3 U = ((CameraAxes*)camera)->up;
#endif
    Vec3 R = camera->Right();
    Vec3 U = camera->Up();
#if 0 // 2026-12-22 (iteration 293): the scale in the same spelling as the normalise above (Car::PhysicsStep 0x45bc20's). Old lines
      // (commit 9d51646):
    float s = size;
    R.x = s * R.x;
    R.y *= s;
    R.z *= s;
#endif
    float s;
    R.x *= (s = size);
    R.y *= s;
    R.z *= s;
#if 0 // 2026-12-22 (iteration 293): U scaled in the same spelling as R (its own `size` read, held on the x87 stack as in the original).
      // Old line (commit 9d51646):
    ScaleVec(U, size);
#endif
    float k;
    U.x *= (k = size);
    U.y *= k;
    U.z *= k;
    quad[0].position -= R;
    quad[0].position += U;
    quad[1].position += R;
    quad[1].position += U;
    quad[2].position += R;
    quad[2].position -= U;
    quad[3].position -= R;
    quad[3].position -= U;
    device->DrawQuad(quad, glow, depth);
    // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
    float f = Dot(*(Vec3*)&axis, -d);
#endif
#if 0 // 2026-12-22 (iteration 294): the arguments in the order of the exact sibling CarLight::Render 0x46ea20 (`float t = Dot(-v, Forward());`,
      // src/unk_46e880.cpp): the x term now loads the -d temporary first as in the original. Old line (commit c36370d):
    float f = Dot(Forward(), -d);
#endif
    float f = Dot(Forward(), -d);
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
#if 0 // 2026-12-22 (iteration 294): a clamped as f is (the same two tests), then one return below 0.001: in the original a < 0 jumps
      // straight to that return's cleanup block (VC6 threads the stored 0 into the 0.001 test), not to the function end; the same
      // behaviour (a < 0 and a <= 0.001 return, a > 1 becomes 1). The block below was nested under this if, one level deeper.
      // Old lines (commit c36370d):
    if (*(int*)&a >= 0) {
        if (*(int*)&a > 0x3f800000) {
            a = 1.0f;
        } else if (a <= 0.001f) {
        return;
        }
#endif
    if (*(int*)&a < 0) {
        a = 0;
    } else if (*(int*)&a > 0x3f800000) {
        a = 1.0f;
    }
    if (a <= 0.001f) {
        return;
    }
        // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
        c = *(Vec3*)&position;
#endif
    c = Position();
    int v = FloatToInt(a * 255.0f) & 0xff;
    DWORD col = (v << 8) | v;
    col = col | (col << 16);
    for (int j = 0; j < 4; j++) {
#if 0 // 2026-12-22 (iteration 294): the centre copied as one Vec3 (operator=): the loop's corner fld now follows the x store as in
      // the original. Old lines (commit c36370d):
        quad[j].position.x = c.x;
        quad[j].position.y = c.y;
        quad[j].position.z = c.z;
#endif
        quad[j].position = c;
        quad[j].position += corner[j];
    }
    quad[0].color = col;
    quad[1].color = col;
    quad[2].color = col;
    quad[3].color = col;
    float rightAngle = (d.z * camera->Right().z + d.y * camera->Right().y + d.x * camera->Right().x) * 0.7f;
    float upAngle = (d.z * camera->Up().z + d.y * camera->Up().y + d.x * camera->Up().x) * 0.7f;
    float ang = rightAngle + upAngle;
    ang = ang * 3.1415927f;
#if 0 // 2026-12-17 (iteration 256, math-level sweep): cosf 1208 -> 1204 differing. Old line:
        float cs = (float)cos(ang) * 0.5f;
#endif
    // 2026-12-22 (iteration 308): cos in the spelling of sin below (82 -> 68 differing, 1767 B). Previous line (`float cs = cosf(ang) * 0.5f;`):
    // commit a913c86d.
    float cs = (float)cos(ang) * 0.5f;
    float sn = (float)sin(ang) * 0.5f;
    float nsn = -sn;
    FlareUV(quad, cs, sn, nsn);
    device->DrawQuad(quad, flare, depth);
#if 0 // 2026-12-19 (iteration 275): the second flare turns the other way through the same two variables (the original
      // spills -sn twice before the first DrawQuad: A = the new sn, B = nsn, and negates B for the second call). Old line:
        FlareUV(quad, cs, -sn, -nsn);
#endif
    sn = -sn;
    nsn = -nsn;
    FlareUV(quad, cs, sn, nsn);
    device->DrawQuad(quad, flare, depth);
}

// Module end: the STL header statics guard and its atexit registration (the stub of this file).

// FUNCTION: RALLYTROPHY 0x46fa50
// SYMBOL: _$E23
typedef void Generated_46fa50();

// FUNCTION: RALLYTROPHY 0x46fa70
// SYMBOL: _$E22
typedef void Generated_46fa70();
