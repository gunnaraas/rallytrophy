// Merged translation unit (0x4ba440..0x4bbdef): former unk_4ba440.cpp + unk_4bb260.cpp + unk_4bb3a0.cpp (iteration 164 TU audit).
// Evidence: 0x581de8 (SegmentInfoGlobal), 0x581e20 (float), 0x581e24/0x581e28 (int) are referenced only from this range
// (0x4bb231/0x4bb251 in 0x4ba440, 0x4bb2a0..0x4bb376, 0x4bb3f7..0x4bb97f), so they are file-statics of one source file.
// 2026-12-14 (TU split, iteration 172): the merged unk_4ba440.cpp held five original TUs, cut at the ctype<wchar_t>::id pairs 0x4ba5c0, 0x4baf10,
// 0x4bb100, 0x4bb140 (tools/tu/boundary_map.py). This file: 0x4bb170..0x4bbb30 (pair 0x4bbdc0): the collision/sky-trace TU (the static objects 0x581de8..0x581e28 are referenced only from here).
#include <string>
#include "unk_4ba440.h"
#include <math.h>
#include <string.h>

#include "unk_4ba440_x87.h"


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
// History: analysis/history/unk_4ba440.md
void SegmentInfo::Update()
{
    CopyVec3(diff, b);
    float x = diff[0] - a[0];
    diff[0] = x;
    float y = diff[1] - a[1], z = diff[2] - a[2];
    diff[1] = y;
    diff[2] = z;
    len = (float)sqrt(diff[2] * diff[2] + diff[1] * diff[1] + diff[0] * diff[0]);
    dir[0] = x;
    dir[1] = y;
    dir[2] = z;
    float* p = &len; // fakematch: len read through a pointer so VC6 reloads it for the reciprocal
    Scale3(dir, 1.0f / (*p + 0)); // fakematch: see above
    dist = Dot3(a, dir);
}

// Compiler-generated $E initialiser and atexit registration of this global.
// File-statics of the TU (only 0x4ba440-0x4bbdef reference 0x581de8..0x581e28).
static SegmentInfoGlobal DAT_00581de8;
static float DAT_00581e20;
static int DAT_00581e24, DAT_00581e28;

// FUNCTION: RALLYTROPHY 0x4bb230
// SYMBOL: _$E14
void Anchor4bb230();

// FUNCTION: RALLYTROPHY 0x4bb240
// SYMBOL: _$E16
void Anchor4bb240();

// ---- former unk_4bb260.cpp ----
// Sky ray tracing (cdecl), 0x4bb260-0x4bbdef (bb3a0 lives elsewhere). Map: analysis/range-4b7a40.md.
// unk_481390.h carries a partial view of the draw context under the same name; keep it out of the way.
#define DrawContext SessionDrawContextView
#define DAT_00581de4 SessionDAT_00581de4
#include "unk_481390.h"
#undef DrawContext
#undef DAT_00581de4
#include "unk_4ba440.h"
#include "unk_4bb260.h"
#include "unk_4b7a40.h"
#include "unk_4bb3a0.h"

extern float DAT_004e1348, DAT_004e134c, DAT_004e138c, DAT_004e1ff4, DAT_004e2058;
// 2026-12-18 (iteration 267): 0x4b3470 is named BarycentricWeights (src/unk_4b3470.cpp; the calls below were FUN_004b3470). Old line:
#if 0
void FUN_004b3470(float* a, float* b, float* c, float* p, Vec3Slot* out); // 0x4b3470
#endif
// 2026-12-22 (iteration 288): the weights are a Vec3. Previous line (commit 616d4ef):
// `void BarycentricWeights(float* a, float* b, float* c, float* p, Vec3Slot* out); // 0x4b3470`.
void BarycentricWeights(float* a, float* b, float* c, float* p, Vec3* out); // 0x4b3470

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
float TraceRay(DrawContext* world, const float* from, const float* to)
{
    DAT_00581de8.a[0] = from[0];
    DAT_00581de8.a[1] = from[1];
    DAT_00581de8.a[2] = from[2];
    DAT_00581de8.b[0] = to[0];
    DAT_00581de8.b[1] = to[1];
    DAT_00581de8.b[2] = to[2];
    DAT_00581de8.Update();
    DAT_00581e24 = 0;
    DAT_00581e28 = 2;
    DAT_00581e20 = 0;
    for (int i = 0; i < world->roots.m_count; i++) {
        SceneNode* node = world->roots.m_data[i];
        SceneNode* stack[128];
        int depth = 0;
        SceneNode** sp = 0;
        if (node)
            sp = stack;
        while (node) {
            if (node->type == 1 && (node->boundsA.flags & 1)) {
                TraceNodeSweep((ModelObject*)node);
                if (!(DAT_00581e20 < 1.0f))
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
    return DAT_00581e20;
}

// FUNCTION: RALLYTROPHY 0x4bba10
// Nearest-texel lookup in the 1-bit shade map under the point (barycentric weights of the triangle).
// 2026-12-20 (iteration 280 merge): retyped onto MeshMaterial / VidImage / SceneVertex (SkyTexOwner / SkyShadeMap retired, the
// `verts + tri[n] * 0x2c` raw offsets gone); previous body: commit 9fed5b1.
int SkySampleBit(MeshMaterial* t, const unsigned short* tri, SceneVertex* verts, float* point)
{
    VidImage* m;
    m = 0;
    if (t->texture != 0)
        m = t->texture->alphaImage;
    if (m == 0)
        return 1;
    float* a = &verts[tri[0]].position.x;
    float* b = &verts[tri[1]].position.x;
    float* c = &verts[tri[2]].position.x;
    Vec3 w; // 2026-12-22 (iteration 288): was `Vec3Slot w;` (commit 616d4ef)
    BarycentricWeights(a, b, c, point, &w);
    float fu = (w.x * a[7] + w.y * b[7] + w.z * c[7]) * m->width;
    float fv = (w.x * a[8] + w.y * b[8] + w.z * c[8]) * m->height;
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
float SkySampleBilinear(MeshMaterial* t, const unsigned short* tri, SceneVertex* verts, float* point)
{
    VidImage* m;
    m = 0;
    if (t->texture != 0)
        m = t->texture->alphaImage;
    if (m == 0)
        return DAT_004e1348;
    {
        float* a = &verts[tri[0]].position.x;
        float* b = &verts[tri[1]].position.x;
        float* c = &verts[tri[2]].position.x;
        Vec3 w; // 2026-12-22 (iteration 288): was `Vec3Slot w;` (commit 616d4ef)
        BarycentricWeights(a, b, c, point, &w);
        float fu = (w.x * a[7] + w.y * b[7] + w.z * c[7]) * (float)m->width - 0.5f;
        float fv = (w.x * a[8] + w.y * b[8] + w.z * c[8]) * (float)m->height - 0.5f;
        if (t->flags & 4) {
            if (fu < DAT_004e134c)
                fu = DAT_004e134c;
            else {
                float lim = (float)(m->width - 1);
                if (!(fu < lim))
                    fu = lim;
            }
        }
        if (t->flags & 8) {
            if (fv < DAT_004e134c)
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
        double acc = DAT_004e134c;
        int r1 = ((m->height - 1U) & (row0 + 1)) * m->pitch;
        if (m->data[r0 + (col0 >> 3)] & (1 << (col0 & 7)))
            acc = (DAT_004e1348 - (double)fx) * (DAT_004e1348 - (double)fy);
        if (m->data[r0 + (u1 >> 3)] & (1 << (u1 & 7)))
            acc = (DAT_004e1348 - (double)fy) * (double)fx + acc;
        if (m->data[r1 + (col0 >> 3)] & (1 << (col0 & 7)))
            acc = (DAT_004e1348 - (double)fx) * (double)fy + acc;
        if (m->data[r1 + (u1 >> 3)] & (1 << (u1 & 7)))
            acc = (double)fy * (double)fx + acc;
        return (float)acc;
    }
}

// ---- former unk_4bb3a0.cpp ----
// 0x4bb3a0: sweep a segment-vs-sphere test over a scene node's model triangles.
#include <string>
#include "unk_41d7d0.h"
#include "unk_4bb3a0.h"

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
__forceinline void Sub3(float* o, const float* a, const float* b) { o[0] = a[0] - b[0]; o[1] = a[1] - b[1]; o[2] = a[2] - b[2]; }
#if 0 // 2026-12-18 (iteration 263): df / ef are Vec3 now (named members give the original x, z, y order of the squared sums)
struct GV3 { float v[3]; GV3() {} ~GV3() {} };
#endif
// 2026-12-15 (iteration 220): `struct TraceGuard { ~TraceGuard() {} };` (an empty stand-in for EH state 0) retired: state 0 is the SegmentInfo local itself.
// SegmentInfo locals are plain in the header; this function's local has an empty ctor/dtor (state 0 at the lowest frame slot, 0x38 bytes).
// 2026-12-18 (iteration 263): one 0x20-byte triangle record of TraceNode::triData[i] (was read as raw float offsets tv[k] / p[k]).
// Lead (header, not done here): triData is std::vector<TraceTri*>* and the record belongs in include/unk_4bb3a0.h; then the cast at the use goes.
// 2026-12-18 (iteration 264): done: TraceTri is in include/unk_4bb3a0.h and triData is std::vector<TraceTri*>*. Old line:
#if 0
struct TraceTri { float normal[3]; float plane; float centre[3]; float radius; };
#endif
struct TraceSeg : SegmentInfo { TraceSeg() {} ~TraceSeg() {} };
extern float DAT_004e134c, DAT_004e1348;
extern double DAT_004e2a98; // 0.0001
// 2026-12-20 (iteration 279): the corners are the vertex positions (float*, as the definition fun_004b3ee0 in src/unk_4b3470.cpp). Old line:
#if 0
char __cdecl PointInTri(float* pt, float* n, char* a, char* b, char* c);   // original: FUN_004b3ee0
#endif
char __cdecl PointInTri(float* pt, float* n, float* a, float* b, float* c);   // original: FUN_004b3ee0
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
static inline float DotZYX(const float* a, const float* b) { return a[2] * b[2] + a[1] * b[1] + a[0] * b[0]; }
// NONMATCHING: RALLYTROPHY 0x4bb3a0
// Logic complete; original keeps the node in ebx and 0 in edi, and orders the translation dot-products differently (1662 vs 1635 bytes).
// Tried 2026-10-30 night: AddTo inline vec add, copy-init Vec3, switch(DAT_00581e28), d/e/facing in dead param slot, GV3 memory diff vectors, TraceMeshPart nTris at 0x0e, guard first, reversed dot order; still differs: original keeps 0 in edi (i=0 CSE'd with push 0/cmp), c/rad reloaded from [ebx+0xc4] without address CSE, translation dot loads w[14] first, stack slot order.
// Re-pass 2026-11-01: all 15 float sums re-associated to the asm fadd order (m12-14, d, df, tri d, ef, t, second, den; rounding fix, score unchanged 251 insns); also tried zero-in-edi (i/volatile z at top), set/list/seg/guard declaration order, volatile list load: no change or worse.
// Pass 2026-11-13 (big-function agent): 252 -> 206 insns differ, size 1616 -> 1633 (orig 1635). Kept: sphere centre/radius read straight from the node (CC/RAD macros), parts[i] re-read per member, p = tv+24 via the re-read, dir pointer for the first sphere dot and first loop dot, if(cnt) do-while. Rejected: zero-in-edi via i declared early (pools 0 but spills i), inlined dq, named SegmentInfo fields, dir for the 2nd loop dot. Still open: 0 pooled in edi / node in ebx, tv kept in a stack slot with tris in ebx, 2nd loop dot lea of &s[9].
// Pass 2026-11-15 (r15): 206 -> 204 insns differ (per-iteration loads reordered: model, tri, p, then twoSided); zero-in-edi/i-early/list-size/CC-form/df-without-q variants all no gain or worse.
// Pass 2026-11-17 (ws3): 204 -> 202 (guard declared after loc); df accumulate/CC pointer/reordered, twoSided in loop/inline, list re-read via n, hoisted size: no gain or worse.
// Pass 2026-12-06 (rung 10, Sonnet): 1155 -> 912 differing bytes (1633 -> 1644; instruction diff lines 255 -> 153). The first ~170 instructions now match exactly (node in ebx, 0 pooled in edi, `cmp esi,edi`, prologue order). Levers: (1) NO nParam reference hack: d is a plain `float d` declared after the Xform block, so VC6 puts d/t and the Xform temps in the dead [ebp+8] param slot by itself; param named n directly (no copy). (2) TraceGuard g declared FIRST (EH state store before the At call, 0 shared via edi). (3) `unsigned i = 0;` declared inside the `if (-RAD <= d ...)` block BEFORE `Vec3 q` (any later spot or `for (unsigned i = 0;...)` loses the pooled 0; the cost is one early store of i that the original does at the loop head). (4) seg declared inside the list/set block so esi is free for list. (5) Sub3 forceinline for df = q - centre gives `fld q.x; fsub centre`. (6) dq as one inline expression in the if (RAD loaded first), t >= DAT_004e134c, TriTestA returns int (test eax,eax). Open: the early i store, begin held in ebx at the loop head (tv/p regs follow), s[13]+RAD operand order (orig fld s[13]; fadd RAD), first loop dot via direct s[9..11] while 2nd dot uses a lea &s[9] (CSE of s+9 with `dir` defeats it), tail `jne/jmp` shape of the cnt loop.
// 2026-12-08 (rung 3, ~20 compiles, no change kept): d <= s[13] + RAD operand forms (RAD + s[13], cast, named sl local: never the original's fld s[13]; fadd RAD); unsigned i = 0 placement (after best 1649, top of function, const z0, while loop: no gain); caching list->begin() in a local gives 1631 (4 short) but 913 differing: the original keeps begin in ebx (spilled) and reloads tv into ebx, ours keeps begin in edx and tv in edi; 7 tv declaration positions no help.
// 2026-12-09 (rung 2, ~70 compiles): kept (insdiff --norm 153 -> 147): `DAT_00581e20 >= DAT_004e1348` for the final return test (original operand order; removes the jne/jmp return hop), den test and t-range as nested ifs (original pops den inline), and the first dot product inside the condition `twoSided != 0 || (d = ..., d <= 0)` (original tests twoSided before the dot). Size stays 1645 vs 1635. Tried without gain: p = tv + 6 (1631, but tv takes ebx and tri spills; 223-229 lines), tv/tri/model/cnt/verts declaration orders, tv/cnt declared outside the loops, tv address-taken/volatile/char*/unsigned pun, dots via p[-6], r*r >= eq / !(eq > r*r) / inline eq (flips fcompp polarity but adds fcomp st(1) pop or fst), final return via local/goto/cast, early-return else form, for/while forms of the cnt loop. Open: tv should live in a stack slot with tri in ebx (allocator gives ebx to tv as soon as tv is a real local), i in the pooled-zero edi with slot -0x10.
// 2026-12-13 (iteration 133, rung 3b, ~380 compiles incl. a 360-permutation search): kept (insdiff --norm 123 -> 111, differing bytes 926 -> 917, size still 1645 vs 1635): p = tv+24 declared inside `if (cnt != 0) {` (original computes it after the cnt test) and the per-iteration decls reordered cnt, tv, verts, model, twoSided, tri (all 360 orders of the six tried; best 111). Tried without gain: PartAt() forceinline accessor for parts[i] (original reloads parts[i] 3x, ours CSEs; no change), p = tv + 6 inside the block (1625 bytes, 122). Open: original keeps list->begin in ebx and spills tv to a slot, p = lea [tv_slot+24] after the test (ours holds tv in edi and stores it to the param slot), early i store, s[13]+RAD operand order.
// 2026-12-14 (iteration 150, rung 3b, ~18 compiles, no change kept): tv dropped for p[-6] (1615, 159 lines, worse), p = tv + 6 again (1625, 120), -RAD/-r compare as !(d < -r), first dot with d += , while form of the i loop, for(;;) form of the cnt loop, tv/model/twoSided order, t/t2/den declared at outer scope: all unchanged (1645, 111 lines). Left: begin in ebx with tv spilled, early i store, s[13]+RAD operand order.
// 2026-12-14 (iteration 156, rung 3b, ~28 compiles): kept (insdiff --norm 111 -> 107, differing bytes 917 -> 909, size still 1645 vs 1635): `s[13] + nf[0x31]` for the sphere-limit test (fixes the original's fld s[13]; fadd RAD operand order) and `dir[0] * tv[0]` for the third dot term. Tried without gain: sl reference for s[13] (113), dir[4], `p` declared first in the iteration (155), while(cnt) with if dropped (115), den test as !(a > b) / >=, r*r >= eq / !(r*r < eq) (fcomp st(1)+fstp instead of fcompp), early-declared i with `for (i = 0;`, best before i, vector reference, dir for the other two loop dots (111). `dir[0] * p[-6]` gives size 1643 but 126 lines/919 bytes (kept dir[0]*tv[0]). Left: early i store, begin in ebx with tv spilled and p = lea [tv_slot+24], den-fail pop inline (ours shares the pop with the loop tail: extra jmp hop), fxch before fcompp, tv held in edx (orig) vs reloaded (ours), copy-register rotation at the hit copy.
// 2026-12-14 merge review: NOT kept: `s[13] + nf[0x31]` spells RAD differently from the `-RAD` in the same test only to steer the operand order (steering); dir[0] alone measures 917 / 111 (no gain), so the file is unchanged.
// 2026-12-14 (iteration 166, rung 3b, ~6 compiles, new TU context): kept the natural cleanup of dropping the byte-identical TraceXform copy for the shared Xform (same bytes, 1645 / 917 / 205 lines unchanged); the file-static 0x581de8/e20/e24/e28 already address as the original does (no load-width or direct/indirect hunk in insdiff); `int i` (917/205) and signed loop test (925/204) no gain. Left as before: early i store, begin in ebx with tv spilled, s[13]+RAD operand order.
// 2026-12-15 (iteration 216, position-read lever, 2 compiles): the inverse's translation sums read through `n->world.translation().x/.y/.z` (TraceNode is a SceneNode; with and without a const ScenePoint& local) instead of w[12..14]: 1645 -> 1672 bytes, 917 -> 1373 differing; the first 170 instructions already matched, so not kept.
// 2026-12-15 (iteration 220, ehcheck --nonmatching, 2 compiles): the original's unwind state 0 is the 0x38-byte SegmentInfo `loc` (frame slot -0xec, the lowest) with an empty dtor, not a separate one-byte guard: `TraceGuard g` removed, `TraceSeg loc` (SegmentInfo with empty ctor/dtor, declared first) is state 0. EH slot order now equals the original's (frame offsets of states 2/4/5 still 4 bytes off); 1645 / 1635 bytes, 917 differing (unchanged). Declaring loc after list/set gave 935 differing.
// 2026-12-17 (iteration 256, math-level sweep): fabsf: no change.
// 2026-12-18 (iteration 263, ~70 compiles): kept, 917 -> 745 differing (1645 -> 1630 B, orig 1635), raw insdiff -/+ lines 301 -> 172,
// --norm 107 -> 77; previous body: commit 0795377. Same values everywhere. (1) The triangle records are typed (TraceTri, one pointer `rec`
// stepped by rec++) and ef = w - rec->centre goes through Sub3(&ef.x, &w.x, rec->centre): VC6 then bases the strength-reduced record
// pointer on &centre[2] (+0x18, edi) and keeps rec itself in its slot (the IV-base lever, iteration 256), so the old double load of
// (*list)[i] for p / tv and the extra IV arithmetic are gone (1645 -> 1625 B). (2) `for (unsigned i = 0; ...)` again: with (1) the
// i = 0 store lands at the loop head and i in [ebp-0x10] (orig), 922 -> 789. (3) the sphere dot as `sd[2] * c[2]` (sd for all three
// terms, and AddTo(w, d * sd)): the original's `lea ecx,[esi+0x24]` base, best/rec slots now the original's (789 -> 755, 1632 B).
// (4) model declared first (model, cnt, rec, verts, twoSided, tri; 8 of the 360 orders tried: begin now in ebx at the loop test, as
// the original; 302145 gives 1635 B / 711 but rotates the i / begin slots, 198 lines). (5) the cnt loop as `for (; cnt != 0; cnt--,
// rec++, tri += 3)` (same code as if + do-while, 171 -> 167 lines). (6) df / ef as Vec3 with named members and the squared sums inline
// `y*y + (z*z + x*x) <= R*R`: VC6 emits the original x, z, y order at both sites and, at the ef site, the original `fld r; fmul r;
// fcompp; test ah,1` (no fxch); GV3 retired (`#if 0`). Tried without gain: an index loop `for (j...) &tv[j]` (1624 B / 1006, no
// countdown, rec+0x10 base), rec++ with plain field reads (no &centre[2] base: one IV, 1605 / 1304), ef by the 3-float ctor (IV base
// moves, 559 lines), df by the 3-float ctor (kept on the x87 stack, 430 lines), inline eq as `r*r >= ...` (r*r first) or with the
// array spelling (fst ef[2], z first), `r*r >= eq` (fcomp st(1) + fstp), the first loop dot's s[9]*n[0] operand order (5 spellings,
// rec declared at 3 earlier spots: VC6 always loads [edx] first), the translation rows written x-first or through `t = w + 12`
// (identical / re-associated), `continue` for the den test (den pop inline as the original, but cnt / verts and q / w / ef slots rotate:
// 760 / 232; an `else continue;` too; the whole body in continue form 1413), `for (j = 0; j < cnt; j++...)` counters (1278 / 1291),
// `dir` instead of sd (744 / 178). Left: the loop head (the original reloads parts[i] three times and keeps set->parts in eax),
// the den-fail pop inline + near jmp (3 bytes; only the continue form gives it), the w copy / call push registers that follow,
// the translation-row and s[13] + RAD operand orders, the final return's `mov ecx,[ebp-0xc]` placement.
// 2026-12-18 (iteration 264): `std::vector<TraceTri*>* list` and `TraceTri* rec = (*list)[i];` (the header's real element type; the
// `(TraceTri*)(*list)[i]` cast is gone; previous lines: commit 26f2d14).
// 2026-12-20 (iteration 278, ~45 compiles): kept (readability, typed members): the node's bounding sphere is n->boundsA.c / .d and the
// world matrix n->world.m (TraceNode is a SceneNode) instead of `float* nf = (float*)n` with the CC(k) / RAD raw-offset macros and
// `nf + 0x18`; replaced lines: commit d3332be. 745 -> 756 differing (1630 B), raw insdiff 172 -> 174: the sphere-limit test now loads
// s[13] first as the original (`fld [esi+0x34]; fadd [ebx+0xc4]`) and the loop's sd dot loads [edx] first, but the first sphere dot
// flips to `fld dir[2]; fmul c.z` (commutative tie; `dir[k] * c.k`, a `const ScenePoint& c`, all identical). The `(&n->boundsA.c.x)[k]`
// macro keeps 745 exactly (identical bytes), so the +11 is the named-member operand tie, not a different computation.
// Size gap read again: the 5 missing bytes are the loop head's two reloads of the chunk pointer (+6: the original reads set->parts[i]
// three times, ours CSEs it) and the den-fail pop placement (-1 net). Header lead (prototyped in a scratch copy, include/ not touched):
// TraceNode is ModelObject (meshes 0x124 = MeshList, At = 0x4a6800 MeshList::At; triangleCache 0x128, whose records vector is the
// triData list; TraceTri = TriangleRecord with circle (SceneSphere); TraceMeshSet = MeshNode, parts = chunks (MeshChunkVec, a
// std::vector<MeshChunk*>), TraceMeshPart = MeshChunk: model = material (twoSided = material->flags & 1), verts = vertices, tris =
// indices, nTris = triangleCount; TraceMat::SetInverseOf is SceneTransform's 0x472c90). With `TraceNodeSweep(ModelObject* n)`,
// `MeshNode* set = n->meshes.At(0)` and `set->chunks[i]->...` the vector operator[] reproduces the original's three chunk loads exactly
// (its by-value index parameter keeps VC6 from CSEing chunks[i] across the records[i] load), but the pooled zero in edi is lost (list
// takes edi, i edx): 1642 / 1127. Not recovered by: the six per-iteration declaration orders (10 tried, 1636-1644 / 1154-1415), int /
// size_t i, i declared outside / before best, set declared first (1380), begin()[i] for chunks and records (identical), a
// MeshChunk* const* chunk alias, typed bounds (1122). Also: den test as `continue` (1629 B / 771), as an empty-then-else (756),
// folded into the && chain (756). Lead: the zero/i web vs list in the real-type form.
// 2026-12-20 (iteration 279, ~45 compiles): kept (views retired, bytes unchanged 756 / 1630 B, raw insdiff 174 -> 180): the node is the
// ModelObject (n->triangleCache, n->meshes.At(0)), set the MeshNode, the parts its chunks (`MeshChunk** parts = set->chunks.begin()`
// per outer iteration, then parts[i]->material / triangleCount / vertices / indices; twoSided = material->flags & 1), rec the
// TriangleRecord (offset, circle.center / radius), the inverse a SceneTransform (TraceMat retired), PointInTri's corners the vertex
// positions (float*, as the definition). Previous body: commit d8a61fb. Isolated: the 1642 / 1128 of iteration 278's prototype comes
// from the chunk access alone -- set->chunks[i], begin()[i], *(begin() + i), (&front())[i], a MeshChunkVec& alias, a forceinline
// ChunkAt helper (any inline member call on the vector) all give it; a raw pointer array gives back 756, and the parts local is that
// array (+6 raw lines: the loop's s[9] * normal[0] and sd[0] * center.x operand ties, same bytes). On the operator[] form: early
// `return` for the list / set test (1130), int i (1128), declared-then-assigned list / set (1128), records through a reference
// (1124), i before best (1128): the zero / i web keeps losing edi to list. `MeshChunk* chunk = set->chunks[i]` once per iteration:
// 1630 / 764 (raw 176). Not changed: the record field spellings ((&center.x)[k], a local TT view: identical), list as the
// records vector pointer (identical).
// 2026-12-22 (iteration 298, ~25 compiles, operand-order rule of NOTES iterations 293 / 295 / 296): kept, 756 -> 723 differing (1630 B,
// orig 1635), raw insdiff -/+ lines 180 -> 134; x87check --sym --resolve --locals 0 differing / 0 regrouped, --resolve --hidden empty.
// Every dot product goes through the file-local DotZYX (same sums): (1) the inverse's translation as -DotZYX(w.Row(i),
// w.translation()) with `const SceneTransform& w = n->world` (the reference keeps the esi base; through n->world directly VC6
// addresses [ebx+0x90..] and the rows load first, 1666 B): all nine products load the translation first as the original, also
// m[14]'s x term (w[8] first) once (2) is in -- the translation entries are reached only inline (rule: late leaves rank first);
// argument order (Row(3), Row(i)) the same bytes, (Row(i), Row(3)) 760, a `const Vec3& t` 764-766. (2) the bounding-sphere dot
// as DotZYX(n->boundsA.c, s + 9): c.z / c.y loaded first (752 -> 723; the old `(&c.x)[k]` result without the macro). (3) the
// loop's normal dot DotZYX(rec->normal, s + 9) (s[9] first at x, as the original) and t / t2 / den as DotZYX(s + 3 / s + 6 / s,
// rec->normal) (t's x term normal first): raw 142 -> 134, bytes equal. Tried, no gain: the sd dot through DotZYX (raw +6),
// the normal-first argument order for t / t2 / den (+8), the den test as `continue` (1629 / 738), set->chunks[i] (1642 / 1138:
// the zero still loses edi). Left: the loop head (+6 B parts reloads vs the pooled zero), the den-fail pop, the copy-register
// rotations at the q / hit copies and the final return.
// 2026-12-22 (iteration 307): 723 -> 102 differing (1630 -> 1635 B, the original's size). Traced
// (hook 10725b42 / 107330fd): with set->chunks[i] at all four reads i has five uses at the loop head, priority 142, and takes edx before
// the sd web (124); list then has only edi and the zero loses it. With material and count from one read i has four uses; with the den
// test as `continue` i's web splits before the inner loop, list gets esi and the zero edi. One more `continue` (the ef or the t test)
// gives the original's size. Left: the loop head's registers (the original has chunk edx, begin ebx, cnt ecx; ours ecx, edx, ebx), three
// `s[k] * normal[0]` operand ties (rec's symbol number: record first is 31; 224 / 225, i.e. material before rec, flips them), a few frame
// slots one place off and the final return's fld. Material first (MSRVTC: chunk, model, twoSided, rec, verts, tri, cnt) has fewer lines with the slots masked
// (28 against 48) but 1633 B.
// 2026-12-22 (iteration 308, ~2500 variants): 102 -> 100 differing (1635 B). Kept: `return 1.0f` (was DAT_004e1348, commit a913c86d): the last return's fld is now
// in the original's place. Traced: i takes edi (and the zero stays pooled) only if a short web takes edx at the loop head, so that i has no register left
// and is split before set (priority 20) is coloured. That happens when material is read while the chunk web is still live (material before count); the
// original reads count first and still has i in edi, with five uses of i. All orders of the six reads with chunk-> for material and count, three quarters of the orders
// with set->chunks[i] throughout, and samples of the other mixes, 64 `continue` / nested combinations, counted-up and int loops: none gives that. A chunk local used for the count alone (material, twoSided,
// record, indices, vertices, count) gives 41 bytes with all slots right, but loads the chunk pointer once instead of three times: not kept (one-use local).
// 2026-12-22 (iteration 309, ~900 variants, nothing kept; raw insdiff lines, base 116): the whole triangle loop as one inline helper
// (all 120 parameter orders): 502 and more. The head with an inline ChunkAt accessor or inline field accessors (all 32 mixes) over 12
// declaration orders: the field accessors change no code, nothing below the base.
// 2026-12-23 (iteration 322, ~1700 variants, code unchanged: 1635 / 100): lead 64 bytes with a one-use count accessor and the
// vertices declared first: analysis/leads/TraceNodeSweep-count-accessor.cpp.txt.
// 2026-12-23 (iteration 328, 7 variants, code unchanged: 1635 / 100). Traced colouring of the loop head: the chunk pointer (priority 156) takes ecx before
// the count's widening temp (108), which then gets ebx, and the records' begin (60) gets edx. Condition for the original's edx / ebx / ecx: the count is
// coloured before the chunk. 1.00 (0x4b6c20) also reads count, then material from one chunk pointer, and tests the count before storing it. Tried: count
// as unsigned short, int, in the for's init, `> 0`, and declared before material: none does it.
// 2026-12-23 (iteration 332, code unchanged: 1635 / 100). Traced: count and loop counter are one web here (weight -20), so it is split and its short part (176, then 108)
// is coloured after the chunk (156). With a separate loop counter the count is a short web (224 to 280) and gets ecx, the list's data eax. Still open: the records' begin
// must find edx taken by the chunk. Best form, 27 bytes and all x87 events equal, not merged: analysis/leads/TraceNodeSweep-count-first.cpp.txt.
float __cdecl TraceNodeSweep(ModelObject* n)
{
    TraceSeg loc;
    MeshTriangleCache* list = n->triangleCache;
    MeshNode* set = n->meshes.At(0);
    if (list != 0 && set != 0) {
        SegmentInfo* seg = &DAT_00581de8;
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
            Xform(loc.a, DAT_00581de8.a, m.m);
            Xform(loc.b, DAT_00581de8.b, m.m);
            loc.Update();
            seg = &loc;
        }
        float* s = (float*)seg;
        float d;
        // 2026-12-22 (iteration 298): DotZYX. Previous line (commit 10ee0b4): `float* dir = s + 9; d = n->boundsA.c.z * dir[2]; d =
        // n->boundsA.c.y * dir[1] + d; d = n->boundsA.c.x * dir[0] + d; d = d - s[12];` (same trailing comment).
        d = DotZYX(n->boundsA.c, s + 9); d = d - s[12]; // chained: VC6 re-associates the one-expression sum
        if (-n->boundsA.d <= d && d <= s[13] + n->boundsA.d) {
            Vec3 q = *(Vec3*)(s + 3);
            AddTo(q, d * *(Vec3*)(s + 9));
            Vec3 df;
            Sub3(&df.x, &q.x, &n->boundsA.c.x);
            if (df.y * df.y + (df.z * df.z + df.x * df.x) <= n->boundsA.d * n->boundsA.d) {
                float best = 1.0f;
                for (unsigned i = 0; i < list->records.size(); i++) {
                    // 2026-12-22 (iteration 307): the chunk list is indexed per use as the original loads it (material and count from one
                    // read, vertices and indices from two more); was `MeshChunk** parts = set->chunks.begin();` + parts[i] (commit 75f23497).
                    MeshChunk* chunk = set->chunks[i];
                    TriangleRecord* rec = list->records[i];
                    MeshMaterial* model = chunk->material;
                    unsigned cnt = chunk->triangleCount;
                    SceneVertex* verts = set->chunks[i]->vertices;
                    unsigned twoSided = model->flags & 1;
                    unsigned short* tri = set->chunks[i]->indices;
                    for (; cnt != 0; cnt--, rec++, tri += 3) {
                        // 2026-12-22 (iteration 298): DotZYX here and for t / t2 / den below. Previous lines (commit 10ee0b4): `(d =
                        // rec->normal[2] * s[11], d = rec->normal[1] * s[10] + d, d = s[9] * rec->normal[0] + d, *(int*)&d <= 0)`, `(t = (s[5] *
                        // rec->normal[2] + s[4] * rec->normal[1] + rec->normal[0] * s[3]) - rec->offset,`, `t2 = s[8] * rec->normal[2], t2 = s[7] *
                        // rec->normal[1] + t2, t2 = s[6] * rec->normal[0] + t2,`, `den = s[2] * rec->normal[2] + s[1] * rec->normal[1] + s[0] *
                        // rec->normal[0];`.
                        // 2026-12-22 (iteration 307): the tests leave through `continue` (were nested ifs: commit 75f23497).
                        if (!(twoSided != 0 || (d = DotZYX(rec->normal, s + 9), *(int*)&d <= 0)))
                            continue;
                        float r = rec->circle.radius;
                        float* sd = s + 9; d = sd[2] * rec->circle.center.z; d = sd[1] * rec->circle.center.y + d; d = sd[0] * rec->circle.center.x + d; d = d - s[12];
                        if (!(-r <= d && d <= r + s[13]))
                            continue;
                        Vec3 w = *(Vec3*)(s + 3);
                        AddTo(w, d * *(Vec3*)sd);
                        Vec3 ef;
                        Sub3(&ef.x, &w.x, &rec->circle.center.x);
                        float t;
                        float den;
                        float t2;
                        if (!(ef.y * ef.y + (ef.z * ef.z + ef.x * ef.x) <= r * r
                            && (t = DotZYX(s + 3, rec->normal) - rec->offset,
                                t2 = DotZYX(s + 6, rec->normal),
                                (t2 - rec->offset) * t <= DAT_004e134c)))
                            continue;
                        den = DotZYX(s, rec->normal);
                        if (!(DAT_004e2a98 <= (float)fabs(den)))
                            continue;
                        t = -(t / den);
                        if (!(t >= DAT_004e134c && t <= DAT_004e1348))
                            continue;
                        Vec3 hit = *(Vec3*)(s + 3);
                        AddTo(hit, t * *(Vec3*)s);
                        if (!PointInTri(&hit.x, rec->normal, &verts[tri[0]].position.x, &verts[tri[1]].position.x, &verts[tri[2]].position.x))
                            continue;
                        switch (DAT_00581e28) {
                        case 0:
                            if (t < best)
                                best = t;
                            break;
                        case 1:
                            // 2026-12-20 (iteration 280 merge): TriTestA / TriTestB calls renamed to the real samplers (previous lines: commit 9fed5b1).
                            if (t < best && SkySampleBit(model, tri, verts, &hit.x))
                                best = t;
                            break;
                        case 2:
                            DAT_00581e20 = SkySampleBilinear(model, tri, verts, &hit.x) + DAT_00581e20;
                            break;
                        }
                        if (DAT_00581e20 >= DAT_004e1348)
                            return DAT_004e134c;
                    }
                }
                return best;
            }
        }
    }
    return 1.0f;
}

