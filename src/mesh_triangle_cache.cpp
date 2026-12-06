#include <math.h>
#include <new>
#include <stdlib.h>
#include <vector>
#include "scene_object.h"
#include "x87_cross.h"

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

struct TriangleCircumcircle {
    float center_radius[4];
    void Calculate(const float* p0, const float* p1, const float* p2);
};

// Per-triangle record: unit face normal and plane offset, then the circumcircle (0x20 bytes, empty ctor/dtor).
struct TriangleRecord {
    float normal[3];                       // 0x00
    float offset;                          // 0x0c
    TriangleCircumcircle circle;           // 0x10
    TriangleRecord() {}
    ~TriangleRecord() {}
};

// One TriangleRecord array per mesh group.
struct MeshTriangleCache {
    std::vector<void*> group_records;
    MeshTriangleCache(const MeshSourceView* source); // 0x4bc390
    ~MeshTriangleCache();                            // 0x4bc5d0
};

// FUNCTION: RALLYTROPHY 0x4b4cd0
// Circumcenter and radius of a triangle; unchanged when degenerate.
// The z term is accumulated into a double temp in the original's fld order (p1, p2, p0); a single expression made VC6 emit p2 first.
void TriangleCircumcircle::Calculate(const float* p0, const float* p1, const float* p2)
{
    double a[3], b[3], d[3];
    a[0] = p0[0] - p2[0];
    a[1] = p0[1] - p2[1];
    a[2] = p0[2] - p2[2];
    b[0] = p1[0] - p2[0];
    b[1] = p1[1] - p2[1];
    b[2] = p1[2] - p2[2];
    double aa = a[0] * a[0] + a[1] * a[1] + a[2] * a[2];
    double ab = b[0] * a[0] + b[1] * a[1] + b[2] * a[2];
    double bb = b[0] * b[0] + b[1] * b[1] + b[2] * b[2];
    double determinant = bb * aa - ab * ab;
    if (fabs(determinant) > 0.000001) {
        double half_inverse = 0.5 / determinant;
        double w0 = (aa - ab) * half_inverse * bb;
        double w1 = (bb - ab) * half_inverse * aa;
        double w2 = (1.0 - w0) - w1;
        d[0] = w0 * a[0] + w1 * b[0];
        d[1] = w0 * a[1] + w1 * b[1];
        d[2] = w0 * a[2] + w1 * b[2];
        center_radius[0] = (float)(p0[0] * w0 + p1[0] * w1 + p2[0] * w2);
        center_radius[1] = (float)(p1[1] * w1 + (p0[1] * w0 + p2[1] * w2));
        double z = p1[2] * w1;
        z += p2[2] * w2;
        z += p0[2] * w0;
        center_radius[2] = (float)z;
        center_radius[3] = (float)sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    }
}

static inline const float* Floats(const ScenePoint& v) { return &v.x; }

// NONMATCHING: RALLYTROPHY 0x4bc390
// 532 vs 573 bytes. Same call sequence and EH states; the original has an ebp frame (cause unknown), walks the index
// array as a byte offset read three times with post-increments, and reloads the group's index pointer every triangle.
// 2026-12-04 loop rung 3: the ebp frame comes from the original's inline x87 cross helper (the CrossAsm block of
// unk_420490.cpp): using it gives 561 bytes / 406 differing, not kept because the function is not exact and the C++
// cross reads better. Kept: while (triangle < group->triangle_count) with a running index `next` (568 / 491). Left:
// register roles (original this in ebx, record offset spilled), pointer spills after each operator-. ~30 variants.
// 2026-12-05 (math.h f-wrapper sweep): 491 -> 490 bytes (568 vs 573), insdiff lines unchanged (253): `sqrtf` for the normal length. Marginal.
// 2026-12-06 rung 10: the original cross IS the CrossAsm block (instruction-identical, ebp frame included) and the e1/e2 operator- temporaries die inside the cross statement (the EH state byte flips before the normalise): X87Cross(record->normal, Floats(p1 - p0), Floats(p2 - p0)) with expression temporaries, (float)sqrt: 568 -> 555 bytes (orig 573), 490 -> 405 differing, insdiff --norm 253 -> 132. Middle (cross..normalise) now aligned. Left: original keeps this in ebx and updates triangle++ and the record byte offset at the loop bottom (record = base+offset from two stack slots, esi=this-independent); for/while with records[i], a hand byte offset, or offset at the bottom all make VC6 strength-reduce the record pointer instead (545-547 bytes, 117-120 lines but 421 bytes). Not exact.
MeshTriangleCache::MeshTriangleCache(const MeshSourceView* source)
{
    for (unsigned int group_index = 0; group_index < source->groups.size(); group_index++) {
        MeshGroupView* group = source->groups[group_index];
        TriangleRecord* records = new TriangleRecord[group->triangle_count];
        group_records.push_back(records);
        int next = 0;
        int triangle = 0;
        while (triangle < group->triangle_count) {
            TriangleRecord* record = &records[triangle];
            triangle++;
            const ScenePoint& p0 = group->vertices[group->triangle_indices[next++]].position;
            const ScenePoint& p1 = group->vertices[group->triangle_indices[next++]].position;
            const ScenePoint& p2 = group->vertices[group->triangle_indices[next++]].position;
            record->circle.Calculate(&p0.x, &p1.x, &p2.x);
            X87Cross(record->normal, Floats(p1 - p0), Floats(p2 - p0));
            float inverse_length = 1.0f / (float)sqrt(record->normal[0] * record->normal[0] +
                                                      record->normal[1] * record->normal[1] +
                                                      record->normal[2] * record->normal[2]);
            record->normal[0] *= inverse_length;
            record->normal[1] *= inverse_length;
            record->normal[2] *= inverse_length;
            record->offset = record->normal[2] * p0.z + record->normal[1] * p0.y + record->normal[0] * p0.x;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4bc5d0
MeshTriangleCache::~MeshTriangleCache()
{
    for (unsigned int i = 0; i < group_records.size(); i++)
        delete[] (TriangleRecord*)group_records[i];
}
