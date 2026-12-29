// TexScroller (0x4764c0-0x47669f, vtable 0x4e2050): moves the two texture layers of a mesh along v. Map: analysis/range-4741a0.md.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "tex_scroller.h"
#include <math.h>
#include <stdlib.h>

// FUNCTION: RALLYTROPHY 0x4764c0
// Keeps every vertex's v; u is scaled once: by su for the first texture layer, by sv for the second.
TexScroller::TexScroller(MeshChunk* m, float su, float sv, float spu, float spv)
{
    scaleU = su;
    scaleV = sv;
    int n = m->vertexCount;
    speedU = spu;
    speedV = spv;
    mesh = m;
    base = (float*)operator new(n * 4);
    offsetU = 0.0f;
    offsetV = 0.5f;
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
        float du = t * speedU * 1.52587890625e-05f;
        scrollU = du;
        float dv = t * speedV * 1.52587890625e-05f;
        scrollV = dv;
        int n = mesh->vertexCount;
        SceneVertex* v = mesh->vertices;
        if (n > 0) {
            float* b = base;
            for (int i = 0; i < n; i++, v++) {
                v->v = scaleU * b[i] - du + offsetU;
                v->v2 = scaleV * b[i] - dv + offsetV;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x476670
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x476690
// SYMBOL: _$E22
