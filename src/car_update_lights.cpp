// Car::UpdateLights (0x45de90-0x45e44d, stub 0x45e450). Map: analysis/range-459890.md section 4.
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_update_lights.h"

// Transforms *in by the 3x3 rows at *mat and adds *trans (body frame to world) into *out.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define LIGHT_TRANSFORM() \
    __asm mov ecx, in \
    __asm mov edx, mat \
    __asm mov eax, out \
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

// FUNCTION: RALLYTROPHY 0x45de90
// Breaks the lamps whose place on the body mesh is damaged by more than 0.3, and switches the brake and reversing lamps. A broken lamp loses its glow;
// a broken brake lamp takes the rear lamp with it. noFrontLight is set when no front lamp is left.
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
                const float* trans;
                float* out;
                const float* mat;
                const float* in;
                trans = &body->position.x;
                mat = body->local.m;
                in = (const float*)&front;
                out = &lightPos.x;
                LIGHT_TRANSFORM();
                rec->broken = 1;
                rec->light->Detach();
                if (glow[2 + i]) {
                    glow[2 + i]->Detach();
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
                const float* in;
                const float* mat;
                float* out;
                const float* trans;
                trans = &body->position.x;
                mat = body->local.m;
                in = (const float*)&front;
                out = &lightPos.x;
                LIGHT_TRANSFORM();
                rec->broken = 1;
                rec->light->Detach();
                if (glow[5 + i]) {
                    glow[5 + i]->Detach();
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
            const float* in;
            const float* mat;
            float* out;
            const float* trans;
            trans = &body->position.x;
            mat = body->local.m;
            in = (const float*)&rear;
            out = &lightPos.x;
            LIGHT_TRANSFORM();
            ModelObject* g = i == 0 ? glow[0] : glow[1];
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
            const float* in;
            const float* mat;
            float* out;
            const float* trans;
            trans = &body->position.x;
            mat = body->local.m;
            in = (const float*)&rear;
            out = &lightPos.x;
            LIGHT_TRANSFORM();
            rec->broken = 1;
            rec->light->Detach();
        }
    }
    bool braking = brake > 0.0f;
    bool reversing = drivetrain.gear == -1;
    if (glowMaterial) {
        if (braking) {
            glowMaterial->texture = lightTex[1];
        } else {
            glowMaterial->texture = lightTex[0];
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

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x45e450
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x45e470
// SYMBOL: _$E22
