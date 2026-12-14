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

// FUNCTION: RALLYTROPHY 0x4bbb30
// Bilinear filter of the 1-bit shade map: the four corner texels weight (1-fx)(1-fy), fx(1-fy), (1-fx)fy, fx*fy.
// Why it matches: the tests read m->bits directly; with the p0/p1/b0/b1 locals VC6 held pitch in a register, spilled r0 and gave r1 eax.
// History: analysis/history/unk_4bb260.md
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
        if (m->bits[r0 + (col0 >> 3)] & (1 << (col0 & 7)))
            acc = (DAT_004e1348 - (double)fx) * (DAT_004e1348 - (double)fy);
        if (m->bits[r0 + (u1 >> 3)] & (1 << (u1 & 7)))
            acc = (DAT_004e1348 - (double)fy) * (double)fx + acc;
        if (m->bits[r1 + (col0 >> 3)] & (1 << (col0 & 7)))
            acc = (DAT_004e1348 - (double)fx) * (double)fy + acc;
        if (m->bits[r1 + (u1 >> 3)] & (1 << (u1 & 7)))
            acc = (double)fy * (double)fx + acc;
        return (float)acc;
    }
}
