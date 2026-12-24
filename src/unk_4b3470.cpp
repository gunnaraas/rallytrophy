// Triangle/sphere sweep code (0x4b3470..0x4b4090). 2026-12-14 (iteration 173): split from unk_4b3050.cpp: own TU, segment 0x4b3461..0x4b44c0 (pair 0x4b44a0).
#define DrawContext SessionDrawContextView
#define g_drawContext SessionDAT_00581de4
#include "unk_4b3050.h"
#undef DrawContext
#undef g_drawContext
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
void __cdecl ClosestPointOnSegment(const Vec3* point, const Vec3* start, const Vec3* dir, Vec3* out)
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

extern int g_projectionAxes[3][2]; // {2,1}, {0,2}, {1,0}: the two axes kept when projecting along axis i [0x502418]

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
        u = g_projectionAxes[axis][0];
        v = g_projectionAxes[axis][1];
    } else {
        u = g_projectionAxes[axis][1];
        v = g_projectionAxes[axis][0];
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
// FUNCTION: RALLYTROPHY 0x4b3470
// Barycentric weights (out->x, y, z for a, b, c) of the point p inside triangle (a, b, c).
// Exact 2026-12-22 (iteration 295, NOTES "Iteration 295 (operand-order rule: offset-0 / x terms)"): the three x terms the
// original orders opposite to its y / z terms are decided by which x fields the body NAMES directly. A field named directly
// (a read or write of v.x in the function body, even a discarded one) ranks below every field reached only through inline
// helpers (operator=, -=, Dot, Length), and directly named leaves rank by the order of their first naming (newer first). The
// original needs ab.x named before inv (u.x = inv * ab.x) and ac.x named before u.x (dot2 loads u.x first), u.x itself named
// (dot1 loads ap.x, an inline-only leaf, first), and no direct naming of any y / z field. The u stores stay indexed (u[0]: a
// store through operator[] does not name u.x, so u.x is first named after ac.x).
// 2026-12-18 (iteration 267): named BarycentricWeights (was FUN_004b3470; Car::SunFactor's declaration already used the name;
// SkySampleBit / SkySampleBilinear (src/unk_4bb170.cpp) interpolate the triangle's texture coordinates with the weights). Old lines: the `#if 0` block above the marker.
// 2026-12-22 (iteration 288): out is a Vec3* (Car::SunFactor passes a Vec3). Previous line (commit 616d4ef):
// `void __cdecl BarycentricWeights(float* a, float* b, float* c, float* p, Vec3Slot* out)`.
// History: analysis/history/unk_4b3470.md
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
    // fakematch (2026-12-22, iteration 295): discarded read; it names ab.x before inv, so inv ranks above it in u.x = inv * ab.x
    // (the original's `fld st(0); fmul ab.x`). No code is emitted for it.
    (void)ab.x;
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
    // fakematch (2026-12-22, iteration 295): discarded reads; they name ac.x and then u.x, so u.x ranks above ac.x in the dot above
    // and below the inline-only ap.x in the first one (the original's x terms). No code is emitted for them.
    (void)ac.x;
    (void)u.x;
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



