// The collision / sky-trace TU (0x4bb170..0x4bbb30, pair 0x4bbdc0).
// The static objects 0x581de8..0x581e28 are referenced only from here.
#include <string>
#include "light.h"
#include <math.h>
#include <string.h>

#include "frustum_x87.h"

// One class with an empty constructor and destructor, for the global and the locals.
struct SegmentInfo {
    SegmentInfo() {}
    ~SegmentInfo() {}
    // fakematch: 2026-12-25 (iteration 359): ours, and used in Update only: `1.0f / len` gives `fld 1.0f; fdiv len` there.
    float Length() const { return len; }
    Vec3 diff;                         // 0x00
    Vec3 start;                        // 0x0c
    Vec3 end;                          // 0x18
    Vec3 dir;                          // 0x24: diff at unit length
    float dist;                        // 0x30
    float len;                         // 0x34
    void Update();
};
// The constructor and destructor of the global at 0x581de8 are the linker's folded empty functions 0x490ad0 and 0x402c90.

// The dot product, summed from z down.
static inline float DotZYX(const Vec3& a, const Vec3& b) { return a.z * b.z + a.y * b.y + a.x * b.x; }

// FUNCTION: RALLYTROPHY 0x4bb170
// Segment b-a, its length and unit direction, and the plane distance of a along it.
// `fld len; fdivr 1.0f` is the length read through an accessor (its value has a web of its own); `1.0f / len` gives `fld 1.0f; fdiv len`.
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

// Compiler-generated $E initialiser and atexit registration of this global.
// File-statics of the TU (only 0x4ba440-0x4bbdef reference 0x581de8..0x581e28).
// Defined without initialiser in the original's order: with a precompiled header the compiler lays them out from the last to the first.
static int g_traceMode;  // 0x581e28
static int DAT_00581e24;
static float g_traceCoverage;  // 0x581e20
static SegmentInfo g_segment;  // 0x581de8

// FUNCTION: RALLYTROPHY 0x4bb230
// SYMBOL: _$E14

// FUNCTION: RALLYTROPHY 0x4bb240
// SYMBOL: _$E16

// Ray tracing against the triangles of the scene (0x4bb260-0x4bbdef); Sky uses it for the sight of the sun. Map: analysis/range-4b7a40.md.
#include "race.h"
#include "light.h"
#include "trace_ray.h"
#include "draw_globals.h"
#include "trace_node_sweep.h"
#include "triangle_math.h"

extern const float g_floatZero;  // 0x4e134c

static inline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// FUNCTION: RALLYTROPHY 0x4bb260
// How much of the segment from -> to is covered by the scene (0 free, 1.0 blocked). Goes through every node of type 1 with a bounding sphere
// (depth-first over firstChild/next); TraceNodeSweep adds the coverage of each triangle hit to g_traceCoverage.
float TraceRay(DrawContext* world, const Vec3* from, const Vec3* to)
{
    g_segment.start = *from;
    g_segment.end = *to;
    g_segment.Update();
    DAT_00581e24 = 0;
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

// FloatBits as in the collision units: the original compares the bits.
static inline int FloatBits(const float& f) { return *(const int*)&f; }
// The local SegmentInfo has an empty constructor and destructor (state 0 at the lowest frame slot, 0x38 bytes).
extern const float g_floatZero;  // 0x4e134c
// FUNCTION: RALLYTROPHY 0x4bb3a0
// Tests g_segment against the triangles of one model. g_traceMode 0: returns the nearest hit as a fraction of the segment; 1: the same without
// the transparent texels; 2 (the only one used): adds the coverage of every hit to g_traceCoverage. Returns 0 once that reaches 1, 1.0 without a hit.
// What makes it match: count (own loop counter) takes ecx and the
// list's data eax; material's web takes edx, which splits the index web early (edi). With twoSided computed before the record is read, the records' begin is left ebx only.
// Then only s[k] * normal[k] ties were left: the inlined parameters' numbers mod 8 (start 0, record 1) and the record pointers' numbers 0 mod 4. The segment's named
// members, the `start` and `center` references, t2 with the offset taken off at once and FloatBits give these numbers (two of 384 grid forms were exact).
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
            Xform(&loc.start.x, &g_segment.start.x, m.m);
            Xform(&loc.end.x, &g_segment.end.x, m.m);
            loc.Update();
            seg = &loc;
        }
        float d;
        const Vec3& start = seg->start;
        d = DotZYX(n->ownBounds.center, seg->dir); d = d - seg->dist; // chained: VC6 re-associates the one-expression sum
        if (-n->ownBounds.radius <= d && d <= seg->len + n->ownBounds.radius) {
            Vec3 q = start;
            q += d * seg->dir;
            Vec3 df(q);
            df -= n->ownBounds.center;
            if (df.y * df.y + (df.z * df.z + df.x * df.x) <= n->ownBounds.radius * n->ownBounds.radius) {
                float best = 1.0f;
                for (unsigned i = 0; i < list->records.size(); i++) {
                    // The chunk list is indexed per use as the original loads it: each member is read through set->chunks[i].
                    // fakematch: the count is used once, by the loop's own counter (one variable for both gets the registers wrong).
                    unsigned cnt = set->chunks[i]->triangleCount;
                    Sprite* model = set->chunks[i]->material;
                    unsigned twoSided = model->flags & 1;
                    TriangleRecord* rec = list->records[i];
                    SceneVertex* verts = set->chunks[i]->vertices;
                    unsigned short* tri = set->chunks[i]->indices;
                    for (unsigned left = cnt; left != 0; left--, rec++, tri += 3) {
                        // The tests leave through `continue`.
                        if (!(twoSided != 0 || (d = DotZYX(rec->normal, seg->dir), FloatBits(d) <= 0)))
                            continue;
                        float r = rec->circle.radius;
                        const Vec3& center = rec->circle.center;
                        // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference sd; with seg->dir at the two reads 10 bytes differ.
                        const Vec3& sd = seg->dir; d = DotZYX(sd, center); d = d - seg->dist;
                        if (!(-r <= d && d <= r + seg->len))
                            continue;
                        Vec3 w = start;
                        w += d * sd;
                        Vec3 ef(w);
                        ef -= center;
                        float t;
                        float den;
                        float t2;
                        if (!(ef.y * ef.y + (ef.z * ef.z + ef.x * ef.x) <= r * r
                            && (t = DotZYX(start, rec->normal) - rec->offset,
                                t2 = DotZYX(seg->end, rec->normal) - rec->offset,
                                t2 * t <= 0.0f)))
                            continue;
                        den = DotZYX(seg->diff, rec->normal);
                        if (!((double)0.0001f <= (float)fabs(den)))
                            continue;
                        t = -(t / den);
                        if (!(t >= 0.0f && t <= 1.0f))
                            continue;
                        Vec3 hit = start;
                        hit += t * seg->diff;
                        if (!PointInTriangle(&hit, &rec->normal, &verts[tri[0]].position, &verts[tri[1]].position, &verts[tri[2]].position))
                            continue;
                        switch (g_traceMode) {
                        case 0:
                            if (t < best)
                                best = t;
                            break;
                        case 1:
                            if (t < best && SkySampleBit(model, tri, verts, &hit))
                                best = t;
                            break;
                        case 2:
                            g_traceCoverage = SkySampleBilinear(model, tri, verts, &hit) + g_traceCoverage;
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

// FUNCTION: RALLYTROPHY 0x4bba10
// Nearest-texel lookup in the 1-bit alpha image of the texture (Texture::alphaImage) under the point (barycentric weights of the triangle).
int SkySampleBit(Sprite* t, const unsigned short* tri, SceneVertex* verts, const Vec3* point)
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
    int u = (m->width - 1) & RoundF(fu);
    int v = (m->height - 1) & RoundF(fv);
    return (m->data[v * m->pitch + (u >> 3)] & (1 << (u & 7))) != 0;
}

// FUNCTION: RALLYTROPHY 0x4bbb30
// Bilinear filter of the 1-bit alpha image: the four corner texels weight (1-fx)(1-fy), fx(1-fy), (1-fx)fy, fx*fy. 1.0 without such an image.
// Why it matches: the tests read m->data directly; with the p0/p1/b0/b1 locals VC6 held pitch in a register, spilled r0 and gave r1 eax.
// History: analysis/history/unk_4bb260.md
float SkySampleBilinear(Sprite* t, const unsigned short* tri, SceneVertex* verts, const Vec3* point)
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
        unsigned iu = ((m->width * 0x10000 - 1U) | 0xffff) & RoundF(65536.0f * fu);
        unsigned iv = ((m->height * 0x10000 - 1U) | 0xffff) & RoundF(65536.0f * fv);
        unsigned col0 = iu >> 16;
        unsigned u1 = (m->width - 1U) & (col0 + 1);
        unsigned row0 = iv >> 16;
        float fx = (float)(iu & 0xffff) * 0.0000152587890625f;
        float fy = (float)(iv & 0xffff) * 0.0000152587890625f;
        int r0 = m->pitch * row0;
        // acc is a float, no double casts of fx / fy.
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
#include "triangle_projection.h"
#include "trace_node_sweep.h"

// Behind its use: visible before it, VC6 takes the value. In the original this is the 0.0f literal all files share, so `return 0.0f;`; with it the 15
// bytes of one dot product stand in another order (a tie), so the named constant stays: 4 bytes too many in .rdata.
extern const float g_floatZero = 0.0f;  // 0x4e134c
