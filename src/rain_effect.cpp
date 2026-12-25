// ViewMat::SetInverseOf and the Rain weather effect (0x472c90-0x47419f). Map:
// Formerly src/unk_472c90.cpp.
// analysis/range-46fdf0.md section 3.
#include "stage.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "car_debris.h"
// 2026-12-24 (iteration 345): the classes from here on are outside the precompiled part: their inline and implicit members stand behind the first
// function that needs them, as in the original (0x472c90, 0x4732a0), not behind the ctype guard.
#pragma hdrstop
#include "snow_fall.h"
#include "rain_effect.h"
#include "car_tyre_smoke.h"
#include "scene_object.h"
#include "texture_cache.h"
#include <math.h>
#include <stdlib.h>

// 2026-12-23 (iteration 331): SceneTransform::SetInverseOf 0x472c90 is an inline function of src/unk_46fdf0.cpp (previous lines: commit
// 76852f8d).

// Writing the normal through a Vec3 pointer gives the original single induction pointer per vertex field.
static inline void ClearVec(Vec3* p)
{
    p->x = 0;
    p->y = 0;
    p->z = 0;
}

// original: FUN_00472d00
// FUNCTION: RALLYTROPHY 0x472d00
// Codegen notes: int w = (WORD)count and `i << 2` in the splash index loop. The mesh counts and both array pointers
// are read back through dropMesh/splashMesh (the local from new Mesh is used only for the material and array
// stores); that gives the original reload placement without volatile. queryKind is set by the TrackQuery member
// constructor, which puts its store between the vector init and the member's EH state.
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
        ClearVec(&v->normal);
        v->u = 0;
        v->v = 0.5f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 1.0f;
        v->v = 0.5f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 1.0f;
        v->v = 0;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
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
        ClearVec(&v->normal);
        v->u = 0;
        v->v = 1.0f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 0.25f;
        v->v = 1.0f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
        v->u = 0.25f;
        v->v = 0.5f;
        v++;
        v->color = -1;
        ClearVec(&v->normal);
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

// The abstract base's out-of-line destructor (no callers; derived constructors keep it inline).
// 2026-12-24 (iteration 347): nothing forces it out of line (was a function of ours with inlining off): exact with the real precompiled header. Previous form: commit eb74bfbf.

// FUNCTION: RALLYTROPHY 0x4732a0
// SYMBOL: ??1WeatherEffect@@UAE@XZ

// FUNCTION: RALLYTROPHY 0x4732b0
// SYMBOL: ??_GWeatherEffect@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x4732d0
// SYMBOL: ??_GRainEffect@@UAEPAXI@Z

// original: FUN_004732f0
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

// original: FUN_004733d0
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


// Component-wise copy (the original's three load/store pairs).
// 2026-12-24 (iteration 335): Set(a, b) is Vec3::operator=. Previous lines: commit a23fb416.

// The original has one vector class (ScenePoint); the decomp's Vec3 members are viewed as it here.
// 2026-12-15 (iteration 224): ScenePoint is a typedef of Vec3, so SP is an identity and is gone:
#if 0
inline const ScenePoint& SP(const Vec3& v) { return (const ScenePoint&)v; }
#endif
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3, so the three ScenePoint overloads below are Set(Vec3&, const Vec3&) above.
#if 0
inline void Set(ScenePoint& a, const ScenePoint& b)
{
    a.x = b.x;
    a.y = b.y;
    a.z = b.z;
}
inline void Set(Vec3& a, const ScenePoint& b) { Set((ScenePoint&)a, b); }
inline void Set(ScenePoint& a, const Vec3& b) { Set(a, SP(b)); }
#endif


#include "x87_cross.h"

// File-scope matrix with an empty destructor and no constructor: the identity stores are written inline after the EH state store.

// Scales v to unit length.
// 2026-12-17 (iteration 258): RainEffect::Update's tangent; through the reference the y and z products are the
// original's `fld e.y; fmul st,st(1)` / `fxch st(1); fmul st,st(1)` (inline: `fld st(0); fmul e.y`).
// 2026-12-22 (iteration 309): the length through Vec3::Length(). Previous lines: commit ce65cf7e.
// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed. Previous lines: commit a957b479.
static inline void Normalize(Vec3& v)
{
    float inv = 1.0f / v.Length();
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}

// Programs the projection (field of view, aspect 1, near, far). The same inline as car_mirror.cpp's SetProjection: the
// original stores the three float parameters to homes ([ebp-0x28], dead dt and camera parameter slots) and pushes them
// from registers, which a direct vf51 call does not do (2026-12-17, iteration 258).
// 2026-12-17 (iteration 259): now the shared inline of include/rallytrophy.h. Old text:
#if 0
static inline void SetProjection(RenderDevice* device, float fov, float nearPlane, float farPlane)
{
    device->vf51(fov, 1.0f, nearPlane, farPlane, 1);
}
#endif

// 2026-12-22 (iteration 309): sum in the order z, y, x, as the original adds it.
static inline float Dot(const Vec3& a, const Vec3& b) { return a.z * b.z + a.y * b.y + a.x * b.x; }

// 2026-12-22 (iteration 310): the file-local SetSphere / SetBox are members of TrackQuery now (include/unk_472c90.h). Previous lines: commit 5acfd786.

static inline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }

// original: FUN_00473470
// FUNCTION: RALLYTROPHY 0x473470
// Draws the falling rain streaks around the camera and the splashes on the track triangles near it.
// 2026-12-24 (iteration 335): EXACT, no steering. The whole function uses the one vocabulary of Vec3 (=, +=, -=, *=), SetZero for all zeroed
// vectors, the real SceneTransform, and moves the box corners by Vec3(20, 20, 20). Why `A *= size` as a member (include/vec3.h) and not a free
// Scale(Vec3&, float): a member's `this` is typed as the address of the first float (4 bytes), a Vec3& argument as that of the whole object (12);
// c2 0x1070cff9 folds `address + 4` into a field symbol in its first round only below that size, so Scale numbered A.y .. B.z too early.
// Previous lines: commit a23fb416.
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
        SetZero(wind);
    }
    wind += velocity * 0.05f;
    Vec3 qa, qb, qc, qd;
    qa = wind;
    qb = wind;
    SetZero(qc);
    SetZero(qd);
    Vec3 right;
    Vec3* fwd = &camera->Forward();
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
        if (Dot(rel, *fwd) > threshold) {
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

    // splashes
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
    // fakematch: 2026-12-25 (iteration 361, untagged until now): the pointer is read once; query.Reset(0xf) gives 15 differing bytes.
    TriCollector* q = &query;
    q->Reset(0xf);
    query.SetSphere(&sphere);
    query.SetBox(lo, hi);
    std::vector<Tri*>* r = 0;
    int shown = 0;
    bool searched = false;
    bool found = false;
    float eyeDot = Dot(camera->world.translation(), *fwd);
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
            Normalize(e);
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
        if (Dot(s->pos, *fwd) >= eyeDot) {
            Vec3 A = s->axisA;
            Vec3 B = s->axisB;
            // 2026-12-24 (iteration 345): the original divides (the constant has its own place in .rdata, 0x4e200c: VC6 names an unrounded reciprocal differently). Previous lines: commit e4b59d99.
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
        // The original advances s here, so `continue` (no triangle found) keeps the same splash for the next count.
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
