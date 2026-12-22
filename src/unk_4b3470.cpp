// Triangle/sphere sweep code (0x4b3470..0x4b4090). 2026-12-14 (iteration 173): split from unk_4b3050.cpp: own TU, segment 0x4b3461..0x4b44c0 (pair 0x4b44a0).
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
#pragma comment(linker, "/alternatename:??DPS@@QBE?AU0@M@Z=??DVec3@@QBE?AV0@M@Z")
// x = px + q.x (etc.), each sum also stored to out
static inline void AddOut(float& x, float& y, float& z, float px, float py, float pz, float* out, const PS& q) { x = px + q.x; out[0] = x; y = py + q.y; out[1] = y; z = pz + q.z; out[2] = z; }
struct P3 { float x,y,z; };
struct Pod3 { float x, y, z; Pod3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Pod3& operator+=(const PS& o) { x += o.x; y += o.y; z += o.z; return *this; } };
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3; the ScenePoint operator+= of Pod3 was (the Vec3 one above):
#if 0
    Pod3& operator+=(const ScenePoint& o) { x += o.x; y += o.y; z += o.z; return *this; } };
#endif
#pragma comment(linker, "/alternatename:_fun_004b3800=?TriClosest4b@@YAMPAM0000@Z")
#pragma comment(linker, "/alternatename:_fun_004b4090=?SweepSphereEdge@@YADPAM0M0000@Z")
// FUNCTION: RALLYTROPHY 0x4b3800
// SYMBOL: ?TriClosest4b@@YAMPAM0000@Z
// Matches: Eberly's det/t/tmp0/tmp1 variables (t keeps fewer counted references, so s takes the 0x40 slot), a float
// inv, fresh locals for each out partial sum, and tagged store-order/bracketing variants that steer VC6's tail merging.
// History: analysis/history/unk_4b3050.md
float __cdecl TriClosest4b(float* point, float* origin, float* e1, float* e2, float* out)
{
    ScenePoint diff = *(ScenePoint*)origin - *(ScenePoint*)point;
    float a = e1[0]*e1[0] + e1[1]*e1[1] + e1[2]*e1[2];
    float b = e1[0]*e2[0] + e2[2]*e1[2] + e2[1]*e1[1];
    float c = e2[0]*e2[0] + e2[1]*e2[1] + e2[2]*e2[2];
    float d, e, s, t, det, tmp0, tmp1, numer, denom, r; // r: the squared distance (separate from e)
    d = diff.x*e1[0]; d = diff.y*e1[1] + d; d = diff.z*e1[2] + d;
    e = diff.y*e2[1]; e = diff.z*e2[2] + e; e = diff.x*e2[0] + e;
    float dist = diff.y*diff.y; dist = diff.z*diff.z + dist; dist = diff.x*diff.x + dist;
    det = (float)fabs(c*a - b*b);
    s = e*b - d*c;
    t = d*b - e*a;
    if (s + t <= det) {
        if (s < 0.0f) {
            if (t < 0.0f) {
                if (d < 0.0f) {
                    t = 0.0f;
                    if (-d >= a) { s = 1.0f; r = (d + d + dist) + a; }
                    else { s = -(d / a); r = s * d + dist; }
                } else {
                    s = 0.0f;
                    // fakematch: the two `s = 0` groups differ only in this store order (and the -e >= c leaves in their
                    // parentheses), so VC6 shares the -e >= c test between them but keeps each e >= 0 fragment, as the original.
                    if (e >= 0.0f) { r = dist; t = 0.0f; }
                    else if (-e >= c) { t = 1.0f; r = (e + e + dist) + c; }
                    else { t = -(e / c); r = t * e + dist; }
                }
            } else {
                s = 0.0f;
                if (e >= 0.0f) { t = 0.0f; r = dist; }
                else if (-e >= c) { t = 1.0f; r = (e + e + dist) + c; }
                else { t = -(e / c); r = t * e + dist; }
            }
        } else if (t < 0.0f) {
            t = 0.0f;
            if (d >= 0.0f) { s = 0.0f; r = dist; }
            else if (-d >= a) { s = 1.0f; r = (d + d + dist) + a; }
            else { s = -(d / a); r = s * d + dist; }
        } else {
            float inv = (float)(1.0 / det);
            s *= inv; t *= inv;
            r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist;
        }
    } else {
        if (s < 0.0f) {
            tmp0 = d + b;
            tmp1 = e + c;
            if (tmp1 > tmp0) {
                numer = tmp1 - tmp0;
                denom = (a - (b + b)) + c;
                if (numer >= denom) { s = 1.0f; t = 0.0f; r = d + d + dist + a; }
                else { s = numer / denom; t = 1.0f - s; r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            } else {
                s = 0.0f;
                // fakematch: the three `t = 1` leaves use three bracketings of the same sum so VC6 does not merge them
                if (tmp1 <= 0.0f) { t = 1.0f; r = e + e + dist + c; }
                else if (e >= 0.0f) { t = 0.0f; r = dist; }
                else { t = -(e / c); r = t * e + dist; }
            }
        } else if (t < 0.0f) {
            tmp0 = e + b;
            tmp1 = d + a;
            if (tmp1 > tmp0) {
                numer = tmp1 - tmp0;
                denom = (a - (b + b)) + c;
                if (numer >= denom) { t = 1.0f; s = 0.0f; r = e + e + dist + c; }
                else { t = numer / denom; s = 1.0f - t; r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            } else {
                t = 0.0f;
                if (tmp1 <= 0.0f) { s = 1.0f; r = d + d + dist + a; }
                else if (d >= 0.0f) { s = 0.0f; r = dist; }
                else { s = -(d / a); r = s * d + dist; }
            }
        } else {
            t = ((e + c) - b) - d;
            if (t <= 0.0f) { s = 0.0f; t = 1.0f; r = (e + e) + dist + c; } // fakematch: bracketing, see above
            else {
                denom = (a - (b + b)) + c;
                if (t >= denom) { s = 1.0f; t = 0.0f; r = d + d + dist + a; }
                else { s = t / denom; t = 1.0f - s; r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            }
        }
    }
    if (out) {
        // out = origin, then origin + s*e1, then origin + s*e1 + t*e2 (each partial sum written through)
        float px, py, pz, x1, y1, z1, x2, y2, z2;
        px = origin[0]; out[0] = px; py = origin[1]; out[1] = py; pz = origin[2]; out[2] = pz;
        AddOut(x1, y1, z1, px, py, pz, out, *(PS*)e1 * s);
        AddOut(x2, y2, z2, x1, y1, z1, out, *(PS*)e2 * t);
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
    // 2026-12-15 (iteration 225): Vec3 and ScenePoint are one class now, so the casts are gone; the references stay as the readable names.
    const Vec3& P = *point;
    const Vec3& S = *start;
    const Vec3& D = *dir;
    Vec3& O = *out;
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

// 2026-12-18 (iteration 267): the previous name and the named q of 0x4b3470 (notes at the function). Old lines:
#if 0
void __cdecl FUN_004b3470(float* a, float* b, float* c, float* p, Vec3Slot* out)
    float q = 1.0f - r;
    ScenePoint onBC = r * vc + q * vb;
    ScenePoint onAC = r * vc + q * va;
    out->x = q * ratio;
    out->y = (1.0f - ratio) * q;
#endif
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
// 2026-12-13 (iteration 139, rung 3b, ~160 compiles): lever (s) sweep of N = 1..12 initialised int locals (`int pad0 = 1, ...;`) at the function top, and N = 1..9 `int padK = 0;` at five anchors (before u, ap, the ac dot, onAC, out stores), each on the 6-byte steered lead (double inv + (float)inv, double ratio, file-scope one) and on the committed source: every one stays at 6 / 16 differing bytes (unused initialised locals are dropped, no periodic flip here). Left: the same three u-first load orders.
// 2026-12-16 (iteration 249, ~8 compiles, no change kept, still 16 bytes): all four hunks are the same phenomenon, a commutative operand order opposite to ours (inv is the left operand of u.x in the original but the right one of ab.x; q is left of ratio but ours puts ratio left; u is left of ap/ac in both dots, ours the other way), and `inv * ab.x` vs `ab.x * inv` compile identically. Not working: `u.x = ab.x * (inv = 1.0f / Length(ab))` with `float inv;` (hunk 1 gone, 66 bytes: late ecx/edx load order and the pop/store schedule shift), `double Length` (QWORD 1.0, 267), ap/ac declared before u (894 bytes, 568).
// 2026-12-17 (iteration 250, ~105 compiles, no change kept, still 16 bytes): the vector type is right: calls.py pairs every call with the
// original's (Vec3::operator*(float) 0x40b0c0 x2, k * v 0x420430 x4, Vec3::operator+ x2, Vec3::operator- x2), so only the inline Length/Dot
// forms are open. Not a symbol-count reactor: 1..63 file-scope typedefs before the function, 1..17 dead float locals or dead inline calls
// at the top, nested identity wrappers on Length(ab) and moving the function to the top of the TU (its original place, 0x4b3470 is the
// segment's first function) all give the same 16 bytes. Also 16: Vec3::Length() members, `u = ab; u.x *= inv` (also via Length(u)), a named len,
// float* Dot3 x,y,z (either argument order; z,y,x is 392), `float s = sum; return (float)sqrt(s)`, sqrt(ab.SquaredLength()). Constructor-built
// u: 661-702. Lead: an explicit `(double)` conversion in the length of ab (`(float)sqrt((double)(sum))`, or sqrtf(), which does the same)
// flips the two dot-product hunks to the original's order (71 bytes: the u.x hunk stays, the late va.y/va.z copy registers and the epilogue
// schedule flip); with the same form also for Length(f) the q * ratio hunk is right too (78; left: u.x hunk + that late block). The
// implicit float->double conversion and the explicit cast give different IL; every combination of explicit casts over the five lengths tried
// (ab, ab+f, ab+ac, ab+den+ratio, ab+f+ac, all five: 71-91) breaks the late block. sqrtf at f or ac alone changes the code (307-380).
// 2026-12-17 (iteration 251, ~95 compiles, no change kept, still 16 bytes): CORRECTION to the iteration-250 lead: the explicit `(double)` cast
// does NOT flip the dot-product hunks. Raw insdiff (no --norm; --norm masks the [esp+N] operands, so commutative load orders of two memory
// operands are invisible there) still shows both dot hunks with the cast at ab, f, ab+f, ac (71-78); all 32 cast subsets over the five lengths
// are 16 (den alone) or 59-91. Other honest length forms: uniform sqrtf 904/379, Sqrt(double) helper or double local 904/383, double products
// 917/721 or 905/712, (double)(x*x)+... 902/100, double-returning Dot 16 (+ double Length 893/267). Inline dot sums at either/both sites
// 71/78, block-scope typedefs 1..12 in the function, float declarations moved to the top (inv/q/ratio), ratio before r: all 16; C-style
// `ScenePoint ab, u, ap, f, ac;` 882/735. Vec3::X()/Y()/Z() accessors in Dot/Length 199/677, in the normalise 16.
// New observation: the original's x terms are oriented opposite to its y/z terms (dot1: ap.x first but u.y/u.z first; dot2: u.x first but
// ac.y first; u.x = inv first but u.y/u.z the ab component first), ours uniform. Lever: the spelling of the u stores. With Vec3::operator[]
// stores `u[0] = ab[0] * inv; u[1] = ...; u[2] = ...;` VC6 orders u's components the other way in later products: 12 bytes (left: u.x hunk,
// dot1 x term, q * ratio); u.x as a member store with u[1]/u[2] indexed fixes dot1 completely but flips the dot2 x term (12). Written dot
// argument order matters once u is indexed (14 for either swap; inv * ab[i] 14). Not kept: a reschedule-only spelling in a NONMATCHING
// function. So the operand order follows how each component's node was first created, not symbol counts; the original needs u.x first
// created between ac.x and ap.x and u.y/u.z after ap.y/ap.z (lead).
// Barycentric weights (out->x, y, z for a, b, c) of the point p inside triangle (a, b, c).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf: no change.
// 2026-12-18 (iteration 267, ~10 compiles): 16 -> 11 differing (902 B). `1.0f - r` written at its four uses instead of the named q:
// VC6 keeps it as a common subexpression in the same slot, and a CSE temp is the left operand of `q * ratio` where the named q
// was the right one (original `fld q; fmul st,st(1)`: the out->x hunk is gone; nothing else moves). So a named local and a CSE
// temp of the same value rank differently in commutative operand order (lever). Not kept / no gain: one expression
// `Length(vp - onBC) / Length(onAC - onBC)` (910 / 159), inv unnamed (`ab.x * (1.0f / Length(ab))` x3, not CSE'd: 922 / 675),
// u.y / u.z stored after ap (75), `u.x = ab.x * (inv = ...)` (61), a ScaleTo(u, ab, 1.0f / Length(ab)) helper (inline or
// __forceinline: 11, the parameter ranks as the named inv). Left: u.x (inv first in the original) and the u-first dot terms.
// 2026-12-18 (iteration 267): named BarycentricWeights (was FUN_004b3470; Car::SunFactor's declaration already used the name;
// SkySampleBit / SkySampleBilinear (src/unk_4bb170.cpp) interpolate the triangle's texture coordinates with the weights). Old lines: the `#if 0` block above the marker.
// 2026-12-18 (iteration 268, 4 compiles, nothing kept, 902 / 11): the iteration-267 lever (named local vs CSE temp) on the u.x hunk through
// inv's declaration only: `const float inv`, `float inv; inv = ...` (declared then assigned) and inv declared before `ScenePoint u;` with the
// assignment after it: all 11; `float inv = ...` before `ScenePoint u;` 898 / 636. inv cannot become a CSE temp (Length is a call: the unnamed
// form is not CSE'd, iteration 267), so the u.x / dot hunks stay.
// 2026-12-22 (iteration 288): out is a Vec3* (Car::SunFactor passes a Vec3). Previous line (commit 616d4ef):
// `void __cdecl BarycentricWeights(float* a, float* b, float* c, float* p, Vec3Slot* out)`.
// 2026-12-22 (iteration 294, ~30 compiles, VC6 x87 operand-order rule of iteration 293): 11 -> 9 differing (902 B), raw insdiff 16 -> 12.
// Kept: u's components written through operator[] (dot1's y / z terms now load u first). Left: the three x terms (u.x: inv first;
// dot1: ap.x first; dot2: u.x first), each the opposite of its y / z terms. The f-form `u.x = ab.x * (inv = 1.0f / Length(ab))`
// (rule 2) gives hunk 1 in every spelling (member, indexed, `(inv = ..) * ab.x`, `u = ab; u.x *= (inv = ..)`, ab.Length(),
// sqrt(SquaredLength()), inv declared first; 57-61) but always moves two tail schedules (the r load before the k * v push, the
// register order of the den vector copy); not count-keyed (1..33 typedefs before the function: identical), not the named q
// (62 / 64), not den / ratio / out->y spellings. u.x member + u[1] / u[2] with the f-form fixes dot1 completely (57: tail + dot2 x).
// Explicit dot2 sums 68 / 412, Dot argument swaps identical.
void __cdecl BarycentricWeights(float* a, float* b, float* c, float* p, Vec3* out)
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
    // 2026-12-22 (iteration 294): u scaled through Vec3::operator[] (the class's axis accessor): u's and ab's fields are then reached
    // only through an inline helper, so they rank after the directly named leaves and u.y / u.z load first in the first dot, as
    // in the original (11 -> 9 differing; NOTES iteration 294). Same values. Old lines (commit c36370d):
#if 0
    u.x = ab.x * inv;
    u.y = ab.y * inv;
    u.z = ab.z * inv;
#endif
    u[0] = ab[0] * inv;
    u[1] = ab[1] * inv;
    u[2] = ab[2] * inv;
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
    ScenePoint onBC = r * vc + (1.0f - r) * vb;
    ScenePoint onAC = r * vc + (1.0f - r) * va;
    float den = Length(onAC - onBC);
    float ratio = Length(vp - onBC) / den;
    out->x = (1.0f - r) * ratio;
    out->y = (1.0f - ratio) * (1.0f - r);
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
// FUNCTION: RALLYTROPHY 0x4b4090
// SYMBOL: ?SweepSphereEdge@@YADPAM0M0000@Z
// Sweep of a sphere of radius r from org along dir against the segment a-b (cylinder side, then the end sphere at a).
// On a hit closer than *tBest the sphere centre's contact point is written to hit.
// Behaviour: the end-sphere branch stores the cylinder t (0 when the sweep is parallel to the segment), as the original does.
// Matches (2026-12-18, iteration 267): one variable b2 holds the linear coefficient of both quadratics (the cylinder's, then the end
// sphere's): the original keeps both in the same slot (0x64, fstp after the cylinder's 2 * (ew * ed - ee * wd), fst after the
// end sphere's 2 * wd), and with one variable the dead-parameter slots of ee / side / b2 / t and the prologue schedule are the
// original's (77 -> 0; a separate `2.0f * wd` argument ranked ee / t / b2 differently). The rest of the shape is kept from
// before: e / w default-constructed, copied and subtracted per field; t = 0 after dd; the end sphere through SmallestRoot.
// History: analysis/history/unk_4b3050.md
char __cdecl SweepSphereEdge(float* org, float* dir, float r, float* a, float* b, float* tBest, float* hit)
{
    const ScenePoint& va = *(ScenePoint*)a;
    const ScenePoint& vd = *(ScenePoint*)dir;
    ScenePoint e, w;
    e = *(ScenePoint*)b;
    e.x -= va.x;
    e.y -= va.y;
    e.z -= va.z;
    w = *(ScenePoint*)org;
    w.x -= va.x;
    w.y -= va.y;
    w.z -= va.z;
    float wd = w.x * dir[0] + w.y * dir[1] + w.z * dir[2];
    float ww = w.z * w.z + w.y * w.y + w.x * w.x;
    float ed = e.x * dir[0] + e.y * dir[1] + e.z * dir[2];
    float ee = e.z * e.z + e.y * e.y + e.x * e.x;
    float dd = dir[1] * dir[1] + dir[0] * dir[0] + dir[2] * dir[2];
    float t = 0.0f;
    float side = ed * ed - dd * ee;
    // 2026-12-18 (merge review, iteration 267): previous lines (commit de55727): `float b2 = 2.0f * (ew * ed - ee * wd);` in the
    // cylinder block and `SmallestRoot(dd, 2.0f * wd, ww - r * r, u)` for the end sphere.
    float b2;   // linear coefficient of the quadratic being solved (cylinder, then end sphere)
    if (!(AbsF(side) < 0.0001f)) {
        float ew = w.z * e.z + w.y * e.y + w.x * e.x;
        b2 = 2.0f * (ew * ed - ee * wd);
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
    b2 = 2.0f * wd;
    if (!SmallestRoot(dd, b2, ww - r * r, u))
        return 0;
    if (u < 0.0f || !(u < *tBest))
        return 0;
    *tBest = t;
    *(ScenePoint*)hit = va;
    return 1;
}



