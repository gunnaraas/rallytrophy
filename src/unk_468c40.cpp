// Car model parts (0x468c40-0x46962f, stub 0x469600): texture reload, part visibility, cockpit
// view, damaged model and body alpha. Map: analysis/range-4666a0.md section 4.
// 2026-12-24 (iteration 342): not a damaged model but the transparent (ghost) look of the car: Car::transparent.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
// 2026-12-24 (iteration 341): include/unk_468c40.h is gone: CarModelView, ModelPart, ModelWheel, ModelMaterial, ModelNode, ModelHolder, ModelLamp, ModelSlot and
// ModelPlayer were the Car, SceneNode, Wheel, Sprite, CarList node, MeshSet, MaterialSprite, LightRec and Player. Previous lines: commit 14e29c31.
#include "unk_4ba440.h"
#include "unk_4766d0.h"
#include "unk_46d830.h"
#include "unk_46fdf0.h"
#include "game_options.h"
#include <string.h>

// Table of 12-byte entries at 0x4fb0f4; the byte at +0xa says whether the damage-free model shows the part.
// 2026-12-24 (iteration 340): that byte is CarClassRow::hasInterior of g_carClasses (0x4fb0f8, unk_45e480.cpp).
extern CarDetailLevel g_carDetailLevels[];

// These are the reconstructed scene-node operations at 0x4b2b30/0x4b2b90.
extern "C" void __cdecl RT_SceneNode_AttachTo(void);
extern "C" void __cdecl RT_SceneNode_Detach(void);
#pragma comment(linker, "/alternatename:_RT_SceneNode_AttachTo=?AttachTo@SceneNode@@QAEXPAV1@@Z")
#pragma comment(linker, "/alternatename:_RT_SceneNode_Detach=?Detach@SceneNode@@QAEXXZ")

// FUNCTION: RALLYTROPHY 0x468c40
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Reloads the texture list and mesh root with the given argument once the textures have been loaded.
void Car::ReloadTextures(int a)
{
    if (ownsCaches) {
        textureCache->Upload((RenderDevice*)a);
        modelCache->Reload((RenderDevice*)a);
    }
}

// Shows (clears flag bit 0) or hides a model part.
static inline void SetVisible(SceneNode* part, int visible) { if (visible) part->flags &= 0xfe; else part->flags |= 1; }

// FUNCTION: RALLYTROPHY 0x468c70
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// The visibility write goes through the inline SetVisible; the inverted `visible = 1` branch gives `jne X; jmp end`.
// Use direct list->data expressions so the old-buffer argument lands after the rep movs.
// History: analysis/history/unk_468c40.md
// 2026-12-18 (iteration 267): `a` is the DrawContext (RaceMode::DrawSetup passes it) and the list its roots (+0x124): the push_back is
// NodeArray::Add, same bytes (the CarPtrArray view is retired). Old lines:
#if 0
void Car::BuildVisibleParts(int a)
    CarPtrArray* list = (CarPtrArray*)a;
    // inline push_back of the body
    void* body = body;
    if (list->count == list->capacity) {
        void** p = (void**)operator new((list->grow + list->capacity) * 4);
        memcpy(p, list->data, list->capacity * 4);
        list->capacity += list->grow;
        operator delete(list->data);
        list->data = p;
        list->end = p + list->count;
    }
    *list->end = body;
    list->count++;
    list->end++;
#endif
void Car::BuildVisibleParts(DrawContext* context)
{
    if (transparent) {
        if (player->roundState == 2 && driveLight)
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
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// original: FUN_004691e0
// The five emitters are reached through SceneNode* locals (their flag bytes). Switches between outside and cockpit camera: re-parents the interior effects, picks the cockpit variants of
// the 0x200c / 0x2048 effects and flips the cockpit bit of the part flags and the wheel flags.
// History: analysis/history/unk_468c40.md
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
    // 2026-12-15 (iteration 237): SceneNode::AttachTo / Detach on SceneNode* effects (were the ModelPart view's SetParent / Show)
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
    SceneNode* fx0 = &spray;
    SceneNode* fx1 = &smokeB;
    SceneNode* fx2 = &dust;
    SceneNode* fx3 = &debris;
    SceneNode* fx4 = &exhaust;
    if (cockpit) {
        fx0->flags |= 1;
        fx1->flags |= 1;
        fx2->flags |= 1;
        fx3->flags |= 1;
        fx4->flags |= 1;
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
        fx0->flags &= 0xfe;
        fx1->flags &= 0xfe;
        fx2->flags &= 0xfe;
        fx3->flags &= 0xfe;
        fx4->flags &= 0xfe;
        leftArmAnim = leftArmLo;
        rightArmAnim = rightArmLo;
        transmissionAnim = transmissionLo;
        for (int i = 0; i < 4; i++)
            wheel[i].flags &= 0xfd;
    }
}

// FUNCTION: RALLYTROPHY 0x4693a0
// Switches the car between the intact and the damaged model: on damage every live material (materials) gets a fixed
// flat-colour blend setup, otherwise the materials are restored from the saved copies (materials3, walked in step);
// the lamp state is reset too.
// 2026-12-24 (iteration 342): wrong above: this switches the transparent (ghost) look on and off, no damage is involved.
// Test the alternate-blend flag as `orig->unk9c & 0x4000`, not ((BYTE*)o)[0x9d] & 0x40: it settles the live/saved/1/2
// register order.
// Loop is `while(live){if(!saved)break;}` with the else branch loading saved then live.
// History: analysis/history/unk_468c40.md
void Car::SetMaterialMode(int mode)
{
    if (mode == transparent)
        return;
    transparent = mode;
    if (mode) {
        List<Sprite*>::Node* live = materials.m_head;
        List<Sprite*>::Node* saved = materials3.m_head;
        while (live) {
            if (!saved) break;
            Sprite* mat = live->data;
            Sprite::SetColor(mat->diffuse, 1.0f, 1.0f, 1.0f, 0.0f);
            // 2026-12-24 (iteration 338): the four colours through SetQuad: its reference stores keep the flag words in place (fakematch, a volatile store, resolved).
            // Previous lines: commit 4b5812f9.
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
        List<Sprite*>::Node* saved = materials3.m_head;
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
            if (lamp0.state)
                windowsMaterial->effect = 0x11;
            else
                windowsMaterial->effect = 0;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4695c0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Body alpha: while damaged, sets the alpha of every live material to fade * 0.75.
// 2026-12-24 (iteration 342): "damaged" is Car::transparent: the alpha of the ghost look.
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
typedef void Generated_469600();

// FUNCTION: RALLYTROPHY 0x469620
// SYMBOL: _$E22
typedef void Generated_469620();
