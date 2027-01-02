// The product of two vectors component by component, in place (CarBody::ResolveContacts, MeshModel::Scale).
#ifndef VEC3_SCALE_H
#define VEC3_SCALE_H
#include "vec3.h"

// fakematch: 2027-01-02: only ResolveContacts needs it: with three lines by component there, products below change
// places. MeshModel::Scale is exact either way.
inline Vec3& operator*=(Vec3& v, const Vec3& s)
{
    v.x *= s.x;
    v.y *= s.y;
    v.z *= s.z;
    return v;
}

#endif
