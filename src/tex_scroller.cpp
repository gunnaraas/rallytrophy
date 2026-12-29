// TexScroller (0x4764c0-0x47669f, vtable 0x4e2050): moves the two texture layers of a mesh along v. Map: analysis/range-4741a0.md.
#include "race.h"
#include "rallytrophy.h"
#include "tex_scroller.h"
#include <math.h>
#include <stdlib.h>

// FUNCTION: RALLYTROPHY 0x4764c0
// Keeps every vertex's v; u is scaled once: by su for the first texture layer, by sv for the second.
TexScroller::TexScroller(MeshChunk* m, float su, float sv, float spu, float spv)
{
    scale1 = su;
    scale2 = sv;
    int n = m->vertexCount;
    speed1 = spu;
    speed2 = spv;
    mesh = m;
    base = (float*)operator new(n * 4);
    offset1 = 0.0f;
    offset2 = 0.5f;
    if (n > 0) {
        float* b = base;
        float* p = &m->vertices->v;
        do {
            float a = p[-1];
            float c = p[0];
            *b++ = c;
            p[-1] = a * su;
            p[0] = c;
            p[1] = a * sv;
            p[2] = c;
            p += 11;
        } while (--n);
    }
}

// FUNCTION: RALLYTROPHY 0x476590
// SYMBOL: ??_GTexScroller@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x4765b0
TexScroller::~TexScroller()
{
    delete[] base;
}

// FUNCTION: RALLYTROPHY 0x4765d0
// Sets v of both layers: scale * original v - speed * time + offset. The time is the low 16 bits of g_raceLoopTime / 65536.
void TexScroller::Update()
{
    RenderDevice* device = g_renderDevice;
    if (device != 0) {
        stamp = device->frame;
        float t = (float)(g_raceLoopTime & 0xffff);
        float du = t * speed1 * 1.52587890625e-05f;
        scroll1 = du;
        float dv = t * speed2 * 1.52587890625e-05f;
        scroll2 = dv;
        int n = mesh->vertexCount;
        SceneVertex* v = mesh->vertices;
        if (n > 0) {
            float* b = base;
            for (int i = 0; i < n; i++, v++) {
                v->v = scale1 * b[i] - du + offset1;
                v->v2 = scale2 * b[i] - dv + offset2;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x476670
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x476690
// SYMBOL: _$E22
