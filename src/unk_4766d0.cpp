// WindowRain (0x4766d0-0x47736f, vtable 0x4e206c). Map: analysis/range-4741a0.md section 2.6.
#include "nullstr.h"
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
// 2026-12-08 (steering cleanup): volatile color cursor removed (plain DWORD*): 924/924, 185 diff -> 934/924, 338 diff; the volatile store bought 10 bytes of size and 153 diff bytes, restore if the rest ever matches.
// 2026-12-08 (cleanup pass 2, 5 compiles): color declared first / before normal, color as `vx[k].color` with an int k: 934-933 bytes, 342-351 diff, no gain over the plain pointer (338).
// 2026-11-11: counts, owner and array pointers through this->mesh (no volatile reloads) and the tail stores in the
// original order (unk70[2] and viewCount right after the unk60 block): 357 -> 344 bytes differ; the head now matches
// up to the quad loop, whose FPU/store interleaving is the remaining difference.
// 2026-11-18: double u0/v0 -> raw 95->146; double u1/v1 -> 161; u1/v1 swapped or u0 copy -> 95 (no gain); *v before *u -> 127. No stack-held-scale form applies here.
// 2026-12-05 (rung 10): 187 -> 185 bytes (32 -> 31 insns): cursor increments in the order color, normal, u, v, u2, v2 (the original's last add group, SnowFall's order); the increment order is a strong lever (other orders 512-655). Evidence: 1.00 loop byte-identical (pure shape). u1/v1 declared at the loop top (before vertex 0) gives the original's x87 sequence EXACTLY (fst u1 / fstp v1 spills before vertex 0's u/v), but every integer-store order tried with it scores worse (best 314, ~200-variant climbs, volatile or not). Indexed `vx[k].f` + `k++` per vertex makes the six IVs itself (lea order = reverse first use; colour first gives the original lea order) but hoists adds two-three vertices ahead (disp -0x58/-0x84, 921-947 bytes); SetN helper on the normal, per-store increments (SnowFall form), FillRainVerts forceinline helper (neutral), u1/v1 inline/at other positions: no gain. ebp=0 CSE ends at vertex 2's u copy: in the source, n2 precedes u2 and U2/V2 follow it.
// 2026-12-06 (rung 10, CullSphere/inline-member lever): not applicable as such: the ctor never touches 0xb8..0xcc (the base ctor call sets it; Init's bounds/flags copy is already exact). Inline EffectVertex member setters (SetFlat with three body orders) on `vx[k++]`, `vx++` and `vx[i * 4 + n]`: 807-1093 bytes, 735+ differ (VC6 keeps one vertex pointer; only per-field cursors give the original's six IVs). Hill climb over per-cursor increment positions inside each vertex plus the u1/v1 declaration positions (40 rounds x 8): 185 -> 178 only with scattered increments and z/y/x normal orders; not kept (no structure, worse to read).
// 2026-12-09 (rung 2, ~100 compiles, insdiff --norm 79 +/- lines before and after): the 10-byte gap is encoding only (243 vs 242 insns): the original keeps the zero in ebp longer, so vertex 1-2 zero stores are `mov [x],ebp` where ours are `mov [x],0` imm32. EH map and call sequence fine (base ctor is the same call). Random per-field increment positions (inline after each store vs grouped) and shuffled statement orders per vertex, u1/v1 at loop top or before vertex 1 (~100 scripted variants): best 93-96, none below 79.
// 2026-12-13 (iteration 123, rung 3b, ~40 compiles): chained u2/v2 zero stores, u1/v1 expression forms (commuted, double accumulate, readback, no u1 temp = 344 bytes / 77 insdiff lines, no v1 temp = 906 bytes / 91), i&12>>2, DWORD zero stores, for/while loop shapes (464-620 bytes, worse), vertex-0 colour store moved later (351 / 81): none beats 338 bytes / 79 lines. Still the ebp zero lifetime and vertex-0 colour store position; left unchanged.
// 2026-12-13 (iteration 143, rung 3b, ~6 compiles): hoisted `float zero = 0.0f` local for all zero stores: VC6 folds it back (934 bytes, 338 diff, 81 insdiff lines, no gain); still the ebp zero lifetime; left unchanged.
// 2026-12-14 (iteration 152, rung 3b, ~14 compiles): separate for(j) loop var without guard (186 insdiff lines), u0/v0 computed after vertex-0 zero stores or after its colour store (165), %4 for &3 (83), i++ before while test, chained normal zeros, colour store moved after normal[2]: none below 79 lines / 338 bytes; unchanged.
// 2026-12-14 (iteration 160, rung 3b, ~36 compiles): u1/v1 as accumulated sums (`v1 = v0; v1 += c; u1 = u0; u1 += c`, v first): 934 -> 927 bytes (+3 vs original), 338 -> 359 differing bytes, insdiff 79 -> 75 lines (kept, natural). Other forms: u1-only 933/73 lines, v1-only 933/69 lines (353 bytes), both u first 928/77, u0/v0 accumulated 928/103, u1/v1 at loop top or split 931-937/80-96, (float)(i%4) 944, count for dropCount in tail 929/133, int* colour, != loop test, u0/v0 operand commute, tail store reorders: no gain. Still the ebp zero lifetime and vertex 1-3 store interleave.
// 2026-12-14 merge review: NOT kept: `float v1 = v0; v1 += 0.0624f;` (and u1) is an accumulator spelling that only reschedules (steering, lever c); differing bytes also rose 338 -> 359. Code unchanged.
// 2026-12-17 (iteration 258, ~4 compiles, no source change): the CarRain finding (reference-helper stores rank before direct
// member stores) does not reach this loop: the head is already exact. Uniform per-vertex order normal, u2, v2, colour, u, v with
// u1/v1 after vertex 0: 911 bytes / 334 differing / insdiff 125 lines (vs 934 / 338 / 126; under size now, not kept); u1/v1 at
// the loop top or after vertex 0's u2/v2: 919 / 363 / 135. The residue stays the ebp zero lifetime and the vertex-0 colour store,
// which the original issues after vertex 1's normal / u2 / v2 (an x87-latency fill, not a source-order effect).
// 2026-12-18 (iteration 264, ~4 compiles, no source change): the CarRain helper lever on the vertex loop, uniform per-vertex
// order: forceinline SetFlat(normal, u2, v2) + direct colour/u/v with u1/v1 at the loop top: 919 bytes / 363 differing (x87 the
// original's, but the colour stores go early, ebp zero shorter); colour inside the helper too: 919 / 360; that with u1/v1 after
// vertex 0: 911 / 333 / 77 lines (under size: ebp keeps the zero longer than the original; x87 not the original's). Pointer-parameter
// helper stores do not rank ahead of the cursor stores the way CarRain's reference-parameter member stores do. Unchanged (934 / 338).
// 2026-12-18 (iteration 270, ~8 compiles, no source change): the CarRain register-ranking lever (tied cursors ranked by first
// in-loop increment) does not apply: all six cursors already get the original's registers (esi/edi are free here, ebp holds temps); the
// residue is the scheduling / ebp zero lifetime. Uniform per-vertex orders with u1/v1 at the loop top or after vertex 0 (raw
// insdiff -/+ lines vs 83 now): NPCUV top 919 B / 363 / 98, NPCUV after v0 911 / 334 / 79 (iteration 258's under-size form),
// NPUVC top 921 / 363 / 80, NPUVC after v0 915 / 351 / 87; vertex 2 as N-U-V-C-P / N-C-U-V-P (zero temp ending at vertex 2's
// normal, as the original) with vertex 3 uniform or C-U-V-N-P: 919-922 B / 353-358 / 85-93. Unchanged (934 / 338).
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
        DWORD* color = &vx[0].color;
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
// Indexed `RainSpot* s = &spots[j]` + `const Vec3& v = md->vertices[j]` and `Vec3* w = &s->world` build the
// induction pair;
// right/up go through the SetVec forceinline helper; keep the angleA, angleB, right, up store order.
// History: analysis/history/unk_4766d0.md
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
            const char* name = obj->name ? obj->name : NullStr::Get();
            if (_stricmp(name, "rain_window") == 0) {
                break;
            }
        }
        ++i;
    }
    int a = obj->posX;
    int c = obj->posZ;
    memcpy(matrix, obj->matrix, sizeof(matrix));
    int b = obj->posY;
    posY = b;
    posX = a;
    posZ = c;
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
