// SnowFall weather effect (0x474c50-0x4758af, vtable 0x4e2038). Map:
// Formerly src/unk_474c50.cpp.
// analysis/range-4741a0.md section 2.2.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "snow_fall.h"
#include "car_tyre_smoke.h"
#include "texture_cache.h"
#include <math.h>
#include <stdlib.h>

// 2026-12-24 (iteration 340): the known numbers of the snow by name.
enum SnowNumbers {
    SNOW_QUAD_VERTICES = 4,            // per flake
    SNOW_QUAD_INDICES = 6,
    SNOW_SWAY_STEPS = 1024,            // entries of a sway table
    SNOW_SWAY_MASK = SNOW_SWAY_STEPS - 1,
    SNOW_RANDOM_MASK = 0x3fff          // bits of rand() used
};

// 2026-12-22 (iteration 302): macros, not `static const float` objects: InitParticles 0x475030 needs plain literals (see there).
// Previous lines: commit 00cef655 (`static const float kFixedScale = 3.9999390f;` ...).
#define kFixedScale 3.9999390f       // 0x4e2008: 16383 * this = 65535
#define kInvFixed (1.0f / 65535.0f)    // 0x4e2010 (0x37800080, not 1/65536)
#define kMaxFixed 65535.0f           // 0x4e2040
// 2026-12-24 (iteration 346): with the other fixed-point numbers and a macro like them, no longer in SnowNumbers. fakematch: 2026-12-24 (symbol count: with the
// real precompiled header SnowFall::SnowFall 0x474c50 needs one or two symbols fewer in front of it). Previous line: commit 0a468f49.
#define SNOW_BOX_MASK 0xffff         // the weather box in fixed point, wraps around
#define kTwoPiOver1024 0.0061359233f // 0x4e2044
#define kOnePointFive 1.5f
#define kZeroPointSeven 0.7f
#define kHalf 0.5f
#define kPointTwo 0.2f


// 2026-12-22 (iteration 308): one vertex of a flake's quad, each field by reference, as SetDropVertex of the rain classes (src/unk_4766d0.cpp,
// src/unk_46d830.cpp): the references give the original's six per-field induction pointers. Previous lines (hand-written field cursors and
// the dated switches between `for (j > 0)` and `while (j--)`): commit 2df30acc.
static __forceinline void SetSnowVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
                                        float tv)
{
    color = 0xffffffff;
    float* n = &normal.x;
    n[0] = 0; n[1] = 0; n[2] = 0;
    u = tu;
    v = tv;
    u2 = 0;
    v2 = 0;
}

// Vertex setup of the snow quads: 4 vertices per flake, white, zero normal, UVs 0/0.5.
static __forceinline void FillSnowVerts(SceneVertex* v, int n)
{
    for (int j = 0; j < n; j++) {
        SetSnowVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, 0, 0);
        v++;
        SetSnowVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, 0.5f, 0);
        v++;
        SetSnowVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, 0.5f, 0.5f);
        v++;
        SetSnowVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, 0, 0.5f);
        v++;
    }
}

// original: FUN_00474c50
// FUNCTION: RALLYTROPHY 0x474c50
// The vertex loop lives in the forceinline free helper FillSnowVerts(mesh->vertices, n); counts and array pointers
// are read via this->mesh. Loop is `if (n > 0) { ...; int j = n; while (j--) {...} }`. Strided field cursors model
// the six per-field vertex pointers (+0x2c steps).
// History: analysis/history/snow_fall.md
// 2026-12-14 (iteration 178): CarBody now has one definition (declaration count moved again); the loop is back to `int j = n; while (j--)`, which gives the original's reload order. See NOTES iteration 178.
// 2026-12-14 (iteration 177): FillSnowVerts' loop is now `for (int j = n; j > 0; j--)`. The reload order after it (ebp/ebx) is a register tie broken by the number of definitions reached through rallytrophy.h; with the single DeviceList layout in sound.h this form gives the original's order (the `while (j--)` form did before that change). See NOTES iterations 171/176/177.
// 2026-12-14 (iteration 179): unk_41b9e0.h now includes mesh_list.h (one more complete class in this TU); `while (j--)` is exact again, the `for (j > 0)` form flips it back. Same tie as iterations 177/178.
// 2026-12-15 (iteration 236): the camera class (include/view_object.h, unk_47c460.h's Camera view retired) moved the count again; `int j = n;
// while (j--)` is the exact form (the `for (j > 0)` form flips it). Same tie as iterations 177-180.
// fakematch: 2026-12-15 (iteration 239): Sprite::Assign 0x4a87f0 is declared for every Sprite user (include/sprite.h: the Car's material copy loop calls it,
// was the MaterialSprite::Assign phantom); `for (int j = n; j > 0; j--)` is the exact form again (`while (j--)` flips it). Same tie as iterations 177-180.
// fakematch: 2026-12-15 (iteration 241): GameView (and StageTable) left include/unk_481390.h (GameView is Game, include/unk_4303e0.h);
// `int j = n; while (j--)` is the exact form again (the `for (j > 0)` form flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-15 (iteration 245): AiBody, LoadTask and SessionObject left include/unk_481390.h (CarBody, TextureCacheState, VidImage);
// `for (int j = n; j > 0; j--)` is the exact form again (`while (j--)` flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-16 (iteration 246): OverlayImage left include/unk_481390.h (it is LoadingScreen, whose opaque rallytrophy.h view now declares
// SetBlend 0x4a9280); `int j = n; while (j--)` is the exact form again (the `for (j > 0)` form flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-20 (iteration 278): RaceDeviceSlots left include/unk_481390.h (its users call the RenderDevice) and four RenderDevice slots
// gained their parameters; `for (int j = n; j > 0; j--)` is the exact form again (`while (j--)` flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-20 (iteration 281): SceneTransform::Row / Row const are declared for every matrix user (include/scene_object.h, the
// `*(Vec3*)&m[n]` row casts retired); `int j = n; while (j--)` is the exact form again (the `for (j > 0)` form flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-20 (iteration 283): the CameraAxes view left include/view_object.h (CityLight::Render reads camera->Right() / Up());
// `for (int j = n; j > 0; j--)` is the exact form again (`while (j--)` flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-22 (iteration 302): the file's float constants are macros (InitParticles 0x475030 reads literals), eight symbols fewer;
// `int j = n; while (j--)` is the exact form again (the `for (j > 0)` form flips it, 4 bytes). Same tie as iterations 177-180.
// 2026-12-22 (iteration 308): still exact with the plain counted loop and SetSnowVertex; the fakematch switches above are gone. The reload tie (ebp / ebx after
// the loop) remains and depends on the declaration count modulo 64: exact from 3 declarations fewer to 18 more than now, 2 instructions off elsewhere.
// If it flips, the same loop written in the constructor is exact at +5 to +26.
// 2026-12-24 (iteration 344): exact again: the unused _ftol and FileExists declarations and two declarations of sound.h that only sound.cpp needs are gone.
SnowFall::SnowFall(TextureCacheState* loader, int count_)
// 2026-12-14 (iteration 180): Texture has one layout everywhere (more class definitions reach this TU); `for (int j = n; j > 0; j--)` is the exact form again (the `while (j--)` form flips it). Same tie as iterations 177-179.
{
    if (g_detail.effects == 2) {
        box.z = box.x = 30.0f;
        box.y = 25.0f;
    } else {
        box.z = box.x = 15.0f;
        box.y = 12.5f;
        count_ /= 8;
    }
    int n = count_;
    drawCount = count = n;
    material = new Sprite;
    material->texture = loader->Load("data/global/weather/snowfall.tga", 0x40);
    material->materialSources = 0xf;
    material->flags = 2;
    material->srcBlend = 5;
    material->destBlend = 6;
    material->emissive[0] = 1.0f;
    material->emissive[1] = 1.0f;
    material->emissive[2] = 1.0f;
    material->emissive[3] = 1.0f;
    material->diffuse[0] = 1.0f;
    material->diffuse[1] = 1.0f;
    material->diffuse[2] = 1.0f;
    material->diffuse[3] = 1.0f;
    material->ambient[0] = 0.0f;
    material->ambient[1] = 0.0f;
    material->ambient[2] = 0.0f;
    material->ambient[3] = 0.0f;
    material->colorOp = 2;
    material->alphaOp = 2;
    material->textureFactor = 0;
    MeshChunk* m = new MeshChunk;
    m->material = material;
    mesh = m;
    m->vertices = new SceneVertex[n * SNOW_QUAD_VERTICES];
    m->indices = new WORD[n * SNOW_QUAD_INDICES];
    mesh->lightState = 0;
    int w = (WORD)count;
    mesh->triangleCount = w * 2;
    mesh->vertexCount = w * SNOW_QUAD_VERTICES;
    WORD* idx = mesh->indices;
    for (int i = 0; i < n; i++) {
        int b = i << 2; // `i * 4` here made VC6 fold b to 0 (wrong index stores)
        *idx++ = b;
        *idx++ = b + 1;
        *idx++ = b + 2;
        *idx++ = b;
        *idx++ = b + 2;
        *idx++ = b + 3;
    }
    FillSnowVerts(mesh->vertices, n);
    flakes = (SnowFlake*)operator new(n * 32);
    threshold = 1.0f;
    size = 0.05f;
    InitParticles();
}

// FUNCTION: RALLYTROPHY 0x474f90
// SYMBOL: ??_GSnowFall@@UAEPAXI@Z

// original: FUN_00474fb0
// FUNCTION: RALLYTROPHY 0x474fb0
SnowFall::~SnowFall()
{
    operator delete(flakes);
    delete mesh;
    delete material;
}

// 0x4e1b40: 1.0f / 16384.0f, the compiler's reciprocal of `/ 16384.0f` (was `static const float kInv16384`)

// original: FUN_00475030
// FUNCTION: RALLYTROPHY 0x475030
// 2026-12-22 (iteration 302): exact. The constants are literals. A `static const float` that is read as an object joins the
// compiler's "other memory" group; with that group empty c2 counts every operand of an asm statement twice (0x10793c6f), so
// the FloatToInt locals rank above i and the rand temps when frame slots are handed out. See NOTES, iteration 302.
// History: analysis/history/snow_fall.md
void SnowFall::InitParticles()
{
    for (int i = 0; i < count; i++) {
        flakes[i].x = (int)((rand() & SNOW_RANDOM_MASK) * kFixedScale);
        flakes[i].y = (int)((rand() & SNOW_RANDOM_MASK) * kFixedScale);
        flakes[i].z = (int)((rand() & SNOW_RANDOM_MASK) * kFixedScale);
        flakes[i].fall = ((rand() & SNOW_RANDOM_MASK) / 16384.0f) * kOnePointFive + kZeroPointSeven;
        float u = 0.0f;
        float v = 0.0f;
        if (rand() & 1)
            u = 0.5f;
        if (rand() & 1)
            v = 0.5f;
        flakes[i].u = u;
        flakes[i].v = v;
        flakes[i].speed = (rand() & 0xff) << 16;
        flakes[i].phase = (rand() & SNOW_SWAY_MASK) << 16;
    }
    for (i = 0; i < SNOW_SWAY_STEPS; i++) {
        float angle = i * kTwoPiOver1024;
        sway[0][i] = FloatToInt((float)cos(angle) * (kPointTwo / box.x) * kMaxFixed);
        sway[1][i] = FloatToInt((float)sin(angle) * (kPointTwo / box.z) * kMaxFixed);
    }
}

// out = a x b, a hand-written x87 block in the original (operands in stack slots)
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define CROSS() \
    __asm mov ecx, ca \
    __asm mov edx, cb \
    __asm mov eax, cresult \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx] \
    __asm fxch st(2) \
    __asm fsubp st(5), st \
    __asm fsubp st(3), st \
    __asm fsubp st(1), st \
    __asm fxch st(2) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+4] \
    __asm fstp dword ptr [eax+8]

static __forceinline void CpV(Vec3& d, const Vec3& s){ d.x=s.x; d.y=s.y; d.z=s.z; }
// Ctor-less matrix: identity stores written inline after the EH state store.
struct SnowMatrix {
    ~SnowMatrix() {}
    float m[16];
};
// original: FUN_004751b0
/* FUNCTION: RALLYTROPHY 0x4751b0 */
// Levers: rel declared before fx (x first, y/z after), camera position ints assigned after decls, vf51 args via plain locals.
void SnowFall::Update(RenderDevice* device, Camera* camera, int a, int b, float dt)
{
    if (g_detail.effects == 0) {
        return;
    }
    Vec3* cresult;
    int* cpi = (int*)&camera->position;
    int c0, c1, c2;
    SnowMatrix world;
    world.m[1] = world.m[2] = world.m[3] = 0.0f;
    world.m[4] = world.m[6] = world.m[7] = 0.0f;
    world.m[8] = world.m[9] = world.m[11] = 0.0f;
    world.m[0] = world.m[5] = world.m[10] = world.m[15] = 1.0f;
    c0 = cpi[0]; c1 = cpi[1]; c2 = cpi[2];
    ((int*)world.m)[12] = c0;
    ((int*)world.m)[13] = c1;
    ((int*)world.m)[14] = c2;
    // 2026-12-15 (iteration 219, EH findings C): declared qa, qb, qc, qd (was qa, qc, qb, qd): the original's unwind states 2 / 3 sit at the qb / qc slots; same bytes.
    Vec3 qa, qb, qc, qd;
    Vec3 right;
    Vec3* cb = &camera->Forward();
    Vec3* ca = &camera->Up();
    cresult = &right;
    CROSS();
    float s = size;
    qa = (camera->Up() * s) * 0.5f;
    qb = (camera->Up() * s) * 0.5f;
    qc = (-camera->Up() * s) * 0.5f;
    qd = (-camera->Up() * s) * 0.5f;
    qa -= (right * s) * 0.5f;
    qb += (right * s) * 0.5f;
    qc += (right * s) * 0.5f;
    qd -= (right * s) * 0.5f;
    Vec3 unit;
    unit.x = box.x * (1.0f / 65535.0f);
    unit.y = box.y * (1.0f / 65535.0f);
    unit.z = box.z * (1.0f / 65535.0f);
    float fallScale = dt / unit.y;
    int offX = FloatToInt(world.m[12] / unit.x);
    int offY = FloatToInt(world.m[13] / unit.y);
    int offZ = FloatToInt(world.m[14] / unit.z);
    SnowFlake* p = flakes;
    SceneVertex* v = mesh->vertices;
    int drawn = 0;
    for (int i = 0; i < drawCount; p++, i++) {
        p->y -= FloatToInt(fallScale * p->fall);
        if (p->y < 0) {
            p->y &= SNOW_BOX_MASK;
            p->x = (int)((float)(rand() & SNOW_RANDOM_MASK) * kFixedScale);
            p->z = (int)((float)(rand() & SNOW_RANDOM_MASK) * kFixedScale);
        }
        p->phase += FloatToInt((float)p->speed * dt);
        int idx = (p->phase >> 16) & SNOW_SWAY_MASK;
        Vec3 rel;
        float fx = (float)((sway[0][idx] - offX + p->x) & SNOW_BOX_MASK) * unit.x;
        rel.y = (float)((p->y - offY) & SNOW_BOX_MASK) * unit.y;
        rel.z = (float)((sway[1][idx] + p->z - offZ) & SNOW_BOX_MASK) * unit.z;
        rel.x = fx - box.x * 0.5f;
        rel.y = rel.y - box.y * 0.5f;
        rel.z = rel.z - box.z * 0.5f;
        Vec3* fwd = &camera->Forward();
        float dq = rel.z * fwd->z; dq = dq + rel.y * fwd->y; dq = dq + rel.x * fwd->x;
        if (dq > threshold) {
            float u0 = p->u;
            float v0 = p->v;
            float u1 = u0 + 0.5f;
            float v1 = v0 + 0.5f;
            CpV(v->position, rel + qa);
            v->u = u0;
            v->v = v0;
            v++;
            CpV(v->position, rel + qb);
            v->u = u1;
            v->v = v0;
            v++;
            CpV(v->position, rel + qc);
            v->u = u1;
            v->v = v1;
            v++;
            CpV(v->position, rel + qd);
            v->u = u0;
            v->v = v1;
            v++;
            drawn++;
        }
    }
    MeshChunk* m = mesh;
    m->triangleCount = drawn * 2;
    m->vertexCount = drawn * SNOW_QUAD_VERTICES;
    device->SetWorldMatrix(world.m, 1);
    device->SetCameraMatrix((const float*)&camera->Right(), 1);
    float fov = camera->fov; float nb = camera->nearPlane; float fb = camera->farPlane;
    device->SetPerspective(fov, 1.0f, nb, fb, 1);
    device->SetRenderState(RS_DEPTH_WRITE, 0);
    device->SetDepthFunc(DEPTH_LESS_EQUAL);
    device->SetMaterial(material);
    device->DrawBufferedMesh(m);
}


// FUNCTION: RALLYTROPHY 0x475880
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x4758a0
// SYMBOL: _$E23
