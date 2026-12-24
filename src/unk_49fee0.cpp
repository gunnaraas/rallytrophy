// AI driver, part 2 (0x49fee0-0x4a14af): opponent scan and obstacle geometry.
// Obstacles are the other cars in front of this driver; see analysis/range-49b630.md section 4.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "scene_object.h"
#include "game_options.h"
#include <math.h>

float g_aiAvoidDistance = 0.28f;  // 0x500e98: base avoidance distance
extern const float g_floatOne;  // 0x4e1348
extern "C" void* dat_004de1d8;
// 2026-12-24 (iteration 342): the fun_00... declarations (and their linker aliases) that nothing used are gone. Previous lines: commit 1c250117.
// 2026-12-04 (rung 10): EXACT. Two plain-code levers, no steering: (1) the corner loop as float if/else stores
// through the indexed `ob->corners[n].x` (no Pod ints, no corner pointer): VC6 copies the floats with mov and builds
// the original's .y-based induction pointer ((3n + 0x18) * 4) itself; (2) the transform loop as a plain
// `for (i = 0; i < 8; i++)` with `Vec3* pos = &src->position;` read after the transform (VC6 makes the ebx=8
// down-counter; the pos local gives the original's fld p / fadd pos operand order, += vs written-out adds no effect).

// 2026-12-15 (iteration 231): RotMatrix retired: 0x4b5760 is RawMatrix::FromAxisAngle (include/unk_46c2c0.h; RawMatrix derives from SceneTransform, so `unkd4 * rot` is Vec3::operator*(const SceneTransform&) without a cast). Old text:
#if 0
// A rotation about an axis (0x4b5760); applied to a Vec3 by Vec3::operator* (0x4b5850).
struct RotMatrix {
    RotMatrix() {}
    void Set(const Vec3* axis, float angle); // 0x4b5760
    ~RotMatrix() {}
    float m[16];
};
#endif
// 2026-12-15 (iteration 230): MulPod / MulThis retired: 0x4b5850 is the real Vec3::operator*(const SceneTransform&); FUN_004a0420 writes
// `dir = (const Vec3&)unkd4 * (const SceneTransform&)rot;` (exact, EH map identical). Old text:
#if 0
// Result of the out-of-line 0x4b5850 Vec3 * RotMatrix (plain struct: no unwind state) and its thiscall view.
struct MulPod { float x, y, z; };
struct MulThis { MulPod* Mul(MulPod* out, const RotMatrix* m) const; };
#endif


// FUNCTION: RALLYTROPHY 0x49fee0
// Flattened velocity is a copy-constructed Vec3 with y cleared afterwards (`Vec3 v(*(Vec3*)&body->vx); v.y = 0;`),
// tested via v.Length(). Keep `Car* car` / `AiBody* body` as two named locals and `unk110 = 0` before the copy.
// 2026-12-15 (iteration 243): `body` is the real CarBody (Car::body, no cast) and the copy reads body->vel (Vec3 at 0x1cc); still exact.
// History: analysis/history/unk_49fee0.md
void AIDriver::CheckObstacles()
{
    lastAvoidSteer = avoidSteer;
    Car* car = player->car;
    CarBody* body = car->body;
    avoidSteer = 0;
    Vec3 v(body->vel);
    v.y = 0;
    if (v.Length() > 0.0f) {
        ScanObstacles();
        if (obstacleCount)
            AvoidObstacles();
        else
            unk164 = 0;
    }
}

// A copy of a vector with y cleared (an inline helper in the original).
static inline Vec3 Flat(const Vec3& v)
{
    return Vec3(v.x, 0, v.z);
}

// Plain result of the out-of-line 0x414330 subtraction (no destructor, so no unwind state) and a thiscall view of it.
// 2026-12-15 (iteration 230): SubPod / SubThis retired: 0x414330 is the real Vec3::operator-. FUN_004a0420 writes
// `Vec3 rs = (const Vec3&)obstacles[i].unk0 - car->body->position;` (a named loop-local Vec3, no call while it is alive: exact, ehcheck
// identical), so the plain result struct was never needed there; ScanObstacles already used the Vec3 operators. Old text:
#if 0
// SubPod rs; // loop-local: shares its frame slot with the `up` axes below (old FUN_004a0420 line, 2026-12-15 iteration 230)
struct SubPod { float x, y, z; };
struct SubThis { SubPod* Sub(SubPod* out, const SubThis* o) const; }; // 0x414330, returns out
#endif

// A Vec3 with a field-wise assignment (the original's Vec3 assignment: VC6 drops a dead component copy).
struct AVec3 : Vec3 {
    AVec3& operator=(const Vec3& o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
};

// Scales v to unit length (an inline helper in the original: the inverse is formed once, then x, y, z).
static inline void Normalize(Vec3& v)
{
    float inv = 1.0f / v.Length();
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}

// ScenePoint view of a Vec3 (the decomp keeps two vector classes the original probably had as one).
static inline const ScenePoint& SP(const Vec3& v) { return v; }

// The speed of a car along a forward axis, 0 while the car is at rest (both speed tests of ScanObstacles).
// 2026-12-19 (iteration 277): reads the body through the car (`car->body->vel`), not through ScanObstacles' ownBody / ocb
// locals: with the locals, VC6 shares the address &ownBody->vel between r3's operator+ argument and the dot product
// (`lea ecx,[ebp+0x1cc]` ... `fmul [ecx]`, 2 bytes) and rotates the call-argument registers after the `diff` call; the
// original has neither (518 -> 197 differing).
// 2026-12-23 (iteration 333): takes the CarBody; the callers pass `ownCar->body` / `oc->body`, not the locals ownBody / ocb, for the reason above.
// Previous lines: commit 4063a3db.
static inline float ForwardSpeed(const Vec3& fwd, const CarBody* body)
{
    float s = 0;
    if (body->vel.x * body->vel.x + body->vel.y * body->vel.y + body->vel.z * body->vel.z > 0.0f) {
        s = fwd.y * body->vel.y;
        s = fwd.z * body->vel.z + s;
        s = fwd.x * body->vel.x + s;
    }
    return s;
}

// FUNCTION: RALLYTROPHY 0x49ffa0
// Collects the cars ahead of the driver that it would run into as obstacles, with their position, direction, velocity and corners.
// 2026-12-23 (iteration 333): EXACT (1142 of 1149 bytes / 183 before). The registers after the `diff` call, unk568's register and the exits came
// from which reads share `&body->vel` (condition of iteration 328), found with one grid of 288 forms over the paths oc->body / ocb / a local
// body: r3 through oc->body, v4's velocity through ocb, ForwardSpeed(CarBody*), a `body` local in the success arm. On top of it, by trying:
// otherFwd stored x, z, y as ownFwd; the success arm all through obstacles[i] (no `ob`) with whole-vector assignments of unk0 and unk40.
// The assignment through obstacles[i] keeps the dead copy of unk0.y (the 7 bytes) and the cursor at +8.
// History: analysis/history/unk_49fee0.md
void AIDriver::ScanObstacles()
{
    ScenePoint rel;
    ScenePoint r3;
    ScenePoint v4;
    obstacleCount = 0;
    Car* ownCar = player->car;
    CarBody* own = ownCar->body;
    Vec3 ownVel(own->vel);
    ownVel.y = 0;
    Vec3 ownFwd;
    ownFwd.x = own->local.m[8];
    ownFwd.z = own->local.m[10];
    ownFwd.y = own->local.m[9];
    obstacleAhead = 0;
    for (unsigned i = 0; i < listeners.size(); i++) {
        // 2026-12-21 (iteration 284): forward is a Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3
        // dir(*(Vec3*)&forward);`.
        Vec3 dir(forward);
        Normalize(dir);
        Car* oc = listeners[i]->car;
        CarBody* ownBody = ownCar->body;
        rel = oc->body->position - ownBody->position;
        rel.y = 0;
        ScenePoint diff = oc->body->position - ownBody->position;
        diff.y = 0;
        r3 = (oc->body->position + oc->body->vel) - (ownBody->position + ownBody->vel);
        r3.y = 0;
        CarBody* ocb = oc->body;
        // 2026-12-23 (iteration 333): fakematch: the position through oc->body, the velocity through ocb (the same body): with one path for both,
        // `this` and ocb exchange registers or the argument registers turn. Previous line: commit 4063a3db.
        v4 = (oc->body->position + ocb->vel) - ownBody->position;
        v4.y = 0;
        // 2026-12-23 (iteration 320): one expression (the original stores r3's / v4's zero y before the last faddp; 191 -> 183,
        // x87check 0 differing). Previous lines: commit ec81b350.
        float along = diff.x * forward.x + diff.y * forward.y + diff.z * forward.z;
        Vec3 otherFwd;
        // 2026-12-19 (iteration 277): stored z, y, x (was x, y, z at commit f85f30c): the original's loads x, z, y and registers (197 -> 193)
        // 2026-12-23 (iteration 333): stored x, z, y, as ownFwd above. Previous lines: commit 4063a3db.
        otherFwd.x = ocb->local.m[8];
        otherFwd.z = ocb->local.m[10];
        otherFwd.y = ocb->local.m[9];
#if 0 // 2026-12-19 (iteration 277): the speed tests are ForwardSpeed() calls (the helper above this function). Old text (commit f85f30c):
        float ownSpeed = 0;
        if (ownBody->vel.x * ownBody->vel.x + ownBody->vel.y * ownBody->vel.y + ownBody->vel.z * ownBody->vel.z > 0.0f) {
            ownSpeed = ownFwd.y * ownBody->vel.y;
            ownSpeed = ownFwd.z * ownBody->vel.z + ownSpeed;
            ownSpeed = ownFwd.x * ownBody->vel.x + ownSpeed;
        }
#endif
        float ownSpeed = ForwardSpeed(ownFwd, ownCar->body);
        forwardSpeed = ownSpeed;
#if 0 // 2026-12-19 (iteration 277): ForwardSpeed() call. Old text (commit f85f30c):
        float otherSpeed = 0;
        if (ocb->vel.x * ocb->vel.x + ocb->vel.y * ocb->vel.y + ocb->vel.z * ocb->vel.z > 0.0f) {
            otherSpeed = otherFwd.y * ocb->vel.y;
            otherSpeed = otherFwd.z * ocb->vel.z + otherSpeed;
            otherSpeed = otherFwd.x * ocb->vel.x + otherSpeed;
        }
#endif
        float otherSpeed = ForwardSpeed(otherFwd, oc->body);
#if 0 // 2026-12-18 (iteration 269): the distance is the CSE of two rel.Length() calls (the line after the #endif). Old text:
        float distance;
        if (along > 0.0f && ((distance = rel.Length()) < 30.0f || (distance < 40.0f && unk164 == 1))) {
#endif
        if (along > 0.0f && (rel.Length() < 30.0f || (rel.Length() < 40.0f && unk164 == 1))) {
            if (ownSpeed > otherSpeed || unk164 == 1) {
                // 2026-12-23 (iteration 333): every store through obstacles[i], the vectors as whole assignments. Previous lines: commit 4063a3db.
                // fakematch: the local `body` beside ocb (a register web of its own in this block).
                CarBody* body = oc->body;
                obstacleAhead = 1;
                obstacles[i].valid = 1;
                obstacles[i].position = body->position;
                obstacles[i].position.y = 0;
                obstacles[i].leftDone = 0;
                obstacles[i].rightDone = 0;
                obstacles[i].side = 0;
                BuildObstacleCorners(&obstacles[i], body);
                obstacles[i].forward.x = body->local.m[8];
                obstacles[i].forward.z = body->local.m[10];
                obstacles[i].forward.y = body->local.m[9];
                obstacles[i].velocity = body->vel;
                obstacleCount++;
            } else {
                obstacles[i].valid = 0;
            }
        } else {
            obstacles[i].valid = 0;
        }
    }
}

// v *= k on all three components, including a zeroed y (the original's normalise-all-components form, NOTES.md
// iteration 105: VC6 then keeps the y terms of later dot products). The plain `v.y *= k` spellings (all 27 operand
// forms x 6 orders tried) swap the fld/fmul operand order of three products; reading y and z into locals first
// reproduces it. fakematch: those two locals.
static inline void ScaleVec(Vec3& v, float k)
{
    // fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): the y and z locals are gone; the parentheses keep each component's own x87 copy. Previous lines: commit 4b5812f9.
    v.x = (v.x) * k;
    v.y = (v.y) * k;
    v.z = (v.z) * k;
}

// FUNCTION: RALLYTROPHY 0x4a0420
// `float f` is declared inside each do-loop body (variable scope, not reference counts, decides the slot swap).
// Function-scope RotMatrix (empty dtor, EH state 0) re-initialised by the out-of-line 0x4b5760; `up` is block-local.
// History: analysis/history/unk_49fee0.md
void AIDriver::AvoidObstacles()
{
    float best = 0.0f;
    float leftSum = 0.0f;
    float rightSum = 0.0f;
    RawMatrix rot;
    // 2026-12-15 (iteration 230): `MulPod tmp;` retired with MulPod.
    int found = 0;
    unsigned int i = 0;
    Vec3 dir;
    float dotV1, dotA1, dotV2, dotA2;
    int again;
    float best2;
    Car* car = player->car;

    // Unit vectors of the velocity (vel) and of the lateral axis (axis).
    Vec3 vel;
    vel.x = car->body->vel.x;
    vel.y = 0.0f;
    vel.z = car->body->vel.z;
    float len = (float)sqrt(vel.z * vel.z + vel.x * vel.x);
    ScaleVec(vel, 1.0f / len); // y is 0 but scaled with the rest: VC6 keeps the y terms of the dot products
    Vec3 axis(toPathPoint);
    float q = axis.x * axis.x;
    q = axis.z * axis.z + q;
    q = axis.y * axis.y + q;
    float len2 = (float)sqrt(q);
    ScaleVec(axis, 1.0f / len2);
    for (i = 0; i < listeners.size(); i++) {
        if (obstacles[i].valid) {
            Vec3 t(toPathPoint);
            t.y = 0.0f;
            float r = ObstacleDistance(&obstacles[i], &t);
            if (r != -1.0f) {
                if (best < r) {
                    best = r;
                    scanIndex = i;
                }
                found = 1;
                obstacles[i].side = 1;
            }
        }
    }
    if (!found) {
        unk164 = 0;
        return;
    }

    for (i = 0; i < listeners.size(); i++) {
        if (obstacles[i].valid && obstacles[i].side != 1) {
            Vec3 p;
            Vec3 rs = obstacles[i].position - car->body->position;
            p.z = -toPathPoint.x;
            p.x = toPathPoint.z;
            rs.y = 0.0f;
            p.y = 0.0f;
            float d = rs.z * p.z;
            d += rs.x * p.x;
            if (d < 0.0f) {
                obstacles[i].side = 2;
            } else {
                obstacles[i].side = 3;
            }
        }
    }

    dir.x = toPathPoint.x;
    dir.z = toPathPoint.z;
    dir.y = 0.0f;
    do {
        float f;
        again = 0;
        int idx = scanIndex;
        leftSum += ObstacleSideDistance(&obstacles[idx], &dir, 1);
        obstacles[scanIndex].leftDone = 1;
        if (leftSum == 0.0f) {
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
        } else {
            {
                Vec3 up(0.0f, 1.0f, 0.0f);
                rot.FromAxisAngle(up, -leftSum);
            }
            dir = toPathPoint * rot; // 0x4b5850
            dir.y = 0.0f;
        }
        best2 = 1000.0f;
        int calls = 0;
        for (i = 0; i < listeners.size(); i++) {
            Obstacle* o = &obstacles[i];
            f = -1.0f;
            if (o->valid && !o->leftDone && (o->side == 2 || o->side == 1)) {
                f = ObstacleDistance(o, &dir);
                calls++;
            }
            if (f >= 0.0f) {
                again = 1;
            } else {
                // Sums as statements: inside one expression VC6 reorders the terms.
                float sq = dir.x * dir.x;
                sq += dir.z * dir.z;
                sq += dir.y * dir.y;
                float inv = 1.0f / (float)sqrt(sq);
                Vec3 n;
                n.x = inv * dir.x;
                n.y = inv * dir.y;
                float nz = inv * dir.z;
                dotV1 = n.x * vel.x;
                dotV1 += n.y * vel.y;
                dotV1 += nz * vel.z;
                dotA1 = n.x * axis.x;
                dotA1 += nz * axis.z;
                dotA1 += n.y * axis.y;
            }
            if (best2 <= f && !listeners[scanIndex]->local) {
                continue;
            }
            if (f == -1.0f) {
                continue;
            }
            if (!listeners[scanIndex]->local) {
                scanIndex = i;
                best2 = f;
            } else {
                best2 = 0.0f;
                scanIndex = i;
            }
        }
        if (!calls) again = 0;
        if (f > best) {
            best = f;
        }
    } while (again);

    dir.x = toPathPoint.x;
    dir.z = toPathPoint.z;
    dir.y = 0.0f;
    do {
        float f;
        again = 0;
        rightSum += ObstacleSideDistance(&obstacles[scanIndex], &dir, 0);
        obstacles[scanIndex].rightDone = 1;
        if (rightSum == 0.0f) {
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
        } else {
            {
                Vec3 up(0.0f, 1.0f, 0.0f);
                rot.FromAxisAngle(up, rightSum);
            }
            dir = toPathPoint * rot; // 0x4b5850
            dir.y = 0.0f;
        }
        best2 = 1000.0f;
        int calls = 0;
        for (i = 0; i < listeners.size(); i++) {
            Obstacle* o = &obstacles[i];
            f = -1.0f;
            if (o->valid && !o->rightDone && (o->side == 3 || o->side == 1)) {
                f = ObstacleDistance(o, &dir);
                calls++;
            }
            if (f >= 0.0f) {
                again = 1;
            } else {
                // Sums as statements: inside one expression VC6 reorders the terms.
                float sq = dir.x * dir.x;
                sq += dir.z * dir.z;
                sq += dir.y * dir.y;
                float inv = 1.0f / (float)sqrt(sq);
                Vec3 n;
                n.x = inv * dir.x;
                n.y = inv * dir.y;
                float nz = inv * dir.z;
                dotV2 = n.x * vel.x;
                dotV2 += n.y * vel.y;
                dotV2 += nz * vel.z;
                dotA2 = n.x * axis.x;
                dotA2 += nz * axis.z;
                dotA2 += n.y * axis.y;
            }
            if (best2 <= f && !listeners[scanIndex]->local) {
                continue;
            }
            if (f == -1.0f) {
                continue;
            }
            if (!listeners[scanIndex]->local) {
                scanIndex = i;
                best2 = f;
            } else {
                best2 = 0.0f;
                scanIndex = i;
            }
        }
        if (!calls) again = 0;
        if (f > best) {
            best = f;
        }
    } while (again);

    unk564 = dotA2;
    unk56c = dotA1;
    double right = dotV2;
    right += dotA2;
    if (right < dotA1 + dotV1) {
        avoidSteer = dotA2;
        avoidSide = 2;
        if (dotA2 < 0.0f && (!listeners[scanIndex]->local || car->body->vel.Length() < 5.0f)) {
            avoidSteer = 0.0f;
        }
    } else {
        avoidSteer = -dotA1;
        avoidSide = 1;
        if (avoidSteer > 0.0f && (!listeners[scanIndex]->local || car->body->vel.Length() < 5.0f)) {
            avoidSteer = 0.0f;
        }
    }
    float limit = g_aiAvoidDistance;
    if (g_options.difficulty == DIFFICULTY_NOVICE) {
        limit = g_aiAvoidDistance + 0.15f;
    } else if (g_options.difficulty == DIFFICULTY_INTERMEDIATE) {
        limit = g_aiAvoidDistance + 0.03f;
    }
    // 2026-12-18 (iteration 268): FUN_0049f1f0 -> CanOvertake in the two calls below (previous text: commit fcea41e).
    if (limit < avoidSteer) {
        if (!CanOvertake(listeners[scanIndex])) {
            avoidSteer = 0.1f;
        } else if (!listeners[scanIndex]->local) {
            avoidSteer = 0.1f;
        }
    } else if (avoidSteer < -limit) {
        if (!CanOvertake(listeners[scanIndex]) || !listeners[scanIndex]->local) {
            avoidSteer = -0.1f;
        }
    }
    if (car->body->vel.Length() < 1.0f) {
        avoidSteer = 0.0f;
    }
}


// Scales the x/z components of a vector to unit length (inline in the original, 0x4a0e60).
static inline void NormalizeXZ(Vec3* v)
{
    float inv = 1.0f / (float)sqrt(v->z * v->z + v->x * v->x);
    v->x = inv * v->x;
    v->z = inv * v->z;
}

// FUNCTION: RALLYTROPHY 0x4a0e60
// The second parameter is unused (a Vec3* the caller passes). lat is normalised on all three components
// (`lat.x *= inv; lat.y *= inv; lat.z *= inv;`), including the zeroed y: VC6 only folds lat.y * inv to 0 later, so the
// y terms of the dot products below stay (NOTES.md iteration 105, zero-fold). A plain full-vector scale, no steering.
// 2026-12-15 (iteration 243): `own` is the real CarBody (vel.z / vel.x, position): still exact.
// History: analysis/history/unk_49fee0.md
float AIDriver::ObstacleDistance(Obstacle* ob, Vec3* unused)
{
    // 2026-12-22 (iteration 288): box is Vec3 (Vec3Slot is the spline parameter block). Previous line (commit 616d4ef): `Vec3Slot box[4];`.
    Vec3 box[4];
    float hi = -100.0f;
    float lo = 100.0f;
    Car* car = player->car;
    CarBody* own;
    Vec3 lat;
    own = car->body;
    lat.x = own->vel.z;
    lat.y = 0;
    lat.z = -own->vel.x;
    float len = (float)sqrt(lat.z * lat.z + lat.x * lat.x);
    float inv = 1.0f / len;
    lat.x *= inv;
    lat.y *= inv;
    lat.z *= inv;
    for (int i = 0; i < 8; i++) {
        // 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3 t =
        // *(Vec3*)&ob->corners[i] - own->position;`.
        Vec3 t = ob->corners[i] - own->position;
        float d = t.y * lat.y;
        d = t.z * lat.z + d;
        d = t.x * lat.x + d;
        if (d > hi) {
            hi = d;
        }
        if (d < lo) {
            lo = d;
        }
    }
    unk90 = 1.0f;
    if ((hi > 1.2f && lo > 1.2f) || (hi < -1.2f && lo < -1.2f)) {
        return -1.0f;
    }
    Vec3 d = ob->position - own->position;
    d.y = 0;
    return (float)sqrt(d.x * d.x + d.z * d.z);
}

// Transforms *point in place by the 4x4 matrix (row vectors, translation in row 3); the same
// hand-written x87 block as the sound module's TRANSFORM_POINT, storing back into the point.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define TRANSFORM_IN_PLACE() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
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
    __asm fstp dword ptr [ecx] \
    __asm fstp dword ptr [ecx+8] \
    __asm fstp dword ptr [ecx+4]


// FUNCTION: RALLYTROPHY 0x4a1050
// `int idx;` is UNINITIALISED here: VC6 gives it the `side` argument's slot, so no volatile read is needed.
// Matrix chains read through named per-branch locals; the position is re-read after the asm via a second `Car*
// posCar`.
// 2026-12-15 (iteration 243): the bodies are the real CarBody (boundsA.a / .b = the 0xa0 / 0xac box, local.m, position): still exact.
// History: analysis/history/unk_49fee0.md
float AIDriver::ObstacleSideDistance(Obstacle* ob, Vec3* dir, int side)
{
    // 2026-12-22 (iteration 288): box is Vec3 (Vec3Slot is the spline parameter block). Previous line (commit 616d4ef): `Vec3Slot box[4];`.
    Vec3 box[4];
    Car* car = player->car;
    CarBody* own = car->body;
    Vec3 c;
    if (side) {
        c.x = own->boundsA.b.x;
        c.z = own->boundsA.b.z;
        c.y = own->boundsA.a.y;
        Car* xformCar = player->car;
        CarBody* body = xformCar->body;
        const float* matrix = body->local.m;
        Vec3* point = &c;
        TRANSFORM_IN_PLACE();
        Car* posCar = player->car;
        Vec3* pos = &posCar->body->position;
        c.x = c.x + pos->x;
        c.y = c.y + pos->y;
        c.z = c.z + pos->z;
    } else {
        c.x = own->boundsA.a.x;
        c.z = own->boundsA.b.z;
        c.y = own->boundsA.a.y;
        Car* xformCar = player->car;
        CarBody* body = xformCar->body;
        const float* matrix = body->local.m;
        Vec3* point = &c;
        TRANSFORM_IN_PLACE();
        Car* posCar = player->car;
        Vec3* pos = &posCar->body->position;
        c.x = c.x + pos->x;
        c.y = c.y + pos->y;
        c.z = c.z + pos->z;
    }
    float best = side ? 1000.0f : -1000.0f;
    int idx; // original bug: never initialised; read if no corner beats `best` (VC6 loads it from the `side` argument slot)
    Vec3 perp;
    perp.x = forward.z;
    perp.y = 0;
    perp.z = -forward.x;
    for (int i = 0; i < 8; i++) {
        // 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3 t =
        // *(Vec3*)&ob->corners[i] - car->body->position;`.
        Vec3 t = ob->corners[i] - car->body->position;
        float d = t.z * perp.z + t.x * perp.x;
        if (side) {
            if (d < best) {
                best = d;
                idx = i;
            }
        } else {
            if (d > best) {
                idx = i;
                best = d;
            }
        }
    }
    // 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3 e =
    // *(Vec3*)&ob->corners[idx] - c;`.
    Vec3 e = ob->corners[idx] - c;
    float inv = 1.0f / (float)sqrt(e.x * e.x + e.z * e.z + e.y * e.y);
    e.x *= inv;
    e.y *= inv;
    e.z *= inv;
    Vec3 f;
    f.x = dir->x;
    f.y = dir->y;
    f.z = dir->z;
    double ls = sqrt(f.z * f.z + f.y * f.y + f.x * f.x);
    float inv2 = (float)(g_floatOne / ls);
    float x = f.x, y = f.y, z = f.z;
    f.x = inv2 * x;
    f.y = inv2 * y;
    f.z = inv2 * z;
    float ez = e.z, ey = e.y;
    return (float)(1.0f - (ez * f.z + ey * f.y + e.x * f.x));
}

// original: FUN_004a1390
// In-place x87 transform of *point by the body matrix (TRANSFORM_IN_PLACE above); as an inline function its asm
// forces the ebp frame and memory homes of the original.
// 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `inline void XformInPlace(Vec3Slot*
// point, const float* matrix)`.
inline void XformInPlace(Vec3* point, const float* matrix)
{
    TRANSFORM_IN_PLACE();
}

// FUNCTION: RALLYTROPHY 0x4a1390
// 2026-12-15 (iteration 243): takes the real CarBody (boundsA.a = min, boundsA.b = max, local.m, position; was the AiBody view): still exact.
// History: analysis/history/unk_49fee0.md
void AIDriver::BuildObstacleCorners(Obstacle* ob, CarBody* src)
{
    // The eight corners of the body's local bounding box, min/max picked per axis.
    int n = 0;
    for (int ix = 0; ix < 2; ix++)
        for (int iy = 0; iy < 2; iy++)
            for (int iz = 0; iz < 2; iz++) {
                if (!ix) ob->corners[n].x = src->boundsA.a.x; else ob->corners[n].x = src->boundsA.b.x;
                if (!iy) ob->corners[n].y = src->boundsA.a.y; else ob->corners[n].y = src->boundsA.b.y;
                if (!iz) ob->corners[n].z = src->boundsA.a.z; else ob->corners[n].z = src->boundsA.b.z;
                n++;
            }
    // Into world space: rotate by the body matrix (translation = row 3), then add the position.
    for (int i = 0; i < 8; i++) {
        // 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3Slot* p =
        // &ob->corners[i];`.
        Vec3* p = &ob->corners[i];
        XformInPlace(p, src->local.m);
        Vec3* pos = &src->position;
        p->x += pos->x;
        p->y += pos->y;
        p->z += pos->z;
    }
}

// FUNCTION: RALLYTROPHY 0x4a14b0
// SYMBOL: _$E23
typedef void Generated_4a14b0();

// FUNCTION: RALLYTROPHY 0x4a14d0
// SYMBOL: _$E22
typedef void Generated_4a14d0();

// Behind its use: visible before it, VC6 takes the value and orders the division differently.
extern const float g_floatOne = 1.0f;  // 0x4e1348
