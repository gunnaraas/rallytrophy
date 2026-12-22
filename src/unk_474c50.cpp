// SnowFall weather effect (0x474c50-0x4758af, vtable 0x4e2038). Map:
// analysis/range-4741a0.md section 2.2.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_474c50.h"
#include "unk_479170.h"
#include <math.h>
#include <stdlib.h>

extern int DAT_00501428; // graphics quality: 0 = effects off, 2 = high

// 2026-12-22 (iteration 302): macros, not `static const float` objects: InitParticles 0x475030 needs plain literals (see there).
// Previous lines: commit 00cef655 (`static const float kFixedScale = 3.9999390f;` ...).
#define kFixedScale 3.9999390f       // 0x4e2008: 16383 * this = 65535
#define kInvFixed (1.0f / 65535.0f)    // 0x4e2010 (0x37800080, not 1/65536)
#define kMaxFixed 65535.0f           // 0x4e2040
#define kTwoPiOver1024 0.0061359233f // 0x4e2044
#define kOnePointFive 1.5f
#define kZeroPointSeven 0.7f
#define kHalf 0.5f
#define kPointTwo 0.2f

extern "C" long __cdecl _ftol(void);

// Vertex setup of the snow quads: 4 vertices per flake, white, zero normal, UVs 0/0.5 (the strided cursors keep VC6
// from reordering the stores).
static __forceinline void FillSnowVerts(EffectVertex* v, int n)
{
    if (n > 0) {
    float* pV2 = &v[0].v2;
    float* pU2 = &v[0].u2;
    float* pV = &v[0].v;
    float* pU = &v[0].u;
    float* pNormal = &v[0].normal.x;
    DWORD* pColor = &v[0].color;
#if 0 // 2026-12-15 (iteration 239): the for form below (Sprite now declares Assign for every TU; see the dated lines above SnowFall::SnowFall)
    int j = n;
    while (j--) {
#endif
#if 0 // 2026-12-15 (iteration 241): the while form below (GameView retired from unk_481390.h; see the dated lines above SnowFall::SnowFall)
    for (int j = n; j > 0; j--) {
#endif
#if 0 // 2026-12-15 (iteration 245): the for form below (AiBody / LoadTask / SessionObject retired from unk_481390.h; see the dated lines above SnowFall::SnowFall)
    int j = n;
    while (j--) {
#endif
#if 0 // 2026-12-16 (iteration 246): the while form below (OverlayImage retired from unk_481390.h, LoadingScreen::SetBlend declared; see the dated lines above SnowFall::SnowFall)
    for (int j = n; j > 0; j--) {
#endif
#if 0 // 2026-12-20 (iteration 278): the for form below (RaceDeviceSlots retired from unk_481390.h, RenderDevice slots 0x90 / 0x9c / 0xf4 / 0xf8 declared with their parameters; see the dated lines above SnowFall::SnowFall)
    int j = n;
    while (j--) {
#endif
#if 0 // 2026-12-20 (iteration 281): the while form below (SceneTransform::Row / Row const declared, include/scene_object.h; see the dated lines above SnowFall::SnowFall)
    for (int j = n; j > 0; j--) {
#endif
#if 0 // 2026-12-20 (iteration 283): the for form below (CameraAxes retired from include/view_object.h; see the dated lines above SnowFall::SnowFall)
    int j = n;
    while (j--) {
#endif
#if 0 // 2026-12-22 (iteration 302): the while form below (this file's float constants are macros now; see the dated lines above SnowFall::SnowFall)
    for (int j = n; j > 0; j--) {
#endif
    int j = n;
    while (j--) {
        *pColor = -1;
        pColor += 11;
        pNormal[0] = 0;
        pNormal[1] = 0;
        pNormal[2] = 0;
        pNormal += 11;
        *pU = 0;
        pU += 11;
        *pV = 0;
        pV += 11;
        *pU2 = 0;
        pU2 += 11;
        *pV2 = 0;
        pV2 += 11;

        *pColor = -1;
        pColor += 11;
        pNormal[0] = 0;
        pNormal[1] = 0;
        pNormal[2] = 0;
        pNormal += 11;
        *pU = 0.5f;
        pU += 11;
        *pV = 0;
        pV += 11;
        *pU2 = 0;
        pU2 += 11;
        *pV2 = 0;
        pV2 += 11;

        *pColor = -1;
        pColor += 11;
        pNormal[0] = 0;
        pNormal[1] = 0;
        pNormal[2] = 0;
        pNormal += 11;
        *pU = 0.5f;
        pU += 11;
        *pV = 0.5f;
        pV += 11;
        *pU2 = 0;
        pU2 += 11;
        *pV2 = 0;
        pV2 += 11;

        *pColor = -1;
        pColor += 11;
        pNormal[0] = 0;
        pNormal[1] = 0;
        pNormal[2] = 0;
        pNormal += 11;
        *pU = 0;
        pU += 11;
        *pV = 0.5f;
        pV += 11;
        *pU2 = 0;
        pU2 += 11;
        *pV2 = 0;
        pV2 += 11;
    }
    }
}

// original: FUN_00474c50
// FUNCTION: RALLYTROPHY 0x474c50
// The vertex loop lives in the forceinline free helper FillSnowVerts(mesh->vertices, n); counts and array pointers
// are read via this->mesh. Loop is `if (n > 0) { ...; int j = n; while (j--) {...} }`. Strided field cursors model
// the six per-field vertex pointers (+0x2c steps).
// History: analysis/history/unk_474c50.md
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
SnowFall::SnowFall(TextureLoader* loader, int count_)
// 2026-12-14 (iteration 180): Texture has one layout everywhere (more class definitions reach this TU); `for (int j = n; j > 0; j--)` is the exact form again (the `while (j--)` form flips it). Same tie as iterations 177-179.
{
    if (DAT_00501428 == 2) {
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
    material->unk98 = 0xf;
    material->unk9c = 2;
    material->unk18 = 5;
    material->unk1c = 6;
    material->unk60[0] = 1.0f;
    material->unk60[1] = 1.0f;
    material->unk60[2] = 1.0f;
    material->unk60[3] = 1.0f;
    material->unk40[0] = 1.0f;
    material->unk40[1] = 1.0f;
    material->unk40[2] = 1.0f;
    material->unk40[3] = 1.0f;
    material->unk70[0] = 0.0f;
    material->unk70[1] = 0.0f;
    material->unk70[2] = 0.0f;
    material->unk70[3] = 0.0f;
    material->unk20 = 2;
    material->unk24 = 2;
    material->unk84 = 0;
    Mesh* m = new Mesh;
    m->material = material;
    mesh = m;
    m->vertices = new EffectVertex[n * 4];
    m->indices = new WORD[n * 6];
    mesh->unk24 = 0;
    int w = (WORD)count;
    mesh->primitiveCount = w * 2;
    mesh->vertexCount = w * 4;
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
typedef void Generated_474f90();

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
// History: analysis/history/unk_474c50.md
void SnowFall::InitParticles()
{
    for (int i = 0; i < count; i++) {
        flakes[i].x = (int)((rand() & 0x3fff) * kFixedScale);
        flakes[i].y = (int)((rand() & 0x3fff) * kFixedScale);
        flakes[i].z = (int)((rand() & 0x3fff) * kFixedScale);
        flakes[i].fall = ((rand() & 0x3fff) / 16384.0f) * kOnePointFive + kZeroPointSeven;
        float u = 0.0f;
        float v = 0.0f;
        if (rand() & 1)
            u = 0.5f;
        if (rand() & 1)
            v = 0.5f;
        flakes[i].u = u;
        flakes[i].v = v;
        flakes[i].speed = (rand() & 0xff) << 16;
        flakes[i].phase = (rand() & 0x3ff) << 16;
    }
    for (i = 0; i < 1024; i++) {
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
    if (DAT_00501428 == 0) {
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
    EffectVertex* v = mesh->vertices;
    int drawn = 0;
    for (int i = 0; i < drawCount; p++, i++) {
        p->y -= FloatToInt(fallScale * p->fall);
        if (p->y < 0) {
            p->y &= 0xffff;
            p->x = (int)((float)(rand() & 0x3fff) * kFixedScale);
            p->z = (int)((float)(rand() & 0x3fff) * kFixedScale);
        }
        p->phase += FloatToInt((float)p->speed * dt);
        int idx = (p->phase >> 16) & 0x3ff;
        Vec3 rel;
        float fx = (float)((sway[0][idx] - offX + p->x) & 0xffff) * unit.x;
        rel.y = (float)((p->y - offY) & 0xffff) * unit.y;
        rel.z = (float)((sway[1][idx] + p->z - offZ) & 0xffff) * unit.z;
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
    Mesh* m = mesh;
    m->primitiveCount = drawn * 2;
    m->vertexCount = drawn * 4;
    device->vf46(world.m, 1);
    device->vf48((const float*)&camera->Right(), 1);
    float fov = camera->fov; float nb = camera->nearPlane; float fb = camera->farPlane;
    device->vf51(fov, 1.0f, nb, fb, 1);
    device->SetRenderState(5, 0);
    device->vf42(4);
    device->vf35(material);
    device->vf64(m);
}


// FUNCTION: RALLYTROPHY 0x475880
// SYMBOL: _$E24
typedef void Generated_475880();

// FUNCTION: RALLYTROPHY 0x4758a0
// SYMBOL: _$E23
typedef void Generated_4758a0();
