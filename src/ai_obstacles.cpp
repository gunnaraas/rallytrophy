// The AI driver's scan for opponents and its obstacle geometry. Obstacles are the slower cars in front of this driver.
#include "car.h"
#include "race.h"
#include "rallytrophy.h"
#include "game_options.h"
#include <math.h>
#include "x87_xform.h"

float g_aiAvoidSteerLimit = 0.28f; // 0x500e98: avoidSteer limit; + 0.15 novice, + 0.03 intermediate

// Clears the avoidance steering of the last tick and computes it again if the car moves and there are obstacles.
// The named locals and the order of the statements matter for the match.
// FUNCTION: RALLYTROPHY 0x49fee0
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

// Returns the speed of a car along a forward axis, 0 while the car is at rest.
// Reading the body through `body` matters for the match.
// History: analysis/history/ai_obstacles.md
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

// Marks as obstacles the cars that are ahead, closer than 30 m and slower than this one (while unk164 is 1: closer than
// 40 m, at any speed), with their position, direction, velocity and corners. obstacles[i] belongs to opponents[i]. r3
// and v4 (relative places one second on) are computed and never used.
// Which path reads the body and the order of the stores matter for the match.
// FUNCTION: RALLYTROPHY 0x49ffa0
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
        dir *= 1.0f / dir.Length();
        Car* oc = opponents[i]->car;
        CarBody* ownBody = ownCar->body;
        rel = oc->body->position - ownBody->position;
        rel.y = 0;
        Vec3 diff = oc->body->position - ownBody->position;
        diff.y = 0;
        r3 = (oc->body->position + oc->body->vel) - (ownBody->position + ownBody->vel);
        r3.y = 0;
        CarBody* ocb = oc->body;
        // fakematch: 2026-12-23: the position is read through oc->body, the velocity through ocb (the same body).
        // History: analysis/history/ai_obstacles.md
        v4 = (oc->body->position + ocb->vel) - ownBody->position;
        v4.y = 0;
        // one expression for the match
        float along = diff.x * forward.x + diff.y * forward.y + diff.z * forward.z;
        Vec3 otherFwd;
        // stored x, z, y for the match
        otherFwd.x = ocb->local.m[8];
        otherFwd.z = ocb->local.m[10];
        otherFwd.y = ocb->local.m[9];
        float ownSpeed = ForwardSpeed(ownFwd, ownCar->body);
        forwardSpeed = ownSpeed;
        float otherSpeed = ForwardSpeed(otherFwd, oc->body);
        if (along > 0.0f && (rel.Length() < 30.0f || (rel.Length() < 40.0f && unk164 == 1))) {
            if (ownSpeed > otherSpeed || unk164 == 1) {
                // fakematch: the local `body` beside ocb.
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

// Multiplies all three components of v by k, also a zeroed y.
// History: analysis/history/ai_obstacles.md
static inline void ScaleVec(Vec3& v, float k)
{
    // fakematch: 2026-12-24: the parentheses keep a separate x87 copy of each component.
    // History: analysis/history/ai_obstacles.md
    v.x = (v.x) * k;
    v.y = (v.y) * k;
    v.z = (v.z) * k;
}

// Computes avoidSteer: for one side, then the other, adds up ObstacleSideDeviation of the obstacles in the way, each
// once, and turns the direction to the path point by the sum. Takes the second side if its direction has the smaller
// sum of cosines with the velocity and the path direction, else the first. side: 1 in the way, 2 left, 3 right.
// Bugs of the original: `toPathPoint * rot` uses the address of the matrix, not its contents, so the turned direction
// is meaningless; dotV1, dotA1, dotV2 and dotA2 can stay unset.
// The scopes of the locals matter for the match.
// FUNCTION: RALLYTROPHY 0x4a0420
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

    // Unit vectors of the velocity (vel) and of the direction to the path point (pathDir).
    Vec3 vel;
    vel.x = car->body->vel.x;
    vel.y = 0.0f;
    vel.z = car->body->vel.z;
    float len = (float)sqrt(vel.z * vel.z + vel.x * vel.x);
    ScaleVec(vel, 1.0f / len); // y is 0 but scaled with the rest
    Vec3 pathDir(toPathPoint);
    float q = pathDir.x * pathDir.x;
    q = pathDir.z * pathDir.z + q;
    q = pathDir.y * pathDir.y + q;
    float len2 = (float)sqrt(q);
    ScaleVec(pathDir, 1.0f / len2);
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
                // Separate statements for the sums matter for the match.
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
                dotA1 = n.x * pathDir.x;
                dotA1 += nz * pathDir.z;
                dotA1 += n.y * pathDir.y;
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
                // Separate statements for the sums matter for the match.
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
                dotA2 = n.x * pathDir.x;
                dotA2 += nz * pathDir.z;
                dotA2 += n.y * pathDir.y;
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
    // fakematch: 2026-12-25: a double summed in two statements; `dotV2 + dotA2` gives 2 differing bytes.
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
    float limit = g_aiAvoidSteerLimit;
    if (g_options.difficulty == DIFFICULTY_NOVICE) {
        limit = g_aiAvoidSteerLimit + 0.15f;
    } else if (g_options.difficulty == DIFFICULTY_INTERMEDIATE) {
        limit = g_aiAvoidSteerLimit + 0.03f;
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


// Returns the distance (m) to an obstacle that is in the way of the car's velocity, -1 if all its corners pass more
// than 1.2 m to one side. `unused` is not read.
// Scaling all three components of `lat` matters for the match.
// FUNCTION: RALLYTROPHY 0x4a0e60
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

// Returns 1 - cos of the angle between `dir` and the line from a front corner of this car to the outermost corner of
// the obstacle on one side. side: 1 = own corner at max x and the obstacle's corner least far along perp, 0 = min x and
// the farthest one.
// The uninitialized `idx` and the way the car is read matter for the match.
// FUNCTION: RALLYTROPHY 0x4a1050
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
        CarBody* body = player->GetCar()->body;
        X87XformInPlace(&c.x, body->local.m);
        c += player->GetCar()->body->position;
    } else {
        c.x = own->ownBounds.min.x;
        c.z = own->ownBounds.max.z;
        c.y = own->ownBounds.min.y;
        CarBody* body = player->GetCar()->body;
        X87XformInPlace(&c.x, body->local.m);
        c += player->GetCar()->body->position;
    }
    float best = side ? 1000.0f : -1000.0f;
    int idx; // bug of the original: read uninitialized if no corner beats `best`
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
    // a float for the match
    float ls = f.Length();
    float inv2 = (float)(1.0f / ls);
    float x = f.x, y = f.y, z = f.z;
    f.x = inv2 * x;
    f.y = inv2 * y;
    f.z = inv2 * z;
    float ez = e.z, ey = e.y;
    return (float)(1.0f - (ez * f.z + ey * f.y + e.x * f.x));
}

// Computes the eight corners of the obstacle's car in world space.
// The form of the two loops matters for the match.
// FUNCTION: RALLYTROPHY 0x4a1390
// History: analysis/history/ai_obstacles.md
void AIDriver::BuildObstacleCorners(Obstacle* ob, CarBody* src)
{
    // The corners of the body's local bounding box.
    int n = 0;
    for (int ix = 0; ix < 2; ix++)
        for (int iy = 0; iy < 2; iy++)
            for (int iz = 0; iz < 2; iz++) {
                if (!ix) ob->corners[n].x = src->ownBounds.min.x; else ob->corners[n].x = src->ownBounds.max.x;
                if (!iy) ob->corners[n].y = src->ownBounds.min.y; else ob->corners[n].y = src->ownBounds.max.y;
                if (!iz) ob->corners[n].z = src->ownBounds.min.z; else ob->corners[n].z = src->ownBounds.max.z;
                n++;
            }
    // Into world space: rotate by the body matrix, then add the position.
    for (int i = 0; i < 8; i++) {
        Vec3* p = &ob->corners[i];
        X87XformInPlace(&p->x, src->local.m);
        // fakematch: 2026-12-25: the pointer is read once; `*p += src->position` gives 4 differing bytes.
        // History: analysis/history/ai_obstacles.md
        Vec3* pos = &src->position;
        *p += *pos;
    }
}

// FUNCTION: RALLYTROPHY 0x4a14b0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4a14d0
// SYMBOL: _$E22
