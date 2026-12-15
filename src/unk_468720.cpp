// Car race state (0x468720-0x468c3f, stub 0x468c10): stuck detection, respawn, checkpoint and lap
// tracking, tyre-track switch. Map: analysis/range-4666a0.md section 3.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_4741a0.h"
#include "unk_468720.h"
#include <math.h>

// FUNCTION: RALLYTROPHY 0x468720
void Car::DetectStuck(float dt)
{
    RaceCar* v = (RaceCar*)this;
    int touching = 0;
    int lt5 = 0;
    int lt15 = 0;
    int ground = 0;
    int soft = 0;
    for (int i = 0; i < 4; i++) {
        if (v->wheels[i].active) {
            touching++;
            int s = v->wheelSurface[i];
            if (s < 5)
                lt5++;
            if (s < 15)
                lt15++;
            int c = ((CarSub*)v->stage)->surface[s];
            if (c) {
                ground++;
                if (c > 1)
                    soft++;
            }
        }
    }
    if (ground > 0) {
        v->stuckState = 4;
    } else if (touching == 0 && v->airborne == 0) {
        v->stuckState = 1;
    } else {
        Vec3* vel = &v->body->velocity;
        if (vel->x * vel->x + vel->y * vel->y + vel->z * vel->z < 1.0f) {
            if (v->airborne && lt15 < 4) {
                v->stuckState = 2;
            } else if (lt5 < 4) {
                v->stuckState = 3;
            } else {
                goto check;
            }
        } else {
            v->stuckState = 0;
            v->stuckTime = 0;
            return;
        }
    }
    v->stuckTime = dt + v->stuckTime;
check:
    int st = v->stuckState;
    if ((st == 1 && v->stuckTime > DAT_00501518) || (st == 2 && v->stuckTime > DAT_0050151c)
        || (st == 3 && v->stuckTime > DAT_00501520)
        || (st == 4 && (v->stuckTime > DAT_00501524 || (soft && v->stuckTime > DAT_00501528))))
        DAT_00501450->Slot13((Player*)v->player);
}

// FUNCTION: RALLYTROPHY 0x4688f0
void Car::RespawnAtCheckpoint(int mode)
{
    RaceCar* v = (RaceCar*)this;
    Checkpoint* cp;
    if (mode < 0) {
        int index = v->checkpoint - mode;
        if (index < 0)
            index = 0;
        cp = ((Stage*)v->stage)->GetCheckpoint(index);
        if (!cp)
            cp = ((Stage*)v->stage)->NearestCheckpoint(&v->body->position, mode);
    } else {
        cp = ((Stage*)v->stage)->GetCheckpoint(v->checkpoint);
        if (!cp)
            cp = ((Stage*)v->stage)->NearestCheckpoint(&v->body->position, mode);
    }
    PlaceAt((StartPosition*)&cp->position, cp);
    if (v->view)
        v->view->PlaceCamera();
    v->respawnCount++;
}

// FUNCTION: RALLYTROPHY 0x468980
void Car::RespawnAtIndex(int lap)
{
    RaceCar* v = (RaceCar*)this;
    Checkpoint* cp = ((Stage*)v->stage)->GetCheckpoint(lap);
    PlaceAt((StartPosition*)&cp->position, cp);
}

// FUNCTION: RALLYTROPHY 0x4689b0
void Car::UpdateCheckpoints(int ms)
{
    RaceCar* v = (RaceCar*)this;
    int sections = v->stage->sections;
    int total = DAT_00501468 * sections;
    int passed = v->passed;
    if (passed < total) {
        RaceCheckpoint* cp = &v->stage->checkpoints[passed % sections];
        Vec3 d = v->body->position;
        d -= cp->centre;
        if (d.X() * d.X() + d.Y() * d.Y() + d.Z() * d.Z() <= cp->radiusSq) {
            Vec3 r = v->body->position;
            r -= cp->origin;
            float a = r.x * cp->normalA.x + r.y * cp->normalA.y + r.z * cp->normalA.z;
            if (a >= 0 && a <= cp->length) {
                float b = d.x * cp->normalB.x + d.y * cp->normalB.y + d.z * cp->normalB.z;
                if (b >= 0 && b <= 5.0f) {
                    v->passed++;
                    if (v->player) {
                        float speed = (float)sqrt(v->speedSq) * 3.6f;
                        float oldMax = v->player->maxSpeed;
                        if (speed > oldMax)
                            v->player->maxSpeed = speed;
                        int t = ms + v->raceTime;
                        t -= t % 10;
                        if (v->passed > v->player->last) {
                            if (v->passed % sections == 0) {
                                int n = v->player->sections;
                                int e = t;
                                if (n > 0)
                                    e = t - v->player->times[n * sections];
                                v->player->sectionTimes[n] = e;
                                v->player->sections++;
                            }
                            v->player->times[v->passed] = t;
                            v->player->last = v->passed;
                        }
                        if (v->passed >= total) {
                            int n = v->stage->stageCount;
                            v->player->finished = 1;
                            v->player->stageTimes[n] = t;
                            v->player->stagesDone = n;
                        }
                    }
                }
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x468bd0
void Car::EnableTyreTracks()
{
    RaceCar* v = (RaceCar*)this;
    v->tracks = 1;
    SkidMarks* trail = v->trails();
    for (int i = 0; i < 4; i++) {
        trail->Expire();
        trail++;
    }
}

// FUNCTION: RALLYTROPHY 0x468c00
void Car::DisableTyreTracks()
{
    RaceCar* v = (RaceCar*)this;
    v->tracks = 0;
    v->contactCount = 0;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x468c10
// SYMBOL: _$E23
typedef void Generated_468c10();

// FUNCTION: RALLYTROPHY 0x468c30
// SYMBOL: _$E22
typedef void Generated_468c30();
