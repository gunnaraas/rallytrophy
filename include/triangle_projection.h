// Types for 0x41d7d0 (body-vs-body triangle collision). See analysis/range-409690.md.
#ifndef TRIANGLE_PROJECTION_H
#define TRIANGLE_PROJECTION_H
#include "shared_tri_collector.h"
#include "car_body_contact.h" // the collision types

// Triangle vertices, edges from vertex 0, unit normal and plane offset (0x34 bytes).
struct Tri3 {
    const Vec3* v[3];
    Vec3 e, f, n;
    float d;
    Tri3() {}
    ~Tri3() {}
    void Init(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* normal, float planeDist); // 0x4b5920
    int Overlap(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* normal, float plane);   // 0x4b59b0
    int Coplanar();                                                                              // 0x4b5fc0
    int Edges(const Vec3* a, const Vec3* b);                                                     // 0x4b6140
    int Point(const Vec3* p, const Vec3* a, const Vec3* b, const Vec3* c);                       // 0x4b64e0
    int Contains(const Vec3* p);                                                                 // 0x4b65d0
    float SegmentHit(const Vec3* a, const Vec3* b, Vec3* out, Vec3* endpoint);                   // 0x4b6800
};
#endif
