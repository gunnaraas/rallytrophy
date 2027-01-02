// Car::UpdateLights: breaks and switches the lamps of a car.
#include "car.h"
#include "race.h"
#include "x87_xform.h"

// Breaks the lamps whose place on the body mesh is damaged by more than 0.3, and switches the brake and reversing
// lamps. A broken front or brake lamp loses its glow; a broken brake lamp takes the rear lamp with it. Sets
// noFrontLight when no front lamp is left.
// FUNCTION: RALLYTROPHY 0x45de90
void Car::UpdateLights()
{
    int i;
    int intact;
    Vec3 front;
    Vec3 rear;
    CarBody* body = this->body;
    front.x = front.y = front.z = 0.0f;
    rear.x = rear.y = rear.z = 0.0f;
    front.z = body->ownBounds.max.z;
    rear.z = body->ownBounds.min.z;
    float level;
    intact = 0;
    i = 0;
    level = (body->ownBounds.max.y + body->ownBounds.min.y) * 0.5f;
    rear.y = level;
    front.y = level;
    for (; i < 3; i++) {
        LightRec* rec = &lightFrontLeft[i];
        if (rec->light && !rec->broken) {
            if (!rec->damage || !(*rec->damage > 0.3f)) {
                intact++;
            } else {
                lightBreaks++;
                X87XformT(&lightPos.x, &front.x, body->local.m, &body->position.x);
                rec->broken = 1;
                rec->light->Detach();
                if (glowFrontLeft[i]) {
                    glowFrontLeft[i]->Detach();
                }
                if (i == 0 && rec->target) {
                    *rec->target = rec->damaged;
                }
            }
        }
        rec = &lightFrontRight[i];
        if (rec->light && !rec->broken) {
            if (!rec->damage || !(*rec->damage > 0.3f)) {
                intact++;
            } else {
                lightBreaks++;
                X87XformT(&lightPos.x, &front.x, body->local.m, &body->position.x);
                rec->broken = 1;
                rec->light->Detach();
                if (glowFrontRight[i]) {
                    glowFrontRight[i]->Detach();
                }
                if (i == 0 && rec->target) {
                    *rec->target = rec->damaged;
                }
            }
        }
    }
    if (intact == 0) {
        noFrontLight = 1;
    } else {
        noFrontLight = 0;
    }
    for (i = 0; i < 2; i++) {
        LightRec* rec = &lightBrake[i];
        if (rec->light && !rec->broken && rec->damage && *rec->damage > 0.3f) {
            rec->broken = 1;
            rec->light->Detach();
            lightBreaks++;
            X87XformT(&lightPos.x, &rear.x, body->local.m, &body->position.x);
            ModelObject* g = i == 0 ? glowBrakeLeft : glowBrakeRight;
            if (g) {
                g->Detach();
            }
            if (lightRear[i].light) {
                lightRear[i].light->Detach();
                lightRear[i].broken = 1;
            }
            if (rec->target) {
                *rec->target = rec->damaged;
            }
        }
        rec = &lightReverse[i];
        if (rec->light && !rec->broken && rec->damage && *rec->damage > 0.3f) {
            lightBreaks++;
            X87XformT(&lightPos.x, &rear.x, body->local.m, &body->position.x);
            rec->broken = 1;
            rec->light->Detach();
        }
    }
    bool braking = brake > 0.0f;
    bool reversing = drivetrain.gear == -1;
    if (glowMaterial) {
        if (braking) {
            glowMaterial->texture = lightsBraking;
        } else {
            glowMaterial->texture = lightsLit;
        }
    }
    for (i = 0; i < 2; i++) {
        CarLight* lamp = lightBrake[i].light;
        if (lamp) {
            if (braking) {
                lamp->flags &= 0xfe;
            } else {
                lamp->flags |= 1;
            }
        }
        lamp = lightReverse[i].light;
        if (lamp) {
            if (reversing) {
                lamp->flags &= 0xfe;
            } else {
                lamp->flags |= 1;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x45e450
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x45e470
// SYMBOL: _$E22
