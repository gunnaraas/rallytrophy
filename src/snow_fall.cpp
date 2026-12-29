// SnowFall weather effect (0x474c50-0x4758af, vtable 0x4e2038). Map:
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
#include "x87_cross.h"
#include "quad_vertex.h"

// The known numbers of the snow by name.
enum SnowNumbers {
    SNOW_QUAD_VERTICES = 4,            // per flake
    SNOW_QUAD_INDICES = 6,
    SNOW_SWAY_STEPS = 1024,            // entries of a sway table
    SNOW_SWAY_MASK = SNOW_SWAY_STEPS - 1,
    SNOW_RANDOM_MASK = 0x3fff,         // bits of rand() used
    SNOW_BOX_MASK = 0xffff             // the weather box in fixed point, wraps around
};

// Macros, not `static const float` objects: InitParticles 0x475030 needs plain literals (see there).
#define kFixedScale 3.9999390f       // 0x4e2008: 16383 * this = 65535
#define kMaxFixed 65535.0f           // 0x4e2040
#define kTwoPiOver1024 0.0061359233f // 0x4e2044
#define kOnePointFive 1.5f
#define kZeroPointSeven 0.7f
#define kPointTwo 0.2f


// FUNCTION: RALLYTROPHY 0x474c50
// History: analysis/history/snow_fall.md
// The reload tie (ebp / ebx) after the vertex loop depends on the declaration count modulo 64: 2 instructions off at 5 to 8
// declarations more than now, exact elsewhere.
SnowFall::SnowFall(TextureCacheState* loader, int count_)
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
    Sprite::SetColor(material->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    Sprite::SetColor(material->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    Sprite::SetColor(material->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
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
    SceneVertex* v = mesh->vertices;
    for (int j = 0; j < n; j++) {
        SetQuadVertex(v, 0, 0);
        v++;
        SetQuadVertex(v, 0.5f, 0);
        v++;
        SetQuadVertex(v, 0.5f, 0.5f);
        v++;
        SetQuadVertex(v, 0, 0.5f);
        v++;
    }
    flakes = (SnowFlake*)operator new(n * 32);
    threshold = 1.0f;
    size = 0.05f;
    InitParticles();
}

// FUNCTION: RALLYTROPHY 0x474f90
// SYMBOL: ??_GSnowFall@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x474fb0
SnowFall::~SnowFall()
{
    operator delete(flakes);
    delete mesh;
    delete material;
}

// 0x4e1b40: 1.0f / 16384.0f, the compiler's reciprocal of `/ 16384.0f`

// FUNCTION: RALLYTROPHY 0x475030
// Places the flakes at random with a fall speed of 0.7 to 2.2 and fills the two sway tables (radius 0.2).
// The constants are literals. A `static const float` that is read as an object joins the compiler's "other
// memory" group; with that group empty c2 counts every operand of an asm statement twice (0x10793c6f), so the
// FloatToInt locals rank above i and the rand temps when frame slots are handed out.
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

/* FUNCTION: RALLYTROPHY 0x4751b0 */
// Moves the flakes in a wrapping 16-bit box around the camera and draws those in front of it. a and b are not used.
// Levers: rel declared before fx (x first, y/z after), camera position ints assigned after decls, SetPerspective's arguments via plain locals.
void SnowFall::Update(RenderDevice* device, Camera* camera, int a, int b, float dt)
{
    if (g_detail.effects == 0) {
        return;
    }
    int* cpi = (int*)&camera->position;
    int c0, c1, c2;
    SceneTransform world;
    world.m[1] = world.m[2] = world.m[3] = 0.0f;
    world.m[4] = world.m[6] = world.m[7] = 0.0f;
    world.m[8] = world.m[9] = world.m[11] = 0.0f;
    world.m[0] = world.m[5] = world.m[10] = world.m[15] = 1.0f;
    c0 = cpi[0]; c1 = cpi[1]; c2 = cpi[2];
    ((int*)world.m)[12] = c0;
    ((int*)world.m)[13] = c1;
    ((int*)world.m)[14] = c2;
    // Declared qa, qb, qc, qd: the original's unwind states 2 / 3 sit at the qb / qc slots.
    Vec3 qa, qb, qc, qd;
    Vec3 right;
    X87Cross(&right.x, &camera->Up().x, &camera->Forward().x);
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
            v->position = rel + qa;
            v->u = u0;
            v->v = v0;
            v++;
            v->position = rel + qb;
            v->u = u1;
            v->v = v0;
            v++;
            v->position = rel + qc;
            v->u = u1;
            v->v = v1;
            v++;
            v->position = rel + qd;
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
