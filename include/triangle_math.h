// Point, segment and triangle helpers (0x4b3470..0x4b44a0, src/triangle_math.cpp).
// Formerly include/unk_4b3470.h.
// 2026-12-24 (iteration 340): one declaration for each; the points are Vec3. The callers had their own (PointInTri, fun_004b3ee0, float* and SunVertex* forms),
// so the linker did not find them. Previous lines: commit a8c87605 (include/unk_4b3050.h).
#ifndef TRIANGLE_MATH_H
#define TRIANGLE_MATH_H
#include "vec3.h"
// The weights of a, b and c at p, a point of the triangle's plane.
void BarycentricWeights(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* p, Vec3* weights); // 0x4b3470
float TriClosest4b(float* p, float* org, float* e1, float* e2, float* out); // 0x4b3800: closest point on a triangle, returns the squared distance
void ClosestPointOnSegment(const Vec3* point, const Vec3* start, const Vec3* dir, Vec3* out); // 0x4b3dd0
bool PointInTriangle(const Vec3* p, const Vec3* normal, const Vec3* a, const Vec3* b, const Vec3* c); // 0x4b3ee0
// Sphere of radius r moving from org along dir against the edge a-b; true for a hit earlier than *t.
bool SweepSphereEdge(const Vec3* org, const Vec3* dir, float r, const Vec3* a, const Vec3* b, float* t, Vec3* hit); // 0x4b4090
#endif
