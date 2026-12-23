// Car collision broadphase members (0x4581f0-0x4586cf, module end pair 0x4586d0/0x4586f0).
// Map: analysis/range-4563e0.md section 2.
// 2026-12-15 (iteration 234): the full Stage first (Car::stage calls Stage::CollectNearPoint; the M2_Stage view is retired).
#include "unk_4843e0.h"   // before rallytrophy.h (stage.h includes it): the full NetSession
#include "stage.h"
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "unk_47c460.h"
#include "unk_47b4c0.h"
#include "unk_474c50.h"
#include "unk_472c90.h"
#include "rallytrophy.h"
#include "unk_419f00.h"   // 2026-12-19 (iteration 274): ColHolder (the body box is its SceneBounds)

extern float DAT_004e13a0;

// 2026-12-15 (iteration 203): the file-local QuerySphere (Vec3 center; float radius) is QuerySphere (include/unk_472c90.h).
// The terrain/stage object at Car+0x14fc: collects the surface triangles inside a sphere.

// 2026-12-15 (iteration 233): M2_Query is TriCollector (Car::vec1464, include/unk_418570.h; mode = limit) and the query sphere is SceneSphere
// (QuerySphere has its members: Vec3 center, float radius). Old text:
#if 0
// The query object at Car+0x1464: an index vector followed by the world box and the sphere pointer.
class M2_Query {
public:
    std::vector<int> v;                // 0x00: first at +4, last at +8
    BYTE unk10[4];
    float minX, minY, minZ;            // 0x14
    float maxX, maxY, maxZ;            // 0x20
    QuerySphere* sphere;                 // 0x2c
    int mode;                          // 0x30
};

struct M2_Stage {
    void Collect(M2_Query* query, QuerySphere* sphere); // 0x4114c0
};
#endif
// 2026-12-15 (iteration 234): M2_Stage is the Stage (Collect = Stage::CollectNearPoint 0x4114c0). Old text:
#if 0
struct M2_Stage {
    void Collect(TriCollector* query, SceneSphere* sphere); // 0x4114c0
};
#endif

// 2026-12-19 (iteration 274): retired: the box is the body's ColHolder SceneBounds (CarBody::attach->box: a / b at holder + 4 / + 0x10), the
// body the CarBody (position, local, attach; CollideWith 0x41d7d0 is CarBody::CollideWith, the M2_Body declaration was a phantom), the car
// the Car (body, stageRef.hits / applied / stage; vec1464 the query). Old text:
#if 0
// The local box of the body (body+0x234).
struct M2_Box {
    BYTE unk0[4];
    float lo[3];                       // 0x04
    float hi[3];                       // 0x10
    BYTE unk1c[0x40 - 0x1c];
};

struct M2_Body {
    BYTE unk0[0x14];
    float pos[3];                      // 0x14
    float mat[3][4];                   // 0x20 (rows 0x10 apart)
    BYTE unk50[0x234 - 0x50];
    M2_Box* box;                       // 0x234
#if 0 // 2026-12-19 (iteration 272): CarBody::CollideWith (named at its definition). Old line:
    int FUN_0041d7d0(M2_Body* other, int flag);     // 0x41d7d0: body collision
#endif
    int CollideWith(M2_Body* other, int flag);      // 0x41d7d0: body collision (CarBody::CollideWith)
#if 0 // 2026-12-15 (iteration 229): ApplyCarCollisions calls the real CarBody::FUN_0041fc60 / Integrate (0x41c010)
    void FUN_0041fc60(void* car, M2_Stage* stage);  // 0x41fc60
    void FUN_0041c010();                            // 0x41c010
#endif
};

// 2026-12-15 (iteration 211): M2_Car stays. body is a CarBody here, but the box at body+0x234 is `BodyAttach* attach` (opaque) where M2_Box has
// lo/hi, CarBody has no FUN_0041d7d0 / FUN_0041fc60 declarations, and the query at Car+0x1464 is CarTrace (vec1464) where M2_Query has
// the min/max box, sphere pointer and mode; hits/applied/stage are blk14e8.unk14f4/applied/stage.
struct M2_Car {
    BYTE unk0[0x24];
    M2_Body* body;                     // 0x24
    BYTE unk28[0x1464 - 0x28];
#if 0 // 2026-12-15 (iteration 233): TriCollector
    M2_Query query;                    // 0x1464
#endif
    TriCollector query;                // 0x1464
    BYTE unk1498[0x14f4 - 0x1498];
    int hits;                          // 0x14f4
    int applied;                       // 0x14f8
#if 0 // 2026-12-15 (iteration 234): the Stage
    M2_Stage* stage;                   // 0x14fc
#endif
    Stage* stage;                      // 0x14fc
};
#endif

// Transforms *point by the rotation *matrix (rows 0x10 apart), adds *trans and stores the result in *result.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define M2_TRANSFORM_ADD() \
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

// Adds the edge e to the lower or upper corner of the box, per component, by the sign bit of e.
// 2026-12-22 (iteration 298): each arm is the plain sum `a + corner` (same value: the old `t = a; t = t + corner` adds the same two
// floats). The old t copy ranked the edge first in every sum (an inline local outranks the fields), also in the ax step whose
// two arms VC6 merges into one hoisted sum (mx starts as a copy of mn); the original loads mn first there (NOTES iteration 298).
// Old body (commit 10ee0b4):
#if 0
    unsigned int sign = 0x80000000;
    unsigned int sx = *(unsigned int*)&e.x;
    float a = e.x;
    if (sign & sx) { float t = a; t = t + mn.x; mn.x = t; } else { float t = a; t = t + mx.x; mx.x = t; }
    unsigned int sy = *(unsigned int*)&e.y;
    float b = e.y;
    if (sign & sy) { float t = b; t = t + mn.y; mn.y = t; } else { float t = b; t = t + mx.y; mx.y = t; }
    unsigned int sz = *(unsigned int*)&e.z;
    float c = e.z;
    if (sign & sz) { float t = c; t = t + mn.z; mn.z = t; } else { float t = c; t = t + mx.z; mx.z = t; }
#endif
inline void Extend(const Vec3& e, Vec3& mn, Vec3& mx)
{
    unsigned int sign = 0x80000000;
    unsigned int sx = *(unsigned int*)&e.x;
    float a = e.x;
    if (sign & sx) mn.x = a + mn.x; else mx.x = a + mx.x;
    unsigned int sy = *(unsigned int*)&e.y;
    float b = e.y;
    if (sign & sy) mn.y = b + mn.y; else mx.y = b + mx.y;
    unsigned int sz = *(unsigned int*)&e.z;
    float c = e.z;
    if (sign & sz) mn.z = c + mn.z; else mx.z = c + mx.z;
}

inline void Scale(Vec3& v, float s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

// Registers the car's world box (the body's local box, enlarged, rotated into the world) with the stage.
// FUNCTION: RALLYTROPHY 0x4581f0
// 2026-12-22 (iteration 309): 24 -> 0, exact (923 bytes), one fakematch. Traced: the first scheduling window (81 entries from the start of the
// function) ended at the fld of ay[1] but already held trans's add and store. In the original both come after that fld and issue in the
// idle integer slots behind `fmul [ebp-0x48]` in the next window. So the operand pointers belong to the transform, and the window needs two more entries
// without code before ay[1]: h's EH marker (declared with mn and mx) and one x87 copy (op 162), here from the parentheses in the lo.y line.
// Previous lines: commit ce65cf7e.
// History: analysis/history/unk_4581f0.md
void Car::CollectNearbyGeometry()
{
    CarBody* body = this->body;
#if 0 // 2026-12-20 (iteration 282): the matrix as its SceneTransform (rows through SceneTransform::Row). Old line (f3876b9):
    const float* matrix = body->local.m;
#endif
    const SceneTransform* matrix = &body->local;
    ColHolder* box = body->attach;
    Vec3 lo(box->box.a);
    Vec3 hi(box->box.b);
    lo.x -= 1.0f;
    // fakematch: 2026-12-22 (iteration 309): `lo.y -= 1.5f;` with redundant parentheses. They leave one x87 copy entry in the scheduling
    // window, so that it ends at the fld before `ay[1] *=` as in the original (comment above). Previous line: commit ce65cf7e.
    lo.y = (lo.y - 1.5f);
    lo.z -= 1.0f;
    hi.x += 1.0f;
    hi.y += 1.0f;
    hi.z += 1.0f;
#if 0 // 2026-12-20 (iteration 282): rows 0 / 1 / 2 through SceneTransform::Row. Old lines (f3876b9):
    Vec3 ax(*(Vec3*)(matrix));
    Vec3 ay(*(Vec3*)(matrix + 4));
    Vec3 az(*(Vec3*)(matrix + 8));
#endif
    Vec3 ax(matrix->Row(0));
    Vec3 ay(matrix->Row(1));
    Vec3 az(matrix->Row(2));
    // 2026-12-22 (iteration 309): mn, mx and h declared together here, the operands of the transform just before it.
    // Previous lines: commit ce65cf7e.
    Vec3 mn, mx, h;
    ax.x *= hi.x - lo.x;
    ax.y *= hi.x - lo.x;
    ax.z *= hi.x - lo.x;
#if 0 // 2026-12-22 (iteration 298): ay / az scaled through Vec3::operator[], mn and mx declared together, mx assigned after the
      // transform (NOTES iteration 298). Old lines (commit 10ee0b4):
    ay.x *= hi.y - lo.y;
    Vec3 mn;
    const float* trans = &body->position.x;
    ay.y *= hi.y - lo.y;
    const float* point = (const float*)&lo;
    float* result = (float*)&mn;
    ay.z *= hi.y - lo.y;
    az.x *= hi.z - lo.z;
    az.y *= hi.z - lo.z;
    az.z *= hi.z - lo.z;
    {
        M2_TRANSFORM_ADD();
    }
    Vec3 mx(mn);
#endif
    ay[0] *= hi.y - lo.y;
    ay[1] *= hi.y - lo.y;
    ay[2] *= hi.y - lo.y;
    az[0] *= hi.z - lo.z;
    az[1] *= hi.z - lo.z;
    az[2] *= hi.z - lo.z;
    const float* trans = &body->position.x;
    const float* point = (const float*)&lo;
    float* result = (float*)&mn;
    {
        M2_TRANSFORM_ADD();
    }
    mx = mn;
    Extend(ax, mn, mx);
    Extend(ay, mn, mx);
    Extend(az, mn, mx);
    h.x = mx.x - mn.x;
    h.y = mx.y - mn.y;
    h.z = mx.z - mn.z;
    h.x *= 0.5f;
    h.y *= 0.5f;
    h.z *= 0.5f;
    double r = sqrt(h.z * h.z + h.y * h.y + h.x * h.x);
#if 0 // 2026-12-22 (iteration 298): the centre through Vec3::operator+= / operator= (same stores). Old lines (commit 10ee0b4):
    h.x += mn.x;
    h.y += mn.y;
    h.z += mn.z;
    SceneSphere sphere;
    sphere.center.x = h.x;
    sphere.center.y = h.y;
    sphere.center.z = h.z;
#endif
    h += mn;
    SceneSphere sphere;
    sphere.center = h;
    sphere.radius = (float)r;
#if 0 // 2026-12-19 (iteration 273): the query and the stage are the Car's own members (Car::vec1464, stageRef.stage; same bytes). Old lines:
    TriCollector* q = &v->query;
    q->limit = 0x11;
    q->hits.erase(q->hits.begin(), q->hits.end());
    v->query.sphere = &sphere;
#endif
    TriCollector* q = &vec1464;
    // 2026-12-22 (iteration 308): the limit after the erase, sphere and box through the query's setters (include/unk_418570.h): 67 -> 24 differing
    // bytes, the whole query tail now equals the original. Previous lines: commit a913c86d.
    q->hits.erase(q->hits.begin(), q->hits.end());
    q->limit = 0x11;
    vec1464.SetSphere(&sphere);
    // 2026-12-22 (iteration 309): the corners are Vec3 members now and assigned here (through SetBox: 911 bytes). Previous line: commit ce65cf7e.
    q->mn = mn;
    q->mx = mx;
#if 0 // 2026-12-19 (iteration 273): Car::stageRef.stage. Old line:
    v->stage->CollectNearPoint(q, (S414Sphere*)&sphere);   // 2026-12-15 (iteration 234): SceneSphere is the query sphere S414Sphere (Contains 0x414370)
#endif
#if 0 // 2026-12-19 (iteration 274): CollectNearPoint takes the SceneSphere (S414Sphere retired). Old line:
    stageRef.stage->CollectNearPoint(q, (S414Sphere*)&sphere);
#endif
    stageRef.stage->CollectNearPoint(q, &sphere);
}

// Tests this car against another: when the bodies are close enough and their boxes overlap, both count a hit.
// original: FUN_00458590
// FUNCTION: RALLYTROPHY 0x458590
// Box locals are typed `M2_Box*` (the +4 comes from passing `box->lo`), and `a` is declared before `b`.
// History: analysis/history/unk_4581f0.md
// 2026-12-19 (iteration 274): the bodies are the Cars' CarBody, the boxes the holders' SceneBounds, the counts Car::stageRef.hits (M2_Car /
// M2_Body / M2_Box retired; previous lines `M2_Car* v = (M2_Car*)this;`, `M2_Body* a = v->body;`, `M2_Body* b = ((M2_Car*)other)->body;`,
// `Vec3 d = *(Vec3*)a->pos;`, `d -= *(Vec3*)b->pos;`, `M2_Box* boxA = a->box;`, `M2_Box* boxB = b->box;`,
// `if (FUN_004ad1d0(boxA->lo, boxB->lo, a->mat[0], b->mat[0], a->pos, b->pos)) {`, `v->hits++;`, `((M2_Car*)other)->hits++;`: commit 893319e).
int Car::CollideWithCar(Car* other)
{
    CarBody* a = body;
    CarBody* b = other->body;
    Vec3 d = a->position;
    d -= b->position;
    float q = d.z * d.z;
    q = d.y * d.y + q;
    q = d.x * d.x + q;
    if (q <= DAT_004e13a0) {
        ColHolder* boxA = a->attach;
        ColHolder* boxB = b->attach;
        if (FUN_004ad1d0(&boxA->box.a.x, &boxB->box.a.x, a->local.m, b->local.m, &a->position.x, &b->position.x)) {
            // 2026-12-19 (iteration 272): CollideWith (previous line `if (a->FUN_0041d7d0(b, 1)) {`: commit 3ac94a9).
            if (a->CollideWith(b, 1)) {
                stageRef.hits++;
                other->stageRef.hits++;
            }
        }
    }
    return 0;
}

// Applies the collisions counted since the last call to the body.
// FUNCTION: RALLYTROPHY 0x458690
// original: FUN_00458690
// 2026-12-19 (iteration 274): Car::stageRef (M2_Car retired; previous lines `M2_Car* v = (M2_Car*)this;`, `if (v->hits > 0) {`,
// `v->applied = 1;`, `body->ResolveContacts(this, v->stage);`, `v->hits = 0;`: commit 893319e).
void Car::ApplyCarCollisions()
{
    if (stageRef.hits > 0) {
        stageRef.applied = 1;
        CarBody* body = this->body;
        // 2026-12-19 (iteration 272): ResolveContacts (previous line `body->FUN_0041fc60(this, v->stage);`: commit 3ac94a9).
        body->ResolveContacts(this, stageRef.stage);
        body->Integrate();
        stageRef.hits = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4586d0
// SYMBOL: _$E23
typedef void Generated_4586d0();

// FUNCTION: RALLYTROPHY 0x4586f0
// SYMBOL: _$E22
typedef void Generated_4586f0();
