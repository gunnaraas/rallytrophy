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
// Also resets the shared glow quad (zero normals/second uv set, white colour).
// Fields 0xb8..0xcc are a culling-sphere sub-object set via inline members (`bounds.SetSphere(1.0f)`); flags via a
// BYTE& SetBitOn helper.
// History: analysis/history/unk_46e880.md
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
// 2026-12-08 r9 (no gain, 11 B kept; ~12 compiles): 1.00 is class numbers (same code, vtable slots only) and CityLight::Render (exact) shares no quad idiom (loop-built quad + corner table); colour-store placement (after quad[0].x / after quad[1] start / after quad[3] / loop / reversed order / `g | g<<16` one-liner): 11/11/151/196/11/17-24 B, i.e. the slot ignores source.
// 2026-12-09 slot pass (no gain, 11 B kept): slotmap --lines has no anchors (ebp frame, no esp slots) and per notes the slots are identical; remaining insdiff is quad[0].y/z operand order plus the colour store / quad[3].y int copy schedule, not slot packing.
// Same algorithm and constants (1101 vs 1124 bytes; 614 differing bytes). The positive near-plane branch
// emits the target's unordered-aware status-mask test; alpha storage, stack slots, and quad construction
// still differ.
// Draws the glow quad when the light is in front of the camera and faces it.
// 2026-12-05 (math.h f-wrapper sweep): sqrtf/powf singly: no byte change (11); both: 17; not kept.
// 2026-12-05 (rung 10, after the CityLight ctor went exact with sub-object members): no gain, 11 B kept; ~230 compiles. Vec3-returning sum helpers (`return Vec3(a.x + b.x, ...)`, forceinline/inline/local-return; named temps t/d, repeated calls, chained assigns, 6 statement orders, p+r and r+p): 238+ B at 1158-1175 bytes (real Vec3 temporaries; the original has none). Reference helpers `SetSum(q, p, r)` / `SetDiff(q, p, r)` with `+= u` / `-= u` (operator or AddTo/SubFrom helper, 16 mixes x 4 Dot forms x both operand orders) in the natural quad order: 18 B at 1124 bytes, all x87 operand tie-breaks (Dot x term, r.y + p.y, r.z + p.z, quad[0].y/z += u) plus the quad[3].y int copy two slots early; other statement orders 101+ B. Not tried: inline members on Vec3/EffectVertex themselves (shared headers).
// 2026-12-06 rung 1 (no gain, 11 B kept; ~25 compiles): `x = r.x; x += p.x` copy-then-add per component / Vec3 `= r; += p` on quad[0] and quad[3] (210-219 B), p from Position() per use (262), p filled component-wise (123), p declared before r (139) or before u (127), quad[0].y/z two-step local (207), quad[0] += u before y/z sums (152), u.y/u.z scaled by s (240), r.y/r.z scale forms, quad[3].y r+p, 255.0 double: 11-13 B, same hunks.
// 2026-12-08 rung 1 (no gain, 11 B kept; ~32 compiles): member-call lever: r as `struct RV3 : Vec3` with inline SumX/SumY/SumZ/SubX..Z members (plain `y + p.y`: same 11 B; two-step `float n = y; n += p.y; return n;` called for quad[0] and quad[3]: y/z operand order flips to the original, leaving only integer scheduling = 6 insns but 14 B), plus quad[0].y ta block; Sub members on quad[1]/[2] (10 insns, worse), SumX (20); with the flipped sums the colour store one slot late and quad[3].y copy early (orig copy sits after the quad[1].x p-r sub) ignore source order of colour stores, quad[3].y moves (65/18/37), quad[3].y = Sum - u.y forms (42-64), p declared later (48), p.SumY(r) (16), ta/plain combos for quad[0..1] (12-28), colour expr blocks/forms (same), sums in a block (same).
// 2026-12-08 e3 rung 2 (no gain, 11 B kept; ~55 compiles): indexed-element lever (77): colour stores through `SetCol(int k, c)` (17 B: also flips the Dot x term at +68, colour hunk unchanged; order/partial/pointer forms same), SetY/SetP helpers 11 (no change); indexed two-step `Sum(int k|EffectVertex* q, r, p)` for quad[0]+[3] flips y/z operand order (16 B, 12-14 with u.x/y/z ta/plain/commuted combos, 64 tried), colour stores moved before/inside/after Sum or into Sum 16-184 B. Colour-store slot and quad[3].y copy still ignore source.
// 2026-12-09 rung 5 (no gain, 11 B kept): permute.py 40 rounds x 24 (seed 11) stayed at the baseline score (8 insns, 11 B; its best.cpp only added steering casts/negated ifs), declorder.py found no groups, reorder.py 8 rounds x 24 over 8 blocks: no change from source order.
// 2026-12-09 iteration 115, rung 1b (no gain, 11 B kept; ~10 compiles): quad[2].x written before/after/chained/copied from quad[1].x (11/11/17/11 B: the int-copy slot ignores source); two-step `n = r.y; n += p.y` locals (float/double) for quad[0] and quad[3]: 29-38 B, double better than float but still worse; volatile members and call fence do not apply (remaining hunks are x87 operand order + integer store schedule).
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
