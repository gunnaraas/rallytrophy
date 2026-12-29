// CarSnapshot (0x46bb90-0x46c28f, stub 0x46c290): the setup, damage and dents of a car, to put them back later.
// Map: analysis/range-46a8a0.md section 3.
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_snapshot.h"
#include <stddef.h>
#include "debug_log.h"

// FUNCTION: RALLYTROPHY 0x46bb90
CarSnapshot::CarSnapshot()
{
    buffer[0] = 0;
    buffer[1] = 0;
    buffer[2] = 0;
    Clear();
}

// FUNCTION: RALLYTROPHY 0x46bbb0
CarSnapshot::~CarSnapshot()
{
    Clear();
}

// FUNCTION: RALLYTROPHY 0x46bbc0
void CarSnapshot::Clear()
{
    int i;
    setup[0] = 2;
    setup[1] = 2;
    setup[2] = 2;
    setup[3] = 2;
    setup[4] = 2;
    damage[0] = 0;
    damage[1] = 0;
    damage[2] = 0;
    for (i = 0; i < 4; i++) {
        wheelDamage[i] = 0;
        steerDamage[i] = 0;
        brakeDamage[i] = 0;
    }
    int* block = (int*)&gearboxDamage;
    for (i = 0; i < 8; i++)
        block[i] = 0;
    windowBroken[0] = 0;
    windowBroken[1] = 0;
    windowBroken[2] = 0;
    windowBroken[3] = 0;
    trunkLoose = 0;
    hoodLoose = 0;
    for (i = 0; i < 3; i++) {
        frontLeftBroken[i] = 0;
        frontRightBroken[i] = 0;
    }
    for (i = 0; i < 2; i++) {
        brakeBroken[i] = 0;
        reverseBroken[i] = 0;
    }
    floatCount[0] = 0;
    floatCount[1] = 0;
    floatCount[2] = 0;
    operator delete(buffer[0]);
    operator delete(buffer[1]);
    operator delete(buffer[2]);
    buffer[0] = 0;
    buffer[1] = 0;
    buffer[2] = 0;
}

// FUNCTION: RALLYTROPHY 0x46bc90
// Stores the state of the car in snapshot `slot` and returns it. The rear lights (lightRear) are not stored.
CarSnapshot* Car::SaveSnapshot(int slot)
{
    CarSnapshot* s = &snapshot[slot];
    int i;
    DEBUG_LOG("make snapshot: %i", slot);
    s->Clear();
    int a = setup[0], b = setup[1], d = setup[2], e = setup[3], f = setup[4];
    s->setup[0] = a;
    s->setup[1] = b;
    s->setup[2] = d;
    s->setup[3] = e;
    s->setup[4] = f;
    s->damage[0] = damageBody;
    s->damage[1] = damageEngine;
    s->damage[2] = damageDriveshaft;
    for (i = 0; i < 4; i++) {
        s->wheelDamage[i] = wheelDamage[i];
        Wheel* w = &wheel[i];
        s->steerDamage[i] = w->SteerDamage();
        s->brakeDamage[i] = w->BrakeDamage();
    }
    s->gearboxDamage = DamageGearbox();
    s->windowBroken[0] = windowFront.broken;
    s->windowBroken[1] = windowBack.broken;
    s->windowBroken[2] = windowLeft.broken;
    s->windowBroken[3] = windowRight.broken;
    s->trunkLoose = trunkLoose != 0;
    s->hoodLoose = hoodLoose != 0;
    for (i = 0; i < 3; i++) {
        if (lightFrontLeft[i].light) {
            s->frontLeftBroken[i] = lightFrontLeft[i].broken;
            DEBUG_LOG("front left[%i]: %i", i, lightFrontLeft[i].broken);
        }
        if (lightFrontRight[i].light) {
            s->frontRightBroken[i] = lightFrontRight[i].broken;
            DEBUG_LOG("front right[%i]: %i", i, lightFrontRight[i].broken);
        }
    }
    for (i = 0; i < 2; i++) {
        if (lightBrake[i].light)
            s->brakeBroken[i] = lightBrake[i].broken;
        if (lightReverse[i].light)
            s->reverseBroken[i] = lightReverse[i].broken;
    }
    MeshNode* mesh = body->meshes.At(0);
    if (mesh)
        mesh->Save(&s->buffer[0], &s->floatCount[0]);
    if (trunkCrash) {
        mesh = trunkCrash->meshes.At(0);
        if (mesh)
            mesh->Save(&s->buffer[1], &s->floatCount[1]);
    }
    if (hoodCrash) {
        mesh = hoodCrash->meshes.At(0);
        if (mesh)
            mesh->Save(&s->buffer[2], &s->floatCount[2]);
    }
    return s;
}

// FUNCTION: RALLYTROPHY 0x46be50
// Gives the car the setup, damage, broken lamps and windows and dents of snapshot `slot`.
void Car::RestoreSnapshot(int slot)
{
    int i;
    DEBUG_LOG("restore snapshot: %i", slot);
    LoadTyreDynamics(snapshot[slot].setup[0]);
    CarSnapshot* s = &snapshot[slot];
    SetGearingPreset(s->setup[1]);
    SetSuspensionPreset(s->setup[2]);
    SetBalancePreset(s->setup[3]);
    SetSteeringPreset(s->setup[4]);
    damageBody = s->damage[0];
    damageEngine = s->damage[1];
    damageDriveshaft = s->damage[2];
    for (i = 0; i < 4; i++) {
        wheelDamage[i] = s->wheelDamage[i];
        Wheel* w = &wheel[i];
        w->steerDamage = s->SteerDamage(i);
        w->brakeDamage = s->BrakeDamage(i);
    }
    damageGearbox = s->gearboxDamage;
    BYTE l0 = s->windowBroken[0], l1 = s->windowBroken[1], l2 = s->windowBroken[2], l3 = s->windowBroken[3];
    windowRight.broken = l3;
    windowFront.broken = l0;
    windowBack.broken = l1;
    windowLeft.broken = l2;
    DEBUG_LOG("win f: %i", s->windowBroken[0]);
    DEBUG_LOG("win b: %i", s->windowBroken[1]);
    if (windowFront.target) {
        if (l0)
            *windowFront.target = windowFront.damaged;
        else
            *windowFront.target = windowFront.intact;
    }
    if (windowsMaterial)
    {
        if (l0)
            windowsMaterial->effect = 0x11;
        else
            windowsMaterial->effect = 0;
    }
    if (windowBack.target) {
        if (l1)
            *windowBack.target = windowBack.damaged;
        else
            *windowBack.target = windowBack.intact;
    }
    if (windowLeft.target) {
        if (l2)
            *windowLeft.target = windowLeft.damaged;
        else
            *windowLeft.target = windowLeft.intact;
    }
    if (windowRight.target) {
        if (l3)
            *windowRight.target = windowRight.damaged;
        else
            *windowRight.target = windowRight.intact;
    }
    trunkLoose = s->trunkLoose;
    hoodLoose = s->hoodLoose;
    for (i = 0; i < 3; i++) {
        if (lightFrontLeft[i].light) {
            BYTE st = s->frontLeftBroken[i];
            lightFrontLeft[i].broken = st;
            if (lightFrontLeft[i].target)
                if (st)
                    *lightFrontLeft[i].target = lightFrontLeft[i].damaged;
                else
                    *lightFrontLeft[i].target = lightFrontLeft[i].intact;
            if (st)
                lightFrontLeft[i].light->Detach();
            else
                lightFrontLeft[i].light->AttachTo(body);
            if (glow[i + 2]) {
                if (st)
                    glow[i + 2]->Detach();
                else
                    glow[i + 2]->AttachTo(body);
            }
        }
        if (lightFrontRight[i].light) {
            BYTE st = s->frontRightBroken[i];
            lightFrontRight[i].broken = st;
            if (lightFrontRight[i].target)
                if (st)
                    *lightFrontRight[i].target = lightFrontRight[i].damaged;
                else
                    *lightFrontRight[i].target = lightFrontRight[i].intact;
            if (st)
                lightFrontRight[i].light->Detach();
            else
                lightFrontRight[i].light->AttachTo(body);
            if (glow[i + 5]) {
                if (st)
                    glow[i + 5]->Detach();
                else
                    glow[i + 5]->AttachTo(body);
            }
        }
    }
    for (i = 0; i < 2; i++) {
        if (lightBrake[i].light) {
            BYTE st = s->brakeBroken[i];
            lightBrake[i].broken = st;
            if (lightBrake[i].target)
                if (st)
                    *lightBrake[i].target = lightBrake[i].damaged;
                else
                    *lightBrake[i].target = lightBrake[i].intact;
            if (st)
                lightBrake[i].light->Detach();
            else
                lightBrake[i].light->AttachTo(body);
            ModelObject* g = i == 0 ? glow[0] : glow[1];
            if (g) {
                if (st)
                    g->Detach();
                else
                    g->AttachTo(body);
            }
        }
        if (lightReverse[i].light) {
            BYTE st = s->reverseBroken[i];
            lightReverse[i].broken = st;
            if (lightReverse[i].target) {
                if (st) {
                    *lightReverse[i].target = lightReverse[i].damaged;
                    lightReverse[i].light->Detach();
                } else {
                    *lightReverse[i].target = lightReverse[i].intact;
                    lightReverse[i].light->AttachTo(body);
                }
            }
        }
    }
    MeshNode* mesh = body->meshes.At(0);
    if (mesh)
        mesh->Load(s->buffer[0], s->floatCount[0]);
    if (trunkCrash) {
        mesh = trunkCrash->meshes.At(0);
        if (mesh)
            mesh->Load(s->buffer[1], s->floatCount[1]);
    }
    if (hoodCrash) {
        mesh = hoodCrash->meshes.At(0);
        if (mesh)
            mesh->Load(s->buffer[2], s->floatCount[2]);
    }
    ApplyWheelDamage(0);
    ApplyWheelDamage(1);
    ApplyWheelDamage(2);
    ApplyWheelDamage(3);
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x46c290
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x46c2b0
// SYMBOL: _$E22
