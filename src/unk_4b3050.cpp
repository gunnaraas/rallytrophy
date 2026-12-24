// 2026-12-14 (iteration 173): SpecialsMask is in the segment 0x4b2821..0x4b3460 (pair 0x4b3440) of scene_object.cpp, i.e. probably that TU; kept apart because merging
// clashes with scene_object.h's DrawContext view (class redefinition via unk_4b7a40.h). The sweep code 0x4b3470.. (pair 0x4b44a0) is unk_4b3470.cpp.
// unk_481390.h carries a partial view of the draw context (and its global) under the same names as unk_4b7a40.h.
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

static inline int FloatBits(const float& f) { return *(const int*)&f; } // same helper as unk_4b3470.cpp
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
    DrawContext* ctx = g_drawContext;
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
