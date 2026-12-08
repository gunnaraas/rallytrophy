// Car model parts (0x468c40-0x46962f, stub 0x469600): texture reload, part visibility, cockpit
// view, damaged model and body alpha. Map: analysis/range-4666a0.md section 4.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_468c40.h"
#include <string.h>

// Table of 12-byte entries at 0x4fb0f4; the byte at +0xa says whether the damage-free model shows the part.
extern BYTE DAT_004fb0fe[];

// These are the reconstructed scene-node operations at 0x4b2b30/0x4b2b90.
extern "C" void __cdecl RT_SceneNode_AttachTo(void);
extern "C" void __cdecl RT_SceneNode_Detach(void);
#pragma comment(linker, "/alternatename:_RT_SceneNode_AttachTo=?AttachTo@SceneNode@@QAEXPAV1@@Z")
#pragma comment(linker, "/alternatename:_RT_SceneNode_Detach=?Detach@SceneNode@@QAEXXZ")

// FUNCTION: RALLYTROPHY 0x468c40
void Car::FUN_00468c40(int a)
{
    CarModelView* v = (CarModelView*)this;
    if (v->texturesLoaded) {
        v->textures->Upload(a);
        v->root->Reload(a);
    }
}

// Shows (clears flag bit 0) or hides a model part.
static inline void SetVisible(ModelPart* part, int visible) { if (visible) part->flags &= 0xfe; else part->flags |= 1; }

// FUNCTION: RALLYTROPHY 0x468c70
// The visibility write goes through the inline SetVisible; the inverted `visible = 1` branch gives `jne X; jmp end`.
// Use direct list->data expressions so the old-buffer argument lands after the rep movs.
// History: analysis/history/unk_468c40.md
void Car::FUN_00468c70(int a)
{
    CarModelView* v = (CarModelView*)this;
    CarPtrArray* list = (CarPtrArray*)a;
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
            } else if (!DAT_00501454 && !DAT_00501458 && DAT_00501464 != 3 && DAT_0050132c == 2) {
                visible = 0;
            }
            if (!DAT_00501450->GetStageValue())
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
            BYTE k = DAT_004fb0fe[v->model * 12];
            if (v->eff2018) {
                if (k) v->eff2018->flags &= 0xfe;
                else v->eff2018->flags |= 1;
            }
            if (v->part2028) {
                if (k) v->part2028->flags &= 0xfe;
                else v->part2028->flags |= 1;
            }
            if (v->eff201c) {
                if (k) v->eff201c->flags &= 0xfe;
                else v->eff201c->flags |= 1;
            }
            if (v->part202c) {
                if (k) v->part202c->flags &= 0xfe;
                else v->part202c->flags |= 1;
            }
            if (v->part2020) {
                if (k) v->part2020->flags &= 0xfe;
                else v->part2020->flags |= 1;
            }
            if (v->part2024) {
                if (k) v->part2024->flags &= 0xfe;
                else v->part2024->flags |= 1;
            }
            if (v->eff200c) {
                if (k) v->eff200c->flags &= 0xfe;
                else v->eff200c->flags |= 1;
            }
            if (v->eff2048) {
                if (k) v->eff2048->flags &= 0xfe;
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
        v->eff2018->SetParent(v->body);
    if (v->eff201c)
        v->eff201c->SetParent(v->body);
    if (v->eff2048)
        v->eff2048->Show();
    if (v->eff200c)
        v->eff200c->Show();
    ModelEffect* e;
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
        v->eff2048->SetParent(v->body);
    if (v->eff200c)
        v->eff200c->SetParent(v->body);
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

// FUNCTION: RALLYTROPHY 0x4693a0
// Test the alternate-blend flag as `o->unk9c & 0x4000`, not ((BYTE*)o)[0x9d] & 0x40: it settles the a/b/1/2
// register order.
// Loop is `while(a){if(!b)break;}` with the else branch loading b then a.
// History: analysis/history/unk_468c40.md
void Car::FUN_004693a0(int mode)
{
    CarModelView* v = (CarModelView*)this;
    if (mode == v->damaged)
        return;
    v->damaged = mode;
    if (mode) {
        ModelNode* a = v->nodes1;
        ModelNode* b = v->nodes2;
        while (a) {
            if (!b) break;
            ModelMaterial* m = a->data;
            m->quad40.a = 1.0f;
            m->quad40.b = 1.0f;
            m->quad40.c = 1.0f;
            m->quad40.d = 0;
            *(volatile int*)&m->unk9c = 2; // fakematch: keeps the flag test after the quad stores
            m->unk24 = 2;
            ModelMaterial* o = b->data;
            m->quad60.a = 0;
            m->quad60.b = 0;
            m->quad60.c = 0;
            m->quad60.d = 0;
            m->quad70.a = 1.0f;
            m->quad70.b = 1.0f;
            m->quad70.c = 1.0f;
            m->quad70.d = 1.0f;
            m->unk38 = 0;
            m->quad50.a = 0;
            m->quad50.b = 0;
            m->quad50.c = 0;
            m->quad50.d = 0;
            m->unk28 = 3;
            m->unk20 = 4;
            m->unk2c = 1;
            m->unk30 = 1;
            m->blend18 = 5;
            m->blend1c = 6;
            if (o->unk9c & 0x4000) {
                m->unk30 = 3;
                m->unk24 = 4;
                m->unk34 = 1;
            }
            a = a->next;
            b = b->next;
            m->unk98 = 0xf;
        }
    } else {
        ModelNode* b = v->nodes2;
        ModelNode* a = v->nodes1;
        while (a && b) {
            ModelMaterial* m = a->data;
            ModelMaterial* o = b->data;
            m->unk38 = o->unk38;
            m->quad40 = o->quad40;
            m->quad60 = o->quad60;
            m->quad70 = o->quad70;
            m->quad50 = o->quad50;
            m->unk9c = o->unk9c;
            m->unk20 = o->unk20;
            m->unk24 = o->unk24;
            a = a->next;
            m->unk28 = o->unk28;
            m->unk2c = o->unk2c;
            m->unk30 = o->unk30;
            m->unk34 = o->unk34;
            m->blend18 = o->blend18;
            m->blend1c = o->blend1c;
            m->unk98 = o->unk98;
            b = b->next;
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
void Car::FUN_004695c0(float fade)
{
    CarModelView* v = (CarModelView*)this;
    if (v->damaged) {
        fade *= 0.75f;
        for (ModelNode* n = v->nodes1; n; n = n->next)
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
