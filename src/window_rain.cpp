// WindowRain (0x4766d0-0x47736f, vtable 0x4e206c). Map: analysis/range-4741a0.md section 2.6.
// Formerly src/unk_4766d0.cpp.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "tex_scroller.h"
#include "car_tyre_smoke.h"
#include "window_rain.h"
#include <math.h>
#include <stdlib.h>

// 2026-12-24 (iteration 342): the fun_00... declarations (and their linker aliases) that nothing used are gone. Previous lines: commit 1c250117.

// 2026-12-22 (iteration 308): one vertex of a drop's quad. The loop writes through `vx`, one vertex pointer; the field
// references are what give the original's six per-field induction pointers (CarRain's loop has the same form).
// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed. Previous lines: commit a957b479.
static inline void SetDropVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
                                        float tv)
{
    color = 0xffffffff;
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the pointer; normal.x = 0.0f and so on give 11 differing bytes in the constructor.
    float* n = &normal.x;
    n[0] = 0.0f; n[1] = 0.0f; n[2] = -1.0f;
    u = tu;
    v = tv;
    u2 = 0.0f;
    v2 = 0.0f;
}

// FUNCTION: RALLYTROPHY 0x4766d0
// 2026-12-22 (iteration 308): exact. The vertex loop writes through one EffectVertex pointer (`vx++` per vertex) and a
// helper that takes each field by reference; the hand-written field cursors are gone. The two sprite colours are
// Sprite::SetColor. The history below was written for the cursor form. Previous lines: commit a913c86d.
// History: analysis/history/window_rain.md
WindowRain::WindowRain(int count)
{
    drops = 0;
    spots = 0;
    spotCount = 0;
    dropCount = count;
    drops = (RainDrop*)operator new(count * 8);
    MeshChunk* m = new MeshChunk;
    m->material = &sprite;
    mesh = m;
    m->vertices = new SceneVertex[count * 4];
    m->indices = new WORD[count * 6];
    mesh->lightState = 0;
    mesh->triangleCount = (WORD)(dropCount * 2);
    mesh->vertexCount = (WORD)(dropCount * 4);
    mesh->transformOwner = this;
    WORD* ix = mesh->indices;
    int i;
    for (i = 0; i < count; i++) {
        WORD v = (WORD)(i * 4);
        *ix++ = v;
        *ix++ = v + 1;
        *ix++ = v + 2;
        *ix++ = v;
        *ix++ = v + 2;
        *ix++ = v + 3;
    }
    SceneVertex* vx = mesh->vertices;
    for (i = 0; i < count; i++) {
        float u0 = (float)(i & 3) * 0.0625f + 0.75f;
        float v0 = (float)((i >> 2) & 3) * 0.0625f + 0.75f;
        float u1 = u0 + 0.0624f;
        float v1 = v0 + 0.0624f;
        SetDropVertex(vx->color, vx->normal, vx->u, vx->v, vx->u2, vx->v2, u0, v0);
        vx++;
        SetDropVertex(vx->color, vx->normal, vx->u, vx->v, vx->u2, vx->v2, u1, v0);
        vx++;
        SetDropVertex(vx->color, vx->normal, vx->u, vx->v, vx->u2, vx->v2, u1, v1);
        vx++;
        SetDropVertex(vx->color, vx->normal, vx->u, vx->v, vx->u2, vx->v2, u0, v1);
        vx++;
    }
    Sprite::SetColor(sprite.emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    viewCount = 0;
    sprite.materialSources = 0xd;
    sprite.flags = 2;
    sprite.srcBlend = 5;
    sprite.destBlend = 6;
    Sprite::SetColor(sprite.ambient, 0.0f, 0.0f, 0.0f, 0.0f);
    sprite.alphaOp = 4;
    lightMask = 0;
}

// FUNCTION: RALLYTROPHY 0x476a70
// SYMBOL: ??_GWindowRain@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x476a90
WindowRain::~WindowRain()
{
    operator delete(drops);
    delete[] spots;
    if (mesh != 0) {
        delete mesh;
    }
}

// FUNCTION: RALLYTROPHY 0x476b70
void WindowRain::AddView(int unused, const Vec3* position, float a, float b, float c, float d)
{
    int i = viewCount;
    viewPos[i] = *position;
    viewSize.x = a;
    viewSize.y = b;
    viewRange[i].x = c;
    viewRange[i].y = d;
    viewCount++;
}

// FUNCTION: RALLYTROPHY 0x477080
// SYMBOL: ?Draw@WindowRain@@UAEXPAVRenderDevice@@PAVCamera@@PAVDrawQueue@@@Z

// 2026-12-25 (iteration 361): SetVec is gone, whole-vector assignments (same bytes). Previous lines: commit a957b479.

// FUNCTION: RALLYTROPHY 0x476be0
// Indexed `RainSpot* s = &spots[j]` + `const Vec3& v = md->vertices[j]` and `Vec3* w = &s->world` build the
// induction pair;
// keep the angleA, angleB, right, up store order.
// History: analysis/history/window_rain.md
void WindowRain::Init(RainScene* scene)
{
    int i = 0;
    ModelObject* obj;
    for (;;) {
        if (i >= (int)scene->objects.size()) {
            return;
        }
        obj = scene->objects[i];
        if (obj->type == 1) {
            const char* name = obj->name.c_str();
            if (stricmp(name, "rain_window") == 0) {
                break;
            }
        }
        ++i;
    }
    local = obj->local;
    position = obj->position;
    MeshNode* md = obj->meshes.At(0);
    if (md == 0) {
        return;
    }
    int n = md->vertexCount;
    if (n <= 0 || viewCount == 0) {
        return;
    }
    ownBounds = md->bounds;
    spotCount = n;
    spots = new RainSpot[n];
    float r1 = viewSize.x * viewSize.x;
    float r2 = viewSize.y * viewSize.y;
    float min0 = viewRange[0].x < viewRange[0].y ? viewRange[0].x : viewRange[0].y;
    float max0 = viewRange[0].x > viewRange[0].y ? viewRange[0].x : viewRange[0].y;
    float min1 = viewRange[1].x < viewRange[1].y ? viewRange[1].x : viewRange[1].y;
    float max1 = viewRange[1].x > viewRange[1].y ? viewRange[1].x : viewRange[1].y;
    int j;
    for (j = 0; j < n; j++) {
        RainSpot* s = &spots[j];
        s->world = md->vertices[j];
        s->angleA = 100.0f;
        s->angleB = 100.0f;
        s->right = Vec3(1.0f, 0.0f, 0.0f);
        s->up = Vec3(0.0f, 1.0f, 0.0f);
        float dx = s->world.x - viewPos[0].x;
        float dy = s->world.y - viewPos[0].y;
        float d = dy * dy + dx * dx;
        if (d >= r1 && d <= r2) {
            float ang = (float)atan2(dy, dx);
            if (ang >= min0 && ang <= max0) {
                s->angleA = ang;
            }
        }
        if (viewCount > 1) {
            dx = s->world.x - viewPos[1].x;
            dy = s->world.y - viewPos[1].y;
            d = dy * dy + dx * dx;
            if (d >= r1 && d <= r2) {
                float ang = (float)atan2(dy, dx);
                if (ang >= min1 && ang <= max1) {
                    s->angleB = ang;
                }
            }
        }
    }
    RainDrop* dr;
    for (j = 0; j < dropCount; ++j) {
        dr = &drops[j];
        dr->age = (float)j / (float)dropCount;
        dr->spot = &spots[rand() % n];
    }
}

// 2026-12-24 (iteration 348): two constants nothing in the image reads: 0.2 and 255 / 0.2, a fade-out of the alpha over the last 0.2 (inferred from the values;
// exhaust_smoke.cpp has the same 0.2). The original's reader was a function the linker dropped; `extern` keeps them without one.
extern const float kRainFadeAt = 0.2f;                   // 0x4e205c
extern const float kRainFadeScale = 255.0f / 0.2f;       // 0x4e2060
static const float kTwo = 2.0f; // 0x4e2064

// original: FUN_00476fa0
// FUNCTION: RALLYTROPHY 0x476fa0
// Matched: `d->age = (age = step + d->age)` (parenthesised chain gives fst/fstp) and a separate `left = n` loop counter (eax -> ebx copy).
void WindowRain::Update(float dt, float xMin, float xMax, float yMin, float yMax)
{
    float step = dt / kTwo;
    int n = dropCount;
    if (n > 0) {
        RainDrop* d = drops;
        int left = n;
        do {
            float age;
            d->age = (age = step + d->age);
            bool recycle = age >= 1.0f;
            if (!recycle) {
                RainSpot* sp = d->spot;
                recycle = (sp->angleA >= xMin && sp->angleA <= xMax)
                    || (viewCount == 2 && sp->angleB >= yMin && sp->angleB <= yMax);
            }
            if (recycle) {
                d->age = age - (float)floor(age);
                int r = rand() % spotCount;
                d->spot = &spots[r];
            }
            d++;
        } while (--left);
    }
}

// FUNCTION: RALLYTROPHY 0x4770a0
void WindowRain::Render(RenderDevice* device, Camera* camera)
{
    SceneVertex* v = mesh->vertices;
    Color color;
    color.value = 0xffffffff;
    int i;
    for (i = 0; i < dropCount; i++) {
        RainSpot* sp = drops[i].spot;
        float size = drops[i].age * 0.01f + 0.002f;
        color.a = (BYTE)FloatToInt((1.0f - drops[i].age) * 255.0f);
        v->position.x = sp->world.x;
        v->position.y = sp->world.y;
        v->position.z = sp->world.z;
        v->position += sp->up * size;
        v->position -= sp->right * size;
        v->color = color.value;
        v++;
        v->position.x = sp->world.x;
        v->position.y = sp->world.y;
        v->position.z = sp->world.z;
        v->position += sp->up * size;
        v->position += sp->right * size;
        v->color = color.value;
        v++;
        v->position.x = sp->world.x;
        v->position.y = sp->world.y;
        v->position.z = sp->world.z;
        v->position -= sp->up * size;
        v->position += sp->right * size;
        v->color = color.value;
        v++;
        v->position.x = sp->world.x;
        v->position.y = sp->world.y;
        v->position.z = sp->world.z;
        v->position -= sp->up * size;
        v->position -= sp->right * size;
        v->color = color.value;
        v++;
    }
    device->DrawMesh(mesh, 0);
}

// FUNCTION: RALLYTROPHY 0x477340
// SYMBOL: _$E25

// FUNCTION: RALLYTROPHY 0x477360
// SYMBOL: _$E24
