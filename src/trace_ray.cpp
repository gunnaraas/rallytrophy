// Ray tracing against the triangles of the scene. Sky uses it to test whether the sun is seen. The static objects
// 0x581de8..0x581e28 belong to this file.
#include <string>
#include "light.h"
#include <math.h>
#include <string.h>

#include "x87_xform.h"
#include "float_to_int.h"
#include "float_bits.h"
#include "dot_product.h"

// A segment with the values that the triangle tests need.
struct SegmentInfo {
    SegmentInfo() {}
    ~SegmentInfo() {}
    // fakematch: 2026-12-25: used in Update only; `1.0f / len` gives `fld 1.0f; fdiv len` there.
    float Length() const { return len; }
    Vec3 diff;                         // 0x00
    Vec3 start;                        // 0x0c
    Vec3 end;                          // 0x18
    Vec3 dir;                          // 0x24: diff at unit length
    float dist;                        // 0x30
    float len;                         // 0x34
    void Update();
};

// Computes the segment b - a, its length, its unit direction and the plane distance of a along it.
// FUNCTION: RALLYTROPHY 0x4bb170
// History: analysis/history/light.md, analysis/history/trace_ray.md
void SegmentInfo::Update()
{
    diff = end;
    diff -= start;
    len = diff.Length();
    dir = diff;
    dir *= 1.0f / Length();
    dist = DotZYX(start, dir);
}

// The statics of tracing. They must stay defined without initializers, in this order, for the match.
static int g_traceMode;  // 0x581e28
static int g_unusedTraceValue;
static float g_traceCoverage;  // 0x581e20
static SegmentInfo g_segment;  // 0x581de8

// FUNCTION: RALLYTROPHY 0x4bb230
// SYMBOL: _$E14

// FUNCTION: RALLYTROPHY 0x4bb240
// SYMBOL: _$E16

#include "race.h"
#include "trace_ray.h"
#include "trace_node_sweep.h"
#include "triangle_math.h"

extern const float g_floatZero;  // 0x4e134c

// Returns how much of the segment from -> to the scene covers (0 free, 1.0 blocked). Goes through every node of type 1
// with a bounding sphere (depth-first over firstChild/next); TraceNodeSweep adds the coverage of each triangle hit to
// g_traceCoverage. It tests only nodes with a triangle cache that are baked (flag 4) or have flag 8.
// FUNCTION: RALLYTROPHY 0x4bb260
float TraceRay(DrawContext* world, const Vec3* from, const Vec3* to)
{
    g_segment.start = *from;
    g_segment.end = *to;
    g_segment.Update();
    g_unusedTraceValue = 0;
    g_traceMode = 2;
    g_traceCoverage = 0;
    for (int i = 0; i < world->roots.m_count; i++) {
        SceneNode* node = world->roots.m_data[i];
        SceneNode* stack[128];
        int depth = 0;
        SceneNode** sp = 0;
        if (node)
            sp = stack;
        while (node) {
            if (node->type == 1 && (node->ownBounds.flags & 1)) {
                TraceNodeSweep((ModelObject*)node);
                if (!(g_traceCoverage < 1.0f))
                    return 1.0f;
            }
            if (node->firstChild) {
                *sp = node;
                depth++;
                sp++;
                node = node->firstChild;
            } else {
                node = node->next;
                if (!node && depth != 0) {
                    depth--;
                    sp--;
                    node = (*sp)->next;
                }
            }
        }
    }
    return g_traceCoverage;
}

extern const float g_floatZero;  // 0x4e134c
// Tests g_segment against the triangles of one model. g_traceMode 0 returns the nearest hit as a fraction of the
// segment; 1 does the same without the transparent texels; 2 (the only one used) adds the coverage of every hit to
// g_traceCoverage. Returns 0 once that reaches 1. Returns 1.0 without a hit, and in mode 2 also with hits.
// FUNCTION: RALLYTROPHY 0x4bb3a0
// History: analysis/history/trace_ray.md
float __cdecl TraceNodeSweep(ModelObject* n)
{
    SegmentInfo loc;
    MeshTriangleCache* list = n->triangleCache;
    MeshNode* set = n->meshes.At(0);
    if (list != 0 && set != 0) {
        SegmentInfo* seg = &g_segment;
        if ((n->flags & 4) == 0) {
            if ((n->flags & 8) == 0)
                return 1.0f;
            SceneTransform m;
            const SceneTransform& w = n->world;
            m.SetInverseOf(w);
            m.m[12] = -DotZYX(w.Row(0), w.translation());
            m.m[13] = -DotZYX(w.Row(1), w.translation());
            m.m[14] = -DotZYX(w.Row(2), w.translation());
            X87Xform(&loc.start.x, &g_segment.start.x, m.m);
            X87Xform(&loc.end.x, &g_segment.end.x, m.m);
            loc.Update();
            seg = &loc;
        }
        float d;
        const Vec3& start = seg->start;
        // `d` must be computed in two statements for the match.
        d = DotZYX(n->ownBounds.center, seg->dir); d = d - seg->dist;
        if (-n->ownBounds.radius <= d && d <= seg->len + n->ownBounds.radius) {
            Vec3 q = start;
            q += d * seg->dir;
            Vec3 df(q);
            df -= n->ownBounds.center;
            if (df.y * df.y + (df.z * df.z + df.x * df.x) <= n->ownBounds.radius * n->ownBounds.radius) {
                float best = 1.0f;
                for (unsigned i = 0; i < list->records.size(); i++) {
                    // fakematch: `cnt` is used once, by the loop's own counter; one variable for both gets the
                    // registers wrong.
                    unsigned cnt = set->chunks[i]->triangleCount;
                    Sprite* model = set->chunks[i]->material;
                    unsigned twoSided = model->flags & 1;
                    TriangleRecord* rec = list->records[i];
                    SceneVertex* verts = set->chunks[i]->vertices;
                    unsigned short* tri = set->chunks[i]->indices;
                    for (unsigned left = cnt; left != 0; left--, rec++, tri += 3) {
                        if (!(twoSided != 0 || (d = DotZYX(rec->normal, seg->dir), FloatBits(d) <= 0)))
                            continue;
                        float r = rec->circle.radius;
                        const Vec3& center = rec->circle.center;
                        // fakematch: 2026-12-28: dir is the first argument (center first: 4 bytes differ), and two
                        // statements (one expression: 26 differ).
                        d = DotZYX(seg->dir, center); d = d - seg->dist;
                        if (!(-r <= d && d <= r + seg->len))
                            continue;
                        Vec3 w = start;
                        w += d * seg->dir;
                        Vec3 ef(w);
                        ef -= center;
                        float t;
                        float t2;
                        if (!(ef.y * ef.y + (ef.z * ef.z + ef.x * ef.x) <= r * r
                            && (t = DotZYX(start, rec->normal) - rec->offset,
                                t2 = DotZYX(seg->end, rec->normal) - rec->offset,
                                t2 * t <= 0.0f)))
                            continue;
                        float den = DotZYX(seg->diff, rec->normal);
                        // fakematch: 2026-12-28: the cast to double; without it 27 bytes differ.
                        if (!((double)0.0001f <= (float)fabs(den)))
                            continue;
                        float f = -(t / den);
                        if (!(f >= 0.0f && f <= 1.0f))
                            continue;
                        Vec3 hit = start;
                        hit += f * seg->diff;
                        if (!PointInTriangle(&hit, &rec->normal, &verts[tri[0]].position, &verts[tri[1]].position, &verts[tri[2]].position))
                            continue;
                        switch (g_traceMode) {
                        case 0:
                            if (f < best)
                                best = f;
                            break;
                        case 1:
                            if (f < best && SampleAlphaBit(model, tri, verts, &hit))
                                best = f;
                            break;
                        case 2:
                            g_traceCoverage = SampleAlphaBilinear(model, tri, verts, &hit) + g_traceCoverage;
                            break;
                        }
                        if (g_traceCoverage >= 1.0f)
                            return g_floatZero;
                    }
                }
                return best;
            }
        }
    }
    return 1.0f;
}

// Nearest-texel lookup in the 1-bit alpha image of the texture (Texture::alphaImage) under the point (barycentric
// weights of the triangle). Returns 1 without such an image.
// FUNCTION: RALLYTROPHY 0x4bba10
int SampleAlphaBit(Sprite* t, const unsigned short* tri, SceneVertex* verts, const Vec3* point)
{
    VidImage* m;
    m = 0;
    if (t->texture != 0)
        m = t->texture->alphaImage;
    if (m == 0)
        return 1;
    const SceneVertex& a = verts[tri[0]];
    const SceneVertex& b = verts[tri[1]];
    const SceneVertex& c = verts[tri[2]];
    Vec3 w;
    BarycentricWeights(&a.position, &b.position, &c.position, point, &w);
    float fu = (w.x * a.u + w.y * b.u + w.z * c.u) * m->width;
    float fv = (w.x * a.v + w.y * b.v + w.z * c.v) * m->height;
    int u = (m->width - 1) & FloatToInt(fu);
    int v = (m->height - 1) & FloatToInt(fv);
    return (m->data[v * m->pitch + (u >> 3)] & (1 << (u & 7))) != 0;
}

// Filters the 1-bit alpha image bilinearly: the four corner texels weigh (1-fx)(1-fy), fx(1-fy), (1-fx)fy and fx*fy.
// Returns 1.0 without such an image.
// FUNCTION: RALLYTROPHY 0x4bbb30
// History: analysis/history/unk_4bb260.md
float SampleAlphaBilinear(Sprite* t, const unsigned short* tri, SceneVertex* verts, const Vec3* point)
{
    VidImage* m;
    m = 0;
    if (t->texture != 0)
        m = t->texture->alphaImage;
    if (m == 0)
        return 1.0f;
    {
        const SceneVertex& a = verts[tri[0]];
        const SceneVertex& b = verts[tri[1]];
        const SceneVertex& c = verts[tri[2]];
        Vec3 w;
        BarycentricWeights(&a.position, &b.position, &c.position, point, &w);
        float fu = (w.x * a.u + w.y * b.u + w.z * c.u) * (float)m->width - 0.5f;
        float fv = (w.x * a.v + w.y * b.v + w.z * c.v) * (float)m->height - 0.5f;
        if (t->flags & 4) {
            if (fu < 0.0f)
                fu = 0.0f;
            else {
                float lim = (float)(m->width - 1);
                if (!(fu < lim))
                    fu = lim;
            }
        }
        if (t->flags & 8) {
            if (fv < 0.0f)
                fv = 0.0f;
            else {
                float lim = (float)(m->height - 1);
                if (!(fv < lim))
                    fv = lim;
            }
        }
        unsigned iu = ((m->width * 0x10000 - 1U) | 0xffff) & FloatToInt(65536.0f * fu);
        unsigned iv = ((m->height * 0x10000 - 1U) | 0xffff) & FloatToInt(65536.0f * fv);
        unsigned col0 = iu >> 16;
        unsigned u1 = (m->width - 1U) & (col0 + 1);
        unsigned row0 = iv >> 16;
        float fx = (float)(iu & 0xffff) * 0.0000152587890625f;
        float fy = (float)(iv & 0xffff) * 0.0000152587890625f;
        int r0 = m->pitch * row0;
        // `acc` must stay a float, without casts of fx and fy to double, for the match.
        float acc = 0.0f;
        int r1 = ((m->height - 1U) & (row0 + 1)) * m->pitch;
        if (m->data[r0 + (col0 >> 3)] & (1 << (col0 & 7)))
            acc = (1.0f - fx) * (1.0f - fy);
        if (m->data[r0 + (u1 >> 3)] & (1 << (u1 & 7)))
            acc = (1.0f - fy) * fx + acc;
        if (m->data[r1 + (col0 >> 3)] & (1 << (col0 & 7)))
            acc = (1.0f - fx) * fy + acc;
        if (m->data[r1 + (u1 >> 3)] & (1 << (u1 & 7)))
            acc = fy * fx + acc;
        return acc;
    }
}

#include <string>

// The constant must stay named and defined after its use for the match; the original has the 0.0f literal here.
extern const float g_floatZero = 0.0f;  // 0x4e134c
