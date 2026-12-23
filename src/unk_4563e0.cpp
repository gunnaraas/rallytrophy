// ViewManager camera file (0x4563e0-0x4581ef, module end 0x4581c0): the camera preset table, the ViewManager
// constructor/destructor and its per-frame helpers, the camera step, the camera offsets, the preset loader. Map:
// analysis/range-4563e0.md section 1; layout: ViewManager and MirrorView in include/unk_481390.h, CameraPreset in
// include/unk_4563e0.h.
// Work groups: G1/G1b (statics, 0x456490-0x4569e0), G2 (0x456b10; helpers G2_), G3 (0x4578c0, 0x457b10, 0x458150, module
// end; helpers G3).
// 2026-12-15 (iteration 234): the full Stage first (Stage::FindCameraZone / CollectInSphere; the G1_Stage / G2_Grid views are retired).
#include "unk_4843e0.h"   // before rallytrophy.h (stage.h includes it): the full NetSession
#include "stage.h"
#include "nullstr.h"
#include <string>
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_46a8a0.h"
#include "unk_465e90.h"
#include "unk_4563e0.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// ---- G1: statics ----

// The nine camera presets (static array with an empty constructor and destructor).
CameraPreset CameraTable::presets[9];

// An empty static object: the constructor and the destructor are empty functions (0x456460, 0x456480).
struct CameraEmpty {
    CameraEmpty() {}
    ~CameraEmpty() {}
};
CameraEmpty g_cameraEmpty;

CameraOffset DAT_00508c98;

// ---- G1 helpers ----

// 2026-12-15 (iteration 229): G1_Car / G1_Body retired: the camera code uses the real Car (target->SetCockpitView 0x4691e0,
// target->body) and CarBody::position (SceneNode). Old text:
#if 0
// The Car as the camera code sees it: the body at +0x24 with the position at +0x14.
struct G1_Body {
    BYTE unk0[0x14];
    Vec3 position;                     // 0x14
};
struct G1_Car {
    BYTE unk0[0x24];
    G1_Body* body;                     // 0x24
    void SetCockpit(int cockpit);      // 0x4691e0
};
#endif
// 2026-12-15 (iteration 234): G1_Zone is ZoneInfo (include/unk_414750.h, value at 0x130) and G1_Stage::FindZone is Stage::FindCameraZone. Old text:
#if 0
// The Stage's camera-zone lookup (the zone object has the value copied into the view at +0x130).
struct G1_Zone {
    BYTE unk0[0x130];
    int value;                         // 0x130
};
struct G1_Stage {
    G1_Zone* FindZone(const Vec3* position); // 0x414870
};
#endif

// The std::vector<Car*> of the ViewManager as the constructor expands vector::reserve inline: _Construct (0x403140)
// stays a call.
struct G1_PtrVec {
    BYTE alloc;
    Car** first;                       // 0x04
    Car** last;                        // 0x08
    Car** end;                         // 0x0c
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    unsigned int Capacity() const { return first == 0 ? 0 : end - first; }
};
void G1_ConstructPtr(Car** p, Car* const& v); // 0x403140 (std::_Construct, cdecl)

// Compiler-generated pieces of the two file-scope statics (four per static: init-table wrapper, constructor,
// atexit registration, destructor thunk). Symbols: objdump -t.

// FUNCTION: RALLYTROPHY 0x4563e0
// SYMBOL: _$E23
typedef void Generated_4563e0();

// FUNCTION: RALLYTROPHY 0x4563f0
// SYMBOL: _$E19
typedef void Generated_4563f0();

// FUNCTION: RALLYTROPHY 0x456410
// SYMBOL: _$E22
typedef void Generated_456410();

// FUNCTION: RALLYTROPHY 0x456420
// SYMBOL: _$E20
typedef void Generated_456420();

// FUNCTION: RALLYTROPHY 0x456450
// SYMBOL: _$E28
typedef void Generated_456450();

// FUNCTION: RALLYTROPHY 0x456460
// SYMBOL: _$E25
typedef void Generated_456460();

// FUNCTION: RALLYTROPHY 0x456470
// SYMBOL: _$E27
typedef void Generated_456470();

// FUNCTION: RALLYTROPHY 0x456480
// SYMBOL: _$E26
typedef void Generated_456480();

// The std::vector<int> of the ViewManager as the constructor expands vector::reserve inline (the STL source of
// VC6): _Construct (0x403140) stays a call, _Destroy of the ints expands to nothing.
void G1_ConstructInt(int* p, const int& v); // 0x403140 (std::_Construct, cdecl; out of line in the original)

struct G1_IntVec {
    std::allocator<int> allocator;
    int* first;                        // 0x04
    int* last;                         // 0x08
    int* end;                          // 0x0c
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    unsigned int Capacity() const { return first == 0 ? 0 : end - first; }
    int* Ucopy(const int* f, const int* l, int* p)
    {
        for (; f != l; ++p, ++f)
            G1_ConstructInt(p, *f);
        return p;
    }
    void Destroy(int* f, int* l)
    {
        for (; f != l; ++f)
            ;
    }
    void Reserve(unsigned int n)
    {
        if (Capacity() < n) {
            int* s = allocator.allocate(n, (void*)0);
            Ucopy(first, last, s);
            Destroy(first, last);
            allocator.deallocate(first, end - first);
            end = s + n;
            last = s + Size();
            first = s;
        }
    }
};

// FUNCTION: RALLYTROPHY 0x456490
// SYMBOL: ??0ViewManager@@QAE@XZ
// Memberwise copy of a Vec3 temporary (field by field from the returned object).
inline void G1_Set(Vec3& d, const Vec3& s)
{
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
}

// original: FUN_00456490
ViewManager::ViewManager()
{
    localPlayer = 1;
    target = 0;
    stage = 0;
    view = 0;
    reset = 1;
    autoZone = 0;
    zone = 0;
    prevZone = 0;
    zoneCount = 0;
    ((G1_IntVec*)&buffer.hits)->Reserve(0x400);
    DAT_00508c98.x = 0.0f;
    DAT_00508c98.y = -0.1f;
    DAT_00508c98.z = 10.0f;
}
// FUNCTION: RALLYTROPHY 0x456600
// SYMBOL: ??_GViewManager@@UAEPAXI@Z
// Scalar deleting destructor (vtable slot 0).
typedef void Generated_456600();

// original: FUN_00456620
// FUNCTION: RALLYTROPHY 0x456620
ViewManager::~ViewManager()
{
}

// original: FUN_00456660
// FUNCTION: RALLYTROPHY 0x456660
// Sets the followed Car and Stage; the previous Car leaves the cockpit view.
void ViewManager::SetTarget(Car* car, Stage* s)
{
    if (target && car != target)
        target->SetCockpitView(0);
    if (!localPlayer && view == 8)
        view = 7;
    target = car;
    stage = s;
}

// original: FUN_004566e0
// FUNCTION: RALLYTROPHY 0x4566e0
// Places the camera at the preset of the current view and restarts the smoothing.
void ViewManager::PlaceCamera()
{
    CarBody* body = target->body;
    FUN_004578c0((float*)&eye, (float*)&look);
    Vec3* pos = &body->position;
    G1_Set(smoothEye, eye - *pos);
    G1_Set(smoothLook, look - *pos);
    reset = 1;
    // 2026-12-18 (iteration 270): was FUN_00456b10(0) (previous text: commit d47d37b).
    UpdatePose(0);
}

// original: FUN_00456780
// FUNCTION: RALLYTROPHY 0x456780
// Selects the camera view 0..8, or -1 for the automatic zone-driven selection.
void ViewManager::SelectView(int v)
{
    if (v == -1) {
        autoZone = 1;
        zone = 0;
        prevZone = 0;
        if (!localPlayer && view == 8)
            view = 7;
    } else {
        autoZone = 0;
        zone = 0;
        prevZone = 0;
        view = v;
        PlaceCamera();
        if (v == 8 && target) {
            target->SetCockpitView(1);
            goto done;
        }
    }
    if (target)
        target->SetCockpitView(0);
done:
    hasPrevious = 0;
    reset = 1;
}

// FUNCTION: RALLYTROPHY 0x456820
// original: FUN_00456820
// Cheap per-frame follow: eases the smoothed eye/look offsets towards the preset's offsets (relative to the car) by
// 1 - stiffness^dt, then places the camera at the car position plus the smoothed offsets.
// Keep `dt = (float)pow(stiffness, dt); dt = 1.0f - dt;` as two statements: it moves the scheduler's `push ebp` slot.
// History: analysis/history/unk_4563e0.md
void ViewManager::UpdateFollowCamera(float dt)
{
    CarBody* body = target->body;
    if (!autoZone || !zone) {
        Vec3 e, l;
        FUN_004578c0((float*)&e, (float*)&l);
        float stiffness = CameraTable::presets[view].stiffness;
        dt = (float)pow(stiffness, dt);
        dt = 1.0f - dt;
        Vec3* pos = &body->position;
        e -= *pos;
        l -= *pos;
        smoothEye += (e - smoothEye) * dt;
        smoothLook += (l - smoothLook) * dt;
        G1_Set(eye, *pos + smoothEye);
        G1_Set(look, *pos + smoothLook);
    }
}

// original: FUN_004569e0
// FUNCTION: RALLYTROPHY 0x4569e0
// Zone scan: with the automatic camera, finds the camera zone at the car position and, after the same zone has been
// seen for more than five frames, switches to it (no zone: a random preset).
void ViewManager::UpdateZone()
{
    if (autoZone) {
        CarBody* body = target->body;
        Vec3 position(body->position);
        Camera* z = stage->FindCameraZone(&position.x);
        if (z != zone) {
            if (z != prevZone) {
                zoneCount = 0;
            } else if (++zoneCount > 5) {
                reset = 1;
                hasPrevious = 0;
                zone = z;
                zoneCount = 0;
                if (z == 0) {
                    if ((rand() & 0xff) > 0x80)
                        view = 8;
                    else
                        view = rand() % 9;
                    if (!localPlayer && view == 8)
                        view = 7;
                    PlaceCamera();
                } else {
                    autoFov = z->autoFov;
                }
            }
            prevZone = z;
        }
    }
}

// ---- G2: camera step ----

// A plain float triple (no ctor/dtor, so it adds no unwind state).
struct G2_P3 {
    float x, y, z;
};

// 2026-12-18 (iteration 270): G2_Body / G2_Car retired: UpdatePose reads the real Car (target, body, vec20b8) and CarBody (SceneNode
// position / local, boundsA: unka4 / unka8 = boundsA.a.y / .z, unkb0 / unkb4 = boundsA.b.y / .z, unkb8 = boundsA.c, size = boundsA.d, as
// Car::SunFactor reads boundsA.c / d). Old text:
#if 0
// The car body (Car+0x24) as the camera step reads it.
struct G2_Body {
    BYTE unk0[0x14];
    G2_P3 pos;                         // 0x14
    float matrix[16];                  // 0x20: rows 0x10 apart (up = row at 0x30, forward = row at 0x40)
    BYTE unk60[0xa4 - 0x60];
    float unka4;                       // 0xa4
    float unka8;                       // 0xa8
    BYTE unkac[0xb0 - 0xac];
    float unkb0;                       // 0xb0
    float unkb4;                       // 0xb4
    G2_P3 unkb8;                       // 0xb8
    float size;                        // 0xc4
};

struct G2_Car {
    BYTE unk0[0x24];
    G2_Body* body;                     // 0x24
    BYTE unk28[0x20b8 - 0x28];
    Vec3 vec20b8;                      // 0x20b8
};
#endif

// 2026-12-15 (iteration 236): G2_Zone is the Camera (the stage camera zones; ZoneInfo retired too). Old text:
#if 0
// A camera zone of the stage (Stage zone lookup 0x414870).
struct G2_Zone {
    BYTE unk0[0x14];
    G2_P3 pos;                         // 0x14
    float matrix[16];                  // 0x20
    BYTE unk60[0x12c - 0x60];
    float fov;                         // 0x12c
    int flag130;                       // 0x130
    BYTE unk134[0x1c8 - 0x134];
    BYTE flag1c8;                      // 0x1c8
};
#endif

// The stage's collision grid (ViewManager+0x1d0): collects the triangles near a sphere.
// 2026-12-15 (iteration 233): the query buffer is TriCollector (ViewManager::buffer); G2_Sphere is the SceneSphere the query points
// at, with the empty constructor / destructor of the original's local (its EH state). Old text:
#if 0
struct G2_Trace;
struct G2_Sphere {
    G2_Sphere() {}
    ~G2_Sphere() {}
    Vec3 center;
    float radius;
};
#endif
struct G2_Sphere : SceneSphere {
    G2_Sphere() {}
    ~G2_Sphere() {}
};
// A corner of the query box from a Vec3 (inline, the Vec3 copy's member order).
inline void G2_CopyCorner(float* corner, const Vec3& v)
{
    corner[0] = v.x;
    corner[1] = v.y;
    corner[2] = v.z;
}
// 2026-12-15 (iteration 234): G2_Grid is the Stage (G2_View::stage is ViewManager::stage; CollectNear is Stage::CollectInSphere). Old text:
#if 0
class G2_Grid {
public:
#if 0 // 2026-12-15 (iteration 233): TriCollector
    void CollectNear(G2_Trace* out, G2_Sphere* sphere); // 0x411520
#endif
    void CollectNear(TriCollector* out, G2_Sphere* sphere); // 0x411520
};
#endif

// 2026-12-15 (iteration 233): G2_Trace is TriCollector (include/unk_418570.h; Erase / Cast are TriVector::Erase and TriCollector::Cast). Old text:
#if 0
// The 0x34-byte query buffer at ViewManager+0x220 (a CarTrace: vector + box + sphere pointer + limit 0x11).
struct G2_Trace {
    void Erase(void* first, void* last); // 0x484380 (vector::erase)
    float Cast(float radius, Vec3* from, Vec3* dir, int a, int b); // 0x418b90
    BYTE alloc[4];                     // 0x00
    void* first;                       // 0x04
    void* last;                        // 0x08
    BYTE unkc[0x14 - 0xc];
    Vec3 boxMin;                       // 0x14
    Vec3 boxMax;                       // 0x20
    G2_Sphere* sphere;                 // 0x2c
    int limit;                         // 0x30
};
#endif

// 2026-12-15 (iteration 236): G2_Matrix is SceneTransform (Concat = SceneTransform::Multiply 0x4b55e0, the camera's local rows) and
// G2_View is the ViewManager itself (its Camera base: pos = position, matrix = local, savedPos / prevMatrix / flag134 / dt =
// previousPosition / previous / hasPrevious / frameTime, flag130 = autoFov, target / camPos = eye / look, trace = buffer). Old text:
#if 0
// A 4x4 float matrix with an (empty) destructor; the view matrix at ViewManager+0x20 composes with it:
// this = this * m, the translation row of m added (0x4b55e0, thiscall, ret 4).
class G2_Matrix {
public:
    G2_Matrix() {}
    ~G2_Matrix() {}
    void Concat(const G2_Matrix& m);   // 0x4b55e0
    float m[16];
};

class G2_View {
public:
    BYTE unk0[0x14];
    G2_P3 pos;                         // 0x14
    float matrix[16];                  // 0x20: rows right/up/forward at 0x20/0x30/0x40
    BYTE unk60[0x124 - 0x60];
    float nearPlane;                   // 0x124
    BYTE unk128[4];
    float fov;                         // 0x12c
    int flag130;                       // 0x130
    int flag134;                       // 0x134
    G2_P3 savedPos;                    // 0x138
    float prevMatrix[16];              // 0x144
    BYTE unk184[0x1c4 - 0x184];
    float dt;                          // 0x1c4
    BYTE unk1c8[4];
    G2_Car* car;                       // 0x1cc
#if 0 // 2026-12-15 (iteration 234): the Stage
    G2_Grid* stage;                    // 0x1d0
#endif
    Stage* stage;                      // 0x1d0
    int view;                          // 0x1d4
    BYTE unk1d8[0x1e0 - 0x1d8];
    int flag1e0;                       // 0x1e0
    BYTE unk1e4[4];
    G2_Zone* zone;                     // 0x1e8
    BYTE unk1ec[4];
    Vec3 target;                       // 0x1f0
    Vec3 camPos;                       // 0x1fc
    BYTE unk208[0x220 - 0x208];
#if 0 // 2026-12-15 (iteration 233): TriCollector
    G2_Trace trace;                    // 0x220
#endif
    TriCollector trace;                // 0x220
};
#endif
// The followed Car as the camera step reads it: the G2_Car view of ViewManager::target (Car is not restructured; lead). A macro, not an
// inline function: an inline accessor moves FUN_00456b10 2068 -> 2108 differing bytes.
// 2026-12-18 (iteration 270): retired with G2_Car (UpdatePose reads `target` directly). Old line:
#if 0
#define STEP_CAR ((G2_Car*)target)
#endif

// out = point * mtx (rotation rows 0x10 apart) + trans; inline assembler in the original.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define G2_TRANSFORM_ADD() \
    __asm mov ecx, point \
    __asm mov edx, mtx \
    __asm mov eax, result \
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

// dst = a x b of three-float vectors (inline assembler in the original).
#define G2_CROSS_OF(dst, b, a) \
    __asm mov ecx, a \
    __asm mov edx, b \
    __asm mov eax, dst \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx] \
    __asm fxch st(2) \
    __asm fsubp st(5), st \
    __asm fsubp st(3), st \
    __asm fsubp st(1), st \
    __asm fxch st(2) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+4] \
    __asm fstp dword ptr [eax+8]

#define G2_CROSS() G2_CROSS_OF(dst, b, a)
// 2026-12-22 (iteration 306): the crosses of view 6 and the look-at tail as an inline function, as ColCross in src/unk_419f00.cpp.
// View 8 keeps the block form: its two crosses through the function cost about 20 bytes (operand store order).
// A temporary passed to it lives through the call (view 6's third branch), so the operator's returned address is used directly.
inline void G2_Cross(const float* ca, const float* cb, float* cresult)
{
    G2_CROSS_OF(cresult, cb, ca)
}
inline void G2_Cross(const Vec3& ca, const float* cb, float* cresult)
{
    G2_CROSS_OF(cresult, cb, ca)
}

// Near planes of the camera modes: file-scope constants (loaded from memory in the original).
static const float G2_kNearRigid = 0.1f;   // 0x4e1b48
static const float G2_kNearCockpit = 0.15f; // 0x4e1b4c
static const float G2_kNearMount = 0.3f;   // 0x4e1b50

// 2026-12-17 (iteration 255): retired; the zone's field of view is read through the real accessor Camera::Fov() (identical bytes). Old text:
#if 0
inline float G2_PassFloat(float v)
{
    return v;
}
#endif

inline void G2_NormalizeZXY(float* p)
{
    float z = p[2];
    float y = p[1];
    float x = p[0];
    float s = z * z;
    s = x * x + s;
    s = y * y + s;
    float inv = 1.0f / (float)sqrt(s);
    p[0] *= inv;
    p[1] *= inv;
    p[2] *= inv;
}

// 2026-12-22 (iteration 291): written as the exact sibling Car::PhysicsStep 0x45bc20 (src/unk_45ad10.cpp) normalises its velocity
// (`vel.x *= (inv = 1.0f / (float)sqrt(..)); vel.y = vel.y * inv; vel.z = vel.z * inv;`): both expansions in UpdatePose now keep inv in
// st0 for the x multiply as the original does (view 6 `fst inv; fmulp`, look-at `fst inv; fmul st,st(1)`). Same values. Old lines
// (commit b6b52a8):
#if 0
inline void G2_Normalize(float* p)
{
    float len = (float)sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
    float inv = 1.0f / len;
    p[0] *= inv;
    p[1] *= inv;
    p[2] *= inv;
}
#endif
inline void G2_Normalize(float* p)
{
    float inv;
    p[0] *= (inv = 1.0f / (float)sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]));
    p[1] = p[1] * inv;
    p[2] = p[2] * inv;
}

// 2026-12-22 (iteration 290): the unit direction from `to` towards `from` written into a matrix row (row = from - to, then
// G2_Normalize). View 6 and the look-at tail both build their forward row this way (row2 = eye - position, normalised); as one
// shared inline function the two expansions give the original's frame: the this home at [ebp-0x1c] (was -0x10) and the three
// asm-operand slot groups at -0x10 / -0x14 / -0x18 (raw insdiff 294 -> 152 lines). NOTES iteration 290.
inline void G2_UnitDir(float* row, const Vec3& from, const Vec3& to)
{
    row[0] = from.x;
    row[1] = from.y;
    row[2] = from.z;
    row[0] -= to.x;
    row[1] -= to.y;
    row[2] -= to.z;
    G2_Normalize(row);
}

inline float G2_NormLen(float* p)
{
    float len = (float)sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
    float inv = 1.0f / len;
    p[0] *= inv;
    p[1] *= inv;
    p[2] *= inv;
    return len;
}

// NONMATCHING: RALLYTROPHY 0x456b10
// Same size (3489), logic-complete, EH state numbers (0, 5, 7, 8, 0xa) and the inline-assembler blocks identical; the
// frame slots (the original orders them by use count: d, p0, c, max, hit, min, e, sphere) and the register choice
// differ, and the view-8 normalisation uses fdivr/fst where the original has fld 1.0 / fdiv st,st(1) / fstp.
// Camera step called once per frame by Car::Update (and by FUN_004566e0 with dt 0): saves the previous pose, then
// builds the view pose (V->pos, V->matrix rows right/up/forward, V->fov, V->nearPlane) from the stage camera zone
// (+0x1e8), or from the preset of camera view +0x1d4 (0-5 chase with ray-cast clearance, 6 rigid look-at, 7/8 mounted).
// Tried 2026-10-30 night: savedPos store order, int-copy temps, volatile barriers, pos/matrix local order/macros, hoisted locals; only z-before-y savedPos helped (422->419); frame slots (matrix/pos spills at -0x20/-0x30, 12-byte local at -0x48) still differ.
// Re-pass 2026-11-01: 11 prologue variants (px/py/pz locals, int-copy temps, volatile dt/savedPos stores, decl order); best 413 vs 419 baseline but size 3496, none matched; ~415 insns differ, far beyond permuter range, root cause is frame-slot/regalloc layout of whole function.
// Pass 2026-11-13: 396 -> 342 insns differ, size 3492 -> 3505 (loop walks cam with cp++, G2_NormLen keeps the view-8 sqrt live (fdiv form), matrix declared after savedPos stores, trace declared before cam, c built member-wise with member-wise sph.center; still open: d/c fp-forwarding order of c.y/c.z adds, trace/cam esi/ebx swap, frame slots of pos/matrix/this).
// Pass 2026-12-06 (rung 10): 3505 -> 3486 bytes (orig 3489), 513 -> 402 differing lines. The inline-asm blocks name the live locals directly (G2_CROSS_OF(row0, row2, up): the original's asm operands are the row/up variables in their own frame slots, not per-block a/b/dst copies, which cost ~20 bytes); view 6 builds row2 from float components (fld/fst, not an int struct copy) then subtracts pos; trans/mtx/point/result declared in the original's slot order; savedPos x,z,y then dt. Still open: dt/matrix/trans frame slots ([ebp+8] reuse), early y load in the prologue, view-8 normalise, look-at crosses (not yet converted to named operands).
// 2026-12-06 merge review: view 6 spells its rows uniformly as &V->matrix[0/4/8] (404 norm lines); the agent's `row0 = matrix` (the local alias) with rows 1-2 via V->matrix gave 402, and all three via the local alias 710.
// 2026-12-08 (iteration 81, ~70 compiles): 406 -> 324 insdiff lines, 2473 -> 2042 differing bytes, size 3493. Prologue and zone-block asm operands now match: `matrix` declared before `V->dt = dt` (keeps the dt slot [ebp+8] free for the first asm operand local `trans`, as in the original), trans/mtx/point/result declared in that order, zoneFov read before the camPos copies, look-at tail rows via the `matrix` local. No effect: renaming matrix/pos, V->pos instead of pos, trace/cam declaration order (trace late gives cam=esi). Open: zoneFov should be fld/fstp (x87) not an int copy; chase block cam=ebx/trace=esi (trace lea after the loop); local.z/y sphere/d x87 order.
// 2026-12-08 (iteration 83, ~85 compiles): insdiff --norm 324 -> 311 lines, 2042 -> 1461 differing bytes, size 3493 -> 3497. Kept: G2_Normalize takes the length first (`float len = sqrt(..); float inv = 1.0f / len;`, 324 -> 313) and `V->trace.sphere = &sph` through V (the original stores it via edi+0x24c, not esi; 313 -> 311, 2041 -> 1461 bytes). No effect or worse: zoneFov through accessor/chained store/double/neg/fabs forms (the original's fld/fstp temp never appears), trace declared late or at 8 other points, trace local removed (338), V->trace.Erase args (311 but +6 bytes), member-wise boxMin/boxMax (378), cam as reference, hit.y via cam, commuted/reordered normalise multiplies in view 6 (original keeps inv in st0 for the first multiply: fst/fmulp; still open), chase cam=ebx/trace=esi register swap still open.
// 2026-12-13 (iteration 133, rung 3b, ~78 compiles): insdiff --norm 269 -> 171 lines, 1461 -> 1221 differing bytes, size 3497 -> 3491 (orig 3489). Kept: look-at builds row2 from float components and subtracts pos like view 6 (rows via V->matrix), its crosses name the live locals (G2_CROSS_OF(row0, row2, up) with up = worldUp, G2_CROSS_OF(row1, row0, row2): 258 -> 213, -6 bytes); G2_NormalizeZXY reads x/y/z into locals (the original loads z, y, x); view 7 asm operands declared trans, mtx, point, result like the other blocks (fixes the int-register rotation of view 7's tail and view 6's head: 213 -> 193); view 8 crosses declare b, a, dst (the original's lea/store order: -> 185); view 6's first branch copies up into its own asm operand `a` (the original stores it inside the branch: -> 171). No effect: c += p0 member-wise or through references (c.y/c.z still p0-first), view 7 struct copy / V->matrix memcpy, nearPlane before the memcpy, matrix local removed (pure CSE, identical), G2_Normalize as inv * p[i] / unnamed reciprocal / double len / NormLen (the original's `fst inv; fmul st,st(1)` x-held form never appears; component locals in G2_Normalize: 232-243), trace declared after the loop with Erase args via V (187-215, +6 bytes: box stores go through lea; member-wise box stores give direct [reg+0x14] but 242-318), cam replaced by V->camPos / fewer cam references (cam stays esi, trace ebx). Leads: `V->nearPlane = G2_kNearRigid` moved before the view 6 row pointers gives 167 lines (view 6 head matches) but +1 byte and 1380 bytes; a one-use `float nearPlane` in view 7 gives 205 at the earlier base. Frame: `this` now ranks below the three asm-operand slot groups (ours -0x10, original -0x1c; mtx/b/point groups shifted by 4), ~45 instructions.
// Merge review 2026-12-13: view 6's `const float* a = up;` (a one-use copy of a pointer local) is steering in a non-exact function and was reverted (185 lines, per the agent); the rest is kept.
// 2026-12-14 (iteration 147, rung 3b, ~42 compiles): no natural gain, source unchanged (3491, 1259 bytes, 341 diff lines). Tried: view 6 nearPlane before the row pointers (335 lines but 3492/1395 bytes), view 6/look-at x (or x,y,z) stored through V->matrix[8..10] (original stores x with a direct [reg+0x40] then leas the row: all 338-439, direct xyz gives 3486 but int copies), nearPlane between the row2 stores (no change), lo/hi forms hi(lo)/swap/assign, trace->sphere, cam tail via V->camPos (identical: CSE'd), G2_NormalizeZXY in view 6, G2_Normalize with double inv / x-first local / inv*p. Steered variant (not kept): `p[0] *= (inv = 1.0f / len);` in G2_Normalize gives the original's x-held fst/fmulp in view 6 (341 -> 330 lines, 1463 bytes).
// 2026-12-14 (iteration 153, rung 3b, ~18 compiles): kept the fov clamp written as a single store (`if (angle > zoneFov) angle = zoneFov; else if (angle < min) angle = min; V->fov = angle;`): 1259 -> 1252 differing bytes, 341 -> 331 insdiff lines, size 3491 unchanged. No effect or worse: float/double zoneFov forms, zoneFov after the camPos copies (3488 but 2343 bytes), local copy as a struct or via a float temp (the original has the dead z/y copies, removing them is worse), trace declared after the loop, lo/hi order and hi(lo), cam indexed by i in the box loop, view 8 n built member-wise, double inv in G2_NormLen. Left: original holds zone->fov in x87 across the camPos copies (fld/fstp temp), cam=ebx/trace=esi swap, x-held inv in the normalises (only the steered `p[0] *= (inv = ..)` form), frame slots.
// 2026-12-14 (iteration 159, rung 3b, ~38 compiles): view 6 writes row2 y/z through the function's `matrix` local (matrix[9], matrix[10]) with the nearPlane store after row2[0]: 3491 -> 3488 bytes (orig 3489), 1252 -> 1215 differing bytes, insdiff lines 183 -> 180 (178/1225 with nearPlane after y). No effect: row2 x/y direct via V->matrix then pointer (CSE-identical), box store order (limit/boxMin/boxMax permutations identical), trace declared after the loop (cam=esi still, 3497), cam tail via V->camPos (identical), 1-4 dead initialised locals (lever s: +1..+2 bytes, worse). Worse: matrix[8] x write (1203 bytes but 205 lines; xyz 3490/1449; xz 3486/1376), same change in the look-at tail (t2 3483/1176/212, int-copy blowup with y too). Left: cam=ebx/trace=esi swap with late trace lea, zoneFov fld/fstp temp, x-held inv in the normalises, row2 x/y direct with z through lea.
// 2026-12-14 merge review: NOT kept: row2[0] through `row2` but y/z through `matrix[9]`/`matrix[10]` spells one row two ways (steering); the nearPlane store move alone measures 3491 / 1252 / 181 (no gain).
// 2026-12-15 (iteration 236): G2_View is retired: the camera step reads its own members (ViewManager / Camera: local = the
// rows at 0x20, position, previousPosition / previous / hasPrevious / frameTime, the zone is a Camera, buffer = the trace); the followed
// Car is read through the G2_Car view (STEP_CAR: Car is not restructured). Was `#define V ((G2_View*)this)`.
// 2026-12-15 (iteration 243, ~12 compiles): 3485 -> 3491 bytes (orig 3489), 2068 -> 865 differing, insdiff --norm 319 -> 238 lines. Kept: `TriCollector* trace = &buffer;` declared at the Erase and the Erase arguments read through it (VC6 folds them to [this+0x224/0x228] as the original, and the late lea gives trace esi / cam ebx: the register swap is gone); the `cam` alias of look dropped (pure CSE, identical bytes). No effect: trace declared at the block top but assigned at the Erase. Left: zoneFov loaded by fld / stored after the look copies, d copy schedule, lo / hi loads hoisted into the radius sqrt (original loads them after), view 6 / look-at row2 x87 forwarding, x-held inv in the normalises, `this` slot rank.
// 2026-12-17 (iteration 255, ~30 compiles): 865 -> 861 differing bytes (3491 / 3489), raw insdiff 298 -> 290 lines. Kept: previousPosition stored x, y, z
// (the original's first hunk: pos.y loaded early, z stored first; the x, z, y order of 2026-10-30 is now one hunk worse); zone->Fov() (the real Camera
// accessor) for G2_PassFloat (identical bytes). The first hunk's [ebx+0x18] / [ebx+0x1c] was this store order, not a member offset (Camera is typed right).
// Frame finding (/FAs, ebp frame: the slot nearest ebp is created first): ours puts `this` alone at -0x10 because view 6's and the look-at's row0
// (copies of the local.m CSE) merge into matrix's web (-0x20, live from the prologue), so no late-only slot is left for the this home; the original
// has a slot {view 6 row0, look-at row2} that the this home joins (-0x1c), look-at row0 with pos (-0x30) and the row2 z temps in matrix's slot (-0x20).
// Probe (not kept, unnatural): view 6 `float* row0 = row1 - 4;` (row0 no longer a copy of the CSE) puts view 6 row0 at the original's -0x1c and gives
// 848 / raw 262, but `this` stays at -0x10; the same in the look-at 897, both 848. No effect or worse: row0 = matrix / local.m + 0 / &local.m[1] - 1 in
// view 6 (CSE'd, 861-863), view 6 rows via &matrix[0/4/8] (1003), look-at row0 = matrix (909), look-at rows declared row2 first (860, slots unchanged),
// view 6 row0 declared after the dot (942), STEP_CAR as a static inline accessor (864), fewer `this` reads (hasPrevious / reset / car->body->size
// probes: this stays at -0x10, so its rank is not count-marginal), zoneFov declared at the zone block top (2778), zone->fov read directly at both
// uses (963: the compare reads the member, the original reads the [ebp+8] home), c += p0 as `c.y = p0.y + c.y` (identical: the fld p0.y; fadd c.y
// order stays), Vec3 c(d.x * 0.5f, ...) (2233), f[3] initialised in its declaration (863) or declared earlier (861).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf 861 -> 863, fabsf 861 -> 863; not kept.
// 2026-12-18 (iteration 270, ~25 compiles): renamed UpdatePose (evidence below). ViewManager is the real class (ctor 0x456490, vtable 0x4e1b74,
// `class ViewManager : public Camera`); the views left in this function were G2_Car / G2_Body (target / target->body): retired, the body reads
// the real Car (target, body, vec20b8; SetCockpitView without the `(Car*)` cast of the view) and CarBody (position, local.m, boundsA.a / b / c / d).
// 861 -> 863 (3491 / 3489): only the chase block's `look += d * t` x term flips its commutative operand order (fld look.x; fadd tmp.x -> fld tmp.x;
// fadd look.x) — a tie keyed on the chase block's body type alone (G2_Body* there 861, any CarBody* / const CarBody* spelling 863), not kept as a view.
// Frame model (this round, /FAs listing + both disassemblies): the 11 EH objects (p0, d, c, sph, lo, hi, hit, e, p, n, rows) are at the original's
// slots; only the top scalar slots differ. The slot groups are laid out by their total counted references (original -0x10 / -0x14 / -0x18 / -0x1c
// / -0x20 groups total 18 / 18 / 18 / 17 / 14; ours 21 / 19 / 18 / 14 / 14), so what is wrong is group MEMBERSHIP: the original's `this` home
// (9 refs) is shared by view 6's row0 and the look-at's row2 (17), and the x87 temps of row2[2] (eye.z, then eye.z - pos.z) go to -0x14 and the
// dead matrix slot -0x20; ours puts view 6's and the look-at's row0 into the matrix CSE web's slot (the self-copy `mov edi,[ebp-0x20]; mov
// [ebp-0x20],edi`), so the x87 temps join the this home (21) and it sorts first, pushing the three asm-operand groups down by 4.
// No effect or worse: the look-at rows renamed (right/upRow/forward, r0..r2, x/y/z, a0..a2, side/up2/fwd, rowX..rowZ: 863, not name-keyed);
// view 6 rows declared row2, row1, row0 or row0 after the nearPlane store (863, identical slots); look-at rows declared at the block top (862 /
// raw 300 vs 294); one row0 / row1 / row2 at function scope assigned in each block (893 / raw 362), initialised there (3516 B); view 6 rows
// before its transform block (3499 B); `ViewManager* v = this;` with every member through v (probe: copy-propagated, this home unchanged, 1067);
// view 6 `float* row0 = matrix;` (861 but the same self-copy into -0x20: a tie flip, not the frame; one row spelled two ways, not kept).
// 2026-12-18 (iteration 270): renamed FUN_00456b10 -> UpdatePose (previous line `void ViewManager::FUN_00456b10(float dt)`: commit d47d37b).
// 2026-12-19 (merge review, iteration 270): the body now reads the real Car / CarBody members in place of the G2_Car / G2_Body /
// STEP_CAR views (34 lines retyped; previous body: commit d47d37b, src/unk_4563e0.cpp).
// Evidence: it is the camera's per-frame pose update. It saves the previous pose (previousPosition, previous, hasPrevious), then writes
// the new pose (position, the local rows, fov, nearPlane) from the stage camera zone or from the preset of `view` (0-5 chase with the
// ray-cast clearance, 6 rigid look-at, 7 / 8 mounted). Car::EndFrame 0x45b390 calls it once per frame with the frame time, and
// PlaceCamera 0x4566e0 calls it with 0 after it resets the smoothing.
// 2026-12-19 (iteration 275, ~12 compiles): no gain, source unchanged (3491 / 3489, 863 differing, raw insdiff 294). Read: the view 6
// and look-at blocks are the only places the slot groups differ (this home -0x10 vs the original's -0x1c: ours puts view 6's / the
// look-at's row0 into the matrix slot -0x20 and the eye.z / eye.z - pos.z x87 temps into the this group; the original has {this, view 6
// row0, look-at row2}, look-at row0 with pos -0x30, the z temps at -0x14 and -0x20). Tried: look-at row0 declared after
// G2_Normalize(row2) (914 / raw 416, frame +4); the `matrix` local removed (this->local.m at the four memcpys: identical, CSE);
// view 6's three cross operands through one reassigned `axis` variable (the original stores one [ebp+8] operand in each branch:
// identical, ours already shares [ebp+8]); `const Vec3& neg = -..` in the third branch (the original passes the operator's eax result:
// UpdatePose unchanged, but the TU's static-initialiser symbols renumber and two exact functions DIFF: rejected); G2_Normalize in the
// exact sibling 0x45bc20's spelling (`p[0] *= (inv = 1.0f / len); p[1] = p[1] * inv; p[2] = p[2] * inv;`: raw 294 -> 291 and the
// view 6 x-held `fst inv; fmulp` of the original, but 863 -> 1067: the chase block's look += d * t fadd ties flip; not kept);
// 1-3 typedefs before the function (identical: not count-keyed). Lead (CityLight::Render, this iteration): two inline expansions
// that read one caller variable through a reference share their CSE temps' slot; check whether the original's z temps / rows come
// from a helper taking the row by reference.
// 2026-12-22 (iteration 290, ~25 compiles): 863 -> 779 differing (3491 / 3489), raw insdiff 294 -> 132 lines. Kept: view 6 and
// the look-at tail build their forward row through one inline G2_UnitDir(row, eye, position) (row = eye - position,
// G2_Normalize): the this home is at the original's [ebp-0x1c] and the three asm-operand groups at -0x10 / -0x14 / -0x18
// (152 lines; the helper in only one block 141 / 151, 3493 B); view 6 declares its rows in build order row2, row0, row1 (152 -> 132;
// any order without row0 first is 132, the look-at's rows in that order 134-136). Identical: Vec3& or float* parameters,
// worldUp declared at the look-at top or after the call, view 8's f before rows. Worse: view 6's nearPlane after the call (178).
// Not kept: G2_Normalize as `float inv; p[0] *= (inv = 1.0f / len); p[1] = p[1] * inv; ...` (132 -> 129 lines, 779 -> 1021 B;
// not the exact sibling 0x45bc20's spelling, which inlines the sqrt: 166, 3493 B). Left: zoneFov fld / fstp, chase d / c
// schedules (c += p0 fadd order), view 8 f[3] at -0x54 (original -0x48, since the helper), view 6 row2 first store through the
// pointer (original direct [ecx+0x40]), the x-held inv in the normalises, the look-at inv slot.
// 2026-12-22 (iteration 291, ~45 compiles): 779 -> 616 differing (3491 -> 3492 / 3489), raw insdiff 132 -> 93 changed lines (--norm 218 ->
// 172). Kept: view 8's f scoped to its cross block (f joins the [ebp-0x48] slot of c / q / worldUp as in the original; was hi's -0x54;
// declared at the view 8 top or as a G2_P3 struct: unchanged); G2_Normalize in the exact sibling 0x45bc20's spelling (x-held inv in
// both expansions; `p[1] = inv * p[1]` and `p[1] *= inv` give the same bytes); view 6 stores nearPlane before the rows and declares
// them row1, row2, row0 (row2 first stores direct [ecx+0x40] / [ecx+0x44] then the lea, as the original: 125 -> 105); the look-at rows
// in the same order (105 -> 101; row1, row0, row2 103; row2, row1, row0 109); view 6's first branch names its own cross operand `a`
// like branches 2 and 3 (the dot's up pointer stays in ecx and the [ebp+8] store moves into the branch: 107 -> 93 in the final state;
// the dot read without an `up` pointer gives [esi+0x38] operands instead). Cost: the chase block's `look += d * t` x fadd tie flips
// (4 lines; two unused locals at the function top flip it back -- a count tie, probe only, nothing kept). Not kept: `&(-body->Forward())[0]`
// as the third branch's operand reproduces the original's `mov [ebp+8],eax` (3489 B) but the temporary dangles after its full
// expression and moves the chase slots (1729 B); `const Vec3& neg` still leas [ebp-0x78] (the +3 bytes left). zoneFov read after
// the look copies (also with a (float) cast) is still an int copy and drops the [ebp+8] reload (3488 / 3489 B, 2120-2561 B). worldUp
// scoped to the look-at cross (identical). Left: zoneFov fld / fstp, the neg lea (+3 B), chase lo / hi / box / hit schedules and
// c += p0 order, the look-at inv / z temp slots (-0x10 / -0x20 swapped) and its row0 home store, view 6 / look-at `inv * y` order.
// 2026-12-22 (iteration 294, ~15 compiles, VC6 x87 operand-order rule of iteration 293): 616 -> 612 differing (3492 / 3489), raw insdiff
// 93 -> 85. Kept: `d -= p0` per field (c += p0 now loads c first, predicted). `inv * y`: an unnamed CSE'd reciprocal `p[i] *= 1.0f / len`
// still loads the forwarding temps first (3500 / 880); component locals in G2_Normalize or G2_UnitDir load inv first but drop the row's
// intermediate stores (3480-3516 B, 1990-2183). Left as before: zoneFov fld / fstp, copy schedules, look-at inv / z slots, neg lea, the
// `look += d * t` x tie. NOTES iteration 294.
// 2026-12-22 (iteration 295, no compile of this function, analysis only): the offset-0 naming rule (NOTES iteration 295) does not reach
// the `look += d * t` x term: both operands are indirect (look through ebx, the operator's result through eax) and look.x / .y / .z are
// all named directly, so the rule gives one order for x, y and z (ours: the result first). The original's x-only flip stays the count
// tie of iterations 270 / 291. No other x-term hunk here (the `inv * y` hunks are y terms).
// 2026-12-22 (iteration 306): 612 -> 154 differing (3492 -> 3489 bytes, the original size), raw insdiff -/+ lines 77 -> 42 (jump targets masked).
// Kept: view 6 / look-at crosses through G2_Cross (the third branch passes `-body->Forward()`: the +3 bytes are gone); d, lo, hi, hit
// declared before they are assigned; the sphere radius from d.Length(). Previous lines: commit b939dcff.
// zoneFov: probe only, `float f = c->fov; return f;` in an inline getter, called after the look copies, gives the original's fld / fstp
// block completely; the plain Fov() is an int copy. Also open: `inv * y` in G2_Normalize loads inv first in the original. Traced on the
// probe build (larger key is loaded first): y / z temps have key 64 * number (1852, 1856 in view 6; 1909, 1913 in the tail), inv has
// 0x10000 + 32 * number (808 / 814), so with these keys inv comes first only if the y / z temps are numbered below 1428 / 1431.
void ViewManager::UpdatePose(float dt)
{
    float* matrix = local.m;
    frameTime = dt;
    float* pos = &position.x;
    // 2026-12-17 (iteration 255): stored x, y, z (was x, z, y: `previousPosition[0] = pos[0]; previousPosition[2] = pos[2];
    // previousPosition[1] = pos[1];`). The scheduler then loads pos.y early and stores z first, as the original.
    previousPosition[0] = pos[0];
    previousPosition[1] = pos[1];
    previousPosition[2] = pos[2];
    memcpy(previous.m, matrix, sizeof(local.m));
    if (reset) {
        hasPrevious = 0;
        reset = 0;
    } else {
        hasPrevious = 1;
    }
    Car* car = target;
    if (car) {
        int cockpit = 0;
        if (zone == 0 && view == 8) {
            cockpit = 1;
        }
        car->SetCockpitView(cockpit);
    }
    if (zone) {
        // A stage camera zone: follow the car with the zone's own camera.
        CarBody* body = car->body;
        G2_P3 local;
        local.x = body->boundsA.c.x;
        local.y = body->boundsA.c.y;
        local.z = body->boundsA.c.z;
        local.z = body->boundsA.b.z * 0.75f + body->boundsA.a.z * 0.25f;
        local.y = body->boundsA.b.y * 0.8f + body->boundsA.a.y * 0.2f;
        {
            const float* trans = &body->position.x;
            const float* mtx = body->local.m;
            const float* point = (const float*)&local;
            float* result = (float*)&eye;
            G2_TRANSFORM_ADD();
        }
        float zoneFov = zone->Fov(); // 2026-12-17 (iteration 255): was G2_PassFloat(zone->fov)

        look.x = zone->position.x;
        look.y = zone->position.y;
        look.z = zone->position.z;
        fov = zoneFov;
        if (autoFov) {
            Vec3 d(eye);
            d -= look;
            float angle = d.Length();
            if (angle > 1.0f) {
                angle = target->body->boundsA.d * 3.0f / angle * 1.5707964f;
                if (angle > zoneFov) {
                    angle = zoneFov;
                } else if (angle < 0.28274336f) {
                    angle = 0.28274336f;
                }
                fov = angle;
            } else {
                fov = 0.28274336f;
            }
        }
        if (!zone->flag) {
            memcpy(matrix, zone->local.m, sizeof(zone->local.m));
            pos[0] = zone->position.x;
            pos[1] = zone->position.y;
            pos[2] = zone->position.z;
            goto finish;
        }
    } else {
        fov = CameraTable::presets[view].fov;
        if (view < 6) {
            // Chase cameras: keep the camera position clear of the track geometry (ray cast).
            CarBody* body = car->body;
            Vec3 p0;
            {
                const float* trans = &body->position.x;
                const float* mtx = body->local.m;
                const float* point = &body->boundsA.c.x;
                float* result = (float*)&p0;
                G2_TRANSFORM_ADD();
            }
            // 2026-12-22 (iteration 294): d subtracts p0 per field, as the exact sibling SweepSphereEdge 0x4b4090 (src/unk_4b3470.cpp:
            // `e = *b; e.x -= va.x; e.y -= va.y; e.z -= va.z;`). p0's fields are then named before c's, so in `c += p0` c is the newer
            // leaf and is loaded first (`fld c.y; fadd p0.y`), as the original (VC6 x87 operand-order rule, NOTES iteration 293).
            // Same values. Old lines (commit c36370d):
            // 2026-12-22 (iteration 306): d, lo, hi and hit are declared first and assigned after (fewer differing bytes; probably because
            // constructor markers are scheduling barriers, not traced). Previous lines: commit b939dcff.
            Vec3 d;
#if 0
            Vec3 d(look);
            d -= p0;
#endif
            d = look;
            d.x -= p0.x;
            d.y -= p0.y;
            d.z -= p0.z;
            Vec3 c;
            c.x = d.x * 0.5f;
            c.y = d.y * 0.5f;
            c.z = d.z * 0.5f;
            c += p0;
            G2_Sphere sph;
            sph.center.x = c.x;
            sph.center.y = c.y;
            sph.center.z = c.z;
            sph.radius = d.Length() * 0.5f;
            Vec3 lo;
            Vec3 hi;
            lo = look;
            hi = look;
            {
                float* l = &lo.x;
                float* h = &hi.x;
                const float* cp = &look.x;
                const float* pp = &p0.x;
                for (int i = 0; i < 3; i++, cp++) {
                    float a = *cp - 0.1f;
                    float b = *cp + 0.1f;
                    if (a < l[i]) {
                        l[i] = a;
                    }
                    if (b > h[i]) {
                        h[i] = b;
                    }
                    a = pp[i] - 0.1f;
                    b = pp[i] + 0.1f;
                    if (a < l[i]) {
                        l[i] = a;
                    }
                    if (b > h[i]) {
                        h[i] = b;
                    }
                }
            }
            TriCollector* trace = &buffer;
            trace->hits.Erase(trace->hits.begin(), trace->hits.end());
            G2_CopyCorner(trace->mn, lo);
            G2_CopyCorner(trace->mx, hi);
            trace->limit = 0x11;
            buffer.sphere = &sph;
#if 0 // 2026-12-15 (iteration 236): V (the G2_View cast of this) retired, the members are ViewManager's
            V->stage->CollectInSphere(trace, (S414Sphere*)&sph);   // 2026-12-15 (iteration 234): G2_Sphere (SceneSphere with the local's EH state) is the query sphere S414Sphere
#endif
#if 0 // 2026-12-19 (iteration 274): CollectInSphere takes the SceneSphere, G2_Sphere's base (S414Sphere retired). Old line:
            stage->CollectInSphere(trace, (S414Sphere*)&sph);
#endif
            stage->CollectInSphere(trace, &sph);
            float t = trace->Cast(0.1f, &p0.x, &d.x, 0, 0);
            if (t < 0.999f) {
                Vec3 hit;
                Vec3 e;
                hit = p0;
                hit += d * t;
                hit.y = look.y;
                e.x = hit.x - p0.x;
                e.y = hit.y - p0.y;
                e.z = hit.z - p0.z;
                if (trace->Cast(0.1f, &p0.x, &e.x, 0, 0) < 0.999f) {
                    look = p0;
                    look += d * t;
                } else {
                    look = hit;
                }
            }
        }
        if (view == 8) {
            // Cockpit view: the head moves with the car's acceleration.
            CarBody* body = target->body;
            Vec3 p = *(Vec3*)&CameraTable::presets[8].position;
            p.x -= target->vec20b8.x * 0.024f;
            p.y -= target->vec20b8.y * 0.027f;
            p.z -= target->vec20b8.z * 0.024f;
            {
                const float* trans = &body->position.x;
                const float* mtx = body->local.m;
                const float* point = (const float*)&p;
                float* result = pos;
                G2_TRANSFORM_ADD();
            }
            memcpy(matrix, body->local.m, sizeof(local.m));
            Vec3 n = -target->vec20b8;
            n.x = n.x * 0.1f;
            n.y = 1.0f;
            n.z = n.z * 0.05f + 0.02f;
            G2_NormLen(&n.x);
            SceneTransform rows;
            // 2026-12-22 (iteration 291): f is scoped to the cross that reads it: it then shares the [ebp-0x48] slot with the chase
            // block's c, view 7's q and the look-at's worldUp as in the original (was [ebp-0x54], hi's). Old lines (commit b6b52a8):
#if 0
            float f[3];
            f[0] = 0.0f;
            f[1] = 0.0f;
            f[2] = 1.0f;
            {
                const float* b = f;
#endif
            {
                float f[3];
                f[0] = 0.0f;
                f[1] = 0.0f;
                f[2] = 1.0f;
                const float* b = f;
                const float* a = &n.x;
                float* dst = &rows.m[0];
                G2_CROSS();
            }
            rows.m[4] = n.x;
            rows.m[5] = n.y;
            rows.m[6] = n.z;
            {
                const float* b = &rows.m[4];
                const float* a = &rows.m[0];
                float* dst = &rows.m[8];
                G2_CROSS();
            }
            local.Multiply(&rows);
            nearPlane = G2_kNearCockpit;
            return;
        }
        if (view == 7) {
            // Mounted camera 2: fixed offset from the car.
            CarBody* body = target->body;
            G2_P3 q = *(G2_P3*)CameraTable::presets[7].position;
            const float* trans = &body->position.x;
            const float* mtx = body->local.m;
            const float* point = (const float*)&q;
            float* result = pos;
            G2_TRANSFORM_ADD();
            memcpy(matrix, body->local.m, sizeof(local.m));
            nearPlane = G2_kNearMount;
            return;
        }
        if (view == 6) {
            // Rigid mounted camera looking at the car's target point.
            CarBody* body = target->body;
            const float* trans = &body->position.x;
            const float* mtx = body->local.m;
            const float* point = (const float*)&CameraTable::presets[6].position;
            float* result = pos;
            G2_TRANSFORM_ADD();
            // 2026-12-22 (iteration 290): the forward row through G2_UnitDir (shared with the look-at tail), the rows declared in
            // the order they are built (row2, row0, row1: 152 -> 132 raw insdiff lines; row0 first 152). Old lines (commit a82c2e9):
#if 0
            float* row0 = &local.m[0];
            float* row1 = &local.m[4];
            float* row2 = &local.m[8];
            row2[0] = eye.x;
            row2[1] = eye.y;
            row2[2] = eye.z;
            nearPlane = G2_kNearRigid;
            row2[0] -= pos[0];
            row2[1] -= pos[1];
            row2[2] -= pos[2];
            G2_Normalize(row2);
#endif
            // 2026-12-22 (iteration 291): nearPlane stored before the rows, the rows declared row1, row2, row0 (the original's lea
            // order: row1, then row2, row0 = the matrix CSE), and the first branch's cross operand is its own `a` like the other two
            // branches (the original keeps the up-row pointer of the dot in ecx and stores it into the [ebp+8] operand only inside
            // the branch). Old lines (commit b6b52a8):
#if 0
            float* row2 = &local.m[8];
            float* row0 = &local.m[0];
            float* row1 = &local.m[4];
            nearPlane = G2_kNearRigid;
            G2_UnitDir(row2, eye, position);
            const float* up = &body->local.m[4];
            float dot = row2[0] * up[0] + row2[1] * up[1] + row2[2] * up[2];
            if ((float)fabs(dot) < 0.9f) {
                G2_CROSS_OF(row0, row2, up);
                G2_Normalize(row0);
#endif
            nearPlane = G2_kNearRigid;
            float* row1 = &local.m[4];
            float* row2 = &local.m[8];
            float* row0 = &local.m[0];
            G2_UnitDir(row2, eye, position);
            const float* up = &body->local.m[4];
            float dot = row2[0] * up[0] + row2[1] * up[1] + row2[2] * up[2];
            if ((float)fabs(dot) < 0.9f) {
                G2_Cross(&body->local.m[4], row2, row0);
                G2_Normalize(row0);
            } else if (dot < 0.0f) {
                G2_Cross(&body->local.m[8], row2, row0);
            } else {
                // 2026-12-20 (iteration 281): the forward row through CarBody::Forward() (was `-*(Vec3*)&body->local.m[8]`, commit 6c4453f).
                G2_Cross(-body->Forward(), row2, row0);
            }
            G2_Cross(row2, row0, row1);
            return;
        }
    }
    // Look-at camera: right = up x forward, up = forward x right.
    {
        pos[0] = look.x;
        pos[1] = look.y;
        pos[2] = look.z;
        // 2026-12-22 (iteration 291): the rows declared row1, row2, row0 as in view 6. Old lines (commit b6b52a8):
#if 0
        float* row0 = &local.m[0];
        float* row1 = &local.m[4];
        float* row2 = &local.m[8];
#endif
        float* row1 = &local.m[4];
        float* row2 = &local.m[8];
        float* row0 = &local.m[0];
        // 2026-12-22 (iteration 290): the forward row through G2_UnitDir (shared with view 6). Old lines (commit a82c2e9):
#if 0
        row2[0] = eye.x;
        row2[1] = eye.y;
        row2[2] = eye.z;
        float worldUp[3];
        worldUp[0] = 0.0f;
        worldUp[1] = 1.0f;
        worldUp[2] = 0.0f;
        row2[0] -= pos[0];
        row2[1] -= pos[1];
        row2[2] -= pos[2];
        G2_Normalize(row2);
#endif
        float worldUp[3];
        worldUp[0] = 0.0f;
        worldUp[1] = 1.0f;
        worldUp[2] = 0.0f;
        G2_UnitDir(row2, eye, position);
        G2_Cross(worldUp, row2, row0);
        G2_NormalizeZXY(row0);
        G2_Cross(row2, row0, row1);
    }
finish:
    nearPlane = G2_kNearMount;
}
// 2026-12-18 (iteration 270): STEP_CAR retired. Old line:
#if 0
#undef STEP_CAR
#endif


// ---- G3: camera offsets, camera.txt loader, fixed camera, module end ----

struct G3Vec3 {
    float x, y, z;
    G3Vec3 operator+(const G3Vec3& o) const { G3Vec3 r = { x + o.x, y + o.y, z + o.z }; return r; }
};
// Keys of camera.txt (0x4fa8f0, 9 cameras x 4 keys).
ConfigKey G3CameraKeys[36] = {
    { "Camera1LookAt", 4 },
    { "Camera1Position", 4 },
    { "Camera1Stiffness", 2 },
    { "Camera1Fov", 2 },
    { "Camera2LookAt", 4 },
    { "Camera2Position", 4 },
    { "Camera2Stiffness", 2 },
    { "Camera2Fov", 2 },
    { "Camera3LookAt", 4 },
    { "Camera3Position", 4 },
    { "Camera3Stiffness", 2 },
    { "Camera3Fov", 2 },
    { "Camera4LookAt", 4 },
    { "Camera4Position", 4 },
    { "Camera4Stiffness", 2 },
    { "Camera4Fov", 2 },
    { "Camera5LookAt", 4 },
    { "Camera5Position", 4 },
    { "Camera5Stiffness", 2 },
    { "Camera5Fov", 2 },
    { "Camera6LookAt", 4 },
    { "Camera6Position", 4 },
    { "Camera6Stiffness", 2 },
    { "Camera6Fov", 2 },
    { "Camera7LookAt", 4 },
    { "Camera7Position", 4 },
    { "Camera7Stiffness", 2 },
    { "Camera7Fov", 2 },
    { "Camera8LookAt", 4 },
    { "Camera8Position", 4 },
    { "Camera8Stiffness", 2 },
    { "Camera8Fov", 2 },
    { "Camera9LookAt", 4 },
    { "Camera9Position", 4 },
    { "Camera9Stiffness", 2 },
    { "Camera9Fov", 2 },
};

// The Car body as the camera reads it (Car+0x24): position at +0x14, matrix rows at +0x20 (stride 0x10),
// heading at +0x30/+0x38 and velocity at +0x40/+0x44/+0x48.
struct G3CameraBody {
    BYTE unk0[0x14];
    float pos[3];                      // 0x14
    float row0[3];                     // 0x20
    float unk2c;
    float row1[3];                     // 0x30 (x, y, z: heading uses x and z)
    float unk3c;
    float vel[3];                      // 0x40
};

struct G3CameraCar {
    BYTE unk0[0x24];
    G3CameraBody* body;                // 0x24
};

// 2026-12-15 (iteration 236): G3CameraView is the ViewManager (target 0x1cc, view 0x1d4). Old text:
#if 0
// The ViewManager fields the camera functions read.
struct G3CameraView {
    BYTE unk0[0x1cc];
    G3CameraCar* car;                  // 0x1cc
    BYTE unk1d0[4];
    int view;                          // 0x1d4
};
#endif

// Transforms *point by the three rows at *matrix and adds *trans (as the original's inline assembler).
#define G3_TRANSFORM(point, matrix, result, trans) \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, result \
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

// FUNCTION: RALLYTROPHY 0x4578c0
// forward/right are two float[3] locals, presets[v->view] is indexed directly, fwd[2] is read through volatile.
// Each G3_TRANSFORM sits in its own inner block with its own locals; keep the permute-found statement orders
// and the first product of look[2] in a named temporary.
// History: analysis/history/unk_4563e0.md
void ViewManager::FUN_004578c0(float* eye, float* look)
{
    // 2026-12-15 (iteration 236): was `G3CameraView* v = (G3CameraView*)this;` (the view is ViewManager itself; the car goes through G3CameraCar)
    G3CameraCar* car;
    // fakematch: 2026-12-15 (iteration 236): a local alias of `this` (the shape the view cast had); with `target` / `view` read
    // through `this` directly one fmul operand order differs (5 bytes; not count-driven: k = 1..6 typedefs before it unchanged).
    ViewManager* v = this;
    car = (G3CameraCar*)v->target;
    if (0 == car) {
        eye[0] = 0;
        eye[1] = 0;
        eye[2] = 100.0f;
        look[0] = 0;
        look[1] = 0;
        look[2] = 0;
        return;
    }
    G3CameraBody* body;
    body = car->body;
    if (6 == v->view) {
        {
            const float* trans = body->pos;
            const float* matrix = body->row0;
            const float* point = CameraTable::presets[6].lookAt;
            G3_TRANSFORM(point, matrix, eye, trans);
        }
        eye = (float*)body->pos;
        {
            const float* matrix = body->row0;
            const float* point = CameraTable::presets[v->view].position;
            G3_TRANSFORM(point, matrix, look, eye);
        }
        return;
    }
    float fwd[3];
    float right[3];
    fwd[2] = body->vel[2];
    float z;
    fwd[0] = body->vel[0];
    z = *(volatile float*)&fwd[2];
    if (z * z + fwd[0] * fwd[0] <= 0.001f) {
        if (*(unsigned int*)&body->vel[1] & 0x80000000) {
            fwd[0] = body->row1[0];
            fwd[2] = body->row1[2];
        } else {
            fwd[0] = -body->row1[0];
            fwd[2] = -body->row1[2];
        }
    }
    float z2;
    z2 = *(volatile float*)&fwd[2];
    float inv;
    inv = 1.0f / (float)sqrt(z2 * z2 + fwd[0] * fwd[0]);
    fwd[0] = fwd[0] * (inv);
    fwd[2] = fwd[2] * (inv);
    right[2] = -fwd[0];
    right[0] = fwd[2];
#define P CameraTable::presets[v->view]
    eye[0] = right[0] * P.lookAt[0] + fwd[0] * P.lookAt[2] + body->pos[0];
    eye[1] = P.lookAt[1] + body->pos[1];
    eye[2] = right[2] * P.lookAt[0] + P.lookAt[2] * fwd[2] + body->pos[2];
    look[0] = fwd[0] * P.position[2] + right[0] * P.position[0] + body->pos[0];
    look[1] = P.position[1] + body->pos[1];
    float fz = fwd[2] * P.position[2];
    look[2] = fz + right[2] * P.position[0] + body->pos[2];
#undef P
}

// The message text of a temporary string (the original tests the pointer after loading the empty literal).
static inline int G3InlineBalance(int a) { return a + 1; }
static inline const char* G3TextOf(const TmpString& s)
{
    const char* text = NullStr::Get();
    if (s.ptr) text = s.ptr;
    return text;
}

#pragma comment(linker, "/alternatename:?Tidy@PathString@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Grow@PathString@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@PathString@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:?Tidy@TmpString@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?MissingText@@YA?AVTmpString@@ABVPathString@@PBD@Z=??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@PBD@Z")

// FUNCTION: RALLYTROPHY 0x457b10
// The discarded G3InlineBalance calls before the macro (14) spend the inliner budget so the runtime_error copy keeps
// its out-of-line _Tidy/assign calls (same trick as Car::LoadTiresIni); fewer than ~13 leave the copy inlined.
// original: FUN_00457b10 (stdcall; ViewManager camera.txt loader)
void LoadCameraPresets()
{
    Config config;
    config.Define(G3CameraKeys, 36);
    if (!config.Load("data/settings/camera.txt", true, false, 0)) {
        throw std::runtime_error(AsString(
            PathString(G3TextOf(MissingText(PathString("Missing variables in file: "), "data/settings/camera.txt")))));
    }
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
    G3InlineBalance(1);
#define G3_LOAD(n) \
    do { \
        CameraPreset* p_ = &CameraTable::presets[n - 1]; \
        const ConfigVector3& a_ = config.GetVector3("Camera" #n "LookAt"); \
        p_->lookAt[0] = a_.values[0]; \
        p_->lookAt[1] = a_.values[1]; \
        p_->lookAt[2] = a_.values[2]; \
        const ConfigVector3& b_ = config.GetVector3("Camera" #n "Position"); \
        p_->position[0] = b_.values[0]; \
        p_->position[1] = b_.values[1]; \
        p_->position[2] = b_.values[2]; \
        p_->stiffness = config.GetFloat("Camera" #n "Stiffness"); \
        p_->fov = config.GetFloat("Camera" #n "Fov") * 0.0174532925f; \
    } while (0)
    G3_LOAD(1);
    G3_LOAD(2);
    G3_LOAD(3);
    G3_LOAD(4);
    G3_LOAD(5);
    G3_LOAD(6);
    G3_LOAD(7);
    G3_LOAD(8);
    G3_LOAD(9);
    DAT_00508c98.x = CameraTable::presets[6].lookAt[0];
    DAT_00508c98.y = CameraTable::presets[6].lookAt[1];
    DAT_00508c98.z = CameraTable::presets[6].lookAt[2];
}

// FUNCTION: RALLYTROPHY 0x458150
// Matches with the x look-at read through the global (see the fakematch below); bytes and relocation targets equal.
// built 77 vs original 100 bytes: the original loads pos.x onto the FP stack first (fld [eax]; fadd st,st(1); fstp st(0) later),
// copies y/z through edx/ecx and re-reads 6c/70 from memory for the += offset; ours folds x into the add. Tried Vec3 and float locals.
// 2026-12-03: ~25 more forms (float x local kept for the add + separate dat_74 = pos->x, chained y/z stores, Vec3 copy, double x): best 85 bytes/17 differ (x local + chained y/z, x stored last); none reproduce the fstp st(0) pop.
// 2026-12-05 rung 10 (~4000 bench compiles): 77 -> 100 bytes (= orig), 29 -> 9 differing. The six globals are preset 7
// original: FUN_00458150 (thiscall that never reads this; the fixed in-car camera, preset 7)
// Preset 7 follows the viewport position: position = pos, look-at = pos + the configured Camera7 look-at (saved at load).
// History: analysis/history/unk_4563e0.md
void ViewManager::FUN_00458150(void* viewport)
{
    const Vec3* pos = (const Vec3*)viewport;
    CameraPreset& p = CameraTable::presets[6];
    p.lookAt[0] = pos->x;
    p.position[0] = pos->x;
    p.position[1] = pos->y;
    p.position[2] = pos->z;
    p.lookAt[1] = pos->y;
    p.lookAt[2] = pos->z;
    // fakematch: x reads the look-at through the global, not p: ranks it below the offset so x is offset-first (fld DAT_00508c98.x; fadd st,st(1)) while y/z stay look-at-first
    p.lookAt[0] = CameraTable::presets[6].lookAt[0] + DAT_00508c98.x;
    p.lookAt[1] = p.lookAt[1] + DAT_00508c98.y;
    p.lookAt[2] = p.lookAt[2] + DAT_00508c98.z;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x4581c0
// SYMBOL: _$E35
typedef void Generated_4581c0();

// FUNCTION: RALLYTROPHY 0x4581e0
// SYMBOL: _$E34
typedef void Generated_4581e0();
