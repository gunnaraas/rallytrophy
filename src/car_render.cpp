// Car render transforms, lighting, shadow hook, surface mix and gauges (0x469630-0x46a89f, stub 0x46a870).
// Formerly src/unk_469630.cpp.
// Map: analysis/range-4666a0.md section 5. The Car members read their fields through the raw views of
// include/car_render.h.
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "drivetrain.h"
#include <math.h>
#include <string.h>
#include "car_particles.h"
#include "wheel_spray.h"
#include "exhaust_smoke.h"
#include "car_tyre_smoke.h"
#include "car_debris.h"
#include "skid_marks.h"
#include <stdlib.h>
#include "car_render.h"
#include "stage.h"
// 2026-12-20 (iteration 278): the Game (its overlay Sprites, DrawGauges) with the headers it needs (the include set of src/unk_48f670.cpp).
#include "menu_screen.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "slot_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "game.h"

// From the particle/tyre-track draft:
// Car render, effects and gauges (0x469630-0x46a89f). Map: analysis/range-4666a0.md section 5.
// Work group S7: particle emission (0x469a20) and tyre tracks (0x46a000).
// Transforms the vector `in` by the 3x3 rows at `mat` and adds `trans` (body frame to world), as the inline
// matrix multiply of the original does (same macro as car_particles.cpp).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define BODY_TRANSFORM() \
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
static const float kInv32767 = 1.0f / 32767.0f;
// 2026-12-24 (iteration 348): 0x4fdf2c, nothing in the image reads it. It stands behind the data of car_sounds.cpp and outside the 8-byte alignment of
// drivetrain.cpp's, so it belongs to one of the three units between them (car_checkpoints, car_model_parts, this one); which one is a guess.
static float g_unreadHalf = 0.5f;

// FUNCTION: RALLYTROPHY 0x469630
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// 2026-12-18 (iteration 267): `a` is the Camera and `b` the DrawContext (RaceMode::DrawCars passes (view, context); Draw459270 reads the
// first as the camera and calls DrawContext 0x4b8340 on the second; ParallelShadow::Prepare takes the context third). The light matrix
// is the world matrix of the context's first light (DrawContext::specials at 0x160, was RenderView::camera->lead); Draw459270 is called
// on this (the CarRenderView::Draw459270 phantom is retired). Old lines:
#if 0
void Car::DrawCar(int a, int b, int c, Car* viewer)
    v->timerA -= c;
    v->timerB -= c;
        v->shadow->SetLightMatrix(((RenderView*)b)->camera->lead->world);
        v->shadow->Prepare(DAT_0056b0ac, a, (void*)b, target, 1);
        v->Draw459270(a, (void*)b);
#endif
void Car::DrawCar(Camera* view, DrawContext* context, int dt, Car* viewer)
{
    CarBody* body = this->body; // 2026-12-15 (iteration 237): CarBody (was the RenderBody view)
    int visible = body->IsCurrent();
    if (!visible && viewer && viewer != this) {
#if 0 // 2026-12-20 (iteration 282): Car::CanSee (the CarRenderView::CanSee phantom is retired). Old line (f3876b9):
        if (((CarRenderView*)viewer)->CanSee(body)) {
#endif
        if (viewer->CanSee(body)) {
            visible = 1;
        }
    }
    unk1420 -= dt;
    unk1424 -= dt;
    if (unk1420 <= 0) {
        unk1420 = 0x28;
    }
    if (unk1424 <= 0) {
        unk1424 = 0x28;
    }
    if (((ParallelShadow*)parallelShadow)) {
        float* wp;
        ModelObject** lp;
        int i;
        for (i = 0, lp = shadowTyre, wp = &wheel[0].position.z; i < 4; i++, lp++, wp += 0xcc) {
            ModelObject* light = *lp;
            if (light) {
                memcpy(light->world.m, wp + 17, 64);
                light->position.x = wp[-2];
                light->position.y = wp[-1];
                light->position.z = wp[0];
                ((ParallelShadow*)parallelShadow)->SetCaster(light, i);
            }
        }
        ((ParallelShadow*)parallelShadow)->SetLightMatrix(context->lights.m_data[0]->world.m);
        ModelObject* target = body;
        if (shadowBody) {
            target = shadowBody;
            ModelObject* src = body;
            target->position.x = src->position.x;
            target->position.y = src->position.y;
            target->position.z = src->position.z;
            memcpy(target->local.m, src->local.m, 64);
            memcpy(target->world.m, src->world.m, 64);
        }
        ((ParallelShadow*)parallelShadow)->Prepare(g_renderDevice, view, context, target, 1);
    }
    if (cubeMap && visible) {
        DrawEnvironmentMap(view, context);
    }
}

// FUNCTION: RALLYTROPHY 0x4697c0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// 2026-12-18 (iteration 265): the view is the Camera (was `int a`). Old line:
#if 0
void Car::UpdateLighting(int a, int b)
#endif
// 2026-12-18 (iteration 266): the context `b` is the DrawContext, read by SunFactor (Car's own member, called on this; the CarRenderView::SunFactor
// phantom is retired). Old lines:
#if 0
void Car::UpdateLighting(Camera* view, int b)
        float t = (v->SunFactor(b) - range1.x) / (range1.y - range1.x);
        UpdateShadowTarget(view, b);
#endif
void Car::UpdateLighting(Camera* view, DrawContext* context)
{
    CarBody* body = this->body; // 2026-12-15 (iteration 237): CarBody (was the RenderBody view); MeshModel::Refresh on MeshList::At
    if (body->IsCurrent()) {
        body->meshes.At(0)->Refresh();
        if (hoodCrash) {
            hoodCrash->meshes.At(0)->Refresh();
        }
        if (trunkCrash) {
            trunkCrash->meshes.At(0)->Refresh();
        }
        Vec2 range1, range2;
        if (stageRef.stage) {
            range1.x = stageRef.stage->scene.shadowRange.x;
            range1.y = stageRef.stage->scene.shadowRange.y;
            range2.x = stageRef.stage->scene.shadowScale.x;
            range2.y = stageRef.stage->scene.shadowScale.y;
        } else {
            range1.x = 0.0f;
            range1.y = 1.0f;
            range2.x = 0.0f;
            range2.y = 1.0f;
        }
        float t = (SunFactor(context) - range1.x) / (range1.y - range1.x);
        if (*(int*)&t < 0) {
            t = 0.0f;
        } else if (*(int*)&t > 0x3f800000) {
            t = 1.0f;
        }
        float k = (range2.y - range2.x) * t + range2.x;
        if (*(int*)&k < 0) {
            k = 0.0f;
        } else if (*(int*)&k > 0x3f800000) {
            k = 1.0f;
        }
        for (List<Sprite*>::Node* n = materials.m_head; n; n = n->next) {
            Sprite* d = n->data;
            d->diffuse[0] = k;
            d->diffuse[1] = k;
            d->diffuse[2] = k;
            d->ambient[0] = 1.0f;
            d->ambient[1] = 1.0f;
            d->ambient[2] = 1.0f;
        }
        UpdateShadowTarget(view, context);
        MeshSet* p = leftArmAnim;
        if (p && p->owner->IsCurrent()) {
            p->Interp(steerHalf);
        }
        p = rightArmAnim;
        if (p || transmissionAnim) {
            if (p->owner->IsCurrent()) {
                p->Interp(armLevel);
            } else {
                p = transmissionAnim;
                if (p->owner->IsCurrent()) {
                    p->Interp(armLevel);
                }
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4699d0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// 2026-12-18 (iteration 265): the view is the Camera (was `int a`) and the member at 0x20f0 the ShadowUpdater (was the CarShadowTarget view).
// Old lines:
#if 0
void Car::UpdateShadowTarget(int a, int b)
        v->shadowTarget.Update(body, a, &body->boundsA.c.x, body->boundsA.d);
#endif
// 2026-12-18 (iteration 266): the unused context is the DrawContext (was `int b`). Old line:
#if 0
void Car::UpdateShadowTarget(Camera* view, int b)
#endif
void Car::UpdateShadowTarget(Camera* view, DrawContext* context)
{
    if (reflectionDetail == 1) {
        // 2026-12-15 (iteration 237): the CarBody's boundsA centre and radius (were RenderBody::Centre() / Radius() on raw offsets)
        CarBody* body = this->body;
        ((ShadowUpdater&)meshes).Update(body, view, &body->ownBounds.center.x, body->ownBounds.radius);
    }
}

// FUNCTION: RALLYTROPHY 0x469a00
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// 2026-12-18 (iteration 267): (view, context) as DrawCar; the view goes to the shadow's render slot (SceneNode::Render's Camera). Old lines:
#if 0
void Car::RenderShadow(int a, int b)
        v->shadow->Render(DAT_0056b0ac, a);
#endif
void Car::RenderShadow(Camera* view, DrawContext* context)
{
    if (((ParallelShadow*)parallelShadow)) {
        ((ParallelShadow*)parallelShadow)->Render(g_renderDevice, view);
    }
}

// FUNCTION: RALLYTROPHY 0x469a20
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Per-frame particle emission of a car: exhaust smoke, body spray/debris, and dust, smoke and spray of each wheel
// on an effect surface.
// Wheel and surface walked as two explicit cursors (`i++, sp++, w++`).
// History: analysis/history/car_render.md
// 2026-12-20 (iteration 280): the CarBody and the Car's Wheels (EmitBody / EmitWheel retired); previous lines: commit 9fed5b1.
void Car::EmitEffects(float a, float b, float c)
{
    if (effectDetail) {
        if (hasExhaust) {
            float level = drivetrain.GetRpmFraction() * throttle;
            float r = (float)rand() * kInv32767;
            float thr = 0.5f - level * 0.25f;
            if (!(r <= thr)) {
                // 2026-12-15 (iteration 219, EH findings C): unwind map order pos, vel2, vel (vel2 declared before vel, vel copy-constructed from body->vel); same bytes.
                Vec3 pos;
                Vec3 vel2;
                // 2026-12-24 (iteration 340): plain read, the volatile cast had no effect. Previous line: commit 2e8ec187.
                CarBody* bb = body;
                const float* trans = (const float*)&bb->position;
                const float* in = (const float*)&exhaustPos;
                const float* mat = bb->local.m;
                float* out = (float*)&pos;
                BODY_TRANSFORM();
                CarBody* body = this->body;
                Vec3 vel = body->vel;
                vel += body->PointVel(pos);
                vel2 = vel * 0.9f;
                float kk = (float)rand() * kInv32767 * 0.5f + level * 1.8f + 3.0f;
                vel2 -= body->Forward() * kk;
                vel2.y += ((float)rand() * kInv32767 + 1.0f) * 0.5f;
                vel2.x += (1.0f - (float)rand() * kInv32767 * 2.0f) * 0.9f;
                vel2.y += (1.0f - (float)rand() * kInv32767 * 2.0f) * 0.5f;
                vel2.z += (1.0f - (float)rand() * kInv32767 * 2.0f) * 0.9f;
                exhaust.Emit(&pos, &vel2, level, b, c);
            }
        }
        if (effectDetail > 1) {
            if (body->bestWork > 0.0f) {
                // 2026-12-15 (iteration 219): origin is constructed before dir in the original (unwind states 3 / 4).
                Vec3 origin;
                Vec3 dir;
                dir.x = body->workNormal.x;
                dir.y = body->workNormal.y;
                dir.z = body->workNormal.z;
                origin.x = body->workPos.x;
                origin.y = body->workPos.y;
                origin.z = body->workPos.z;
                sparks.Emit(&origin, &dir, b, c);
            } else {
                sparks.SpawnOne(a, b, c);
                sparks.SpawnOne(0.0f, b, c);
            }
        }
        Wheel* w = wheel; int* sp = wheelSurface;
        for (int i = 0; i < 4; i++, sp++, w++) {
            if (w->active) {
                int type = stageRef.stage->effect1[*sp];
                int effect = stageRef.stage->effect2[*sp];
                if (type) { dust.Spawn(type - 1, b, c, w, body); }
                if (effect) {
                    tyreSmoke.Spawn(effect - 1, b, c, w, body);
                    if (effectDetail == 2) { spray.Spawn(effect - 1, b, c, w, body); }
                }
            }
        }
    }
}


// FUNCTION: RALLYTROPHY 0x469e20
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::ClearDirt()
{
    for (int j = 0; j < 4; j++) {
        dirt[j] = 0;
    }
    RawVec4 zero(0, 0, 0, 0);
    for (unsigned int i = 0; i < dirtMaterials.size(); i++) {
        (RawVec4&)dirtMaterials[i]->factorColor = zero;
    }
}

// FUNCTION: RALLYTROPHY 0x469ea0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::UpdateDirt(float k)
{
    for (int i = 0; i < 4; i++) {
        if (wheel[i].active) {
            Stage* stage = stageRef.stage;
            int surface = wheelSurface[i];
            if (stage->splash[surface] > 0) {
                int idx = stage->splash[surface] - 1;
                const Vec3* vel = &body->vel;
                float m = (float)sqrt((float)fabs(wheel[i].lonSlipSpeed) + (float)fabs(wheel[i].latSlipSpeed)) * (1.0f / 6.0f);
                float speed = (float)sqrt(vel->x * vel->x + vel->y * vel->y + vel->z * vel->z);
                float w = speed * (1.0f / 60.0f) + m;
                if (*(int*)&w < 0) {
                    w = 0.0f;
                } else if (*(int*)&w > 0x3f800000) {
                    w = 1.0f;
                }
                w = w * stage->splashRate[idx] * k;
                dirt[idx] += w;
                for (int j = 0; j < 4; j++) {
                    if (j != idx) {
                        dirt[j] -= w;
                    }
                }
            }
        }
    }
    float sum = 0.0f;
    for (int n = 0; n < 4; n++) {
        if (dirt[n] <= 0.0f) {
            dirt[n] = 0.0f;
        } else {
            sum += dirt[n];
        }
    }
    if (sum > 1.0f) {
        float inv = 1.0f / sum;
        for (int n = 0; n < 4; n++) {
            dirt[n] *= inv;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x46a000
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Early-continue form: each arm leaves the pos scope on its own; read the track id into a local before the last call.
// Stamps a tyre mark for each wheel on a marked surface whose slip exceeds 2.5, or ends its mark.
// History: analysis/history/car_render.md
// 2026-12-20 (iteration 280): the CarBody and the Car's Wheels (EmitBody / EmitWheel retired); previous lines: commit 9fed5b1.
void Car::UpdateTyreTracks()
{
    for (int i = 0; i < 4; i++) {
        int surf = wheelSurface[i];
        if (!wheel[i].active || !stageRef.stage->skidmark[surf]) {
            skid[i].AddSegment(0, &hitPoint[i], &body->Right(), 0.0f, 0);
            continue;
        }
        Vec3 pos;
        const float* trans = (const float*)&body->position;
        const float* mat = body->local.m;
        const float* in = (const float*)&wheel[i].position;
        float* out = (float*)&pos;
        BODY_TRANSFORM();
        pos -= hitPoint[i] * (tireRadius - 0.015f);
        float slip = wheel[i].combinedSlip;
        if (slip < 2.5f) {
            skid[i].AddSegment(0, &hitPoint[i], &body->Right(), 0.0f, 0);
            continue;
        }
        float alpha = (slip - 2.5f) * 0.1f;
        if (alpha > 1.0f) {
            alpha = 1.0f;
        }
        int mark = stageRef.stage->skidmark[surf];
        skid[i].AddSegment(&pos, &hitPoint[i], &body->Right(), alpha, mark);
    }
}

// FUNCTION: RALLYTROPHY 0x46a200
// Color is default-constructed (EH state 2) and assigned afterwards; Color color(0xffffffff) stores the
// value before the state byte.
void Car::DrawGauges()
{
    // 2026-12-20 (iteration 278): the three textures are the Game's overlay Sprites (indicators 0x1390fc, gearFonts 0x139100, meters
    // 0x139104: the GaugeTextures view of DAT_0056b0c8) and the Car's metersKmh / metersMph Sprites; vf35 selects them. Old lines:
#if 0
#define TEX ((GaugeTextures*)DAT_0056b0c8)
    int base;
    if (!DAT_00501310) {
        base = TEX->plain;
    } else if (DAT_00501300[0]) {
        base = metersMph;
    } else {
        base = metersKmh;
    }
    int needles = TEX->needles;
    int gear = TEX->gear;
#endif
    Sprite* base;
    if (!g_options.gaugesEnabled) {
        base = g_game->meters;
    } else if (g_options.imperialUnits) {
        base = meters[1];
    } else {
        base = meters[0];
    }
    Sprite* needles = g_game->indicators;
    Sprite* gear = g_game->gearFonts;
    Vec2 pos[4];
    Vec2 uv[4];
    Color color;
    color.value = 0xffffffff;
    float sx, sy, fh, fw;
    int iw = g_renderDevice->m_width;
    fw = (float)iw;
    int ih = g_renderDevice->m_height;
    fh = (float)ih;
    sx = fw / 1024.0f;
    sy = fh * (1.0f / 768.0f); // 2026-12-24 (iteration 345): the shared literal 0x4e1354. Previous lines: commit e4b59d99.
    pos[0].x = pos[3].x = sx * dashPos.x;
    pos[1].x = pos[2].x = (dashPos.x + 256.0f) * sx;
    pos[0].y = pos[1].y = sy * dashPos.y;
    pos[2].y = pos[3].y = (256.0f + dashPos.y) * sy;
    // 2026-12-20 (iteration 278): the RenderDevice takes the Sprite (RaceDeviceSlots retired) (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture((void*)base);`: commit d3332be).
    g_renderDevice->SetMaterial(base);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawRect(pos, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawRect(pos, color, 1.0f, 1.0f);
    int ge = drivetrain.GetEngagedGear() + 1;
    uv[0].y = uv[1].y = 0.0f;
    uv[2].y = uv[3].y = 1.0f;
    uv[0].x = uv[3].x = (float)0.125f * ge;
    uv[1].x = uv[2].x = uv[3].x + 0.125f;
    pos[0].x = pos[3].x = overlayGearLocation[0];
    pos[0].y = pos[1].y = overlayGearLocation[1];
    pos[1].x = pos[2].x = overlayGearLocation[0] + 16.0f;
    pos[2].y = pos[3].y = 32.0f + overlayGearLocation[1];
    float tx = dashPos.x;
    float ty = dashPos.y;
    int i;
    tx *= sx;
    ty *= sy;
    for (i = 0; i < 4; ++i) {
        pos[i].x *= sx;
        pos[i].y *= sy;
        pos[i].x += tx;
        pos[i].y += ty;
    }
    // 2026-12-20 (iteration 278): the RenderDevice takes the Sprite (RaceDeviceSlots retired) (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture((void*)gear);`: commit d3332be).
    g_renderDevice->SetMaterial(gear);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(pos, uv, color, 1.0f, 1.0f);
    if (!g_options.gaugesEnabled) {
        return;
    }
    {
        Vec3* vel = &body->vel;
        float speed = (float)sqrt(vel->x * vel->x + vel->y * vel->y + vel->z * vel->z) * 3.6f / overlaySpeedMax;
        if (*(int*)&speed < 0) {
            speed = 0.0f;
        } else if (*(int*)&speed > 0x3f800000) {
            speed = 1.0f;
        }
        RotateQuad((float*)pos, 0.78539819f, speed, overlaySpeedSize.x * 0.5f, overlaySpeedSize.y - overlaySpeedSize.z, overlaySpeedSize.z);
        for (i = 0; 4 > i; ++i) {
            pos[i].x *= sx;
            pos[i].y *= sy;
            pos[i].x += (dashPos.x + overlaySpeedLocation[0]) * sx;
            pos[i].y += (overlaySpeedLocation[1] + dashPos.y) * sy;
        }
        uv[0].x = uv[3].x = 0.0f;
        uv[1].x = uv[2].x = 1.0f;
        uv[0].y = uv[1].y = 0.0f;
        uv[2].y = uv[3].y = 0.5f;
        // 2026-12-20 (iteration 278): the RenderDevice takes the Sprite (RaceDeviceSlots retired) (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture((void*)needles);`: commit d3332be).
        g_renderDevice->SetMaterial(needles);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad(pos, uv, color, 1.0f, 1.0f);
        float rpm = drivetrain.GetSmoothedRpm() / overlayRpmMax;
        if (*(int*)&rpm < 0) {
            rpm = 0.0f;
        } else if (*(int*)&rpm > 0x3f800000) {
            rpm = 1.0f;
        }
        RotateQuad((float*)pos, 0.78539819f, rpm, 0.5f * overlayRpmSize.x, overlayRpmSize.y - overlayRpmSize.z, overlayRpmSize.z);
        for (i = 0; i < 4; i++) {
            pos[i].x *= sx;
            pos[i].y *= sy;
            pos[i].x += (overlayRpmLocation[0] + dashPos.x) * sx;
            pos[i].y += (overlayRpmLocation[1] + dashPos.y) * sy;
        }
        uv[0].x = uv[3].x = 0.0f;
        uv[1].x = uv[2].x = 1.0f;
        uv[0].y = uv[1].y = 0.5f;
        uv[2].y = uv[3].y = 1.0f;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad(pos, uv, color, 1.0f, 1.0f);
    }
}

// FUNCTION: RALLYTROPHY 0x46a790
// Corners of a needle quad rotated about its pivot: half width a, lengths b (forward) and c (back).
void RotateQuad(float* out, float base, float fraction, float a, float b, float c)
{
    float angle = (base + 3.1415927f) - (base + base + 3.1415927f) * fraction;
    float cs = (float)cos(angle);
    float sn = -(float)sin(angle);
    out[0] = sn * a - cs * c;
    out[1] = -(sn * c) - cs * a;
    out[2] = cs * b + sn * a;
    out[3] = sn * b - cs * a;
    out[4] = cs * b - sn * a;
    out[5] = sn * b + cs * a;
    out[6] = -(cs * c) - sn * a;
    out[7] = cs * a - sn * c;
}

// FUNCTION: RALLYTROPHY 0x46a850
void Car::FlushMessageQueue()
{
    queue.Draw(raceTime);
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x46a870
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x46a890
// SYMBOL: _$E22
