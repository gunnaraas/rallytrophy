// Car race state (0x468720-0x468c3f, stub 0x468c10): stuck detection, respawn, splits and laps,
// suspending the effects. Map: analysis/range-4666a0.md section 3.
#include "car.h"
#include "stage.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "skid_marks.h"
#include "car_checkpoints.h"
#include <math.h>

// FUNCTION: RALLYTROPHY 0x468720
// Finds out whether the player's car is stuck, dt in seconds, and asks for a respawn when it has been for too long.
// stuckState: 0 = no, 1 = in the air without contact, 2 = lying on its body with a wheel off the surfaces 0..14, 3 = a wheel off the
// surfaces 0..4, 4 = a wheel on a surface with a reset key (at any speed; a value above 1 has a second, shorter limit).
// States 2 and 3 need a speed below 1 m/s. stuckTime runs on when the state changes, so the limit of the new state can apply at once.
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
            int c = stage->reset[s];
            if (c) {
                ground++;
                if (c > 1)
                    soft++;
            }
        }
    }
    if (ground > 0) {
        stuckState = 4;
    } else if (touching == 0 && bodyContact == 0) {
        stuckState = 1;
    } else {
        if (body->vel.SquaredLength() < 1.0f) {
            if (bodyContact && lt15 < 4) {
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
        g_race.netRace->RespawnPlayer(player);
}

// FUNCTION: RALLYTROPHY 0x4688f0
// Puts the car on a reset point: with mode < 0 on the one -mode places after the last one passed, else on the last one passed.
// If the stage has no such point, Stage::NearestResetPoint picks one near the car.
void Car::RespawnAtResetPoint(int mode)
{
    ResetPoint* cp;
    if (mode < 0) {
        int index = resetPoint - mode;
        if (index < 0)
            index = 0;
        cp = stage->GetResetPoint(index);
        if (!cp)
            cp = stage->NearestResetPoint(&body->position, mode);
    } else {
        cp = stage->GetResetPoint(resetPoint);
        if (!cp)
            cp = stage->NearestResetPoint(&body->position, mode);
    }
    PlaceAt(cp->position, cp->Transform());
    if (camera)
        camera->PlaceCamera();
    respawnCount++;
}

// FUNCTION: RALLYTROPHY 0x468980
// Puts the car on the reset point with this number.
void Car::RespawnAtIndex(int index)
{
    ResetPoint* cp = stage->GetResetPoint(index);
    PlaceAt(cp->position, cp->Transform());
}

// FUNCTION: RALLYTROPHY 0x4689b0
// Counts the next split when the car is in its gate, ms = the length of the step: inside the sphere around the gate, between its two posts
// and at most 5 m behind its plane. Notes the split time, at every last split of a lap the lap time, and after the last lap the result.
// Times are in ms, rounded down to 10 ms; maxSpeed is in km/h.
void Car::UpdateSplits(int ms)
{
    int sections = stage->splitsPerLap;
    int total = g_race.lapCount * sections;
    int gate = passed;
    if (gate < total) {
        PlaceRec* cp = &stage->splits[gate % sections];
        Vec3 d = body->position;
        d -= cp->pos;
        if (d.X() * d.X() + d.Y() * d.Y() + d.Z() * d.Z() <= cp->radius2) {
            Vec3 r = body->position;
            r -= cp->start;
            float a = r.x * cp->dir.x + r.y * cp->dir.y + r.z * cp->dir.z;
            if (a >= 0 && a <= cp->length) {
                float b = d.x * cp->side.x + d.y * cp->side.y + d.z * cp->side.z;
                if (b >= 0 && b <= 5.0f) {
                    passed++;
                    if (player) {
                        float speed = (float)sqrt(maxSpeedSq) * 3.6f;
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
                                player->lapTimes[n] = e;
                                player->laps++;
                            }
                            player->splitTimes[passed] = t;
                            player->splitsPassed = passed;
                        }
                        if (passed >= total) {
                            int n = stage->stageNumber;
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
// Stops particles, tyre marks and contacts of the car and ends its tyre marks.
void Car::SuspendEffects()
{
    effectsSuspended = 1;
    SkidMarks* trail = skid;
    for (int i = 0; i < 4; i++) {
        trail->Expire();
        trail++;
    }
}

// FUNCTION: RALLYTROPHY 0x468c00
void Car::ResumeEffects()
{
    effectsSuspended = 0;
    contactCount = 0;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x468c10
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x468c30
// SYMBOL: _$E22
