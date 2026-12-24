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
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::DetectStuck(float dt)
{
    int touching = 0;
    int lt5 = 0;
    int lt15 = 0;
    int ground = 0;
    int soft = 0;
    for (int i = 0; i < 4; i++) {
        if (wheel[i].active) {
            touching++;
            int s = wheelSurface[i];
            if (s < 5)
                lt5++;
            if (s < 15)
                lt15++;
            int c = ((CarSub*)stageRef.stage)->surface[s];
            if (c) {
                ground++;
                if (c > 1)
                    soft++;
            }
        }
    }
    if (ground > 0) {
        stuckState = 4;
    } else if (touching == 0 && airborne == 0) {
        stuckState = 1;
    } else {
        if (body->vel.SquaredLength() < 1.0f) {
            if (airborne && lt15 < 4) {
                stuckState = 2;
            } else if (lt5 < 4) {
                stuckState = 3;
            } else {
                goto check;
            }
        } else {
            stuckState = 0;
            stuckTime = 0;
            return;
        }
    }
    stuckTime = dt + stuckTime;
check:
    if ((stuckState == 1 && stuckTime > g_resetTimeAir) || (stuckState == 2 && stuckTime > g_resetTimeJam)
        || (stuckState == 3 && stuckTime > g_resetTimeOutOfTrack)
        || (stuckState == 4 && (stuckTime > g_resetTimeIllegal1 || (soft && stuckTime > g_resetTimeIllegal2))))
        g_netRace->RespawnPlayer(player);
}

// FUNCTION: RALLYTROPHY 0x4688f0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::RespawnAtCheckpoint(int mode)
{
    Checkpoint* cp;
    if (mode < 0) {
        int index = checkpoint - mode;
        if (index < 0)
            index = 0;
        cp = stageRef.stage->GetCheckpoint(index);
        if (!cp)
            cp = stageRef.stage->NearestCheckpoint(&body->position, mode);
    } else {
        cp = stageRef.stage->GetCheckpoint(checkpoint);
        if (!cp)
            cp = stageRef.stage->NearestCheckpoint(&body->position, mode);
    }
    PlaceAt(cp->position, cp->Transform());
    if (camera)
        camera->PlaceCamera();
    respawnCount++;
}

// FUNCTION: RALLYTROPHY 0x468980
void Car::RespawnAtIndex(int lap)
{
    Checkpoint* cp = stageRef.stage->GetCheckpoint(lap);
    PlaceAt(cp->position, cp->Transform());
}

// FUNCTION: RALLYTROPHY 0x4689b0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::UpdateCheckpoints(int ms)
{
    int sections = ((RaceStage*)stageRef.stage)->sections;
    int total = g_lapCount * sections;
    int gate = passed;
    if (gate < total) {
        RaceCheckpoint* cp = &((RaceStage*)stageRef.stage)->checkpoints[gate % sections];
        Vec3 d = body->position;
        d -= cp->centre;
        if (d.X() * d.X() + d.Y() * d.Y() + d.Z() * d.Z() <= cp->radiusSq) {
            Vec3 r = body->position;
            r -= cp->origin;
            float a = r.x * cp->normalA.x + r.y * cp->normalA.y + r.z * cp->normalA.z;
            if (a >= 0 && a <= cp->length) {
                float b = d.x * cp->normalB.x + d.y * cp->normalB.y + d.z * cp->normalB.z;
                if (b >= 0 && b <= 5.0f) {
                    passed++;
                    if (player) {
                        float speed = (float)sqrt(speedSq) * 3.6f;
                        float oldMax = player->maxSpeed;
                        if (speed > oldMax)
                            player->maxSpeed = speed;
                        int t = ms + raceTime;
                        t -= t % 10;
                        if (passed > player->splitsPassed) {
                            if (passed % sections == 0) {
                                int n = player->laps;
                                int e = t;
                                if (n > 0)
                                    e = t - player->splitTimes[n * sections];
                                player->splitTimes[91 + n] = e;
                                player->laps++;
                            }
                            player->splitTimes[passed] = t;
                            player->splitsPassed = passed;
                        }
                        if (passed >= total) {
                            int n = ((RaceStage*)stageRef.stage)->stageCount;
                            player->finished = 1;
                            player->results[n - 1] = t;
                            player->resultCount = n;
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
    tracks = 1;
    SkidMarks* trail = skid;
    for (int i = 0; i < 4; i++) {
        trail->Expire();
        trail++;
    }
}

// FUNCTION: RALLYTROPHY 0x468c00
void Car::DisableTyreTracks()
{
    tracks = 0;
    contactCount = 0;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x468c10
// SYMBOL: _$E23
typedef void Generated_468c10();

// FUNCTION: RALLYTROPHY 0x468c30
// SYMBOL: _$E22
typedef void Generated_468c30();
