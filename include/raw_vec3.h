// Three floats without a constructor.
#ifndef RAW_VEC3_H
#define RAW_VEC3_H
#include "vec3.h"

struct RawVec3 {
    RawVec3& operator=(const Vec3& v) { x = v.x; y = v.y; z = v.z; return *this; }
    // Three floats in the layout of a Vec3.
    operator const Vec3&() const { return *(const Vec3*)this; }
    float x, y, z;
};

#endif
