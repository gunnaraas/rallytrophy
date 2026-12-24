// Car model parts (0x468c40-0x46962f, stub 0x469600): texture reload, part visibility, cockpit
// view, damaged model and body alpha. Map: analysis/range-4666a0.md section 4.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_468c40.h"
#include "game_options.h"
#include <string.h>

// Table of 12-byte entries at 0x4fb0f4; the byte at +0xa says whether the damage-free model shows the part.
// 2026-12-24 (iteration 340): that byte is CarClassRow::hasInterior of g_carClasses (0x4fb0f8, unk_45e480.cpp).
extern CarClassRow g_carClasses[];

// These are the reconstructed scene-node operations at 0x4b2b30/0x4b2b90.
extern "C" void __cdecl RT_SceneNode_AttachTo(void);
extern "C" void __cdecl RT_SceneNode_Detach(void);
#pragma comment(linker, "/alternatename:_RT_SceneNode_AttachTo=?AttachTo@SceneNode@@QAEXPAV1@@Z")
#pragma comment(linker, "/alternatename:_RT_SceneNode_Detach=?Detach@SceneNode@@QAEXXZ")

// FUNCTION: RALLYTROPHY 0x468c40
// Reloads the texture list and mesh root with the given argument once the textures have been loaded.
void Car::ReloadTextures(int a)
{
    CarModelView* v = (CarModelView*)this;
    if (v->texturesLoaded) {
        v->textures->Upload((RenderDevice*)a);
        v->models->Reload((RenderDevice*)a);
    }
}

// Shows (clears flag bit 0) or hides a model part.
static inline void SetVisible(ModelPart* part, int visible) { if (visible) part->flags &= 0xfe; else part->flags |= 1; }

// FUNCTION: RALLYTROPHY 0x468c70
// The visibility write goes through the inline SetVisible; the inverted `visible = 1` branch gives `jne X; jmp end`.
// Use direct list->data expressions so the old-buffer argument lands after the rep movs.
// History: analysis/history/unk_468c40.md
// 2026-12-18 (iteration 267): `a` is the DrawContext (RaceMode::DrawSetup passes it) and the list its roots (+0x124): the push_back is
// NodeArray::Add, same bytes (the CarPtrArray view is retired). Old lines:
#if 0
void Car::BuildVisibleParts(int a)
    CarPtrArray* list = (CarPtrArray*)a;
    // inline push_back of the body
    void* body = v->body;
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
    CarModelView* v = (CarModelView*)this;
    if (v->damaged) {
        if (v->player->mode == 2 && v->part1f18)
            v->part1f18->flags |= 1;
        if (v->eff2018) v->eff2018->flags |= 1;
        if (v->part2028) v->part2028->flags |= 1;
        if (v->eff201c) v->eff201c->flags |= 1;
        if (v->part202c) v->part202c->flags |= 1;
        if (v->part2020) v->part2020->flags |= 1;
        if (v->part2024) v->part2024->flags |= 1;
        if (v->eff200c) v->eff200c->flags |= 1;
        if (v->eff2048) v->eff2048->flags |= 1;
        if (v->part2054) v->part2054->flags |= 1;
        if (v->part2058) v->part2058->flags |= 1;
        if (v->part1f6c) v->part1f6c->flags &= 0xfe;
        if (v->part1f68) v->part1f68->flags &= 0xfe;
        if (v->part20ec) v->part20ec->flags |= 1;
        for (int i = 0; i < 3; i++) {
            if (v->slot[i].part) v->slot[i].part->flags |= 1;
            if (v->slot[i + 3].part) v->slot[i + 3].part->flags |= 1;
            if (v->ex[i]) v->ex[i]->flags |= 1;
            if (v->ex[i + 3]) v->ex[i + 3]->flags |= 1;
        }
        for (int j = 0; j < 2; j++) {
            if (v->slot[j + 8].part) v->slot[j + 8].part->flags |= 1;
            if (v->slot[j + 6].part) v->slot[j + 6].part->flags |= 1;
            if (v->slot[j + 10].part) v->slot[j + 10].part->flags |= 1;
        }
        if (v->part1be9c) v->part1be9c->flags |= 1;
        if (v->part1bea0) v->part1bea0->flags |= 1;
    } else {
        if (v->part1f18) {
            int visible = 1;
            if (!v->v1c738) {
                visible = 1;
            } else if (!g_networkGame && !g_arcadeMode && g_gameMode != MODE_TIME_TRIAL && g_difficulty == DIFFICULTY_EXPERT) {
                visible = 0;
            }
            if (!g_netRace->GetStageValue())
                visible = 0;
            SetVisible(v->part1f18, visible);
        }
        if (v->part20ec) v->part20ec->flags &= 0xfe;
        for (int i = 0; i < 3; i++) {
            if (v->slot[i].part) v->slot[i].part->flags &= 0xfe;
            if (v->slot[i + 3].part) v->slot[i + 3].part->flags &= 0xfe;
            if (v->ex[i]) v->ex[i]->flags &= 0xfe;
            if (v->ex[i + 3]) v->ex[i + 3]->flags &= 0xfe;
        }
        for (int j = 0; j < 2; j++) {
            if (v->slot[j + 6].part) v->slot[j + 6].part->flags &= 0xfe;
        }
        if (v->part1be9c) v->part1be9c->flags &= 0xfe;
        if (v->part1bea0) v->part1bea0->flags &= 0xfe;
        if (v->cockpit) {
            if (v->eff2048) v->eff2048->flags &= 0xfe;
            if (v->part2054) v->part2054->flags &= 0xfe;
            if (v->part2058) v->part2058->flags &= 0xfe;
            if (v->part2020) v->part2020->flags &= 0xfe;
            if (v->part2024) v->part2024->flags &= 0xfe;
            if (v->eff200c) v->eff200c->flags &= 0xfe;
            if (v->part1f68) v->part1f68->flags &= 0xfe;
            if (v->eff2018) v->eff2018->flags |= 1;
            if (v->part2028) v->part2028->flags |= 1;
            if (v->eff201c) v->eff201c->flags |= 1;
            if (v->part202c) v->part202c->flags |= 1;
            if (v->part1f6c) v->part1f6c->flags |= 1;
        } else {
            BYTE shownIntact = g_carClasses[v->model].hasInterior;
            if (v->eff2018) {
                if (shownIntact) v->eff2018->flags &= 0xfe;
                else v->eff2018->flags |= 1;
            }
            if (v->part2028) {
                if (shownIntact) v->part2028->flags &= 0xfe;
                else v->part2028->flags |= 1;
            }
            if (v->eff201c) {
                if (shownIntact) v->eff201c->flags &= 0xfe;
                else v->eff201c->flags |= 1;
            }
            if (v->part202c) {
                if (shownIntact) v->part202c->flags &= 0xfe;
                else v->part202c->flags |= 1;
            }
            if (v->part2020) {
                if (shownIntact) v->part2020->flags &= 0xfe;
                else v->part2020->flags |= 1;
            }
            if (v->part2024) {
                if (shownIntact) v->part2024->flags &= 0xfe;
                else v->part2024->flags |= 1;
            }
            if (v->eff200c) {
                if (shownIntact) v->eff200c->flags &= 0xfe;
                else v->eff200c->flags |= 1;
            }
            if (v->eff2048) {
                if (shownIntact) v->eff2048->flags &= 0xfe;
                else v->eff2048->flags |= 1;
            }
            if (v->part2054) v->part2054->flags |= 1;
            if (v->part2058) v->part2058->flags |= 1;
            if (v->part1f6c) v->part1f6c->flags &= 0xfe;
            if (v->part1f68) v->part1f68->flags &= 0xfe;
        }
    }
    if (v->part1ffc) {
        if (v->part2008) v->part2008->flags &= 0xfe;
        if (v->holder1ff8) v->holder1ff8->part->flags &= 0xfe;
        if (v->part1ff4) v->part1ff4->flags |= 1;
    } else {
        if (v->part2008) v->part2008->flags |= 1;
        if (v->holder1ff8) v->holder1ff8->part->flags |= 1;
        if (v->part1ff4) v->part1ff4->flags &= 0xfe;
    }
    if (v->cockpit && v->part1ffc) {
        if (v->part2004) v->part2004->flags &= 0xfe;
    } else {
        if (v->part2004) v->part2004->flags |= 1;
    }
    context->roots.Add(v->body);
}

// FUNCTION: RALLYTROPHY 0x4691e0
// original: FUN_004691e0
// The five flag bytes are embedded ModelPart members (cockpitFx0..4, flags at +0xc) reached through ModelPart*
// locals. Switches between outside and cockpit camera: re-parents the interior effects, picks the cockpit variants of
// the 0x200c / 0x2048 effects and flips the cockpit bit of the part flags and the wheel flags.
// History: analysis/history/unk_468c40.md
void Car::SetCockpitView(int cockpit)
{
    CarModelView* v = (CarModelView*)this;
    if (v->cockpit == cockpit)
        return;
    if (v->eff2018)
        v->eff2018->AttachTo(v->body);
    if (v->eff201c)
        v->eff201c->AttachTo(v->body);
    if (v->eff2048)
        v->eff2048->Detach();
    if (v->eff200c)
        v->eff200c->Detach();
    // 2026-12-15 (iteration 237): SceneNode::AttachTo / Detach on SceneNode* effects (were the ModelPart view's SetParent / Show)
    SceneNode* e;
    if (cockpit && v->eff2014)
        e = v->eff2014;
    else
        e = v->eff2010;
    if (e)
        v->eff200c = e;
    if (cockpit && v->eff2050)
        e = v->eff2050;
    else
        e = v->eff204c;
    if (e)
        v->eff2048 = e;
    if (v->eff2048)
        v->eff2048->AttachTo(v->body);
    if (v->eff200c)
        v->eff200c->AttachTo(v->body);
    v->cockpit = cockpit;
    ModelPart* fx0 = &v->cockpitFx0;
    ModelPart* fx1 = &v->cockpitFx1;
    ModelPart* fx2 = &v->cockpitFx2;
    ModelPart* fx3 = &v->cockpitFx3;
    ModelPart* fx4 = &v->cockpitFx4;
    if (cockpit) {
        fx0->flags |= 1;
        fx1->flags |= 1;
        fx2->flags |= 1;
        fx3->flags |= 1;
        fx4->flags |= 1;
        v->view[0] = v->pair[0].b;
        v->view[1] = v->pair[1].b;
        v->view[2] = v->pair[2].b;
        for (int i = 0; i < 4; i++)
            v->wheel[i].flags |= 2;
    } else {
        if (v->part2054)
            v->part2054->flags |= 1;
        if (v->part2058)
            v->part2058->flags |= 1;
        fx0->flags &= 0xfe;
        fx1->flags &= 0xfe;
        fx2->flags &= 0xfe;
        fx3->flags &= 0xfe;
        fx4->flags &= 0xfe;
        v->view[0] = v->pair[0].a;
        v->view[1] = v->pair[1].a;
        v->view[2] = v->pair[2].a;
        for (int i = 0; i < 4; i++)
            v->wheel[i].flags &= 0xfd;
    }
}

// Sets the four floats of a material colour.
static inline void SetQuad(MaterialQuad& q, float a, float b, float c, float d)
{
    q.a = a;
    q.b = b;
    q.c = c;
    q.d = d;
}

// FUNCTION: RALLYTROPHY 0x4693a0
// Switches the car between the intact and the damaged model: on damage every live material (liveNodes) gets a fixed
// flat-colour blend setup, otherwise the materials are restored from the saved copies (savedNodes, walked in step);
// the lamp state is reset too.
// Test the alternate-blend flag as `orig->unk9c & 0x4000`, not ((BYTE*)o)[0x9d] & 0x40: it settles the live/saved/1/2
// register order.
// Loop is `while(live){if(!saved)break;}` with the else branch loading saved then live.
// History: analysis/history/unk_468c40.md
void Car::SetMaterialMode(int mode)
{
    CarModelView* v = (CarModelView*)this;
    if (mode == v->damaged)
        return;
    v->damaged = mode;
    if (mode) {
        ModelNode* live = v->liveNodes;
        ModelNode* saved = v->savedNodes;
        while (live) {
            if (!saved) break;
            ModelMaterial* mat = live->data;
            SetQuad(mat->quad40, 1.0f, 1.0f, 1.0f, 0.0f);
            // 2026-12-24 (iteration 338): the four colours through SetQuad: its reference stores keep the flag words in place (fakematch, a volatile store, resolved).
            // Previous lines: commit 4b5812f9.
            mat->flags = 2;
            mat->alphaOp = 2;
            ModelMaterial* orig = saved->data;
            SetQuad(mat->quad60, 0.0f, 0.0f, 0.0f, 0.0f);
            SetQuad(mat->quad70, 1.0f, 1.0f, 1.0f, 1.0f);
            mat->effect = 0;
            SetQuad(mat->quad50, 0.0f, 0.0f, 0.0f, 0.0f);
            mat->colorArg1 = 3;
            mat->colorOp = 4;
            mat->colorArg2 = 1;
            mat->alphaArg1 = 1;
            mat->blend18 = 5;
            mat->blend1c = 6;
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
        ModelNode* saved = v->savedNodes;
        ModelNode* live = v->liveNodes;
        while (live && saved) {
            ModelMaterial* mat = live->data;
            ModelMaterial* orig = saved->data;
            mat->effect = orig->effect;
            mat->quad40 = orig->quad40;
            mat->quad60 = orig->quad60;
            mat->quad70 = orig->quad70;
            mat->quad50 = orig->quad50;
            mat->flags = orig->flags;
            mat->colorOp = orig->colorOp;
            mat->alphaOp = orig->alphaOp;
            live = live->next;
            mat->colorArg1 = orig->colorArg1;
            mat->colorArg2 = orig->colorArg2;
            mat->alphaArg1 = orig->alphaArg1;
            mat->alphaArg2 = orig->alphaArg2;
            mat->blend18 = orig->blend18;
            mat->blend1c = orig->blend1c;
            mat->materialSources = orig->materialSources;
            saved = saved->next;
        }
        if (v->lamp) {
            if (v->flag1bcfc)
                v->lamp->state = 0x11;
            else
                v->lamp->state = 0;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4695c0
// Body alpha: while damaged, sets the alpha of every live material to fade * 0.75.
void Car::SetBodyAlpha(float fade)
{
    CarModelView* v = (CarModelView*)this;
    if (v->damaged) {
        fade *= 0.75f;
        for (ModelNode* n = v->liveNodes; n; n = n->next)
            n->data->quad40.d = fade;
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x469600
// SYMBOL: _$E23
typedef void Generated_469600();

// FUNCTION: RALLYTROPHY 0x469620
// SYMBOL: _$E22
typedef void Generated_469620();
