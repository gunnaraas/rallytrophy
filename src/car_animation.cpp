// Car animation and model loaders (0x452b20-0x4563df, module end stub 0x4563b0). Map: analysis/range-450ee0.md
// section 4. Work groups F (lamp points 0x452b20, interior tilt 0x454d10), G (springs 0x452eb0), H (0x453940 and its
// static thunks), I (LoadDriver 0x455070) and J (wipers 0x455ec0, rain 0x4560a0); file-local helpers carry the
// group prefix.
// Formerly src/unk_452b20.cpp.
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car.h"
#include "stage.h"
#include "model_file.h"             // ModelFile (2026-12-15, iteration 244: its one definition)
#include "car_setup.h"
#include "tex_scroller.h"
#include "window_rain.h"
#include "car_rain.h"
#include "spring_follower.h"
#include "recorder_includes.h"
#include "car_render.h"             // RawVec4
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
// 2026-12-24 (iteration 341): F_CarView was the Car. Previous lines: commit 14e29c31.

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
    F_Set(p, 0.0f, 0.0f, body->ownBounds.max.z);
    F_Xform(&w.x, &p.x, body->local.m, &body->position.x);
    F_STORE(frontAcceleration);
    F_Set(p, 0.0f, 0.0f, body->ownBounds.min.z);
    F_Xform(&w.x, &p.x, body->local.m, &body->position.x);
    F_STORE(rearAcceleration);
    p = driverHeadPosition;
    p.x += driverLoc.x;
    p.y += driverLoc.y;
    p.z += driverLoc.z;
    F_Xform(&w.x, &p.x, body->local.m, &body->position.x);
    F_STORE(driverAcceleration);
    p = coDriverHeadPosition;
    p.x += coDriverLoc.x;
    p.y += coDriverLoc.y;
    p.z += coDriverLoc.z;
    F_Xform(&w.x, &p.x, body->local.m, &body->position.x);
    F_STORE(coDriverAcceleration);
}

// ---- G: Car springs (0x452eb0) ----

// The body of a car (Car+0x24) as the spring update reads it.
// 2026-12-24 (iteration 336): G_Body was the CarBody (include/unk_41b9e0.h). Previous lines: commit f36ec135.

// The Car members this function touches.
// 2026-12-24 (iteration 343): G_Car is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.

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
// History: analysis/history/car_animation.md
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
            // 2026-12-24 (iteration 348): a division (from 0.1 up to the 0.5 of the test above). Its reciprocal is not exactly 2.5, so it has
            // a constant of its own among the literals (0x4e1ae4) beside the 2.5f of the other files (0x4e1eb8). Previous lines: commit 136fa465.
            factor = ((float)sqrt(sp2) - 0.1f) / 0.4f;
        }
    }
    {
        G_Set(p, 0.0f, 0.0f, body->ownBounds.max.z);
        const float* trans = &body->position.x;
        const float* mat = body->local.m;
        const float* in = (const float*)&p;
        float* out = (float*)&world;
        G_TRANSFORM_ADD();
        G_Copy(frontAcceleration, body->PointVel(world) - frontAcceleration);
        G_Mul(frontAcceleration, invDt);
        G_AddRev(frontAcceleration, stepAcceleration);
    }
    {
        G_Set(p, 0.0f, 0.0f, body->ownBounds.min.z);
        const float* trans = &body->position.x;
        const float* mat = body->local.m;
        const float* in = (const float*)&p;
        float* out = (float*)&world;
        G_TRANSFORM_ADD();
        G_Copy(rearAcceleration, body->PointVel(world) - rearAcceleration);
        G_Mul(rearAcceleration, invDt);
        G_AddRev(rearAcceleration, stepAcceleration);
    }
    {
        G_Copy(p, driverHeadPosition);
        p += (const Vec3&)driverLoc;
        const float* trans = &body->position.x;
        const float* mat = body->local.m;
        const float* in = (const float*)&p;
        float* out = (float*)&world;
        G_TRANSFORM_ADD();
        G_Copy(driverAcceleration, body->PointVel(world) - driverAcceleration);
        G_Mul(driverAcceleration, invDt);
        G_AddRev(driverAcceleration, stepAcceleration);
        G_Mul(driverAcceleration, factor);
    }
    {
        G_Copy(p, coDriverHeadPosition);
        p += (const Vec3&)coDriverLoc;
        const float* trans = &body->position.x;
        const float* mat = body->local.m;
        const float* in = (const float*)&p;
        float* out = (float*)&world;
        G_TRANSFORM_ADD();
        G_Copy(coDriverAcceleration, body->PointVel(world) - coDriverAcceleration);
        G_Mul(coDriverAcceleration, invDt);
        G_AddRev(coDriverAcceleration, stepAcceleration);
        G_Mul(coDriverAcceleration, factor);
    }
    smoothAcceleration.x *= 0.5f;
    smoothAcceleration.y *= 0.5f;
    smoothAcceleration.z *= 0.5f;
    G_AddRev(smoothAcceleration, stepAcceleration * 0.5f);
    smoothRearAcceleration.x *= 0.5f;
    smoothRearAcceleration.y *= 0.5f;
    smoothRearAcceleration.z *= 0.5f;
    smoothRearAcceleration += rearAcceleration * 0.5f;
    smoothFrontAcceleration.x *= 0.5f;
    smoothFrontAcceleration.y *= 0.5f;
    smoothFrontAcceleration.z *= 0.5f;
    smoothFrontAcceleration += frontAcceleration * 0.5f;
    smoothDriverAcceleration.x *= 0.65f;
    smoothDriverAcceleration.y *= 0.65f;
    smoothDriverAcceleration.z *= 0.65f;
    smoothDriverAcceleration += driverAcceleration * (1.0f - 0.65f);
    smoothCoDriverAcceleration.x *= 0.65f;
    smoothCoDriverAcceleration.y *= 0.65f;
    smoothCoDriverAcceleration.z *= 0.65f;
    G_AddRev(smoothCoDriverAcceleration, coDriverAcceleration * (1.0f - 0.65f));
    if (hoodLoose) {
        Vec3 a;
        Vec3 b;
        {
            const float* mat = body->local.m;
            const float* in = (const float*)&hoodNormal;
            float* out = (float*)&a;
            G_TRANSFORM();
        }
        {
            const float* mat = body->local.m;
            const float* in = (const float*)&hoodDirection;
            float* out = (float*)&b;
            G_TRANSFORM();
        }
        float d = G_DotV(b, body->vel);
        float s = d * (float)fabs(d) * 0.001f;
        hoodSpring.Update(dt, G_DotC(a, smoothFrontAcceleration), a.y - s);
    }
    if (trunkLoose) {
        Vec3 a;
        Vec3 b;
        {
            const float* mat = body->local.m;
            const float* in = (const float*)&trunkNormal;
            float* out = (float*)&a;
            G_TRANSFORM();
        }
        {
            const float* mat = body->local.m;
            const float* in = (const float*)&trunkDirection;
            float* out = (float*)&b;
            G_TRANSFORM();
        }
        float d = G_DotV(b, body->vel);
        float s = d * (float)fabs(d) * 0.001f;
        trunkSpring.Update(dt, G_DotC(a, rearAcceleration), a.y + s);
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

// 2026-12-24 (iteration 347): H_V3, a plain vector without destructor (once the result type of Vec3 operator-, 0x414330), is gone: no user. Previous lines: commit eb74bfbf.
// The Vec3 that UpdateVisuals copies from Car::ctrl10, moved as dwords.
// fakematch: 2026-12-24 (iteration 341): the copy moves dwords; `Vec3 d(ctrl10);` or a plain float copy leaves
// UpdateVisuals at 5024 of 5036 bytes (1597 differ).
// 2026-12-25 (iteration 350): derives from Vec3 (was a second vector class; its other two uses are Vec3 now). Previous lines: commit 136fa465.
// 2026-12-15 (iteration 230): the two difference sites in Car::UpdateVisuals use Vec3 temporaries (Vec3::operator- 0x414330); the stand-in operator is retired.
// LEAD (2026-12-25, iteration 350): `d` lives in memory in the original (every read is an `fld [ebp-..]`), so something bound its address. Tried on a plain Vec3:
// operator*=, operator[], Length(), scale / length / "compress" helpers by reference, pointer and value: 4880..5024 bytes; memcpy 5030; dword stores
// through a free helper 5036 with 23 differing. Not found.
struct H_Vec : Vec3 {
    H_Vec(const Vec3& o)
    {
        *(int*)&x = *(const int*)&o.x;
        *(int*)&y = *(const int*)&o.y;
        *(int*)&z = *(const int*)&o.z;
    }
};

// A model part of the interior (0x12c bytes): position at +0x14, matrix at +0x20, flag bits at +0xc.
// 2026-12-25 (iteration 350): H_Rgba was RawVec4 (include/car_render.h). Previous lines: commit 136fa465.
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
// 2026-12-15 (iteration 240): H_Body is the CarBody (include/unk_41b9e0.h): m is SceneNode::local, vel CarBody::vel. Old text:
#if 0
struct H_Body {
    BYTE unk0[0x20];
    float m[11];                       // 0x20: rows 0x20/0x30/0x40
    BYTE unk4c[0x1cc - 0x4c];
    Vec3 vel;                          // 0x1cc
};
#endif

// 2026-12-24 (iteration 341): H_Car, H_Slot, H_Flap, H_Colours, H_Lamp and H_PtrVec were the Car, MeshSet, ModelObject, Stage and Sprite. Previous lines: commit 14e29c31.

// Adds the offset to a position (inline function with pointer arguments in the original).
// 2026-12-15 (iteration 240): takes the part's SceneNode::position (was `inline void H_AddPos(H_Vec* p, const Vec3* o)`).
inline void H_AddPos(Vec3* p, const RawVec3* o)
{
    float a = o->x; p->x = a + p->x;
    a = o->y; p->y = a + p->y;
    a = o->z; p->z = a + p->z;
}

// 2026-12-24 (iteration 344): the names of the parts of the driver models: constant arrays of this unit, which lie in .rdata in the order below (a string literal lies in .data).
// The names are ours. Previous lines, with the literals in place: commit ae1c7ca7.
static const char kDriverBodyName[] = "driver_body";  // 0x4e1aa0
static const char kDriverHeadName[] = "driver_head";  // 0x4e1aac
static const char kCoDriverBodyName[] = "co_driver_body";  // 0x4e1ab8
static const char kCoDriverHeadName[] = "co_driver_head";  // 0x4e1ac8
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
    // 2026-12-24 (iteration 347): a Vec3 and its Length(), as in H_Normalize (was the H_V3 view): exact with the real precompiled header. Previous form: commit eb74bfbf.
    Vec3* p = (Vec3*)v;
    float len = p->Length();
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
// History: analysis/history/car_animation.md
void Car::UpdateVisuals(float k)
{
    if (rainy && wiperAnim) {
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
        wiperAnim->Interp(t2);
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
        if (windowRain) {
            windowRain->Update(k, a1, a2, b2, b1);
        }
        if (bodyRain) {
            bodyRain->Update(k);
        }
    }
    SceneTransform m;
    if (trunkCrash) {
        float limit = trunkSpring.upper;
        float numerator = trunkSpring.position * trunkMaxAngle;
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
        trunkCrash->local.Multiply(&trunkMatrix, &m);
    }
    if (hoodCrash) {
        float limit = hoodSpring.upper;
        float numerator = hoodSpring.position * hoodMaxAngle;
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
        hoodCrash->local.Multiply(&hoodMatrix, &m);
    }
    static float shakeGain = steeringShake.x;
    static Vec3 up(0.0f, 1.0f, 0.0f);
    static Vec3 fwd(0.0f, 0.0f, 1.0f);
    SceneTransform basis;
    float speed = body->vel.Length();
    float steer = steerAnalog;
    float f1 = 0.0f;
    float a = (float)fabs(aligningTorque);
    if (a > steeringShake.y) {
        if (a < steeringShake.z) {
            f1 = (a - steeringShake.y) / (steeringShake.z - steeringShake.y);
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
    steeringNoise = (1.0f - keep) * shake + steeringNoise * keep;
    steer += steeringNoise;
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
        basis.m[8] = rpmIndicatorAxis.x;
        basis.m[9] = rpmIndicatorAxis.y;
        basis.m[10] = rpmIndicatorAxis.z;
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
        basis.m[8] = speedIndicatorAxis.x;
        basis.m[9] = speedIndicatorAxis.y;
        basis.m[10] = speedIndicatorAxis.z;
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
    if (leftArm) {
        leftArm->Detach();
    }
    if (rightArm) {
        rightArm->Detach();
    }
    steerHalf = (steer + 1.0f) * 0.5f;
    if (leftArmAnim) {
        ModelObject* p = leftArmAnim->owner;
        leftArm = p;
        if (p) {
            p->position.x = leftArmAnim->position.x;
            p->position.y = leftArmAnim->position.y;
            p->position.z = leftArmAnim->position.z;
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
        armLevel = level;
        shifting = 1;
        if (transmissionAnim) {
            ModelObject* p = transmissionAnim->owner;
            rightArm = p;
            if (p) {
                p->position.x = transmissionAnim->position.x;
                p->position.y = transmissionAnim->position.y;
                p->position.z = transmissionAnim->position.z;
                p->AttachTo(body);
            }
        }
    } else if (rightArmAnim) {
        ModelObject* p = rightArmAnim->owner;
        rightArm = p;
        if (p) {
            p->position.x = rightArmAnim->position.x;
            p->position.y = rightArmAnim->position.y;
            p->position.z = rightArmAnim->position.z;
            p->AttachTo(body);
        }
        armLevel = steerHalf;
        shifting = 0;
    }
    float keep1 = (float)pow(9.999999974752427e-07, k);
    float keep2 = (float)pow(1.9999999494757503e-05, k);
    float gain1 = 1.0f - keep1;
    float gain2 = 1.0f - keep2;
    H_Vec d(smoothDriverAcceleration);
    Vec3 loc;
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
    driverSway.x = loc.x * gain1 + keep1 * driverSway.x;
    driverSway.y = loc.y * gain1 + keep1 * driverSway.y;
    driverSway.z = loc.z * gain1 + keep1 * driverSway.z;
    cockpitCameraSway.x = loc.x * gain2 + keep2 * cockpitCameraSway.x;
    cockpitCameraSway.y = loc.y * gain2 + keep2 * cockpitCameraSway.y;
    cockpitCameraSway.z = loc.z * gain2 + keep2 * cockpitCameraSway.z;
    if (driverHead) {
        ModelObject* p = driverHead;
        float t = loc.x * 0.024f;
        p->position.x = driverHeadPosition.x - t;
        p->position.y = driverHeadPosition.y - loc.y * 0.02f;
        p->position.z = driverHeadPosition.z - loc.z * 0.02f;
        H_AddPos(&p->position, &driverLoc);
        if (driverBody) {
            ModelObject* q = driverBody;
            q->position.x = driverBodyPosition.x - t;
            q->position.y = driverBodyPosition.y - loc.y * 0.024f;
            q->position.z = driverBodyPosition.z - loc.z * 0.016f;
            H_AddPos(&q->position, &driverLoc);
        }
        if (leftArm) {
            ModelObject* q = leftArm;
            Vec3 A;
            Vec3 B;
            A.x = q->position.x;
            A.y = q->position.y;
            A.z = q->position.z;
            B.x = q->position.x;
            B.y = q->position.y;
            B.z = q->position.z;
            A.z = q->ownBounds.min.z;
            B.z = q->ownBounds.max.z;
            A.x -= t;
            A.y = A.y - loc.y * 0.024f;
            Vec3 dir2 = B - A;
            H_NormalizeXZY(&dir2.x);
            q->local.m[8] = dir2.x;
            q->local.m[9] = dir2.y;
            q->local.m[10] = dir2.z;
            X87Cross(&q->local.m[0], &up.x, &dir2.x);
            X87Cross(&leftArm->local.m[4], &dir2.x, &leftArm->local.m[0]);
            leftArm->position.z = leftArm->position.z - loc.z * 0.008f;
            H_AddPos(&leftArm->position, &driverLoc);
        }
        if (rightArm) {
            ModelObject* q = rightArm;
            Vec3 A;
            Vec3 B;
            A.x = q->position.x;
            A.y = q->position.y;
            A.z = q->position.z;
            B.x = q->position.x;
            B.y = q->position.y;
            B.z = q->position.z;
            A.z = q->ownBounds.min.z;
            B.z = q->ownBounds.max.z;
            A.x -= t;
            A.y = A.y - loc.y * 0.024f;
            Vec3 dir2 = B - A;
            H_NormalizeZYX(&dir2.x);
            q->local.m[8] = dir2.x;
            q->local.m[9] = dir2.y;
            q->local.m[10] = dir2.z;
            X87Cross(&q->local.m[0], &up.x, &dir2.x);
            X87Cross(&rightArm->local.m[4], &dir2.x, &rightArm->local.m[0]);
            rightArm->position.z = rightArm->position.z - loc.z * 0.008f;
            H_AddPos(&rightArm->position, &driverLoc);
        }
        Vec3 w;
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
    if (dirtMaterials.size() != 0) {
        float sum = 0.0f;
        for (int j = 0; j < 4; j++) {
            float x = dirt[j];
            if (x <= 0.0f) {
                dirt[j] = 0.0f;
            } else {
                sum += x;
            }
        }
        RawVec4 acc(0.0f, 0.0f, 0.0f, 0.0f);
        if (sum > 0.001f) {
            const ConfigVector4* tbl = stageRef.stage->splashColor;
            for (int i = 0; i < 4; i++) {
                float w = dirt[i] / sum;
                acc.x += w * tbl[i].values[0];
                acc.y += w * tbl[i].values[1];
                acc.z += w * tbl[i].values[2];
                acc.w += w * tbl[i].values[3];
            }
            acc.x *= 0.003921569f;
            acc.y *= 0.003921569f;
            acc.z *= 0.003921569f;
            acc.w *= 0.003921569f;
            if (sum < 1.0f) {
                acc.w *= sum;
            }
        }
        for (unsigned int n = 0; n < dirtMaterials.size(); n++) {
            Sprite* l = dirtMaterials[n];
            (RawVec4&)l->factorColor = acc;
        }
    }
}

// Compiler-generated: the atexit callbacks of the function statics of 0x453940 (empty Vec3 destructors).

// FUNCTION: RALLYTROPHY 0x454cf0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x454d00
// SYMBOL: _$E19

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
// History: analysis/history/car_animation.md
void Car::UpdateDriverTilt()
{
    Vec3 v = smoothCoDriverAcceleration;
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
    ModelObject* a = coDriverBody;
    if (a) {
        Vec3 t = coDriverBodyPosition;
        t.x = t.x - d.x * 0.024f;
        t.y = t.y - d.y * 0.024f;
        t.z = t.z - d.z * 0.016f;
        a->position = t;
        a->position.x += coDriverLoc.x;
        a->position.y += coDriverLoc.y;
        a->position.z += coDriverLoc.z;
    }
    ModelObject* q = coDriverHead;
    if (q) {
        Vec3 t = coDriverHeadPosition;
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
// 2026-12-24 (iteration 343): LoadDriverView is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.


// 2026-12-24 (iteration 345): LDStd (std::string stand-in), LDRaw and the Bal() ballast are gone. Previous lines: commit 21096e23.
// Sets a position to the origin.
static inline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }
// The list that the model loader adds the materials to.
static inline List<Sprite*>* CarMaterials(Car* car) { return &car->materials; }

// FUNCTION: RALLYTROPHY 0x455070
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Car::LoadDriver(dir): loads <dir>driver.bmf and co_driver.bmf (bodies, heads, pivots), then the optional arm and
// transmission models.
// 2026-12-24 (iteration 345): EXACT with std::string. The material list comes from an accessor (one inline site per optional set decides which string
// operations are calls), and there is no local for the new part or set: the operand order of the last five appends follows the numbers of
// the function's own symbols modulo 2048 (not those of the temporaries, as the note of iteration 344 said). Previous lines: commit 21096e23.
// History: analysis/history/car_animation.md
void Car::LoadDriver(const char* dir)
{
    int i;
    std::string path;
    SetZero(driverBodyPosition);
    SetZero(driverHeadPosition);
    SetZero(coDriverBodyPosition);
    SetZero(coDriverHeadPosition);
    path = dir;
    path += "driver.bmf";
    ModelFile driver(path.c_str(), dir, textureCache, CarMaterials(this), 0);
    for (i = 0; i < (int)driver.parts.size(); i++) {
        ModelObject* part = driver.parts[i];
        const char* name = part->name.c_str();
        // 2026-12-23 (iteration 320): bug fix, the four name tests are _stricmp (0x4ce290 folds case); they were strcmp. The byte match cannot see a call target.
        if (!stricmp(name, kDriverBodyName)) {
            driverBody = new ModelObject(part);
            driverBodyPosition.x = driverBody->position.x;
            driverBodyPosition.y = driverBody->position.y;
            driverBodyPosition.z = driverBody->position.z;
        } else if (!stricmp(name, kDriverHeadName)) {
            driverHead = new ModelObject(part);
            driverHeadPosition.x = driverHead->position.x;
            driverHeadPosition.y = driverHead->position.y;
            driverHeadPosition.z = driverHead->position.z;
        }
    }
    for (i = 0; i < (int)driver.objects.size(); i++) {
        delete driver.objects[i];
    }
    path = dir;
    path += "co_driver.bmf";
    ModelFile coDriver(path.c_str(), dir, textureCache, CarMaterials(this), 0);
    for (i = 0; i < (int)coDriver.parts.size(); i++) {
        ModelObject* part = coDriver.parts[i];
        const char* name = part->name.c_str();
        if (!stricmp(name, kCoDriverBodyName)) {
            coDriverBody = new ModelObject(part);
            coDriverBodyPosition.x = coDriverBody->position.x;
            coDriverBodyPosition.y = coDriverBody->position.y;
            coDriverBodyPosition.z = coDriverBody->position.z;
            coDriverBody->AttachTo(body);
        } else if (!stricmp(name, kCoDriverHeadName)) {
            coDriverHead = new ModelObject(part);
            coDriverHeadPosition.x = coDriverHead->position.x;
            coDriverHeadPosition.y = coDriverHead->position.y;
            coDriverHeadPosition.z = coDriverHead->position.z;
            coDriverHead->AttachTo(body);
        }
    }
    for (i = 0; i < (int)coDriver.objects.size(); i++) {
        delete coDriver.objects[i];
    }
    path = dir;
    path += "arm_left_lo.bmf";
    if (File::Exists(path.c_str())) {
        ModelFile file(path.c_str(), dir, textureCache, CarMaterials(this), 0);
        leftArmLo = new MeshSet;
        leftArmLo->Load(&file);
        for (i = 0; i < (int)file.objects.size(); i++) {
            delete file.objects[i];
        }
    }
    path = dir;
    path += "arm_left_hi.bmf";
    if (File::Exists(path.c_str())) {
        ModelFile file(path.c_str(), dir, textureCache, CarMaterials(this), 0);
        leftArmHi = new MeshSet;
        leftArmHi->Load(&file);
        for (i = 0; i < (int)file.objects.size(); i++) {
            delete file.objects[i];
        }
    }
    path = dir;
    path += "arm_right_lo.bmf";
    if (File::Exists(path.c_str())) {
        ModelFile file(path.c_str(), dir, textureCache, CarMaterials(this), 0);
        rightArmLo = new MeshSet;
        rightArmLo->Load(&file);
        for (i = 0; i < (int)file.objects.size(); i++) {
            delete file.objects[i];
        }
    }
    path = dir;
    path += "arm_right_hi.bmf";
    if (File::Exists(path.c_str())) {
        ModelFile file(path.c_str(), dir, textureCache, CarMaterials(this), 0);
        rightArmHi = new MeshSet;
        rightArmHi->Load(&file);
        for (i = 0; i < (int)file.objects.size(); i++) {
            delete file.objects[i];
        }
    }
    path = dir;
    path += "transmission_lo.bmf";
    if (File::Exists(path.c_str())) {
        ModelFile file(path.c_str(), dir, textureCache, CarMaterials(this), 0);
        transmissionLo = new MeshSet;
        transmissionLo->Load(&file);
        for (i = 0; i < (int)file.objects.size(); i++) {
            delete file.objects[i];
        }
    }
    path = dir;
    path += "transmission_hi.bmf";
    if (File::Exists(path.c_str())) {
        ModelFile file(path.c_str(), dir, textureCache, CarMaterials(this), 0);
        transmissionHi = new MeshSet;
        transmissionHi->Load(&file);
        for (i = 0; i < (int)file.objects.size(); i++) {
            delete file.objects[i];
        }
    }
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
// 2026-12-24 (iteration 341): J_CarView was the Car. Previous lines: commit 14e29c31.

// 2026-12-24 (iteration 340): LoadWipers uses std::string (its stand-in J_Path: commit 14e29c31).

// original: FUN_00455ec0 (thiscall, loads wipers.bmf of the car directory)
// FUNCTION: RALLYTROPHY 0x455ec0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::LoadWipers(const std::string& dir)
{
    rainy = 0;
    wiperPhase = 0.0f;
    if (effectDetail == 0) {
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
    wiperAnim = wipers;
    wipers->Load(&file);
    for (int i = 0; i < (int)file.objects.size(); i++) {
        delete file.objects[i];
    }
    SceneNode* node = wipers->GetOwner();   // 2026-12-15 (iteration 239): was wipers->node
    node->AttachTo(body);
    node->flags |= 1;
}

// 2026-12-24 (iteration 341): J_RainView was the Car. Previous lines: commit 14e29c31.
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
    if (wiperAnim == 0) {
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
        windowRain = rain;
        if (numWipers) {
            rain->AddView(0, (const Vec3*)&wiper1Pivot, wiperRadius[0], wiperRadius[1], wiper1Angle[0], wiper1Angle[1]);
            if (numWipers > 1) {
                windowRain->AddView(1, (const Vec3*)&wiper2Pivot, wiperRadius[0], wiperRadius[1], wiper2Angle[0], wiper2Angle[1]);
            }
        }
        WindowRain* emitter = windowRain;
        emitter->Init((RainScene*)&file);
        CarBody* parent = body;
        emitter->AttachTo(parent);
        CarRain* drops = new CarRain(0x20);
        bodyRain = drops;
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

// FUNCTION: RALLYTROPHY 0x4563d0
// SYMBOL: _$E27
