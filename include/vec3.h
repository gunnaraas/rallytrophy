#ifndef VEC3_H
#define VEC3_H

#include <math.h>

// The one 3D vector class: the out-of-line operators 0x419f00 (+), 0x414330 (-), 0x40b0c0 (* float) serve all its users, it has
// an empty destructor (an EH state per local), 12 bytes x / y / z.
struct SceneTransform;

// fakematch: 2026-12-28: the small members of Vec3, Vec2, MatrixRow and SceneTransform are __forceinline, but not the
// assignment operators and Normalize. As plain inline functions, Car::Car, Stage::Stage, Stage::InitEnvironment and
// ModelFile::ReadMesh differ by 597 to 2649 bytes.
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
    Vec3 operator+(const Vec3& o) const; // 0x419f00 (out of line, hidden return pointer)
    // 0x4b5850: v * m = v times m's 3x3 rotation plus its translation row; the matrix class is SceneTransform.
    Vec3 operator*(const SceneTransform& m) const; // 0x4b5850 (out of line, hand-written x87 block, hidden return pointer)
    Vec3 operator-(const Vec3& o) const; // 0x414330 (out of line, returns through a hidden pointer)
    Vec3 operator*(float k) const;     // 0x40b0c0 (out of line)
    Vec3 operator-() const;            // 0x4203b0 (out of line, negated copy through a hidden pointer)
    // The user-written operator= is the original's: without it 41 exact functions in 19 TUs break. The original copies a Vec3
    // member component by component at its own offsets (e.g. SceneNode::CopyFrom 0x4b2a10's position), where the implicit one
    // copies through a base pointer.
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
    __forceinline void Set(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    void Normalize()
    {
        float k = 1.0f / (float)sqrt(SquaredLength());
        *this *= k;
    }
    __forceinline float& operator[](int axis) { return (&x)[axis]; } // BoundsNode's min/max are indexed by axis
    float x, y, z;
};

// k * v, the out-of-line free operator of the class (src/car_body.cpp). CrossProduct (0x4203e0) keeps its one declaration in
// include/cross_product.h.
Vec3 operator*(float k, const Vec3& v); // 0x420430 (cdecl, hidden return pointer)

#endif
