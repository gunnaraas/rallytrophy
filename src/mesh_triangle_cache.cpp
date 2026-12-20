#include <math.h>
#include <new>
#include <stdlib.h>
#include <vector>
#include "scene_object.h"
#include "x87_cross.h"
// 2026-12-14: TriangleCircumcircle::Calculate (0x4b4cd0) moved to scene_sphere.cpp: it sits between SceneSphere::SetPair
// 0x4b4c60 and SetQuad 0x4b4e80 in the original (that TU); this file is the separate TU of 0x4bc390/0x4bc5d0.

// Mesh group as read by the triangle cache constructor (0x4bc390): vertex array at +4, 16-bit index triples at +8,
// triangle count at +0x0e; the source's group-pointer vector begins at +0x34.
struct MeshGroupView {
    unsigned char unknown0[4];
    const SceneVertex* vertices;           // 0x04
    const unsigned short* triangle_indices; // 0x08
    unsigned short unknown_c;
    unsigned short triangle_count;         // 0x0e
};

struct MeshSourceView {
    unsigned char payload[0x30];
    std::vector<MeshGroupView*> groups;     // 0x30: the allocator byte, then first/last at 0x34/0x38
};

// Per-triangle record: unit face normal and plane offset, then the circumcircle (0x20 bytes, empty ctor/dtor).
struct TriangleRecord {
    float normal[3];                       // 0x00
    float offset;                          // 0x0c
#if 0 // 2026-12-19 (iteration 274): the SceneSphere (TriangleCircumcircle retired, include/scene_object.h). Old line:
    TriangleCircumcircle circle;           // 0x10
#endif
    SceneSphere circle;                    // 0x10
    TriangleRecord() {}
    ~TriangleRecord() {}
};

// One TriangleRecord array per mesh group.
struct MeshTriangleCache {
    std::vector<void*> group_records;
    MeshTriangleCache(const MeshSourceView* source); // 0x4bc390
    ~MeshTriangleCache();                            // 0x4bc5d0
};

static inline const float* Floats(const ScenePoint& v) { return &v.x; }

// FUNCTION: RALLYTROPHY 0x4bc390
// Exact (2026-12-09): the push_back argument is a void* local (insert takes its address), the record pointer is
// recomputed from it per triangle, the loop is a for with triangle++ at the bottom, and the plane offset keeps its
// explicit (z + y) + x grouping.
// History: analysis/history/mesh_triangle_cache.md
MeshTriangleCache::MeshTriangleCache(const MeshSourceView* source)
{
    for (unsigned int group_index = 0; group_index < source->groups.size(); group_index++) {
        MeshGroupView* group = source->groups[group_index];
        void* raw = new TriangleRecord[group->triangle_count];
        group_records.push_back(raw);
        int next = 0;
        for (int triangle = 0; triangle < group->triangle_count; triangle++) {
            TriangleRecord* record = &((TriangleRecord*)raw)[triangle];
            const ScenePoint& p0 = group->vertices[group->triangle_indices[next++]].position;
            const ScenePoint& p1 = group->vertices[group->triangle_indices[next++]].position;
            const ScenePoint& p2 = group->vertices[group->triangle_indices[next++]].position;
            // 2026-12-19 (iteration 274): SceneSphere::SetTriple (previous line `record->circle.Calculate(&p0.x, &p1.x, &p2.x);`: commit 893319e).
            record->circle.SetTriple(&p0, &p1, &p2);
            X87Cross(record->normal, Floats(p1 - p0), Floats(p2 - p0));
            float inverse_length = 1.0f / (float)sqrt(record->normal[0] * record->normal[0] +
                                                      record->normal[1] * record->normal[1] +
                                                      record->normal[2] * record->normal[2]);
            record->normal[0] *= inverse_length;
            record->normal[1] *= inverse_length;
            record->normal[2] *= inverse_length;
            record->offset = (record->normal[2] * p0.z + record->normal[1] * p0.y) + record->normal[0] * p0.x;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4bc5d0
MeshTriangleCache::~MeshTriangleCache()
{
    for (unsigned int i = 0; i < group_records.size(); i++)
        delete[] (TriangleRecord*)group_records[i];
}

// FUNCTION: RALLYTROPHY 0x4bc680
// SYMBOL: ?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z
// std::vector<void*>::insert(it, n, x)
template class std::vector<void*>;
typedef void Generated_4bc680();
