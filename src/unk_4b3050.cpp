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
// 2026-12-09 (rung 3, ~130 compiles): 1442 -> 1473 bytes (original size), 832 -> 90 differing, insdiff --norm 15 -> 4 lines. Levers: (1) both
// `s = 0; if (e >= 0) ... else ...` groups written `else { t = 1.0f; if (-e >= c) { e = ... } else { t = -(e / c); ... } }` (the t = 1.0f store
// ahead of the compare changes VC6's tail-merging so both groups keep their own e >= 0 fragment, as the original); (2) the result in a separate
// `r` (the original's e slot is then shared with r: e's slot is right); (3) fakematch: `s *= (float)inv; t = f8 * (float)inv;` (VC6 does not round at
// the cast, so the code equals the double product; it just keeps inv in the register: 9 -> 4 lines). Left: s/t slots swapped (orig s=[0x40], t=[0x44]; a
// separate tmp0/numer for the `t = d + b` / `numer` temporaries swaps them but adds a 4-byte frame slot) and the group leaf's `mov t,1.0` sits before the compare.
// Failed: leaf order/paren sweeps (64 combos), compare spellings, g1/g2 plain/inverted/swapped-arm combos, decl orders (24), det local, inverted-arm forms.
// Merge review 2026-12-09: merged (1) and (2) (1475 bytes, insdiff 15 -> 9). NOT merged: (3), the `(float)inv` casts (1473 = size, 90 differing, 4 lines): steering that also changes source semantics; only for an exact match.
// 2026-12-13 (iteration 133, rung 3b, ~42 compiles): no change (1475 bytes, insdiff --norm 9 lines). Remaining diff is the s/t slot swap (orig s=[0x40], t=[0x44]: s needs a strictly higher web count than t; t has 24 defs vs s 19 in the source) plus the group leaf `mov t,1.0` before the compare. Failed: separate locals for the `t = d + b`/`e + b`/`(e+c)-b-d` temporaries (+1 frame slot each), s computed before/after t/f8 (slots unchanged), hoisting `s = 1.0f` ahead of the -d >= a compares (same size, 8 lines, slots still swapped), t=1.0f moved into the leaf or after r (either or both groups: 1437-1529 bytes), goto into a shared leaf (+30 bytes), merging the duplicated s=0 groups with `f8 < 0 && d < 0` (1431 bytes, orig keeps the duplicates), copies of s/t in the out block, removing t stores (probe only). Steered best stays the (float)inv variant: scratch/steered_best.cpp (1473 bytes, 90 differing, 4 lines).
float __cdecl TriClosest4b(float* point, float* origin, float* e1, float* e2, float* out)
{
    ScenePoint diff = *(ScenePoint*)origin - *(ScenePoint*)point;
    float a = e1[0]*e1[0] + e1[1]*e1[1] + e1[2]*e1[2];
    float b = e1[0]*e2[0] + e2[2]*e1[2] + e2[1]*e1[1];
    float c = e2[0]*e2[0] + e2[1]*e2[1] + e2[2]*e2[2];
    float d, e, s, t, f8, tmp, numer, denom, r; // r: the squared distance (separate from e)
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
                        if (-d >= a) { s = 1.0f; r = (d + d + dist) + a; }
                        else { s = -(d / a); r = s * d + dist; }
                    }
                } else {
                    s = 0.0f;
                    {
                        if (e >= 0.0f) { t = 0.0f; r = dist; }
                        else {
                            t = 1.0f;
                            if (-e >= c) { r = (e + e + dist) + c; }
                            else { t = -(e / c); r = t * e + dist; }
                        }
                    }
                }
            } else {
                s = 0.0f;
                {
                        if (e >= 0.0f) { t = 0.0f; r = dist; }
                        else {
                            t = 1.0f;
                            if (-e >= c) { r = (e + e + dist) + c; }
                            else { t = -(e / c); r = t * e + dist; }
                        }
                    }
            }
        } else if (f8 < 0.0f) {
            t = 0.0f;
            if (d >= 0.0f) { s = 0.0f; r = dist; }
            else if (-d >= a) { s = 1.0f; r = (d + d + dist) + a; }
            else { s = -(d / a); r = s * d + dist; }
        } else {
            double inv = 1.0 / t;
            s = (float)(inv * s);
            t = (float)(inv * f8);
            r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist;
        }
    } else {
        if (s < 0.0f) {
            t = d + b;
            tmp = e + c;
            if (tmp > t) {
                numer = tmp - t;
                denom = (a - (b + b)) + c;
                if (numer >= denom) { s = 1.0f; t = 0.0f; r = d + d + dist + a; }
                else { s = numer / denom; t = 1.0f - s; r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            } else {
                s = 0.0f;
                if (tmp <= 0.0f) { t = 1.0f; r = (e + e + dist) + c; }
                else if (e >= 0.0f) { t = 0.0f; r = dist; }
                else { t = -(e / c); r = t * e + dist; }
            }
        } else if (f8 < 0.0f) {
            t = e + b;
            tmp = d + a;
            if (tmp > t) {
                numer = tmp - t;
                denom = (a - (b + b)) + c;
                if (numer >= denom) { t = 1.0f; s = 0.0f; r = e + e + dist + c; }
                else { t = numer / denom; s = 1.0f - t; r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            } else {
                t = 0.0f;
                if (tmp <= 0.0f) { s = 1.0f; r = d + d + dist + a; }
                else if (d >= 0.0f) { s = 0.0f; r = dist; }
                else { s = -(d / a); r = s * d + dist; }
            }
        } else {
            t = ((e + c) - b) - d;
            if (t <= 0.0f) { s = 0.0f; t = 1.0f; r = e + e + dist + c; }
            else {
                denom = (a - (b + b)) + c;
                if (t >= denom) { s = 1.0f; t = 0.0f; r = d + d + dist + a; }
                else { s = t / denom; t = 1.0f - s; r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            }
        }
    }
    if (out) {
        float px, py, pz;
        px = origin[0]; out[0] = px; py = origin[1]; out[1] = py; pz = origin[2]; out[2] = pz;
        AddOut(px, py, pz, out, *(PS*)e1 * s);
        AddOut(px, py, pz, out, *(PS*)e2 * t);
    }
    return (float)fabs(r);
}

// FUNCTION: RALLYTROPHY 0x4b3dd0
// Exact 2026-12-08 (rung 2): the vector is ScenePoint (cast from the Vec3 params), t is summed y,x,z as a += chain, `t = t / lengthSq`
// is a plain statement, and the direction components are read into locals z,y,x before lengthSq.
// Closest point to `point` on the segment from `start` to `start + dir`.
// History: analysis/history/unk_4b3050.md
void __cdecl FUN_004b3dd0(const Vec3* point, const Vec3* start, const Vec3* dir, Vec3* out)
{
    // Vec3 params cast to ScenePoint: the original's vector class has the out-of-line operators 0x414330/0x40b0c0/0x419f00.
    const ScenePoint& P = *(const ScenePoint*)point;
    const ScenePoint& S = *(const ScenePoint*)start;
    const ScenePoint& D = *(const ScenePoint*)dir;
    ScenePoint& O = *(ScenePoint*)out;
    ScenePoint rel = P - S;
    float t = rel.y * D.y;
    t += rel.x * D.x;
    t += rel.z * D.z;
    if (t <= 0.0f) {
        O = S;
        return;
    }
    float dz = D.z, dy = D.y, dx = D.x;
    float lengthSq = dx * dx + dy * dy + dz * dz;
    if (t >= lengthSq)
        O = S + D;
    else {
        t = t / lengthSq;
        O = S + D * t;
    }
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
// 2026-12-09 (iteration 115, rung 1b, ~60 compiles, no change kept, still 16 bytes): combining levers (c)+(a) reaches 6 differing bytes / 0 insdiff --norm lines: `double ratio` + a file-scope `static const float one = 1.0f` for the y term (hunk 2, 16 -> 11) and `double inv = 1.0f / Length(ab); u.x = ab.x * (float)inv;` (hunk 1, 11 -> 6; y/z keep `* inv`). All steering, so not kept. The last 6 bytes are three commutative load orders (u.z*ap.z, u.y*ap.y, u.x*ac.x: original loads u first, ours the other operand); all Dot term orders/arg orders, named dot floats, Dot(..)*u, per-field subtracts leave them or break the function (477-607).
// 2026-12-13 (iteration 129, rung 3b, ~40 compiles, no change kept, still 16 bytes): reproduced the 6-byte steered variant (scratch/six.cpp: double inv + (float)inv at u.x, double ratio, file-scope `one`; insdiff --norm 0 lines) and attacked the last 3 load orders with levers (i)/(j): const ScenePoint& / pointer views of u or ap or both (Dot, DotP by pointer, either arg order), u declared after ap, ap declared before ab, copies of ap into floats, per-term u.z/u.y statement orders, forceinline/reversed/accumulated Dot, named dot temp: all 12 raw insdiff lines or worse (23-139). Plain float hunks: inv as const float& and ab through a pointer leave hunk 1; q/ratio references or swaps leave hunk 2.
// 2026-12-13 (iteration 130, rung 3b, ~45 compiles, no change kept, still 16 bytes): re-applied the 6-byte steered lead (saved as scratch/steered_6bytes.cpp: double inv + (float)inv, double ratio, file-scope one; 6 bytes, 0 insdiff --norm lines, 3 raw load-order lines) and tried to produce ap/ac differently for the last 3 load orders: volatile store barriers on ap.x/y/z in every subset (8-29 bytes, never the original order), on ac.x/y/z (906 bytes, 420+), Sub3 derived-ctor ap, per-field subtracts, forceinline SubTo helpers (copy+subtract or per-field) for ap/ac/both, `ap = vp - va` (865-691, size 865-886), u as const ref, ap as const ref, Dot arg swaps, (float)inv or (float)(ab*inv) on u.y/u.z (20-68). Only the u.x double-cast moves its own term; ap/ac producers all change the frame or are neutral. Left: u.z*ap.z, u.y*ap.y, u.x*ac.x load order.
// 2026-12-13 (iteration 131, rung 3b, ~270 compiles): lever (n) enumerated on the 6-byte steered lead (scratch/steered_6bytes.cpp), per dot site: Dot as helper with expression or accumulated sum (float and double accumulators, head/tail/parenthesised groupings, (double) first term), all 6 term permutations, both argument orders, inline and __forceinline. Expression forms of any term/arg order give exactly the 6-byte result at both sites (VC6 canonicalises them); at the ac site 12 of 24 expression variants break it (387 bytes); every accumulated or grouped form changes the frame (190-616 bytes, insdiff 32+ lines). The load order of u.z*ap.z, u.y*ap.y, u.x*ac.x never moved.
// 2026-12-13 (iteration 138, rung 3b, ~110 compiles, no change kept, still 16 bytes): reproduced the 6-byte steered lead (double inv + (float)inv at u.x, double ratio, file-scope `one`; scratch/lead.cpp) and tried lever (s) on it: used/unused extra locals (ptr/int/float copies, const refs of ab/vp/vb at 7 anchor points: unused ones are dropped, 72 variants all 6 bytes), dropping each/pairs of va/vb/vc/vp references (all 6), out via Vec3Slot&, rr/qq/invf copies and inline den (62-615); and lever (q)-like six-scalar helpers D6(ux,uy,uz,apx,apy,apz) by value (8-12; term orders z-first 8-12), by const float& (6, same hunks), accumulated (515+). Left: the same three u-first load orders.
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
// 2026-12-09 (rung 3, ~45 compiles, no change kept; insdiff --norm 16 lines, 83 bytes): in the original the x of e/w is folded (`fld b.x; fsub a.x`, no x copy) while y/z are copied then subtracted; the same-shape forms (copy then per-field `-= a[i]`, either order, interleaved e/w, ctor/operator- forms) give 77 at best (hand-written per-field subtracts), copies-before-subtracts matches e's first 18 lines but loses the w.x fold (1037 bytes), ctor forms shrink to 1009-1021. Prologue scheduling (mov ecx,[b+4] after the first fsub) is unmoved.
// 2026-12-09 (rung 9, 1 compile, no change kept; 1.00 at 0x4afa40, class changed): the 1.00 prologue (first ~36 lines: b before a, e/w copies, `mov ecx,[b+4]` after the first fsub) is byte-identical to 1.01, so the prologue scheduling is not what the developers edited and 1.00 adds no layout hint for it. The 1.00 -> 1.01 edit is the dot product w.e (ew): 1.00 computes it right after w (`fst w.z; fmul e.z ...`, left on the x87 stack across wd/ww/ed/ee) and tests |side| later; 1.01 moves ew into the non-parallel branch. Our source already has the 1.01 form; the 1.00 form (ew hoisted above wd) compiles to a spilled ew and the same prologue diff, so it only confirms the prologue is independent of ew.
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
// FUNCTION: RALLYTROPHY 0x4b3050
// Why it matches (2026-12-09, iteration 118, rung 3b): VC6 ranks register candidates by their reference counts before it merges
// identical tails. The original's mask is the one that loses (stack slot, `or [esp+0x10],edi`), `end` takes ebx and node->id is hoisted
// into ebp; the old source had six `mask |= bit` statements (the flag-4 loop's case 1 is merged into the inner-sphere one only later), so mask won
// ebx. Five statements flip the choice. Three fakematch pieces get there with the original's code layout: (1) `end` is not a local, the loop
// condition reads ctx->specials.m_end (a CSE'd temp that outranks mask); (2) in the flag-4 loop kind 1 jumps into the inner-sphere
// `mask |= bit` (goto hit; d/distSq/reach declared above so the jump skips no initialiser); (3) the dispatch is `k = kind - 1; if (k == 0)
// goto hit; switch (k) { case 1: }`, which gives the original's dec/je/dec/jne (a switch on kind with `case 1: goto hit` instead makes VC6 merge the
// inner-sphere and cone `or` blocks, one `or` short).
// History: analysis/history/unk_4b3050.md
unsigned int __fastcall SpecialsMask(SceneNode* node)
{
    DrawContext* ctx = DAT_00581de4;
    if (ctx == 0)
        return 0;
    SceneNode** it = ctx->specials.m_data;
    unsigned int mask = 0;
    unsigned int bit = 1;    // fakematch: no `end` local; the loop conditions read ctx->specials.m_end
    if (node->flags & 4) {
        for (; it != ctx->specials.m_end; ++it, bit <<= 1) {
            ShadowObject* s = (ShadowObject*)*it;
            if (!(s->id & node->id))
                continue;
            ScenePoint d;          // fakematch: declared above so `goto hit` skips no initialiser
            float distSq, reach;
            int k = s->kind - 1;   // fakematch: kind 1 -> hit, kind 2 -> case 1 below (gives dec/je/dec/jne)
            if (k == 0) goto hit;
            switch (k) {
            case 1: {
                d = *(ScenePoint*)&s->world.m[12];
                d -= node->boundsA.c;
                distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                reach = s->f158 + node->boundsA.d;
                if (distSq < reach * reach) {
                    if (distSq < node->boundsA.d * node->boundsA.d) {
                    hit:    // fakematch: shared by kind 1 (five mask |= statements instead of six)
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
        for (; it != ctx->specials.m_end; ++it, bit <<= 1) {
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


