// WaterAnimator (0x46fa80-0x46fdbb, vtable 0x4e1fac) and the module end. Map: analysis/range-46d830.md section 7.
// Formerly src/unk_46fa80.cpp.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "tex_scroller.h"
#include "water_animator.h"
#include "stage.h"
#include <math.h>
#include <stdlib.h>

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// original: FUN_0046fa80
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
        float* p = &m->vertices[i].v;
        copy[i].x = p[-1];
        copy[i].y = p[0];
    }
}

// original: FUN_0046fb70
// FUNCTION: RALLYTROPHY 0x46fb70
// SYMBOL: ??_GWaterAnimator@@UAEPAXI@Z

// original: FUN_0046fb90
// FUNCTION: RALLYTROPHY 0x46fb90
WaterAnimator::~WaterAnimator()
{
    delete[] saved;
}

// original: FUN_0046fc10
// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours and used once; `uv2 = ..` as for uv1 gives 61 differing bytes.
static inline void CopyV2(Vec2& d, const Vec2& o) { d.x = o.x; d.y = o.y; }
// FUNCTION: RALLYTROPHY 0x46fc10
// 2026-12-24 (iteration 341): StageAnimator::stamp is an int. Previous lines: commit a8c87605.
// Texture goes to the material's second slot (+4); the clock stamp is read as an int into a local; the frame index is
// masked into its own int; `saved[i]` is indexed and v stepped in the for increment; uv2 assigned field by field
// (CopyV2).
// History: analysis/history/water_animator.md
void WaterAnimator::Update()
{
    int now = g_renderDevice->frame;
    stamp = now;
    float t = (float)(g_raceLoopTime & 0xffff);
    int frame = FloatToInt(t * rate * 0.00048828125f) & 31;
    Texture* tex = owner->lakeFrames[frame];
    // 2026-12-20 (iteration 278): Sprite::texture2 (previous line `*(Texture**)&mesh->material->unk04 = tex;`: commit d3332be).
    mesh->material->texture2 = tex;
    Vec2 d1 = (velocity1 * (float)(g_raceLoopTime & 0xffff)) / 65536.0f;
    Vec2 d2 = (velocity2 * (float)(g_raceLoopTime & 0xffff)) / 65536.0f;
    SceneVertex* v = mesh->vertices;
    int n = mesh->vertexCount;
    for (int i = 0; i < n; i++, v++) {
        Vec2 uv1;
        Vec2 uv2;
        uv1 = (saved[i] * scale.x) - d1;
        CopyV2(uv2, (saved[i] * scale.y) - d2);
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
// 2026-12-24 (iteration 344): an inline member of include/vec2.h, never expanded (it returns or takes a class with a destructor by value, which VC6 does not
// inline under /GX): emitted behind the ctype guard of this unit, the first that calls it. Previous lines: commit ae1c7ca7 (src/unk_46fdf0.cpp).

// FUNCTION: RALLYTROPHY 0x46fe20
// SYMBOL: ??DVec2@@QBE?AV0@M@Z
// 2026-12-24 (iteration 344): an inline member of include/vec2.h, never expanded (it returns or takes a class with a destructor by value, which VC6 does not
// inline under /GX): emitted behind the ctype guard of this unit, the first that calls it. Previous lines: commit ae1c7ca7 (src/unk_46fdf0.cpp).

// FUNCTION: RALLYTROPHY 0x46fe50
// SYMBOL: ??KVec2@@QBE?AV0@M@Z
// 2026-12-24 (iteration 344): an inline member of include/vec2.h, never expanded (it returns or takes a class with a destructor by value, which VC6 does not
// inline under /GX): emitted behind the ctype guard of this unit, the first that calls it. Previous lines: commit ae1c7ca7 (src/unk_46fdf0.cpp).
