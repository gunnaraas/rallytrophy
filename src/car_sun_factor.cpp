// Car::SunFactor (0x45dac0-0x45de8f, stub 0x45de60). Map: analysis/range-459890.md section 3.
#include "car.h"
#include "race.h"
#include "draw_context.h"
#include "model_triangle_cache.h"
#include "mesh_chunk.h"
#include "model_object.h"
#include "triangle_math.h"
#include "x87_xform.h"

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
// How bright the ground under the car is, 0..1: the green part of the vertex colours of the nearest triangle below the middle of the body,
// 1 if there is none.
// The record cursor at +0x18 is VC6 strength reduction of list[j].field; only tri walks by hand.
// The sphere test reads cx/cy/cz through one centre pointer in inline SphereHit; `Vec3 cand(p); cand.y -= t;`.
// History: analysis/history/car_sun_factor.md
// The triangle records are walked by one pointer and read through it everywhere.
float Car::SunFactor(DrawContext* context)
{
    Vec3 p;
    X87Xform(&p.x, &body->ownBounds.center.x, body->world.m);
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
