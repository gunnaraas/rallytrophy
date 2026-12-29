// WaterAnimator (0x46fa80-0x46fdbb, vtable 0x4e1fac) and the module end. Map: analysis/range-46d830.md section 7.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "tex_scroller.h"
#include "water_animator.h"
#include "stage.h"
#include <math.h>
#include <stdlib.h>

#include "float_to_int.h"

// FUNCTION: RALLYTROPHY 0x46fa80
WaterAnimator::WaterAnimator(MeshChunk* m, Stage* o, float r, Vec2* s, Vec2* v1, Vec2* v2)
{
    int n = m->vertexCount;
    mesh = m;
    owner = o;
    Vec2* copy = new Vec2[n];
    rate = r;
    scale.x = s->x;
    scale.y = s->y;
    velocity1.x = v1->x;
    velocity1.y = v1->y;
    saved = copy;
    velocity2.x = v2->x;
    velocity2.y = v2->y;
    for (int i = 0; i < n; i++) {
        copy[i].x = m->vertices[i].u;
        copy[i].y = m->vertices[i].v;
    }
}

// FUNCTION: RALLYTROPHY 0x46fb70
// SYMBOL: ??_GWaterAnimator@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x46fb90
WaterAnimator::~WaterAnimator()
{
    delete[] saved;
}

// FUNCTION: RALLYTROPHY 0x46fc10
// Shows one of the 32 lake pictures and moves two texture layers over the mesh: uv = saved * scale - velocity * time / 65536, with
// scale.x and velocity1 for the first layer, scale.y and velocity2 for the second (which is shifted by 0.5).
// The picture goes to the material's texture2; the clock stamp is read as an int into a local; the frame index is
// masked into its own int; `saved[i]` is indexed and v stepped in the for increment.
// History: analysis/history/water_animator.md
void WaterAnimator::Update()
{
    int now = g_renderDevice->frame;
    stamp = now;
    float t = (float)(g_raceLoopTime & 0xffff);
    int frame = FloatToInt(t * rate * 0.00048828125f) & 31;
    Texture* tex = owner->lakeFrames[frame];
    mesh->material->texture2 = tex;
    Vec2 d1 = (velocity1 * (float)(g_raceLoopTime & 0xffff)) / 65536.0f;
    Vec2 d2 = (velocity2 * (float)(g_raceLoopTime & 0xffff)) / 65536.0f;
    SceneVertex* v = mesh->vertices;
    int n = mesh->vertexCount;
    for (int i = 0; i < n; i++, v++) {
        Vec2 uv1;
        Vec2 uv2;
        uv1 = (saved[i] * scale.x) - d1;
        CopyVector(uv2, (saved[i] * scale.y) - d2);
        uv2.x += 0.5f; uv2.y += 0.5f;
        v->u = uv1.x; v->v = uv1.y; v->u2 = uv2.x; v->v2 = uv2.y;
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x46fdc0
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x46fde0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x46fdf0
// SYMBOL: ??GVec2@@QBE?AV0@ABV0@@Z
// An inline member of include/vec2.h, never expanded (it returns or takes a class with a destructor by value, which VC6 does
// not inline under /GX): emitted behind the ctype guard of this unit, the first that calls it.

// FUNCTION: RALLYTROPHY 0x46fe20
// SYMBOL: ??DVec2@@QBE?AV0@M@Z
// An inline member of include/vec2.h, never expanded (it returns or takes a class with a destructor by value, which VC6 does
// not inline under /GX): emitted behind the ctype guard of this unit, the first that calls it.

// FUNCTION: RALLYTROPHY 0x46fe50
// SYMBOL: ??KVec2@@QBE?AV0@M@Z
// An inline member of include/vec2.h, never expanded (it returns or takes a class with a destructor by value, which VC6 does
// not inline under /GX): emitted behind the ctype guard of this unit, the first that calls it.
