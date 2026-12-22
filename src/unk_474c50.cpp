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

static const float kFixedScale = 3.9999390f;       // 0x4e2008: 16383 * this = 65535
static const float kInvFixed = 1.0f / 65535.0f;    // 0x4e2010 (0x37800080, not 1/65536)
static const float kMaxFixed = 65535.0f;           // 0x4e2040
static const float kTwoPiOver1024 = 0.0061359233f; // 0x4e2044
static const float kOnePointFive = 1.5f;
static const float kZeroPointSeven = 0.7f;
static const float kHalf = 0.5f;
static const float kPointTwo = 0.2f;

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
    for (int j = n; j > 0; j--) {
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

static const float kInv16384 = 1.0f / 16384.0f; // 0x4e1b40

// original: FUN_00475030
// NONMATCHING: RALLYTROPHY 0x475030
// 2026-12-04 (rung 10): 21 -> 15 differing. The flake loop indexes `flakes[i]` (no hand-walked `p`): with the member
// re-read per store VC6 no longer pulls `p->v = v` up into the second `if`, so the u copy (mov eax / mov) now precedes
// the v fstp as in the original. All 15 left are frame-slot numbers, no instruction differs: the original has
// {u, cos value} at -4, the first fistp int alone at -8, {v, i home, angle, sin value} at -0xc, {rand fild temp, second
// fistp int} at -0x10; ours has {u, i, angle} at -4, {rand temp, first int} at -8, {v, both values} at -0xc. 432 scripted
// variants (every merge of u/v/angle/cos value/sin value into shared named floats, rand temp named or shared with
// either fistp int, function-level vs block locals, on both loop forms) and ~25 FloatToInt/helper/struct forms: none
// gives that layout. Model that fits ours: variables sorted by reference count (ties: first referenced), each takes
// the lowest free existing slot; the original needs the first fistp int allocated before angle, which no form gave.
// 2026-12-04 (rung 7): still 21 differing. Whole flake loop in a forceinline helper (with/without the n>0 guard, left-counter form) is worse (esi push hoisted into the prologue); u/v pick in a helper (SetUV, RandHalf x2), int-bit u store, float uv[2], *q alias, volatile u, v-first declaration: no change or worse.
// 2026-12-03 later: plain copy `float uu = u; p->u = uu;` 21 -> 18 differing (dummy copy, not kept) (still 3 slots; store order of v/u still swapped). Also tried: double u/v temps (393 bytes), double dv, vv copy, float* q, 3-float struct/array with u,v at +8/+0, extra function-level float, fall as float/double local: no slot change.
// Before 2026-12-03: 369 vs 372 (ternary folded the zero to fldz and shifted the slots). Now 372/372, 21 differing: two separate `if (rand() & 1) v = 0.5f;`
// ifs with u/v as zero-initialised locals give the original's memory slots and merge. Remaining: the original has a 4th
// frame slot (fild temp at ebp-0x10, ebp-8 unused; ours reuses ebp-8) and loads v (fld) before copying u via eax, then
// fstp p->v last; ours fstp's v first. Tried: u/v/vv/w declaration orders and positions (function-level too), float w[3],
// ternary forms (368 bytes), store order swaps, dummy third local: slot count and store order did not move.
// 2026-12-06 (rung 10, last mile): still 15, ~350 compiles, layout read from every variant. The slot sets are invariant under: a separate `j`/block-scoped counter for the sway loop, do/while/while loops, angle scope, cos/cosf/(float)cos and sin forms, explicit `__asm fld/fistp` on named block or function locals in all 24 declaration orders and with shared/separate floats and ints, 12 FloatToInt bodies, RandFixed/Rand14 helpers and named rand ints. Probes: with the sway loop compiled FIRST the rand temp joins the second fistp int and u/v land at -4/-0xc as in the original (so the original ranks the sway-loop variables above the flake-loop ones); reusing function-scope u for the cos value gives the original {u, cos} slot (19 bytes, other slots off). Not kept: no readable form reaches the original order cos, int1, i.
// 2026-12-06 (rung 1 pass): 6 more compiles, named cos/sin floats and named fistp ints in the sway loop (both, one, split), a pre-store of sway[1][i]: 15 -> 15 or worse (22-84); slot layout unchanged.
// 2026-12-08 (rung 10, ~110 /FAs probe compiles): still 15. Slot sets (ours {i,u,angle} {rand,int1} {v,cos,sin} {int2}, orig {u,cos} {int1} {v,i,angle,sin} {rand,int2}) are invariant under copies/self-assignments (dropped before packing), decl order/scope of u/v/angle/j, loop1 do/while/while/`SnowFlake* p = &flakes[i]`, sway loop in a forceinline helper, block-scoped or function-scope asm ints (h1), a later dead address-taken local, cos/sin split into blocks or a comma, RTM compiler. Only real memory refs move it (extra v stores, named int r). Closest: function-scope `float a` reused for u and the cos value gives the original {u,cos} slot at -4 (17); also reusing `b` for v and angle gives the original {v,i,angle,sin} set (19) but the rand temp still pairs with int1 and int1/that set swap places. A greedy packer (refs desc, most recent free slot) fits ours and 4 probes but no ref/tie order gives the original.
// 2026-12-08 (iteration 73 pass, 11 compiles): per-iteration int* locals at the sway loop top (both, cos-only, sin-only), named ci/si ints, float c/s temps (named, split, double cos/sin), do/while sway counter, named rand ints in the flake loop (one r, r0..r3, with p=&flakes[i]): all 15 (or worse 20-79); slot sets unchanged.
// 2026-12-09 (slot-packing pass, ~40 compiles): named int c for the cos store, v-before-u, function-scope ci/u,v/angle/i, separate j counter, brace blocks around loops/uv/sin store, named c/s floats (368, 79), double angle (26), static SwayEntry helper (17), int* sx/sz (105), a/b float reuse (19-24), else-forms and store reorders of u/v (21-171): none under 15. Slot sets unchanged. Slot-order reading: orig allocates cos value to the u slot (-4) before i/angle, i.e. the cos temp ranks above i; ours ranks i/angle above it, and rand pairs with int1 instead of int2. slotmap.py --lines is empty here (ebp frame); the build/slotmap/*.asm listing was used.
// 2026-12-09 (iteration 115, rung 1b): double cos/sin accumulated form (double angle, c *= scale; c *= kMaxFixed, same for sin): 26 differing (worse than 15), slot sets unchanged; call fence/volatile/inline-budget levers do not apply (all 15 bytes are frame-slot numbers, no instruction differs).
// 2026-12-13 (iteration 123, rung 3b, ~41 compiles): still 15 (size 372 exact), slot sets unchanged. New: named c/s floats or doubles (a,k,z: 15/80/15), sc/ss hoisted scale locals (82/95), (float)i, kTwoPiOver1024*i, const angle, ++i, 1024>i, do/while and while counters, separate k counter, function-scope angle/u/v/i in 5 orders, u/v decl interleaved (35/168), ternary u/v (163), cached count/flakes ptr (15/245), fall split (157), speed/phase *65536 and named sp, operand-order swaps of the sway and fall products: 15 or worse. Kept source unchanged.
// 2026-12-13 (iteration 142, rung 3b, ~46 compiles): still 15 (size 372 exact), slot sets unchanged. New: lever s (extra initialised int/float/two ints: no effect, no x87 order hunk here), lever t float accumulated c/s (`c *= ..`, one or both, reused angle: 15/17), lever o split-arm u/v and else-zero arms (163), int home via separate fild counter k (15), pointer-walk/q-alias/descending sway loops (85-107), (double)i angle (16), double-evaluated angle (60), int c/s named results (15), dead angle store (15), swapped u/v stores (21), cos-first/sin-first named floats (15/77): 15 or worse. Source unchanged.
// SYMBOL: ?InitParticles@SnowFall@@QAEXXZ
// Evidence: ev_800dc7eb32cefe8ec2cfa162ec766301b81de8754818d99bd94b0ab089235d9d.
// 2026-12-22 (iteration 297, 3 compiles): 1-3 redundant parenthesis pairs around the fall product (the period-4 paren count tie
// of StageGrid::Build, src/unk_40c790.cpp): 15 each, slot sets unchanged; the frame packing does not follow that count.
void SnowFall::InitParticles()
{
    for (int i = 0; i < count; i++) {
        flakes[i].x = (int)((rand() & 0x3fff) * kFixedScale);
        flakes[i].y = (int)((rand() & 0x3fff) * kFixedScale);
        flakes[i].z = (int)((rand() & 0x3fff) * kFixedScale);
        flakes[i].fall = (rand() & 0x3fff) * kInv16384 * kOnePointFive + kZeroPointSeven;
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
        sway[0][i] = FloatToInt(cos(angle) * (kPointTwo / box.x) * kMaxFixed);
        sway[1][i] = FloatToInt(sin(angle) * (kPointTwo / box.z) * kMaxFixed);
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
