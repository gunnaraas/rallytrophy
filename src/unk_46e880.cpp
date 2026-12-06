// CarLight (0x46e880-0x46eebf): glow sprites of the car lights and their static quad.
// Map: analysis/range-46d830.md section 5.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_46e880.h"
#include <math.h>

// The quad every light draws (original: 0x509420, 0x2c bytes per vertex).
static EffectVertex s_quad[4];

// Static initialiser of s_quad: wrapper (CRT table entry), vector constructor, atexit registration
// and vector destructor thunk.

// FUNCTION: RALLYTROPHY 0x46e880
// SYMBOL: _$E21
typedef void Generated_46e880();

// FUNCTION: RALLYTROPHY 0x46e890
// SYMBOL: _$E18
typedef void Generated_46e890();

// FUNCTION: RALLYTROPHY 0x46e8b0
// SYMBOL: _$E20
typedef void Generated_46e8b0();

// FUNCTION: RALLYTROPHY 0x46e8c0
// SYMBOL: _$E19
typedef void Generated_46e8c0();

// FUNCTION: RALLYTROPHY 0x46e8e0
// Was: 239 vs 239 bytes, 21 differing (was 233/44, 229/83); with a steering reference local for unkc0 only the unkc0/vptr store pair is swapped (4). Older note: the original clears flags bit 1 first and keeps -1 in ecx (colour stores last); ours schedules flags/colour differently. Tried flags|=1 placement x2, colour local, loops (168 B).
// Also resets the shared glow quad (zero normals/second uv set, white colour).
// 2nd pass: no EH frame in the original (ehmap), so no hidden members. Also tried flags local/single store/(flags&~2)|1, flags|=1 and unkc0/unk8 moves, __forceinline quad-reset helper at several positions, 0xfd mask forms: best 64 differing at 227 B (flags|=1 after the quad), none restores the original double flags byte store/ecx colour. Bitfield union (enabled:1, glow:1) with `glow = 0` first and `enabled = 1` at 10 positions: same 64/83 bytes, compiler merges the RMW, no gain.
// 2026-12-04 (rung 3): swept ~450 group orders/helper forms (SetOn/ClearGlow forceinline, flag locals); best 44 differing at 233 B (TEX COL NORM F1 ONES U8 F0 U UV order, colour stores first): -1 reg and byte stores still differ, vtable store stays last.
// 2026-12-05 (rung 10): 233 -> 239 bytes, 44 -> 4 differing. `flags &= ~2` plain plus SetBitOn(flags, 1) through a BYTE& helper (two byte stores, dl reused, colour -1 in ecx, colour stores after `mov eax,esi`); unkc0 cleared through a reference local first (pins its store before the 1.0 group; plain/mem-init `unkc0(0)` sinks it into the zero group); store groups follow source order within a value (ones exp/siz/sca/ra/rb, zeros tex/mir/b8/bc then `or dl,1` at SetBitOn's place, u8). Left: the original stores unkc0 BEFORE the vptr (mem-initializers precede the vptr store in VC6, but `unkc0(0)` is not pinned); tried novtable intermediate base with the clear+unkc0 in its ctor (flags reloaded, 41+ B), ZeroInt member object (c0 lands before the flag store, 18 B), int*/memset/self-> forms (21-86 B). ~4000 compiles, mostly random group interleavings. Merged WITHOUT the reference local (steering, function not exact): plain `unkc0 = 0;` first gives 21 differing; `int& c = unkc0; c = 0;` gives 4.
// 2026-12-05 (rung 10, resumed): exact. The fields at 0xb8..0xcc are a culling-sphere sub-object (float centre, two radii, flags; EffectBase copies the block, 0x4a7621 reads the centre as floats) set through its inline members: `bounds.SetSphere(1.0f)` after `mirror = 0` and `bounds.Enable()` among the quad colour stores (exact after the 1st, 2nd or 3rd; directly after SetSphere or after the 4th colour the two flag RMWs pair up as dl/cl, 241 B; after unk8 340 B). That gives the two flags byte stores and the z store before the vptr store without the BYTE& helper or a reference local (both dropped). CityLight 0x46eec0 has the same clear/set pair (0x46f042).
CarLight::CarLight()
{
    exponent = 1.0f;
    size = 1.0f;
    scale = 1.0f;
    texture = 0;
    mirror = 0;
    bounds.SetSphere(1.0f);
    s_quad[0].color = 0xffffffff;
    bounds.Enable();
    s_quad[1].color = 0xffffffff;
    s_quad[2].color = 0xffffffff;
    s_quad[3].color = 0xffffffff;
    unk8 = 0;
    s_quad[0].normal.x = 0.0f;
    s_quad[0].normal.y = 0.0f;
    s_quad[0].normal.z = 0.0f;
    s_quad[1].normal.x = 0.0f;
    s_quad[1].normal.y = 0.0f;
    s_quad[1].normal.z = 0.0f;
    s_quad[2].normal.x = 0.0f;
    s_quad[2].normal.y = 0.0f;
    s_quad[2].normal.z = 0.0f;
    s_quad[3].normal.x = 0.0f;
    s_quad[3].normal.y = 0.0f;
    s_quad[3].normal.z = 0.0f;
    s_quad[0].v2 = 0.0f;
    s_quad[0].u2 = 0.0f;
    s_quad[1].v2 = 0.0f;
    s_quad[1].u2 = 0.0f;
    s_quad[2].v2 = 0.0f;
    s_quad[2].u2 = 0.0f;
    s_quad[3].v2 = 0.0f;
    s_quad[3].u2 = 0.0f;
}


// FUNCTION: RALLYTROPHY 0x46e9d0
// SYMBOL: ??_GCarLight@@UAEPAXI@Z
typedef void Generated_46e9d0();

// FUNCTION: RALLYTROPHY 0x46e9f0
CarLight::~CarLight()
{
}

// FUNCTION: RALLYTROPHY 0x46ea00
void CarLight::SetSize(float s)
{
    bounds.radiusB = bounds.radiusA = size = s;
}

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


__forceinline void ScaleVec(Vec3& v, float k)
{
    v.x = v.x * k;
    v.y = v.y * k;
    v.z = v.z * k;
}

struct SV3 : Vec3 {
    SV3(const Vec3& o) : Vec3(o) {}
    void operator*=(float s) { x *= s; y *= s; z *= s; }
};

inline float Dot(const Vec3& a, const Vec3& b) { return (a.y * b.y + a.z * b.z) + b.x * a.x; }
// NONMATCHING: RALLYTROPHY 0x46ea20
// 2026-12-03: ta-block for quad[0].y/quad[0].x/quad[1].x: 14/90/124 B, no gain (still 11).
// 2026-12-04 rung 7 (no gain, 11 B kept): ~35 variants on the quad[0].y/z `r+p` vs `p+r` operand order (orig fld r.y; fadd p.y, ours the reverse; CSE temp with quad[3]): source operand order of quad[0]/quad[3] in all 8 combos, AddVec/SubVec forceinline helpers, p/r/u declaration orders, p as const ref / SV3 / POD / Vec3(*(Vec3*)position): output is independent of operand order, others 79-300 B.
// Tried 2026-10-30 night: one float t reused for facing/depth/z, float n copy of near/far bits, ScaleVec/Dot helpers (146->52 insns); still differs: v copy/EH-store schedule, normalise y/z fld order, r.x kept on FPU stack, quad p+r operand order, alpha volatile round trip; operand-order swaps in source had no effect.
// Tried 2026-11-01 re-pass: field-wise quad += u via ta/tb temps, yy/zz plain-local copies in normalise, Dot last term b.x*a.x, r.x+p.x (52->36 insns); ~25 other variants (u scale operand orders, alpha without volatile, prologue v.x split, normalise orders) did not help; still differs: prologue v copy/EH schedule, size kept on FPU for ScaleVec(r)/ScaleVec(u), alpha volatile round trip, colour reg allocation.
// 2026-11-15 r13 pass: u scaled through a local copy `float k = size; ScaleVec(u, k)` (36 -> 35 insns, 1121 -> 1125 bytes; u.y/u.z now `fld y; fmul st,st(1)` like the original); rejected: no-volatile alpha (removes the volatile round trip but 49-54 insns), p/r/u reorder, compound/commuted scale forms, prologue camera/eye refs. Left: v prologue schedule, r.x kept on FPU (`fld s; fmul st,st(1)`), c in ecx/col in eax, volatile round trip.
// 2026-11-17 ws7: ~35 variants no gain (35 insns, 1125 B): prologue v split/hoist/eye ref, p/r/u declaration order, ScaleVec forms (size arg, commuted, *=), colour expr forms, non-volatile alpha (49 insns).
// 2026-11-18: r/u as local `struct SV3 : Vec3` with inline by-value `operator*=(float s)`, `r *= s; u *= size;` (80 -> 66 norm insdiff lines, 1125 -> 1121 B): second vector now holds size on the FPU (fld; fld st(0); fmul). Still differs: x term `fld s; fmul st,st(1)` + pop of held r.x, u.y/u.z `fld y; fmul st,st(1)` + final pop (ours dups st(0) / consumes it), double-param/double-local/const float& /return *this/body operand orders all same or worse.
// 2026-11-18 (rx lead): r copied as Vec3 with float rx = r.x held, `r.x = s * rx; r.y *= s; r.z *= s;` BEFORE `Vec3 p(Position())`, then `float k = size; float k2 = k;` and `u.x = k2 * u.x; u.y = u.y * k; u.z = u.z * k;` (u matches fully; the k2 alias flips the x term to fld-dup form): norm 66 -> 44, raw 70 -> 62, 1121 -> 1129 B. Left: volatile alpha round trip (non-volatile: raw 72), colour reg alloc, quad c/g order. Failed: SV3 r/u variants, k*u.x/u.x*k/size direct (no dup), p declared before r.y/z or after r.x (p loads and EH store misplaced).
// 2026-11-18 ws7-46ea20 round 2 (no gain, 10/16 kept): quad[0].y/z operand order: slots are identical (p.y -0x44, r.y -0x38), plain-copy float locals (py/ry) +1 B and raw 200, r*1.0f/p - -r worse; p/r order in source is canonicalised. Int pair (quad[2].x copy) : double temps on quad[1].x/y/z adds, moving quad[2] statements all worse (raw 20-211).
// 2026-11-18 ws13: 128-compile sweep of plain-copy float locals over {p.y,r.y,p.z,r.z} (16 subsets x 4 operand orders, block around the sums or after Vec3 p): only the empty subset keeps 14 B, others 198-235 B. quad[0].y `ta` block -> plain `s_quad[0].position.y += u.y;` gives 14 -> 11 B (quad[3].y int copy now one x87 gap early instead of two); other += sites 12-18 B. double temps on ta blocks no change. Named sums `float sy = r.y + p.y; float sz = ...` feeding quad[0] and quad[3] (64 variants: declared together/each, both operand orders, sy+u.y / u.y+sy / += / ta): with quad[3] from sy/sz 170-184 B; without 12-14 B. Dead.
// 2026-12-04 rung 10 (no gain, 11 B kept; ~110 compiles): the y/z operand order (orig `fld r.y; fadd p.y`) is NOT source order, declaration order or definition order (p before r.y/r.x: same order, 102-107 B); it flips only for a two-step sum through a float local reused by quad[0] AND quad[3] (`{ n = r.y; n += p.y; s_quad[0].position.y = n; }`, same block for z and for quad[3]; fresh block locals also flip the Dot x term at +68, a reused `n`/one shared local does not). With that plus the quad[0].y ta block all x87 operand orders match (14 B): left is integer scheduling only: the four colour stores one slot late, the quad[3].y int copy four slots early. One-step forms through the local (`n = r.y + p.y`, chained assign) do not flip; mixing two-step in one quad with a plain sum in the other breaks the CSE (210+ B); quad[3] y/z moved earlier in source 150-214 B; named sy/sz two-step 1083 B. The copy slot ignores quad[1..3] forms (ta/plain/operator, 14-22 B) and moves only with quad[0] forms (x two-step 186+ B, u.x ta 1120 B, y ta + z plain 12 B). 1.00 code is identical here (only vtable slots differ). Next: a form that flips y/z without the extra pre-schedule float store (the colour stores matched before the two-step).
// Same algorithm and constants (1101 vs 1124 bytes; 614 differing bytes). The positive near-plane branch
// emits the target's unordered-aware status-mask test; alpha storage, stack slots, and quad construction
// still differ.
// Draws the glow quad when the light is in front of the camera and faces it.
// 2026-12-05 (math.h f-wrapper sweep): sqrtf/powf singly: no byte change (11); both: 17; not kept.
// 2026-12-05 (rung 10, after the CityLight ctor went exact with sub-object members): no gain, 11 B kept; ~230 compiles. Vec3-returning sum helpers (`return Vec3(a.x + b.x, ...)`, forceinline/inline/local-return; named temps t/d, repeated calls, chained assigns, 6 statement orders, p+r and r+p): 238+ B at 1158-1175 bytes (real Vec3 temporaries; the original has none). Reference helpers `SetSum(q, p, r)` / `SetDiff(q, p, r)` with `+= u` / `-= u` (operator or AddTo/SubFrom helper, 16 mixes x 4 Dot forms x both operand orders) in the natural quad order: 18 B at 1124 bytes, all x87 operand tie-breaks (Dot x term, r.y + p.y, r.z + p.z, quad[0].y/z += u) plus the quad[3].y int copy two slots early; other statement orders 101+ B. Not tried: inline members on Vec3/EffectVertex themselves (shared headers).
void CarLight::Render(RenderDevice* device, Camera* camera)
{
    Vec3 v;
    v.x = position[0] - camera->eyePosition.x;
    *(int*)&v.y = *(int*)&position[1];
    *(int*)&v.z = *(int*)&position[2];
    v.y = v.y - camera->eyePosition.y;
    v.z = v.z - camera->eyePosition.z;
    float nearPlane = *(float*)&camera->nearBits;
    float forwardDistance = v.x * camera->forward.x + v.y * camera->forward.y
                          + v.z * camera->forward.z;
    if (forwardDistance > nearPlane) {
        float inv = 1.0f / (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        float zz = v.z;
        float yy = v.y;
        v.x = inv * v.x;
        v.y = yy * inv;
        v.z = zz * inv;
        float t = Dot(-v, Forward());
        float& facing = t;
        if (*(unsigned*)&facing & 0x80000000) {
            return;
        }
        if (*(int*)&facing < 0) {
            facing = 0.0f;
        } else if (*(int*)&facing > 0x3f800000) {
            facing = 1.0f;
        }
        float e = exponent;
        float a = (float)pow(facing, e) * scale + bias;
        if (*(int*)&a < 0) {
            return;
        }
        if (*(int*)&a > 0x3f800000) {
            a = 1.0f;
        } else if (a <= 0.001f) {
            return;
        }
        const float* m = device->GetViewMatrix();
        double d2 = position[2] * m[10];
        t = (float)(d2 + position[1] * m[6]) + position[0] * m[2] + m[14];
        float& depth = t;
        float n = *(float*)&camera->nearBits;
        if (*(int*)&depth > *(int*)&n && (n = *(float*)&camera->farBits, *(int*)&depth < *(int*)&n)) {
            t = depth - size;
            float& z = t;
            n = *(float*)&camera->nearBits;
            if (*(int*)&z <= *(int*)&n) {
                z = n;
            }
            Vec3 r(Right());
            float rx = r.x;
            Vec3 u(Up());
            float s = size;
            r.x = s * rx;
            r.y *= s; r.z *= s;
            float k = size; float k2 = k;
            u.x = k2 * u.x; u.y = u.y * k; u.z = u.z * k;
            Vec3 p(Position());
            double ad = a * 255.0f;
            DWORD g = FloatToInt((float)ad) & 0xff;
            g = g | (g << 8);
            DWORD col = g;
            col |= col << 16;
            s_quad[0].color = col;
            s_quad[1].color = col;
            s_quad[2].color = col;
            s_quad[3].color = col;
            s_quad[0].position.x = r.x + p.x;
            s_quad[0].position.y = r.y + p.y;
            s_quad[0].position.z = r.z + p.z;
            s_quad[0].position.x += u.x;
            s_quad[0].position.y += u.y;
            { float ta = s_quad[0].position.z; ta = ta + u.z; s_quad[0].position.z = ta; }
            s_quad[1].position.x = p.x - r.x;
            s_quad[1].position.y = p.y - r.y;
            s_quad[1].position.z = p.z - r.z;
            s_quad[1].position.x += u.x;
            { float ta = s_quad[1].position.y; ta = ta + u.y; s_quad[1].position.y = ta; }
            { float ta = s_quad[1].position.z; ta = ta + u.z; s_quad[1].position.z = ta; }
            s_quad[2].position.x = p.x - r.x;
            s_quad[2].position.y = p.y - r.y;
            s_quad[2].position.z = p.z - r.z;
            s_quad[2].position -= u;
            s_quad[3].position.x = p.x + r.x;
            s_quad[3].position.y = p.y + r.y;
            s_quad[3].position.z = p.z + r.z;
            s_quad[3].position -= u;
            s_quad[0].v = 0.0f;
            s_quad[1].v = 0.0f;
            s_quad[2].v = 1.0f;
            s_quad[3].v = 1.0f;
            if (mirror == 0) {
                s_quad[0].u = 0.0f;
                s_quad[1].u = 1.0f;
                s_quad[2].u = 1.0f;
                s_quad[3].u = 0.0f;
            } else {
                s_quad[0].u = 1.0f;
                s_quad[1].u = 0.0f;
                s_quad[2].u = 0.0f;
                s_quad[3].u = 1.0f;
            }
            device->DrawQuad(s_quad, texture, z);
        } else {
            return;
        }
    } else {
        return;
    }
}

// Module end: static initialiser pieces of s_quad and the STL guard stub.

// FUNCTION: RALLYTROPHY 0x46ee90
// SYMBOL: _$E28
typedef void Generated_46ee90();

// FUNCTION: RALLYTROPHY 0x46eeb0
// SYMBOL: _$E27
typedef void Generated_46eeb0();
