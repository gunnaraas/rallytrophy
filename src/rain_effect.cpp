// The rain weather effect: the falling streaks and their splashes.
#include "stage.h"
#include "race.h"
#include "rallytrophy.h"
#include "car_particles.h"
// The headers below must stay after `#pragma hdrstop` for the match.
#pragma hdrstop
#include "snow_fall.h"
#include "rain_effect.h"
#include "car_tyre_smoke.h"
#include "scene_object.h"
#include "texture_cache.h"
#include <math.h>
#include <stdlib.h>

// FUNCTION: RALLYTROPHY 0x472d00
// History: analysis/history/rain_effect.md
// Builds the material and the two meshes for dropCount_ streaks and splashCount_ splashes, and places the drops.
// The counts and array pointers must be read back through `dropMesh` and `splashMesh` for the match.
RainEffect::RainEffect(TextureCacheState* loader, int dropCount_, int splashCount_)
{
    dropCount = dropCount_;
    dropDrawCount = dropCount_;
    splashCount = splashCount_;
    splashDrawCount = splashCount_;
    material = new Sprite;
    material->texture = loader->Load("data/global/weather/raindrops.tga", 0x40);
    material->materialSources = 0xd;
    material->flags = 2;
    material->srcBlend = 5;
    material->destBlend = 6;
    material->emissive[0] = 1.0f;
    material->emissive[1] = 1.0f;
    material->emissive[2] = 1.0f;
    material->emissive[3] = 1.0f;
    material->ambient[0] = 0.0f;
    material->ambient[1] = 0.0f;
    material->ambient[2] = 0.0f;
    material->ambient[3] = 0.0f;
    material->alphaOp = 4;
    material->textureFactor = 0xf;
    int i;
    MeshChunk* m = new MeshChunk;
    dropMesh = m;
    m->material = material;
    m->vertices = new SceneVertex[dropCount_ * 4];
    m->indices = new WORD[dropCount_ * 6];
    dropMesh->lightState = 0;
    int w = (WORD)dropCount;
    dropMesh->triangleCount = w * 2;
    dropMesh->vertexCount = w * 4;
    WORD* idx = dropMesh->indices;
    for (i = 0; i < dropCount_; i++) {
        int b = i << 2;
        *idx++ = b;
        *idx++ = b + 1;
        *idx++ = b + 2;
        *idx++ = b;
        *idx++ = b + 2;
        *idx++ = b + 3;
    }
    SceneVertex* v = dropMesh->vertices;
    for (i = 0; i < dropCount_; i++) {
        v->color = -1;
        v->normal.Set(0, 0, 0);
        v->u = 0;
        v->v = 0.5f;
        v++;
        v->color = -1;
        v->normal.Set(0, 0, 0);
        v->u = 1.0f;
        v->v = 0.5f;
        v++;
        v->color = -1;
        v->normal.Set(0, 0, 0);
        v->u = 1.0f;
        v->v = 0;
        v++;
        v->color = -1;
        v->normal.Set(0, 0, 0);
        v->u = 0;
        v->v = 0;
        v++;
    }
    m = new MeshChunk;
    m->material = material;
    splashMesh = m;
    m->vertices = new SceneVertex[splashCount_ * 4];
    m->indices = new WORD[splashCount_ * 6];
    splashMesh->lightState = 0;
    w = (WORD)splashCount;
    splashMesh->triangleCount = w * 2;
    splashMesh->vertexCount = w * 4;
    idx = splashMesh->indices;
    for (i = 0; i < splashCount_; i++) {
        int b = i << 2;
        *idx++ = b;
        *idx++ = b + 1;
        *idx++ = b + 2;
        *idx++ = b;
        *idx++ = b + 2;
        *idx++ = b + 3;
    }
    v = splashMesh->vertices;
    for (i = 0; i < splashCount_; i++) {
        v->color = -1;
        v->normal.Set(0, 0, 0);
        v->u = 0;
        v->v = 1.0f;
        v++;
        v->color = -1;
        v->normal.Set(0, 0, 0);
        v->u = 0.25f;
        v->v = 1.0f;
        v++;
        v->color = -1;
        v->normal.Set(0, 0, 0);
        v->u = 0.25f;
        v->v = 0.5f;
        v++;
        v->color = -1;
        v->normal.Set(0, 0, 0);
        v->u = 0;
        v->v = 0.5f;
        v++;
    }
    drops = new int[dropCount_ * 3];
    splashes = new RainSplash[splashCount_];
    velocity.x = 0.0f;
    velocity.y = 30.0f;
    velocity.z = 0.0f;
    threshold = 1.0f;
    boxSize = 40.0f;
    streakWidth = 0.03f;
    splashSizeOld = 0.025f;
    splashSizeNew = 0.085f;
    InitDrops();
    query.hits.reserve(0x200);
}

// The out-of-line destructor of the abstract base; nothing calls it.

// FUNCTION: RALLYTROPHY 0x4732a0
// SYMBOL: ??1WeatherEffect@@UAE@XZ

// FUNCTION: RALLYTROPHY 0x4732b0
// SYMBOL: ??_GWeatherEffect@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x4732d0
// SYMBOL: ??_GRainEffect@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x4732f0
RainEffect::~RainEffect()
{
    delete material;
    operator delete(drops);
    delete[] splashes;
    delete dropMesh;
    delete splashMesh;
}

#define kFixedScale 3.9999390f // 0x4e2008: 16383 * this = 65535

// FUNCTION: RALLYTROPHY 0x4733d0
void RainEffect::InitDrops()
{
    for (int i = 0; i < dropCount; i++) {
        int* p = &drops[i * 3];
        p[0] = (int)((float)(rand() & 0x3fff) * kFixedScale);
        p[1] = (int)((float)(rand() & 0x3fff) * kFixedScale);
        p[2] = (int)((float)(rand() & 0x3fff) * kFixedScale);
    }
    for (int j = 0; j < splashCount; j++) {
        splashes[j].delay = -(rand() & 0xff);
    }
}

#include "x87_cross.h"

// Draws the falling rain streaks around the camera and the splashes on the track triangles near it; dt is in seconds.
// b is the Stage, passed as an int.
// `A *= size` must stay a member operator and `delay / 255.0f` a division for the match.
// FUNCTION: RALLYTROPHY 0x473470
// History: analysis/history/rain_effect.md
void RainEffect::Update(RenderDevice* device, Camera* camera, int a, int b, float dt)
{
    if (g_detail.effects == 0) {
        return;
    }
    int step = FloatToInt(dt * 1000.0f);
    SceneTransform world;
    world.m[1] = world.m[2] = world.m[3] = 0.0f;
    world.m[4] = world.m[6] = world.m[7] = 0.0f;
    world.m[8] = world.m[9] = world.m[11] = 0.0f;
    world.m[0] = world.m[5] = world.m[10] = world.m[15] = 1.0f;
    world.position.x = camera->position.x;
    world.position.y = camera->position.y;
    world.position.z = camera->position.z;
    Vec3 wind;
    if (camera->hasPrevious) {
        wind = world.translation();
        wind -= camera->previousPosition;
        float scale = camera->frameTime;
        wind *= 0.05f / scale;
    } else {
        wind.Clear();
    }
    wind += velocity * 0.05f;
    Vec3 qa, qb, qc, qd;
    qa = wind;
    qb = wind;
    qc.Clear();
    qd.Clear();
    Vec3 right;
    X87Cross(&right.x, &camera->Up().x, &camera->Forward().x);
    float w = streakWidth;
    qa -= (right * w) * 0.5f;
    qb += (right * w) * 0.5f;
    qc += (right * w) * 0.5f;
    qd -= (right * w) * 0.5f;
    float unit = boxSize * 1.5259022e-5f;
    int fall = FloatToInt(dt * velocity.y / unit);
    int offX = FloatToInt(world.position.x / unit);
    int offY = FloatToInt(world.position.y / unit);
    int offZ = FloatToInt(world.position.z / unit);
    int* p = drops;
    SceneVertex* v = dropMesh->vertices;
    int drawn = 0;
    for (int i = 0; i < dropDrawCount; i++) {
        float half = boxSize * 0.5f;
        p[1] -= fall;
        if (p[1] < 0) {
            p[1] &= 0xffff;
            p[0] = (int)((float)(rand() & 0x3fff) * 3.9999390f);
            p[2] = (int)((float)(rand() & 0x3fff) * 3.9999390f);
        }
        Vec3 rel;
        rel.x = (float)((p[0] - offX) & 0xffff) * unit;
        rel.y = (float)((p[1] - offY) & 0xffff) * unit;
        rel.z = (float)((p[2] - offZ) & 0xffff) * unit;
        rel.x -= half;
        rel.y -= half;
        rel.z -= half;
        if (rel.Dot(camera->Forward()) > threshold) {
            v->position = rel + qa;
            v++;
            v->position = rel + qb;
            v++;
            v->position = rel + qc;
            v++;
            v->position = rel + qd;
            v++;
            drawn++;
        }
        p += 3;
    }
    dropMesh->triangleCount = drawn * 2;
    dropMesh->vertexCount = drawn * 4;
    device->SetWorldMatrix(world.m, 1);
    device->SetCameraMatrix((const float*)&camera->Right(), 1);
    SetProjection(device, camera->fov, camera->nearPlane, camera->farPlane);
    device->SetRenderState(RS_DEPTH_WRITE, 0);
    device->SetDepthFunc(DEPTH_LESS_EQUAL);
    device->SetMaterial(material);
    device->DrawBufferedMesh(dropMesh);

    RainSplash* s = splashes;
    SceneVertex* sv = splashMesh->vertices;
    SceneSphere sphere;
    sphere.center = camera->position;
    sphere.radius = 20.0f;
    Vec3 lo, hi;
    lo = camera->position;
    hi = camera->position;
    lo -= Vec3(20.0f, 20.0f, 20.0f);
    hi += Vec3(20.0f, 20.0f, 20.0f);
    query.Reset(0xf);
    query.SetSphere(&sphere);
    query.SetBox(lo, hi);
    std::vector<Tri*>* r = 0;
    int shown = 0;
    bool searched = false;
    bool found = false;
    float eyeDot = camera->Forward().Dot(camera->world.translation());
    for (int j = 0; j < splashDrawCount; j++) {
        s->delay -= step;
        if (s->delay < 0) {
            if (!searched) {
                searched = true;
                ((Stage*)b)->CollectInSphere(&query, &sphere);
                r = &query.hits;
                if (r->size() > 0) {
                    found = true;
                }
            }
            if (!found) {
                continue;
            }
            s->delay &= 0xff;
            Tri* tri = (*r)[rand() % r->size()];
            Vec3 e, axis;
            e = tri->v[1]->position;
            e -= tri->v[0]->position;
            e.Normalize();
            X87Cross(&axis.x, &tri->n.x, &e.x);
            float u = (float)(rand() & 0x3ff) * (1.0f / 1024.0f);
            float f1 = 1.0f - u;
            float f2 = (float)(rand() & 0x3ff) * f1 * (1.0f / 1024.0f);
            float f3 = f1 - f2;
            Vec3 pos;
            pos = tri->v[0]->position * u + tri->v[1]->position * f2 + tri->v[2]->position * f3;
            pos += tri->n * 0.02f;
            s->pos = pos;
            s->axisA = axis;
            s->axisB = e;
            s->normal = tri->n;
        }
        if (s->pos.Dot(camera->Forward()) >= eyeDot) {
            Vec3 A = s->axisA;
            Vec3 B = s->axisB;
            float t = (float)s->delay / 255.0f;
            float size = t * splashSizeOld + (1.0f - t) * splashSizeNew;
            A *= size;
            B *= size;
            sv[0].position = (s->pos - A) + B;
            sv[1].position = (s->pos + A) + B;
            sv[2].position = (s->pos + A) - B;
            sv[3].position = (s->pos - A) - B;
            sv[0].normal = s->normal;
            sv[1].normal = s->normal;
            sv[2].normal = s->normal;
            sv[3].normal = s->normal;
            BYTE alpha = (BYTE)s->delay;
            ((BYTE*)&sv[0].color)[3] = alpha;
            ((BYTE*)&sv[1].color)[3] = alpha;
            ((BYTE*)&sv[2].color)[3] = alpha;
            ((BYTE*)&sv[3].color)[3] = alpha;
            sv += 4;
            shown++;
        }
        // s advances only here, so the `continue` above (no triangle found) keeps the same splash for the next j.
        s++;
    }
    splashMesh->triangleCount = shown * 2;
    splashMesh->vertexCount = shown * 4;
    device->ResetWorldMatrix(1);
    device->DrawBufferedMesh(splashMesh);
}

// FUNCTION: RALLYTROPHY 0x474170
// SYMBOL: _$E26

// FUNCTION: RALLYTROPHY 0x474190
// SYMBOL: _$E25
