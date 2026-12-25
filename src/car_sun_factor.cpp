// Car::SunFactor (0x45dac0-0x45de8f, stub 0x45de60). Map: analysis/range-459890.md section 3.
// Formerly src/unk_45dac0.cpp.
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "draw_context.h"
#include "model_triangle_cache.h"
#include "mesh_chunk.h"
#include "model_object.h"
#include "triangle_math.h"

// 2026-12-15 (iteration 211): the SunCar view is gone, Car::body is the CarBody (world matrix at +0x60, boxC at +0xb8).
#if 0
// The Car as SunFactor sees it: the body at +0x24 (second matrix at +0x60, reference point at +0xb8).
struct SunCar {
    BYTE unk0[0x24];
    BYTE* body;                        // 0x24
};
#endif


// Transforms *point by *matrix (row vectors, translation at +0x30) into *result.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define SUN_TRANSFORM() \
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

// 2026-12-15 (iteration 224): SunMesh (include/unk_45dac0.h) holds the parts vector; this view of it is gone:
#if 0
struct SunMeshV { BYTE unk0[0x30]; std::vector<SunPart*> parts; };
#endif
// False when p is more than r below the centre c, or outside the vertical cylinder of radius r around it.
static inline bool SphereHit(const Vec3& c, float r, const Vec3& p)
{
    if (c.y - p.y > r) {
        return false;
    }
    float tx = p.x - c.x;
    float tz = p.z - c.z;
    return !(tx * tx + tz * tz > r * r);
}
// FUNCTION: RALLYTROPHY 0x45dac0
// The record cursor at +0x18 is VC6 strength reduction of list[j].field; only tri walks by hand.
// The sphere test reads cx/cy/cz through one centre pointer in inline SphereHit; `Vec3 cand(p); cand.y -= t;`.
// 2026-12-15 (iteration 224): hit is copied field-wise (fakematch, see the copy).
// History: analysis/history/car_sun_factor.md
// 2026-12-18 (iteration 266): the parameter is the DrawContext (RaceMode::DrawShadows -> Car::UpdateLighting). Old line:
#if 0
float Car::SunFactor(void* models)
#endif
// 2026-12-24 (iteration 346): exact on the real classes: the roots of type 1 are ModelObjects; the triangle records are walked by one pointer and read
// through it everywhere, and the hit point is a plain Vec3 assignment. Every spelling tried around that is exact too (sum in steps or at once, nested
// tests or `continue`). The views SunTri, SunVertex, SunPart, SunMesh, SunMeshList, SunModel and SunModels (include/unk_45dac0.h) are gone; so are the
// second record pointer and the field-wise hit copy. Previous lines and the old tie notes: commit 0a468f49.
float Car::SunFactor(DrawContext* context)
{
    Vec3 p;
    {
        const float* point;
        const float* matrix;
        float* result;
        matrix = body->world.m;
        point = &body->ownBounds.center.x;
        result = (float*)&p;
        SUN_TRANSFORM();
    }
    const TriangleRecord* hitTri = 0;
    const SceneVertex* hitA = 0;
    Vec3 hit;
    float best = 999999.0f;
    int hits = 0;
    const SceneVertex* hitB;
    const SceneVertex* hitC;
    for (int m = 0; m < context->roots.m_count; m++) {
        ModelObject* model = (ModelObject*)context->roots.m_data[m];
        if (model->type != 1 || !(model->flags & 4) || !(model->ownBounds.flags & 1)) {
            continue;
        }
        MeshTriangleCache* cache = model->triangleCache;
        MeshNode* mesh = model->meshes.At(0);
        if (!cache) {
            continue;
        }
        const Vec3& center = model->ownBounds.center;
        float dx = p.x - center.x;
        float dz = p.z - center.z;
        float dist = dx * dx + dz * dz;
        float r = model->ownBounds.radius;
        float r2 = r * r;
        if (*(int*)&dist > *(int*)&r2) {
            continue;
        }
        for (unsigned i = 0; i < cache->records.size(); i++) {
            int n = mesh->chunks[i]->triangleCount;
            SceneVertex* verts = mesh->chunks[i]->vertices;
            const unsigned short* idx = mesh->chunks[i]->indices;
            TriangleRecord* tri = cache->records[i];
            if (!n) {
                continue;
            }
            float eps = 0.00001f;
            for (int j = 0; j != n; j++, tri++, idx += 3) {
                if (*(int*)&tri->normal.y < *(int*)&eps) {
                    continue;
                }
                if (!SphereHit(tri->circle.center, tri->circle.radius, p)) {
                    continue;
                }
                float h = (p.z * tri->normal.z + p.y * tri->normal.y) + p.x * tri->normal.x - tri->offset;
                if (*(unsigned*)&h & 0x80000000) {
                    continue;
                }
                float t = h / tri->normal.y;
                if (t > best) {
                    continue;
                }
                Vec3 cand(p);
                cand.y -= t;
                const SceneVertex* c = &verts[idx[2]];
                const SceneVertex* b = &verts[idx[1]];
                const SceneVertex* a = &verts[idx[0]];
                if (PointInTriangle(&cand, &tri->normal, &a->position, &b->position, &c->position)) {
                    best = t;
                    hitTri = tri;
                    hitA = a;
                    hitB = b;
                    hitC = c;
                    hit = cand;
                    hits++;
                }
            }
        }
    }
    if (hitTri) {
        Vec3 w;
        BarycentricWeights(&hitA->position, &hitB->position, &hitC->position, &hit, &w);
        return (hitA->green * w.x + hitB->green * w.y + hitC->green * w.z) * (1.0f / 255.0f);
    }
    return 1.0f;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x45de60
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x45de80
// SYMBOL: _$E22
