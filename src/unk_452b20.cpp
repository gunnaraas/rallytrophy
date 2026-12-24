// Car animation and model loaders (0x452b20-0x4563df, module end stub 0x4563b0). Map: analysis/range-450ee0.md
// section 4. Work groups F (lamp points 0x452b20, interior tilt 0x454d10), G (springs 0x452eb0), H (0x453940 and its
// static thunks), I (LoadDriver 0x455070) and J (wipers 0x455ec0, rain 0x4560a0); file-local helpers carry the
// group prefix.
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_45e480.h"
#include "unk_4af950.h"             // ModelFile (2026-12-15, iteration 244: its one definition)
#include "unk_465e90.h"
#include "unk_476490.h"
#include "unk_4766d0.h"
#include "unk_46d830.h"
#include "unk_46d720.h"
#include "unk_4018f0.h"
#include "x87_cross.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

// ---- F helpers ----

// x87 transform of the vector *point by the 3x3 part of *matrix (row vectors) plus *trans, written to *result. The
// original is an inline function with an assembler body: its argument temporaries live in stack slots.
inline void F_Xform(float* result, const float* point, const float* matrix, const float* trans)
{
    __asm {
        mov ecx, point
        mov edx, matrix
        mov eax, result
        mov ebx, trans
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+16]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+20]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+24]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+32]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+36]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+40]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [ebx]
        fxch st(1)
        fadd dword ptr [ebx+4]
        fxch st(2)
        fadd dword ptr [ebx+8]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

inline void F_Set(Vec3& v, float x, float y, float z)
{
    v.x = x;
    v.y = y;
    v.z = z;
}
// A plain vector (copied as three dwords).
// The body as the lamp-point code sees it: the velocity of a point comes back through a hidden pointer.
// 2026-12-24 (iteration 336): F_Body was the CarBody (include/unk_41b9e0.h). Previous lines: commit f36ec135.
// The Car as the lamp-point code sees it.
struct F_CarView {
    BYTE unk0[0x24];
    CarBody* body;                     // 0x24
    BYTE unk28[0x1018 - 0x28];
    Vec3 lamp0;                        // 0x1018
    Vec3 lamp1;                        // 0x1024
    BYTE unk1030[0x13a8 - 0x1030];
    Vec3 point0;                       // 0x13a8
    Vec3 point1;                       // 0x13b4
    Vec3 point2;                       // 0x13c0
    Vec3 point3;                       // 0x13cc
    BYTE unk13d8[0x203c - 0x13d8];
    Vec3 driverA;                      // 0x203c
    BYTE unk2048[0x20d0 - 0x2048];
    Vec3 driverB;                      // 0x20d0
};

// Copies the point velocity of w (returned through the hidden pointer t) into a Car vector member.
#define F_STORE(dst) \
    H_Cp(dst, body->PointVel(w))

static __forceinline void H_Cp(Vec3& d, const Vec3& r) { d.x = r.x; d.y = r.y; d.z = r.z; }
// 2026-12-24 (iteration 341): the helper H_P (offset plus location, copied through int pointers) is gone: `p = location; p += offset;`. Previous lines: commit a8c87605.
/* FUNCTION: RALLYTROPHY 0x452b20 */
void Car::UpdatePointVelocities()
{
    Vec3 p;
    Vec3 w;
    F_Set(p, 0.0f, 0.0f, body->boundsA.b.z);
    F_Xform(&w.x, &p.x, body->local.m, &body->position.x);
    F_STORE(ctrl4);
    F_Set(p, 0.0f, 0.0f, body->boundsA.a.z);
    F_Xform(&w.x, &p.x, body->local.m, &body->position.x);
    F_STORE(ctrl3);
    p = vec20d0;
    p += (const Vec3&)driverLoc;
    F_Xform(&w.x, &p.x, body->local.m, &body->position.x);
    F_STORE(ctrl5);
    p = vec203c;
    p += (const Vec3&)coDriverLoc;
    F_Xform(&w.x, &p.x, body->local.m, &body->position.x);
    F_STORE(ctrl6);
}

// ---- G: Car springs (0x452eb0) ----

// The body of a car (Car+0x24) as the spring update reads it.
// 2026-12-24 (iteration 336): G_Body was the CarBody (include/unk_41b9e0.h). Previous lines: commit f36ec135.

// The Car members this function touches.
struct G_Car {
    BYTE unk0[0x24];
    CarBody* body;                     // 0x24
    BYTE unk28[0x1018 - 0x28];
    Vec3 vec1018;                      // 0x1018
    Vec3 vec1024;                      // 0x1024
    BYTE unk1030[0x12bc - 0x1030];
    Vec3 vec12bc;                      // 0x12bc
    Vec3 vec12c8;                      // 0x12c8
    Vec3 vec12d4;                      // 0x12d4
    Vec3 vec12e0;                      // 0x12e0
    BYTE unk12ec[0x1380 - 0x12ec];
    float gain;                        // 0x1380
    BYTE unk1384[0x139c - 0x1384];
    Vec3 ctrl2;                        // 0x139c
    Vec3 ctrl3;                        // 0x13a8
    Vec3 ctrl4;                        // 0x13b4
    Vec3 ctrl5;                        // 0x13c0
    Vec3 ctrl6;                        // 0x13cc
    Vec3 ctrl7;                        // 0x13d8
    Vec3 ctrl8;                        // 0x13e4
    Vec3 ctrl9;                        // 0x13f0
    Vec3 ctrl10;                       // 0x13fc
    Vec3 ctrl11;                       // 0x1408
    BYTE unk1414[0x1f30 - 0x1414];
    SpringFollower follower0;          // 0x1f30
    SpringFollower follower1;          // 0x1f4c
    BYTE unk1f68[0x203c - 0x1f68];
    Vec3 vec203c;                      // 0x203c
    BYTE unk2048[0x20d0 - 0x2048];
    Vec3 vec20d0;                      // 0x20d0
    BYTE unk20dc[0x1c730 - 0x20dc];
    int flag1c730;                     // 0x1c730
    int flag1c734;                     // 0x1c734
};

// Transforms the vector `in` by the 3x3 rows at `mat` and adds `trans` (the inline matrix multiply of the original).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define G_TRANSFORM_ADD() \
    __asm mov ecx, in \
    __asm mov edx, mat \
    __asm mov eax, out \
    __asm mov ebx, trans \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx] \
    __asm fxch st(1) \
    __asm fadd dword ptr [ebx+4] \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx+8] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]
// The same multiply with the translation row inside the matrix (+0x30..0x38).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define G_TRANSFORM() \
    __asm mov ecx, in \
    __asm mov edx, mat \
    __asm mov eax, out \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+48] \
    __asm fxch st(1) \
    __asm fadd dword ptr [edx+52] \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+56] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

static inline float G_DotV(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float G_DotC(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static __forceinline void G_Copy(Vec3& d, const Vec3& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
static __forceinline void G_AddRev(Vec3& d, const Vec3& s) { float a = s.x; d.x = a + d.x; d.y = s.y + d.y; d.z = s.z + d.z; }
static inline void G_Mul(Vec3& v, float k) { v.x *= k; v.y *= k; v.z *= k; }
static inline void G_Set(Vec3& v, float x, float y, float z) { v.x = x; v.y = y; v.z = z; }

// FUNCTION: RALLYTROPHY 0x452eb0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// The p = vec copies use plain G_Copy (not the int/float G_Copy3).
// History: analysis/history/unk_452b20.md
// Body-frame accelerations of the four spring points and the two SpringFollower updates.
// 2026-11-11: the second spring point reads body+0xa8 (was body+0x88, a wrong field): 1899 -> 200 bytes, size exact.
void Car::UpdateSpringPoints(float dt)
{
    Vec3 p;
    Vec3 world;
    Vec3 v(body->vel);
    float sp2 = v.y * v.y + v.z * v.z + v.x * v.x;
    float factor = 0.0f;
    if (sp2 > 0.1f * 0.1f) {
        if (sp2 > 0.25f) {
            factor = 1.0f;
        } else {
            factor = ((float)sqrt(sp2) - 0.1f) * 2.5f;
        }
    }
    {
        G_Set(p, 0.0f, 0.0f, body->boundsA.b.z);
        const float* trans = &body->position.x;
        const float* mat = body->local.m;
        const float* in = (const float*)&p;
        float* out = (float*)&world;
        G_TRANSFORM_ADD();
        G_Copy(ctrl4, body->PointVel(world) - ctrl4);
        G_Mul(ctrl4, invDt);
        G_AddRev(ctrl4, ctrl2);
    }
    {
        G_Set(p, 0.0f, 0.0f, body->boundsA.a.z);
        const float* trans = &body->position.x;
        const float* mat = body->local.m;
        const float* in = (const float*)&p;
        float* out = (float*)&world;
        G_TRANSFORM_ADD();
        G_Copy(ctrl3, body->PointVel(world) - ctrl3);
        G_Mul(ctrl3, invDt);
        G_AddRev(ctrl3, ctrl2);
    }
    {
        G_Copy(p, vec20d0);
        p += (const Vec3&)driverLoc;
        const float* trans = &body->position.x;
        const float* mat = body->local.m;
        const float* in = (const float*)&p;
        float* out = (float*)&world;
        G_TRANSFORM_ADD();
        G_Copy(ctrl5, body->PointVel(world) - ctrl5);
        G_Mul(ctrl5, invDt);
        G_AddRev(ctrl5, ctrl2);
        G_Mul(ctrl5, factor);
    }
    {
        G_Copy(p, vec203c);
        p += (const Vec3&)coDriverLoc;
        const float* trans = &body->position.x;
        const float* mat = body->local.m;
        const float* in = (const float*)&p;
        float* out = (float*)&world;
        G_TRANSFORM_ADD();
        G_Copy(ctrl6, body->PointVel(world) - ctrl6);
        G_Mul(ctrl6, invDt);
        G_AddRev(ctrl6, ctrl2);
        G_Mul(ctrl6, factor);
    }
    ctrl7.x *= 0.5f;
    ctrl7.y *= 0.5f;
    ctrl7.z *= 0.5f;
    G_AddRev(ctrl7, ctrl2 * 0.5f);
    ctrl8.x *= 0.5f;
    ctrl8.y *= 0.5f;
    ctrl8.z *= 0.5f;
    ctrl8 += ctrl3 * 0.5f;
    ctrl9.x *= 0.5f;
    ctrl9.y *= 0.5f;
    ctrl9.z *= 0.5f;
    ctrl9 += ctrl4 * 0.5f;
    ctrl10.x *= 0.65f;
    ctrl10.y *= 0.65f;
    ctrl10.z *= 0.65f;
    ctrl10 += ctrl5 * (1.0f - 0.65f);
    ctrl11.x *= 0.65f;
    ctrl11.y *= 0.65f;
    ctrl11.z *= 0.65f;
    G_AddRev(ctrl11, ctrl6 * (1.0f - 0.65f));
    if (hitB) {
        Vec3 a;
        Vec3 b;
        {
            const float* mat = body->local.m;
            const float* in = (const float*)&hoodAxisA;
            float* out = (float*)&a;
            G_TRANSFORM();
        }
        {
            const float* mat = body->local.m;
            const float* in = (const float*)&hoodAxisB;
            float* out = (float*)&b;
            G_TRANSFORM();
        }
        float d = G_DotV(b, body->vel);
        float s = d * (float)fabs(d) * 0.001f;
        follower1.Update(dt, G_DotC(a, ctrl9), a.y - s);
    }
    if (hitA) {
        Vec3 a;
        Vec3 b;
        {
            const float* mat = body->local.m;
            const float* in = (const float*)&trunkAxisA;
            float* out = (float*)&a;
            G_TRANSFORM();
        }
        {
            const float* mat = body->local.m;
            const float* in = (const float*)&trunkAxisB;
            float* out = (float*)&b;
            G_TRANSFORM();
        }
        float d = G_DotV(b, body->vel);
        float s = d * (float)fabs(d) * 0.001f;
        follower0.Update(dt, G_DotC(a, ctrl3), a.y + s);
    }
}

// ---- H: Car::FUN_00453940 (wipers, hood/trunk flaps, driver, lamps) ----

// A 4x4 matrix with an empty constructor and destructor (EH state per local).
// 2026-12-15 (iteration 222): FromAxisAngle 0x4b5760 and Multiply 0x4b5540 are RawMatrix's (include/unk_46c2c0.h); H_Matrix derives from it.
// Concat 0x4b55e0 is SceneTransform::Multiply (include/scene_object.h), a header change away (RawMatrix / SceneTransform as one matrix); it stays
// declared here until then. Old text:
#if 0
struct H_Matrix {
    H_Matrix() {}
    ~H_Matrix() {}
    void SetIdentity()
    {
        m[1] = m[2] = m[3] = 0.0f;
        m[4] = m[6] = m[7] = 0.0f;
        m[8] = m[9] = m[11] = 0.0f;
        m[12] = m[13] = m[14] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }
    void FromAxisAngle(const Vec3* axis, float angle); // 0x4b5760
    void Concat(const H_Matrix* other);                // 0x4b55e0 (thiscall, ret 4)
    void Multiply(const H_Matrix* a, const H_Matrix* b); // 0x4b5540: this = a * b
    float m[16];
};
#endif
// 2026-12-15 (iteration 232): H_Matrix is retired: RawMatrix is SceneTransform (include/unk_46c2c0.h), and Concat 0x4b55e0 is
// SceneTransform::Multiply(const SceneTransform*). The matrices below are SceneTransform. Old text:
#if 0
struct H_Matrix : RawMatrix {
    H_Matrix() {}
    ~H_Matrix() {}
    void Concat(const H_Matrix* other);                // 0x4b55e0 (thiscall, ret 4)
};
#endif

// A plain vector (no destructor): the result of Vec3 operator- (0x414330).
struct H_V3 {
    float x, y, z;
};

// A vector with an (empty) destructor whose difference is the out-of-line 0x414330.
struct H_Vec {
    H_Vec() {}
    H_Vec(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    // fakematch: 2026-12-24 (iteration 341): the copy moves dwords; `Vec3 d(ctrl10);` or a plain float copy leaves
    // UpdateVisuals at 5024 of 5036 bytes (1597 differ).
    H_Vec(const H_Vec& o)
    {
        *(int*)&x = *(const int*)&o.x;
        *(int*)&y = *(const int*)&o.y;
        *(int*)&z = *(const int*)&o.z;
    }
    ~H_Vec() {}
    H_Vec& operator-=(float k) { x -= k; return *this; }
    // 2026-12-15 (iteration 230): the two difference sites in Car::UpdateVisuals use Vec3 temporaries (Vec3::operator- 0x414330); stand-in operator retired:
#if 0
    H_V3 operator-(const H_Vec& o) const; // 0x414330
#endif
    float x, y, z;
};

// A model part of the interior (0x12c bytes): position at +0x14, matrix at +0x20, flag bits at +0xc.
struct H_Rgba {
    H_Rgba() {}
    H_Rgba(float r_, float g_, float b_, float a_) { r = r_; g = g_; b = b_; a = a_; }
    float r, g, b, a;
};
// 2026-12-15 (iteration 240): H_Part is the ModelObject (0x12c bytes, include/model_object.h): pos / matrix / boxMin / boxMax are
// SceneNode::position / local / boundsA.a.z / boundsA.b.z, Show 0x4b2b90 is SceneNode::Detach and SetParent 0x4b2b30 SceneNode::AttachTo
// (the parent is the CarBody). Old text:
#if 0
struct H_Part {
    void Show();                       // 0x4b2b90
    void SetParent(void* parent);      // 0x4b2b30
    BYTE unk0[0x14];
    H_Vec pos;                         // 0x14
    SceneTransform matrix;                   // 0x20
    BYTE unk60[0xa8 - 0x60];
    float boxMin;                      // 0xa8
    BYTE unkac[0xb4 - 0xac];
    float boxMax;                      // 0xb4
};
#endif

// A coloured/model slot of the car (Car+0x2074..0x207c): the part object is at +0xc.
struct H_Slot {
    BYTE unk0[0xc];
#if 0 // 2026-12-15 (iteration 240): ModelObject (H_Part retired)
    H_Part* part;                      // 0x0c
#endif
    ModelObject* part;                 // 0x0c
    BYTE unk10[4];
    Vec3 pos;                          // 0x14
};

// 2026-12-15 (iteration 222): the three one-method views below were phantoms (0x4021b0 is MeshSet::Interp, 0x476fa0 WindowRain::Update,
// 0x46e2d0 CarRain::Update); the Car members at 0x1ff8 / 0x2004 / 0x2008 are the real classes. Old text:
#if 0
struct H_Wiper {
    void SetAngle(float t);            // 0x4021b0
};
struct H_Emitter {
    void Update(float dt, float xMin, float xMax, float yMin, float yMax); // 0x476fa0
};
struct H_Rain {
    void Update(float dt);             // 0x46e2d0
};
#endif
struct H_Flap {
    BYTE unk0[0x20];
    SceneTransform matrix;                   // 0x20
};
// 2026-12-15 (iteration 240): H_Body is the CarBody (include/unk_41b9e0.h): m is SceneNode::local, vel CarBody::vel. Old text:
#if 0
struct H_Body {
    BYTE unk0[0x20];
    float m[11];                       // 0x20: rows 0x20/0x30/0x40
    BYTE unk4c[0x1cc - 0x4c];
    Vec3 vel;                          // 0x1cc
};
#endif
struct H_Colours {
    BYTE unk0[0x65c];
    H_Rgba colour[4];                  // 0x65c
};
struct H_Lamp {
    BYTE unk0[0x88];
    H_Rgba colour;                     // 0x88
};
struct H_PtrVec {
    BYTE alloc;
    H_Lamp** first;                    // 0x04
    H_Lamp** last;                     // 0x08
    H_Lamp** end;                      // 0x0c
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
};

// The Car as 0x453940 sees it (raw view cast from this).
struct H_Car {
    BYTE unk0[0x24];
#if 0 // 2026-12-15 (iteration 240): CarBody (H_Body retired)
    H_Body* body;                      // 0x24
#endif
    CarBody* body;                     // 0x24
    BYTE unk28[0xdb8 - 0x28];
    Drivetrain drive;                  // 0xdb8 (0x1e8 bytes)
    BYTE unkfa0[0xfe8 - 0xfa0];
    float unkfe8;                      // 0xfe8
    float thrLo;                       // 0xfec
    float thrHi;                       // 0xff0
    BYTE unkff4[0x1018 - 0xff4];
    Vec3 iniOffset;                    // 0x1018
    BYTE unk1024[0x12f4 - 0x1024];
    float hoodGain;                    // 0x12f4
    float trunkGain;                   // 0x12f8
    BYTE unk12fc[4];
    float wiperSpeed;                  // 0x1300
    BYTE unk1304[0x130c - 0x1304];
    float wipeLo1;                     // 0x130c
    float wipeHi1;                     // 0x1310
    float wipeLo2;                     // 0x1314
    float wipeHi2;                     // 0x1318
    BYTE unk131c[0x1340 - 0x131c];
    float handbrake;                   // 0x1340
    BYTE unk1344[0x134c - 0x1344];
    float steer;                       // 0x134c
    BYTE unk1350[0x13fc - 0x1350];
    H_Vec ctrl10;                      // 0x13fc
    BYTE unk1408[0x14fc - 0x1408];
    H_Colours* colours;                // 0x14fc
    BYTE unk1500[0x1e00 - 0x1500];
    float unk1e00;                     // 0x1e00
    BYTE unk1e04[0x1f10 - 0x1e04];
    float rpmScale;                    // 0x1f10
    float speedScale;                  // 0x1f14
    BYTE unk1f18[0x1f3c - 0x1f18];
    float trunkPos;                    // 0x1f3c
    BYTE unk1f40[4];
    float trunkLimit;                  // 0x1f44
    BYTE unk1f48[0x1f58 - 0x1f48];
    float hoodPos;                     // 0x1f58
    BYTE unk1f5c[4];
    float hoodLimit;                   // 0x1f60
    BYTE unk1f64[0x1f68 - 0x1f64];
    H_Flap* hood;                      // 0x1f68
    H_Flap* trunk;                     // 0x1f6c
    SceneTransform hoodMatrix;               // 0x1f70
    SceneTransform trunkMatrix;              // 0x1fb0
    BYTE unk1ff0[0x1ff8 - 0x1ff0];
#if 0 // 2026-12-15 (iteration 222): superseded by the real type below
    H_Wiper* wiper;                    // 0x1ff8
#endif
    MeshSet* wiper;                    // 0x1ff8
    int wiperOn;                       // 0x1ffc
    float wiperPhase;                  // 0x2000
#if 0 // 2026-12-15 (iteration 222): superseded by the real type below
    H_Emitter* emitter;                // 0x2004
#endif
    WindowRain* emitter;               // 0x2004
#if 0 // 2026-12-15 (iteration 222): superseded by the real type below
    H_Rain* rain;                      // 0x2008
#endif
    CarRain* rain;                     // 0x2008
    BYTE unk200c[0x2018 - 0x200c];
#if 0 // 2026-12-15 (iteration 240): ModelObject (H_Part retired)
    H_Part* part2018;                  // 0x2018
    H_Part* part201c;                  // 0x201c
    H_Part* part2020;                  // 0x2020
    H_Part* part2024;                  // 0x2024
#endif
    ModelObject* part2018;             // 0x2018
    ModelObject* part201c;             // 0x201c
    ModelObject* part2020;             // 0x2020
    ModelObject* part2024;             // 0x2024
    BYTE unk2028[0x2048 - 0x2028];
#if 0 // 2026-12-15 (iteration 240): ModelObject (H_Part retired)
    H_Part* driver;                    // 0x2048
#endif
    ModelObject* driver;               // 0x2048
    BYTE unk204c[0x2054 - 0x204c];
#if 0 // 2026-12-15 (iteration 240): ModelObject (H_Part retired)
    H_Part* indicatorSpeed;            // 0x2054
    H_Part* indicatorRpm;              // 0x2058
#endif
    ModelObject* indicatorSpeed;       // 0x2054
    ModelObject* indicatorRpm;         // 0x2058
    Vec3 vec205c;                      // 0x205c
    Vec3 vec2068;                      // 0x2068
    H_Slot* colourA;                   // 0x2074
    H_Slot* colourB;                   // 0x2078
    H_Slot* colourC;                   // 0x207c
    BYTE unk2080[0x2098 - 0x2080];
    float steerHalf;                   // 0x2098
    float level209c;                   // 0x209c
    float level20a0;                   // 0x20a0
    int flag20a4;                      // 0x20a4
    float noise;                       // 0x20a8
    Vec3 vec20ac;                      // 0x20ac
    Vec3 vec20b8;                      // 0x20b8
    Vec3 vec20c4;                      // 0x20c4
    Vec3 vec20d0;                      // 0x20d0
    BYTE unk20dc[0x1bcac - 0x20dc];
    float lamp[4];                     // 0x1bcac
    BYTE unk1bcbc[0x1bcc4 - 0x1bcbc];
    H_PtrVec lamps;                    // 0x1bcc4
    BYTE unk1bcd4[0x1befc - 0x1bcd4];
    int replayMode;                    // 0x1befc
};

// Adds the offset to a position (inline function with pointer arguments in the original).
// 2026-12-15 (iteration 240): takes the part's SceneNode::position (was `inline void H_AddPos(H_Vec* p, const Vec3* o)`).
inline void H_AddPos(ScenePoint* p, const Vec3* o)
{
    float a = o->x; p->x = a + p->x;
    a = o->y; p->y = a + p->y;
    a = o->z; p->z = a + p->z;
}

inline float H_Dot(const H_Vec* a, const float* b)
{
    return a->x * b[0] + a->y * b[1] + a->z * b[2];
}

static const float H_kSpeedLo = 5.0f;   // 0x4e1ad8
static const float H_kSpeedHi = 20.0f;  // 0x4e1adc

inline float H_Ratio(float a, float b)
{
    return a / b;
}

// Unit-length scaling of a three-float vector (inline function in the original).
inline void H_Normalize(float* v)
{
    // 2026-12-24 (iteration 337): Vec3's own Length() and operator*= (was the H_V3 view, a steering tag, resolved here, not in H_NormalizeDriver). Previous lines: commit f36ec135.
    Vec3& row = *(Vec3*)v;
    row *= 1.0f / row.Length();
}

// The same scaling at the driver basis, where the original multiplies x as `fld x; fmul st,st(1)`.
inline void H_NormalizeDriver(float* v)
{
    // fakematch: H_V3 view as in H_Normalize
    H_V3* p = (H_V3*)v;
    float len = (float)sqrt(p->x * p->x + p->y * p->y + p->z * p->z);
    // fakematch: a double inv used for x and narrowed for y/z gives the original's x operand order
    double inv = 1.0f / len;
    p->x *= inv;
    p->y *= (float)inv;
    p->z *= (float)inv;
}
// Same scaling with the squares summed x, z, y (part2020) and z, y, x (part2024).
inline void H_NormalizeXZY(float* v)
{
    float s = v[0] * v[0];
    s = v[2] * v[2] + s;
    s = v[1] * v[1] + s;
    float len = (float)sqrt(s);
    v[0] = v[0] * (1.0f / len); v[1] = (1.0f / len) * v[1]; v[2] = (1.0f / len) * v[2];
}
inline void H_NormalizeZYX(float* v)
{
    float s = v[2] * v[2];
    s = v[1] * v[1] + s;
    s = v[0] * v[0] + s;
    float len = (float)sqrt(s);
    v[0] = v[0] * (1.0f / len); v[1] = (1.0f / len) * v[1]; v[2] = (1.0f / len) * v[2];
}

// FUNCTION: RALLYTROPHY 0x453940
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`); the squared length is one sum, written the same way for all three square roots. Previous lines: commit a8c87605.
// Matches: basis rows normalised through an x/y/z view (square order), the driver row through a double inv (x operand order),
// and part2020/2024 build A and B by member copies after default construction, so the A.x load is not held behind
// copy-constructor stores. This function reacts to its local-symbol count: one added or merged local flips the x87
// operand order of `steer += noise` (and others), so keep the declarations as they are.
// History: analysis/history/unk_452b20.md
void Car::UpdateVisuals(float k)
{
    if (rainy && set1ff8) {
        float t = wiperPhase + wiperPhase;
        if (!(t < 1.0f)) {
            t = 2.0f - t;
        }
        float range1 = wiper1Angle[1] - wiper1Angle[0];
        float a1 = range1 * t + wiper1Angle[0];
        float range2 = wiper2Angle[1] - wiper2Angle[0];
        float b2 = range2 * t + wiper2Angle[0];
        wiperPhase = k * wiperAnimSpeed + wiperPhase;
        double phase = wiperPhase;
        double wrapped = phase - floor(phase);
        wiperPhase = (float)wrapped;
        float t2 = wiperPhase + wiperPhase;
        if (!(t2 < 1.0f)) {
            t2 = 2.0f - t2;
        }
        set1ff8->Interp(t2);
        float a2 = range1;
        a2 *= t2;
        a2 += wiper1Angle[0];
        float b1 = range2;
        b1 *= t2;
        b1 += wiper2Angle[0];
        if (a2 < a1) {
            float tmp = a2;
            a2 = a1;
            a1 = tmp;
        }
        if (b1 < b2) {
            float tmp = b1;
            b1 = b2;
            b2 = tmp;
        }
        if (((WindowRain*)obj2004)) {
            ((WindowRain*)obj2004)->Update(k, a1, a2, b2, b1);
        }
        if (((CarRain*)obj2008)) {
            ((CarRain*)obj2008)->Update(k);
        }
    }
    SceneTransform m;
    if (trunkCrash) {
        float limit = follower0.upper;
        float numerator = follower0.position * trunkMaxAngle;
        float angle = numerator / limit;
        m.SetIdentity();
        float c = (float)cos(angle);
        float s = (float)sin(angle);
        m.m[4] = 0.0f;
        m.m[5] = c;
        m.m[6] = s;
        m.m[8] = 0.0f;
        m.m[9] = -s;
        m.m[10] = c;
        trunkCrash->local.Multiply((SceneTransform*)&trunkMatrix, &m);
    }
    if (hoodCrash) {
        float limit = follower1.upper;
        float numerator = follower1.position * hoodMaxAngle;
        float angle = numerator / limit;
        m.SetIdentity();
        float c = (float)cos(angle);
        float s = (float)sin(angle);
        m.m[4] = 0.0f;
        m.m[5] = c;
        m.m[6] = -s;
        m.m[8] = 0.0f;
        m.m[9] = -m.m[6];
        m.m[10] = c;
        hoodCrash->local.Multiply((SceneTransform*)&hoodMatrix, &m);
    }
    static float shakeGain = unkfe8.x;
    static Vec3 up(0.0f, 1.0f, 0.0f);
    static Vec3 fwd(0.0f, 0.0f, 1.0f);
    SceneTransform basis;
    float speed = body->vel.Length();
    float steer = steerAnalog;
    float f1 = 0.0f;
    float a = (float)fabs(unk1e00);
    if (a > unkfe8.y) {
        if (a < unkfe8.z) {
            f1 = (a - unkfe8.y) / (unkfe8.z - unkfe8.y);
        } else {
            f1 = 1.0f;
        }
    }
    float shake;
    if (speed > H_kSpeedLo) {
        float f2 = 1.0f;
        if (speed < H_kSpeedHi) {
            f2 = (speed - H_kSpeedLo) / (H_kSpeedHi - H_kSpeedLo);
        }
        shake = ((rand() & 0x7fff) * 6.103515625e-05f - 1.0f) * (f2 * 0.4f + f1 * 0.6f);
    } else {
        shake = ((rand() & 0x7fff) * 6.103515625e-05f - 1.0f) * f1;
    }
    shake *= shakeGain;
    float keep = (float)pow(1e-5f, k);
    noise = (1.0f - keep) * shake + noise * keep;
    steer += noise;
    if (steer < -1.0f) {
        steer = -1.0f;
    } else if (steer > 1.0f) {
        steer = 1.0f;
    }
    if (steering) {
        ModelObject* o = steering;
        basis.m[8] = o->local.m[8];
        basis.m[9] = o->local.m[9];
        basis.m[10] = o->local.m[10];
        X87Cross(&basis.m[0], &up.x, &basis.m[8]);
        H_NormalizeDriver(&basis.m[0]);
        X87Cross(&basis.m[4], &basis.m[8], &basis.m[0]);
        float angle = steer * 1.5707964f;
        SceneTransform tmp;
        tmp.FromAxisAngle(fwd, angle);
        tmp.m[12] = o->local.m[12];
        tmp.m[13] = o->local.m[13];
        tmp.m[14] = o->local.m[14];
        o->local = tmp;
        o->local.Multiply(&basis);
    }
    if (indicatorRpm) {
        ModelObject* o = indicatorRpm;
        basis.m[8] = vec2068.x;
        basis.m[9] = vec2068.y;
        basis.m[10] = vec2068.z;
        X87Cross(&basis.m[0], &up.x, &basis.m[8]);
        H_Normalize(&basis.m[0]);
        X87Cross(&basis.m[4], &basis.m[8], &basis.m[0]);
        float r = drivetrain.GetSmoothedRpm() / interiorRpmMax;
        if (r > 1.0f) {
            r = 1.0f;
        }
        float angle = (r + r - 1.0f) * 2.3561945f;
        o->local.FromAxisAngle(fwd, angle);
        o->local.Multiply(&basis);
    }
    if (indicatorSpeed) {
        ModelObject* o = indicatorSpeed;
        basis.m[8] = vec205c.x;
        basis.m[9] = vec205c.y;
        basis.m[10] = vec205c.z;
        X87Cross(&basis.m[0], &up.x, &basis.m[8]);
        H_Normalize(&basis.m[0]);
        X87Cross(&basis.m[4], &basis.m[8], &basis.m[0]);
        float r = body->vel.Length() * 3.6f / interiorSpeedMax;
        if (r > 1.0f) {
            r = 1.0f;
        }
        float angle = (r + r - 1.0f) * 2.3561945f;
        o->local.FromAxisAngle(fwd, angle);
        o->local.Multiply(&basis);
    }
    if (unk2020) {
        unk2020->Detach();
    }
    if (unk2024) {
        unk2024->Detach();
    }
    mix0 = (steer + 1.0f) * 0.5f;
    if (colourA) {
        ModelObject* p = colourA->owner;
        unk2020 = p;
        if (p) {
            p->position.x = colourA->tint.x;
            p->position.y = colourA->tint.y;
            p->position.z = colourA->tint.z;
            p->AttachTo(body);
        }
    }
    float level;
    if (replayMode == 2) {
        level = shiftProgress;
    } else {
        level = drivetrain.GetShiftProgress();
        if (handbrake > 0.01f) {
            if (level < handbrake) {
                level = handbrake;
            }
        }
    }
    if (level > 0.0f) {
        mix1 = level;
        shifting = 1;
        if (colourC) {
            ModelObject* p = colourC->owner;
            unk2024 = p;
            if (p) {
                p->position.x = colourC->tint.x;
                p->position.y = colourC->tint.y;
                p->position.z = colourC->tint.z;
                p->AttachTo(body);
            }
        }
    } else if (colourB) {
        ModelObject* p = colourB->owner;
        unk2024 = p;
        if (p) {
            p->position.x = colourB->tint.x;
            p->position.y = colourB->tint.y;
            p->position.z = colourB->tint.z;
            p->AttachTo(body);
        }
        mix1 = mix0;
        shifting = 0;
    }
    float keep1 = (float)pow(9.999999974752427e-07, k);
    float keep2 = (float)pow(1.9999999494757503e-05, k);
    float gain1 = 1.0f - keep1;
    float gain2 = 1.0f - keep2;
    H_Vec d((const H_Vec&)ctrl10);
    H_Vec loc;
    {
        float lenSq = d.y * d.y + d.z * d.z + d.x * d.x;
        float scale;
        if (lenSq > 196.0f) {
            scale = 1.0f / (float)sqrt(d.y * d.y + d.z * d.z + d.x * d.x);
        } else if (lenSq < 4.0f) {
            d.z = 0.0f;
            d.y = 0.0f;
            d.x = 0.0f;
            goto scaled;
        } else {
            float len = (float)sqrt(lenSq);
            float inv = 1.0f / (float)sqrt(d.y * d.y + d.z * d.z + d.x * d.x);
            d.x *= inv;
            d.y *= inv;
            d.z *= inv;
            scale = (len - 2.0f) * 0.083333336f;
        }
        d.x *= scale;
        d.y *= scale;
        d.z *= scale;
    }
scaled:
    loc.x = d.z * body->local.m[2];
    loc.x = d.y * body->local.m[1] + loc.x;
    loc.x = d.x * body->local.m[0] + loc.x;
    loc.y = d.z * body->local.m[6];
    loc.y = d.y * body->local.m[5] + loc.y;
    loc.y = d.x * body->local.m[4] + loc.y;
    loc.z = d.z * body->local.m[10];
    loc.z = d.y * body->local.m[9] + loc.z;
    loc.z = d.x * body->local.m[8] + loc.z;
    vec20ac.x = loc.x * gain1 + keep1 * vec20ac.x;
    vec20ac.y = loc.y * gain1 + keep1 * vec20ac.y;
    vec20ac.z = loc.z * gain1 + keep1 * vec20ac.z;
    vec20b8.x = loc.x * gain2 + keep2 * vec20b8.x;
    vec20b8.y = loc.y * gain2 + keep2 * vec20b8.y;
    vec20b8.z = loc.z * gain2 + keep2 * vec20b8.z;
    if (obj201c) {
        ModelObject* p = obj201c;
        float t = loc.x * 0.024f;
        p->position.x = vec20d0.x - t;
        p->position.y = vec20d0.y - loc.y * 0.02f;
        p->position.z = vec20d0.z - loc.z * 0.02f;
        H_AddPos(&p->position, (const Vec3*)&driverLoc);
        if (obj2018) {
            ModelObject* q = obj2018;
            q->position.x = vec20c4.x - t;
            q->position.y = vec20c4.y - loc.y * 0.024f;
            q->position.z = vec20c4.z - loc.z * 0.016f;
            H_AddPos(&q->position, (const Vec3*)&driverLoc);
        }
        if (unk2020) {
            ModelObject* q = unk2020;
            Vec3 A;
            Vec3 B;
            A.x = q->position.x;
            A.y = q->position.y;
            A.z = q->position.z;
            B.x = q->position.x;
            B.y = q->position.y;
            B.z = q->position.z;
            A.z = q->boundsA.a.z;
            B.z = q->boundsA.b.z;
            A.x -= t;
            A.y = A.y - loc.y * 0.024f;
            Vec3 dir2 = B - A;
            H_NormalizeXZY(&dir2.x);
            q->local.m[8] = dir2.x;
            q->local.m[9] = dir2.y;
            q->local.m[10] = dir2.z;
            X87Cross(&q->local.m[0], &up.x, &dir2.x);
            X87Cross(&unk2020->local.m[4], &dir2.x, &unk2020->local.m[0]);
            unk2020->position.z = unk2020->position.z - loc.z * 0.008f;
            H_AddPos(&unk2020->position, (const Vec3*)&driverLoc);
        }
        if (unk2024) {
            ModelObject* q = unk2024;
            Vec3 A;
            Vec3 B;
            A.x = q->position.x;
            A.y = q->position.y;
            A.z = q->position.z;
            B.x = q->position.x;
            B.y = q->position.y;
            B.z = q->position.z;
            A.z = q->boundsA.a.z;
            B.z = q->boundsA.b.z;
            A.x -= t;
            A.y = A.y - loc.y * 0.024f;
            Vec3 dir2 = B - A;
            H_NormalizeZYX(&dir2.x);
            q->local.m[8] = dir2.x;
            q->local.m[9] = dir2.y;
            q->local.m[10] = dir2.z;
            X87Cross(&q->local.m[0], &up.x, &dir2.x);
            X87Cross(&unk2024->local.m[4], &dir2.x, &unk2024->local.m[0]);
            unk2024->position.z = unk2024->position.z - loc.z * 0.008f;
            H_AddPos(&unk2024->position, (const Vec3*)&driverLoc);
        }
        H_Vec w;
        float wa = loc.x * -0.3f;
        w.z = loc.z * -0.2f;
        float n = (float)sqrt(w.z * w.z + wa * wa + 1.0f);
        float inv = 1.0f / n;
        w.x = wa * inv;
        w.y = inv;
        w.z = inv * w.z;
        SceneTransform tmp;
        X87Cross(&tmp.m[0], &w.x, &fwd.x);
        tmp.m[4] = w.x;
        tmp.m[5] = w.y;
        tmp.m[6] = w.z;
        X87Cross(&tmp.m[8], &tmp.m[0], &tmp.m[4]);
        float angle = steerAnalog * -0.2617994f;
        p->local.FromAxisAngle(up, angle);
        p->local.Multiply(&tmp);
    }
    this->UpdateDriverTilt();
    if (vec1bcc4.size() != 0) {
        float sum = 0.0f;
        for (int j = 0; j < 4; j++) {
            float x = mix[j];
            if (x <= 0.0f) {
                mix[j] = 0.0f;
            } else {
                sum += x;
            }
        }
        H_Rgba acc(0.0f, 0.0f, 0.0f, 0.0f);
        if (sum > 0.001f) {
            const H_Rgba* tbl = ((H_Colours*)stageRef.stage)->colour;
            for (int i = 0; i < 4; i++) {
                float w = mix[i] / sum;
                acc.r += w * tbl[i].r;
                acc.g += w * tbl[i].g;
                acc.b += w * tbl[i].b;
                acc.a += w * tbl[i].a;
            }
            acc.r *= 0.003921569f;
            acc.g *= 0.003921569f;
            acc.b *= 0.003921569f;
            acc.a *= 0.003921569f;
            if (sum < 1.0f) {
                acc.a *= sum;
            }
        }
        for (unsigned int n = 0; n < vec1bcc4.size(); n++) {
            H_Lamp* l = (H_Lamp*)vec1bcc4[n];
            l->colour = acc;
        }
    }
}

// Compiler-generated: the atexit callbacks of the function statics of 0x453940 (empty Vec3 destructors).

// FUNCTION: RALLYTROPHY 0x454cf0
// SYMBOL: _$E20
typedef void Generated_454cf0();

// FUNCTION: RALLYTROPHY 0x454d00
// SYMBOL: _$E19
typedef void Generated_454d00();

// ---- F: interior tilt (0x454d10) ----

// A plain vector (no destructor: the function has no unwind frame).
// 2026-12-24 (iteration 341): the views F2_V, F2_Rot, F2_Part, F2_CarView and F2_BodyView are gone: Vec3, SceneTransform, ModelObject, Car and CarBody. Previous lines: commit a8c87605.

// The cross product *a x *b into *dst (inline assembler in the original).
inline void F2_Cross(Vec3* dst, const Vec3* a, const Vec3* b)
{
    __asm {
        mov ecx, a
        mov edx, b
        mov eax, dst
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx]
        fxch st(2)
        fsubp st(5), st
        fsubp st(3), st
        fsubp st(1), st
        fxch st(2)
        fstp dword ptr [eax]
        fstp dword ptr [eax+4]
        fstp dword ptr [eax+8]
    }
}

// 2026-12-24 (iteration 341): the helpers F2_Copy3 / F2_Copy4 are plain Vec3 assignments. Previous lines: commit a8c87605.

// FUNCTION: RALLYTROPHY 0x454d10
// 2026-12-24 (iteration 341): on the Car's own members (was the view F2_CarView); the arm's rows are read through SceneTransform::Row. Previous lines: commit a8c87605.
// The volatile v.y/v.z scales stay (`v.y *= k` with a k local in both branches); `static axis` is declared after the
// second normalise (plain `d.x *= -0.3f; d.y = 1.0f; d.z *= -0.2f`); r1 is copied by F2_Copy4 before the r1 pointer.
// History: analysis/history/unk_452b20.md
void Car::UpdateDriverTilt()
{
    Vec3 v = ctrl11;
    float len2 = v.z * v.z + v.y * v.y + v.x * v.x;
    if (len2 > 196.0f) {
        // fakematch: the volatile y/z scales keep v.y/v.z in memory as the original does (without them VC6 keeps
        // them on the x87 stack across the branches).
        float k = 1.0f / v.Length();
        v.x *= k;
        *(volatile float*)&v.y *= k;
        *(volatile float*)&v.z *= k;
    } else if (len2 < 4.0f) {
        v.x = 0.0f;
        v.z = 0.0f;
        v.y = 0.0f;
    } else {
        float len = (float)sqrt(len2);
        float k = (len - 2.0f) / (len * 12.0f);
        v.x *= k;
        *(volatile float*)&v.y *= k;
        *(volatile float*)&v.z *= k;
    }
    CarBody* b = body;
    Vec3 d;
    { float q = v.y * b->local.m[1]; q = v.z * b->local.m[2] + q; d.x = v.x * b->local.m[0] + q; }
    { float q = v.y * b->local.m[5]; q = v.z * b->local.m[6] + q; d.y = v.x * b->local.m[4] + q; }
    { float q = v.y * b->local.m[9]; q = v.z * b->local.m[10] + q; d.z = v.x * b->local.m[8] + q; }
    ModelObject* a = obj2028;
    if (a) {
        Vec3 t = vec2030;
        t.x = t.x - d.x * 0.024f;
        t.y = t.y - d.y * 0.024f;
        t.z = t.z - d.z * 0.016f;
        a->position = t;
        a->position.x += coDriverLoc.x;
        a->position.y += coDriverLoc.y;
        a->position.z += coDriverLoc.z;
    }
    ModelObject* q = obj202c;
    if (q) {
        Vec3 t = vec203c;
        t.x = t.x - d.x * 0.024f;
        t.y = t.y - d.y * 0.02f;
        t.z = t.z - d.z * 0.02f;
        q->position = t;
        q->position.x += coDriverLoc.x;
        q->position.y += coDriverLoc.y;
        q->position.z += coDriverLoc.z;
        d.x = d.x * -0.3f;
        d.y = 1.0f;
        d.z = d.z * -0.2f;
        float inv = 1.0f / d.Length();
        d.x *= inv;
        d.y *= inv;
        d.z *= inv;
        static Vec3 axis(0.0f, 0.0f, 1.0f);
        SceneTransform* R = &q->local;
        Vec3* r0 = &R->Row(0);
        F2_Cross(r0, &d, &axis);
        R->Row(1) = d;
        F2_Cross(&R->Row(2), r0, &R->Row(1));
    }
}

// Atexit callback of the function static `axis` of 0x454d10 (the empty ~Vec3).

// FUNCTION: RALLYTROPHY 0x455060
// SYMBOL: _$E22
typedef void Generated_455060();

// 2026-12-23 (iteration 320): `#pragma function(strcmp)` retired with the strcmp calls of LoadDriver (they are _stricmp).

// ---- group I: LoadDriver (0x455070) ----

// 2026-12-15 (iteration 222): LoadDriverPoly, LoadDriverPart and LoadDriverModelFile were views of PolyObject, ModelFilePart and ModelFile
// (include/unk_45e480.h; the constructor and destructor 0x4af950 / 0x4afe20 are ModelFile's), so LoadDriver uses those. LoadDriverObject is
// the model-part object ModelObject (SceneNode::AttachTo 0x4b2b30, position at +0x14); only its constructor 0x4a6910, which takes the
// ModelFilePart, stays declared here (ModelObject's takes a ModelObject*; needs ModelFile::parts typed as ModelObject* in the header). Old text:
#if 0
// Anything the loaded model owns through a pointer and deletes virtually.
class LoadDriverPoly {
public:
    virtual ~LoadDriverPoly();
};
// A part of a .bmf model (name pointer at +0x118).
struct LoadDriverPart {
    BYTE unk0[0x118];
    char* name;                        // 0x118
};
// The loaded .bmf model (0x80 bytes, ctor 0x4af950, dtor 0x4afe20): parts at +0x28, owned objects at +0x48.
class LoadDriverModelFile {
public:
    LoadDriverModelFile(const char* path, const char* dir, void* cache, void* materials, int flag); // 0x4af950
    ~LoadDriverModelFile();            // 0x4afe20
    BYTE unk0[0x28];
    std::vector<LoadDriverPart*> parts; // 0x28
    BYTE unk38[0x48 - 0x38];
    std::vector<LoadDriverPoly*> objects; // 0x48
    BYTE unk58[0x80 - 0x58];
};
// A model-part object (0x12c bytes, ctor 0x4a6910).
class LoadDriverObject {
public:
    LoadDriverObject(LoadDriverPart* part); // 0x4a6910
    void SetParent(void* parent);      // 0x4b2b30
    BYTE unk0[0x14];
    float pivot[3];                    // 0x14
    BYTE unk20[0x12c - 0x20];
};
#endif
// 2026-12-15 (iteration 245): LoadDriverObject is ModelObject (its constructor 0x4a6910 is ModelObject(const ModelObject*); ModelFilePart is
// ModelObject). Old text:
#if 0
class LoadDriverObject : public ModelObject {
public:
    LoadDriverObject(ModelFilePart* part); // 0x4a6910
};
#endif
// 2026-12-15 (iteration 239): LoadDriverMeshSet is MeshSet (include/mesh_set.h: ctor 0x401c10, Load 0x401cf0); the arm / transmission
// members are MeshSet*. Old text:
#if 0
// A mesh container (0x20 bytes, ctor 0x401c10, loader 0x401cf0).
class LoadDriverMeshSet {
public:
    LoadDriverMeshSet();               // 0x401c10
#if 0 // 2026-12-15 (iteration 222): superseded by the real type below
    void Load(LoadDriverModelFile* file); // 0x401cf0
#endif
    void Load(ModelFile* file);        // 0x401cf0
    BYTE unk0[0x20];
};
#endif
// Car fields written by LoadDriver.
struct LoadDriverView {
    BYTE unk0[0x24];
#if 0 // 2026-12-15 (iteration 222): superseded by the real type below
    void* body;                        // 0x24
#endif
    class CarBody* body;               // 0x24
    BYTE unk28[0xfa4 - 0x28];
#if 0 // 2026-12-15 (iteration 222): superseded by the real type below
    void* cache;                       // 0xfa4
#endif
    CarTextureCache* cache;            // 0xfa4
    BYTE unkfa8[4];
    BYTE materials[4];                 // 0xfac
    BYTE unkfb0[0x2018 - 0xfb0];
#if 0 // 2026-12-15 (iteration 245): LoadDriverObject is ModelObject
    LoadDriverObject* driverBody;      // 0x2018
    LoadDriverObject* driverHead;      // 0x201c
    BYTE unk2020[0x2028 - 0x2020];
    LoadDriverObject* coDriverBody;    // 0x2028
    LoadDriverObject* coDriverHead;    // 0x202c
#endif
    ModelObject* driverBody;           // 0x2018
    ModelObject* driverHead;           // 0x201c
    BYTE unk2020[0x2028 - 0x2020];
    ModelObject* coDriverBody;         // 0x2028
    ModelObject* coDriverHead;         // 0x202c
    float coBodyPos[3];                // 0x2030
    float coHeadPos[3];                // 0x203c
    BYTE unk2048[0x2080 - 0x2048];
#if 0 // 2026-12-15 (iteration 239): MeshSet (LoadDriverMeshSet retired)
    LoadDriverMeshSet* armLeftLo;      // 0x2080
    LoadDriverMeshSet* armLeftHi;      // 0x2084
    LoadDriverMeshSet* armRightLo;     // 0x2088
    LoadDriverMeshSet* armRightHi;     // 0x208c
    LoadDriverMeshSet* transLo;        // 0x2090
    LoadDriverMeshSet* transHi;        // 0x2094
#endif
    MeshSet* armLeftLo;      // 0x2080
    MeshSet* armLeftHi;      // 0x2084
    MeshSet* armRightLo;     // 0x2088
    MeshSet* armRightHi;     // 0x208c
    MeshSet* transLo;        // 0x2090
    MeshSet* transHi;        // 0x2094
    BYTE unk2098[0x20c4 - 0x2098];
    float driverBodyPos[3];            // 0x20c4
    float driverHeadPos[3];            // 0x20d0
};


// std::string operations the original keeps out of line at some call sites and expands inline at others (VC6 spends
// a small inline budget per function). The view has the layout of std::string (allocator, _Ptr, _Len, _Res);
// Tidy 0x402700, Grow 0x402980, Eos 0x402960, append 0x403ba0, max_size 0x402aa0, _Copy 0x402ab0.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-24 (iteration 336): LoadDriverStr is a real std::string now. Previous lines: commit f36ec135.

static inline int Bal(int a) { return a; }
struct LDRaw { char a; char* ptr; size_t len; size_t res; };
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct LDStd : std::string {
    LDRaw& R() { return *(LDRaw*)this; }
    void Tidy(bool built);
    bool Grow(size_t n, bool trim);
    void Eos(size_t n);
    void AppendOut(const char* s, size_t n);
    size_t MaxSize() const;
    void Copy(size_t n);
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void AssignA(const char* s)
    {
        size_t n = strlen(s);
        if (Grow(n, true)) { memcpy(R().ptr, s, n); Eos(n); }
    }
    void AssignB(const char* s)
    {
        size_t n = strlen(s);
        if (Grow(n, true)) { memcpy(R().ptr, s, n); R().ptr[R().len = n] = 0; }
    }
    void AssignC(const char* s)
    {
        size_t n = strlen(s);
        if (MaxSize() < n) std::_Xlen();
        bool ok;
        char*& ptr = R().ptr;
        if (ptr != 0 && Refcnt(ptr) != 0 && Refcnt(ptr) != 255) {
            if (n == 0) { --Refcnt(ptr), Tidy(false); ok = false; }
            else { Copy(n); ok = true; }
        } else if (n == 0) { Tidy(true); ok = false; }
        else {
            if (31 < R().res || R().res < n) { Tidy(true); Copy(n); }
            ok = true;
        }
        if (ok) { memcpy(R().ptr, s, n); Eos(n); }
    }
    void AppendStd(const char* s) { append(s); }
    void AssignStd(const char* s) { assign(s); }
    void AppendA(const char* s)
    {
        size_t m = strlen(s);
        if (std::string::npos - R().len <= m) std::_Xlen();
        size_t n;
        if (0 < m && Grow(n = m + R().len, false)) { memcpy(R().ptr + R().len, s, m); Eos(n); }
    }
    void AppendB(const char* s)
    {
        size_t m = strlen(s);
        if (std::string::npos - R().len <= m) std::_Xlen();
        size_t n;
        if (0 < m && Grow(n = m + R().len, false)) { memcpy(R().ptr + R().len, s, m); R().ptr[R().len = n] = 0; }
    }
};

// FUNCTION: RALLYTROPHY 0x455070
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Car::LoadDriver(dir): loads <dir>driver.bmf and co_driver.bmf (bodies, heads, pivots), then the optional arm and
// transmission models.
// 2026-12-24 (iteration 340): with std::string, Vec3 positions and SetZero(Vec3&) (so without LDStd and the Bal calls) every call is right and 10
// bytes differ: the operand order of `len + n` and `ptr + len` in the last five appends. With the positions copied member by member the order is
// right, but four inline sites are missing at the end.
// path is an LDStd (std::string subclass, Grow/Eos/AppendOut out of line); the swapped sites use the real
// std::string assign/append.
// History: analysis/history/unk_452b20.md
void Car::LoadDriver(const char* dir)
{
    int i;
    LDStd path;
    {
        float* v = &vec20c4.x;
        v[0] = v[1] = v[2] = 0;
        v = &vec20d0.x;
        v[0] = v[1] = v[2] = 0;
        v = &vec2030.x;
        v[0] = v[1] = v[2] = 0;
        v = &vec203c.x;
        v[0] = v[1] = v[2] = 0;
    }
    path.AssignA(dir);
    path.AppendOut("driver.bmf", strlen("driver.bmf"));
    // 2026-12-15 (iteration 244): interim view cast: ModelFile is the one class of include/unk_4af950.h, whose constructor takes the List<Sprite*>
    // the loader fills; Car::materials (CarList<MaterialSprite*>, 0xfac) is that list (same layout, AddTail 0x4aecf0) until CarList is List.
#if 0
    ModelFile driver(path.c_str(), dir, textureCache, materials, 0);
#endif
    // 2026-12-16 (iteration 246): the interim cast is gone (ModelFile takes CarList<Sprite*>*, Car::materials is CarList<Sprite*>); was `(List<Sprite*>*)&materials`.
    ModelFile driver(path.c_str(), dir, textureCache, &materials, 0);
    for (i = 0; i < (int)driver.parts.size(); i++) {
        // 2026-12-15 (iteration 245): ModelFilePart is ModelObject (name is SceneNode::name); old lines:
#if 0
        ModelFilePart* part = driver.parts[i];
        const char* name = !part->name ? NullStr::Get() : part->name;
#endif
        ModelObject* part = driver.parts[i];
        const char* name = !part->name.ptr ? NullStr::Get() : part->name.ptr;
        // 2026-12-23 (iteration 320): bug fix, the four name tests are _stricmp (0x4ce290 folds case); they were strcmp. The byte match cannot see a call target.
        if (!_stricmp(name, "driver_body")) {
            ModelObject* o = new ModelObject(part); // 2026-12-15 (iteration 245): was `LoadDriverObject* o = new LoadDriverObject(part);`
            obj2018 = o;
            vec20c4.x = o->position.x;
            vec20c4.y = o->position.y;
            vec20c4.z = o->position.z;
        } else if (!_stricmp(name, "driver_head")) {
            ModelObject* o = new ModelObject(part); // 2026-12-15 (iteration 245): was `LoadDriverObject* o = new LoadDriverObject(part);`
            obj201c = o;
            vec20d0.x = o->position.x;
            vec20d0.y = o->position.y;
            vec20d0.z = o->position.z;
        }
    }
    for (i = 0; i < (int)driver.objects.size(); i++) {
        delete driver.objects[i];
    }
    path.AssignA(dir);
    path.AppendOut("co_driver.bmf", strlen("co_driver.bmf"));
    // 2026-12-15 (iteration 244): interim view cast: ModelFile is the one class of include/unk_4af950.h, whose constructor takes the List<Sprite*>
    // the loader fills; Car::materials (CarList<MaterialSprite*>, 0xfac) is that list (same layout, AddTail 0x4aecf0) until CarList is List.
#if 0
    ModelFile coDriver(path.c_str(), dir, textureCache, materials, 0);
#endif
    // 2026-12-16 (iteration 246): the interim cast is gone (ModelFile takes CarList<Sprite*>*, Car::materials is CarList<Sprite*>); was `(List<Sprite*>*)&materials`.
    ModelFile coDriver(path.c_str(), dir, textureCache, &materials, 0);
    for (i = 0; i < (int)coDriver.parts.size(); i++) {
        // 2026-12-15 (iteration 245): ModelFilePart is ModelObject (name is SceneNode::name); old lines:
#if 0
        ModelFilePart* part = coDriver.parts[i];
        const char* name = !part->name ? NullStr::Get() : part->name;
#endif
        ModelObject* part = coDriver.parts[i];
        const char* name = !part->name.ptr ? NullStr::Get() : part->name.ptr;
        if (!_stricmp(name, "co_driver_body")) {
            ModelObject* o = new ModelObject(part); // 2026-12-15 (iteration 245): was `LoadDriverObject* o = new LoadDriverObject(part);`
            obj2028 = o;
            vec2030.x = o->position.x;
            vec2030.y = o->position.y;
            vec2030.z = o->position.z;
            o->AttachTo(body);
        } else if (!_stricmp(name, "co_driver_head")) {
            ModelObject* o = new ModelObject(part); // 2026-12-15 (iteration 245): was `LoadDriverObject* o = new LoadDriverObject(part);`
            obj202c = o;
            vec203c.x = o->position.x;
            vec203c.y = o->position.y;
            vec203c.z = o->position.z;
            o->AttachTo(body);
        }
    }
    for (i = 0; i < (int)coDriver.objects.size(); i++) {
        delete coDriver.objects[i];
    }
// 2026-12-15 (iteration 244): interim view cast: ModelFile is the one class of include/unk_4af950.h, whose constructor takes the List<Sprite*>
// the loader fills; Car::materials (CarList<MaterialSprite*>, 0xfac) is that list (same layout, AddTail 0x4aecf0) until CarList is List.
// Old macro line: `        ModelFile file(path.c_str(), dir, textureCache, materials, 0);`
// 2026-12-16 (iteration 246): the macro's ModelFile line passes `&materials` (was `(List<Sprite*>*)&materials`: ModelFile takes CarList<Sprite*>*, Car::materials is CarList<Sprite*>).
#define LOADDRIVER_OPTIONAL(FILE, SLOT)                                                              \
    ASSIGN(path, dir);                                                                               \
    APPEND(path, FILE);                                                                              \
    if (File::Exists(path.c_str())) {                                                                \
        ModelFile file(path.c_str(), dir, textureCache, &materials, 0);                                      \
        MeshSet* set = new MeshSet;                                                                  \
        SLOT = set;                                                                               \
        set->Load(&file);                                                                            \
        for (i = 0; i < (int)file.objects.size(); i++) {                                             \
            delete file.objects[i];                                                                  \
        }                                                                                            \
    }
#define ASSIGN(s, d) s.AssignA(d)
#define APPEND(s, f) s.AppendOut(f, strlen(f))
    LOADDRIVER_OPTIONAL("arm_left_lo.bmf", set2080)
#undef ASSIGN
#undef APPEND
#define ASSIGN(s, d) s.AssignStd(d)
#define APPEND(s, f) s.AppendStd(f)
    LOADDRIVER_OPTIONAL("arm_left_hi.bmf", set2084)
    LOADDRIVER_OPTIONAL("arm_right_lo.bmf", set2088)
#undef APPEND
#define APPEND(s, f) s.AppendStd(f)
    LOADDRIVER_OPTIONAL("arm_right_hi.bmf", set208c)
    LOADDRIVER_OPTIONAL("transmission_lo.bmf", set2090)
#undef ASSIGN
#define ASSIGN(s, d) s.AssignC(d)
    LOADDRIVER_OPTIONAL("transmission_hi.bmf", set2094)
    Bal(1); Bal(1); Bal(1); Bal(1); 
}

// ---- J: wiper and rain loaders ----

// A part node of a loaded wiper/rain set: flags at +0x0c, parent link 0x4b2b30.
// 2026-12-15 (iteration 222): J_Node was a view of SceneNode (flags at +0x0c, SetParent is SceneNode::AttachTo 0x4b2b30); the node is a SceneNode. Old text:
#if 0
struct J_Node {
    BYTE unk0[0x0c];
    BYTE flags;                        // 0x0c
    void SetParent(void* parent);      // 0x4b2b30
};
#endif
// 2026-12-15 (iteration 239): J_WiperSet is MeshSet (include/mesh_set.h); its node at +0x0c is MeshSet::owner (a ModelObject). Old text:
#if 0
// The wiper set object (0x20 bytes, ctor 0x401c10 clears the first five dwords, load 0x401cf0).
struct J_WiperSet {
    J_WiperSet();                      // 0x401c10
    void Load(ModelFile* file);        // 0x401cf0
    BYTE unk0[0x0c];
#if 0 // 2026-12-15 (iteration 222): superseded by the real type below
    J_Node* node;                      // 0x0c
#endif
    SceneNode* node;                   // 0x0c
    BYTE unk10[0x20 - 0x10];
};
#endif
// The Car as the loaders see it.
struct J_CarView {
    BYTE unk0[0x1ffc];
    int wiperPresent;                  // 0x1ffc
    float wiperPhase;                  // 0x2000
};

// 2026-12-24 (iteration 340): LoadWipers uses std::string (its stand-in J_Path: commit 14e29c31).

// original: FUN_00455ec0 (thiscall, loads wipers.bmf of the car directory)
// FUNCTION: RALLYTROPHY 0x455ec0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::LoadWipers(const std::string& dir)
{
    rainy = 0;
    wiperPhase = 0.0f;
    if (slot == 0) {
        return;
    }
    std::string path(dir);
    path += ("wipers.bmf");
    if (!File::Exists(path.c_str())) {
        return;
    }
    // 2026-12-15 (iteration 244): interim view cast: ModelFile is the one class of include/unk_4af950.h, whose constructor takes the List<Sprite*>
    // the loader fills; Car::materials (CarList<MaterialSprite*>, 0xfac) is that list (same layout, AddTail 0x4aecf0) until CarList is List.
#if 0
    ModelFile file(path.c_str(), dir.c_str(), textureCache, &materials, 0);
#endif
    // 2026-12-16 (iteration 246): the interim cast is gone (ModelFile takes CarList<Sprite*>*, Car::materials is CarList<Sprite*>); was `(List<Sprite*>*)&materials`.
    ModelFile file(path.c_str(), dir.c_str(), textureCache, &materials, 0);
    MeshSet* wipers = new MeshSet;     // 2026-12-15 (iteration 239): was `J_WiperSet* wipers = new J_WiperSet; set1ff8 = (OwnedSet*)wipers;`
    set1ff8 = wipers;
    wipers->Load(&file);
    for (int i = 0; i < (int)file.objects.size(); i++) {
        delete file.objects[i];
    }
    SceneNode* node = wipers->GetOwner();   // 2026-12-15 (iteration 239): was wipers->node
    node->AttachTo(body);
    node->flags |= 1;
}

// The rain-drop fields of the Car (the wiper/rain geometry read from car.ini).
struct J_RainView {
    BYTE unk0[0x12fc];
    int rainCount;                     // 0x12fc
    float unk1300;                     // 0x1300
    float g0;                          // 0x1304
    float g1;                          // 0x1308
    float g2;                          // 0x130c
    float g3;                          // 0x1310
    float g4;                          // 0x1314
    float g5;                          // 0x1318
    float pos0[3];                     // 0x131c
    float pos1[3];                     // 0x1328
};
// An effect attached to the car body (non-virtual 0x4b2b30).
// 2026-12-24 (iteration 336): J_Effect::SetParent was SceneNode::AttachTo. Previous lines: commit f36ec135.

// Directory copy for the rain loader. Force the normal cleanup inline while retaining
// a real destructor for exception unwinding (matches the folded string dtor at 0x430720).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-24 (iteration 336): J_Path2 is a real std::string now. Previous lines: commit f36ec135.

// original: FUN_004560a0 (thiscall, loads rain_drop.bmf: the windscreen rain and the body rain)
// FUNCTION: RALLYTROPHY 0x4560a0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Evidence: ev_046b6a95d3842d3fb060ae2ee4e5601ea23699ece8452983e9576767a3153def.
// A named append destination preserves the target pointer/count register allocation.
void Car::LoadRainDrops(const std::string& dir)
{
    if (set1ff8 == 0) {
        return;
    }
    std::string path(dir);
    path.append("rain_drop.bmf");
    if (!File::Exists(path.c_str())) {
        return;
    }
    {
        // 2026-12-15 (iteration 244): interim view cast: ModelFile is the one class of include/unk_4af950.h, whose constructor takes the List<Sprite*>
        // the loader fills; Car::materials (CarList<MaterialSprite*>, 0xfac) is that list (same layout, AddTail 0x4aecf0) until CarList is List.
#if 0
        ModelFile file(path.c_str(), dir.c_str(), textureCache, &materials, 0);
#endif
        // 2026-12-16 (iteration 246): the interim cast is gone (ModelFile takes CarList<Sprite*>*, Car::materials is CarList<Sprite*>); was `(List<Sprite*>*)&materials`.
        ModelFile file(path.c_str(), dir.c_str(), textureCache, &materials, 0);
        WindowRain* rain = new WindowRain(0x80);
        obj2004 = (ModelObject*)rain;
        if (numWipers) {
            rain->AddView(0, (const Vec3*)&wiper1Pivot, wiperRadius[0], wiperRadius[1], wiper1Angle[0], wiper1Angle[1]);
            if (numWipers > 1) {
                ((WindowRain*)obj2004)->AddView(1, (const Vec3*)&wiper2Pivot, wiperRadius[0], wiperRadius[1], wiper2Angle[0], wiper2Angle[1]);
            }
        }
        WindowRain* emitter = (WindowRain*)obj2004;
        emitter->Init((RainScene*)&file);
        CarBody* parent = body;
        emitter->AttachTo(parent);
        CarRain* drops = new CarRain(0x20);
        obj2008 = (ModelObject*)drops;
        drops->Init((RainScene*)&file);
        drops->AttachTo(parent);
        drops->SetBounds((CarBodyObject*)parent, (CarBodyObject*)trunkCrash, (CarBodyObject*)hoodCrash);
        for (int i = 0; i < (int)file.objects.size(); i++) {
            delete file.objects[i];
        }
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration (init-table entry).

// FUNCTION: RALLYTROPHY 0x4563b0
// SYMBOL: _$E28
typedef void Generated_4563b0();

// FUNCTION: RALLYTROPHY 0x4563d0
// SYMBOL: _$E27
typedef void Generated_4563d0();
