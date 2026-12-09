// unk_481390.h carries a partial view of the draw context (and its global) under the same names as unk_4b7a40.h.
#define DrawContext SessionDrawContextView
#define DAT_00581de4 SessionDAT_00581de4
#include "unk_4b3050.h"
#undef DrawContext
#undef DAT_00581de4
#include "unk_4b7a40.h"
#include "unk_4ba440.h"
#include <math.h>
#include "unk_414330.h"
#include "scene_object.h"

static inline int FloatBits(const float& f) { return *(const int*)&f; }
static inline float AbsF(float f) { return (float)fabs(f); }

struct PS { float x,y,z; PS operator*(float) const; };
#pragma comment(linker, "/alternatename:??DPS@@QBE?AU0@M@Z=??DScenePoint@@QBE?AU0@M@Z")
static inline void AddOut(float& px, float& py, float& pz, float* out, const PS& q) { px += q.x; out[0] = px; py += q.y; out[1] = py; pz += q.z; out[2] = pz; }
struct P3 { float x,y,z; };
struct Pod3 { float x, y, z; Pod3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Pod3& operator+=(const PS& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Pod3& operator+=(const ScenePoint& o) { x += o.x; y += o.y; z += o.z; return *this; } };
#pragma comment(linker, "/alternatename:_fun_004b3800=?TriClosest4b@@YAMPAM0000@Z")
#pragma comment(linker, "/alternatename:_fun_004b4090=?SweepSphereEdge@@YADPAM0M0000@Z")
// NONMATCHING: RALLYTROPHY 0x4b3800
// SYMBOL: ?TriClosest4b@@YAMPAM0000@Z
// Tried 2026-11-01: C++-linkage twin gives the original's EH frame; 12 declaration orders no effect (slots follow first use).
// 2026-11-13 pass: 194 -> 103 insns differ (1381 -> 1443 vs 1473 bytes): Sub via S414Vec3 into a ScenePoint diff (EH object), END as float px/py/pz with out-of-line PS operator* (alternatename to ScenePoint's), goto-free Eberly if/else structure with leaf bodies duplicated; paren-regrouped e = (e + e + dist) + c at some leaves stops VC6 merging identical tails (bitmask search). 2026-11-17: both -e>=c leaves as `e = (e + e + dist) + c; t = 1.0f;` -> 100 insns, 1469 bytes. Failed: other leaf orders/regroups, 7 forms of the line-78 leaf, d/e/dist permutations, all d,e,s,t decl orders, SubV/derived-ctor helper (EH state store moves after Sub but doubles). Orig sets EH state after Sub; s/e slots swapped (s needs more refs than e). Remaining: tail-merge pattern at the L_E/-e>=c leaves, s/t/e slot order (orig s,t,e = point,origin,e1 slots; ours e,t,s).
// 2026-12-06 (rung 10, ~25 compiles): 871 -> 41 differing instruction lines (1469 vs 1473 bytes). The hidden-pointer call is
// ScenePoint::operator- (0x414330 returns by value), so `ScenePoint diff = *(ScenePoint*)origin - *(ScenePoint*)point;` sets the EH
// state after the call and loads the arguments before the callee-saved pushes, as the original does (the S414Vec3::Sub spelling of
// 2026-11-13 could not). Left: the det/s/t slots (orig s=[40], det/t=[44], ours swapped: orig s has more references; a separate
// `det` local, `r` for the result, decl orders all merge to the same frame) and one fewer duplicated `e >= 0` fragment than the original.
// 2026-12-08 (rung 2, ~190 compiles incl. two bitmask sweeps): insdiff --norm 43 -> 19 lines (1442 vs 1473 bytes; the byte gap grew because
// more tails merge). ??DPS@@ vs ??DScenePoint@@ is only a name (alternatename), not a different helper. The R(s<0) numer >= denom leaf must be
// written `e = d + d + dist + a` (no parens) so it merges with the last region's t >= denom leaf like the original (jmp 0x4b3ca1); the
// second `e >= 0` group written inverted (`if (e < 0) {-e>=c.. else ..} else {t=0; e=dist}`) restores the original's second e>=0 fragment. Left:
// 3 hunks: the orig keeps the first group's -e>=c leaf inline (second group jumps into it) while ours shares the leaf with another site, and
// the s/e slots (orig s=[0x40], e=[0x48]; ours swapped: refs of e are not what sorts them, extra e refs/`r` result local changed nothing).
float __cdecl TriClosest4b(float* point, float* origin, float* e1, float* e2, float* out)
{
    ScenePoint diff = *(ScenePoint*)origin - *(ScenePoint*)point;
    float a = e1[0]*e1[0] + e1[1]*e1[1] + e1[2]*e1[2];
    float b = e1[0]*e2[0] + e2[2]*e1[2] + e2[1]*e1[1];
    float c = e2[0]*e2[0] + e2[1]*e2[1] + e2[2]*e2[2];
    float d, e, s, t, f8, tmp, numer, denom;
    d = diff.x*e1[0]; d = diff.y*e1[1] + d; d = diff.z*e1[2] + d;
    e = diff.y*e2[1]; e = diff.z*e2[2] + e; e = diff.x*e2[0] + e;
    float dist = diff.y*diff.y; dist = diff.z*diff.z + dist; dist = diff.x*diff.x + dist;
    t = (float)fabs(c*a - b*b);
    s = e*b - d*c;
    f8 = d*b - e*a;
    if (f8 + s <= t) {
        if (s < 0.0f) {
            if (f8 < 0.0f) {
                if (d < 0.0f) {
                    t = 0.0f;
                    {
                        if (-d >= a) { s = 1.0f; e = (d + d + dist) + a; }
                        else { s = -(d / a); e = s * d + dist; }
                    }
                } else {
                    s = 0.0f;
                    {
                        if (e >= 0.0f) { t = 0.0f; e = dist; }
                        else if (-e >= c) { t = 1.0f; e = (e + e + dist) + c; }
                        else { t = -(e / c); e = t * e + dist; }
                    }
                }
            } else {
                s = 0.0f;
                {
                        if (e < 0.0f) {
                            if (-e >= c) { t = 1.0f; e = (e + e + dist) + c; }
                            else { t = -(e / c); e = t * e + dist; }
                        } else { t = 0.0f; e = dist; }
                    }
            }
        } else if (f8 < 0.0f) {
            t = 0.0f;
            if (d >= 0.0f) { s = 0.0f; e = dist; }
            else if (-d >= a) { s = 1.0f; e = (d + d + dist) + a; }
            else { s = -(d / a); e = s * d + dist; }
        } else {
            double inv = 1.0 / t;
            s = (float)(inv * s);
            t = (float)(inv * f8);
            e = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist;
        }
    } else {
        if (s < 0.0f) {
            t = d + b;
            tmp = e + c;
            if (tmp > t) {
                numer = tmp - t;
                denom = (a - (b + b)) + c;
                if (numer >= denom) { s = 1.0f; t = 0.0f; e = d + d + dist + a; }
                else { s = numer / denom; t = 1.0f - s; e = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            } else {
                s = 0.0f;
                if (tmp <= 0.0f) { t = 1.0f; e = (e + e + dist) + c; }
                else if (e >= 0.0f) { t = 0.0f; e = dist; }
                else { t = -(e / c); e = t * e + dist; }
            }
        } else if (f8 < 0.0f) {
            t = e + b;
            tmp = d + a;
            if (tmp > t) {
                numer = tmp - t;
                denom = (a - (b + b)) + c;
                if (numer >= denom) { t = 1.0f; s = 0.0f; e = e + e + dist + c; }
                else { t = numer / denom; s = 1.0f - t; e = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            } else {
                t = 0.0f;
                if (tmp <= 0.0f) { s = 1.0f; e = d + d + dist + a; }
                else if (d >= 0.0f) { s = 0.0f; e = dist; }
                else { s = -(d / a); e = s * d + dist; }
            }
        } else {
            t = ((e + c) - b) - d;
            if (t <= 0.0f) { s = 0.0f; t = 1.0f; e = e + e + dist + c; }
            else {
                denom = (a - (b + b)) + c;
                if (t >= denom) { s = 1.0f; t = 0.0f; e = d + d + dist + a; }
                else { s = t / denom; t = 1.0f - s; e = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            }
        }
    }
    if (out) {
        float px, py, pz;
        px = origin[0]; out[0] = px; py = origin[1]; out[1] = py; pz = origin[2]; out[2] = pz;
        AddOut(px, py, pz, out, *(PS*)e1 * s);
        AddOut(px, py, pz, out, *(PS*)e2 * t);
    }
    return (float)fabs(e);
}

// NONMATCHING: RALLYTROPHY 0x4b3dd0
// Closest point to `point` on the segment from `start` to `start + dir`.
// 257 vs 267 bytes: original sums the dot as y,x,z (VC6 reorders to x,z,y for every source order tried) and
// lays the t >= lengthSq arm out first with a float temp for t / lengthSq.
// 2026-12-06 (rung 10, ~60 compiles): the size gap is a shared call tail. The original pushes `ecx` (= dir, no copy) in the
// t >= lengthSq arm and the operator* temp in the other, then both jump to ONE `mov ecx,esi; call operator+` and a shared copy
// to *out; only the operator* temp sets EH state 1 (no conditional-destruction flag). Ours: separate if/else arms duplicate the
// tail (308 bytes), a ?: over *dir / *dir * t gives 270 bytes but adds a flag byte (state-init store + `mov ecx,1`); named step
// Vec3, const Vec3& to the ?:, Vec3(*dir) arm, reversed ?: all 274-309. The y,x,z dot IS reachable: `float t = rel.y * dir->y;
// t += rel.x * dir->x; t += rel.z * dir->z;` gives the original's fld/fmul order exactly, but then lengthSq compiles z*z first
// (accumulating into the z slot) for every spelling tried (expression, chain, helper, SquaredLength(), 6 term perms), so the
// net differing bytes grow; a Dot3 helper restores lengthSq but puts t back to x,z,y. Not adopted.
// 2026-12-08 (rung 3, ~35 compiles, nothing adopted): the original's arm A is `push ecx (dir); push &ret; jmp` into the shared
// `mov ecx,esi; call operator+`, arm B stores t/lengthSq back to t's slot (fld t; fdiv st,st(1); fstp t; reload; push) where ours emits
// fdivr [t] straight into the arg slot. Failed: `const Vec3*` step (AddrOf helper: 261, no EH state store; named Vec3 + pointer: 255),
// scalar `k = t >= lengthSq ? 1.0f : t / lengthSq` then one operator* (269, push order differs), (double) casts on the division (261),
// k/t as separate named locals (298 or 308), DotInto(float&) / Dot3 helpers (no change). y,x,z t plus any lengthSq term order or
// chain (12 forms) is 255 bytes / 108 diff; x,z,y chain for lengthSq with x,y,z t is 257 / 91 diff (still not exact).
void __cdecl FUN_004b3dd0(const Vec3* point, const Vec3* start, const Vec3* dir, Vec3* out)
{
    Vec3 rel = *point - *start;
    float t = rel.x * dir->x + rel.y * dir->y + rel.z * dir->z;
    if (t <= 0.0f) {
        *out = *start;
        return;
    }
    float lengthSq = dir->x * dir->x + dir->y * dir->y + dir->z * dir->z;
    if (t >= lengthSq)
        *out = *start + *dir;
    else
        *out = *start + *dir * (t /= lengthSq);
}

extern int DAT_00502418[3][2]; // {2,1}, {0,2}, {1,0}: the two axes kept when projecting along axis i

// FUNCTION: RALLYTROPHY 0x4b3ee0
// Point-in-triangle test: drops the axis of the largest normal component and solves p - a = s (b - a) + t (c - a)
// in 2D.
// Use <math.h>'s inline fabsf() for the three magnitudes, not (float)fabs(): it stops `mov ecx,2` being hoisted.
// History: analysis/history/unk_4b3050.md
char __cdecl fun_004b3ee0(float* p, float* n, float* a, float* b, float* c)
{
    int nx = FloatBits(fabsf(n[0]));
    int ny = FloatBits(fabsf(n[1]));
    int nz = FloatBits(fabsf(n[2]));
    int axis = 2;
    if (nx > ny) {
        if (nx > nz)
            axis = 0;
    } else if (ny > nz) {
        axis = 1;
    }
    int u, v;
    if (FloatBits(n[axis]) > 0) {
        u = DAT_00502418[axis][0];
        v = DAT_00502418[axis][1];
    } else {
        u = DAT_00502418[axis][1];
        v = DAT_00502418[axis][0];
    }
    float pu = p[u] - a[u];
    float pv = p[v] - a[v];
    float bu = b[u] - a[u];
    float bv = b[v] - a[v];
    float cu = c[u] - a[u];
    float cv = c[v] - a[v];
    char inside = 0;
    if (AbsF(bu) < 0.0001f) {
        float t = pu / cu;
        if (t >= 0.0f && t <= 1.0f) {
            float s = (pv - t * cv) / bv;
            if (s >= 0.0f && s + t <= 1.0f)
                inside = 1;
        }
    } else {
        float t = (bu * pv - bv * pu) / (cv * bu - cu * bv);
        if (t >= 0.0f && t <= 1.0f) {
            float s = (pu - t * cu) / bu;
            if (s >= 0.0f && s + t <= 1.0f)
                inside = 1;
        }
    }
    return inside;
}

static inline float Dot(const ScenePoint& a, const ScenePoint& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float Length(const ScenePoint& v) { return (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }

// NONMATCHING: RALLYTROPHY 0x4b3470
// 899 vs 902 bytes, frame 0xa0 vs 0x98. The original's EH states are 0,3,4,5,6,8,10,11,13 (ours add 12 and 14): its
// `along` vector is built straight into a named slot and the sums sit in different stack slots; x87 order of the
// length sums and call sequence already agree. Not resolved in ~8 variants of the tail (onAC named/inline, ratio split).
// 2026-12-04: ~40 more forms. Named tc/lf/lc/num float locals (each sqrt in its own statement, `along` named) took it from
// 899/770 differing to 902 (size exact)/489; extra states 12 and 14 remain (the `+` result and the vp-onBC temp). No
// gain: operator- for ab/ap/ac, ab*inv, unnamed along, DivF helper, onBC/along operand swaps (size exact, 498-513).
// 2026-12-05 (rung 10): 489 -> 16 bytes. EH map evidence: the original's 15 states end with onAC as a named local (12/13
// = init/named pair like onBC's 7/8) and ONE temp after it, so the tail is `onAC` named, den = Length(onAC - onBC) as its
// own statement first (called first, copied to scalars), then Length(vp - onBC) / den. The calls name Vec3's free operator*,
// whose class has Length(): lengths via a Length helper. `ScenePoint u;` before the inv line (its EH state splits the
// ab.z store from the length, no fst fusion), dot products as call arguments (fstp [esp]), and every vector declared then
// assigned (`ScenePoint ab; ab = vb;`: ScenePoint's user operator= fixes the frame slots and the load/copy schedule; Vec3's
// implicit one does not). Left: commutative load order at u.x (orig fld st(0); fmul ab.x), the y/z terms of the first dot
// and the x term of the second, and q * ratio (orig fld q). Written operand order, Dot as member/ref/pointer/by value,
// inline dots, double locals (double ratio fixes q * ratio but loads a QWORD 1.0) do not move them; `u.x = ab.x * (1.0f /
// len); float inv = 1.0f / len;` fixes u.x (11 bytes) but is steering.
// 2026-12-06 (rung 10, ~40 compiles, all stay at 16 bytes or get worse): swapping Dot argument order for either dot (VC6
// canonicalises, output identical); inline u.x*ap.x+... sums or named dot floats (71-620 bytes); per-local copy-construct
// (`ScenePoint ap = vp;` etc.) for each of the 15 subsets of ab/ap/f/ac (69-279); u.x = inv * ab.x for one or all three; inv
// removed with `ab.x * (1.0f / len)` x3 or `ab.x / len` (CSE not done: 604-665 bytes, size 898/896). In the original the first
// dot loads u.z, u.y first (u left, ap right) but the x term loads ap.x first; ours reverses the z/y terms.
// 2026-12-08 (rung 1, ~70 compiles, no change, still 16 bytes): the four hunks are all commutative load orders; VC6 canonicalises written order per term (8 per-term Dot orders identical), so they depend on operand kind. `u.x = ab.x * (inv = 1.0f / Length(ab))` does produce the original's `fld st(0); fmul ab.x` (hunk 1 gone) but the named inv spoils later register choice (66 bytes; also in a block, at other decl points). Not working: EdgeVec subclass InvLength() member called x3 (no CSE, 745-898), ScaleInto/Normalize forceinline helpers (16 / 702), Dot3 by-value floats (22), DotP pointers, per-statement double/float partial products inside Dot (55-537), declaration-order swaps of ap/ac/f (84-546), StoreWeights inline helper and double/ratio*q forms for out->x (16).
// 2026-12-08 (rung 7, ~45 compiles, no change kept, still 16 bytes): types re-derived, no real change. `double ratio` (steering) fixes the q * ratio hunk (16 -> 11 with `static const float one` for the y term, 12 without; the QWORD 1.0 then needs a float constant) but leaves hunk 1 plus the u/ap dot load orders (3 hunks); double inv/q/r/den, `inv` assigned inside u.x (61), double-returning Dot/Length helpers (11 / 247), const/assign-declared inv, (double)-cast u.x, u.x/y/z statement orders, o[0..2] and ScenePoint& views of out, named wx/wy temps, q - q*ratio for y: 16 or worse.
// Barycentric weights (out->x, y, z for a, b, c) of the point p inside triangle (a, b, c).
void __cdecl FUN_004b3470(float* a, float* b, float* c, float* p, Vec3Slot* out)
{
    const ScenePoint& va = *(ScenePoint*)a;
    const ScenePoint& vb = *(ScenePoint*)b;
    const ScenePoint& vc = *(ScenePoint*)c;
    const ScenePoint& vp = *(ScenePoint*)p;
    ScenePoint ab;
    ab = vb;
    ab -= va;
    ScenePoint u;
    float inv = 1.0f / Length(ab);
    u.x = ab.x * inv;
    u.y = ab.y * inv;
    u.z = ab.z * inv;
    ScenePoint ap;
    ap = vp;
    ap -= va;
    ScenePoint f;
    f = ap;
    f -= u * Dot(u, ap);
    ScenePoint ac;
    ac = vc;
    ac -= va;
    ac -= u * Dot(ac, u);
    float r = Length(f) / Length(ac);
    float q = 1.0f - r;
    ScenePoint onBC = r * vc + q * vb;
    ScenePoint onAC = r * vc + q * va;
    float den = Length(onAC - onBC);
    float ratio = Length(vp - onBC) / den;
    out->x = q * ratio;
    out->y = (1.0f - ratio) * q;
    out->z = r;
}

// Smaller root of a*u^2 + b*u + c = 0 (the form the sweep solves for the end sphere); false when there is no real root.
static __forceinline bool SmallestRoot(float a, float b, float c, float& u)
{
    float disc = b * b - c * a * 4.0f;
    if (disc <= 0.0f)
        return false;
    float root = (float)sqrt(disc);
    float inv = 0.5f / a;
    u = (root - b) * inv;
    float u2 = (-b - root) * inv;
    if (u2 < u)
        u = u2;
    return true;
}
// NONMATCHING: RALLYTROPHY 0x4b4090
// SYMBOL: ?SweepSphereEdge@@YADPAM0M0000@Z
// 1016 vs 1029 bytes, logic transcribed from the asm (note the end-sphere branch stores the cylinder t, as the original
// does). Open: the original keeps ee/side/b2/t in the dead parameter slots 0x54/0x58/0x64/0x60 (ours pick other slots),
// sets the EH state once as a dword (state 0 store folded away) and orders the dot-product loads differently.
// Sweep of a sphere of radius r from org along dir against the segment a-b (cylinder side, then the end sphere at a).
// On a hit closer than *tBest the sphere centre's contact point is written to hit.
// 2026-12-06 (rung 10, ~55 compiles): 872 -> 83 differing bytes, size 1016 -> 1029 (equal). Only the first ~25 prologue instructions differ now (orig loads b before a and schedules the e/w copies slightly differently; 120 dot-product statement orders, e/w statement and decl orders, ref forms, chained assigns, dot-product orders all stayed at 12 normalised lines). The end sphere is an inline quadratic helper (SmallestRoot: root and 1/a spill to
// memory as in the original; the flat form kept them in x87 registers), and `ScenePoint e, w;` default-constructed then assigned: the two
// adjacent EH state stores fold (the original has no state-0 store; the copy-constructed form kept it and hoisted the argument loads above the pushes).
// 2026-12-06 (rung 10, Sonnet, ~105 compiles, no change): left is scheduling only (original loads b before a, `mov ecx,[b+4]` after the first fsub, e.x fstp between the e.y/e.z int stores) plus ee/side/b2 slot numbering. Tried: direct casts without va/vd, vb/vo reference locals (83), a __forceinline SubInl by value (not inlined: 981/841), float-array copies (797-844), all member-wise copy/subtract orders (best 77, copy x,y,z then subtract x,y,z, not kept: same schedule diff). Not tried: hand operator= store orders, a first use of b before va.
// 2026-12-08 (iteration 75, ~85 compiles, no change kept): 83 stays. Locals wz/wy/wx for w (`float wz = w.z; ... ew = wz*e.z + wy*e.y + wx*e.x`) flip the ew product to the original's `fld w.z; fmul e.z` order (83 -> 77, steering, not kept); operand order, e/w decl order and Dot3 helpers do not. Prologue (b before a, `mov ecx,[b+4]` after the first fsub) unmoved by: x/y/z copy+subtract orders, bx/ax temps (130-824), SubInto helper (852), w-before-e (107). Slots ee/side/b2/t = 0x54/0x58/0x64/0x60 in the original vs 0x60/0x58/0x54/0x64 here: 19 operand-commuting rewrites, SmallestRoot for the cylinder roots, t declared earlier/later and ref-count probes never moved them.
char __cdecl SweepSphereEdge(float* org, float* dir, float r, float* a, float* b, float* tBest, float* hit)
{
    const ScenePoint& va = *(ScenePoint*)a;
    const ScenePoint& vd = *(ScenePoint*)dir;
    ScenePoint e, w;
    e = *(ScenePoint*)b;
    e -= va;
    w = *(ScenePoint*)org;
    w -= va;
    float wd = w.x * dir[0] + w.y * dir[1] + w.z * dir[2];
    float ww = w.z * w.z + w.y * w.y + w.x * w.x;
    float ed = e.x * dir[0] + e.y * dir[1] + e.z * dir[2];
    float ee = e.z * e.z + e.y * e.y + e.x * e.x;
    float dd = dir[1] * dir[1] + dir[0] * dir[0] + dir[2] * dir[2];
    float t = 0.0f;
    float side = ed * ed - dd * ee;
    if (!(AbsF(side) < 0.0001f)) {
        float ew = w.z * e.z + w.y * e.y + w.x * e.x;
        float b2 = 2.0f * (ew * ed - ee * wd);
        float c2 = ee * r * r + ew * ew - ee * ww;
        float disc = b2 * b2 - c2 * side * 4.0f;
        if (disc <= 0.0f)
            return 0;
        float root = (float)sqrt(disc);
        float inv = 0.5f / side;
        t = (root - b2) * inv;
        float t2 = (-b2 - root) * inv;
        if (t2 < t)
            t = t2;
        if (t < 0.0f || !(t < *tBest))
            return 0;
        ScenePoint p = *(ScenePoint*)org;
        p += vd * t;
        p -= va;
        float s = (p.z * e.z + p.y * e.y + p.x * e.x) / ee;
        if (s >= 0.0f && s <= 1.0f) {
            *tBest = t;
            *(ScenePoint*)hit = va;
            *(ScenePoint*)hit += e * s;
            return 1;
        }
    }
    float u;
    if (!SmallestRoot(dd, 2.0f * wd, ww - r * r, u))
        return 0;
    if (u < 0.0f || !(u < *tBest))
        return 0;
    *tBest = t;
    *(ScenePoint*)hit = va;
    return 1;
}

static __forceinline float Row(const ScenePoint& d, const float* m) { return d.x * m[0] + d.y * m[1] + d.z * m[2]; }
// NONMATCHING: RALLYTROPHY 0x4b3050
// 922 vs 997 bytes. Logic decoded from the asm (two copies of the loop, flag-4 and world-position variants). The
// original keeps the mask in a stack slot with `end` in ebx, stores d.z and the dot products through stack temporaries
// (fst/fld) and the cone test as one x87 chain; ours schedules registers differently.
// Bit mask over the draw context's special (shadow caster) nodes: bit i is set when node i, a caster of the same
// layer, reaches `node` (kind 1: always; otherwise its bounding sphere meets the node's sphere or the node's sphere
// lies in the caster's cone). The node's own sphere is its bounds when flag 4 is set, else its world position.
// 2026-12-06 (rung 10, ~30 compiles): 843 -> 691 differing bytes (991 vs 997), 338 -> 44 differing instruction lines. No missing helper:
// the extra code was the sphere radius being read from the node at every use (no `radius` local: `fld/fsub [ecx+0xc4]`), the cone dots
// as one inline row helper Row(d, &m[i]) (a plain expression let VC6 CSE the depth dot into w; the helper keeps the original's separate
// recompute and `fstp`), the final test as `if (u*u + v*v > w*w*K) {} else mask |= bit`, and a `switch (kind) { case 1; case 2 }` in the
// flag-4 loop (dec/je/dec/jne). Left: the original keeps the mask in [esp+0x10] and `end` in ebx (ours: mask in ebx, end reloaded from
// [esp+0x18], frame slots shifted 4); address-taken mask via pointer/array/struct/volatile, declaration order, extra refs: no effect or steering.
// 2026-12-08 (iteration 81, ~30 compiles): 991 vs 997 and 691 unchanged. No effect: end-first load order (end lands in edx, worse), per-branch it/end/mask locals, `<`/swapped compare, const end, late mask init, SetBit(mask&/ptr)/Or(value) helpers (all fold to register or), int mask/bit, extra end refs (early return, in-loop test: worse).
unsigned int __fastcall SpecialsMask(SceneNode* node)
{
    DrawContext* ctx = DAT_00581de4;
    if (ctx == 0)
        return 0;
    SceneNode** it = ctx->specials.m_data;
    unsigned int mask = 0;
    SceneNode** end = ctx->specials.m_end;
    unsigned int bit = 1;
    if (node->flags & 4) {
        for (; it != end; ++it, bit <<= 1) {
            ShadowObject* s = (ShadowObject*)*it;
            if (!(s->id & node->id))
                continue;
            switch (s->kind) {
            case 1:
                mask |= bit;
                break;
            case 2: {
                ScenePoint d = *(ScenePoint*)&s->world.m[12];
                d -= node->boundsA.c;
                float distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                float reach = s->f158 + node->boundsA.d;
                if (distSq < reach * reach) {
                    if (distSq < node->boundsA.d * node->boundsA.d) {
                        mask |= bit;
                    } else {
                        if (FloatBits(Row(d, &s->world.m[8])) & 0x80000000) {
                            float u = (float)fabs(Row(d, &s->world.m[0])) - node->boundsA.d;
                            float v = (float)fabs(Row(d, &s->world.m[4])) - node->boundsA.d;
                            float w = (float)fabs(Row(d, &s->world.m[8])) + node->boundsA.d;
                            if (FloatBits(u) & 0x80000000)
                                u = 0.0f;
                            if (FloatBits(v) & 0x80000000)
                                v = 0.0f;
                            if (u * u + v * v > w * w * 0.33333334f) {} else
                                mask |= bit;
                        }
                    }
                }
            } break;
            }
        }
    } else {
        for (; it != end; ++it, bit <<= 1) {
            ShadowObject* s = (ShadowObject*)*it;
            if (!(s->id & node->id))
                continue;
            if (s->kind == 1) {
                mask |= bit;
            } else {
                ScenePoint d = *(ScenePoint*)&s->world.m[12];
                d -= *(ScenePoint*)&node->world.m[12];
                float distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                float reach = s->f158 + node->boundsA.e;
                if (distSq < reach * reach) {
                    if (distSq < node->boundsA.e * node->boundsA.e) {
                        mask |= bit;
                    } else {
                        if (FloatBits(Row(d, &s->world.m[8])) & 0x80000000) {
                            float u = (float)fabs(Row(d, &s->world.m[0])) - node->boundsA.e;
                            float v = (float)fabs(Row(d, &s->world.m[4])) - node->boundsA.e;
                            float w = (float)fabs(Row(d, &s->world.m[8])) + node->boundsA.e;
                            if (FloatBits(u) & 0x80000000)
                                u = 0.0f;
                            if (FloatBits(v) & 0x80000000)
                                v = 0.0f;
                            if (u * u + v * v > w * w * 0.33333334f) {} else
                                mask |= bit;
                        }
                    }
                }
            }
        }
    }
    return mask;
}


