#ifndef VEC3_H
#define VEC3_H

#include <math.h>

// 2026-12-15 (iteration 223): the one 3D vector class. Vec3 (include/unk_481390.h) and ScenePoint (include/scene_object.h)
// were two source classes for one original class: the out-of-line operators 0x419f00 (+), 0x414330 (-), 0x40b0c0 (* float)
// serve the users of both, both carry the empty destructor (an EH state per local), both are 12 bytes x / y / z.
// ScenePoint is a typedef of it (scene_object.h).
struct SceneTransform;

class Vec3 {
public:
    Vec3() {}
    Vec3(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    Vec3(const Vec3& o) { x = o.x; y = o.y; z = o.z; }
    ~Vec3() {}
    float Length() const { return (float)sqrt(x * x + y * y + z * z); }
    float SquaredLength() const { return x * x + y * y + z * z; }
    float X() const { return x; }
    float Y() const { return y; }
    float Z() const { return z; }
    Vec3 operator+(const Vec3& o) const; // 0x419f00 (out of line, hidden return pointer)
    // 2026-12-15 (iteration 224): 0x4b5850 is this member (it was defined as PtRot::Rot(const SceneTransform*), PtRot retired):
    // v * m = v times m's 3x3 rotation plus its translation row; the matrix class is SceneTransform. Old line:
#if 0
    Vec3 operator*(const struct RotMatrix& m) const; // 0x4b5850 (out of line, returns through a hidden pointer)
#endif
    Vec3 operator*(const SceneTransform& m) const; // 0x4b5850 (out of line, hand-written x87 block, hidden return pointer)
    Vec3 operator-(const Vec3& o) const; // 0x414330 (out of line, returns through a hidden pointer)
    Vec3 operator*(float k) const;     // 0x40b0c0 (out of line)
    Vec3 operator-() const;            // 0x4203b0 (out of line, negated copy through a hidden pointer)
    // 2026-12-21 (iteration 285): the user-written operator= is the original's (re-measured: a count-neutral full run without it
    // breaks 41 exact functions in 19 TUs; the original copies a Vec3 member component by component at its own offsets, e.g.
    // SceneNode::CopyFrom 0x4b2a10's position, where the implicit one copies through a base pointer). Sky::Update 0x475eb0 keeps
    // its file-local GroupedLength. NOTES iteration 285.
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
    float& operator[](int axis) { return (&x)[axis]; } // BoundsNode's min/max are indexed by axis (iteration 219)
    float x, y, z;
};

// 2026-12-15 (iteration 224): k * v, the out-of-line free operator of the class (src/unk_41b9e0.cpp), declared here once (it
// was declared in five module headers). CrossProduct (0x4203e0) keeps its one declaration in include/cross_product.h.
Vec3 operator*(float k, const Vec3& v); // 0x420430 (cdecl, hidden return pointer)
// 2026-12-15 (iteration 224): fakematch: residue choice (symbol count mod 64, NOTES iteration 199). The real declarations
// placed in this header set the count before every TU's tie functions: with PtRot retired (unk_41b9e0.h) and k * v
// declared only here, FUN_004a2440 (winmain.cpp), StageConfigLoader::LoadConfig 0x411600, SaveGame::LoadSlot 0x44d6a0
// and SnowFall 0x474c50 are exact. Not here for that reason: CrossProduct (cross_product.h; +3 in the TUs without that
// header: LoadConfig flips) and FUN_004b3dd0 (unk_4b3050.h / unk_49b8e0.cpp; +5 everywhere: the reactors flip).

#endif
