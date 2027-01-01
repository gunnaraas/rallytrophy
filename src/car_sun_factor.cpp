// Car::SunFactor: the brightness of the ground under a car.
#include "car.h"
#include "race.h"
#include "draw_context.h"
#include "model_triangle_cache.h"
#include "mesh_chunk.h"
#include "model_object.h"
#include "triangle_math.h"
#include "x87_xform.h"

// Returns false if p is more than r below the center c, or outside the vertical cylinder of radius r around it.
static inline bool SphereHit(const Vec3& c, float r, const Vec3& p)
{
    if (c.y - p.y > r) {
        return false;
    }
    float tx = p.x - c.x;
    float tz = p.z - c.z;
    return !(tx * tx + tz * tz > r * r);
}
// Returns how bright the ground under the car is, 0 to 1: the interpolated green part of the vertex colors of the
// nearest triangle below the middle of the body, or 1 if there is none.
// `cand` must stay a copy of `p` that is then lowered, and one pointer must walk the triangle records, for the match.
// FUNCTION: RALLYTROPHY 0x45dac0
// History: analysis/history/car_sun_factor.md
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

// FUNCTION: RALLYTROPHY 0x45de60
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x45de80
// SYMBOL: _$E22
