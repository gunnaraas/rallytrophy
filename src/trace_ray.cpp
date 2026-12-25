// Merged translation unit (0x4ba440..0x4bbdef): former unk_4ba440.cpp + unk_4bb260.cpp + unk_4bb3a0.cpp (iteration 164 TU audit).
// Formerly src/unk_4bb170.cpp.
// Evidence: 0x581de8 (SegmentInfoGlobal), 0x581e20 (float), 0x581e24/0x581e28 (int) are referenced only from this range
// (0x4bb231/0x4bb251 in 0x4ba440, 0x4bb2a0..0x4bb376, 0x4bb3f7..0x4bb97f), so they are file-statics of one source file.
// 2026-12-14 (TU split, iteration 172): the merged unk_4ba440.cpp held five original TUs, cut at the ctype<wchar_t>::id pairs 0x4ba5c0, 0x4baf10,
// 0x4bb100, 0x4bb140 (tools/tu/boundary_map.py). This file: 0x4bb170..0x4bbb30 (pair 0x4bbdc0): the collision/sky-trace TU (the static objects 0x581de8..0x581e28 are referenced only from here).
#include <string>
#include "light.h"
#include <math.h>
#include <string.h>

#include "frustum_x87.h"

// 2026-12-25 (iteration 357): private to this file; were in include/light.h. Previous lines: commit 6ddca828.
struct SegmentInfo {
    float diff[3];                     // 0x00
    float start[3];                    // 0x0c
    float end[3];                      // 0x18
    float dir[3];                      // 0x24 (normalized b-a)
    float dist;                        // 0x30
    float len;                         // 0x34
    void Update();                                  // original: FUN_004bb170
};
// The global at 0x581de8: its constructor (0x490ad0) and destructor (0x402c90) are empty and out of line. Locals of
// SegmentInfo stay plain, so the constructor and destructor live on this derived type.
struct SegmentInfoGlobal : SegmentInfo {
    SegmentInfoGlobal();
    ~SegmentInfoGlobal();
};


// Copies one 3-float vector through pointers; VC6 keeps the stores (a plain member copy gets folded into the subtract).
static __forceinline void CopyVec3(float* d, const float* s)
{
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
}

// Scale a vector in place / dot product with the operand order of the original (see Update).
static __forceinline void Scale3(float* v, float s)
{
    v[0] *= s;
    v[1] *= s;
    v[2] *= s;
}

static __forceinline float Dot3(const float* p, const float* q)
{
    return p[2] * q[2] + p[1] * q[1] + p[0] * q[0];
}

// FUNCTION: RALLYTROPHY 0x4bb170
// Segment b-a, its length and unit direction, and the plane distance of a along it.
// Exact: dir[1]/dir[2] are stored after len and scaled through Scale3, so dir is re-read from memory; Dot3(a, dir)
// gives the a*dir operand order.
// fakematch: `*p + 0` is the only form that makes VC6 emit `fld len; fdivr 1.0f` instead of `fld 1.0f; fdiv len`.
// 2026-12-09 iteration 114: tried plain 1.0f/len, const& Scale3, Len3 helper, Div3/Recip helpers, `this` alias (size ok,
// but fdiv not fdivr), int/double literals: none give fdivr; `*(len*1.0f)` is equally steering.
// History: analysis/history/light.md
void SegmentInfo::Update()
{
    CopyVec3(diff, end);
    float x = diff[0] - start[0];
    diff[0] = x;
    float y = diff[1] - start[1], z = diff[2] - start[2];
    diff[1] = y;
    diff[2] = z;
    len = (float)sqrt(diff[2] * diff[2] + diff[1] * diff[1] + diff[0] * diff[0]);
    dir[0] = x;
    dir[1] = y;
    dir[2] = z;
    float* p = &len; // fakematch: len read through a pointer so VC6 reloads it for the reciprocal
    Scale3(dir, 1.0f / (*p + 0)); // fakematch: see above
    dist = Dot3(start, dir);
}

// Compiler-generated $E initialiser and atexit registration of this global.
// File-statics of the TU (only 0x4ba440-0x4bbdef reference 0x581de8..0x581e28).
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
static int g_traceMode;  // 0x581e28
static int DAT_00581e24;
static float g_traceCoverage;  // 0x581e20
static SegmentInfoGlobal g_segment;  // 0x581de8

// FUNCTION: RALLYTROPHY 0x4bb230
// SYMBOL: _$E14

// FUNCTION: RALLYTROPHY 0x4bb240
// SYMBOL: _$E16

// ---- former unk_4bb260.cpp ----
// Sky ray tracing (cdecl), 0x4bb260-0x4bbdef (bb3a0 lives elsewhere). Map: analysis/range-4b7a40.md.
#include "race.h"
#include "light.h"
#include "trace_ray.h"
#include "draw_globals.h"
#include "trace_node_sweep.h"
#include "triangle_math.h"

extern const float g_floatZero;  // 0x4e134c
// 2026-12-18 (iteration 267): 0x4b3470 is named BarycentricWeights (src/unk_4b3470.cpp; the calls below were FUN_004b3470). Old line:
#if 0
void FUN_004b3470(float* a, float* b, float* c, float* p, Vec3Slot* out); // 0x4b3470
#endif
// 2026-12-22 (iteration 288): the weights are a Vec3. Previous line (commit 616d4ef):
// `void BarycentricWeights(float* a, float* b, float* c, float* p, Vec3Slot* out); // 0x4b3470`.

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// FUNCTION: RALLYTROPHY 0x4bb260
// Traces the segment from -> to against every flagged node of the scene tree (depth-first over firstChild/next);
// returns the nearest hit fraction left in DAT_00581e20, or 1.0 as soon as a node reports no closer hit.
float TraceRay(DrawContext* world, const Vec3* from, const Vec3* to)
{
    g_segment.start[0] = from->x;
    g_segment.start[1] = from->y;
    g_segment.start[2] = from->z;
    g_segment.end[0] = to->x;
    g_segment.end[1] = to->y;
    g_segment.end[2] = to->z;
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

// 2026-12-20 (iteration 279): TraceMat was a view of SceneTransform (include/scene_object.h: the same empty ctor / dtor, SetInverseOf
// 0x472c90); TraceNodeSweep's inverse is a SceneTransform. Old text:
#if 0
class TraceMat {
public:
    TraceMat() {}
    ~TraceMat() {}
    void SetInverseOf(const float* src);   // original: FUN_00472c90
    float m[16];
};
#endif
__forceinline void AddTo(Vec3& a, const Vec3& b) { a.x = a.x + b.x; a.y = a.y + b.y; a.z = a.z + b.z; }
// 2026-12-20 (iteration 279): the corners are the vertex positions (float*, as the definition fun_004b3ee0 in src/unk_4b3470.cpp). Old line:
#if 0
char __cdecl PointInTri(float* pt, float* n, char* a, char* b, char* c);   // original: FUN_004b3ee0
#endif
// 2026-12-20 (iteration 280): TriTestA / TriTestB were this file's SkySampleBit / SkySampleBilinear (0x4bba10 / 0x4bbb30) declared
// a second time; the sweep calls them with the chunk's material and vertices (include/unk_4bb260.h). Old lines:
#if 0
int __cdecl TriTestA(void* model, unsigned short* tri, void* verts, float* pt);   // original: FUN_004bba10
float __cdecl TriTestB(void* model, unsigned short* tri, void* verts, float* pt); // original: FUN_004bbb30
#endif

// 2026-12-22 (iteration 298): the sweep's dot products in z, y, x order ((z + y) + x, the sums the chains computed; x87check 0
// regrouped), the spelling of the exact siblings ParallelShadow::RasteriseObject 0x4721b0's DotZYX (src/unk_46fdf0.cpp) and
// ColModel's PlaneD 0x41a890 (src/unk_419f00.cpp); one overload per argument kind (Vec3 rows / bounds centre, float[3] normals and
// SegmentInfo vectors).
static inline float DotZYX(const Vec3& a, const Vec3& b) { return a.z * b.z + a.y * b.y + a.x * b.x; }
static inline float DotZYX(const Vec3& a, const float* b) { return a.z * b[2] + a.y * b[1] + a.x * b[0]; }
static inline float DotZYX(const float* a, const Vec3& b) { return a[2] * b.z + a[1] * b.y + a[0] * b.x; }
static inline float DotZYX(const float* a, const float* b) { return a[2] * b[2] + a[1] * b[1] + a[0] * b[0]; }
// 2026-12-24 (iteration 344): FloatBits as in the collision units (was NotPositive, tagged for its symbol count): the original compares the bits. Previous lines: commit fe3d8011.
static inline int FloatBits(const float& f) { return *(const int*)&f; }
#if 0 // 2026-12-18 (iteration 263): df / ef are Vec3 now (named members give the original x, z, y order of the squared sums)
struct GV3 { float v[3]; GV3() {} ~GV3() {} };
#endif
// 2026-12-15 (iteration 220): `struct TraceGuard { ~TraceGuard() {} };` (an empty stand-in for EH state 0) retired: state 0 is the SegmentInfo local itself.
// SegmentInfo locals are plain in the header; this function's local has an empty ctor/dtor (state 0 at the lowest frame slot, 0x38 bytes).
// 2026-12-18 (iteration 263): one 0x20-byte triangle record of TraceNode::triData[i] (was read as raw float offsets tv[k] / p[k]).
// Lead (header, not done here): triData is std::vector<TraceTri*>* and the record belongs in include/trace_node_sweep.h; then the cast at the use goes.
// 2026-12-18 (iteration 264): done: TraceTri is in include/unk_4bb3a0.h and triData is std::vector<TraceTri*>*. Old line:
#if 0
struct TraceTri { float normal[3]; float plane; float centre[3]; float radius; };
#endif
struct TraceSeg : SegmentInfo { TraceSeg() {} ~TraceSeg() {} };
__forceinline void Sub3(float* o, const float* a, const float* b) { o[0] = a[0] - b[0]; o[1] = a[1] - b[1]; o[2] = a[2] - b[2]; }
extern const float g_floatZero;  // 0x4e134c
// FUNCTION: RALLYTROPHY 0x4bb3a0
// Sweeps a segment against the triangles of a model and its children; returns the nearest hit as a fraction of the segment.
// 2026-12-23 (iteration 333): EXACT (100 -> 0; x87check 30 / 30 events, 0 differ). Previous lines: commit 4063a3db. Traced: count (own loop counter) takes ecx and the
// list's data eax; material's web takes edx, which splits the index web early (edi). With twoSided computed before the record is read, the records' begin is left ebx only.
// Then only s[k] * normal[k] ties were left: the inlined parameters' numbers mod 8 (start 0, record 1) and the record pointers' numbers 0 mod 4. The segment's named
// members, the `start` and `center` references, t2 with the offset taken off at once and NotPositive give these numbers (two of 384 grid forms were exact).
// History: analysis/history/trace_ray.md
float __cdecl TraceNodeSweep(ModelObject* n)
{
    TraceSeg loc;
    MeshTriangleCache* list = n->triangleCache;
    MeshNode* set = n->meshes.At(0);
    if (list != 0 && set != 0) {
        SegmentInfo* seg = &g_segment;
        if ((n->flags & 4) == 0) {
            if ((n->flags & 8) == 0)
                return 1.0f;
            SceneTransform m;
            // 2026-12-22 (iteration 298): DotZYX rows. Previous lines (commit 10ee0b4): `float* w = n->world.m;`, `m.SetInverseOf(n->world);`,
            // `m.m[12] = -(w[14] * w[2] + w[13] * w[1] + w[12] * w[0]);`, `m.m[13] = -(w[14] * w[6] + w[13] * w[5] + w[12] * w[4]);`,
            // `m.m[14] = -(w[14] * w[10] + w[13] * w[9] + w[8] * w[12]);`.
            const SceneTransform& w = n->world;
            m.SetInverseOf(w);
            m.m[12] = -DotZYX(w.Row(0), w.translation());
            m.m[13] = -DotZYX(w.Row(1), w.translation());
            m.m[14] = -DotZYX(w.Row(2), w.translation());
            Xform(loc.start, g_segment.start, m.m);
            Xform(loc.end, g_segment.end, m.m);
            loc.Update();
            seg = &loc;
        }
        float d;
        const Vec3& start = *(Vec3*)seg->start;
        // 2026-12-22 (iteration 298): DotZYX. Previous line (commit 10ee0b4): `float* dir = s + 9; d = n->boundsA.c.z * dir[2]; d =
        // n->boundsA.c.y * dir[1] + d; d = n->boundsA.c.x * dir[0] + d; d = d - s[12];` (same trailing comment).
        d = DotZYX(n->ownBounds.center, seg->dir); d = d - seg->dist; // chained: VC6 re-associates the one-expression sum
        if (-n->ownBounds.radius <= d && d <= seg->len + n->ownBounds.radius) {
            Vec3 q = start;
            AddTo(q, d * *(Vec3*)seg->dir);
            Vec3 df;
            Sub3(&df.x, &q.x, &n->ownBounds.center.x);
            if (df.y * df.y + (df.z * df.z + df.x * df.x) <= n->ownBounds.radius * n->ownBounds.radius) {
                float best = 1.0f;
                for (unsigned i = 0; i < list->records.size(); i++) {
                    // 2026-12-22 (iteration 307): the chunk list is indexed per use as the original loads it (material and count from one
                    // read, vertices and indices from two more); was `MeshChunk** parts = set->chunks.begin();` + parts[i] (commit 75f23497).
                    // 2026-12-23 (iteration 333): each member is read through set->chunks[i]; was a chunk pointer for material and count.
                    // fakematch: the count is used once, by the loop's own counter (one variable for both gets the registers wrong).
                    unsigned cnt = set->chunks[i]->triangleCount;
                    Sprite* model = set->chunks[i]->material;
                    unsigned twoSided = model->flags & 1;
                    TriangleRecord* rec = list->records[i];
                    SceneVertex* verts = set->chunks[i]->vertices;
                    unsigned short* tri = set->chunks[i]->indices;
                    for (unsigned left = cnt; left != 0; left--, rec++, tri += 3) {
                        // 2026-12-22 (iteration 298): DotZYX here and for t / t2 / den below. Previous lines (commit 10ee0b4): `(d =
                        // rec->normal[2] * s[11], d = rec->normal[1] * s[10] + d, d = s[9] * rec->normal[0] + d, *(int*)&d <= 0)`, `(t = (s[5] *
                        // rec->normal[2] + s[4] * rec->normal[1] + rec->normal[0] * s[3]) - rec->offset,`, `t2 = s[8] * rec->normal[2], t2 = s[7] *
                        // rec->normal[1] + t2, t2 = s[6] * rec->normal[0] + t2,`, `den = s[2] * rec->normal[2] + s[1] * rec->normal[1] + s[0] *
                        // rec->normal[0];`.
                        // 2026-12-22 (iteration 307): the tests leave through `continue` (were nested ifs: commit 75f23497).
                        if (!(twoSided != 0 || (d = DotZYX(rec->normal, seg->dir), FloatBits(d) <= 0)))
                            continue;
                        float r = rec->circle.radius;
                        const Vec3& center = rec->circle.center;
                        float* sd = seg->dir; d = sd[2] * center.z; d = sd[1] * center.y + d; d = sd[0] * center.x + d; d = d - seg->dist;
                        if (!(-r <= d && d <= r + seg->len))
                            continue;
                        Vec3 w = start;
                        AddTo(w, d * *(Vec3*)sd);
                        Vec3 ef;
                        Sub3(&ef.x, &w.x, &center.x);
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
                        AddTo(hit, t * *(Vec3*)seg->diff);
                        if (!PointInTriangle(&hit, &rec->normal, &verts[tri[0]].position, &verts[tri[1]].position, &verts[tri[2]].position))
                            continue;
                        switch (g_traceMode) {
                        case 0:
                            if (t < best)
                                best = t;
                            break;
                        case 1:
                            // 2026-12-20 (iteration 280 merge): TriTestA / TriTestB calls renamed to the real samplers (previous lines: commit 9fed5b1).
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
// Nearest-texel lookup in the 1-bit shade map under the point (barycentric weights of the triangle).
// 2026-12-20 (iteration 280 merge): retyped onto MeshMaterial / VidImage / SceneVertex (SkyTexOwner / SkyShadeMap retired, the
// `verts + tri[n] * 0x2c` raw offsets gone); previous body: commit 9fed5b1.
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
    Vec3 w; // 2026-12-22 (iteration 288): was `Vec3Slot w;` (commit 616d4ef)
    BarycentricWeights(&a.position, &b.position, &c.position, point, &w);
    float fu = (w.x * a.u + w.y * b.u + w.z * c.u) * m->width;
    float fv = (w.x * a.v + w.y * b.v + w.z * c.v) * m->height;
    int u = (m->width - 1) & RoundF(fu);
    int v = (m->height - 1) & RoundF(fv);
    return (m->data[v * m->pitch + (u >> 3)] & (1 << (u & 7))) != 0;
}

// FUNCTION: RALLYTROPHY 0x4bbb30
// Bilinear filter of the 1-bit shade map: the four corner texels weight (1-fx)(1-fy), fx(1-fy), (1-fx)fy, fx*fy.
// Why it matches: the tests read m->bits directly; with the p0/p1/b0/b1 locals VC6 held pitch in a register, spilled r0 and gave r1 eax.
// History: analysis/history/unk_4bb260.md
// 2026-12-20 (iteration 280 merge): retyped onto MeshMaterial / VidImage / SceneVertex (SkyTexOwner / SkyShadeMap retired, the
// `verts + tri[n] * 0x2c` raw offsets gone); previous body: commit 9fed5b1.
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
        Vec3 w; // 2026-12-22 (iteration 288): was `Vec3Slot w;` (commit 616d4ef)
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
        // 2026-12-24 (iteration 339): acc is a float, no double casts of fx / fy. Previous lines: commit 49036c08.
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

// ---- former unk_4bb3a0.cpp ----
// 0x4bb3a0: sweep a segment-vs-sphere test over a scene node's model triangles.
#include <string>
#include "triangle_projection.h"
#include "trace_node_sweep.h"

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
SegmentInfoGlobal::SegmentInfoGlobal() {}
SegmentInfoGlobal::~SegmentInfoGlobal() {}

// Behind its use: visible before it, VC6 takes the value. 2026-12-24 (iteration 348): in the original this is the 0.0f literal all files share, so
// `return 0.0f;`; with it the 15 bytes of one dot product stand in another order (a tie), so the named constant stays: 4 bytes too many in .rdata.
extern const float g_floatZero = 0.0f;  // 0x4e134c
