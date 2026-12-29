// AI driver, part 2 (0x49fee0-0x4a14af): opponent scan and obstacle geometry.
// Obstacles are the slower cars in front of this driver; see analysis/range-49b630.md section 4.
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "scene_object.h"
#include "game_options.h"
#include <math.h>

float g_aiAvoidDistance = 0.28f;  // 0x500e98: limit of avoidSteer in AvoidObstacles (not a distance), plus 0.15 / 0.03 for novice / intermediate

// FUNCTION: RALLYTROPHY 0x49fee0
// Clears the avoidance steering of the last tick and works it out again if the car moves and there are obstacles.
// Keep `Car* car` / `CarBody* body` as two named locals and `avoidSteer = 0` before the copy of the velocity.
// History: analysis/history/ai_obstacles.md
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

// Scales v to unit length (an inline helper in the original: the inverse is formed once, then x, y, z).
static inline void Normalize(Vec3& v)
{
    float inv = 1.0f / v.Length();
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}


// The speed of a car along a forward axis, 0 while the car is at rest (both speed tests of ScanObstacles).
// Reads the body through the car (`car->body->vel`), not through ScanObstacles' ownBody / ocb locals: with the locals, VC6
// shares the address &ownBody->vel between r3's operator+ argument and the dot product (`lea ecx,[ebp+0x1cc]` ... `fmul [ecx]`,
// 2 bytes) and rotates the call-argument registers after the `diff` call. The
// original has neither (518 -> 197 differing).
// Takes the CarBody; the callers pass `ownCar->body` / `oc->body` for the same reason.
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
// Marks as obstacles the cars that are ahead, closer than 30 m and slower than this one, with their position, direction, velocity
// and corners. obstacles[i] belongs to opponents[i]. r3 and v4 (relative places one second on) are worked out and never used.
// The match rests on which reads share `&body->vel`: r3 through oc->body, v4's velocity through ocb, a `body` local in the success
// arm; also otherFwd stored x, z, y and the success arm through obstacles[i] with whole-vector assignments of position and velocity
// (the assignment keeps the dead copy of position.y, 7 bytes, and the cursor at +8).
// History: analysis/history/ai_obstacles.md
void AIDriver::ScanObstacles()
{
    Vec3 rel;
    Vec3 r3;
    Vec3 v4;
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
    for (unsigned i = 0; i < opponents.size(); i++) {
        Vec3 dir(forward);
        Normalize(dir);
        Car* oc = opponents[i]->car;
        CarBody* ownBody = ownCar->body;
        rel = oc->body->position - ownBody->position;
        rel.y = 0;
        Vec3 diff = oc->body->position - ownBody->position;
        diff.y = 0;
        r3 = (oc->body->position + oc->body->vel) - (ownBody->position + ownBody->vel);
        r3.y = 0;
        CarBody* ocb = oc->body;
        // 2026-12-23 (iteration 333): fakematch: the position through oc->body, the velocity through ocb (the same body): with one path for both,
        // `this` and ocb exchange registers or the argument registers turn.
        v4 = (oc->body->position + ocb->vel) - ownBody->position;
        v4.y = 0;
        // One expression: the original stores r3's / v4's zero y before the last faddp.
        float along = diff.x * forward.x + diff.y * forward.y + diff.z * forward.z;
        Vec3 otherFwd;
        // Stored x, z, y, as ownFwd above.
        otherFwd.x = ocb->local.m[8];
        otherFwd.z = ocb->local.m[10];
        otherFwd.y = ocb->local.m[9];
        float ownSpeed = ForwardSpeed(ownFwd, ownCar->body);
        forwardSpeed = ownSpeed;
        float otherSpeed = ForwardSpeed(otherFwd, oc->body);
        if (along > 0.0f && (rel.Length() < 30.0f || (rel.Length() < 40.0f && unk164 == 1))) {
            if (ownSpeed > otherSpeed || unk164 == 1) {
                // Every store through obstacles[i], the vectors as whole assignments.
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

// v *= k on all three components, including a zeroed y (the original's normalise-all-components form, NOTES-log.md: VC6 then keeps the y
// terms of later dot products).
static inline void ScaleVec(Vec3& v, float k)
{
    // fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): the y and z locals are gone; the parentheses keep each component's own x87 copy.
    // 2026-12-25 (iteration 358): lead: `vel *= 1.0f / vel.Length()`, the same for axis, and in both loops `n = dir; n *= 1.0f / n.Length()` with n.Dot(vel), n.Dot(axis) has the
    // right size and registers; 44 lines are left, all of them the order of the terms y and z in dir's length and in dotV, and vel.z * k.
    v.x = (v.x) * k;
    v.y = (v.y) * k;
    v.z = (v.z) * k;
}

// FUNCTION: RALLYTROPHY 0x4a0420
// Works out avoidSteer: turns the direction to the path point to one side, then to the other, until no obstacle is in the way, and
// takes the side whose direction is closer to the velocity and the path direction. side: 1 in the way, 2 left, 3 right.
// Bugs of the original: `toPathPoint * rot` uses the address of the matrix, not its contents (scene_transform.cpp), so the turned direction
// is meaningless; dotV1, dotA1, dotV2 and dotA2 can stay unset.
// `float f` is declared inside each do-loop body (variable scope, not reference counts, decides the slot swap).
// Function-scope RawMatrix (empty dtor, EH state 0) re-initialised by the out-of-line FromAxisAngle 0x4b5760; `up` is block-local.
// History: analysis/history/ai_obstacles.md
void AIDriver::AvoidObstacles()
{
    float best = 0.0f;
    float leftSum = 0.0f;
    float rightSum = 0.0f;
    RawMatrix rot;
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
    for (i = 0; i < opponents.size(); i++) {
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

    for (i = 0; i < opponents.size(); i++) {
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

    dir = toPathPoint;
    dir.y = 0.0f;
    do {
        float f;
        again = 0;
        int idx = scanIndex;
        leftSum += ObstacleSideDeviation(&obstacles[idx], &dir, 1);
        obstacles[scanIndex].leftDone = 1;
        if (leftSum == 0.0f) {
            dir = Vec3(0.0f, 1.0f, 0.0f);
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
        for (i = 0; i < opponents.size(); i++) {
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
            if (best2 <= f && !opponents[scanIndex]->local) {
                continue;
            }
            if (f == -1.0f) {
                continue;
            }
            if (!opponents[scanIndex]->local) {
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

    dir = toPathPoint;
    dir.y = 0.0f;
    do {
        float f;
        again = 0;
        rightSum += ObstacleSideDeviation(&obstacles[scanIndex], &dir, 0);
        obstacles[scanIndex].rightDone = 1;
        if (rightSum == 0.0f) {
            dir = Vec3(0.0f, 1.0f, 0.0f);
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
        for (i = 0; i < opponents.size(); i++) {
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
            if (best2 <= f && !opponents[scanIndex]->local) {
                continue;
            }
            if (f == -1.0f) {
                continue;
            }
            if (!opponents[scanIndex]->local) {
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
    // fakematch: 2026-12-25 (iteration 361, untagged until now): a double summed in two statements; `dotV2 + dotA2` gives 2 differing bytes.
    double right = dotV2;
    right += dotA2;
    if (right < dotA1 + dotV1) {
        avoidSteer = dotA2;
        avoidSide = 2;
        if (dotA2 < 0.0f && (!opponents[scanIndex]->local || car->body->vel.Length() < 5.0f)) {
            avoidSteer = 0.0f;
        }
    } else {
        avoidSteer = -dotA1;
        avoidSide = 1;
        if (avoidSteer > 0.0f && (!opponents[scanIndex]->local || car->body->vel.Length() < 5.0f)) {
            avoidSteer = 0.0f;
        }
    }
    float limit = g_aiAvoidDistance;
    if (g_options.difficulty == DIFFICULTY_NOVICE) {
        limit = g_aiAvoidDistance + 0.15f;
    } else if (g_options.difficulty == DIFFICULTY_INTERMEDIATE) {
        limit = g_aiAvoidDistance + 0.03f;
    }
    if (limit < avoidSteer) {
        if (!CanOvertake(opponents[scanIndex])) {
            avoidSteer = 0.1f;
        } else if (!opponents[scanIndex]->local) {
            avoidSteer = 0.1f;
        }
    } else if (avoidSteer < -limit) {
        if (!CanOvertake(opponents[scanIndex]) || !opponents[scanIndex]->local) {
            avoidSteer = -0.1f;
        }
    }
    if (car->body->vel.Length() < 1.0f) {
        avoidSteer = 0.0f;
    }
}



// FUNCTION: RALLYTROPHY 0x4a0e60
// Distance (m) to an obstacle that is in the way of the car's velocity, -1 if all its corners pass more than 1.2 m to one side.
// The second parameter is unused (a Vec3* the caller passes). lat is normalised on all three components
// (`lat.x *= inv; lat.y *= inv; lat.z *= inv;`), including the zeroed y: VC6 only folds lat.y * inv to 0 later, so the
// y terms of the dot products below stay (NOTES-log.md, zero-fold). A plain full-vector scale, no steering.
// History: analysis/history/ai_obstacles.md
float AIDriver::ObstacleDistance(Obstacle* ob, Vec3* unused)
{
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
    float len = lat.Length();
    float inv = 1.0f / len;
    lat *= inv;
    for (int i = 0; i < 8; i++) {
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
    return d.Length();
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
// 1 - cos of the angle between `dir` and the line from a front corner of this car to the obstacle's outermost corner on one side.
// side: 1 = own corner at max x and the obstacle's corner least far along perp, 0 = min x and the farthest one.
// `int idx;` is UNINITIALISED here: VC6 gives it the `side` argument's slot, so no volatile read is needed.
// Matrix chains read through named per-branch locals; the position is re-read after the asm via a second `Car* posCar`.
// History: analysis/history/ai_obstacles.md
float AIDriver::ObstacleSideDeviation(Obstacle* ob, Vec3* dir, int side)
{
    Vec3 box[4];
    Car* car = player->car;
    CarBody* own = car->body;
    Vec3 c;
    if (side) {
        c.x = own->ownBounds.max.x;
        c.z = own->ownBounds.max.z;
        c.y = own->ownBounds.min.y;
        Car* xformCar = player->car;
        CarBody* body = xformCar->body;
        const float* matrix = body->local.m;
        Vec3* point = &c;
        TRANSFORM_IN_PLACE();
        Car* posCar = player->car;
        c += posCar->body->position;
    } else {
        c.x = own->ownBounds.min.x;
        c.z = own->ownBounds.max.z;
        c.y = own->ownBounds.min.y;
        Car* xformCar = player->car;
        CarBody* body = xformCar->body;
        const float* matrix = body->local.m;
        Vec3* point = &c;
        TRANSFORM_IN_PLACE();
        Car* posCar = player->car;
        c += posCar->body->position;
    }
    float best = side ? 1000.0f : -1000.0f;
    int idx; // original bug: never initialised; read if no corner beats `best` (VC6 loads it from the `side` argument slot)
    Vec3 perp;
    perp.x = forward.z;
    perp.y = 0;
    perp.z = -forward.x;
    for (int i = 0; i < 8; i++) {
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
    Vec3 e = ob->corners[idx] - c;
    float inv = 1.0f / (float)sqrt(e.x * e.x + e.z * e.z + e.y * e.y);
    e *= inv;
    Vec3 f;
    f.x = dir->x;
    f.y = dir->y;
    f.z = dir->z;
    // The length is a float: then 1.0f is the shared literal 0x4e1348.
    float ls = f.Length();
    float inv2 = (float)(1.0f / ls);
    float x = f.x, y = f.y, z = f.z;
    f.x = inv2 * x;
    f.y = inv2 * y;
    f.z = inv2 * z;
    float ez = e.z, ey = e.y;
    return (float)(1.0f - (ez * f.z + ey * f.y + e.x * f.x));
}

// In-place x87 transform of *point by the body matrix (TRANSFORM_IN_PLACE above); as an inline function its asm
// forces the ebp frame and memory homes of the original.
inline void XformInPlace(Vec3* point, const float* matrix)
{
    TRANSFORM_IN_PLACE();
}

// FUNCTION: RALLYTROPHY 0x4a1390
// The corner loop is float if/else stores through the indexed `ob->corners[n].x` (no corner pointer: VC6 builds the original's
// .y-based induction pointer itself); the transform loop is a plain `for (i = 0; i < 8; i++)` with `Vec3* pos` read after the
// transform (ebx = 8 down-counter, fld p / fadd pos operand order).
// History: analysis/history/ai_obstacles.md
void AIDriver::BuildObstacleCorners(Obstacle* ob, CarBody* src)
{
    // The eight corners of the body's local bounding box, min/max picked per axis.
    int n = 0;
    for (int ix = 0; ix < 2; ix++)
        for (int iy = 0; iy < 2; iy++)
            for (int iz = 0; iz < 2; iz++) {
                if (!ix) ob->corners[n].x = src->ownBounds.min.x; else ob->corners[n].x = src->ownBounds.max.x;
                if (!iy) ob->corners[n].y = src->ownBounds.min.y; else ob->corners[n].y = src->ownBounds.max.y;
                if (!iz) ob->corners[n].z = src->ownBounds.min.z; else ob->corners[n].z = src->ownBounds.max.z;
                n++;
            }
    // Into world space: rotate by the body matrix (translation = row 3), then add the position.
    for (int i = 0; i < 8; i++) {
        Vec3* p = &ob->corners[i];
        XformInPlace(p, src->local.m);
        // fakematch: 2026-12-25 (iteration 363, untagged until now): the pointer is read once; `*p += src->position` gives 4 differing bytes.
        Vec3* pos = &src->position;
        *p += *pos;
    }
}

// FUNCTION: RALLYTROPHY 0x4a14b0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4a14d0
// SYMBOL: _$E22
