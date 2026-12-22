// Race-mode base class RaceMode (0x4856e0-0x48f12f, vtable 0x4e2520): the
// abstract race mode the single-player and network modes derive from. See
// analysis/racemode-base.md for the function map. Types are in
// include/unk_481390.h (shared with the network race module).
// LapString (0x487b50) calls std::string internals that VC6 declares private.
// 2026-12-14 (iteration 158): the private->public hack covers only <xstring> (the std::string members LapString needs).
// <string> is then included normally: its <istream>/<xlocale> chain instantiates std::ctype<unsigned short>::id, which
// gives the module-end guard-bit + atexit(empty dtor 0x402c90) pair at 0x48f100/0x48f120. With the hack around the
// whole of <string> that instantiation was suppressed, which is why the pair used to be kept as assembly.
// 2026-12-14 (iteration 185): hack kept; no public std::string call reproduces the out-of-line _Grow/_Eos/_Split calls (see analysis/NOTES.md).
#define private public
#include "nullstr.h"
#include <xstring>
#undef private
#include <string>
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_404100.h"
#include "unk_450ee0.h"
#include "unk_44ea60.h"
// 2026-12-15 (iteration 241): DAT_0056b0c8 is the Game (was the GameView view): the Game class and its remaining prerequisite headers.
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_4303e0.h"
#include "stage_record.h"
#include "model_triangle_cache.h"
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

// File-scope screen positions (original: 11 init/atexit pairs at
// 0x4856e0-0x485a2b). A pair is a wrapper (_$E), the initialiser, the atexit
// registration and an empty destructor thunk.
class ScreenPoint {
public:
    ScreenPoint(float px, float py) { x = px; y = py; }
    ~ScreenPoint() {}
    float x, y;
};
ScreenPoint DAT_00565488(710.0f, 10.0f);
ScreenPoint DAT_00565480(890.0f, 10.0f);
ScreenPoint DAT_00565478(512.0f, 0.0f);
ScreenPoint DAT_00565470(512.0f, 64.0f);
ScreenPoint DAT_00565468(0.0f, 0.0f);
ScreenPoint DAT_00565460(512.0f, 256.0f);
ScreenPoint DAT_00565458(512.0f, 179.0f);
ScreenPoint DAT_00565450(0.0f, 0.0f);
ScreenPoint DAT_00565448(1024.0f, 768.0f);

// Menu entry colours (0x565444, 0x56543c): static data members, hence the guarded destructors.
struct MenuColors {
    static Color selected;
    static Color normal;
};
Color MenuColors::selected(0xffeaf1f7);
Color MenuColors::normal(0xff000000);

// FUNCTION: RALLYTROPHY 0x4859c0
// SYMBOL: _$E65
typedef void Generated_4859c0();

// FUNCTION: RALLYTROPHY 0x4859d0
// SYMBOL: _$E68
typedef void Generated_4859d0();

// FUNCTION: RALLYTROPHY 0x485a10
// SYMBOL: _$E71
typedef void Generated_485a10();

// FUNCTION: RALLYTROPHY 0x485a20
// SYMBOL: _$E73
typedef void Generated_485a20();

// Cursor position temporary of the race options menu: HudPoint with an inline (x, y) constructor. Kept local to
// this file: adding the constructor to HudPoint itself changes SnowFall::SnowFall (0x474c50) by 4 bytes.
// 2026-12-19 (iteration 275): HudPoint is Vec2, whose (x, y) constructor this is: RM_Pt retired (OptionsMenu builds a Vec2). Old text:
#if 0
class RM_Pt : public HudPoint {
public:
    RM_Pt(float a, float b) { x = a; y = b; }
};
#endif

// FUNCTION: RALLYTROPHY 0x485f60
// Adds a player to the race; a local player is also entered in the local list.
void RaceMode::AddPlayer(Player* player)
{
    m_players.push_back(player);
    if (player->local) {
        m_localPlayers.push_back(player);
        m_localPlayer = player;
    }
}

// HudPoint (2D point with copy constructor and empty destructor) is in unk_481390.h.

// A HUD rectangle (0x14 bytes): corners and an enabled flag.
// 2026-12-15 (iteration 206): the file-local UIRect is gone (the same class is in include/unk_450ee0.h). Old text:
// class UIRect {
// public:
//     UIRect(HudPoint topLeft, HudPoint bottomRight)   // 0x4390a0
//     {
//         left = topLeft.x;
//         top = topLeft.y;
//         right = bottomRight.x;
//         bottom = bottomRight.y;
//         enabled = 1;
//     }
//     ~UIRect();                                     // 0x48e660 (empty, called out of line)
//     HudPoint GetTopLeft();                         // 0x4243d0 (returns through a hidden pointer)
//     HudPoint GetBottomRight();                     // 0x4243f0
//     int Contains(HudPoint point);                  // 0x4390d0: point in screen pixels
//     float left, top, right, bottom;
//     int enabled;
// };

// FUNCTION: RALLYTROPHY 0x485bb0
// The volatile running store preserves the target's LoadOverlays receiver setup order; exact 456-byte match.
RaceMode::RaceMode()
{
    unk240 = 0;
    unk23c = -1;
    unk248 = 0;
    m_ghost = 0;
    unk7ac = -1;
    unk28 = 1;
    unk2c = 1;
    m_camera = 0;
    m_time = -3000;
    intro = 1;
    frozen = 1;
    unk44 = 0;
    unk54 = 0;
    m_stage = 0;
    m_barsLeft = 0;
    m_bars = 0;
    m_cursor = 0;
    m_localPlayer = 0;
    running = 0;
    held = 0;
    m_image = 0;
    LoadOverlays();
    unk244 = 0;
    BuildHud();
    m_sprite254.unk28 = 1;
    m_sprite254.unk20 = 2;
    m_sprite254.unk30 = 1;
    m_sprite254.unk24 = 2;
    m_sprite254.unk18 = 5;
    m_sprite254.unk1c = 6;
    m_sprite254.unk40[0] = 0.0f;
    m_sprite254.unk40[1] = 0.0f;
    m_sprite254.unk40[2] = 0.0f;
    m_sprite254.unk40[3] = 128.0f;
    m_sprite254.unk60[0] = 0.0f;
    m_sprite254.unk60[1] = 0.0f;
    m_sprite254.unk60[2] = 0.0f;
    m_sprite254.unk60[3] = 0.0f;
    m_sprite254.unk70[0] = 0.0f;
    m_sprite254.unk70[1] = 0.0f;
    m_sprite254.unk70[2] = 0.0f;
    m_sprite254.unk70[3] = 0.0f;
    m_sprite254.unk50[0] = 0.0f;
    m_sprite254.unk50[1] = 0.0f;
    m_sprite254.unk50[2] = 0.0f;
    m_sprite254.unk50[3] = 0.0f;
    m_sprite254.unk98 = 15;
}

// FUNCTION: RALLYTROPHY 0x485da0
RaceMode::~RaceMode()
{
    if (m_ghost) {
        delete m_ghost;
    }
    if (m_cursor) {
        delete m_cursor->texture;
        delete m_cursor;
    }
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player) {
            delete player;
        }
    }
    delete m_stage;
    FreeSprites();
    for (unsigned int j = 0; j < m_ui.size(); j++) {
        delete m_ui[j];
    }
    m_ui.resize(0);
}

#pragma auto_inline(off)
UIRect::~UIRect() {}
#pragma auto_inline(on)

static inline void RM_Quad(float* v, float f)
{
    v[0] = f;
    v[1] = f;
    v[2] = f;
    v[3] = f;
}

// FUNCTION: RALLYTROPHY 0x486240
// The colour/scale quads are an inline four-store helper (as in G4_Quad); that is what hoists the next `push` of the allocation size.
// Loads the cursor, the on-screen bar sprites, the replay buttons and the in-game image.
void RaceMode::LoadOverlays()
{
    m_cursor = new Sprite("MouseCursor");
    m_cursor->texture = new Texture("data/menu/MouseCursor.tga", 0x45, 1);
    m_cursor->texture->Upload(DAT_0056b0ac);
    m_cursor->unk9c = 2;
    m_cursor->unk98 = 15;
    m_cursor->unk18 = 5;
    RM_Quad(m_cursor->unk60, 1.0f);
    m_cursor->unk1c = 6;
    RM_Quad(m_cursor->unk40, 1.0f);
    m_cursor->unk24 = 2;

    m_bars = new Sprite("OnScreenBars");
    m_bars->texture = new Texture("data/global/overlay/onscreenbars.tga", 0x45, 1);
    m_bars->texture->Upload(DAT_0056b0ac);
    m_bars->unk9c = 6;
    m_bars->unk98 = 15;
    m_bars->unk18 = 5;
    RM_Quad(m_bars->unk60, 1.0f);
    m_bars->unk1c = 6;
    RM_Quad(m_bars->unk40, 1.0f);
    m_bars->unk24 = 2;

    m_barsLeft = new Sprite("OnScreenBarsLeft");
    m_barsLeft->texture = new Texture("data/global/overlay/onscreenbarleft.tga", 0x45, 1);
    m_barsLeft->texture->Upload(DAT_0056b0ac);
    m_barsLeft->unk9c = 6;
    m_barsLeft->unk98 = 15;
    m_barsLeft->unk18 = 5;
    RM_Quad(m_barsLeft->unk60, 1.0f);
    m_barsLeft->unk1c = 6;
    RM_Quad(m_barsLeft->unk40, 1.0f);
    m_barsLeft->unk24 = 2;

    m_replaySprite.texture = new Texture("data/extras/replaybuttons.tga", 0x41, 1);
    m_replaySprite.texture->Upload(DAT_0056b0ac);
    RM_Quad(m_replaySprite.unk60, 1.0f);
    m_replaySprite.unk9c = 2;
    m_replaySprite.unk98 = 15;
    RM_Quad(m_replaySprite.unk40, 1.0f);
    m_replaySprite.unk18 = 5;
    m_replaySprite.unk1c = 6;
    m_replaySprite.unk24 = 2;
    m_replaySprite.unk20 = 2;

    m_image = new LoadingScreen(DAT_0056b0ac, "data/extras/ImageInGame.tga", 1, 1); // 2026-12-16 (iteration 246): was OverlayImage / SetGrid
    m_image->SetBlend(5, 6);
}

// FUNCTION: RALLYTROPHY 0x48ee60
// Builds the HUD rectangles (four list rows and three buttons).
void RaceMode::BuildHud()
{
    HudPoint topLeft;
    HudPoint bottomRight;
    UIRect* rect;
    for (int i = 0; i < 4; i++) {
        topLeft.x = 127.0f;
        topLeft.y = (float)i * 43.0f + 223.0f;
        bottomRight.x = 1047.0f;
        bottomRight.y = (float)(i + 1) * 43.0f + 223.0f;
        rect = new UIRect(topLeft, bottomRight);
        m_ui.push_back(rect);
    }
    topLeft.x = 127.0f;
    bottomRight.x = 547.0f;
    topLeft.y = 617.0f;
    bottomRight.y = 660.0f;
    rect = new UIRect(topLeft, bottomRight);
    m_ui.push_back(rect);
    topLeft.x = 600.0f;
    bottomRight.x = 642.0f;
    topLeft.y = 0.0f;
    bottomRight.y = 600.0f;
    rect = new UIRect(topLeft, bottomRight);
    m_ui.push_back(rect);
    topLeft.x = 900.0f;
    bottomRight.x = 942.0f;
    topLeft.y = 0.0f;
    bottomRight.y = 600.0f;
    rect = new UIRect(topLeft, bottomRight);
    m_ui.push_back(rect);
}

// FUNCTION: RALLYTROPHY 0x48e630
int RaceMode::Slot13(Player* player)
{
    int result = 0;
    Car* car = player->car;
    if (car) {
        car->RespawnAtCheckpoint(3);
        result = 1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x48e650
// Whether a player takes part in the race (active).
int RaceMode::Slot14(Player* player)
{
    return player->active;
}

// FUNCTION: RALLYTROPHY 0x48e660
// Empty default; the linker folds the identical empty slots 3, 6, 8, 9, 15,
// 16 and 17 (and other empty functions) into this body.
void RaceMode::Lock()
{
}

// FUNCTION: RALLYTROPHY 0x48e670
bool RaceMode::Slot7()
{
    return true;
}

// FUNCTION: RALLYTROPHY 0x4890b0
// Empty default for slot 12; slots 28 and 29 fold into it.
void RaceMode::SendGrid(int newRace)
{
}

// FUNCTION: RALLYTROPHY 0x4890c0
// Default for slot 25; slot 26 folds into it.
int RaceMode::IsJoined()
{
    return 1;
}

// FUNCTION: RALLYTROPHY 0x4890d0
void RaceMode::SendStartTimes()
{
    unk44 = 1;
}

extern float DAT_005012f8;             // draw distance for the ghost fade

// FUNCTION: RALLYTROPHY 0x488aa0
// Per-car setup pass; also fades the ghost car with its distance to the view.
// One FUN_00468c70 call after the if/else (VC6 duplicates it); the volatile reads and the volatile store of r stay.
// History: analysis/history/unk_4856e0.md
// 2026-12-18 (iteration 267): `a` is the DrawContext (BuildVisibleParts adds the bodies to its roots). Old lines:
#if 0
void RaceMode::DrawSetup(int a, Camera* view)   // 2026-12-15 (iteration 236): was ViewPoint* (the Camera)
                car->BuildVisibleParts(a);
#endif
void RaceMode::DrawSetup(DrawContext* context, Camera* view)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->roundState != 3 && Slot14(player)) {
            Car* car = player->car;
            if (car) {
                if (player->flagged) {
                    car->SetMaterialMode(1);
                    car->SetBodyAlpha(0.25f);
                } else {
                    car->SetMaterialMode(0);
                }
                car->BuildVisibleParts(context);
            }
        }
    }
    m_ghostVisible = 0;
    if (m_ghost && running) {
        Car* car = m_ghost->car;
        int expiry = car->recorder.lastTime;
        if (m_time < expiry) {
            Vec3 d = view->position;
            Vec3* pos = &car->body->position;
            d -= *pos;
            double range = DAT_005012f8 * 1.5;
            float xx = d.x * d.x;
            float S = d.z * d.z + d.y * d.y + xx;
            if (range * range > S && S > 100.0f) {
                float y = *(volatile float*)&d.y, z = *(volatile float*)&d.z;
                float sq = (float)sqrt(y * y + z * z + xx);
                float r;
                *(volatile float*)&r = ((float)(int)sq - 10.0f) * 0.02f;
                car->SetBodyAlpha(r);
                m_ghostVisible = 1;
                car->BuildVisibleParts(context);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x488c70
// DrawSetup, skipping one car. Same form as 0x488aa0.
// 2026-12-18 (iteration 267): `a` is the DrawContext. Old lines:
#if 0
void RaceMode::DrawSetupExcept(int a, Camera* view, Car* skip)   // 2026-12-15 (iteration 236): was ViewPoint* (the Camera)
                car->BuildVisibleParts(a);
#endif
void RaceMode::DrawSetupExcept(DrawContext* context, Camera* view, Car* skip)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->roundState != 3 && Slot14(player)) {
            Car* car = player->car;
            if (car && car != skip) {
                if (player->flagged) {
                    car->SetMaterialMode(1);
                    car->SetBodyAlpha(0.25f);
                } else {
                    car->SetMaterialMode(0);
                }
                car->BuildVisibleParts(context);
            }
        }
    }
    m_ghostVisible = 0;
    if (m_ghost && running) {
        Car* car = m_ghost->car;
        int expiry = car->recorder.lastTime;
        if (m_time < expiry) {
            Vec3 d = view->position;
            Vec3* pos = &car->body->position;
            d -= *pos;
            double range = DAT_005012f8 * 1.5;
            float xx = d.x * d.x;
            float S = d.z * d.z + d.y * d.y + xx;
            if (range * range > S && S > 100.0f) {
                float y = *(volatile float*)&d.y, z = *(volatile float*)&d.z;
                float sq = (float)sqrt(y * y + z * z + xx);
                float r;
                *(volatile float*)&r = ((float)(int)sq - 10.0f) * 0.02f;
                car->SetBodyAlpha(r);
                m_ghostVisible = 1;
                car->BuildVisibleParts(context);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x488e50
// 2026-12-18 (iteration 267): `a` is the DrawContext, `b` the Camera and `c` the frame time; the cars take (view, context, dt). Old lines:
#if 0
void RaceMode::DrawCars(int a, int b, int c)
                car->DrawCar(b, a, c, viewer);
        m_ghost->car->DrawCar(b, a, c, 0);
#endif
void RaceMode::DrawCars(DrawContext* context, Camera* view, int dt)
{
    Car* viewer = m_localPlayer->car;
    if (held) {
        viewer = 0;
    }
    for (unsigned int i = 0; i < m_players.size(); i++) {
        if (m_players[i]->roundState != 3 && Slot14(m_players[i])) {
            Car* car = m_players[i]->car;
            if (car) {
                car->DrawCar(view, context, dt, viewer);
            }
        }
    }
    if (m_ghostVisible) {
        m_ghost->car->DrawCar(view, context, dt, 0);
    }
}

// FUNCTION: RALLYTROPHY 0x488ef0
// 2026-12-18 (iteration 265): the view is the Camera `view` (was `int b`); the cars' UpdateLighting takes it. Old line:
#if 0
void RaceMode::DrawShadows(int a, int b)
#endif
// 2026-12-18 (iteration 266): the context `a` is the DrawContext (Car::SunFactor reads its roots). Old line:
#if 0
void RaceMode::DrawShadows(int a, Camera* view)
#endif
void RaceMode::DrawShadows(DrawContext* context, Camera* view)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->roundState != 3 && Slot14(m_players[i])) {
            Car* car = m_players[i]->car;
            if (car) {
                car->UpdateLighting(view, context);
            }
        }
    }
    if (m_ghostVisible) {
        m_ghost->car->UpdateLighting(view, context);
    }
}

// FUNCTION: RALLYTROPHY 0x488f70
// 2026-12-18 (iteration 267): `a` is the DrawContext and `b` the Camera; the cars take (view, context). Old lines:
#if 0
void RaceMode::DrawLights(int a, int b)
                car->RenderShadow(b, a);
#endif
void RaceMode::DrawLights(DrawContext* context, Camera* view)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->roundState != 3 && Slot14(m_players[i])) {
            Car* car = m_players[i]->car;
            if (car) {
                car->RenderShadow(view, context);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x488fd0
// 2026-12-18 (iteration 267): `a` is the DrawContext and `b` the Camera. Old lines:
#if 0
void RaceMode::DrawLightsExcept(int a, int b, Car* skip)
                car->RenderShadow(b, a);
#endif
void RaceMode::DrawLightsExcept(DrawContext* context, Camera* view, Car* skip)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->roundState != 3 && Slot14(m_players[i])) {
            Car* car = m_players[i]->car;
            if (car && car != skip) {
                car->RenderShadow(view, context);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x489030
// 2026-12-18 (iteration 265): the view is the Camera `view` (was `int b`). Old line:
#if 0
void RaceMode::DrawShadowsExcept(int a, int b, Car* skip)
#endif
// 2026-12-18 (iteration 266): the context `a` is the DrawContext. Old line:
#if 0
void RaceMode::DrawShadowsExcept(int a, Camera* view, Car* skip)
#endif
void RaceMode::DrawShadowsExcept(DrawContext* context, Camera* view, Car* skip)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->roundState != 3 && Slot14(m_players[i])) {
            Car* car = m_players[i]->car;
            if (car && car != skip) {
                car->UpdateLighting(view, context);
            }
        }
    }
    if (m_ghostVisible) {
        m_ghost->car->UpdateLighting(view, context);
    }
}

// FUNCTION: RALLYTROPHY 0x485a50
int CompareByStageTime(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    if (left->GetStageTime() > right->GetStageTime()) {
        return 1;
    }
    if (left->GetStageTime() < right->GetStageTime()) {
        return -1;
    }
    return strcmp(left->name, right->name);
}

// FUNCTION: RALLYTROPHY 0x485ad0
int CompareByTotal(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    int leftTotal = 0;
    int rightTotal = 0;
    for (int i = 0; i < left->resultCount; i++) {
        leftTotal += left->results[i];
        rightTotal += right->results[i];
    }
    if (rightTotal < leftTotal) {
        return 1;
    }
    if (leftTotal < rightTotal) {
        return -1;
    }
    return strcmp(left->name, right->name);
}

// FUNCTION: RALLYTROPHY 0x485b50
int CompareBy1a54(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    if (right->unk1a54 < left->unk1a54) {
        return -1;
    }
    if (left->unk1a54 < right->unk1a54) {
        return 1;
    }
    return strcmp(left->name, right->name);
}

// FUNCTION: RALLYTROPHY 0x486130
void RaceMode::AttachStage(Stage* stage)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        if (m_players[i]->roundState != 3) {
            m_players[i]->CreateCar();
            m_players[i]->car->AttachStage(stage, 0);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x486180
void RaceMode::CreateStage(int a, int b)
{
    m_stage = new Stage(unk28, unk2c, a, b);
    AttachStage(m_stage);
}

// FUNCTION: RALLYTROPHY 0x486200
void RaceMode::StopRecorders()
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        if (car) {
            car->SetReplayMode(0);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x486590
void RaceMode::FreeSprites()
{
    if (m_bars) {
        delete m_bars->texture;
        delete m_bars;
    }
    if (m_barsLeft) {
        delete m_barsLeft->texture;
        delete m_barsLeft;
    }
    if (m_replaySprite.texture) {
        delete m_replaySprite.texture;
        m_replaySprite.texture = 0;
    }
    delete m_image;
    m_bars = 0;
    m_image = 0;
}

// FUNCTION: RALLYTROPHY 0x486620
void RaceMode::DeleteStage()
{
    delete m_stage;
    m_stage = 0;
}

// FUNCTION: RALLYTROPHY 0x486650
void RaceMode::ReloadModels(int a)
{
    if (m_stage) {
        m_stage->ReloadModels(a);
    }
    for (unsigned int i = 0; i < m_players.size(); i++) {
        if (m_players[i]->roundState != 3) {
            m_players[i]->car->ReloadTextures(a);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48dde0
void RaceMode::DeleteGhost()
{
    delete m_ghost;
    m_ghost = 0;
}

// FUNCTION: RALLYTROPHY 0x48e680
void RaceMode::Slot10(int a, int b)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && player->roundState != 3) {
            car->SaveSnapshot(a);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48e6d0
void RaceMode::Slot11(int a, int b)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && player->roundState != 3) {
            car->RestoreSnapshot(a);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48e720
void RaceMode::StartSounds()
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && Slot14(player) && player->roundState != 2) {
            car->StartSounds();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48e770
void RaceMode::StopSounds()
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && player->roundState != 2) {
            car->StopSounds();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48e7b0
void RaceMode::UpdateSounds(int a)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && Slot14(player) && player->roundState != 2) {
            car->UpdateSounds(a);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48e800
// 2026-12-15 (iteration 240): was the free `int __stdcall GetTyreDynamicsId(int a, int b)`; the callers pass the RaceMode in ecx.
int RaceMode::GetTyreDynamicsId(int rally, int stage)
{
    return DAT_004ff068[rally * 10 + stage];
}

// FUNCTION: RALLYTROPHY 0x48e820
int RaceMode::GetStageValue()
{
    return DAT_004ff130[unk28 * 10 + unk2c];
}

// FUNCTION: RALLYTROPHY 0x48e4c0
// Draws the 32x32 quad (uv inset 0.01) of the sprite at +0x250.
// Order: SetQuad first, then the point-view position block, colour last (as 0x48eb20).
// History: analysis/history/unk_4856e0.md
void RaceMode::DrawCursor(HudPoint mouse)
{
    Vec2 uv[4]; Vec2 position[4]; Color color;
    // 2026-12-19 (iteration 275): HudPoint is Vec2 (previous line `Vec2* p = (Vec2*)&mouse;`: commit 495f1c4).
    Vec2* p = &mouse;
    SetQuad(uv, 0.01f, 0.01f, 0.99f, 0.99f);
    position[0] = *p;
    position[1].y = p->y;
    position[2].x = position[1].x = p->x + DAT_0056aea8 * 32.0f;
    position[3].y = position[2].y = p->y + DAT_0056aeac * 32.0f;
    position[3].x = p->x;
    color.value = 0xffffffff;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(m_cursor);`: commit f85f30c).
    DAT_0056b0ac->vf35(m_cursor);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x48e840
// Draws one 1/8-wide glyph cell of the HUD texture (flag selects the right half).
// The x, y arguments are read as one Vec2 (struct copy into position[0]).
// History: analysis/history/unk_4856e0.md
void RaceMode::DrawSliderLeft(float x, float y, float w, float h, Color color, int flag)
{
    Vec2 uv[4];
    Vec2 position[4];
    float v = flag ? 0.25f : 0.0f;
    uv[0].x = uv[3].x = v;
    uv[1].x = uv[2].x = v + 0.125f;
    uv[0].y = uv[1].y = 0.5f;
    uv[2].y = uv[3].y = 0.75f;
    Vec2* p = (Vec2*)&x; // the x, y arguments read as one point
    position[0] = *p;
    position[1].y = p->y;
    position[2].x = position[1].x = p->x + w;
    position[3].x = p->x;
    position[3].y = position[2].y = p->y + h;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(DAT_0056b0c8->GetMenuItems());`: commit f85f30c).
    DAT_0056b0ac->vf35(DAT_0056b0c8->GetMenuItems());
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x48e9b0
// Mirror cell of 0x48e840: uv + 0.125 (double) .. + 0.25. Same point-view form.
void RaceMode::DrawSliderRight(float x, float y, float w, float h, Color color, int flag)
{
    Vec2 uv[4];
    Vec2 position[4];
    float v = flag ? 0.25f : 0.0f;
    uv[0].x = uv[3].x = v + 0.125;
    uv[1].x = uv[2].x = v + 0.25f;
    uv[0].y = uv[1].y = 0.5f;
    uv[2].y = uv[3].y = 0.75f;
    Vec2* p = (Vec2*)&x; // the x, y arguments read as one point
    position[0] = *p;
    position[1].y = p->y;
    position[2].x = position[1].x = p->x + w;
    position[3].x = p->x;
    position[3].y = position[2].y = p->y + h;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(DAT_0056b0c8->GetMenuItems());`: commit f85f30c).
    DAT_0056b0ac->vf35(DAT_0056b0c8->GetMenuItems());
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x48eb20
// Draws the bar: full strip, then the part scaled by n.
// SetQuad first, then the point-view position block (struct copy of x, y), colour last.
// History: analysis/history/unk_4856e0.md
void RaceMode::DrawSliderBar(float x, float y, float w, float h, int n)
{
    Vec2 uv[4]; Vec2 position[4]; Color color;
    Vec2* p = (Vec2*)&x;
    SetQuad(uv, 0.0f, 0.0f, 1.0f, 0.25f);
    position[0] = *p;
    position[1].y = p->y;
    position[2].x = position[1].x = p->x + w;
    position[3].y = position[2].y = p->y + h;
    position[3].x = p->x;
    color.value = 0xffffffff;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(DAT_0056b0c8->GetMenuItems());`: commit f85f30c).
    DAT_0056b0ac->vf35(DAT_0056b0c8->GetMenuItems());
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
    uv[0].y = uv[1].y = 0.25f;
    uv[2].y = uv[3].y = 0.5f;
    float t = (n * 2.24f + 16.0f) * 0.00390625f;
    uv[1].x = uv[2].x = t;
    position[1].x = position[2].x = t * w + x;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x48ecf0
void RaceMode::DrawSlider(float x, float y, int a, int b)
{
    Color color(0xffffffff);
    float w = DAT_0056aea8 * 32.0f;
    float h = DAT_0056aeac * 32.0f;
    DrawSliderLeft(x, y, w, h, color, b && a > 0);
    DrawSliderBar(x + w, y, DAT_0056aea8 * 300.0f - w, DAT_0056aeac * 32.0f, a);
    DrawSliderRight(DAT_0056aea8 * 300.0f + x, y, w, h, color, b && a < 100);
}

// FUNCTION: RALLYTROPHY 0x48ee00
void RaceMode::AdjustVolume(int* value, int delta)
{
    *value += delta;
    if (*value < 0) {
        *value = 0;
        DAT_0056b0c8->soundLimit.Play();
    } else if (*value > 100) {
        *value = 100;
        DAT_0056b0c8->soundLimit.Play();
    } else {
        DAT_0056b0c8->soundMove.Play();
    }
}

// FUNCTION: RALLYTROPHY 0x487200
// Draws the m_bars image; the quad corners are stored in order, not via SetQuad.
void RaceMode::DrawBars()
{
    float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    Vec2 uv[4];
    Vec2 position[4];
    float x = DAT_00565478.x * sx; float y = DAT_00565478.y * sy; float w = DAT_00565470.x * sx; float h = DAT_00565470.y * sy;
    position[0].x = x; position[0].y = y;
    position[1].x = x + w; position[1].y = y;
    position[2].x = x + w; position[2].y = y + h;
    position[3].x = x; position[3].y = y + h;
    SetQuad(uv, 0.0f, 0.0f, 1.0f, 1.0f);
    Color color(0xffffffff);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(m_bars);`: commit f85f30c).
    DAT_0056b0ac->vf35(m_bars);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4873b0
// Same as 0x487200 with DAT_00565460 and m_barsLeft.
void RaceMode::DrawBarsLeft()
{
    float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    Vec2 uv[4];
    Vec2 position[4];
    float x = DAT_00565468.x * sx; float y = DAT_00565468.y * sy; float w = DAT_00565460.x * sx; float h = DAT_00565460.y * sy;
    position[0].x = x; position[0].y = y;
    position[1].x = x + w; position[1].y = y;
    position[2].x = x + w; position[2].y = y + h;
    position[3].x = x; position[3].y = y + h;
    SetQuad(uv, 0.0f, 0.0f, 1.0f, 1.0f);
    Color color(0xffffffff);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(m_barsLeft);`: commit f85f30c).
    DAT_0056b0ac->vf35(m_barsLeft);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x487b30
int FormatHudText(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    return vsprintf(DAT_0056541c, format, args);
}

// FUNCTION: RALLYTROPHY 0x4885a0
// Formats a split difference as "+MM:SS:hh". Written with a running index: with constant offsets the compiler hoists
// the ':' and terminator stores to the top (the original stores them in place between the divisions).
void FormatSplitTime(int time, char* text)
{
    int i = 1;
    text[0] = time >= 0 ? '+' : '-';
    if (time < 0)
        time = -time;
    int minutes = time / 60000;
    text[i++] = minutes / 10 % 10 + '0';
    text[i++] = minutes % 10 + '0';
    text[i++] = ':';
    text[i++] = time / 10000 % 6 + '0';
    text[i++] = time / 1000 % 10 + '0';
    text[i++] = ':';
    text[i++] = time / 100 % 10 + '0';
    text[i++] = time / 10 % 10 + '0';
    text[i++] = 0;
}

// FUNCTION: RALLYTROPHY 0x486be0
// A two-digit clamp placed after its only use gives q = minutes / 10 a second use that keeps it in a register
// ahead of the ones idiv.
// 2026-12-09 (iteration 114, ~16 compiles): tried replacing the dead clamp with tens = minutes / 10 % 10 (either order, one-use q local, ones = minutes - q * 10, div(), ternary mod, shared helper idea): all leave q recomputed after ones (277 differing bytes vs 0); the clamp stays.
// History: analysis/history/unk_4856e0.md
void FormatSessionTime(int time, char* text)
{
    int i = 1;
    text[0] = time >= 0 ? '+' : '-';
    if (time < 0)
        time = -time;
    int minutes = time / 60000;
    int tensOfMinutes = minutes / 10;
    int ones = minutes % 10;
    int tens = tensOfMinutes % 10;
    // fakematch: dead clamp (after the only use of tensOfMinutes); its extra use orders the minutes / 10 first.
    if (tensOfMinutes > 9)
        tensOfMinutes = 9;
    int secTens = time / 10000 % 6;
    int secOnes = time / 1000 % 10;
    int hundredths = time / 100 % 10;
    int thousandths = time / 10 % 10;
    char started = 0;
    if (tens > 0) {
        started = 1;
        text[i++] = tens + '0';
    }
    if (ones > 0 || started) {
        text[i++] = ones + '0';
        text[i] = ':';
        started = 1;
        i++;
    }
    if (secTens > 0 || started) {
        text[i++] = secTens + '0';
    }
    text[i++] = secOnes + '0';
    text[i++] = ':';
    text[i++] = hundredths + '0';
    text[i++] = thousandths + '0';
    text[i] = 0;
}

// 2026-12-15 (iteration 241): was `extern char DAT_0057ba35;` (declared unsigned char in include/unk_43a390.h, now included).
extern DWORD DAT_00508bf4;             // colour of a positive split difference
extern DWORD DAT_00508bf8;             // colour of a negative split difference

// FUNCTION: RALLYTROPHY 0x4884e0
// Draws a split difference ("+MM:SS:hh"), coloured by its sign.
// History: analysis/history/unk_4856e0.md
void __stdcall DrawSplitDelta(int delta)
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    char buffer[16];
    text->color.value = 0xffffffff;
    FormatSplitTime(delta, buffer);
    float width = text->GetWidth(buffer, 0);
    DWORD color;
    if (buffer[0] == '+') {
        color = DAT_00508bf4;
    } else if (buffer[0] == '-') {
        color = DAT_00508bf8;
    } else {
        goto draw;
    }
    text->color.value = color;
draw:
    text->Print(DAT_0056b0ac, DAT_00565458.x * DAT_0056aea8 - width * 0.5f, DAT_00565458.y * DAT_0056aeac, buffer, 0, 1.0f, 1.0f);
    text->color.value = 0xffffffff;
}

// Split tracker: shows the split difference for 3 seconds; once the local player has passed a split the others have
// passed too (within a minute), the difference to the fastest of them is taken and shown.
// FUNCTION: RALLYTROPHY 0x488420
void RaceMode::UpdateSplit()
{
    int splits = m_localPlayer->splitsPassed;
    int index = unk7a8;
    if (!(index > 0 && m_time - m_splitTime < 3000)) {
        if (splits <= index)
            return;
        Player* best = 0;
        int bestTime = m_time + 60000;
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            if (player != m_localPlayer && player->splitsPassed > index && player->splitTimes[index + 1] < bestTime) {
                best = player;
                bestTime = player->splitTimes[index + 1];
            }
        }
        if (!best)
            return;
        m_splitDelta = m_localPlayer->splitTimes[index + 1] - bestTime;
        m_splitTime = m_time;
        unk7a8 = index + 1;
    }
    SplitDelta(m_splitDelta);
}


// FUNCTION: RALLYTROPHY 0x4877a0
// Draws the race time "MM:SS:hh" with the large font.
void RaceMode::DrawRaceTime()
{
    WrappedGlyphFont* text = DAT_0056b0c8->bigText;
    Color color(0xffffffff);
    text->color.value = color.value;
    int time = 0;
    if (m_localPlayer) {
        if (m_localPlayer->unk30) {
            time = m_localPlayer->splitTimes[m_localPlayer->splitsPassed];
        } else {
            time = m_time;
        }
        if (time < 0) {
            time = 0;
        }
    }
    text->SetScale(DAT_0056aea8 * 0.85f, DAT_0056aeac * 0.85f);
    int minutes = time / 60000;
    text->Printf(DAT_0056b0ac, DAT_00565488.x * DAT_0056aea8, DAT_00565488.y * DAT_0056aeac, "%i%i:%i%i:%i%i",
        minutes / 10 % 10, minutes % 10, time / 10000 % 6, time / 1000 % 10, time / 100 % 10, time / 10 % 10);
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
}

extern DWORD DAT_00508be8;             // standings colour of the leader
extern DWORD DAT_00508bec;             // standings colour of a player who has not started
extern DWORD DAT_00508bf0;             // standings colour of the local player
extern int DAT_00501334;
extern int DAT_00501454;               // race option: shifts the standings table

// FUNCTION: RALLYTROPHY 0x487560
// Draws the standings table: rank, player name and time per line.
void RaceMode::DrawStandings()
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    DrawBarsLeft();
    Color color;
    float xRank = DAT_0056aea8 * 4.0f;
    float xName = DAT_0056aea8 * 44.0f;
    float xTime = DAT_0056aea8 * 315.0f;
    if (DAT_00501454) {
        xRank += 20.0f;
        xName += 4.0f;
        xTime += 4.0f;
    }
    float y = DAT_0056aeac * 10.0f;
    int i = 0;
    float step = DAT_0056aeac * 20.0f;
    text->SetScale(0.65f * DAT_0056aea8, DAT_0056aeac * 0.65f);
    for (; i < entryCount; i++) {
        Player* player = m_entries[i].player;
        if (player == m_localPlayer) {
            color.value = DAT_00508bf0;
        } else if (i == 0) {
            color.value = DAT_00508be8;
        } else if (player->roundState == 0 && DAT_00501334 > 1) {
            color.value = DAT_00508bec;
        } else {
            color.value = 0xffffffff;
        }
        text->color.value = color.value;
        text->Printf(DAT_0056b0ac, xRank, y, "%i.", m_entries[i].rank);
        text->scaleX = 1.0f;
        float scale = 182.0f / text->GetWidth(player->name, 0);
        if (scale > 0.65f) {
            scale = 0.65f;
        }
        text->scaleX = DAT_0056aea8 * scale;
        text->Printf(DAT_0056b0ac, xName, y, player->name);
        float sx = DAT_0056aea8 * 0.65f;
        text->scaleX = sx;
        char* t = m_entries[i].time;
        float tw = text->GetWidth(t, 0);
        text->Printf(DAT_0056b0ac, xTime - tw, y, t);
        y += step;
    }
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
}

// FUNCTION: RALLYTROPHY 0x486f80
// Draws a message string (id 0x118) centred, fading out with the race time.
void RaceMode::FUN_00486f80()
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    float y = DAT_0056aeac * 300.0f;
    float x = DAT_0056b0ac->GetWidth() * 0.5f;
    x -= text->GetWidth(GetText(0x118), 0) * 0.5f;
    Color color(0xffff0000);
    int time = m_time;
    if (time < 0) {
        time = 0;
    }
    color.a = 0xff - (time >> 2);
    text->SetScaleX(DAT_0056aeac);
    text->color.value = color.value;
    text->Print(DAT_0056b0ac, x, y, GetText(0x118), 0, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x487080
// Draws the car's pending message (a string id selected from its state)
// centred, fading out over 5 seconds.
void RaceMode::DrawCarMessage()
{
    Car* car = m_localPlayer->car;
    int stamp = car->messageTime;
    int id = car->messageId;
    int age = m_time - stamp;
    if (age <= 5000 && id) {
        WrappedGlyphFont* text = DAT_0056b0c8->text;
        Color color(0xffff0000);
        if (age < 0) {
            age = 0;
        }
        color.a = 0xff - (age >> 2);
        switch (id) {
        case 1:
            id = 0x172;
            break;
        case 7:
            id = 0x173;
            break;
        case 2:
            id = 0x174;
            break;
        case 3:
            id = 0x175;
            break;
        case 5:
            id = 0x176;
            break;
        case 4:
            id = 0x177;
            break;
        case 6:
            id = 0x178;
            break;
        case 8:
            id = 0x179;
            break;
        }
        float y = DAT_0056aeac * 342.0f;
        float x = DAT_0056b0ac->GetWidth() * 0.5f;
        x -= text->GetWidth(GetText(id), 0) * 0.5f;
        text->color.value = color.value;
        text->SetScaleX(DAT_0056aeac);
        text->Print(DAT_0056b0ac, x, y, GetText(id), 0, 1.0f, 1.0f);
    }
}


// FUNCTION: RALLYTROPHY 0x487920
// Draws the driven distance ("12.3" with a unit label) with the large font.
void RaceMode::DrawDistance()
{
    WrappedGlyphFont* text = DAT_0056b0c8->bigText;
    Color color(0xffffffff);
    text->color.value = color.value;
    float value = m_localPlayer->car->distanceDriven;
    int distance = FloatToInt(value);
    const char* label;
    if (DAT_00501300[0]) {                // profile option: miles instead of kilometres
        distance = (int)(distance * 0.6213712f);
        label = GetText(0xf);
    } else {
        label = GetText(0xe);
    }
    FormatHudText("%i.%i", distance / 1000, distance / 100 % 10);
    text->SetScale(DAT_0056aea8 * 0.85f, DAT_0056aeac * 0.85f);
    float x = DAT_0056aea8 * 1014.0f - text->GetWidth(DAT_0056541c, 0);
    text->SetScale(DAT_0056aea8 * 0.85f, DAT_0056aeac * 0.85f);
    text->Print(DAT_0056b0ac, x, DAT_00565480.y * DAT_0056aeac, DAT_0056541c, 0, 1.0f, 1.0f);
    float w = text->GetWidth(label, 0);
    float sx = 56.0f / w * DAT_0056aea8;
    float sy = 56.0f / w * DAT_0056aeac;
    if (sx > 0.85f) {
        sx = 0.85f;
    }
    if (sy > 0.85f) {
        sy = 0.85f;
    }
    text->SetScale(DAT_0056aea8 * sx, DAT_0056aeac * sy);
    text->Print(DAT_0056b0ac, DAT_00565480.x * DAT_0056aea8, DAT_00565480.y * DAT_0056aeac, label, 0, 1.0f, 1.0f);
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
}

// FUNCTION: RALLYTROPHY 0x488690
// Builds the table of active players at 0x7b0 and draws "name: status" lines.
// The collect loop indexes the table with the running count (m_entries[count].player = p; count++), not a walking
// entry pointer: that keeps the element in eax and its active flag in ebp.
void RaceMode::DrawPlayerStatus()
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    DrawBarsLeft();
    Color color(0xffffffff);
    float x1 = DAT_0056aea8 * 14.0f;
    int count = 0;
    float x2 = DAT_0056aea8 * 200.0f;
    float y = DAT_0056aeac * 10.0f;
    float step = DAT_0056aeac * 20.0f;
    text->SetScale(0.65f * DAT_0056aea8, DAT_0056aeac * 0.65f);
    Lock();
    RaceEntry* entry = m_entries;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* p = m_players[i];
        if (p->active) {
            m_entries[count].player = p;
            count++;
        }
    }
    Unlock();
    if (count > 0) {
        Player* local = m_localPlayer;
        entry = m_entries;
        for (int k = 0; k < count; k++, entry++) {
            Player* player = entry->player;
            color.value = player == local ? 0xfffbb44f : 0xffffffff;
            text->color.value = color.value;
            text->Printf(DAT_0056b0ac, x1, y, player->name);
            if (player->state == 4) {
                const char* s = GetText(0x124);
                text->Printf(DAT_0056b0ac, x2, y, "%s: %i %%", s, player->unk17ec);
            } else {
                const char* s;
                if (player->state == 3) {
                    s = GetText(0x125);
                } else {
                    s = GetText(0x130);
                }
                text->Print(DAT_0056b0ac, x2, y, s, 0, 1.0f, 1.0f);
            }
            y += step;
        }
    }
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
}


// FUNCTION: RALLYTROPHY 0x4890e0
// The read of the volatile running keeps the cdecl stack pop ahead of the load.
// Draws the pre-race waiting screen: a status line in the middle (waiting for
// players / start) and the player list. Returns whether the start can proceed.
int RaceMode::WaitingScreen(int unused)
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    Color color;
    int ready = 0;
    const char* label;
    color.value = 0xffffffff;
    if (DAT_00501454) {
        if (m_localPlayer->isHost) {
            if (DAT_00501450->AllFinished()) {
                label = GetText(0x152);
                if (DAT_0057ba35) {
                    ready = 1;
                    DAT_00501450->SendStartTimes();
                }
            } else {
                label = GetText(0x11d);
            }
        } else {
            label = GetText(0x11e);
            if (DAT_00501450->running) {
                ready = 1;
            }
        }
        DrawPlayerStatus();
    } else {
        label = GetText(0x152);
        if (DAT_0057ba35) {
            ready = 1;
            DAT_00501450->SendStartTimes();
        }
    }
    text->color.value = color.value;
    text->Print(DAT_0056b0ac, DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(label, 0) * 0.5f,
        DAT_0056b0ac->GetHeight() * 0.5f - text->lineHeight * 0.5f, label, 0, 1.0f, 1.0f);
    WrappedGlyphFont* hint = DAT_0056b0c8->smallText;
    if (DAT_00501334 > 1) {
        hint->color.value = 0xaaffffff;
        hint->SetScale(DAT_0056aea8 * 1.25f, DAT_0056aeac * 1.25f);
        hint->Printf(DAT_0056b0ac, DAT_0056aea8 * 58.0f, DAT_0056aeac * 18.0f, "%s: %s", GetText(0x94), m_localPlayer->name);
        hint->SetScale(DAT_0056aea8, DAT_0056aeac);
    }
    return ready;
}

extern char DAT_005653fc[];            // formatted time text
static const float kRecordLeft = 16.0f;   // record list text x (read from .rdata, not a literal)

// FUNCTION: RALLYTROPHY 0x487e00
// kRecordLeft is a named `static const float` (VC6 loads a named constant before a literal). Draws the result rows:
// record, this run, last lap, lap times and best lap.
// History: analysis/history/unk_4856e0.md
void RaceMode::DrawLapTimes()
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    Color color(0xffffffff);
    text->color.value = color.value;
    text->SetScale(DAT_0056aea8 * 0.65f, DAT_0056aeac * 0.65f);
    Player* player = m_localPlayer;
    RecordEntry* record = DAT_0056b0c8->records.GetRecordSkip3(unk28 - 1, unk2c - 1, 0, 0);
    float x1 = kRecordLeft * DAT_0056aea8;
    int time = m_time;
    int laps = player->laps;
    float x2 = DAT_0056aea8 * 240.0f;
    float y = DAT_0056aeac * 10.0f;
    float step = DAT_0056aeac * 20.0f;
    if (laps > 0) {
        time -= player->splitTimes[laps * 10];
    }
    if (time < 0) {
        time = 0;
    }
    text->Print(DAT_0056b0ac, x1, y, GetText(0x111), 0, 1.0f, 1.0f);
    FormatTime(record->time, DAT_005653fc);
    text->Print(DAT_0056b0ac, x2, y, DAT_005653fc, 0, 1.0f, 1.0f);
    y += step;
    text->Print(DAT_0056b0ac, x1, y, GetText(0x110), 0, 1.0f, 1.0f);
    FormatTime(time, DAT_005653fc);
    text->Print(DAT_0056b0ac, x2, y, DAT_005653fc, 0, 1.0f, 1.0f);
    if (laps > 0) {
        y += step;
        text->Print(DAT_0056b0ac, x1, y, GetText(0x112), 0, 1.0f, 1.0f);
        FormatTime(player->splitTimes[90 + laps], DAT_005653fc);
        text->Print(DAT_0056b0ac, x2, y, DAT_005653fc, 0, 1.0f, 1.0f);
        y += step;
        int best = player->splitTimes[91];
        for (int i = 0; i < laps; i++) {
            if (player->splitTimes[91 + i] < best) {
                best = player->splitTimes[91 + i];
            }
        }
        text->Print(DAT_0056b0ac, x1, y, GetText(0x113), 0, 1.0f, 1.0f);
        FormatTime(best, DAT_005653fc);
        text->Print(DAT_0056b0ac, x2, y, DAT_005653fc, 0, 1.0f, 1.0f);
    }
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
}

// FUNCTION: RALLYTROPHY 0x4880f0
// The second distance copies the vector field by field and subtracts z through a local (stored back to delta).
// Draws the local player's standing "N/6" with its label.
void RaceMode::DrawPosition()
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    Player* local = m_localPlayer;
    int rank = 1;
    if (local->unk30) {
        int mine = local->GetStageTime();
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            if (player != local && player->active && player->unk30 && player->GetStageTime() < mine) {
                rank++;
            }
        }
    } else {
        Car* car = local->car;
        int count = m_stage->checkpointCount;
        int current = car->checkpoint;
        int next = current + 1;
        if (current == 0 || current == count - 1) {
            if (local->splitsPassed % 10 < 2) {
                current = 0;
                next = 1;
            } else {
                current = count - 1;
                next = 0;
            }
        }
        CarBody* body = car->body;
        Vec3 delta = body->position;
        delta -= m_stage->GetCheckpoint(next)->position;
        float distance = delta.x * delta.x + delta.z * delta.z + delta.y * delta.y;
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            if (player != local && player->active) {
                if (player->splitsPassed > local->splitsPassed) {
                    rank++;
                } else if (player->splitsPassed == local->splitsPassed) {
                    Car* other = player->car;
                    int otherCurrent = other->checkpoint;
                    int otherNext = otherCurrent + 1;
                    if (otherCurrent == 0 || otherCurrent == count - 1) {
                        if (player->splitsPassed % 10 < 2) {
                            otherCurrent = 0;
                            otherNext = 1;
                        } else {
                            otherCurrent = count - 1;
                            otherNext = 0;
                        }
                    }
                    if (otherCurrent > current) {
                        rank++;
                    } else if (otherCurrent == current) {
                        Vec3& src = other->body->position;
                        delta.x = src.x; delta.y = src.y; delta.z = src.z;
                        Vec3& e = m_stage->GetCheckpoint(otherNext)->position;
                        delta.x -= e.x;
                        delta.y -= e.y;
                        float z = delta.z - e.z;
                        delta.z = z;
                        if (delta.x * delta.x + delta.y * delta.y + z * z < distance) {
                            rank++;
                        }
                    }
                }
            }
        }
    }
    Color color(0xffffffff);
    text->SetScale(0.65f * DAT_0056aea8, DAT_0056aeac * 0.65f);
    text->color.value = color.value;
    float x1 = 16.0f * DAT_0056aea8;
    float x2 = DAT_0056aea8 * 270.0f;
    float row = DAT_0056aeac * 20.0f;
    float y = row * 4.0f + DAT_0056aeac * 32.0f;
    text->Print(DAT_0056b0ac, x1, y, GetText(0x114), 0, 1.0f, 1.0f);
    text->Printf(DAT_0056b0ac, x2, y, "%i/6", rank);
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
}

// A 4x4 matrix of row vectors (translation in row 3).
struct Matrix4 {
    float m[16];
    void Transform(const Vec3& v, Vec3& out) const
    {
        out.x = v.x * m[0] + v.y * m[4] + v.z * m[8] + m[12];
        out.y = v.x * m[1] + v.y * m[5] + v.z * m[9] + m[13];
        out.z = v.x * m[2] + v.y * m[6] + v.z * m[10] + m[14];
    }
};

// Hand-written x87 blocks (inline assembler in the original; the pointers live in stack locals).
// Point times a 4x4 row-vector matrix, translation in row 3.
inline void RmXform(float* o, const float* p, const float* m)
{
    __asm {
        mov ecx, p
        mov edx, m
        mov eax, o
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [edx+0x30]
        fxch st(1)
        fadd dword ptr [edx+0x34]
        fxch st(2)
        fadd dword ptr [edx+0x38]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

// FUNCTION: RALLYTROPHY 0x488880
// The transform is the inline-asm Xform block, as in the original; the local declaration order sets the frame layout.
// Draws name tags over the other players' cars.
// 2026-12-15 (iteration 235): DrawNameTag is the font's (camera, position, name): the tag text is the player's name (Player::name at 0).
void RaceMode::DrawNameTags(Camera* camera)
{
    if (DAT_00501300[3]) {
        Player* tagged[6];
        WrappedGlyphFont* text = DAT_0056b0c8->text;
        int count = 0;
        // 2026-12-22 (iteration 288): the tag positions are Vec3 (DrawNameTag takes Vec3*). Previous line (commit 616d4ef): `Vec3Slot positions[6];`.
        Vec3 positions[6];
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            int state = player->roundState;
            if (Slot14(player) && !player->local && state != 3) {
                CarBody* body = player->car->body;
                Vec3 local = body->boundsA.c;
                Vec3 world;
                local.y = body->boundsA.b.y;
                RmXform(&world.x, &local.x, body->world.m);
                world.y += 0.5f;
                Vec3& p = positions[count]; // 2026-12-22 (iteration 288): was `Vec3Slot& p = positions[count];` (commit 616d4ef)
                p.x = world.x;
                p.y = world.y;
                p.z = world.z;
                tagged[count] = player;
                count++;
            }
        }
        if (count) {
            text->SetScale(DAT_0056aea8, DAT_0056aeac);
            text->color.value = 0xc0ffffff;
            for (int i = 0; i < count; i++) {
                text->DrawNameTag(DAT_0056b0ac, camera, &positions[i], tagged[i]->name, 0.015f);
            }
        }
    }
}

extern int DAT_00501468;               // number of laps

// std::string whose _Grow, _Eos and append(s, n) the original calls out of line
// (0x402980, 0x402960, 0x403ba0) while it inlines the copy between them.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class LapString : public std::string {
public:
    void AppendN(const char* s, size_t n);
    bool Grow(size_t n, bool trim);
    void Eos(size_t n);
    char* Ptr() { return _Ptr; }
    void Split();                      // 0x402bd0 (_Split)
    void AppendFill(size_t n, char c); // 0x408d10 (append(n, c))
    // erase(pos, count) as xstring has it, with _Split, _Grow and _Eos out of line.
    void EraseCall(size_t pos, size_t count = npos)
    {
        if (_Len < pos) {
            std::_Xran();
        }
        Split();
        if (_Len - pos < count) {
            count = _Len - pos;
        }
        if (0 < count) {
            memmove(_Ptr + pos, _Ptr + pos + count, _Len - pos - count);
            size_t length = _Len - count;
            if (Grow(length, false)) {
                Eos(length);
            }
        }
    }
    void EraseInline(size_t pos, size_t count = npos)
    {
        if (_Len < pos) {
            std::_Xran();
        }
        Split();
        if (_Len - pos < count) {
            count = _Len - pos;
        }
        if (0 < count) {
            memmove(_Ptr + pos, _Ptr + pos + count, _Len - pos - count);
            size_t length = _Len - count;
            if (Grow(length, false)) {
                _Eos(length);
            }
        }
    }
    void ResizeCall(size_t n)
    {
        if (n <= _Len) {
            EraseCall(n);
        } else {
            AppendFill(n - _Len, 0);
        }
    }
    void ResizeInline(size_t n)
    {
        if (n <= _Len) {
            EraseInline(n);
        } else {
            AppendFill(n - _Len, 0);
        }
    }
    void AppendOne(char c)             // append(1, c) with _Grow out of line
    {
        if (npos - _Len <= 1) {
            std::_Xlen();
        }
        if (Grow(_Len + 1, false)) {
            memset(_Ptr + _Len, c, 1);
            _Eos(_Len + 1);
        }
    }
};
#pragma auto_inline(off)
void LapString::AppendN(const char* s, size_t n)
{
    append(s, n);
}
bool LapString::Grow(size_t n, bool trim)
{
    return _Grow(n, trim);
}
void LapString::Eos(size_t n)
{
    _Eos(n);
}
void LapString::Split()
{
    _Split();
}
void LapString::AppendFill(size_t n, char c)
{
    append(n, c);
}
#pragma auto_inline(on)

// FUNCTION: RALLYTROPHY 0x487b50
// char buffer[4] (the original overflows it for 4+ digit numbers); sx/sy are copies of scale multiplied in place.
// Draws the lap counter "N/M" with the large font, with a unit label under it.
void RaceMode::DrawLapCounter()
{
    LapString lapText;
    Color color(0xffffffff);
    WrappedGlyphFont* text = DAT_0056b0c8->bigText;
    int lap = m_localPlayer->laps + 1;
    int laps = DAT_00501468;
    text->color.value = color.value;
    if (lap > laps) {
        lap = laps;
    }
    const char* label = GetText(0x10f);
    text->SetScale(DAT_0056aea8 * 0.85f, DAT_0056aeac * 0.85f);
    float y = DAT_00565480.y * DAT_0056aeac;
    float x2 = DAT_00565480.x * DAT_0056aea8;
    char buffer[4];
    _itoa(lap, buffer, 10);
    size_t length = strlen(buffer);
    if (lapText.Grow(length, true)) {
        memcpy(lapText.Ptr(), buffer, length);
        lapText.Eos(length);
    }
    lapText.AppendN("/", strlen("/"));
    _itoa(laps, buffer, 10);
    lapText.AppendN(buffer, strlen(buffer));
    float x = DAT_0056aea8 * 1014.0f - text->GetWidth(lapText.c_str(), 0);
    text->Print(DAT_0056b0ac, x, y, lapText.c_str(), 0, 1.0f, 1.0f);
    float scale = 48.0f / text->GetWidth(label, 0);
    float sx = scale;
    float sy = scale;
    sx *= DAT_0056aea8;
    sy *= DAT_0056aeac;
    if (sx > 0.85f) {
        sx = 0.85f;
    }
    if (sy > 0.85f) {
        sy = 0.85f;
    }
    text->SetScale(DAT_0056aea8 * sx, DAT_0056aeac * sy);
    text->Print(DAT_0056b0ac, x2, y, label, 0, 1.0f, 1.0f);
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
}
// Views of objects from other modules, spelled out as far as the menus below use them.
// 2026-12-19 (iteration 274): MouseView retired onto the shared MouseInput (include/unk_481390.h, the same 0x4243c0 / 0x4b6d00 accessors, used by
// unk_450ee0.cpp / unk_43f9e0.cpp / unk_441370.cpp); GetPosition returns the HudPoint, so the `*(HudPoint*)` casts at the cursor
// draws are gone. Bytes identical. Old text:
#if 0
class MouseView {                      // DAT_0056b0c0 (hook state: 0x57ba00 position)
public:
    float* GetPosition();              // 0x4243c0
    void SetPosition(Vec2* position);  // 0x4b6d00
};
#endif
// 2026-12-15 (iteration 206): StageRecord and the two views moved to include/stage_record.h (one copy shared with src/unk_491fb0.cpp). Old text:
// struct StageRecord {                   // DAT_0056b0c8 + 0x367c, 0x5e8 bytes each
//     int best;                          // +0x00 (the start time is read as the int at +0x04)
//     BYTE unk4[0x5e8 - 4];
// };
// 2026-12-15 (iteration 205): the +0x367c base is a second, one-int-earlier view of the per-stage record array that
// StageRecordGameView (below) places at +0x3680. Both are BYTE padding in GameView (unk2dd4), so they stay file-local.
// struct StageRecordGameView {
//     BYTE unk0[0x3680];
//     StageRecord records[1];            // 0x3680
// };
// struct StageRecordBaseView {
//     BYTE unk0[0x367c];
//     StageRecord records[1];            // 0x367c
// };
// 2026-12-15 (iteration 206): the file-local MenuGame is gone (include/unk_450ee0.h declares the class; ConfirmDialog 0x437220 is GameView::ConfirmDialog, FUN_00437770 is declared
// on the header MenuGame). Old text:
// class MenuGame {                       // DAT_0056b0c8
// public:
//     int ConfirmDialog(int a);           // confirmation dialog result (-1 = still open)
//     int FUN_00437770(int a);
// };
// 2026-12-15 (iteration 206): ReplayFilesView is gone (Game+0x2dd0 is ReplayFiles, include/unk_404100.h; FUN_00404100 is SaveReplay,
// FUN_00404930 is Load(int, ReplayRecord*)). Old text:
// class ReplayFilesView {                // DAT_0056b0c8 + 0x2dd0
// public:
//     void FUN_00404100(int index, const char* name);
//     void FUN_00404930(int index, void* slot);
// };
// 2026-12-15 (iteration 228): CaretDrawer / NameMenuGame are gone: the caret is drawn by the real SlotMenu::DrawCaret (0x450a70, include/unk_44ea60.h)
// through GameView::GetSlotMenu(). The old text:
#if 0
class CaretDrawer {                    // DAT_0056b0c8 + 0x2008
public:
    void DrawCaret(class RenderDevice* device, float x, float y, DWORD color);
};
// The two members of DAT_0056b0c8 the name menu uses (the global is a GameView elsewhere).
// 2026-12-15 (iteration 200): the profiles member of the former NameMenuGame now lives in GameView (include/unk_481390.h,
// as replayStore, read through ProfileList):
//     ProfileList* profiles;             // 0x2dd0
// GameView has no member for the SlotMenu's caret drawer (slotMenu is bytes; SlotMenu is not included here), so the view stays for it.
struct NameMenuGame {
    BYTE unk0[0x2008];
    CaretDrawer caret;                 // 0x2008: SlotMenu, only its caret drawer is called
};
#endif
extern char DAT_005070b0[];            // empty text
extern int DAT_00501464;               // game mode (0..3)
extern float DAT_0057ba00, DAT_0057ba04;   // mouse position
extern int DAT_0057ba20, DAT_0057ba24;     // left / right button pressed

// FUNCTION: RALLYTROPHY 0x48cf80
// In-game pause menu: three entries (continue, restart, quit) navigated with the arrow keys or the
// mouse. Returns 1 for the first entry, -1 for the second, -2 when the quit dialog was confirmed.
// `enter` and `y` are real locals that VC6 packs into the dead `reset` parameter slot (no pun on `reset`); the
// delta chain tests 1 before -1. LapString (not std::string) keeps _Tidy out of line; the row copies are the inlined assign.
// History: analysis/history/unk_4856e0.md
int RaceMode::PauseMenu(int reset, int noRestart)
{
    int result = 0;
    WrappedGlyphFont* smallFont = DAT_0056b0c8->smallText;
    WrappedGlyphFont* big = DAT_0056b0c8->bigText;
    LapString text;
    int atBest = 0;
    Vec2 pos;
    if (reset) {
        unk24c = 0;
        pos.x = DAT_0056aea8 * 512.0f;
        pos.y = DAT_0056aeac * 280.0f;
        // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DAT_0056b0c0->SetPosition(&pos);
    }
    if (DAT_00501464 == 1 || DAT_00501464 == 0) {
        int stage = unk28;
        int time = unk2c;
        int best = DAT_0056b0c8->trackSelect.GetStageCount(stage);
        if (DAT_00501458) {
            best = ((StageRecordBaseView*)DAT_0056b0c8)->records[stage].best;
            time -= ((StageRecordGameView*)DAT_0056b0c8)->records[unk28].best;
        }
        if (time == best) {
            atBest = 1;
        }
    }
    smallFont->SetScale(DAT_0056aea8, DAT_0056aeac);
    int showFirst = 1;
    int showSecond = 1;
    if (DAT_00501464 == 3 || (DAT_00501464 == 2 && DAT_00501334 == 1) || unk54 != 0
        || (DAT_00501464 == 1 && atBest && noRestart)) {
        showFirst = 0;
    }
    if (DAT_00501454 || DAT_00501472) {
        showSecond = 0;
    }
    int enter = 0;
    if (unk240 == 0) {
        int delta = 0;
        if (DAT_0057ba28[VK_UP]) {
            delta = -1;
        }
        if (DAT_0057ba28[VK_DOWN]) {
            delta = 1;
        }
        unk24c += delta;
        if (unk24c < 0) {
            unk24c = 2;
        } else if (unk24c > 2) {
            unk24c = 0;
        }
        if (!showFirst && unk24c == 0) {
            if (delta == 1) {
                unk24c = 1;
            } else if (delta == -1) {
                unk24c = 2;
            } else {
                delta = 1;
                unk24c = 1;
            }
        }
        bool move = true;
        if (!showSecond && unk24c == 1) {
            if (delta == 1) {
                unk24c = 2;
            } else if (delta == -1) {
                unk24c = showFirst ? 0 : 2;
            }
        } else if (delta == 0) {
            move = false;
        }
        if (move) {
            pos.x = DAT_0056aea8 * 512.0f;
            switch (unk24c) {
            case 0:
                pos.y = DAT_0056aeac * 280.0f;
                break;
            case 1:
                pos.y = DAT_0056aeac * 322.0f;
                break;
            case 2:
                pos.y = DAT_0056aeac * 364.0f;
                break;
            }
            // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DAT_0056b0c0->SetPosition(&pos);
        }
        if (DAT_0057ba28[VK_RETURN]) {
            enter = 1;
        }
        pos.x = DAT_0057ba00;
        pos.y = DAT_0057ba04;
        if (DAT_0056aeac * 304.0f > pos.y) {
            if (showFirst) {
                unk24c = 0;
            }
        } else if (DAT_0056aeac * 346.0f < pos.y) {
            unk24c = 2;
        } else {
            unk24c = showSecond ? 1 : 2;
        }
        bool select = true;
        if (DAT_0057ba20) {
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
        } else if (!enter) {
            select = false;
        }
        if (select) {
            switch (unk24c) {
            case 0:
                result = 1;
                goto done;
            case 1:
                result = -1;
                goto done;
            case 2:
                DAT_0056b0bc->ClearKeys();
                unk240 = 1;
                break;
            }
        }
    }
    m_image->Draw(DAT_0056b0ac, 0);
    {
        float y = DAT_0056aeac * 262.0f;
        float step = DAT_0056aeac * 42.0f;
        int sel = unk24c;
        for (int i = 0; i < 3; i++) {
            Color color;
            color.value = (i == sel) ? MenuColors::selected.value : MenuColors::normal.value;
            big->color.value = color.value;
            switch (i) {
            case 0:
                if (!showFirst) {
                    size_t length = strlen(DAT_005070b0);
                    if (text.Grow(length, true)) {
                        memcpy(text.Ptr(), DAT_005070b0, length);
                        text.Eos(length);
                    }
                } else {
                    if (DAT_00501464 == 0) {
                        int stage = unk28;
                        int time = unk2c;
                        int best = DAT_0056b0c8->trackSelect.GetStageCount(stage);
                        if (DAT_00501458) {
                            best = ((StageRecordBaseView*)DAT_0056b0c8)->records[stage].best;
                            time -= ((StageRecordGameView*)DAT_0056b0c8)->records[unk28].best;
                        }
                        if (time == best) {
                            if (stage == DAT_0056b0c8->trackSelect.GetRallyCount()) {
                                text.assign(GetText(0x17));
                            } else {
                                text.assign(GetText(0x157));
                            }
                        } else {
                            text.assign(GetText(0x156));
                        }
                    } else if (DAT_00501464 == 1) {
                        int stage = unk28;
                        int time = unk2c;
                        int best = DAT_0056b0c8->trackSelect.GetStageCount(stage);
                        if (DAT_00501458) {
                            best = ((StageRecordBaseView*)DAT_0056b0c8)->records[stage].best;
                            time -= ((StageRecordGameView*)DAT_0056b0c8)->records[unk28].best;
                        }
                        if (time == best) {
                            text.assign(GetText(0x17));
                        } else {
                            text.assign(GetText(0x156));
                        }
                    }
                    if (DAT_00501334 > 1 && !noRestart) {
                        text.assign(GetText(0x155));
                    }
                }
                break;
            case 1:
                if (DAT_00501464 == 3 || DAT_00501464 == 2) {
                    text.assign(GetText(0x153));
                }
                if (DAT_00501464 == 1 || DAT_00501464 == 0) {
                    text.assign(GetText(0x154));
                }
                if (!showSecond) {
                    text.assign(DAT_005070b0);
                    y -= step;
                }
                break;
            case 2:
                if (DAT_00501454 == 0) {
                    text.assign(GetText(0x1e));
                } else {
                    text.assign(GetText(0x30));
                }
                break;
            }
            float x = (float)DAT_0056b0ac->GetWidth() * 0.5f - big->GetWidth(text.c_str(), 0) * 0.5f;
            big->Print(DAT_0056b0ac, x, y, text.c_str(), 0, 1.0f, 1.0f);
            y += step;
        }
    }
done:
    if (unk240) {
        int answer = DAT_0056b0c8->ConfirmDialog(0);
        if (answer > -1) {
            unk240 = 0;
            if (answer == 0) {
                result = -2;
            }
        }
    }
    // 2026-12-19 (iteration 274): MouseInput's HudPoint (was `float* mouse` from the MouseView view and `DrawCursor(*(HudPoint*)mouse)`; commit 893319e)
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    HudPoint* mouse = DAT_0056b0c0->GetPosition();
    DrawCursor(*mouse);
    return result;
}
// The device in DAT_0056b0ac as the menus use it: a character queue (slot 8 reads one
// character, slot 9 flushes) and the text input switch at +0x2c.
class TextDevice {
public:
    virtual void slot0();
    virtual void slot1();
    virtual void slot2();
    virtual void slot3();
    virtual void slot4();
    virtual void slot5();
    virtual void slot6();
    virtual void slot7();
    virtual char GetChar();            // slot 8
    virtual void Flush();              // slot 9
    BYTE unk4[0x28 - 4];
    int unk28;
    int textInput;                     // 0x2c: characters are queued
    BYTE unk30[0x5c - 0x30];
    int pending;                       // 0x5c: queued characters
};
#define TEXT_DEVICE ((TextDevice*)DAT_0056b0ac)
#define M_TEXT (*(LapString*)&m_text)
// FUNCTION: RALLYTROPHY 0x48bd10
// Name menu: two buttons and eight name slots, chosen by mouse or keys; a filled slot opens a confirmation dialog.
// mouse is a HudPoint copy-constructed from the global; slot name is an if/else of two Print calls, empty arm first.
// Enter branch clears m_editing/textInput BEFORE fetching the profile list; LapString uses real resize/append(1,c).
// History: analysis/history/unk_4856e0.md
int RaceMode::NameMenu(int reset)
{
    int result = 0;
    m_image->Draw(DAT_0056b0ac, 0);
    if (reset) {
        ReplayFiles* files = DAT_0056b0c8->replayStore;
        for (int i = 0; i < 8; i++) {
            files->Load(i, (ReplayRecord*)&m_slots[i]);
        }
        TEXT_DEVICE->textInput = 0;
        unk24c = 0;
        m_editing = 0;
        unk240 = 0;
        TEXT_DEVICE->Flush();
        m_caret = 0;
    }
    bool clicked = false;
    int clickSel = 0;
    HudPoint mouse = *(HudPoint*)&DAT_0057ba00;
    if (unk240 == 0) {
        if (!m_editing) {
            int low, high;
            int step;
            if (mouse.x <= (DAT_0056aea8 * 500.0f) && DAT_0056aea8 * 100.0f <= mouse.x && DAT_0056aeac * 150.0f <= mouse.y
                && DAT_0056aeac * 182.0f >= mouse.y) {
                unk24c = 0;
                goto hit;
            }
            if (DAT_0056aea8 * 100.0f <= mouse.x && mouse.x <= (DAT_0056aea8 * 500.0f) && DAT_0056aeac * 520.0f <= mouse.y
                && DAT_0056aeac * 552.0f >= mouse.y) {
                unk24c = 1;
                goto hit;
            }
            if (DAT_0056aea8 * 524.0f <= mouse.x && DAT_0056aea8 * 1000.0f >= mouse.x) {
                float top = DAT_0056aeac * 205.0f;
                for (int i = 0; i < 8; i++) {
                    if (mouse.y >= top && DAT_0056aeac * 32.0f + top >= mouse.y) {
                        unk24c = i + 2;
                        goto hit;
                    }
                    top += DAT_0056aeac * 38.0f;
                }
            }
            goto keys;
        hit:
            if (DAT_0057ba20) {
                clicked = true;
                clickSel = unk24c;
            }
        keys:
            step = 0;
            if (DAT_0057ba28[VK_UP]) {
                step = -1;
            }
            if (DAT_0057ba28[VK_DOWN]) {
                step++;
            }
            if (unk24c <= 1) {
                low = 0;
                high = 1;
            } else {
                low = 2;
                high = 9;
            }
            unk24c += step;
            if (unk24c < low) {
                unk24c = low;
            } else if (unk24c > high) {
                unk24c = high;
            }
            if (step != 0) {
                switch (unk24c) {
                case 0:
                    if (mouse.x > (DAT_0056aea8 * 500.0f)) {
                        mouse.x = DAT_0056aea8 * 256.0f;
                    }
                    mouse.y = DAT_0056aeac * 166.0f;
                    break;
                case 1:
                    if (mouse.x > (DAT_0056aea8 * 500.0f)) {
                        mouse.x = DAT_0056aea8 * 256.0f;
                    }
                    mouse.y = DAT_0056aeac * 536.0f;
                    break;
                default:
                    if (DAT_0056aea8 * 524.0f > mouse.x) {
                        mouse.x = DAT_0056aea8 * 540.0f;
                    }
                    mouse.y = ((float)(unk24c - 2) * 38.0f + 221.0f) * DAT_0056aeac;
                    break;
                }
                // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput and the HudPoint is a Vec2 (previous line: commit 495f1c4).
                DAT_0056b0c0->SetPosition(&mouse);
            }
        }
        if (DAT_0057ba28[VK_ESCAPE]) {
            if (unk24c <= 1) {
                unk24c = 1;
                clickSel = 1;
                goto act;
            }
            if (m_editing) {
                m_editing = 0;
                TEXT_DEVICE->textInput = 0;
            } else {
                unk24c = 0;
                if (DAT_0056aea8 * 500.0f < mouse.x) {
                    mouse.x = DAT_0056aea8 * 256.0f;
                }
                mouse.y = DAT_0056aeac * 166.0f;
                // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput and the HudPoint is a Vec2 (previous line: commit 495f1c4).
                DAT_0056b0c0->SetPosition(&mouse);
            }
        } else if (DAT_0057ba28[VK_RETURN]) {
            if (m_editing) {
                if (M_TEXT.size() > 0) {
                    m_editing = 0;
                    TEXT_DEVICE->textInput = 0;
                    ReplayFiles* files = DAT_0056b0c8->replayStore;
                    files->SaveReplay(unk24c - 2, M_TEXT.c_str());
                    files->Load(unk24c - 2, (ReplayRecord*)&m_slots[unk24c - 2]);
                }
            } else {
                switch (unk24c) {
                case 0:
                    clickSel = 0;
                    break;
                case 1:
                    clickSel = 1;
                    break;
                default:
                    clickSel = unk24c;
                    break;
                }
                goto act;
            }
        }
        if (clicked) {
        act:
            switch (clickSel) {
            case 0:
                unk24c = 2;
                if (DAT_0056aea8 * 524.0f > mouse.x) {
                    mouse.x = DAT_0056aea8 * 540.0f;
                }
                mouse.y = DAT_0056aeac * 221.0f;
                // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput and the HudPoint is a Vec2 (previous line: commit 495f1c4).
                DAT_0056b0c0->SetPosition(&mouse);
                break;
            case 1:
                result = 1;
                DAT_0056b0bc->ClearKeys();
                TEXT_DEVICE->Flush();
                TEXT_DEVICE->textInput = 0;
                break;
            default:
                if (m_slots[clickSel - 2].empty == 0) {
                    unk240 = 1;
                    DAT_0056b0bc->ClearKeys();
                } else {
                    m_editing = 1;
                    M_TEXT.assign(DAT_005070b0);
                    TEXT_DEVICE->textInput = 1;
                    TEXT_DEVICE->Flush();
                }
                break;
            }
        } else if (m_editing) {
            while (TEXT_DEVICE->pending > 0) {
                char ch = TEXT_DEVICE->GetChar();
                if (ch == 8) {
                    int length = M_TEXT.size() - 1;
                    if (length >= 0) {
                        M_TEXT.resize(length);
                    }
                } else {
                    static const char allowed[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ\xc5\xc4\xd6"
                                                  "abcdefghijklmnopqrstuvwxyz\xe5\xe4\xf6\xdc\xfc"
                                                  "0123456789!%&/()=-+* ";
                    for (unsigned int i = 0; i < strlen(allowed); i++) {
                        if (allowed[i] == ch) {
                            if (M_TEXT.size() == 0x16) {
                                M_TEXT.resize(0x15);
                            }
                            M_TEXT.append(1, ch);
                            break;
                        }
                    }
                }
            }
        }
    }
    WrappedGlyphFont* big = DAT_0056b0c8->bigText;
    big->SetScale(DAT_0056aea8, DAT_0056aeac);
    for (int i = 0; i < 10; i++) {
        Color rowColor;
        rowColor.value = (i == unk24c) ? MenuColors::selected.value : MenuColors::normal.value;
        big->color.value = rowColor.value;
        if (i == 0) {
            const char* label = GetText(0x19c);
            float x = DAT_0056aea8 * 500.0f - big->GetWidth(label, 0);
            float y = DAT_0056aeac * 150.0f;
            big->Print(DAT_0056b0ac, x, y, label, 0, 1.0f, 1.0f);
        } else if (i == 1) {
            const char* label = GetText(0x18);
            float x = DAT_0056aea8 * 500.0f - big->GetWidth(label, 0);
            float y = DAT_0056aeac * 520.0f;
            big->Print(DAT_0056b0ac, x, y, label, 0, 1.0f, 1.0f);
        } else {
            float x = DAT_0056aea8 * 524.0f;
            float y = ((float)(i - 2) * 38.0f + 205.0f) * DAT_0056aeac;
            if (m_editing && i == unk24c) {
                big->Print(DAT_0056b0ac, x, y, M_TEXT.c_str(), 0, 1.0f, 1.0f);
                DWORD now = timeGetTime();
                DWORD elapsed = now - m_caretTime;
                if (elapsed >= 0x50 && !m_caret) {
                    m_caretTime = now;
                    m_caret = 1;
                } else if (elapsed >= 0x78 && m_caret) {
                    m_caretTime = now;
                    m_caret = 0;
                }
                if (m_caret) {
                    float caretX = big->GetWidth(M_TEXT.c_str(), 0) + x;
                    DAT_0056b0c8->slots.DrawCaret(DAT_0056b0ac, caretX, y, rowColor);
                }
            } else {
                if (m_slots[i - 2].empty)
                    big->Print(DAT_0056b0ac, x, y, GetText(0x27), 0, 1.0f, 1.0f);
                else
                    big->Print(DAT_0056b0ac, x, y, m_slots[i - 2].name, 0, 1.0f, 1.0f);
            }
        }
    }
    if (unk240) {
        int answer = DAT_0056b0c8->FUN_00437770(0); // 2026-12-15 (iteration 241): was through `((MenuGame*)DAT_0056b0c8)`
        if (answer > -1) {
            unk240 = 0;
            if (answer == 0) {
                m_editing = 1;
                TEXT_DEVICE->textInput = 1;
                TEXT_DEVICE->Flush();
            }
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
        }
    }
    // 2026-12-19 (iteration 274): MouseInput's HudPoint (was `float* position` from the MouseView view and `DrawCursor(*(HudPoint*)position)`; commit 893319e)
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    HudPoint* position = DAT_0056b0c0->GetPosition();
    DrawCursor(*position);
    // fakematch: discarded size() calls spend VC6's per-function inline budget (6 or 7 work) so the string helpers
    // above stay calls; what the original spent it on is unknown (see NOTES, "VC6 inline budget").
    (void)M_TEXT.size();
    (void)M_TEXT.size();
    (void)M_TEXT.size();
    (void)M_TEXT.size();
    (void)M_TEXT.size();
    (void)M_TEXT.size();
    return result;
}
#undef M_TEXT
#undef TEXT_DEVICE
// Record tables and replay files of the race-mode base (0x4866b0-0x486d20, 0x48de10-0x48e1f0).
// Note: these functions are compiled with the module's usual flags; the std::string handling below
// reproduces the original's out-of-line calls (see PathString).
extern int DAT_00501464;               // player count (> 1 skips the rally total)
extern int DAT_0050132c;               // record table mode for a single-player rally
// The replay header (0x1c bytes) is written from DAT_00565370 and read into DAT_00565390.
struct ReplayHeader {
    int magic;                         // 0x20010730
    int unk2c;                         // player+0x2c
    CarSetup setup;
};
ReplayHeader DAT_00565370;
ReplayHeader DAT_00565390;

#define RECORDS (&DAT_0056b0c8->records)
// File-local views of the Game singleton (DAT_0056b0c8): the stage table at +0x3aec (Game::trackSelect) and the
// per-stage record array at +0x3680 (the +0x367c base used elsewhere is the same array minus one int).
// 2026-12-15 (iteration 200): the stage table member of the former StageTableGameView now lives in GameView (include/unk_481390.h,
// read through GetStageTable()):
//     StageTable stages;                 // 0x3aec
// (StageRecordGameView is defined with the other views near the top of the file, iteration 205.)
// 2026-12-15 (iteration 241): was `#define STAGES (DAT_0056b0c8->GetStageTable())` (StageTable is Game::trackSelect, FUN_00443620 = GetStageCount).
#define STAGES (&DAT_0056b0c8->trackSelect)

// A std::string whose append(const char*, n) the original calls out of line (0x403ba0) at every site.
typedef std::string StdString;
class PathString : public StdString {
public:
    PathString() {}
    PathString& operator=(const char* s)
    {
        StdString::operator=(s);
        return *this;
    }
    void AppendN(const char* s, size_t n);
    PathString& operator+=(const char* s)
    {
        AppendN(s, strlen(s));
        return *this;
    }
};
#pragma auto_inline(off)
void PathString::AppendN(const char* s, size_t n)
{
    append(s, n);
}
#pragma auto_inline(on)

// FUNCTION: RALLYTROPHY 0x4866b0
// Enters the finished stage in the record tables (local and, with /s, remote at game+0x139074) and fills the
// results block.
// `finished` is set for the local player; with the multiplayer option and !finished, other human players are
// entered. A new record saves the ghost replay.
// Ends by flushing the tables (0x4309b0) and saving data/highscores/sessionscores.hs (0x490820).
// History: analysis/history/unk_4856e0.md
void RaceMode::SubmitRecords(BYTE finished)
{
    ScoreRecord record;
    Player* best = 0;
    GetSystemTime(&record.date);
    if (DAT_00501454 && !finished) {
        if (!DAT_00501473) {
            for (unsigned int i = 0; i < m_players.size(); i++) {
                Player* p = m_players[i];
                if (p->active && p->unk30 && !p->local) {
                    strcpy(record.name, p->name);
                    record.unk1f = (BYTE)p->carModel;
                    record.unk1e = (BYTE)p->unk20;
                    for (int k = 0; k < 10; k++) {
                        record.splits[k] = p->splitTimes[1 + k];
                    }
                    record.time = 0;
                    record.SetUnk5c(p->unk1a20);
                    if (DAT_00501458) {
                        for (int lap = 0; lap < p->laps; lap++) {
                            record.time = p->splitTimes[91 + lap];
                            RECORDS->FUN_004901b0(&record, unk28 - 1, unk2c - 1);
                            if (DAT_00501471) {
                                DAT_0056b0c8->remoteRecords->FUN_004901b0(&record, unk28 - 1, unk2c - 1);
                            }
                        }
                    } else {
                        if (RECORDS->FUN_00490050(&record, unk28 - 1, unk2c - 1)) {
                            best = p;
                        }
                        if (DAT_00501471) {
                            DAT_0056b0c8->remoteRecords->FUN_00490050(&record, unk28 - 1, unk2c - 1);
                        }
                    }
                }
            }
            if (best) {
                SaveReplay(best);
            }
        }
    } else if (finished) {
        Player* p = m_localPlayer;
        m_newRecord = 0;
        strcpy(record.name, p->name);
        record.unk1f = (BYTE)p->carModel;
        record.unk1e = (BYTE)p->unk20;
        for (int k = 0; k < 10; k++) {
            record.splits[k] = p->splitTimes[1 + k];
        }
        record.time = 0;
        record.SetUnk5c(p->unk1a20);
        if (DAT_00501458) {
            for (int lap = 0; lap < p->laps; lap++) {
                record.time = p->splitTimes[91 + lap];
                if (!DAT_00501473) {
                    if (RECORDS->FUN_004901b0(&record, unk28 - 1, unk2c - 1)) {
                        m_newRecord = 1;
                    }
                    if (DAT_00501471) {
                        DAT_0056b0c8->remoteRecords->FUN_004901b0(&record, unk28 - 1, unk2c - 1);
                    }
                }
            }
        } else {
            RecordEntry* entry = RECORDS->GetRecordSkip3(unk28 - 1, unk2c - 1, 0, 0);
            int sum = 0;
            for (int i = 0; i < 10; i++) {
                int a = p->splitTimes[1 + i];
                int b = entry->splits[1 + i];
                if (i) {
                    a -= p->splitTimes[i];
                    b -= entry->splits[i];
                }
                FormatTime(a, m_stageTimes[i]);
                FormatTime(b, m_recordStageTimes[i]);
                FormatSessionTime(a - b, m_stageDeltas[i]);
                sum += a - b;
            }
            p->splitTimes[100] = sum;
            FormatSessionTime(sum, m_totalDelta);
            FormatTime(p->splitTimes[10], m_totalTime);
            FormatTime(entry->splits[10], m_recordTotalTime);
            strcpy(m_playerName, p->name);
            strcpy(m_recordName, entry->name);
            m_carText = GetText(0x138 + p->carModel);
            m_recordCarText = GetText(0x138 + entry->unk1f);
            if (!DAT_00501473) {
                m_newRecord = RECORDS->FUN_00490050(&record, unk28 - 1, unk2c - 1);
                if (DAT_00501471) {
                    DAT_0056b0c8->remoteRecords->FUN_00490050(&record, unk28 - 1, unk2c - 1);
                }
            }
            if (m_newRecord && p) {
                SaveReplay(p);
            }
        }
    }
    DAT_0056b0c8->SaveHighscores();
    if (DAT_00501471) {
        DAT_0056b0c8->remoteRecords->Save("data/highscores/sessionscores.hs");
    }
}

// FUNCTION: RALLYTROPHY 0x486d20
// At the end of a rally (last stage, single player) enters the total time in the record tables, then flushes them
// like SubmitRecords.
// History: analysis/history/unk_4856e0.md
void RaceMode::SubmitRally()
{
    if (DAT_00501458 || DAT_00501464 > 1) {
        return;
    }
    int rally = unk28;
    int stages = STAGES->GetStageCount(rally);
    if (unk2c != stages) {
        return;
    }
    ScoreRecord record;
    GetSystemTime(&record.date);
    int mode;
    if (DAT_00501454) {
        mode = 2;
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* p = m_players[i];
            if (p->resultCount == stages && !p->local && !DAT_00501473) {
                strcpy(record.name, p->name);
                record.unk1f = (BYTE)p->carModel;
                record.unk1e = (BYTE)p->unk20;
                memset(record.splits, 0, sizeof(record.splits));
                record.time = 0;
                record.SetUnk5c(p->unk1a20);
                for (int k = 0; k < stages; k++) {
                    record.time += p->results[k];
                }
                RECORDS->FUN_00490310(&record, rally - 1, 2);
                if (DAT_00501471) {
                    DAT_0056b0c8->remoteRecords->FUN_00490310(&record, rally - 1, 2);
                }
            }
        }
    } else {
        mode = DAT_0050132c;
    }
    Player* p = m_localPlayer;
    if (p->resultCount == stages) {
        strcpy(record.name, p->name);
        record.unk1f = (BYTE)p->carModel;
        record.unk1e = (BYTE)p->unk20;
        memset(record.splits, 0, sizeof(record.splits));
        record.time = 0;
        record.SetUnk5c(p->unk1a20);
        for (int k = 0; k < stages; k++) {
            record.time += p->results[k];
        }
        if (!DAT_00501473) {
            RECORDS->FUN_00490310(&record, rally - 1, mode);
            if (DAT_00501471) {
                DAT_0056b0c8->remoteRecords->FUN_00490310(&record, rally - 1, mode);
            }
        }
    }
    DAT_0056b0c8->SaveHighscores();
    if (DAT_00501471) {
        DAT_0056b0c8->remoteRecords->Save("data/highscores/sessionscores.hs");
    }
}

// FUNCTION: RALLYTROPHY 0x48de10
// Loads the ghost for the current rally and stage from the replay files, if both exist: the .ini
// holds the 0x1c-byte header (magic 0x20010730, player+0x2c, five car setup values), the .rep the
// recorded car data.
void RaceMode::LoadReplay()
{
    DeleteGhost();
    PathString path;
    path = "data/replay/replay";
    char number[8];
    _itoa(unk28, number, 10);
    path += number;
    path += "_";
    _itoa(unk2c, number, 10);
    path += number;
    PathString ini, rep;
    ini = path;
    ini += ".ini";
    rep = path;
    rep += ".rep";
    if (!File::Exists(ini.c_str()) || !File::Exists(rep.c_str())) {
        return;
    }
    File file;
    file.Open(ini.c_str(), 0x81);
    int size = file.GetSize();
    if (size == 0x1c) {
        file.Read(&DAT_00565390, size);
        file.Close();
        if (DAT_00565390.magic == 0x20010730) {
            Player* ghost = new Player(0, 1);
            ghost->carModel = DAT_00565390.unk2c;
            m_ghost = ghost;
            ghost->CreateCar();
            Car* car = ghost->car;
            car->AttachStage(m_stage, 0);
            car->LoadTyreDynamics(DAT_00565390.setup.value[0]);
            car->SetGearingPreset(DAT_00565390.setup.value[1]);
            car->SetSuspensionPreset(DAT_00565390.setup.value[2]);
            car->SetBalancePreset(DAT_00565390.setup.value[3]);
            car->SetSteeringPreset(DAT_00565390.setup.value[4]);
            car->LoadReplay(rep.c_str());
            car->ReloadTextures((int)DAT_0056b0ac);
            car->SetMaterialMode(1);
        }
    } else {
        file.Close();
    }
}

// FUNCTION: RALLYTROPHY 0x48e1f0
// Each header value goes through its own block-scoped temp; that keeps the loads from being hoisted over stores.
// Saves the ghost of a player: data/replay/replay<rally>_<stage>.ini holds the header (the car's
// five setup values), .rep the recorded car data (Car 0x465550).
void RaceMode::SaveReplay(Player* player)
{
    PathString path;
    path = "data/replay/replay";
    char number[8];
    _itoa(unk28, number, 10);
    path += number;
    path += "_";
    _itoa(unk2c, number, 10);
    path += number;
    PathString ini, rep;
    ini = path;
    ini += ".ini";
    rep = path;
    rep += ".rep";
    Car* car = player->car;
    { int t = player->carModel; DAT_00565370.unk2c = t; }
    { int t = car->setup[0]; DAT_00565370.setup.value[0] = t; }
    { int t = car->setup[1]; DAT_00565370.setup.value[1] = t; }
    { int t = car->setup[2]; DAT_00565370.setup.value[2] = t; }
    { int t = car->setup[3]; DAT_00565370.setup.value[3] = t; }
    DAT_00565370.magic = 0x20010730;
    { int t = car->setup[4]; DAT_00565370.setup.value[4] = t; }
    File file;
    file.Open(ini.c_str(), 0x82);
    file.Write(&DAT_00565370, 0x1c);
    file.Close();
    car->SaveReplay(rep.c_str());
}

// FUNCTION: RALLYTROPHY 0x4899a0
// The local static (ScreenPoint 340,555; guard 0x5653f8) is never read; its atexit thunk is 0x48a060.
// Rally summary screen: title, the three result columns and the continue prompt.
// Returns 1 when a key was pressed (the keys are cleared).
int RaceMode::RallySummary(int unused)
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    int result = 0;
    int pressed = 0;
    if (DAT_0057ba35) {
        pressed = 1;
    }
    if (DAT_0057ba20 || pressed) {
        result = 1;
        DAT_0056b0bc->ClearKeys();
    }
    if (!result) {
        static ScreenPoint position(340.0f, 555.0f);
        float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
        float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
        m_image->Draw(DAT_0056b0ac, 0);
        Color color;
        color.value = 0xffffffff;
        text->SetScale(sx, sy);
        text->color.value = color.value;
        Vec2 pos;
        pos.y = 27.0f;
        pos.x = DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(0x102), 0) * 0.5f;
        text->Print(DAT_0056b0ac, pos.x, sy * 27.0f, GetText(0x102), 0, 1.0f, 1.0f);
        color.value = 0xfffbb44f;
        text->color.value = color.value;
        pos.x = DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(0x103), 0) * 0.5f;
        if (m_newRecord) {
            text->Print(DAT_0056b0ac, pos.x, sy * 685.0f, GetText(0x103), 0, 1.0f, 1.0f);
        }
        text->SetScale(sx * 0.85f, sy * 0.85f);
        color.value = 0xffffffff;
        text->color.value = color.value;
        float y1 = sy * 91.0f;
        float x1 = sx * 153.0f;
        text->Print(DAT_0056b0ac, x1, y1, GetText(0x104), 0, 1.0f, 1.0f);
        float x3 = sx * 652.0f;
        text->Print(DAT_0056b0ac, x3, y1, GetText(0x105), 0, 1.0f, 1.0f);
        float y2 = sy * 219.0f;
        text->Print(DAT_0056b0ac, x1, y2, GetText(0x106), 0, 1.0f, 1.0f);
        text->Print(DAT_0056b0ac, x3, y2, GetText(0x106), 0, 1.0f, 1.0f);
        float y3 = sy * 123.0f;
        text->Print(DAT_0056b0ac, x1, y3, m_playerName, 0, 1.0f, 1.0f);
        text->Print(DAT_0056b0ac, x3, y3, m_recordName, 0, 1.0f, 1.0f);
        float y4 = sy * 155.0f;
        text->Print(DAT_0056b0ac, x1, y4, m_carText, 0, 1.0f, 1.0f);
        text->Print(DAT_0056b0ac, x3, y4, m_recordCarText, 0, 1.0f, 1.0f);
        float y = sy * 251.0f;
        float xA = sx * 243.0f;
        float xB = sx * 742.0f;
        float xC = sx * 564.0f;
        float step = sy * 32.0f;
        for (int i = 0; i < 10; i++) {
            text->Print(DAT_0056b0ac, xA, y, m_stageTimes[i], 0, 1.0f, 1.0f);
            text->Print(DAT_0056b0ac, xB, y, m_recordStageTimes[i], 0, 1.0f, 1.0f);
            DWORD tint;
            char sign = m_stageDeltas[i][0];
            if (sign == '+') {
                tint = DAT_00508bf4;
            } else if (sign == '-') {
                tint = DAT_00508bf8;
            } else {
                goto draw;
            }
            text->color.value = tint;
        draw:
            text->Print(DAT_0056b0ac, xC - text->GetWidth(m_stageDeltas[i], 0), y, m_stageDeltas[i], 0, 1.0f, 1.0f);
            text->SetColor(ColorArg(0xffffffff));
            y += step;
        }
        float xr = sx * 243.0f - text->GetWidth(GetText(0x107), 0);
        float y5 = sy * 635.0f;
        text->Print(DAT_0056b0ac, xr, y5, GetText(0x107), 0, 1.0f, 1.0f);
        text->Print(DAT_0056b0ac, sx * 243.0f, y5, m_totalTime, 0, 1.0f, 1.0f);
        text->Print(DAT_0056b0ac, sx * 742.0f, y5, m_recordTotalTime, 0, 1.0f, 1.0f);
        DWORD tint;
        char sign = m_totalDelta[0];
        if (sign == '+') {
            tint = DAT_00508bf4;
        } else if (sign == '-') {
            tint = DAT_00508bf8;
        } else {
            goto draw2;
        }
        text->color.value = tint;
    draw2:
        text->Print(DAT_0056b0ac, sx * 564.0f - text->GetWidth(m_totalDelta, 0), y5, m_totalDelta, 0, 1.0f, 1.0f);
        text->SetColor(ColorArg(0xffffffff));
        text->SetScale(sx, sy);
    }
    int width = DAT_0056b0ac->GetWidth();
    text->Print(DAT_0056b0ac, width * 0.5f - text->GetWidth(GetText(0x117), 0) * 0.5f,
        DAT_0056aeac * 710.0f, GetText(0x117), 0, 1.0f, 1.0f);
    return result;
}

// A std::string (VC6 layout) whose _Tidy, _Grow, _Eos and append(s, n) the original calls out of line
// (0x402700, 0x402980, 0x402960, 0x403ba0) while it inlines the destructor (_Tidy(true)). The members are
// declared only: the calls stay external, like TextString::Tidy.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class LapText {
public:
    LapText(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    LapText(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        size_t n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    ~LapText() { Free(true); }
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free(bool built)              // std::string::_Tidy, expanded inline
    {
        if (!built || ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, reserve = 0;
    }
    void Tidy(bool built);             // 0x402700
    bool Grow(size_t n, bool trim);    // 0x402980
    void Eos(size_t n);                // 0x402960
    void Append(const char* s, size_t n); // 0x403ba0
    void Assign(const char* s)
    {
        size_t n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};

// A per-stage record of the game object (0x5e8 bytes each, from +0x3680).

// Localised name of a player's car type (strings 0x138 onward; index = Player::unk2c).
static inline const char* CarTypeName(int type)
{
    return GetText(type + 0x138);
}

// FUNCTION: RALLYTROPHY 0x48a070
// Stage results table: collects the players that finished every stage (sorted by FUN_00491f70), writes
// their place to Player+0x1a58/0x1a5c and draws title, rows (rank, country, name, time) and the prompt.
// Returns 1 when the continue key was pressed and the results are final.
// The player count is the global itself (`DAT_00565494[DAT_00565490++] = player`), which VC6 keeps in a register
// across the loop; the place numbers are two separate stores through a Player* local.
// History: analysis/history/unk_4856e0.md
int RaceMode::DrawStageResults(int recompute)
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    int stageCount = m_stage->stageCount;
    if (recompute) {
        resultsFinal = 0;
    } else if (resultsFinal) {
        goto draw;
    }
    {
        DAT_00565490 = 0;
        int unfinished = 0;
        for (unsigned int j = 0; j < m_players.size(); j++) {
            Player* player = m_players[j];
            if (player->resultCount == stageCount) {
                DAT_00565494[DAT_00565490++] = player;
            } else if (player->active) {
                unfinished++;
            }
        }
        if (unfinished == 0) {
            resultsFinal = 1;
        }
        qsort(DAT_00565494, DAT_00565490, 4, CompareByStageTime);
        for (int i = 0; i < DAT_00565490; i++) {
            Player* p = DAT_00565494[i];
            p->place = i + 1;
            p->unk1a58 = i + 1;
        }
        if (resultsFinal && DAT_00501454) {
            SendGrid(0);
        }
    }
draw:
    float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    int pressed = 0;
    m_image->Draw(DAT_0056b0ac, 0);
    Color color;
    text->scaleX = sx;
    color.value = 0xffffffff;
    text->scaleY = sy;
    text->color.value = color.value;
    static Vec2 titlePos;
    LapText title(GetText(0x108));
    title.Append(" - ", strlen(" - "));
    int stageIndex = m_stage->trackNumber;
    const char* name = GetText(stageIndex + 0xb4);
    title.Append(name, strlen(name));
    title.Append(" ", strlen(" "));
    name = GetText(0x1a);
    title.Append(name, strlen(name));
    title.Append(" ", strlen(" "));
    int shown;
    if (DAT_00501458) {
        shown = stageCount - ((StageRecordGameView*)DAT_0056b0c8)->records[stageIndex].best;
    } else {
        shown = stageCount;
    }
    char number[32];
    _itoa(shown, number, 10);
    title.Append(number, strlen(number));
    titlePos.y = 45.0f;
    titlePos.x = DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(title.c_str(), 0) * 0.5f;
    text->Print(DAT_0056b0ac, titlePos.x, titlePos.y * sy, title.c_str(), 0, 1.0f, 1.0f);
    float sx85 = sx * 0.85f;
    text->SetScale(sx85, sy * 0.85f);
    float y76 = sy * 76.0f;
    text->Print(DAT_0056b0ac, sx * 184.0f, y76, GetText(0x95), 0, 1.0f, 1.0f);
    text->Print(DAT_0056b0ac, sx * 510.0f, y76, GetText(0x61), 0, 1.0f, 1.0f);
    text->Print(DAT_0056b0ac, sx * 794.0f, y76, GetText(0xfb), 0, 1.0f, 1.0f);
    float y = sy * 116.0f;
    float x184 = sx * 184.0f;
    float x234 = sx * 234.0f;
    float x510 = sx * 510.0f;
    float x894 = sx * 894.0f;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot32(3);`: commit f85f30c).
    DAT_0056b0ac->vf32(3);
    int refTime;
    if (DAT_00565490) {
        refTime = DAT_00565494[0]->GetStageTime();
    }
    int i = 0;
    if (DAT_00565490 > 0) {
        Player* local = m_localPlayer;
        do {
            if (DAT_00565494[i] == local) {
                color.value = DAT_00508bf0;
            } else if (i == 0) {
                color.value = DAT_00508be8;
            } else if (DAT_00565494[i]->roundState == 0 && DAT_00501334 > 1) {
                color.value = DAT_00508bec;
            } else {
                color.value = 0xffffffff;
            }
            text->color.value = color.value;
            char timeText[12];
            if (i == 0) {
                FormatTime(DAT_00565494[i]->GetStageTime(), timeText);
                DAT_00565494[i]->splitTimes[100] = 0;
            } else {
                FormatSessionTime(DAT_00565494[i]->GetStageTime() - refTime, timeText);
                DAT_00565494[i]->splitTimes[100] = DAT_00565494[i]->GetStageTime() - refTime;
            }
            char rank[32]; // 2026-11-11: sized to the original frame (was 12; 165 -> 154 insns)
            _itoa(i + 1, rank, 10);
            text->Print(DAT_0056b0ac, x184 - text->GetWidth(rank, 0), y, rank, 0, 1.0f, 1.0f);
            text->Print(DAT_0056b0ac, x510, y, CarTypeName(DAT_00565494[i]->carModel), 0, 1.0f, 1.0f);
            text->Print(DAT_0056b0ac, x894 - text->GetWidth(timeText, 0), y, timeText, 0, 1.0f, 1.0f);
            text->scaleX = 1.0f;
            float scale = (x510 - x234 - 10.0f) / text->GetWidth(DAT_00565494[i]->name, 0);
            if (scale > 0.85f) {
                scale = 0.85f;
            }
            text->scaleX = scale * sx;
            text->Print(DAT_0056b0ac, x234, y, DAT_00565494[i]->name, 0, 1.0f, 1.0f);
            text->scaleX = sx85;
            DAT_0056b0c8->FUN_004360c0(DAT_0056aea8 * 194.0f, sy * 6.0f + y, 32.0f, 16.0f, DAT_00565494[i]->unk20);
            y += sy * 28.0f;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot32(3);`: commit f85f30c).
            DAT_0056b0ac->vf32(3);
            i++;
        } while (i < DAT_00565490);
    }
    color.value = 0xffffffff;
    text->color.value = color.value;
    int result = 0;
    if (DAT_0057ba35) {
        pressed = 1;
    }
    if (DAT_0057ba20) {
        pressed = 1;
    }
    int done = resultsFinal;
    if (DAT_00501454 && m_localPlayer->startSlotAssigned == 0) {
        done = 0;
    }
    const char* label;
    if (done) {
        label = GetText(0x117);
    } else {
        label = GetText(0x11d);
    }
    if (pressed && done) {
        result = 1;
        DAT_0056b0bc->ClearKeys();
    }
    text->SetScale(sx, sy);
    text->Print(DAT_0056b0ac, DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(label, 0) * 0.5f,
        sy * 710.0f, label, 0, 1.0f, 1.0f);
    return result;
}

// FUNCTION: RALLYTROPHY 0x48a920
// Same idioms as DrawStageResults: the place loop counts against the global itself through a Player* local,
// and the Color is default-constructed (EH state) before its value store.
// Totals table: sorts the players collected by 0x48a070 by their summed stage times, writes the place
// to Player+0x1a5c and draws title, rows (rank, country, name, total time) and the prompt.
// Returns 1 when a key was pressed (the keys are cleared).
// History: analysis/history/unk_4856e0.md
int RaceMode::DrawTotalResults(int sort)
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    LapText title;
    if (sort) {
        qsort(DAT_00565494, DAT_00565490, 4, CompareByTotal);
        for (int i = 0; i < DAT_00565490; i++) {
            Player* p = DAT_00565494[i];
            p->place = i + 1;
        }
    }
    int pressed = 0;
    static ScreenPoint resultPos(429.0f, 27.0f);
    static ScreenPoint promptPos(340.0f, 555.0f);
    float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    m_image->Draw(DAT_0056b0ac, 0);
    Color color;
    color.value = 0xffffffff;
    text->scaleX = sx;
    text->scaleY = sy;
    text->color.value = color.value;
    static Vec2 titlePos;
    title.Assign(GetText(0x10a));
    title.Append(" - ", strlen(" - "));
    const char* name = GetText(m_stage->trackNumber + 0xb4);
    title.Append(name, strlen(name));
    titlePos.y = 45.0f;
    titlePos.x = DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(title.c_str(), 0) * 0.5f;
    text->Print(DAT_0056b0ac, titlePos.x, titlePos.y * sy, title.c_str(), 0, 1.0f, 1.0f);
    float sx85 = sx * 0.85f;
    text->SetScale(sx85, sy * 0.85f);
    float y76 = sy * 76.0f;
    text->Print(DAT_0056b0ac, sx * 184.0f, y76, GetText(0x95), 0, 1.0f, 1.0f);
    text->Print(DAT_0056b0ac, sx * 510.0f, y76, GetText(0x61), 0, 1.0f, 1.0f);
    text->Print(DAT_0056b0ac, sx * 794.0f, y76, GetText(0xfb), 0, 1.0f, 1.0f);
    float y = sy * 116.0f;
    float x184 = sx * 184.0f;
    float x234 = sx * 234.0f;
    float x510 = sx * 510.0f;
    float x894 = sx * 894.0f;
    int best = 0;
    int i = 0;
    if (DAT_00565490 > 0) {
        Player* local = m_localPlayer;
        do {
            if (DAT_00565494[i] == local) {
                color.value = DAT_00508bf0;
            } else if (i == 0) {
                color.value = DAT_00508be8;
            } else if (DAT_00565494[i]->roundState == 0 && DAT_00501334 > 1) {
                color.value = DAT_00508bec;
            } else {
                color.value = 0xffffffff;
            }
            text->color.value = color.value;
            int total = 0;
            int count = DAT_00565494[i]->resultCount;
            for (int k = 0; k < count; k++) {
                total += DAT_00565494[i]->results[k];
            }
            char timeText[12];
            if (i == 0) {
                best = total;
                FormatTime(total, timeText);
            } else {
                FormatSessionTime(total - best, timeText);
            }
            char rank[32]; // 2026-11-11: sized to the original frame (was 12; 1088 -> 605 bytes differ)
            _itoa(i + 1, rank, 10);
            text->Print(DAT_0056b0ac, x184 - text->GetWidth(rank, 0), y, rank, 0, 1.0f, 1.0f);
            text->Print(DAT_0056b0ac, x510, y, CarTypeName(DAT_00565494[i]->carModel), 0, 1.0f, 1.0f);
            text->Print(DAT_0056b0ac, x894 - text->GetWidth(timeText, 0), y, timeText, 0, 1.0f, 1.0f);
            text->scaleX = 1.0f;
            float scale = (x510 - x234 - 10.0f) / text->GetWidth(DAT_00565494[i]->name, 0);
            if (scale > 0.85f) {
                scale = 0.85f;
            }
            text->scaleX = scale * sx;
            text->Print(DAT_0056b0ac, x234, y, DAT_00565494[i]->name, 0, 1.0f, 1.0f);
            text->scaleX = sx85;
            DAT_0056b0c8->FUN_004360c0(DAT_0056aea8 * 194.0f, sy * 6.0f + y, 32.0f, 16.0f, DAT_00565494[i]->unk20);
            y += sy * 28.0f;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot32(3);`: commit f85f30c).
            DAT_0056b0ac->vf32(3);
            i++;
        } while (i < DAT_00565490);
    }
    color.value = 0xffffffff;
    text->color.value = color.value;
    int result = 0;
    if (DAT_0057ba35) {
        pressed = 1;
    }
    if (DAT_0057ba20 || pressed) {
        result = 1;
        DAT_0056b0bc->ClearKeys();
    }
    text->SetScale(sx, sy);
    text->Print(DAT_0056b0ac, DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(0x117), 0) * 0.5f,
        sy * 710.0f, GetText(0x117), 0, 1.0f, 1.0f);
    return result;
}

// File-scope ScreenPoint statics (original: 0x4856e0-0x485a2b): per object a wrapper
// (_$E, the CRT initializer), the initialiser, the atexit registration and the empty
// destructor thunk. The _$E numbers follow the order of the definitions and the headers.

// FUNCTION: RALLYTROPHY 0x4856e0
// SYMBOL: _$E21
typedef void Generated_4856e0();

// FUNCTION: RALLYTROPHY 0x4856f0
// SYMBOL: _$E18
typedef void Generated_4856f0();

// FUNCTION: RALLYTROPHY 0x485710
// SYMBOL: _$E20
typedef void Generated_485710();

// FUNCTION: RALLYTROPHY 0x485720
// SYMBOL: _$E19
typedef void Generated_485720();

// FUNCTION: RALLYTROPHY 0x485730
// SYMBOL: _$E26
typedef void Generated_485730();

// FUNCTION: RALLYTROPHY 0x485740
// SYMBOL: _$E23
typedef void Generated_485740();

// FUNCTION: RALLYTROPHY 0x485760
// SYMBOL: _$E25
typedef void Generated_485760();

// FUNCTION: RALLYTROPHY 0x485770
// SYMBOL: _$E24
typedef void Generated_485770();

// FUNCTION: RALLYTROPHY 0x485780
// SYMBOL: _$E31
typedef void Generated_485780();

// FUNCTION: RALLYTROPHY 0x485790
// SYMBOL: _$E28
typedef void Generated_485790();

// FUNCTION: RALLYTROPHY 0x4857b0
// SYMBOL: _$E30
typedef void Generated_4857b0();

// FUNCTION: RALLYTROPHY 0x4857c0
// SYMBOL: _$E29
typedef void Generated_4857c0();

// FUNCTION: RALLYTROPHY 0x4857d0
// SYMBOL: _$E36
typedef void Generated_4857d0();

// FUNCTION: RALLYTROPHY 0x4857e0
// SYMBOL: _$E33
typedef void Generated_4857e0();

// FUNCTION: RALLYTROPHY 0x485800
// SYMBOL: _$E35
typedef void Generated_485800();

// FUNCTION: RALLYTROPHY 0x485810
// SYMBOL: _$E34
typedef void Generated_485810();

// FUNCTION: RALLYTROPHY 0x485820
// SYMBOL: _$E41
typedef void Generated_485820();

// FUNCTION: RALLYTROPHY 0x485830
// SYMBOL: _$E38
typedef void Generated_485830();

// FUNCTION: RALLYTROPHY 0x485850
// SYMBOL: _$E40
typedef void Generated_485850();

// FUNCTION: RALLYTROPHY 0x485860
// SYMBOL: _$E39
typedef void Generated_485860();

// FUNCTION: RALLYTROPHY 0x485870
// SYMBOL: _$E46
typedef void Generated_485870();

// FUNCTION: RALLYTROPHY 0x485880
// SYMBOL: _$E43
typedef void Generated_485880();

// FUNCTION: RALLYTROPHY 0x4858a0
// SYMBOL: _$E45
typedef void Generated_4858a0();

// FUNCTION: RALLYTROPHY 0x4858b0
// SYMBOL: _$E44
typedef void Generated_4858b0();

// FUNCTION: RALLYTROPHY 0x4858c0
// SYMBOL: _$E51
typedef void Generated_4858c0();

// FUNCTION: RALLYTROPHY 0x4858d0
// SYMBOL: _$E48
typedef void Generated_4858d0();

// FUNCTION: RALLYTROPHY 0x4858f0
// SYMBOL: _$E50
typedef void Generated_4858f0();

// FUNCTION: RALLYTROPHY 0x485900
// SYMBOL: _$E49
typedef void Generated_485900();

// FUNCTION: RALLYTROPHY 0x485910
// SYMBOL: _$E56
typedef void Generated_485910();

// FUNCTION: RALLYTROPHY 0x485920
// SYMBOL: _$E53
typedef void Generated_485920();

// FUNCTION: RALLYTROPHY 0x485940
// SYMBOL: _$E55
typedef void Generated_485940();

// FUNCTION: RALLYTROPHY 0x485950
// SYMBOL: _$E54
typedef void Generated_485950();

// FUNCTION: RALLYTROPHY 0x485960
// SYMBOL: _$E61
typedef void Generated_485960();

// FUNCTION: RALLYTROPHY 0x485970
// SYMBOL: _$E58
typedef void Generated_485970();

// FUNCTION: RALLYTROPHY 0x485990
// SYMBOL: _$E60
typedef void Generated_485990();

// FUNCTION: RALLYTROPHY 0x4859a0
// SYMBOL: _$E59
typedef void Generated_4859a0();

// FUNCTION: RALLYTROPHY 0x485d80
// SYMBOL: ??_GRaceMode@@UAEPAXI@Z
// RaceMode scalar deleting destructor
typedef void Generated_485d80();

extern unsigned char DAT_0057ba28[0x100];

// 0x4243b0 (visible but kept out of line so the caller sees a non-throwing body).
#pragma auto_inline(off)
void WrappedGlyphFont::SetColor(ColorArg c)
{
    color.value = c.value;
}
#pragma auto_inline(on)

#pragma warning(disable: 4800)
// bool-returning inline: its ternary gives the original's byte-wide `and al,1 / neg al / sbb / neg`.
static inline bool OddVariant(char c) { return c & 1; }
// FUNCTION: RALLYTROPHY 0x48cca0
// Draws a titled message screen over the in-game image; returns 1 once Return or the mouse button was pressed.
// Id is a ternary over a bool inline (OddVariant); first Print's y is its own variable (y0), `float y = y2;` after.
// History: analysis/history/unk_4856e0.md
int RaceMode::FUN_0048cca0(int unused, int variant)
{

    WrappedGlyphFont* text = DAT_0056b0c8->text;
    m_image->Draw(DAT_0056b0ac, 0);
    text->SetColorObj(Color(DAT_00508bf0));
    float y0 = DAT_0056aeac * 90.0f;
    float y2 = DAT_0056aeac * 240.0f;
    int result = 0;
    float step = DAT_0056aeac * 64.0f;
    text->SetScale(DAT_0056aea8 * 1.2f, DAT_0056aeac * 1.2f);
    text->Print(DAT_0056b0ac, DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(0x166), 0) * 0.5f, y0, GetText(0x166), 0, 1.0f, 1.0f);
    float y = y2;
    text->SetColor(ColorArg(0xffffffff));
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
    if (variant) {
        int id = OddVariant((char)variant) ? 0x162 : 0x161;
        text->Print(DAT_0056b0ac, DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(id), 0) * 0.5f, y, GetText(id), 0, 1.0f, 1.0f);
        y += step;
    }
    text->Print(DAT_0056b0ac, DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(0x167), 0) * 0.5f, y, GetText(0x167), 0, 1.0f, 1.0f);
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
    text->Print(DAT_0056b0ac, DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(0x117), 0) * 0.5f, DAT_0056aeac * 710.0f, GetText(0x117), 0, 1.0f, 1.0f);
    int pressed = 0; if (DAT_0057ba28[13]) pressed = 1;
    if (DAT_0057ba20 || pressed) {
        result = 1;
        DAT_0056b0bc->ClearKeys();
    }
    return result;
}

// The mouse object DAT_0056b0c0 (input hooks): its accessors are tiny
// functions at 0x4243c0 (position) and 0x4b6d00 (set the cursor position).
// 2026-12-19 (iteration 275): MouseHud retired: DAT_0056b0c0 is the MouseInput (rallytrophy.h, was T_56b0c0) with these two
// members, and HudPoint is Vec2. Old text:
#if 0
class MouseHud : public T_56b0c0 {
public:
    HudPoint* GetPosition();                       // 0x4243c0: &DAT_0057ba00
    void SetPosition(HudPoint* position);          // 0x4b6d00
};
#endif
extern DWORD DAT_00508bfc;             // menu text colour
extern DWORD DAT_00508c04;             // menu entry colour
extern DWORD DAT_00508c0c;             // selected menu entry colour
extern float DAT_0057ba00;
// A sound object inside the game object (offset from DAT_0056b0c8).
// 2026-12-14: tried GameView members for these (0x139294 lies inside sounds[0], whose size is 0x150): any added declaration in unk_481390.h flips the LoadConfig reactor, so the macro stays.
// 2026-12-15 (iteration 199): GameView has soundMove/soundSelect/soundBack/soundLimit now (Game's names); the SOUND_AT macro is gone.


// FUNCTION: RALLYTROPHY 0x48d7f0
// The race options menu: five entries (four volume sliders with +/- arrows, and "back"), driven by the keyboard
// and the mouse. `init` re-selects the entry under the mouse. Returns -1 when the menu is closed, otherwise 1.
// Title colour via inline SetColorObj(Color(...)); item (1, 1) scale assigned in both arms; cursor is an RM_Pt
// temporary.
// History: analysis/history/unk_4856e0.md
int RaceMode::OptionsMenu(bool init)
{
    float scaleX = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float scaleY = DAT_0056b0ac->GetHeight() * (1.0f / 768.0f);
    WrappedGlyphFont* text = DAT_0056b0c8->bigText;
    int result = 1;
    int i;
    int minusOne = -1;
    if (init) {
        DAT_0056b0bc->ClearKeys();
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
        for (i = 0; i < 5; i++) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
            if (m_ui[i]->Contains(*DAT_0056b0c0->GetPosition())) {
                unk24c = i;
            }
        }
    }
    if (DAT_0057ba28[0x1b]) {
        result = minusOne;
    }
    if (DAT_0057ba28[0x0d]) {
        if (unk24c == 4) {
            result = minusOne;
        } else {
            DAT_0056b0c8->soundSelect.Play();
        }
    }
    int dir = 0;
    if (DAT_0057ba28[0x28]) {
        dir = 1;
    }
    if (DAT_0057ba28[0x26]) {
        dir--;
    }
    if (dir) {
        unk24c += dir;
        if (unk24c < 0) {
            unk24c = 4;
        } else if (unk24c >= 5) {
            unk24c = 0;
        }
        int x = (int)(m_ui[unk24c]->GetTopLeft().x + (m_ui[unk24c]->GetBottomRight().x - m_ui[unk24c]->GetTopLeft().x) * 0.5f);
        int y = (int)(m_ui[unk24c]->GetTopLeft().y + (m_ui[unk24c]->GetBottomRight().y - m_ui[unk24c]->GetTopLeft().y) * 0.5f);
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
        // 2026-12-19 (iteration 275): the Vec2 temporary (previous line `DAT_0056b0c0->SetPosition(&RM_Pt(x * scaleX, y * scaleY));`, this iteration).
        DAT_0056b0c0->SetPosition(&Vec2(x * scaleX, y * scaleY));
    }
    for (i = 0; i < 5; i++) {
        if (unk24c != i) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
            if (m_ui[i]->Contains(*DAT_0056b0c0->GetPosition())) {
                unk24c = i;
                DAT_0056b0c8->soundMove.Play();
            }
        }
    }
    int step = 0;
    if (DAT_0057ba28[0x25]) {
        step = minusOne;
    }
    if (DAT_0057ba28[0x27]) {
        step++;
    }
    if (DAT_0057ba20) {
        HudPoint mouse = *(HudPoint*)&DAT_0057ba00;
        if (m_ui[5]->Contains(mouse)) {
            step--;
        }
        if (m_ui[6]->Contains(mouse)) {
            step++;
        }
        if (unk24c == 4) {
            result = minusOne;
        }
    }
    if (step) {
        switch (unk24c) {
        case 0:
            AdjustVolume(&DAT_00501438[0], step * 10);
            break;
        case 1:
            AdjustVolume(&DAT_00501438[1], step * 10);
            break;
        case 2:
            AdjustVolume(&DAT_00501438[2], step * 10);
            break;
        case 3:
            AdjustVolume(&DAT_00501438[3], step * 10);
            break;
        }
    }
    m_image->Draw(DAT_0056b0ac, 0);
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
    text->SetColorObj(Color(DAT_00508bfc));
    for (i = 0; i < 5; i++) {
        int selected = i == unk24c;
        Color color;
        HudPoint scale;
        if (selected) { color.value = DAT_00508c0c; scale.x = 1.0f; scale.y = 1.0f; }
        else { color.value = DAT_00508c04; scale.x = 1.0f; scale.y = 1.0f; }
        text->color.value = color.value;
        HudPoint position;
        position.x = DAT_0056aea8 * 600.0f;
        position.y = (i * 43.0f + 233.0f) * DAT_0056aeac;
        switch (i) {
        case 0:
            DrawSlider(position.x, position.y, DAT_00501438[0], selected);
            text->Print(DAT_0056b0ac, DAT_0056aea8 * 127.0f, position.y, GetText(0x5c), 0, scale.x, scale.y);
            break;
        case 1:
            DrawSlider(position.x, position.y, DAT_00501438[1], selected);
            text->Print(DAT_0056b0ac, DAT_0056aea8 * 127.0f, position.y, GetText(0x5d), 0, scale.x, scale.y);
            break;
        case 2:
            DrawSlider(position.x, position.y, DAT_00501438[2], selected);
            text->Print(DAT_0056b0ac, DAT_0056aea8 * 127.0f, position.y, GetText(0x5e), 0, scale.x, scale.y);
            break;
        case 3:
            DrawSlider(position.x, position.y, DAT_00501438[3], selected);
            text->Print(DAT_0056b0ac, DAT_0056aea8 * 127.0f, position.y, GetText(0x5f), 0, scale.x, scale.y);
            break;
        case 4:
            text->Print(DAT_0056b0ac, DAT_0056aea8 * 127.0f, DAT_0056aeac * 627.0f, GetText(0x18), 0, scale.x, scale.y);
            break;
        }
    }
    DAT_0056b0bc->ClearKeys();
    DAT_0057ba20 = 0;
    DAT_0057ba24 = 0;
    return result;
}

extern int DAT_00501454;
extern char DAT_00501472;
extern int DAT_00501464;

// FUNCTION: RALLYTROPHY 0x489300
// The pause menu: resume, options, restart, quit; sub-states in unk244/unk240. Returns 1 resume, -1 restart, -2
// quit, else 0.
// Entry colour is a default-constructed Color assigned from the ternary; y is a plain float local; `int activate =
// 0;` after the showRestart test.
// Title colour via the inline SetColorObj(Color(...)) between the two scale stores.
// History: analysis/history/unk_4856e0.md
int RaceMode::InGameMenu(int reset)
{
    WrappedGlyphFont* big = DAT_0056b0c8->bigText;
    WrappedGlyphFont* smallText = DAT_0056b0c8->smallText;
    int result = 0;
    HudPoint position;
    if (reset) {
        unk24c = 0;
        position.x = DAT_0056aea8 * 512.0f;
        position.y = DAT_0056aeac * 280.0f;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
        DAT_0056b0c0->SetPosition(&position);
    }
    smallText->scaleX = DAT_0056aea8 * 2.0f;
    smallText->SetColorObj(Color(DAT_00508bfc));
    smallText->scaleY = DAT_0056aeac * 2.0f;
    smallText->Print(DAT_0056b0ac, DAT_0056aea8 * 54.0f, DAT_0056aeac * 142.0f, GetText(0xae), 0, 1.0f, 1.0f);
    smallText->SetScale(DAT_0056aea8, DAT_0056aeac);
    int showRestart = 1;
    if (DAT_00501454 || DAT_00501472) {
        showRestart = 0;
    }
    int activate = 0;
    if (unk240 == 0 && unk244 == 0) {
        int dir = 0;
        if (DAT_0057ba28[0x26]) {
            dir = -1;
        }
        if (DAT_0057ba28[0x28]) {
            dir = 1;
        }
        unk24c += dir;
        if (unk24c < 0) {
            unk24c = 3;
        } else if (unk24c > 3) {
            unk24c = 0;
        }
        if (!showRestart && unk24c == 2) {
            if (dir == 1) {
                unk24c = 3;
            } else if (dir == -1) {
                unk24c = 1;
            }
        } else if (!dir) {
            goto moved;
        }
        position.x = DAT_0056aea8 * 512.0f;
        switch (unk24c) {
        case 0:
            position.y = DAT_0056aeac * 280.0f;
            break;
        case 1:
            position.y = DAT_0056aeac * 322.0f;
            break;
        case 2:
            position.y = DAT_0056aeac * 364.0f;
            break;
        case 3:
            if (showRestart) {
                position.y = DAT_0056aeac * 406.0f;
            } else {
                position.y = DAT_0056aeac * 364.0f;
            }
            break;
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
        DAT_0056b0c0->SetPosition(&position);
    moved:
        if (DAT_0057ba28[0x0d]) {
            activate = 1;
        }
        position = *(HudPoint*)&DAT_0057ba00;
        if (position.y < DAT_0056aeac * 304.0f) {
            unk24c = 0;
        } else if (position.y < DAT_0056aeac * 362.0f) {
            unk24c = 1;
        } else if (position.y < DAT_0056aeac * 404.0f && showRestart) {
            unk24c = 2;
        } else {
            unk24c = 3;
        }
        if (DAT_0057ba20) {
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
        } else if (!activate) {
            goto menu;
        }
        switch (unk24c) {
        case 0:
            result = 1;
            goto subMenu;
        case 1:
            unk244 = 1;
            break;
        case 2:
            result = -1;
            goto subMenu;
        case 3:
            DAT_0056b0bc->ClearKeys();
            unk240 = 1;
            break;
        }
    }
menu:
    if (unk244 == 0) {
        m_image->Draw(DAT_0056b0ac, 0);
        float y = DAT_0056aeac * 262.0f;
        float step = DAT_0056aeac * 42.0f;
        for (int i = 0; i < 4; i++) {
            if (showRestart || i != 2) {
                Color color;
                color.value = i == unk24c ? MenuColors::selected.value : MenuColors::normal.value;
                big->color.value = color.value;
                switch (i) {
                case 0:
            { const float x = DAT_0056b0ac->GetWidth() * 0.5f - big->GetWidth(GetText(0x17), 0) * 0.5f;
 big->Print(DAT_0056b0ac, x, y, GetText(0x17), 0, 1.0f, 1.0f); }
                    break;
                case 1:
            { const float x = DAT_0056b0ac->GetWidth() * 0.5f - big->GetWidth(GetText(0x2c), 0) * 0.5f;
 big->Print(DAT_0056b0ac, x, y, GetText(0x2c), 0, 1.0f, 1.0f); }
                    break;
                case 2:
                    if (DAT_00501464 != 1 && DAT_00501464 != 0) {
                        { const float x = DAT_0056b0ac->GetWidth() * 0.5f - big->GetWidth(GetText(0x153), 0) * 0.5f;
 big->Print(DAT_0056b0ac, x, y, GetText(0x153), 0, 1.0f, 1.0f); }
                    } else {
                        { const float x = DAT_0056b0ac->GetWidth() * 0.5f - big->GetWidth(GetText(0x154), 0) * 0.5f;
 big->Print(DAT_0056b0ac, x, y, GetText(0x154), 0, 1.0f, 1.0f); }
                    }
                    break;
                case 3:
            { const float x = DAT_0056b0ac->GetWidth() * 0.5f - big->GetWidth(GetText(0x1e), 0) * 0.5f;
 big->Print(DAT_0056b0ac, x, y, GetText(0x1e), 0, 1.0f, 1.0f); }
                    break;
                }
                y += step;
            }
        }
        goto done;
    }
subMenu:
    if (unk244) {
        if (OptionsMenu(false) == -1) {
            unk244 = 0;
        }
    }
done:
    if (unk240) {
        int answer = DAT_0056b0c8->ConfirmDialog(0);
        if (answer > -1) {
            unk240 = 0;
            if (answer == 0) {
                result = -2;
            }
        }
    }
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
    HudPoint* mouse = DAT_0056b0c0->GetPosition();
    DrawCursor(*mouse);
    return result;
}
// Destructor thunks of the function-local statics (the atexit callbacks): the empty ~ScreenPoint/~Vec2,
// one per static in declaration order; the linker lays them out in reverse order after each function.

// FUNCTION: RALLYTROPHY 0x48a060
// SYMBOL: _$E77
// Static destructor of FUN_004899a0
typedef void Generated_48a060();

// FUNCTION: RALLYTROPHY 0x48a910
// SYMBOL: _$E79
// Static destructor of DrawStageResults
typedef void Generated_48a910();

// FUNCTION: RALLYTROPHY 0x48b070
// SYMBOL: _$E81
// Static destructor of DrawTotalResults (first static)
typedef void Generated_48b070();

// FUNCTION: RALLYTROPHY 0x48b060
// SYMBOL: _$E82
// Static destructor of DrawTotalResults (second static)
typedef void Generated_48b060();

// FUNCTION: RALLYTROPHY 0x48b050
// SYMBOL: _$E83
// Static destructor of DrawTotalResults (third static)
typedef void Generated_48b050();

// ---- big draw functions ----

// NONMATCHING: RALLYTROPHY 0x48b080
// 2026-11-17 (~25 compiles, 143 insns unchanged): sx/sy/z order and placement, room/local in or before the loop, accumulate room. The original keeps a zero in ebp (`xor ebp,ebp`, `push ebp` for every flags argument, EH and z slot stores from it); every non-volatile zero form folds to `push 0`, so the volatile z stays.
// Tried 2026-10-31: 188->152 insns with `RaceMode* volatile self = this` (this reloaded from its slot) and a volatile-stored zero `z` used for every flags argument (the original keeps 0 in ebp); volatile/int copies of xRank/xCar/xPoints, count/min forms, decl-order swaps and plain z (constant-folded) gave nothing more; still differs in frame size (0x48 vs 0x58) and the float local slots.
// Tried 2026-11-01 re-pass: ~35 variants (no volatile self, plain z, result-first/result as flag arg, volatile award/count, point-loop forms, scored/count forms, iw/ih int locals, sy split, z placement); only iw/ih int locals before sx/sy helped (152->150 insns). Still differs: original keeps count/min in ebx/ebp (ours ebx/edi), spills this after push edi, and has 0x58 frame with xRank/xCar/xPoints copied through int regs at loop entry.
// Pass 2026-11-13: 145->143 insns (807->750 differing bytes): xName declared before y, volatile z store moved after the iw/ih reads (just before Draw). Tried and rejected: done/result/loop counter as the shared zero (ebp), `volatile int done` (139 insns but new volatile), reordered done tests, sx/sy/iw/ih/color order swaps, ternary min.
// 1390 vs 1422 bytes. Logic and all call sequences match; the original spills `this` to [esp+0x28] from entry,
// keeps count/min in ebx/ebp, keeps 0 in ebp for every flags argument, and has a 0x58 frame (this build 0x48). It
// also copies several float locals (xRank/xCar/xPoints) through integer registers at the loop entry and places
// the points string at [esp+0x78] (the dead argument slot); none of that was reproduced.
// Draws the championship points table after a race. With `award` set, the first six players of
// DAT_00565494 are scored (DAT_004ff054 = 10, 6, 4, 3, 2, 1) and ranked first. Returns 1 when a key
// press ends the screen.
// 2026-12-06 (rung 10, t2), NOT applied (bytes worse, 774-834 vs 750): the 0x48a920 levers (header Prints with `sx * 184.0f`
// expressions and xRank/xCar/xPoints declared after them; `color.value` written per branch) reproduce the original's
// float temp copies before the row loop, and an `int i = 0` declared before the first Draw makes VC6 hold the zero in ebp and
// push it as the flags argument (it reuses a register that already holds 0), as in 1.00. A row loop of
// `Player** pp = DAT_00565494; do { ... i++; _itoa(i, rank, 10); ... pp++; } while (i < DAT_00565490);` gives the original's
// edi cursor and `inc ebp; push ebp`. Still open: the original does not promote `this` (spilled at entry, count ebx,
// min ebp, cursor edi); without `volatile self` ours puts `this` in a callee-saved register and shifts count/min.
// Reusing one variable for min and the row counter changes nothing.
// 2026-12-08 (iteration 73, ~22 compiles, NOT applied): 0x48a070/0x48a920 idioms again. Header Prints as `sx * 184.0f` expressions with xRank/xCar/xPoints after them: 750 -> 785 (volatile self kept) / 848 (no volatile). Without `volatile self` and with `int z = 0` as flags AND row counter (`z++`, do-while): sizes 1392-1416, row loop and `inc ebp; push ebp` match, but flags pushes fold to `push 0` after the first Draw and `this` stays in ebx (copy kept at [esp] too); z at function top = 1424/847. Default-constructed `Color color; color.value = X;` = identical (750). do-while `int i` row counter with volatile self = 768. The unmatched core is the same: unfoldable zero in ebp, `this` spilled only, and a never-read zero store at [esp+0x38] next to the ih slot.
// 2026-12-08 (steering cleanup): removed `RaceMode* volatile self = this` and volatile z (now plain `int z = 0`). Steering bought: 1410 built/750 differing -> 1405/828 plain. Plain retries (i=z, done=z) identical, 828.
// 2026-12-08 (rung 7, ~60 compiles, partial): named `int bonus = DAT_004ff054[i]` in the award loop (its extra local takes the callee-saved register, so `this` is spilled at entry like the original): 1405/828 -> 1405/757 and 315 -> 223 differing insns. Header Prints as `sx * 184.0f` expressions with xRank/xName/xCar/xPoints declared after them, plus a do-while row loop over a `Player**` cursor with `int row` and a `Player* p` local: 1426 built/757 differing (194 insns). Not reproduced: count/min stay in ebp/ebx (original ebx/ebp; ternary, decl order, extra count uses, commuted add all unchanged), and the zero held in ebp for every header flags argument (all non-volatile zero forms still fold to `push 0` after the first Draw; z as row counter keeps only the first). (Merge review 2026-12-08: the single-use `int bonus = DAT_004ff054[i]` copy is temp-copy steering in a non-exact function and was NOT merged: without it 1427/829 (the cursor loop, inline header x expressions and dropped z kept for readability and the 17 -> 5 size gap). Restore it, tagged fakematch, only if the rest goes exact.)
// 2026-12-08 (iteration 90, ~300 compiles, rank sweep, NOT applied): copies/splits of count (`int n = count`, `lim = scored`, ternary/if2 min forms) and `RaceMode* self = this` change nothing (all 757 with the bonus copy). The lever is the zero's declaration position: `int z = 0;` declared AFTER the award block (just before iw/ih; at function top it is worse, 818) and reused as the row counter (do-while `z++`, `_itoa(z, ...)`, Draw/header Prints with `z` as flags) with the bonus copy gives count=ebx, min=ebp like the original (min and z share ebp, disjoint lifetimes), 1421 built / 743 differing / 116 insns, but is steering and not exact: header flags pushes still fold to `push 0` after the first Draw (z reset, z as k/i loop counter, split decl/init, GetWidth flags all unchanged), `mov [esp+N],ebp` slot store missing, and the award/k loops keep different scratch registers (p,old,bonus = ecx,edx,edi vs original edx,edi,ecx; k-loop limit edx vs original edi; `int n` limit local, do-while, `Player* q`, `+=`, commuted add, bonus-first order all unchanged or worse).
// 2026-12-09 (rung 2, ~60 compiles): size 1427 -> 1422, differing 829 -> 660, insdiff --norm lines 274 -> 96. Levers: inline one-argument `SetPoints(p, old + bonus)` setter in the award loop (its argument temp takes the register, so `this` is spilled at entry like the original: 274 -> 112 lines) and `int row = 0` declared at function scope before `Color color` (size becomes exact; plain declaration, no steering). Row cursor read as `(*pp)->` instead of a `p` local: size 1417-1421 but more lines (132-141); count/min forms, z/flags as row, row at other positions unchanged or worse. Still open: zero in ebp for flags pushes, count/min registers (ebx/ebp), loop scratch registers.
// Merge review 2026-12-09: NOT merged. The one-use __forceinline SetPoints setter is steering (unk1a54 is written directly in unk_44d260/unk_490950), and the row move alone is worse (1420 bytes, 292 lines vs base 274). Setter + row = 1422/660, 96 lines: a lead only if the function can go exact (then tag // fakematch:).
// 2026-12-09 (iteration 116, rung 2b, ~45 compiles, NOT applied): on top of setter + `int row` at scope, three more levers reach 84 insdiff lines / 1420 bytes / 6 differing hunks (from 274 / 1427): (1) `Player* p = DAT_00565494[k]; p->unk1a60 = k + 1;` in the rank loop, which makes VC6 hold the zero in ebp (`xor ebp,ebp`, `push ebp` for Draw, title GetWidth/Print and header Print 1); (2) the row loop reads `(*pp)->` instead of a `p` local (cursor in edi like the original); (3) `int done = 0;` declared between sx and sy (done is spilled to the stack as in the original, its zero stored from ebp). Setter and k-loop `p` are both needed (without the setter 174 lines, without the k-loop p 108). Left: header Prints 2 and 3 still fold the flags to `push 0` (using `row` there changes nothing), loop scratch registers (unk2c temp edx vs eax; device global loaded before the x argument instead of after), final tail device load order. Volatile done, volatile-free xCar/yHead variants, decl orders, itoa order, named car-name temp: no gain.
// 2026-12-13 (iteration 127, rung 3b, ~50 compiles, NOT applied): rebuilt the iteration-116 variant (setter + row at scope + k-loop p + (*pp)-> + done between sx and sy): 1420 bytes, 86 insdiff +/- lines (base 1427, 276). New: a named `int carIdx = (*pp)->unk2c + 0x138;` passed to FUN_00405380 in the row loop makes the whole row loop match (86 -> 12 lines, 1418 bytes; saved variant in the iteration's scratch, steering only). Left: (1) `or eax,-1; mov [color],eax` scheduled before the sx/sy loads (orig after), (2) title.y store before the fmul (orig after), (3) header Prints 2 and 3 push 0 instead of ebp (every variable/temp form folds; str/x temps, row/done as flags, row/done/sy/sx decl placement unchanged), (4) frame 0x5c vs 0x58: iw/ih fild temp sits in the dead award slot and sy shares it (orig: temp at 0x2c, sy at 0x10, sx at 0x14). No-iw/ih form: 1423 bytes, same lines. Natural-only row/done moves on the base are worse (294/265/283 lines).
// 2026-12-13 (iteration 128, rung 3b, ~65 compiles, NOT applied): from the iteration-127 steered lead (1418 bytes, 706 differing, 10 insdiff --norm lines). New finding on hunk (4): the original's dead `award` slot holds only the title fild temp, the header `sx * 184` CSE temp, the `points` _itoa buffer (lea [award]: a 12-byte buffer at the 4-byte arg slot) and the tail title temp; no named local. Ours lets `iw` take the slot and sy share it. `_itoa(..., (char*)&award, 10)` (pun, frame 0x58, sx/sy at the original 0x14/0x10, 1400 bytes, 688 differing, 10 lines; temps then stay out of the slot) is the only form that moved it; points as char[4]/char[8]/int/function-scope/other declaration spots, sx/sy/iw/ih declared at top, iw/ih in a block, one reused int, no iw/ih (1421 bytes, same 10 lines), award reused as done (sy/sx order right, done takes the slot) or result: no fix. (1) color store first: direct scaleX/scaleY stores, color before Draw, row after color, scale-first order unchanged or worse. (2) title.y: a `half` float split, `title.x -=`, double half, title.y after title.x unchanged or worse. (3) not re-tried beyond the notes.
// 2026-12-14 (iteration 144, rung 3b, ~42 compiles): natural-only rework, 1427/829/274 insdiff lines -> 1422/772/175: ternary `scored = count < 6 ? count : 6`, row loop reads `(*pp)->` (no p local; cursor in edi), `int done = 0;` declared between sx and sy (done spilled like the original), `int row = 0` inside the if block as before. Steered p-local in the rank loop (1422/795/266) and `+=`/commuted award add (worse, 288) not kept. No effect: count/room/yHead/local/row placement, `++row` in _itoa, iw/ih dropped (181 lines, 1416). Still open: `this` is promoted to ebp (original spills it, count ebx, min ebp, award scratch edx/edi/ecx), header Prints 2/3 flags (xor ebp,ebp zero), color store order, tail device load order.
// Merge review 2026-12-14 (iteration 144): the agent's file also had a one-use `Player* p = DAT_00565494[k];` in the rank loop (not in its report); removed: 1422/1422 bytes, 772 differing, 185 insdiff --norm lines (175 with it).
// 2026-12-19 (iteration 274, ~12 compiles): KEPT the original's buffer sizes: `char points[4]` (was 12) and `char rank[32]` (was 28, the size of the exact siblings DrawStageResults 0x48a070 / DrawTotalResults 0x48a920): frame `sub esp,0x58` like the original (was 0x5c), 772 -> 766 differing at 1422 bytes, raw insdiff 375 -> 323 -/+ lines (--norm 185, unchanged); ehcheck: Color's state-0 offset -0x60 -> -0x5c (original -0x58). Frame map now (ebp-relative): original sy -100, sx -96, y -92, color -88, xCar -84, xPoints -80, this/local -76, iw-ih temp/yHead/xName -72, done -68, xRank -64, room -60, sxs -56, sy*6 -52, sy*28 -48, rank -44; points and the title / sx*184 / tail temps in the dead `award` slot. Ours: sy and iw in the award slot, everything below shifted one slot, points at -68. Left: why VC6 gives the dead argument slot to sy (ours) and not to points (original): points declared at function top, iw/ih dropped (sibling `float sx = GetWidth() * k` form: the two fild temps share one slot as in the original, but both temps and sy go to the award slot, 1425 / 849), done before sx (identical), `int row = 0` at function scope after sy (ebp = row/zero as the original, `this` then in ebx, 1420 / 838, header Prints 2 / 3 still `push 0`): not kept.
// 2026-12-22 (iteration 291, ~12 compiles): no kept change (1422 / 766, raw insdiff 323). The first hunk is `this`: the original
// never gives it a register (stored at entry, read back for m_image and m_localPlayer, then its slot holds `local`); ours keeps it in
// ebp outside the award loop. That choice is NOT a symbol-count tie: 1, 2 or 3 unused int locals (diagnostic only) leave every byte
// identical. Tried: no `count` local (qsort reads DAT_00565490; /Oa CSEs it into ebx: identical); p and old declared before the award
// loop (identical); `DAT_00565494[i]->unk1a54 += DAT_004ff054[i]` without p / old (1416 / 816, `this` then in ebx); `*pp ==
// m_localPlayer` read in the row loop without `local` (771, `this` in ebx); an inline `(Player*, int points) { p->unk1a54 += points; }`
// probe for a Player member taking the points (1406 / 839: VC6 folds it into `add [ecx+0x1a54],edx`, so the original's three
// registers p / old / sum are not an inline += member either). Left as before: `this` promotion, count / min (ebx / ebp in the
// original), the ebp zero for the header flags, sy in the dead `award` slot.
int RaceMode::PointsScreen(int award)
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    if (award) {
        int count = DAT_00565490;
        int scored = count < 6 ? count : 6;
        for (int i = 0; i < scored; i++) {
            Player* p = DAT_00565494[i];
            int old = p->unk1a54;
            p->unk1a54 = old + DAT_004ff054[i];
        }
        qsort(DAT_00565494, count, 4, CompareBy1a54);
        for (int k = 0; k < DAT_00565490; k++) {
            DAT_00565494[k]->rank = k + 1;
        }
    }
    int iw, ih;
    iw = DAT_0056b0ac->GetWidth();
    ih = DAT_0056b0ac->GetHeight();
    float sx = iw * 0.0009765625f;
    int done = 0;
    float sy = ih * 0.0013020834f;
    this->m_image->Draw(DAT_0056b0ac, 0);
    Color color(0xffffffff);
    text->color.value = color.value;
    text->SetScale(sx, sy);
    static Vec2 title;                    // original: function-local static with an empty ctor/dtor
    title.y = 27.0f;
    title.x = DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(0x10c), 0) * 0.5f;
    text->Print(DAT_0056b0ac, title.x, title.y * sy, GetText(0x10c), 0, 1.0f, 1.0f);
    float sxs = sx * 0.85f;
    text->SetScale(sxs, sy * 0.85f);
    float yHead = sy * 76.0f;
    text->Print(DAT_0056b0ac, sx * 184.0f, yHead, GetText(0x95), 0, 1.0f, 1.0f);
    text->Print(DAT_0056b0ac, sx * 510.0f, yHead, GetText(0x61), 0, 1.0f, 1.0f);
    text->Print(DAT_0056b0ac, sx * 794.0f, yHead, GetText(0x10d), 0, 1.0f, 1.0f);
    float y = sy * 116.0f;
    float xRank = sx * 184.0f;
    float xName = sx * 234.0f;
    float xCar = sx * 510.0f;
    float xPoints = sx * 794.0f;
    if (DAT_00565490 > 0) {
        Player* local = this->m_localPlayer;
        float room = xCar - xName - 10.0f;
        int row = 0;
        Player** pp = DAT_00565494;
        do {
#if 0 // 2026-12-19 (iteration 274): the buffer sizes of the original frame (0x58): points is 4 bytes (the original keeps it in the dead `award`
      // argument slot, which has 4 bytes; a points total of up to 999 fits), rank is 32 bytes as in DrawStageResults / DrawTotalResults
      // (exact). Old lines:
            char points[12];
            char rank[28]; // 2026-11-11: sized to the original frame (was 12; +16 could equally be in points; 1398 -> 1413 of 1422 bytes)
#endif
            char points[4];
            char rank[32];
            color.value = *pp == local ? DAT_00508bf0 : 0xffffffff;
            text->color.value = color.value;
            _itoa((*pp)->unk1a54, points, 10);
            row++;
            _itoa(row, rank, 10);
            text->Print(DAT_0056b0ac, xRank - text->GetWidth(rank, 0), y, rank, 0, 1.0f, 1.0f);
            text->Print(DAT_0056b0ac, xCar, y, GetText((*pp)->carModel + 0x138), 0, 1.0f, 1.0f);
            text->Print(DAT_0056b0ac, xPoints, y, points, 0, 1.0f, 1.0f);
            text->scaleX = 1.0f;
            float scale = room / text->GetWidth((*pp)->name, 0);
            if (scale > 0.85f) {
                scale = 0.85f;
            }
            text->scaleX = scale * sx;
            text->Print(DAT_0056b0ac, xName, y, (*pp)->name, 0, 1.0f, 1.0f);
            text->scaleX = sxs;
            DAT_0056b0c8->FUN_004360c0(DAT_0056aea8 * 194.0f, y + sy * 6.0f, 32.0f, 16.0f, (*pp)->unk20);
            y += sy * 28.0f;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot32(3);`: commit f85f30c).
            DAT_0056b0ac->vf32(3);
            pp++;
        } while (row < DAT_00565490);
    }
    color.value = 0xffffffff;
    text->color.value = color.value;
    int result = 0;
    if (DAT_0057ba35) {
        done = 1;
    }
    if (DAT_0057ba20 || done) {
        result = 1;
        DAT_0056b0bc->ClearKeys();
    }
    text->SetScale(sx, sy);
    text->Print(DAT_0056b0ac, DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(0x117), 0) * 0.5f, sy * 710.0f,
                GetText(0x117), 0, 1.0f, 1.0f);
    return result;
}

// FUNCTION: RALLYTROPHY 0x48b620
// Replay control bar: seven buttons, driver name/time/position; sets unk23c (0-4); returns -1 leave, 1 continue.
// Both scale resets use inline SetScale; class name goes through a one-argument inline helper (temp rotation).
// The car icon index is a named local (takes over edi from `player`).
// History: analysis/history/unk_4856e0.md
int RaceMode::ReplayBar(int reset)
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    if (reset) {
        unk24c = 0;
        unk23c = -1;
        *(char*)&unk238 = 0;
    }
    if (DAT_0057ba28[VK_TAB]) {
        *(char*)&unk238 = !*(char*)&unk238;
    }
    if (*(char*)&unk238) {
        return 0;
    }
    Vec2 mouse = (*(Vec2*)&DAT_0057ba00);
    char over = 0;
    if (mouse.y >= DAT_0056aeac * 720.0f && mouse.y <= DAT_0056aeac * 752.0f) {
        for (int i = 0; i < 7; i++) {
            float x = DAT_004ff078[i] * 32.0f;
            float left = (x + 710.0f) * DAT_0056aea8;
            float right = (x + 742.0f) * DAT_0056aea8;
            if (mouse.x >= left && mouse.x <= right) {
                unk24c = i;
                over = 1;
                break;
            }
        }
    }
    int step = 0;
    if (DAT_0057ba28[VK_LEFT]) {
        step = -1;
    } else if (DAT_0057ba28[VK_RIGHT]) {
        step = 1;
    }
    unk24c += step;
    if (unk24c < 0) {
        unk24c = 0;
    } else if (unk24c > 6) {
        unk24c = 6;
    } else if (step) {
        mouse.x = (DAT_004ff078[unk24c] * 32.0f + 726.0f) * DAT_0056aea8;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DAT_0056b0c0->SetPosition(&mouse);
    }
    int result = 0;
    if (DAT_0057ba28[VK_RETURN] || (over && DAT_0057ba20)) {
        switch (unk24c) {
        case 0:
            unk23c = 0;
            break;
        case 1:
            unk23c = 1;
            break;
        case 2:
            unk23c = 2;
            break;
        case 3:
            unk23c = 3;
            break;
        case 4:
            unk23c = 4;
            break;
        case 5:
            result = unk23c = -1;

            DAT_0056b0bc->ClearKeys();
            break;
        case 6:
            result = 1;
            DAT_0056b0bc->ClearKeys();
            break;
        }
    }
    Color color;
    color.value = 0x80000000;
    Vec2 position[4];
    position[1].x = position[2].x = DAT_0056aea8 * 1024.0f;
    position[0].y = position[1].y = DAT_0056aeac * 704.0f;
    position[2].y = position[3].y = DAT_0056aeac * 768.0f;
    position[0].x = position[3].x = DAT_0056aea8 * 1024.0f * 0.0f;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(&m_sprite254);`: commit f85f30c).
    DAT_0056b0ac->vf35(&m_sprite254);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawRect(position, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawRect(position, color, 1.0f, 1.0f);
    color.value = 0xffffffff;
    Car* car = m_camera->target;
    if (car) {
        Player* player = car->player;
        text->color.value = color.value;
        if (DAT_00501464 != 3) {
            text->scaleX = DAT_0056aea8 * 1.5625f;
            text->scaleY = DAT_0056aeac * 1.5625f;
            int rank = player->unk1a58;
            text->Printf(DAT_0056b0ac, DAT_0056aea8 * 8.0f, DAT_0056aeac * 710.0f, "%i.", rank);
        }
        char buffer[16];
        text->SetScale(DAT_0056aea8, DAT_0056aeac);
        text->Print(DAT_0056b0ac, DAT_0056aea8 * 114.0f, DAT_0056aeac * 708.0f, player->name, 0, 1.0f, 1.0f);
        FormatTime(player->GetStageTime(), buffer);
        text->Print(DAT_0056b0ac, DAT_0056aea8 * 558.0f, DAT_0056aeac * 708.0f, buffer, 0, 1.0f, 1.0f);
        text->scaleX = DAT_0056aea8 * 0.625f;
        text->scaleY = DAT_0056aeac * 0.625f;
        text->Print(DAT_0056b0ac, DAT_0056aea8 * 114.0f, DAT_0056aeac * 738.0f, CarTypeName(player->carModel), 0, 1.0f, 1.0f);
        if (player->bestLapTime) {
            FormatSessionTime(player->bestLapTime, buffer);
            text->Print(DAT_0056b0ac, DAT_0056aea8 * 558.0f, DAT_0056aeac * 738.0f, buffer, 0, 1.0f, 1.0f);
        }
        int icon = player->unk20;
        DAT_0056b0c8->FUN_004360c0(DAT_0056aea8 * 84.0f, DAT_0056aeac * 716.0f, 32.0f, 16.0f, icon);
        text->SetScale(DAT_0056aea8, DAT_0056aeac);
    }
    color.value = 0xffffffff;
    Vec2 uv[4];
    position[0].y = position[1].y = DAT_0056aeac * 720.0f;
    position[2].y = position[3].y = DAT_0056aeac * 752.0f;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(&m_replaySprite);`: commit f85f30c).
    DAT_0056b0ac->vf35(&m_replaySprite);
    for (int i = 0; i < 7; i++) {
        float v = i == unk24c ? 0.5f : 0.0f;
        uv[0].x = uv[3].x = DAT_004ff078[i] * 0.125f;
        uv[1].x = uv[2].x = uv[3].x + 0.125f;
        uv[0].y = uv[1].y = v;
        uv[2].y = uv[3].y = v + 0.5f;
        float x = DAT_004ff078[i] * 32.0f;
        position[0].x = position[3].x = (x + 710.0f) * DAT_0056aea8;
        position[1].x = position[2].x = (x + 742.0f) * DAT_0056aea8;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
    }
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    HudPoint* cursor = DAT_0056b0c0->GetPosition();
    DrawCursor(*cursor);
    return result;
}

// Centred text line used by FUN_0048c7e0.
#define CENTER_TEXT(index, y) \
    text->Print(DAT_0056b0ac, DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(index), 0) * 0.5f, y, \
                GetText(index), 0, 1.0f, 1.0f)

// FUNCTION: RALLYTROPHY 0x48c7e0
// Help screen of the replay/race menu: a title, then lines chosen by `flags` (1/2/4/8 = one of four texts,
// 0x10 = extra line, 0x20, 0x40 = more lines) and the "press a key" footer. Returns 1 when a key or the mouse
// button was pressed.
// Own variable for the title's y (yt) with `float y = y0;` after it; colour via inline SetColorObj(Color(...)).
// History: analysis/history/unk_4856e0.md
int RaceMode::AwardsScreen(int unused, BYTE flags)
{
    WrappedGlyphFont* text = DAT_0056b0c8->text;
    m_image->Draw(DAT_0056b0ac, 0);
    text->SetColorObj(Color(DAT_00508bf0));
    float yt = DAT_0056aeac * 90.0f;
    float y0 = DAT_0056aeac * 240.0f;
    int result = 0;
    float step = DAT_0056aeac * 64.0f;
    text->SetScale(DAT_0056aea8 * 1.2f, DAT_0056aeac * 1.2f);
    CENTER_TEXT(0x158, yt);
    text->SetColor(ColorArg(0xffffffff));
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
    float y = y0;
    if (flags & 0x10) {
        int index = 0;
        if (flags & 1) {
            index = unk28 + 0x159;
        } else if (flags & 2) {
            index = 0x17a;
        } else if (flags & 4) {
            index = 0x160;
        } else if (flags & 8) {
            index = 0x15f;
        }
        if (index) {
            CENTER_TEXT(index, y);
            y += step;
        }
        CENTER_TEXT(0x163, y);
        y = y + step;
    } else {
        int index;
        if (flags & 1) {
            index = 0x159;
        } else if (flags & 2) {
            index = 0x17a;
        } else if (flags & 4) {
            index = 0x160;
        } else if (flags & 8) {
            index = 0x15f;
        } else {
            goto skip;
        }
        CENTER_TEXT(index, y);
        y += step;
    }
skip:
    if (flags & 0x20) {
        CENTER_TEXT(0x164, y);
        y = y + step;
    }
    if (flags & 0x40) {
        CENTER_TEXT(0x165, y);
    }
    text->SetScale(DAT_0056aea8, DAT_0056aeac);
    CENTER_TEXT(0x117, DAT_0056aeac * 710.0f);
    int done = 0;
    if (DAT_0057ba28[VK_RETURN]) {
        done = 1;
    }
    if (DAT_0057ba20 || done) {
        result = 1;
        DAT_0056b0bc->ClearKeys();
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x48b610
// SYMBOL: _$E85
// Empty destructor thunk the function-local static `title` of 0x48b080 registers with atexit.
typedef void Generated_48b610();


// Module-end STL static initialiser pair: guard bit 0 of 0x5826d5, then atexit(0x402c90), the empty destructor of
// std::ctype<unsigned short>::id (see the include note at the top of this file).

// FUNCTION: RALLYTROPHY 0x48f100
// SYMBOL: _$E91
typedef void Generated_48f100();

// FUNCTION: RALLYTROPHY 0x48f120
// SYMBOL: _$E90
typedef void Generated_48f120();
