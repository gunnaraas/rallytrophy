// CarSnapshot (0x46bb90-0x46c28f, stub 0x46c290). Map: analysis/range-46a8a0.md section 3.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_46bb90.h"
#include <stddef.h>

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
    lamps[0] = 0;
    lamps[1] = 0;
    lamps[2] = 0;
    lamps[3] = 0;
    trunkLoose = 0;
    hoodLoose = 0;
    for (i = 0; i < 3; i++) {
        lightsA[i] = 0;
        lightsB[i] = 0;
    }
    for (i = 0; i < 2; i++) {
        lights2A[i] = 0;
        lights2B[i] = 0;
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
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
CarSnapshot* Car::SaveSnapshot(int slot)
{
    CarSnapshot* s = &snapshot[slot];
    int i;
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
    s->lamps[0] = lamp0.state;
    s->lamps[1] = lamp1.state;
    s->lamps[2] = lamp2.state;
    s->lamps[3] = lamp3.state;
    s->trunkLoose = trunkLoose != 0;
    s->hoodLoose = hoodLoose != 0;
    for (i = 0; i < 3; i++) {
        if (lightFrontLeft[i].light)
            s->lightsA[i] = lightFrontLeft[i].broken;
        if (lightFrontRight[i].light)
            s->lightsB[i] = lightFrontRight[i].broken;
    }
    for (i = 0; i < 2; i++) {
        if (lightBrake[i].light)
            s->lights2A[i] = lightBrake[i].broken;
        if (lightReverse[i].light)
            s->lights2B[i] = lightReverse[i].broken;
    }
    // 2026-12-15 (iteration 237): the mesh is the MeshNode of MeshList::At (MeshModel::Save); the view lines were
    // `SnapMesh* mesh = body->meshes.At(0);` and `mesh->Save((void**)&s->buffer[k], &s->size[k]);`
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
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::RestoreSnapshot(int slot)
{
    int i;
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
    BYTE l0 = s->lamps[0], l1 = s->lamps[1], l2 = s->lamps[2], l3 = s->lamps[3];
    lamp3.state = l3;
    lamp0.state = l0;
    lamp1.state = l1;
    lamp2.state = l2;
    if (lamp0.target) {
        if (l0)
            *lamp0.target = lamp0.on;
        else
            *lamp0.target = lamp0.off;
    }
    if (windowsMaterial)
    {
        if (l0)
            windowsMaterial->effect = 0x11;
        else
            windowsMaterial->effect = 0;
    }
    if (lamp1.target) {
        if (l1)
            *lamp1.target = lamp1.on;
        else
            *lamp1.target = lamp1.off;
    }
    if (lamp2.target) {
        if (l2)
            *lamp2.target = lamp2.on;
        else
            *lamp2.target = lamp2.off;
    }
    if (lamp3.target) {
        if (l3)
            *lamp3.target = lamp3.on;
        else
            *lamp3.target = lamp3.off;
    }
    trunkLoose = s->trunkLoose;
    hoodLoose = s->hoodLoose;
    for (i = 0; i < 3; i++) {
        if (lightFrontLeft[i].light) {
            BYTE st = s->lightsA[i];
            lightFrontLeft[i].broken = st;
            if (lightFrontLeft[i].target)
                if (st)
                    *lightFrontLeft[i].target = lightFrontLeft[i].on;
                else
                    *lightFrontLeft[i].target = lightFrontLeft[i].off;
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
            BYTE st = s->lightsB[i];
            lightFrontRight[i].broken = st;
            if (lightFrontRight[i].target)
                if (st)
                    *lightFrontRight[i].target = lightFrontRight[i].on;
                else
                    *lightFrontRight[i].target = lightFrontRight[i].off;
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
            BYTE st = s->lights2A[i];
            lightBrake[i].broken = st;
            if (lightBrake[i].target)
                if (st)
                    *lightBrake[i].target = lightBrake[i].on;
                else
                    *lightBrake[i].target = lightBrake[i].off;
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
            BYTE st = s->lights2B[i];
            lightReverse[i].broken = st;
            if (lightReverse[i].target) {
                if (st) {
                    *lightReverse[i].target = lightReverse[i].on;
                    lightReverse[i].light->Detach();
                } else {
                    *lightReverse[i].target = lightReverse[i].off;
                    lightReverse[i].light->AttachTo(body);
                }
            }
        }
    }
    // 2026-12-15 (iteration 237): MeshModel::Load 0x4b9a60 on the MeshNode (was `SnapMesh* mesh` and `mesh->Restore(...)`)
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
    ApplyWheel(0);
    ApplyWheel(1);
    ApplyWheel(2);
    ApplyWheel(3);
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x46c290
// SYMBOL: _$E23
typedef void Generated_46c290();

// FUNCTION: RALLYTROPHY 0x46c2b0
// SYMBOL: _$E22
typedef void Generated_46c2b0();
