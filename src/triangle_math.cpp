// Triangle and segment geometry: barycentric weights, closest points, point in triangle and a sphere sweep.
#include "race.h"
#include <math.h>
#include "float_bits.h"
#include "dot_product.h"

static inline float AbsF(float f) { return (float)fabs(f); }

// Sets x, y, z to (px, py, pz) + q and stores each sum to out as well.
static inline void AddOut(float& x, float& y, float& z, float px, float py, float pz, float* out, const Vec3& q) { x = px + q.x; out[0] = x; y = py + q.y; out[1] = y; z = pz + q.z; out[2] = z; }

// Computes the barycentric weights (out->x, y, z for a, b, c) of the point p inside triangle (a, b, c).
// SampleAlphaBit and SampleAlphaBilinear (src/trace_ray.cpp) interpolate texture coordinates with them.
// FUNCTION: RALLYTROPHY 0x4b3470
// History: analysis/history/triangle_math.md
void BarycentricWeights(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* p, Vec3* out)
{
    const Vec3& va = *a;
    const Vec3& vb = *b;
    const Vec3& vc = *c;
    const Vec3& vp = *p;
    Vec3 ab;
    ab = vb;
    ab -= va;
    Vec3 u = ab;
    u *= 1.0f / ab.Length();
    Vec3 ap;
    ap = vp;
    ap -= va;
    Vec3 f;
    f = ap;
    f -= u * DotXYZ(u, ap);
    Vec3 ac;
    ac = vc;
    ac -= va;
    ac -= u * DotXYZ(ac, u);
    // fakematch: 2026-12-22: a discarded read; without it 2 bytes differ (u.x and ac.x change places above).
    (void)ac.x;
    float r = f.Length() / ac.Length();
    Vec3 onBC = r * vc + (1.0f - r) * vb;
    Vec3 onAC = r * vc + (1.0f - r) * va;
    float den = (onAC - onBC).Length();
    float ratio = (vp - onBC).Length() / den;
    out->x = (1.0f - r) * ratio;
    out->y = (1.0f - ratio) * (1.0f - r);
    out->z = r;
}
// Returns the squared distance from point to the triangle (origin, origin + e1, origin + e2); out, unless null, gets
// the closest point. The algorithm is Eberly's distance from a point to a triangle.
// FUNCTION: RALLYTROPHY 0x4b3800
// SYMBOL: ?ClosestPointOnTriangle@@YAMPAM0000@Z
// History: analysis/history/unk_4b3050.md
float __cdecl ClosestPointOnTriangle(float* point, float* origin, float* e1, float* e2, float* out)
{
    Vec3 diff = *(Vec3*)origin - *(Vec3*)point;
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
                    if (-d >= a) { s = 1.0f; r = a + 2.0f * d + dist; }
                    else { s = -(d / a); r = s * d + dist; }
                } else {
                    s = 0.0f;
                    if (e >= 0.0f) { t = 0.0f; r = dist; }
                    else if (-e >= c) { t = 1.0f; r = c + 2.0f * e + dist; }
                    else { t = -(e / c); r = t * e + dist; }
                }
            } else {
                s = 0.0f;
                if (e >= 0.0f) { t = 0.0f; r = dist; }
                else if (-e >= c) { t = 1.0f; r = c + 2.0f * e + dist; }
                else { t = -(e / c); r = t * e + dist; }
            }
        } else if (t < 0.0f) {
            t = 0.0f;
            if (d >= 0.0f) { s = 0.0f; r = dist; }
            else if (-d >= a) { s = 1.0f; r = a + 2.0f * d + dist; }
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
                if (numer >= denom) { s = 1.0f; t = 0.0f; r = a + 2.0f * d + dist; }
                else { s = numer / denom; t = 1.0f - s; r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            } else {
                s = 0.0f;
                if (tmp1 <= 0.0f) { t = 1.0f; r = c + 2.0f * e + dist; }
                else if (e >= 0.0f) { t = 0.0f; r = dist; }
                else { t = -(e / c); r = t * e + dist; }
            }
        } else if (t < 0.0f) {
            tmp0 = e + b;
            tmp1 = d + a;
            if (tmp1 > tmp0) {
                numer = tmp1 - tmp0;
                denom = (a - (b + b)) + c;
                if (numer >= denom) { t = 1.0f; s = 0.0f; r = c + 2.0f * e + dist; }
                else { t = numer / denom; s = 1.0f - t; r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            } else {
                t = 0.0f;
                if (tmp1 <= 0.0f) { s = 1.0f; r = a + 2.0f * d + dist; }
                else if (d >= 0.0f) { s = 0.0f; r = dist; }
                else { s = -(d / a); r = s * d + dist; }
            }
        } else {
            t = ((e + c) - b) - d;
            if (t <= 0.0f) { s = 0.0f; t = 1.0f; r = c + 2.0f * e + dist; }
            else {
                denom = (a - (b + b)) + c;
                if (t >= denom) { s = 1.0f; t = 0.0f; r = a + 2.0f * d + dist; }
                else { s = t / denom; t = 1.0f - s; r = ((t*c + s*b + (e + e)) * t + (t*b + s*a + (d + d)) * s) + dist; }
            }
        }
    }
    if (out) {
        float px, py, pz, x1, y1, z1, x2, y2, z2;
        px = origin[0]; out[0] = px; py = origin[1]; out[1] = py; pz = origin[2]; out[2] = pz;
        AddOut(x1, y1, z1, px, py, pz, out, *(Vec3*)e1 * s);
        AddOut(x2, y2, z2, x1, y1, z1, out, *(Vec3*)e2 * t);
    }
    return (float)fabs(r);
}

// Finds the closest point to `point` on the segment from `start` to `start + dir`.
// `t` must be summed y, x, z, and `D` read into locals z, y, x, for the match.
// FUNCTION: RALLYTROPHY 0x4b3dd0
// History: analysis/history/unk_4b3050.md
void __cdecl ClosestPointOnSegment(const Vec3* point, const Vec3* start, const Vec3* dir, Vec3* out)
{
    const Vec3& P = *point;
    const Vec3& S = *start;
    const Vec3& D = *dir;
    Vec3& O = *out;
    Vec3 rel = P - S;
    float t = rel.y * D.y + rel.x * D.x;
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

int g_projectionAxes[3][2] = {{2, 1}, {0, 2}, {1, 0}}; // the two axes kept when projecting along axis i [0x502418]

// Tests whether a point lies in a triangle: drops the axis of the largest normal component and solves
// p - a = s (b - a) + t (c - a) in 2D. The three magnitudes must use `fabsf`, not `fabs`, for the match.
// FUNCTION: RALLYTROPHY 0x4b3ee0
// History: analysis/history/unk_4b3050.md
bool PointInTriangle(const Vec3* point, const Vec3* normal, const Vec3* va, const Vec3* vb, const Vec3* vc)
{
    const float* p = &point->x;
    const float* n = &normal->x;
    const float* a = &va->x;
    const float* b = &vb->x;
    const float* c = &vc->x;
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
    bool inside = false;
    if (AbsF(bu) < 0.0001f) {
        float t = pu / cu;
        if (t >= 0.0f && t <= 1.0f) {
            float s = (pv - t * cv) / bv;
            if (s >= 0.0f && s + t <= 1.0f)
                inside = true;
        }
    } else {
        float t = (bu * pv - bv * pu) / (cv * bu - cu * bv);
        if (t >= 0.0f && t <= 1.0f) {
            float s = (pu - t * cu) / bu;
            if (s >= 0.0f && s + t <= 1.0f)
                inside = true;
        }
    }
    return inside;
}

// Finds the smaller root of a*u^2 + b*u + c = 0; false if the discriminant isn't positive.
static inline bool SmallestRoot(float a, float b, float c, float& u)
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
// Sweeps a sphere of radius r from org along dir against the segment a-b (the cylinder side, then the end sphere at a).
// On a hit closer than *tBest, writes the point of the segment that is touched to hit and returns true.
// Bug of the original: a hit of the end sphere stores the cylinder's t in *tBest (0 for a sweep parallel to the
// segment), not its own u.
// `b2` must hold the linear coefficient of both quadratics for the match.
// FUNCTION: RALLYTROPHY 0x4b4090
// History: analysis/history/unk_4b3050.md
bool SweepSphereEdge(const Vec3* org, const Vec3* dir, float r, const Vec3* a, const Vec3* b, float* tBest, Vec3* hit)
{
    const Vec3& va = *a;
    const Vec3& vd = *dir;
    Vec3 e, w;
    e = *b;
    e.x -= va.x;
    e.y -= va.y;
    e.z -= va.z;
    w = *org;
    w.x -= va.x;
    w.y -= va.y;
    w.z -= va.z;
    float wd = w.x * vd.x + w.y * vd.y + w.z * vd.z;
    float ww = w.z * w.z + w.y * w.y + w.x * w.x;
    float ed = e.x * vd.x + e.y * vd.y + e.z * vd.z;
    float ee = e.z * e.z + e.y * e.y + e.x * e.x;
    float dd = vd.y * vd.y + vd.x * vd.x + vd.z * vd.z;
    float t = 0.0f;
    float side = ed * ed - dd * ee;
    float b2;   // linear coefficient of the quadratic being solved (cylinder, then end sphere)
    if (!(AbsF(side) < 0.0001f)) {
        float ew = w.z * e.z + w.y * e.y + w.x * e.x;
        b2 = 2.0f * (ew * ed - ee * wd);
        float c2 = ee * r * r + ew * ew - ee * ww;
        float disc = b2 * b2 - c2 * side * 4.0f;
        if (disc <= 0.0f)
            return false;
        float root = (float)sqrt(disc);
        float inv = 0.5f / side;
        t = (root - b2) * inv;
        float t2 = (-b2 - root) * inv;
        if (t2 < t)
            t = t2;
        if (t < 0.0f || !(t < *tBest))
            return false;
        Vec3 p = *org;
        p += vd * t;
        p -= va;
        float s = (p.z * e.z + p.y * e.y + p.x * e.x) / ee;
        if (s >= 0.0f && s <= 1.0f) {
            *tBest = t;
            *hit = va;
            *hit += e * s;
            return true;
        }
    }
    float u;
    b2 = 2.0f * wd;
    if (!SmallestRoot(dd, b2, ww - r * r, u))
        return false;
    if (u < 0.0f || !(u < *tBest))
        return false;
    *tBest = t;
    *hit = va;
    return true;
}
