// CarRain (0x46d830-0x46e84f, vtable 0x4e1f3c). Map: analysis/range-46d830.md section 3.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "tex_scroller.h"
#include "window_rain.h"
#include "car_rain.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "float_to_int.h"

// The size step (0x4e1f60, 0.055 / 1024) lies behind the vtable, among the literals: no named constant.
static const float kDropPeriod = 0.25f;       // 0x4e1f38: seconds a drop takes to run its course

// dst += o with the operands added in the original's order (o first).
// fakematch: 2026-12-25 (iteration 361, untagged until now): AddRev and AddRevX are Vec3::operator+= with other operand orders; with += in place of either 2 bytes of Render differ.
inline void AddRev(Vec3* dst, const Vec3& o)
{
    dst->x = o.x + dst->x;
    dst->y = o.y + dst->y;
    dst->z = o.z + dst->z;
}

// AddRev with the operands of the x add the other way round, dst first.
static inline void AddRevX(Vec3* d, const Vec3& o)
{
    float a = o.x;
    d->x = d->x + a;
    d->y = o.y + d->y;
    d->z = o.z + d->z;
}

// Resets a rain mesh's saved transform and position (hood and trunk, in the constructor). Both matrices are reset
// before both positions: the stores go through references, so those at equal offsets get alias edges
// (savedTrunk -> savedHood -> trunkPos -> hoodPos), which gives the original's scheduler order.
static inline void SetZero(Vec3& p)
{
    p.x = p.y = p.z = 0.0f;
}
// One vertex of a drop's quad. The loop writes through `v`, one vertex pointer; the field references are what give
// the original's six per-field induction pointers (member stores through `v` or a SceneVertex& parameter keep one
// pointer: 1201 bytes).
static inline void SetDropVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
                                        float tv)
{
    color = 0xffffffff;
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the pointer; normal.x = 0 and so on give 12 differing bytes in the constructor.
    float* n = &normal.x;
    n[0] = 0; n[1] = 0; n[2] = 0;
    u = tu;
    v = tv;
    u2 = 0;
    v2 = 0;
}

// FUNCTION: RALLYTROPHY 0x46d830
// Exact: see SetZero above; the vertex loop is described at SetDropVertex.
// History: analysis/history/car_rain.md
CarRain::CarRain(int count)
{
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
    savedTrunk.SetIdentity();
    savedHood.SetIdentity();
    SetZero(trunkPos);
    SetZero(hoodPos);
    drops = new CarDrop[count];
    MeshChunk* m = new MeshChunk;
    mesh = m;
    m->material = 0;
    m->vertices = new SceneVertex[count * 4];
    m->indices = new WORD[count * 6];
    mesh->lightState = 0;
    mesh->triangleCount = (WORD)(dropCount * 2);
    mesh->vertexCount = (WORD)(dropCount * 4);
    mesh->transformOwner = 0;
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
    SceneVertex* v = mesh->vertices;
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
    lightMask = 0;
}

// FUNCTION: RALLYTROPHY 0x46dc50
// SYMBOL: ??_GCarRain@@UAEPAXI@Z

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
    drop->size = (float)(rand() & 0x3ff) * 0.055f / 1024.0f + 0.015f;
    int r = rand() % totalCount;
    if (r < bodyCount) {
        drop->pos = bodyVerts[r];
        drop->matrix = &liveBody;
    } else if (r < hoodCount + bodyCount) {
        drop->pos = hoodVerts[r - bodyCount];
        drop->matrix = &liveHood;
    } else {
        drop->pos = trunkVerts[r - hoodCount - bodyCount];
        drop->matrix = &liveTrunk;
    }
}

// FUNCTION: RALLYTROPHY 0x46dd80
// Takes the vertices of the meshes rain_body, rain_hood and rain_trunk as the places where drops can sit, and spreads the drops evenly over
// the phases of their course.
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
            const char* name = obj->name.c_str();
            if (stricmp(name, "rain_body") == 0) {
                body = obj->meshes.At(0);
                memcpy(&savedBody, &obj->local, sizeof(savedBody));
                bodyPos = obj->position;
            }
            if (stricmp(name, "rain_hood") == 0) {
                hood = obj->meshes.At(0);
                memcpy(&savedHood, &obj->local, sizeof(savedHood));
                hoodPos = obj->position;
            }
            if (stricmp(name, "rain_trunk") == 0) {
                trunk = obj->meshes.At(0);
                memcpy(&savedTrunk, &obj->local, sizeof(savedTrunk));
                trunkPos = obj->position;
            }
        }
        i++;
    }
    int n = body->vertexCount;
    bodyCount = n;
    bodyVerts = new Vec3[n];
    memcpy(bodyVerts, body->vertices, body->vertexCount * sizeof(Vec3));
    if (trunk != 0) {
        n = trunk->vertexCount;
        trunkCount = n;
        trunkVerts = new Vec3[n];
        memcpy(trunkVerts, trunk->vertices, trunk->vertexCount * sizeof(Vec3));
    }
    if (hood != 0) {
        n = hood->vertexCount;
        hoodCount = n;
        hoodVerts = new Vec3[n];
        memcpy(hoodVerts, hood->vertices, hood->vertexCount * sizeof(Vec3));
    }
    totalCount = bodyCount + trunkCount;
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


// FUNCTION: RALLYTROPHY 0x46e1a0
// Sets the three parts that carry drops, and the bounds: those of the body, 10 % larger.
// Bounds struct copied by an inline member-wise operator= (SceneBounds style), then scaled by the inline
// Vec3::operator*=(float).
// Copy first, then scale the radius: VC6 treats the stores as unaliased and schedules the radius scale ahead of
// the copy.
// History: analysis/history/car_rain.md
void CarRain::SetBounds(CarBodyObject* body, CarBodyObject* trunk, CarBodyObject* hood)
{
    ownBounds = body->bounds;
    ownBounds.radius *= 1.1f;
    bodyObject = body;
    trunkObject = trunk;
    hoodObject = hood;
    ownBounds.min *= 1.1f;
    ownBounds.max *= 1.1f;
}


// FUNCTION: RALLYTROPHY 0x46e2d0
// Moves every drop on in its course (dt in seconds); at the end it starts again at another place.
// Use the counted `for (int left = n; left; left--, d++)` loop, not do/while: it fixes the count spill order.
// History: analysis/history/car_rain.md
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
// Draws the drops as upright quads facing the camera; in its course a drop grows from 20 % to full size and fades out.
void CarRain::Render(RenderDevice* device, Camera* camera)
{
    if (texture == 0) {
        return;
    }
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference is read once; bodyObject->world itself gives 43 differing bytes.
    const SceneTransform& bodyWorld = bodyObject->world;
    liveBody = bodyWorld;
    CarBodyObject* hood = hoodObject;
    if (hood != 0) {
        liveHood = hood->world;
    } else {
        liveHood = savedHood;
        liveHood.position = hoodPos;
        liveHood.Multiply(&liveBody);
    }
    if (trunkObject != 0) {
        liveTrunk = trunkObject->world;
    } else {
        // The original builds the trunk matrix in the hood's matrix here (copy and paste slip).
        liveHood = savedTrunk;
        liveHood.position = trunkPos;
        liveHood.Multiply(&liveBody);
    }
    mesh->material = texture;
    Vec3 right = camera->Right();
    Vec3 up = camera->Up();
    SceneVertex* v = mesh->vertices;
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
        v->position = pos;
        AddRev(&v->position, up * s);
        v->position -= right * h;
        v->color = color.value;
        v++;
        v->position = pos;
        AddRevX(&v->position, up * s);
        AddRev(&v->position, right * h);
        v->color = color.value;
        v++;
        v->position = pos;
        AddRev(&v->position, right * h);
        v->color = color.value;
        v++;
        v->position = pos;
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

// FUNCTION: RALLYTROPHY 0x46e840
// SYMBOL: _$E27
