// CarRain (0x46d830-0x46e84f, vtable 0x4e1f3c). Map: analysis/range-46d830.md section 3.
#include "nullstr.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_476490.h"
#include "unk_4766d0.h"
#include "unk_46d830.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

static const float kDropSizeStep = 5.3710937e-5f; // 0x4e1f60 (0x386147ae): 0.055 / 1024
static const float kDropPeriod = 0.25f;       // 0x4e1f38: seconds a drop takes to run its course

// dst += o with the operands added in the original's order (o first).
inline void AddRev(Vec3* dst, const Vec3& o)
{
    dst->x = o.x + dst->x;
    dst->y = o.y + dst->y;
    dst->z = o.z + dst->z;
}

// AddRev with the x add built from two separate float temps (flips VC6's fadd operand order for x).
static __forceinline void AddRevX(Vec3* d, const Vec3& o)
{
    float a = o.x;
    float b = d->x;
    d->x = b + a;
    d->y = o.y + d->y;
    d->z = o.z + d->z;
}

// Copies a Vec3 through integer registers.
inline void CopyBits(Vec3* dst, const Vec3& src)
{
    int* d = (int*)dst;
    d[0] = *(const int*)&src.x;
    d[1] = *(const int*)&src.y;
    d[2] = *(const int*)&src.z;
}

// Resets one rain mesh's saved transform to identity and its translation to zero (hood and trunk in the constructor).
// 2026-12-17 (iteration 258): through this reference helper VC6 schedules the identity stores as in the original (m[0]
// first among the 1.0 stores, then m[2], m[1], m[3], m[7], m[6], m[4], ...) and keeps the vptr store first; the direct
// member call `savedTrunk.SetIdentity()` emits the chain order instead (406 differing bytes).
// 2026-12-22 (iteration 309): ResetPart(matrix, position) became the two SetIdentity member calls and SetZero below. Both
// matrices are reset before both positions: the stores go through references, so those at equal offsets get alias edges
// (savedTrunk -> savedHood -> trunkPos -> hoodPos), which gives the original's scheduler order. Previous lines: commit ce65cf7e.
static __forceinline void SetZero(Vec3& p)
{
    p.x = p.y = p.z = 0.0f;
}
// 2026-12-22 (iteration 308): one vertex of a drop's quad. The loop writes through `v`, one vertex pointer; the field
// references are what give the original's six per-field induction pointers (member stores through `v` or an
// EffectVertex& parameter keep one pointer: 1201 bytes).
static __forceinline void SetDropVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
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

// FUNCTION: RALLYTROPHY 0x46d830
// 2026-12-22 (iteration 309): exact (39 -> 0), see SetZero above; the vertex loop is described at SetDropVertex. Previous lines: commit ce65cf7e.
// History: analysis/history/unk_46d830.md
CarRain::CarRain(int count)
{
#if 0 // 2026-12-17 (iteration 258): the identity / zero stores are ResetPart (SceneTransform::SetIdentity) below. Old text:
    savedTrunk.m[5] = savedTrunk.m[10] = savedTrunk.m[15] = savedTrunk.m[0] = 1.0f;
    savedTrunk.m[1] = savedTrunk.m[2] = 0.0f;
    savedHood.m[5] = savedHood.m[10] = savedHood.m[15] = savedHood.m[0] = 1.0f;
    savedHood.m[1] = savedHood.m[2] = 0.0f;
    savedTrunk.m[4] = savedTrunk.m[6] = savedTrunk.m[7] = savedTrunk.m[3] = 0.0f;
    savedTrunk.m[8] = savedTrunk.m[9] = savedTrunk.m[11] = 0.0f;
    savedTrunk.m[12] = savedTrunk.m[13] = savedTrunk.m[14] = 0.0f;
    trunkPos.x = trunkPos.y = trunkPos.z = 0.0f;
#endif
    texture = 0;
    mesh = 0;
    drops = 0;
    bodyVerts = 0;
    hoodVerts = 0;
    trunkVerts = 0;
    bodyObject = 0;
    trunkObject = 0;
    hoodObject = 0;
    bodyCount = 0;
    hoodCount = 0;
    trunkCount = 0;
    dropCount = count;
#if 0 // 2026-12-17 (iteration 258): ResetPart below. Old text:
    savedHood.m[4] = savedHood.m[6] = savedHood.m[7] = savedHood.m[3] = 0.0f;
    savedHood.m[8] = savedHood.m[9] = savedHood.m[11] = 0.0f;
    savedHood.m[12] = savedHood.m[13] = savedHood.m[14] = 0.0f;
    hoodPos.x = hoodPos.y = hoodPos.z = 0.0f;
#endif
    savedTrunk.SetIdentity();
    savedHood.SetIdentity();
    SetZero(trunkPos);
    SetZero(hoodPos);
    drops = new CarDrop[count];
    DynamicMesh* m = new DynamicMesh;
    mesh = m;
    m->material = 0;
    m->vertices = new EffectVertex[count * 4];
    m->indices = new WORD[count * 6];
    mesh->lightMask = 0;
    mesh->triangleCount = (WORD)(dropCount * 2);
    mesh->vertexCount = (WORD)(dropCount * 4);
    mesh->owner = 0;
    WORD* ix = mesh->indices;
    int i;
    for (i = 0; i < count; i++) {
        int v = i << 2;
        *ix++ = v;
        *ix++ = v + 1;
        *ix++ = v + 2;
        *ix++ = v;
        *ix++ = v + 2;
        *ix++ = v + 3;
    }
    EffectVertex* v = mesh->vertices;
    for (i = 0; i < count; i++) {
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .25f, .5f);
        v++;
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .5f, .5f);
        v++;
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .5f, 1.0f);
        v++;
        SetDropVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, .25f, 1.0f);
        v++;
    }
    id = 0; // 2026-12-15 (iteration 237): SceneNode::id (was unk8)
}

// FUNCTION: RALLYTROPHY 0x46dc50
// SYMBOL: ??_GCarRain@@UAEPAXI@Z
typedef void Generated_46dc50();

// FUNCTION: RALLYTROPHY 0x46dc70
CarRain::~CarRain()
{
    if (mesh != 0) {
        delete mesh;
    }
    delete[] drops;
    delete[] bodyVerts;
    delete[] hoodVerts;
    delete[] trunkVerts;
}


// Picks a new size and a random rain mesh vertex for a drop (inlined into Init and Update).
inline void CarRain::Respawn(CarDrop* drop)
{
    drop->size = (float)(rand() & 0x3ff) * kDropSizeStep + 0.015f;
    int r = rand() % totalCount;
    if (r < bodyCount) {
        CopyBits(&drop->pos, bodyVerts[r]);
        drop->matrix = &liveBody;
    } else if (r < hoodCount + bodyCount) {
        CopyBits(&drop->pos, hoodVerts[r - bodyCount]);
        drop->matrix = &liveHood;
    } else {
        CopyBits(&drop->pos, trunkVerts[r - hoodCount - bodyCount]);
        drop->matrix = &liveTrunk;
    }
}

// FUNCTION: RALLYTROPHY 0x46dd80
// totalCount is accumulated in the member itself (three += statements); a single sum expression
// loads and adds the counts in a different order.
void CarRain::Init(RainScene* scene)
{
    int z = 0;
    MeshNode* body = (MeshNode*)z;
    MeshNode* trunk = (MeshNode*)z;
    MeshNode* hood = (MeshNode*)z;
    int i = z;
    for (;;) {
        if (i >= (int)scene->objects.size()) {
            break;
        }
        ModelObject* obj = scene->objects[i];
        if (obj->type == 1) {
            const char* name = NullStr::Get();
            if (obj->name.ptr != 0) {
                name = obj->name.ptr;
            }
            if (_stricmp(name, "rain_body") == 0) {
                body = obj->meshes.At(0);
                memcpy(&savedBody, &obj->local, sizeof(savedBody));
                {
                    int* dst = (int*)&bodyPos;
                    dst[0] = *(int*)&obj->position.x;
                    dst[1] = *(int*)&obj->position.y;
                    dst[2] = *(int*)&obj->position.z;
                }
            }
            if (_stricmp(name, "rain_hood") == 0) {
                hood = obj->meshes.At(0);
                memcpy(&savedHood, &obj->local, sizeof(savedHood));
                {
                    int* dst = (int*)&hoodPos;
                    dst[0] = *(int*)&obj->position.x;
                    dst[1] = *(int*)&obj->position.y;
                    dst[2] = *(int*)&obj->position.z;
                }
            }
            if (_stricmp(name, "rain_trunk") == 0) {
                trunk = obj->meshes.At(0);
                memcpy(&savedTrunk, &obj->local, sizeof(savedTrunk));
                {
                    int* dst = (int*)&trunkPos;
                    dst[0] = *(int*)&obj->position.x;
                    dst[1] = *(int*)&obj->position.y;
                    dst[2] = *(int*)&obj->position.z;
                }
            }
        }
        i++;
    }
    int n = body->extraCount;
    bodyCount = n;
    bodyVerts = new Vec3[n];
    memcpy(bodyVerts, body->extra, body->extraCount * sizeof(Vec3));
    if (trunk != 0) {
        n = trunk->extraCount;
        trunkCount = n;
        trunkVerts = new Vec3[n];
        memcpy(trunkVerts, trunk->extra, trunk->extraCount * sizeof(Vec3));
    }
    if (hood != 0) {
        n = hood->extraCount;
        hoodCount = n;
        hoodVerts = new Vec3[n];
        memcpy(hoodVerts, hood->extra, hood->extraCount * sizeof(Vec3));
    }
    totalCount = bodyCount;
    totalCount += trunkCount;
    totalCount += hoodCount;
    int count;
    i = 0;
    count = dropCount;
    if (count > 0) {
        for (; i < count; i++) {
            CarDrop* d = drops + i;
            d->phase = (float)i / (float)count;
            Respawn(d);
        }
    }
}


// 2026-12-15 (iteration 237): SceneNode::boundsA (was CarRain::bounds, CarBounds: min / max / radius are a / b / d); the box is scaled by
// ScaleBox (CarPoint::operator*= of the old view).

// original: FUN_0046e1a0
// FUNCTION: RALLYTROPHY 0x46e1a0
// Bounds struct copied by an inline member-wise operator= (SceneBounds style), then scaled by an inline
// CarPoint::operator*=(float).
// Copy first, then scale the radius: VC6 treats the stores as unaliased and schedules the radius scale ahead of
// the copy.
// History: analysis/history/unk_46d830.md
void CarRain::SetBounds(CarBodyObject* body, CarBodyObject* trunk, CarBodyObject* hood)
{
    boundsA = body->bounds;
    boundsA.d *= 1.1f;
    bodyObject = body;
    trunkObject = trunk;
    hoodObject = hood;
    // 2026-12-24 (iteration 337): Vec3::operator*= (ScaleBox is gone). Previous lines: commit f36ec135.
    boundsA.a *= 1.1f;
    boundsA.b *= 1.1f;
}


// original: FUN_0046e2d0
// FUNCTION: RALLYTROPHY 0x46e2d0
// Use the counted `for (int left = n; left; left--, d++)` loop, not do/while: it fixes the count spill order.
// History: analysis/history/unk_46d830.md
void CarRain::Update(float dt)
{
    float step = dt / kDropPeriod;
    int n = dropCount;
    if (n > 0) {
        CarDrop* d = drops;
        for (int left = n; left; left--, d++) {
            float phase;
            d->phase = (phase = step + d->phase);
            if (!(phase < 1.0f)) {
                d->phase = phase - (float)floor(phase);
                Respawn(d);
            }
        }
    }
}

// Transforms *point by *matrix (row vectors, translation in row 3) into *result: the original's
// hand-written x87 block (also used by the sound module); pointer locals are reloaded into registers.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define CAR_TRANSFORM_POINT() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, result \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+48] \
    __asm fxch st(1) \
    __asm fadd dword ptr [edx+52] \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+56] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

// FUNCTION: RALLYTROPHY 0x46e430
// 2026-12-20 (iteration 282, 6 compiles): the hood matrix's translation row is named once (`Vec3& hoodTranslation = liveHood.Row(3)`,
// SceneTransform::Row) and written in both fallback arms (exact). `CopyBits(&liveHood.Row(3), ...)` or `liveHood.Row(3) = ...` at both
// sites flips the x add of the first and third vertex's AddRev (`fld [esi]; fadd [eax]`, 4 bytes; one Row expansion per site, iteration 281).
// The count of Row expansions decides it (not parity alone): casts + CameraAxes exact; Row at both sites off; casts + camera->Right() /
// Up() off; hoodTranslation + camera->Right() / Up() exact (kept: no casts left in the function).
void CarRain::Render(RenderDevice* device, Camera* camera)
{
    if (texture == 0) {
        return;
    }
    const SceneTransform& bodyWorld = bodyObject->world; // 2026-12-17 (iteration 258): CarMatrix is SceneTransform
    SceneTransform* body = &liveBody;
    memcpy(body, &bodyWorld, sizeof(liveBody));
    Vec3& hoodTranslation = liveHood.Row(3);
    // 2026-12-24 (iteration 340): plain read, the volatile cast had no effect. Previous line: commit 2e8ec187.
    CarBodyObject* hood = hoodObject;
    if (hood != 0) {
        memcpy(&liveHood, &hood->world, sizeof(liveHood));
    } else {
        memcpy(&liveHood, &savedHood, sizeof(liveHood));
#if 0 // 2026-12-20 (iteration 282): the translation row through SceneTransform::Row. Old line (f3876b9):
        CopyBits((Vec3*)&liveHood.m[12], hoodPos);
#endif
        CopyBits(&hoodTranslation, hoodPos);
        liveHood.Multiply(body);
    }
    if (trunkObject != 0) {
        memcpy(&liveTrunk, &trunkObject->world, sizeof(liveTrunk));
    } else {
        // The original builds the trunk matrix in the hood's matrix here (copy and paste slip).
        memcpy(&liveHood, &savedTrunk, sizeof(liveHood));
#if 0 // 2026-12-20 (iteration 282): as above. Old line (f3876b9):
        CopyBits((Vec3*)&liveHood.m[12], trunkPos);
#endif
        CopyBits(&hoodTranslation, trunkPos);
        liveHood.Multiply(&liveBody);
    }
    mesh->material = texture;
    // 2026-12-15 (iteration 236): interim view: the axes as direct Vec3 members of the camera (CameraAxes, include/view_object.h: with
    // camera->Right() / Up() 4 bytes differ); was `camera->right` / `camera->up` of the retired Camera field view.
#if 0 // 2026-12-20 (iteration 282): the camera's own row accessors (Camera::Right / Up through SceneTransform::Row): exact together with
// hoodTranslation (with the two `(Vec3*)&liveHood.m[12]` casts they flip the same AddRev x adds, 4 bytes). Old lines (f3876b9):
    Vec3 right = ((CameraAxes*)camera)->right;
    Vec3 up = ((CameraAxes*)camera)->up;
#endif
    Vec3 right = camera->Right();
    Vec3 up = camera->Up();
    EffectVertex* v = mesh->vertices;
    Color color;
    color.value = 0xffffffff;
    int i;
    for (i = 0; i < dropCount; i++) {
        CarDrop* d = &drops[i];
        float s = (d->phase * 0.8f + 0.2f) * d->size;
        float h = s * 0.5f;
        color.a = (BYTE)FloatToInt((1.0f - d->phase) * 255.0f);
        Vec3 pos;
        const SceneTransform* matrix = d->matrix;
        const Vec3* point = &d->pos;
        Vec3* result = &pos;
        CAR_TRANSFORM_POINT();
        CopyBits(&v->position, pos);
        AddRev(&v->position, up * s);
        v->position -= right * h;
        v->color = color.value;
        v++;
        CopyBits(&v->position, pos);
        AddRevX(&v->position, up * s);
        AddRev(&v->position, right * h);
        v->color = color.value;
        v++;
        CopyBits(&v->position, pos);
        AddRev(&v->position, right * h);
        v->color = color.value;
        v++;
        CopyBits(&v->position, pos);
        v->position -= right * h;
        v->color = color.value;
        v++;
    }
    device->ResetWorldMatrix(1);
    device->DrawMesh(mesh, 1);
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x46e820
// SYMBOL: _$E28
typedef void Generated_46e820();

// FUNCTION: RALLYTROPHY 0x46e840
// SYMBOL: _$E27
typedef void Generated_46e840();
