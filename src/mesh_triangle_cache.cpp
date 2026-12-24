#include <math.h>
#include <new>
#include <stdlib.h>
#include <vector>
#include "scene_object.h"
#include "x87_cross.h"
#include "unk_4b8b10.h"
#include "model_triangle_cache.h"
// 2026-12-14: TriangleCircumcircle::Calculate (0x4b4cd0) moved to scene_sphere.cpp: it sits between SceneSphere::SetPair
// 0x4b4c60 and SetQuad 0x4b4e80 in the original (that TU); this file is the separate TU of 0x4bc390/0x4bc5d0.

// 2026-12-24 (iteration 340): MeshGroupView, MeshSourceView and the local TriangleRecord / MeshTriangleCache were MeshChunk, MeshModel and the
// classes of include/model_triangle_cache.h. Previous lines: commit a8c87605.

static inline const float* Floats(const ScenePoint& v) { return &v.x; }

// FUNCTION: RALLYTROPHY 0x4bc390
// Exact (2026-12-09): the push_back argument is a void* local (insert takes its address), the record pointer is
// recomputed from it per triangle, the loop is a for with triangle++ at the bottom, and the plane offset keeps its
// explicit (z + y) + x grouping.
// History: analysis/history/mesh_triangle_cache.md
MeshTriangleCache::MeshTriangleCache(const MeshModel* source)
{
    for (unsigned int group_index = 0; group_index < source->chunks.size(); group_index++) {
        MeshChunk* group = source->chunks[group_index];
        TriangleRecord* raw = new TriangleRecord[group->triangleCount];
        records.push_back(raw);
        int next = 0;
        for (int triangle = 0; triangle < group->triangleCount; triangle++) {
            TriangleRecord* record = &raw[triangle];
            const ScenePoint& p0 = group->vertices[group->indices[next++]].position;
            const ScenePoint& p1 = group->vertices[group->indices[next++]].position;
            const ScenePoint& p2 = group->vertices[group->indices[next++]].position;
            // 2026-12-19 (iteration 274): SceneSphere::SetTriple (previous line `record->circle.Calculate(&p0.x, &p1.x, &p2.x);`: commit 893319e).
            record->circle.SetTriple(&p0, &p1, &p2);
            X87Cross(&record->normal.x, Floats(p1 - p0), Floats(p2 - p0));
            float inverse_length = 1.0f / (float)sqrt(record->normal.x * record->normal.x +
                                                      record->normal.y * record->normal.y +
                                                      record->normal.z * record->normal.z);
            record->normal.x *= inverse_length;
            record->normal.y *= inverse_length;
            record->normal.z *= inverse_length;
            record->offset = (record->normal.z * p0.z + record->normal.y * p0.y) + record->normal.x * p0.x;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4bc5d0
MeshTriangleCache::~MeshTriangleCache()
{
    for (unsigned int i = 0; i < records.size(); i++)
        delete[] records[i];
}

// FUNCTION: RALLYTROPHY 0x4bc680
// SYMBOL: ?insert@?$vector@PAUTriangleRecord@@V?$allocator@PAUTriangleRecord@@@std@@@std@@QAEXPAPAUTriangleRecord@@IABQAU3@@Z
// std::vector<void*>::insert(it, n, x)
// 2026-12-24 (iteration 344): the lines that forced every member of vector<void*> are gone: the original's unit emits only what its own code uses. Previous lines: commit 7529a67e.
typedef void Generated_4bc680();
