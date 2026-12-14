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
extern SegmentInfoGlobal DAT_00581de8;
extern float DAT_00581e20;
extern int DAT_00581e24, DAT_00581e28;
void FUN_004b3470(float* a, float* b, float* c, float* p, Vec3Slot* out); // 0x4b3470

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
                TraceNodeSweep((TraceNode*)node);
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
int SkySampleBit(SkyTexOwner* t, const unsigned short* tri, int verts, float* point)
{
    SkyShadeMap* m;
    m = 0;
    if (t->obj != 0)
        m = t->obj->map;
    if (m == 0)
        return 1;
    float* a = (float*)(verts + tri[0] * 0x2c);
    float* b = (float*)(verts + tri[1] * 0x2c);
    float* c = (float*)(verts + tri[2] * 0x2c);
    Vec3Slot w;
    FUN_004b3470(a, b, c, point, &w);
    float fu = (w.x * a[7] + w.y * b[7] + w.z * c[7]) * m->width;
    float fv = (w.x * a[8] + w.y * b[8] + w.z * c[8]) * m->height;
    int u = (m->width - 1) & RoundF(fu);
    int v = (m->height - 1) & RoundF(fv);
    return (m->bits[v * m->pitch + (u >> 3)] & (1 << (u & 7))) != 0;
}

// NONMATCHING: RALLYTROPHY 0x4bbb30 (not tuned; 684 vs 646 bytes)
// Tried 2026-10-31: literals (65536.0f, 1/65536, 0.5f) not globals, m=0 then obj?map, early return, int masks, 60 shuffled decl orders; 34 insns differ, remaining is int reg allocation (u1/row0/r0 in wrong regs, r0/r1 spill).
// Tried 2026-10-31 re-pass: fx/fy as refs to dead tri/t param slots (worse, 52-64), 40 random statement-order shuffles (best 36), volatile r0/r1/acc, operand swaps (best 33); original computes fx and fy back to back with one hoisted zero and r0 in eax, r1 in the verts slot, but ours hoists the r0/r1 imuls early and spills both.
// Tried 2026-11-16 (round 22): p1 as a running copy of m->bits (p1 += u1 >> 3) 34 -> 31 insns (659 bytes); 110 more decl-order shuffles, inline row0/r0/r1, early fx/fy, row1 local, branch neighbour all worse; r0/r1 imuls still hoisted before the fx/fy filds.
// Tried 2026-12-06 (rung 10): the gap is register pressure, not conversions: ours hoists the r0/r1 imuls above the first fild so the 0 high dword of the (float)unsigned conversions stays an immediate (orig keeps it in eax). Order col0,u1,row0,fx,fy,r0,acc,r1 (fx and fy back to back, r0 after) 659 -> 652 bytes, 58 -> 53 differing insns, xor eax,eax now appears. No effect: (float)(double)/(__int64)/Frac16 helper conversions, inline row0, iu/iv interleaving, ~45 other orders (random shuffles 100+). Left: orig keeps r0 in eax and re-reads pitch in r1 (imul edx,[esi+8]); ours CSEs pitch into edx and spills r0.
// Tried 2026-12-08 (rung 3): ShadeRow(m, row) forceinline helper for r0/r1 (identical code), r1 via t->obj->map->pitch (reload, 659), row1 local + ~70 topologically valid decl-order shuffles of the 14 locals (best 181 diff bytes at 652 = unchanged); 1.00 build has no match for this function (v100 'none'). Slots fx/fy now match (+8/+0xc); left: orig re-reads pitch (eax) for r0 and again for r1, keeps r0 in eax and r1 in the verts slot; ours CSEs pitch into edx and spills r1 to the point slot.
// Tried 2026-12-09 (rung 2, ~270 compiles incl. ~250 constraint-valid statement-order permutations of the 11 locals, best 53 insdiff --norm lines = unchanged): fx/r0/fy/r1 interleave orders, r1/r0 operand order and unsigned/int/short casts, __int64 fx/fy, fx/fy via float[2]/pointer/reference helper (85 / same), r0 via t->obj->map->pitch (55; gives orig's imul reg,[esi+8] for r1 but adds 3 loads), acc/p1/b1 moved, r1 or r0 moved after b0. Cause stays: ours CSEs pitch into edx for r0 and r1 (orig re-reads it, keeps r0 in eax, loads height into edx before fy); nothing plain found that kills that CSE.
// 2026-12-13 (iteration 141, rung 3b, ~380 compiles): volatile reads of m->pitch (r0 and r1) give the original's re-read of pitch (53 -> 47 insdiff --norm lines, 653 bytes) and volatile m->height in r1 as well gives 40 lines at 650 bytes (172 differing bytes; saved scratch/v2.cpp, steering, not kept); 300 more statement-order permutations of the 8 locals with the volatile reads: best 44. Left: orig keeps r0 in eax and spills r1, ours spills r0 and r1 takes eax; orig loads height before fy's fild; shr ecx,N (col0) scheduled earlier in orig.
float SkySampleBilinear(SkyTexOwner* t, const unsigned short* tri, int verts, float* point)
{
    SkyShadeMap* m;
    m = 0;
    if (t->obj != 0)
        m = t->obj->map;
    if (m == 0)
        return DAT_004e1348;
    {
        float* a = (float*)(verts + tri[0] * 0x2c);
        float* b = (float*)(verts + tri[1] * 0x2c);
        float* c = (float*)(verts + tri[2] * 0x2c);
        Vec3Slot w;
        FUN_004b3470(a, b, c, point, &w);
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
        unsigned char* p0 = m->bits + (col0 >> 3);
        unsigned char* p1 = m->bits;
        int b0 = 1 << (col0 & 7);
        if (p0[r0] & b0)
            acc = (DAT_004e1348 - (double)fx) * (DAT_004e1348 - (double)fy);
        p1 += u1 >> 3;
        int b1 = 1 << (u1 & 7);
        if (p1[r0] & b1)
            acc = (DAT_004e1348 - (double)fy) * (double)fx + acc;
        if (p0[r1] & b0)
            acc = (DAT_004e1348 - (double)fx) * (double)fy + acc;
        if (b1 & p1[r1])
            acc = (double)fy * (double)fx + acc;
        return (float)acc;
    }
}
