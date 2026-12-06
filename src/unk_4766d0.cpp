// WindowRain (0x4766d0-0x47736f, vtable 0x4e206c). Map: analysis/range-4741a0.md section 2.6.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_476490.h"
#include "unk_479170.h"
#include "unk_4766d0.h"
#include <math.h>
#include <stdlib.h>

extern float DAT_004e1348;
extern "C" void fun_004c1404();
extern "C" void fun_004c1998();

// NONMATCHING: RALLYTROPHY 0x4766d0
// 916 vs 924 bytes / 369 differing bytes. Continuous field streams, a guarded do/while, and delayed UV offsets
// approach the target quad layout; FPU/store scheduling still differs.
// Tried 2026-10-30 night: ~25 variants (volatile/plain vertices+color, guard placement, store/zero-reg order, u1/v1 hoist, tail store reorder); only the tail store order helped (49->45); the quad loop interleaves FPU stores across vertices and the 8-byte size gap is unexplained.
// Tried 2026-10-31 re-pass: cursor pointers declared reverse (v2,u2,v,u,normal,color) fixes the lea/register order; vx load hoisted above the guard (45->39); ~14 more variants (plain color, volatile u/v/u2, u1/v1 hoist, u0/v0 swap, for-loop) no better; original defers u/v fstp across vertices with pending 0x2c adds folded into disp (e.g. [edx-0x2c]).
// 2026-11-16: per-vertex store order found by random-permutation hill climb (size now exact 924, 344 -> 187 bytes, 34 -> 32 insns differ).
// Helper sweep: all four vertex-store groups are neutral; a helper for the four sprite-one stores reaches 182 bytes / 32 insns, but full-tail and combined sprite helpers are worse. Not merged (no instruction gain).
// 2026-11-11: counts, owner and array pointers through this->mesh (no volatile reloads) and the tail stores in the
// original order (unk70[2] and viewCount right after the unk60 block): 357 -> 344 bytes differ; the head now matches
// up to the quad loop, whose FPU/store interleaving is the remaining difference.
// 2026-11-18: double u0/v0 -> raw 95->146; double u1/v1 -> 161; u1/v1 swapped or u0 copy -> 95 (no gain); *v before *u -> 127. No stack-held-scale form applies here.
// 2026-12-05 (rung 10): 187 -> 185 bytes (32 -> 31 insns): cursor increments in the order color, normal, u, v, u2, v2 (the original's last add group, SnowFall's order); the increment order is a strong lever (other orders 512-655). Evidence: 1.00 loop byte-identical (pure shape). u1/v1 declared at the loop top (before vertex 0) gives the original's x87 sequence EXACTLY (fst u1 / fstp v1 spills before vertex 0's u/v), but every integer-store order tried with it scores worse (best 314, ~200-variant climbs, volatile or not). Indexed `vx[k].f` + `k++` per vertex makes the six IVs itself (lea order = reverse first use; colour first gives the original lea order) but hoists adds two-three vertices ahead (disp -0x58/-0x84, 921-947 bytes); SetN helper on the normal, per-store increments (SnowFall form), FillRainVerts forceinline helper (neutral), u1/v1 inline/at other positions: no gain. ebp=0 CSE ends at vertex 2's u copy: in the source, n2 precedes u2 and U2/V2 follow it.
// 2026-12-06 (rung 10, CullSphere/inline-member lever): not applicable as such: the ctor never touches 0xb8..0xcc (the base ctor call sets it; Init's bounds/flags copy is already exact). Inline EffectVertex member setters (SetFlat with three body orders) on `vx[k++]`, `vx++` and `vx[i * 4 + n]`: 807-1093 bytes, 735+ differ (VC6 keeps one vertex pointer; only per-field cursors give the original's six IVs). Hill climb over per-cursor increment positions inside each vertex plus the u1/v1 declaration positions (40 rounds x 8): 185 -> 178 only with scattered increments and z/y/x normal orders; not kept (no structure, worse to read).
WindowRain::WindowRain(int count)
{
    drops = 0;
    spots = 0;
    spotCount = 0;
    dropCount = count;
    drops = (RainDrop*)operator new(count * 8);
    DynamicMesh* m = new DynamicMesh;
    m->material = &sprite;
    mesh = m;
    m->vertices = new EffectVertex[count * 4];
    m->indices = new WORD[count * 6];
    mesh->unk24 = 0;
    mesh->triangleCount = (WORD)(dropCount * 2);
    mesh->vertexCount = (WORD)(dropCount * 4);
    mesh->owner = this;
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
    EffectVertex* vx = mesh->vertices;
    i = 0;
    if (count > 0) {
        float* v2 = &vx[0].v2;
        float* u2 = &vx[0].u2;
        float* v = &vx[0].v;
        float* u = &vx[0].u;
        float* normal = &vx[0].normal.x;
        volatile DWORD* color = &vx[0].color;
        do {
            float u0 = (float)(i & 3) * 0.0625f + 0.75f;
            float v0 = (float)((i >> 2) & 3) * 0.0625f + 0.75f;
            normal[0] = 0.0f;
            normal[1] = 0.0f;
            normal[2] = -1.0f;
            *color = 0xffffffff;
            *u2 = 0.0f;
            *v2 = 0.0f;
            *u = u0;
            *v = v0;
            color += 11; normal += 11; u += 11; v += 11; u2 += 11; v2 += 11;
            float u1 = u0 + 0.0624f;
            float v1 = v0 + 0.0624f;
            normal[0] = 0.0f;
            normal[1] = 0.0f;
            normal[2] = -1.0f;
            *color = 0xffffffff;
            *u = u1;
            *v = v0;
            *u2 = 0.0f;
            *v2 = 0.0f;
            color += 11; normal += 11; u += 11; v += 11; u2 += 11; v2 += 11;
            *u = u1;
            normal[0] = 0.0f;
            normal[1] = 0.0f;
            normal[2] = -1.0f;
            *v = v1;
            *color = 0xffffffff;
            *u2 = 0.0f;
            *v2 = 0.0f;
            color += 11; normal += 11; u += 11; v += 11; u2 += 11; v2 += 11;
            *color = 0xffffffff;
            *u = u0;
            *v = v1;
            normal[0] = 0.0f;
            normal[1] = 0.0f;
            normal[2] = -1.0f;
            *u2 = 0.0f;
            *v2 = 0.0f;
            color += 11; normal += 11; u += 11; v += 11; u2 += 11; v2 += 11;
        } while (++i < count);
    }
    sprite.unk60[2] = 1.0f;
    sprite.unk60[0] = 1.0f;
    sprite.unk60[1] = 1.0f;
    sprite.unk60[3] = 1.0f;
    sprite.unk70[2] = 0.0f;
    viewCount = 0;
    sprite.unk98 = 0xd;
    sprite.unk9c = 2;
    sprite.unk18 = 5;
    sprite.unk1c = 6;
    sprite.unk70[0] = 0.0f;
    sprite.unk70[1] = 0.0f;
    sprite.unk70[3] = 0.0f;
    sprite.unk24 = 4;
    unk8 = 0;
}

// FUNCTION: RALLYTROPHY 0x476a70
// SYMBOL: ??_GWindowRain@@UAEPAXI@Z
typedef void Generated_476a70();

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
void WindowRain::vf6(RenderDevice* device, Camera* camera, int unused)
{
    Render(device, camera);
}

// Inlined vector setter: its stores through the Vec3* keep VC6 from regrouping the right/up constants.
static __forceinline void SetVec(Vec3* v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

// FUNCTION: RALLYTROPHY 0x476be0
// Was: NONMATCHING, 955 vs 955 bytes, 31 bytes differ (cursor pointers cz/s/src, double dy steering).
// 955 vs 955 bytes; 72 -> 36 insns differ (cursor/idiom pass 2026-11-01).
// Tried 2026-10-30 night: dy as a local, int copy of the vertex into a Vec3* w = &s->world (gets the ecx=&world.z base, frame size now matches; 127->72 insns); separate angle pointers, store reorders, indexed spots[j] did not add the original second induction pointer (edx=s) or its imm 100.0 stores; bounds-copy register rotation still differs.
// Tried 2026-11-01: cursor float* cz=&s->world.z re-derived in the for-increment (keeps edx=s and ecx separate), dy declared after the right/up constant stores, drops loop as indexed dr=&drops[j]; 72->36 insns, size 955 matches. Left: bounds-copy register rotation (orig starts eax, ours edx; bounds.w/struct copy/vmd/reverse order no help), zero/imm store order in loop, add ecx,0x2c vs lea ecx,[edx+0x10]; volatile barriers on cz stores only reach 34.
// Pass 2026-11-13: for-increment `cz = &(s + 1)->world.z, s++, src++` (8 -> 7 insns differ, 45 -> 41 bytes). ~120 store-order permutations, loop-init placement, `cz += 11`/char* strides (949 bytes), `cz += 0` tried: no better.
// Pass 2026-11-16 (helper lever): inline-helper wrapping of 100.0 stores, 1.0/0.0 stores, vertex copy+zeros, dy placement, loop-init order: all stay 41 bytes / 7 insns; swapping angleA/cz[-3] or hoisting dy is worse (9-25 insns). Left: cmp ebp,edi above src load, 100.0 store order, lea vs add.
// 2026-11-18: `double dyd = cz[-1]-viewPos[0].y;` declared right after cz[1]=1.0f, `float dy = (float)dyd;` after the cz[2]/cz[5]/cz[4] stores (F2/F7): 41 -> 31 bytes, size 955. Failed: `if (n>0)` guard around loop (compiler hoists init anyway), cz += 11 in any order (949, merges s into ecx-0x10), cz = (float*)((int)cz+0x2c), s derived from cz, cz re-derived after s++ (35), 100.0 swap/chain (47), dx as double, ~240 store-order permutations of 100/cz1/cz2/cz5/cz4 + dyd position (none under 31). Left: cmp placement, 100.0 order, cz5/cz2 order, lea vs add.
// 2026-12-03: Update's idioms tried, no gain: do-while with separate `left` counter (931 bytes, 520 differ), `vc` local, `1 < viewCount`/`>= 2`/`!= 1`, dx/dy operand order, `a = b = 100.0f` chains, `cz[6] = cz[3] = 0` chains: all 31 bytes or worse.
// 2026-12-04 (rung 9): EXACT. 1.00 witness: loop byte-identical to 1.01 (pure source-shape problem). Indexed `RainSpot* s = &spots[j]` + `const Vec3& v = md->vertices[j]` let VC6 build the edx/ecx induction pair after the n>0 guard (add ecx,0x2c); `Vec3* w = &s->world` sets the ecx base at +0x10; right/up through the SetVec forceinline helper and the natural copy, angleA, angleB, right, up order fixed the stores (2 of 420 orders exact). Once exact, the int-typed obj/unk18 copies from permute.py became plain assignments.
void WindowRain::Init(RainScene* scene)
{
    int i = 0;
    SceneObject* obj;
    for (;;) {
        if (i >= (int)scene->objects.size()) {
            return;
        }
        obj = scene->objects[i];
        if (obj->type == 1) {
            const char* name = obj->name ? obj->name : "";
            if (_stricmp(name, "rain_window") == 0) {
                break;
            }
        }
        ++i;
    }
    int a = obj->unk14;
    int c = obj->unk1c;
    memcpy(matrix, obj->matrix, sizeof(matrix));
    int b = obj->unk18;
    unk18 = b;
    unk14 = a;
    unk1c = c;
    WindowMeshData* md = obj->source.GetMeshData(0);
    if (md == 0) {
        return;
    }
    int n = md->vertexCount;
    if (n <= 0 || viewCount == 0) {
        return;
    }
    bounds.w[0] = md->bounds.w[0];
    bounds.w[1] = md->bounds.w[1];
    bounds.w[2] = md->bounds.w[2];
    bounds.w[3] = md->bounds.w[3];
    bounds.w[4] = md->bounds.w[4];
    bounds.w[5] = md->bounds.w[5];
    bounds.w[6] = md->bounds.w[6];
    bounds.w[7] = md->bounds.w[7];
    bounds.w[8] = md->bounds.w[8];
    bounds.w[9] = md->bounds.w[9];
    bounds.w[10] = md->bounds.w[10];
    flags = md->flags;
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
        const Vec3& v = md->vertices[j];
        Vec3* w = &s->world;
        w->x = v.x;
        w->y = v.y;
        w->z = v.z;
        s->angleA = 100.0f;
        s->angleB = 100.0f;
        SetVec(&s->right, 1.0f, 0.0f, 0.0f);
        SetVec(&s->up, 0.0f, 1.0f, 0.0f);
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
            bool recycle = age >= DAT_004e1348;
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
    EffectVertex* v = mesh->vertices;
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
typedef void Generated_477340();

// FUNCTION: RALLYTROPHY 0x477360
// SYMBOL: _$E24
typedef void Generated_477360();
