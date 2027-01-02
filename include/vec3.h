#ifndef VEC3_H
#define VEC3_H

#include <math.h>

// The 3D vector class (x, y, z; 12 bytes). The out-of-line operators 0x419f00 (+), 0x414330 (-) and 0x40b0c0 (* float)
// serve all its users. The empty destructor must stay for the match.
struct SceneTransform;

// fakematch: 2026-12-28: small members of Vec3, Vec2, Vec4, SceneTransform and ColorF (Set and the constructor
// without arguments) are __forceinline (not the assignment operators and Normalize); as plain inline, Car::Car,
// Stage::Stage, InitEnvironment, LoadConfig, BuildFrontEnd and ReadMesh differ by 412 to 2649 bytes.
class Vec3 {
public:
    __forceinline Vec3() {}
    __forceinline Vec3(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    __forceinline Vec3(const Vec3& o) { x = o.x; y = o.y; z = o.z; }
    __forceinline ~Vec3() {}
    __forceinline float Length() const { return (float)sqrt(x * x + y * y + z * z); }
    __forceinline float SquaredLength() const { return x * x + y * y + z * z; }
    __forceinline float Dot(const Vec3& o) const { return (float)(x * o.x + y * o.y + z * o.z); }
    __forceinline void Clear() { x = y = z = 0.0f; }
    __forceinline float X() const { return x; }
    __forceinline float Y() const { return y; }
    __forceinline float Z() const { return z; }
    Vec3 operator+(const Vec3& o) const; // 0x419f00, out of line
    // 0x4b5850: v * m is meant as v times m's 3x3 rotation plus its translation row, but reads the wrong memory (a bug
    // of the original, see src/scene_transform.cpp); the matrix class is SceneTransform.
    Vec3 operator*(const SceneTransform& m) const; // 0x4b5850: out of line, hand-written x87 block
    Vec3 operator-(const Vec3& o) const; // 0x414330, out of line
    Vec3 operator*(float k) const;     // 0x40b0c0, out of line
    Vec3 operator-() const;            // 0x4203b0: negated copy, out of line
    // The user-written operator= must stay: without it 41 functions in 19 units change. SceneNode::CopyFrom (0x4b2a10)
    // copies the position component by component.
    Vec3& operator=(const Vec3& other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
        return *this;
    }
    Vec3& operator+=(const Vec3& o)
    {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }
    Vec3& operator-=(const Vec3& o)
    {
        x -= o.x;
        y -= o.y;
        z -= o.z;
        return *this;
    }
    Vec3& operator*=(float k)
    {
        x *= k;
        y *= k;
        z *= k;
        return *this;
    }
    Vec3& operator/=(float k)
    {
        return *this *= 1.0f / k;
    }
    __forceinline void Set(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    void Normalize()
    {
        float k = 1.0f / (float)sqrt(SquaredLength());
        *this *= k;
    }
    __forceinline float& operator[](int axis) { return (&x)[axis]; } // BoundsNode's min/max are indexed by axis
    float Spline(float p0, float p1, float p2, float p3); // 0x4a7f30: Catmull-Rom; x, y, z hold t, t^2, t^3
    float x, y, z;
};

// A point of a box or a path: the corners and centers of SceneBounds and the ends of AnimalPath.
// fakematch: 2027-01-02: its constructor and its assignment are __forceinline. As a Vec3, whose assignment is plain
// inline, ModelFile::ReadBlock, ModelObject::UpdateBounds and vector<AnimalPath>::insert differ.
class Point3 : public Vec3 {
public:
    __forceinline Point3() {}
    __forceinline Point3& operator=(const Vec3& o) { x = o.x; y = o.y; z = o.z; return *this; }
    __forceinline Point3& operator=(const Point3& o) { x = o.x; y = o.y; z = o.z; return *this; }
};

// k * v (src/car_body.cpp). CrossProduct (0x4203e0) is declared in include/cross_product.h.
Vec3 operator*(float k, const Vec3& v); // 0x420430, cdecl

#endif
