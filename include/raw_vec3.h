// Three floats without a constructor.
#ifndef RAW_VEC3_H
#define RAW_VEC3_H
#include "vec3.h"

struct RawVec3 {
    RawVec3& operator=(const Vec3& v) { x = v.x; y = v.y; z = v.z; return *this; }
    float x, y, z;
};

#endif
