// The dot product as a function of two vectors. The three differ only in the order of their sums, which the original's code shows (the x87
// sums are not re-ordered across the functions); Vec3::Dot is the fourth form, with its result converted to float.
#ifndef DOT_PRODUCT_H
#define DOT_PRODUCT_H
#include "vec3.h"

inline float DotXYZ(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// fakematch: 2026-12-25 (iteration 361): __forceinline: as plain inline 1009 bytes of ParallelShadow::Prepare and 707 of RasteriseObject differ. Forced
// inline, VC6 regroups the sum to (x + z) + y in Prepare and keeps (z + y) + x in RasteriseObject, as the original in both.
__forceinline float DotZYX(const Vec3& a, const Vec3& b) { return a.z * b.z + a.y * b.y + a.x * b.x; }
inline float DotXZY(const Vec3& a, const Vec3& b) { return (a.x * b.x + a.z * b.z) + a.y * b.y; }

#endif
