// Car model parts (0x468c40-0x46962f, stub 0x469600): texture reload, part visibility, cockpit
// view, transparent (ghost) look and body alpha. Map: analysis/range-4666a0.md section 4.
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "light.h"
#include "window_rain.h"
#include "car_rain.h"
#include "parallel_shadow.h"
#include "game_options.h"
#include <string.h>

// The table of the detail levels (0x4fb0f8, src/car.cpp); hasInterior says whether the interior and the drivers show from outside.
extern CarDetailLevel g_carDetailLevels[];


// FUNCTION: RALLYTROPHY 0x468c40
// Uploads the textures and models of the car to the render device `a` again; only for a car with caches of its own.
void Car::ReloadTextures(int a)
{
    if (ownsCaches) {
        textureCache->Upload((RenderDevice*)a);
        modelCache->Reload((RenderDevice*)a);
    }
}

// Shows (clears flag bit 0) or hides a model part.
// Two functions need it: with the flags written out 851 bytes of the drive light's function and 268 of SetCockpitView differ.
static inline void SetVisible(SceneNode* part, int visible) { if (visible) part->flags &= 0xfe; else part->flags |= 1; }

// FUNCTION: RALLYTROPHY 0x468c70
// Shows or hides every part of the car for the state it is in (transparent, seen from the cockpit or from outside, rain) and adds
// the body to the roots of the draw context.
// The visibility write goes through the inline SetVisible; the inverted `visible = 1` branch gives `jne X; jmp end`.
// Use direct list->data expressions so the old-buffer argument lands after the rep movs.
// History: analysis/history/car_model_parts.md
// `context` is the DrawContext (RaceMode::DrawSetup passes it) and the list its roots (+0x124).
void Car::BuildVisibleParts(DrawContext* context)
{
    if (transparent) {
        if (player->kind == 2 && driveLight)
            driveLight->flags |= 1;
        if (driverBody) driverBody->flags |= 1;
        if (coDriverBody) coDriverBody->flags |= 1;
        if (driverHead) driverHead->flags |= 1;
        if (coDriverHead) coDriverHead->flags |= 1;
        if (leftArm) leftArm->flags |= 1;
        if (rightArm) rightArm->flags |= 1;
        if (interior) interior->flags |= 1;
        if (steering) steering->flags |= 1;
        if (indicatorSpeed) indicatorSpeed->flags |= 1;
        if (indicatorRpm) indicatorRpm->flags |= 1;
        if (trunkCrash) trunkCrash->flags &= 0xfe;
        if (hoodCrash) hoodCrash->flags &= 0xfe;
        if (parallelShadow) parallelShadow->flags |= 1;
        for (int i = 0; i < 3; i++) {
            if (lightFrontLeft[i].light) lightFrontLeft[i].light->flags |= 1;
            if (lightFrontRight[i].light) lightFrontRight[i].light->flags |= 1;
            if (glow[i + 2]) glow[i + 2]->flags |= 1;
            if (glow[i + 5]) glow[i + 5]->flags |= 1;
        }
        for (int j = 0; j < 2; j++) {
            if (lightBrake[j].light) lightBrake[j].light->flags |= 1;
            if (lightRear[j].light) lightRear[j].light->flags |= 1;
            if (lightReverse[j].light) lightReverse[j].light->flags |= 1;
        }
        if (glow[0]) glow[0]->flags |= 1;
        if (glow[1]) glow[1]->flags |= 1;
    } else {
        if (driveLight) {
            int visible = 1;
            if (!noFrontLight) {
                visible = 1;
            } else if (!g_race.networkGame && !g_race.arcadeMode && g_race.gameMode != MODE_TIME_TRIAL && g_options.difficulty == DIFFICULTY_EXPERT) {
                visible = 0;
            }
            if (!g_race.netRace->HasDriveLights())
                visible = 0;
            SetVisible(driveLight, visible);
        }
        if (parallelShadow) parallelShadow->flags &= 0xfe;
        for (int i = 0; i < 3; i++) {
            if (lightFrontLeft[i].light) lightFrontLeft[i].light->flags &= 0xfe;
            if (lightFrontRight[i].light) lightFrontRight[i].light->flags &= 0xfe;
            if (glow[i + 2]) glow[i + 2]->flags &= 0xfe;
            if (glow[i + 5]) glow[i + 5]->flags &= 0xfe;
        }
        for (int j = 0; j < 2; j++) {
            if (lightRear[j].light) lightRear[j].light->flags &= 0xfe;
        }
        if (glow[0]) glow[0]->flags &= 0xfe;
        if (glow[1]) glow[1]->flags &= 0xfe;
        if (cockpit) {
            if (steering) steering->flags &= 0xfe;
            if (indicatorSpeed) indicatorSpeed->flags &= 0xfe;
            if (indicatorRpm) indicatorRpm->flags &= 0xfe;
            if (leftArm) leftArm->flags &= 0xfe;
            if (rightArm) rightArm->flags &= 0xfe;
            if (interior) interior->flags &= 0xfe;
            if (hoodCrash) hoodCrash->flags &= 0xfe;
            if (driverBody) driverBody->flags |= 1;
            if (coDriverBody) coDriverBody->flags |= 1;
            if (driverHead) driverHead->flags |= 1;
            if (coDriverHead) coDriverHead->flags |= 1;
            if (trunkCrash) trunkCrash->flags |= 1;
        } else {
            BYTE shownIntact = g_carDetailLevels[detailLevel].hasInterior;
            if (driverBody) {
                if (shownIntact) driverBody->flags &= 0xfe;
                else driverBody->flags |= 1;
            }
            if (coDriverBody) {
                if (shownIntact) coDriverBody->flags &= 0xfe;
                else coDriverBody->flags |= 1;
            }
            if (driverHead) {
                if (shownIntact) driverHead->flags &= 0xfe;
                else driverHead->flags |= 1;
            }
            if (coDriverHead) {
                if (shownIntact) coDriverHead->flags &= 0xfe;
                else coDriverHead->flags |= 1;
            }
            if (leftArm) {
                if (shownIntact) leftArm->flags &= 0xfe;
                else leftArm->flags |= 1;
            }
            if (rightArm) {
                if (shownIntact) rightArm->flags &= 0xfe;
                else rightArm->flags |= 1;
            }
            if (interior) {
                if (shownIntact) interior->flags &= 0xfe;
                else interior->flags |= 1;
            }
            if (steering) {
                if (shownIntact) steering->flags &= 0xfe;
                else steering->flags |= 1;
            }
            if (indicatorSpeed) indicatorSpeed->flags |= 1;
            if (indicatorRpm) indicatorRpm->flags |= 1;
            if (trunkCrash) trunkCrash->flags &= 0xfe;
            if (hoodCrash) hoodCrash->flags &= 0xfe;
        }
    }
    if (rainy) {
        if (bodyRain) bodyRain->flags &= 0xfe;
        if (wiperAnim) wiperAnim->owner->flags &= 0xfe;
        if (wipers) wipers->flags |= 1;
    } else {
        if (bodyRain) bodyRain->flags |= 1;
        if (wiperAnim) wiperAnim->owner->flags |= 1;
        if (wipers) wipers->flags &= 0xfe;
    }
    if (cockpit && rainy) {
        if (windowRain) windowRain->flags &= 0xfe;
    } else {
        if (windowRain) windowRain->flags |= 1;
    }
    context->roots.Add(body);
}

// FUNCTION: RALLYTROPHY 0x4691e0
// The five emitters are reached through SceneNode* locals (their flag bytes). Switches between the outside and the cockpit camera: takes the
// detailed or the simple model of the interior, the steering wheel, the arms and the gear lever, hides the particles in the cockpit and sets the
// cockpit bit of the wheels.
// History: analysis/history/car_model_parts.md
void Car::SetCockpitView(int cockpit)
{
    if (this->cockpit == cockpit)
        return;
    if (driverBody)
        driverBody->AttachTo(body);
    if (driverHead)
        driverHead->AttachTo(body);
    if (steering)
        steering->Detach();
    if (interior)
        interior->Detach();
    ModelObject* e;
    if (cockpit && interiorHi)
        e = interiorHi;
    else
        e = interiorLo;
    if (e)
        interior = e;
    if (cockpit && steeringHi)
        e = steeringHi;
    else
        e = steeringLo;
    if (e)
        steering = e;
    if (steering)
        steering->AttachTo(body);
    if (interior)
        interior->AttachTo(body);
    this->cockpit = cockpit;
    if (cockpit) {
        SetVisible(&spray, 0);
        SetVisible(&tyreSmoke, 0);
        SetVisible(&dust, 0);
        SetVisible(&sparks, 0);
        SetVisible(&exhaust, 0);
        leftArmAnim = leftArmHi;
        rightArmAnim = rightArmHi;
        transmissionAnim = transmissionHi;
        for (int i = 0; i < 4; i++)
            wheel[i].flags |= 2;
    } else {
        if (indicatorSpeed)
            indicatorSpeed->flags |= 1;
        if (indicatorRpm)
            indicatorRpm->flags |= 1;
        SetVisible(&spray, 1);
        SetVisible(&tyreSmoke, 1);
        SetVisible(&dust, 1);
        SetVisible(&sparks, 1);
        SetVisible(&exhaust, 1);
        leftArmAnim = leftArmLo;
        rightArmAnim = rightArmLo;
        transmissionAnim = transmissionLo;
        for (int i = 0; i < 4; i++)
            wheel[i].flags &= 0xfd;
    }
}

// FUNCTION: RALLYTROPHY 0x4693a0
// Switches the transparent (ghost) look of the car on and off (no damage is involved): on, every live material
// (materials) gets a fixed flat-colour blend setup, otherwise the materials are restored from the saved copies
// (savedMaterials, walked in step); the effect of the windows is set anew too.
// Test the alternate-blend flag as `orig->flags & 0x4000`: it settles the live/saved/1/2
// register order.
// Loop is `while(live){if(!saved)break;}` with the else branch loading saved then live.
// History: analysis/history/car_model_parts.md
void Car::SetTransparent(int mode)
{
    if (mode == transparent)
        return;
    transparent = mode;
    if (mode) {
        List<Sprite*>::Node* live = materials.m_head;
        List<Sprite*>::Node* saved = savedMaterials.m_head;
        while (live) {
            if (!saved) break;
            Sprite* mat = live->data;
            Sprite::SetColor(mat->diffuse, 1.0f, 1.0f, 1.0f, 0.0f);
            // The four colours through Sprite::SetColor: its reference stores keep the flag words in place.
            mat->flags = 2;
            mat->alphaOp = 2;
            Sprite* orig = saved->data;
            Sprite::SetColor(mat->emissive, 0.0f, 0.0f, 0.0f, 0.0f);
            Sprite::SetColor(mat->ambient, 1.0f, 1.0f, 1.0f, 1.0f);
            mat->effect = 0;
            Sprite::SetColor(mat->specular, 0.0f, 0.0f, 0.0f, 0.0f);
            mat->colorArg1 = 3;
            mat->colorOp = 4;
            mat->colorArg2 = 1;
            mat->alphaArg1 = 1;
            mat->srcBlend = 5;
            mat->destBlend = 6;
            if (orig->flags & 0x4000) {
                mat->alphaArg1 = 3;
                mat->alphaOp = 4;
                mat->alphaArg2 = 1;
            }
            live = live->next;
            saved = saved->next;
            mat->materialSources = 0xf;
        }
    } else {
        List<Sprite*>::Node* saved = savedMaterials.m_head;
        List<Sprite*>::Node* live = materials.m_head;
        while (live && saved) {
            Sprite* mat = live->data;
            Sprite* orig = saved->data;
            mat->effect = orig->effect;
            memcpy(mat->diffuse, orig->diffuse, sizeof(mat->diffuse));
            memcpy(mat->emissive, orig->emissive, sizeof(mat->emissive));
            memcpy(mat->ambient, orig->ambient, sizeof(mat->ambient));
            memcpy(mat->specular, orig->specular, sizeof(mat->specular));
            mat->flags = orig->flags;
            mat->colorOp = orig->colorOp;
            mat->alphaOp = orig->alphaOp;
            live = live->next;
            mat->colorArg1 = orig->colorArg1;
            mat->colorArg2 = orig->colorArg2;
            mat->alphaArg1 = orig->alphaArg1;
            mat->alphaArg2 = orig->alphaArg2;
            mat->srcBlend = orig->srcBlend;
            mat->destBlend = orig->destBlend;
            mat->materialSources = orig->materialSources;
            saved = saved->next;
        }
        if (windowsMaterial) {
            if (windowFront.broken)
                windowsMaterial->effect = 0x11;
            else
                windowsMaterial->effect = 0;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4695c0
// Body alpha: while transparent (the ghost look), sets the alpha of every live material to fade * 0.75.
void Car::SetBodyAlpha(float fade)
{
    if (transparent) {
        fade *= 0.75f;
        for (List<Sprite*>::Node* n = materials.m_head; n; n = n->next)
            n->data->diffuse[3] = fade;
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x469600
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x469620
// SYMBOL: _$E22
