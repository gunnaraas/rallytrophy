// Types for 0x41d7d0 (body-vs-body triangle collision). Layouts from pseudocode; see analysis/range-409690.md.
// Formerly include/unk_41d7d0.h.
#ifndef TRIANGLE_PROJECTION_H
#define TRIANGLE_PROJECTION_H
#include "shared_tri_collector.h"
#include "car_body_contact.h" // CTri, CHit (contact record), CPlane: the one definition of the collision types

// Triangle vertices, edges from vertex 0, unit normal and plane offset (0x34 bytes); shared by Tri3 and CShape.
struct TriangleProjection {
    const float* v[3];
    float e[3], f[3], n[3], d;
    int Coplanar();
    int Edges(const float* a,const float* b);
    int Point(const float* p,const float* a,const float* b,const float* c);
    int Contains(const float* p);
};
struct Tri3 :   TriangleProjection { // 0x34-byte triangle shape helper
    // 2026-12-24 (iteration 336): one class for CShape and Tri3 (include/unk_41ca70.h). Previous lines: commit f36ec135.
    Tri3() {}
    ~Tri3() {}
    void Init(const float* a, const float* b, const float* c, const float* n, float d);    // 0x4b5920
    int Overlap(const float* a, const float* b, const float* c, const float* n, float d);  // 0x4b59b0
    float EdgeDist(const float* a, const float* b, float* out, float* nrm);                // 0x4b6800
};
// 2026-12-19 (iteration 277): CPointVel was a view of the CarBody: 0x4204f0 is CarBody::PointVel (include/unk_41b9e0.h), which CollideWith
// 0x41d7d0 calls on this / other. Old text:
#if 0
struct CPointVel {                    // body seen through 0x4204f0
    Vec3 PointVel(const Vec3& p);     // 0x4204f0
};
#endif
#endif
