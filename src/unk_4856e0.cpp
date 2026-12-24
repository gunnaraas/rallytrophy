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
#include "game_options.h"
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
ScreenPoint g_stageTimePos(710.0f, 10.0f);  // 0x565488
ScreenPoint g_distancePos(890.0f, 10.0f);  // 0x565480
ScreenPoint g_barsPos(512.0f, 0.0f);  // 0x565478
ScreenPoint g_barsSize(512.0f, 64.0f);  // 0x565470
ScreenPoint g_barsLeftPos(0.0f, 0.0f);  // 0x565468
ScreenPoint g_barsLeftSize(512.0f, 256.0f);  // 0x565460
ScreenPoint g_splitDeltaPos(512.0f, 179.0f);  // 0x565458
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
    m_confirming = 0;
    m_replayCommand = -1;
    m_finalStage = 0;
    m_ghost = 0;
    m_localRank = -1;
    m_rally = 1;
    m_stageNumber = 1;
    m_camera = 0;
    m_time = -3000;
    intro = 1;
    frozen = 1;
    startReady = 0;
    m_runEnded = 0;
    m_stage = 0;
    m_barsLeft = 0;
    m_bars = 0;
    m_cursor = 0;
    m_localPlayer = 0;
    running = 0;
    held = 0;
    m_image = 0;
    LoadOverlays();
    m_optionsOpen = 0;
    BuildHud();
    m_sprite254.colorArg1 = 1;
    m_sprite254.colorOp = 2;
    m_sprite254.alphaArg1 = 1;
    m_sprite254.alphaOp = 2;
    m_sprite254.srcBlend = 5;
    m_sprite254.destBlend = 6;
    m_sprite254.diffuse[0] = 0.0f;
    m_sprite254.diffuse[1] = 0.0f;
    m_sprite254.diffuse[2] = 0.0f;
    m_sprite254.diffuse[3] = 128.0f;
    m_sprite254.emissive[0] = 0.0f;
    m_sprite254.emissive[1] = 0.0f;
    m_sprite254.emissive[2] = 0.0f;
    m_sprite254.emissive[3] = 0.0f;
    m_sprite254.ambient[0] = 0.0f;
    m_sprite254.ambient[1] = 0.0f;
    m_sprite254.ambient[2] = 0.0f;
    m_sprite254.ambient[3] = 0.0f;
    m_sprite254.specular[0] = 0.0f;
    m_sprite254.specular[1] = 0.0f;
    m_sprite254.specular[2] = 0.0f;
    m_sprite254.specular[3] = 0.0f;
    m_sprite254.materialSources = 15;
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
    m_cursor->texture->Upload(g_renderDevice);
    m_cursor->flags = 2;
    m_cursor->materialSources = 15;
    m_cursor->srcBlend = 5;
    RM_Quad(m_cursor->emissive, 1.0f);
    m_cursor->destBlend = 6;
    RM_Quad(m_cursor->diffuse, 1.0f);
    m_cursor->alphaOp = 2;

    m_bars = new Sprite("OnScreenBars");
    m_bars->texture = new Texture("data/global/overlay/onscreenbars.tga", 0x45, 1);
    m_bars->texture->Upload(g_renderDevice);
    m_bars->flags = 6;
    m_bars->materialSources = 15;
    m_bars->srcBlend = 5;
    RM_Quad(m_bars->emissive, 1.0f);
    m_bars->destBlend = 6;
    RM_Quad(m_bars->diffuse, 1.0f);
    m_bars->alphaOp = 2;

    m_barsLeft = new Sprite("OnScreenBarsLeft");
    m_barsLeft->texture = new Texture("data/global/overlay/onscreenbarleft.tga", 0x45, 1);
    m_barsLeft->texture->Upload(g_renderDevice);
    m_barsLeft->flags = 6;
    m_barsLeft->materialSources = 15;
    m_barsLeft->srcBlend = 5;
    RM_Quad(m_barsLeft->emissive, 1.0f);
    m_barsLeft->destBlend = 6;
    RM_Quad(m_barsLeft->diffuse, 1.0f);
    m_barsLeft->alphaOp = 2;

    m_replaySprite.texture = new Texture("data/extras/replaybuttons.tga", 0x41, 1);
    m_replaySprite.texture->Upload(g_renderDevice);
    RM_Quad(m_replaySprite.emissive, 1.0f);
    m_replaySprite.flags = 2;
    m_replaySprite.materialSources = 15;
    RM_Quad(m_replaySprite.diffuse, 1.0f);
    m_replaySprite.srcBlend = 5;
    m_replaySprite.destBlend = 6;
    m_replaySprite.alphaOp = 2;
    m_replaySprite.colorOp = 2;

    m_image = new LoadingScreen(g_renderDevice, "data/extras/ImageInGame.tga", 1, 1); // 2026-12-16 (iteration 246): was OverlayImage / SetGrid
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
int RaceMode::RespawnPlayer(Player* player)  // 0x34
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
int RaceMode::IsPlayerActive(Player* player)  // 0x38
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
bool RaceMode::HasAllResults()  // 0x1c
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
    startReady = 1;
}

extern float g_drawDistance;             // draw distance for the ghost fade [0x5012f8]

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
        if (player->roundState != 3 && IsPlayerActive(player)) {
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
            double range = g_drawDistance * 1.5;
            // 2026-12-24 (iteration 340): Vec3::SquaredLength and Length (were xx, y, z with volatile reads and a written-out sum). Previous lines: commit 2e8ec187.
            float S = d.SquaredLength();
            if (range * range > S && S > 100.0f) {
                float sq = d.Length();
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
        if (player->roundState != 3 && IsPlayerActive(player)) {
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
            double range = g_drawDistance * 1.5;
            // 2026-12-24 (iteration 340): Vec3::SquaredLength and Length (were xx, y, z with volatile reads and a written-out sum). Previous lines: commit 2e8ec187.
            float S = d.SquaredLength();
            if (range * range > S && S > 100.0f) {
                float sq = d.Length();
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
        if (m_players[i]->roundState != 3 && IsPlayerActive(m_players[i])) {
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
        if (player->roundState != 3 && IsPlayerActive(m_players[i])) {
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
        if (player->roundState != 3 && IsPlayerActive(m_players[i])) {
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
        if (player->roundState != 3 && IsPlayerActive(m_players[i])) {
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
        if (player->roundState != 3 && IsPlayerActive(m_players[i])) {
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
    if (right->points < left->points) {
        return -1;
    }
    if (left->points < right->points) {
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
    m_stage = new Stage(m_rally, m_stageNumber, a, b);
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
void RaceMode::SaveSnapshots(int a, int b)  // 0x28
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
void RaceMode::RestoreSnapshots(int a, int b)  // 0x2c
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
        if (car && IsPlayerActive(player) && player->roundState != 2) {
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
        if (car && IsPlayerActive(player) && player->roundState != 2) {
            car->UpdateSounds(a);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48e800
// 2026-12-15 (iteration 240): was the free `int __stdcall GetTyreDynamicsId(int a, int b)`; the callers pass the RaceMode in ecx.
int RaceMode::GetTyreDynamicsId(int rally, int stage)
{
    return g_tyreDynamicsIds[rally * 10 + stage];
}

// FUNCTION: RALLYTROPHY 0x48e820
int RaceMode::GetStageValue()
{
    return DAT_004ff130[m_rally * 10 + m_stageNumber];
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
    position[2].x = position[1].x = p->x + g_screenScaleX * 32.0f;
    position[3].y = position[2].y = p->y + g_screenScaleY * 32.0f;
    position[3].x = p->x;
    color.value = 0xffffffff;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(m_cursor);`: commit f85f30c).
    g_renderDevice->SetMaterial(m_cursor);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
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
    g_renderDevice->SetMaterial(g_game->GetMenuItems());
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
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
    g_renderDevice->SetMaterial(g_game->GetMenuItems());
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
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
    g_renderDevice->SetMaterial(g_game->GetMenuItems());
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
    uv[0].y = uv[1].y = 0.25f;
    uv[2].y = uv[3].y = 0.5f;
    float t = (n * 2.24f + 16.0f) * 0.00390625f;
    uv[1].x = uv[2].x = t;
    position[1].x = position[2].x = t * w + x;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x48ecf0
void RaceMode::DrawSlider(float x, float y, int a, int b)
{
    Color color(0xffffffff);
    float w = g_screenScaleX * 32.0f;
    float h = g_screenScaleY * 32.0f;
    DrawSliderLeft(x, y, w, h, color, b && a > 0);
    DrawSliderBar(x + w, y, g_screenScaleX * 300.0f - w, g_screenScaleY * 32.0f, a);
    DrawSliderRight(g_screenScaleX * 300.0f + x, y, w, h, color, b && a < 100);
}

// FUNCTION: RALLYTROPHY 0x48ee00
void RaceMode::AdjustVolume(int* value, int delta)
{
    *value += delta;
    if (*value < 0) {
        *value = 0;
        g_game->soundLimit.Play();
    } else if (*value > 100) {
        *value = 100;
        g_game->soundLimit.Play();
    } else {
        g_game->soundMove.Play();
    }
}

// FUNCTION: RALLYTROPHY 0x487200
// Draws the m_bars image; the quad corners are stored in order, not via SetQuad.
void RaceMode::DrawBars()
{
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    Vec2 uv[4];
    Vec2 position[4];
    float x = g_barsPos.x * sx; float y = g_barsPos.y * sy; float w = g_barsSize.x * sx; float h = g_barsSize.y * sy;
    position[0].x = x; position[0].y = y;
    position[1].x = x + w; position[1].y = y;
    position[2].x = x + w; position[2].y = y + h;
    position[3].x = x; position[3].y = y + h;
    SetQuad(uv, 0.0f, 0.0f, 1.0f, 1.0f);
    Color color(0xffffffff);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(m_bars);`: commit f85f30c).
    g_renderDevice->SetMaterial(m_bars);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4873b0
// Same as 0x487200 with DAT_00565460 and m_barsLeft.
void RaceMode::DrawBarsLeft()
{
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    Vec2 uv[4];
    Vec2 position[4];
    float x = g_barsLeftPos.x * sx; float y = g_barsLeftPos.y * sy; float w = g_barsLeftSize.x * sx; float h = g_barsLeftSize.y * sy;
    position[0].x = x; position[0].y = y;
    position[1].x = x + w; position[1].y = y;
    position[2].x = x + w; position[2].y = y + h;
    position[3].x = x; position[3].y = y + h;
    SetQuad(uv, 0.0f, 0.0f, 1.0f, 1.0f);
    Color color(0xffffffff);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(m_barsLeft);`: commit f85f30c).
    g_renderDevice->SetMaterial(m_barsLeft);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x487b30
int FormatHudText(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    return vsprintf(g_hudText, format, args);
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
extern DWORD g_splitBehindColor;             // colour of a positive split difference [0x508bf4]
extern DWORD g_splitAheadColor;             // colour of a negative split difference [0x508bf8]

// FUNCTION: RALLYTROPHY 0x4884e0
// Draws a split difference ("+MM:SS:hh"), coloured by its sign.
// History: analysis/history/unk_4856e0.md
void __stdcall DrawSplitDelta(int delta)
{
    WrappedGlyphFont* text = g_game->text;
    char buffer[16];
    text->color.value = 0xffffffff;
    FormatSplitTime(delta, buffer);
    float width = text->GetWidth(buffer, 0);
    DWORD color;
    if (buffer[0] == '+') {
        color = g_splitBehindColor;
    } else if (buffer[0] == '-') {
        color = g_splitAheadColor;
    } else {
        goto draw;
    }
    text->color.value = color;
draw:
    text->Print(g_renderDevice, g_splitDeltaPos.x * g_screenScaleX - width * 0.5f, g_splitDeltaPos.y * g_screenScaleY, buffer, 0, 1.0f, 1.0f);
    text->color.value = 0xffffffff;
}

// Split tracker: shows the split difference for 3 seconds; once the local player has passed a split the others have
// passed too (within a minute), the difference to the fastest of them is taken and shown.
// FUNCTION: RALLYTROPHY 0x488420
void RaceMode::UpdateSplit()
{
    int splits = m_localPlayer->splitsPassed;
    int index = m_splitsShown;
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
        m_splitsShown = index + 1;
    }
    SplitDelta(m_splitDelta);
}


// FUNCTION: RALLYTROPHY 0x4877a0
// Draws the race time "MM:SS:hh" with the large font.
void RaceMode::DrawRaceTime()
{
    WrappedGlyphFont* text = g_game->bigText;
    Color color(0xffffffff);
    text->color.value = color.value;
    int time = 0;
    if (m_localPlayer) {
        if (m_localPlayer->finished) {
            time = m_localPlayer->splitTimes[m_localPlayer->splitsPassed];
        } else {
            time = m_time;
        }
        if (time < 0) {
            time = 0;
        }
    }
    text->SetScale(g_screenScaleX * 0.85f, g_screenScaleY * 0.85f);
    int minutes = time / 60000;
    text->Printf(g_renderDevice, g_stageTimePos.x * g_screenScaleX, g_stageTimePos.y * g_screenScaleY, "%i%i:%i%i:%i%i",
        minutes / 10 % 10, minutes % 10, time / 10000 % 6, time / 1000 % 10, time / 100 % 10, time / 10 % 10);
    text->SetScale(g_screenScaleX, g_screenScaleY);
}

extern DWORD g_leaderColor;             // standings colour of the leader [0x508be8]
extern DWORD g_notStartedColor;             // standings colour of a player who has not started [0x508bec]
extern DWORD g_localPlayerColor;             // standings colour of the local player [0x508bf0]
extern int g_playerCount;  // 0x501334
extern int g_networkGame;               // race option: shifts the standings table [0x501454]

// FUNCTION: RALLYTROPHY 0x487560
// Draws the standings table: rank, player name and time per line.
void RaceMode::DrawStandings()
{
    WrappedGlyphFont* text = g_game->text;
    DrawBarsLeft();
    Color color;
    float xRank = g_screenScaleX * 4.0f;
    float xName = g_screenScaleX * 44.0f;
    float xTime = g_screenScaleX * 315.0f;
    if (g_networkGame) {
        xRank += 20.0f;
        xName += 4.0f;
        xTime += 4.0f;
    }
    float y = g_screenScaleY * 10.0f;
    int i = 0;
    float step = g_screenScaleY * 20.0f;
    text->SetScale(0.65f * g_screenScaleX, g_screenScaleY * 0.65f);
    for (; i < entryCount; i++) {
        Player* player = m_entries[i].player;
        if (player == m_localPlayer) {
            color.value = g_localPlayerColor;
        } else if (i == 0) {
            color.value = g_leaderColor;
        } else if (player->roundState == 0 && g_playerCount > 1) {
            color.value = g_notStartedColor;
        } else {
            color.value = 0xffffffff;
        }
        text->color.value = color.value;
        text->Printf(g_renderDevice, xRank, y, "%i.", m_entries[i].rank);
        text->scaleX = 1.0f;
        float scale = 182.0f / text->GetWidth(player->name, 0);
        if (scale > 0.65f) {
            scale = 0.65f;
        }
        text->scaleX = g_screenScaleX * scale;
        text->Printf(g_renderDevice, xName, y, player->name);
        float sx = g_screenScaleX * 0.65f;
        text->scaleX = sx;
        char* t = m_entries[i].time;
        float tw = text->GetWidth(t, 0);
        text->Printf(g_renderDevice, xTime - tw, y, t);
        y += step;
    }
    text->SetScale(g_screenScaleX, g_screenScaleY);
}

// FUNCTION: RALLYTROPHY 0x486f80
// Draws a message string (id 0x118) centred, fading out with the race time.
void RaceMode::DrawWrongWay()
{
    WrappedGlyphFont* text = g_game->text;
    float y = g_screenScaleY * 300.0f;
    float x = g_renderDevice->GetWidth() * 0.5f;
    x -= text->GetWidth(GetText(0x118), 0) * 0.5f;
    Color color(0xffff0000);
    int time = m_time;
    if (time < 0) {
        time = 0;
    }
    color.a = 0xff - (time >> 2);
    text->SetScaleX(g_screenScaleY);
    text->color.value = color.value;
    text->Print(g_renderDevice, x, y, GetText(0x118), 0, 1.0f, 1.0f);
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
        WrappedGlyphFont* text = g_game->text;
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
        float y = g_screenScaleY * 342.0f;
        float x = g_renderDevice->GetWidth() * 0.5f;
        x -= text->GetWidth(GetText(id), 0) * 0.5f;
        text->color.value = color.value;
        text->SetScaleX(g_screenScaleY);
        text->Print(g_renderDevice, x, y, GetText(id), 0, 1.0f, 1.0f);
    }
}


// FUNCTION: RALLYTROPHY 0x487920
// Draws the driven distance ("12.3" with a unit label) with the large font.
void RaceMode::DrawDistance()
{
    WrappedGlyphFont* text = g_game->bigText;
    Color color(0xffffffff);
    text->color.value = color.value;
    float value = m_localPlayer->car->distanceDriven;
    int distance = FloatToInt(value);
    const char* label;
    if (g_playerProfile[0]) {                // profile option: miles instead of kilometres
        distance = (int)(distance * 0.6213712f);
        label = GetText(0xf);
    } else {
        label = GetText(0xe);
    }
    FormatHudText("%i.%i", distance / 1000, distance / 100 % 10);
    text->SetScale(g_screenScaleX * 0.85f, g_screenScaleY * 0.85f);
    float x = g_screenScaleX * 1014.0f - text->GetWidth(g_hudText, 0);
    text->SetScale(g_screenScaleX * 0.85f, g_screenScaleY * 0.85f);
    text->Print(g_renderDevice, x, g_distancePos.y * g_screenScaleY, g_hudText, 0, 1.0f, 1.0f);
    float w = text->GetWidth(label, 0);
    float sx = 56.0f / w * g_screenScaleX;
    float sy = 56.0f / w * g_screenScaleY;
    if (sx > 0.85f) {
        sx = 0.85f;
    }
    if (sy > 0.85f) {
        sy = 0.85f;
    }
    text->SetScale(g_screenScaleX * sx, g_screenScaleY * sy);
    text->Print(g_renderDevice, g_distancePos.x * g_screenScaleX, g_distancePos.y * g_screenScaleY, label, 0, 1.0f, 1.0f);
    text->SetScale(g_screenScaleX, g_screenScaleY);
}

// FUNCTION: RALLYTROPHY 0x488690
// Builds the table of active players at 0x7b0 and draws "name: status" lines.
// The collect loop indexes the table with the running count (m_entries[count].player = p; count++), not a walking
// entry pointer: that keeps the element in eax and its active flag in ebp.
void RaceMode::DrawPlayerStatus()
{
    WrappedGlyphFont* text = g_game->text;
    DrawBarsLeft();
    Color color(0xffffffff);
    float x1 = g_screenScaleX * 14.0f;
    int count = 0;
    float x2 = g_screenScaleX * 200.0f;
    float y = g_screenScaleY * 10.0f;
    float step = g_screenScaleY * 20.0f;
    text->SetScale(0.65f * g_screenScaleX, g_screenScaleY * 0.65f);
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
            text->Printf(g_renderDevice, x1, y, player->name);
            if (player->state == 4) {
                const char* s = GetText(0x124);
                text->Printf(g_renderDevice, x2, y, "%s: %i %%", s, player->loadProgress);
            } else {
                const char* s;
                if (player->state == 3) {
                    s = GetText(0x125);
                } else {
                    s = GetText(0x130);
                }
                text->Print(g_renderDevice, x2, y, s, 0, 1.0f, 1.0f);
            }
            y += step;
        }
    }
    text->SetScale(g_screenScaleX, g_screenScaleY);
}


// FUNCTION: RALLYTROPHY 0x4890e0
// The read of the volatile running keeps the cdecl stack pop ahead of the load.
// Draws the pre-race waiting screen: a status line in the middle (waiting for
// players / start) and the player list. Returns whether the start can proceed.
int RaceMode::WaitingScreen(int unused)
{
    WrappedGlyphFont* text = g_game->text;
    Color color;
    int ready = 0;
    const char* label;
    color.value = 0xffffffff;
    if (g_networkGame) {
        if (m_localPlayer->isHost) {
            if (g_netRace->AllFinished()) {
                label = GetText(0x152);
                if (g_keyPressedReturn) {
                    ready = 1;
                    g_netRace->SendStartTimes();
                }
            } else {
                label = GetText(0x11d);
            }
        } else {
            label = GetText(0x11e);
            if (g_netRace->running) {
                ready = 1;
            }
        }
        DrawPlayerStatus();
    } else {
        label = GetText(0x152);
        if (g_keyPressedReturn) {
            ready = 1;
            g_netRace->SendStartTimes();
        }
    }
    text->color.value = color.value;
    text->Print(g_renderDevice, g_renderDevice->GetWidth() * 0.5f - text->GetWidth(label, 0) * 0.5f,
        g_renderDevice->GetHeight() * 0.5f - text->lineHeight * 0.5f, label, 0, 1.0f, 1.0f);
    WrappedGlyphFont* hint = g_game->smallText;
    if (g_playerCount > 1) {
        hint->color.value = 0xaaffffff;
        hint->SetScale(g_screenScaleX * 1.25f, g_screenScaleY * 1.25f);
        hint->Printf(g_renderDevice, g_screenScaleX * 58.0f, g_screenScaleY * 18.0f, "%s: %s", GetText(0x94), m_localPlayer->name);
        hint->SetScale(g_screenScaleX, g_screenScaleY);
    }
    return ready;
}

extern char g_timeText[];            // formatted time text [0x5653fc]
static const float kRecordLeft = 16.0f;   // record list text x (read from .rdata, not a literal)

// FUNCTION: RALLYTROPHY 0x487e00
// kRecordLeft is a named `static const float` (VC6 loads a named constant before a literal). Draws the result rows:
// record, this run, last lap, lap times and best lap.
// History: analysis/history/unk_4856e0.md
void RaceMode::DrawLapTimes()
{
    WrappedGlyphFont* text = g_game->text;
    Color color(0xffffffff);
    text->color.value = color.value;
    text->SetScale(g_screenScaleX * 0.65f, g_screenScaleY * 0.65f);
    Player* player = m_localPlayer;
    RecordEntry* record = g_game->records.GetRecordSkip3(m_rally - 1, m_stageNumber - 1, 0, 0);
    float x1 = kRecordLeft * g_screenScaleX;
    int time = m_time;
    int laps = player->laps;
    float x2 = g_screenScaleX * 240.0f;
    float y = g_screenScaleY * 10.0f;
    float step = g_screenScaleY * 20.0f;
    if (laps > 0) {
        time -= player->splitTimes[laps * 10];
    }
    if (time < 0) {
        time = 0;
    }
    text->Print(g_renderDevice, x1, y, GetText(0x111), 0, 1.0f, 1.0f);
    FormatTime(record->time, g_timeText);
    text->Print(g_renderDevice, x2, y, g_timeText, 0, 1.0f, 1.0f);
    y += step;
    text->Print(g_renderDevice, x1, y, GetText(0x110), 0, 1.0f, 1.0f);
    FormatTime(time, g_timeText);
    text->Print(g_renderDevice, x2, y, g_timeText, 0, 1.0f, 1.0f);
    if (laps > 0) {
        y += step;
        text->Print(g_renderDevice, x1, y, GetText(0x112), 0, 1.0f, 1.0f);
        FormatTime(player->splitTimes[90 + laps], g_timeText);
        text->Print(g_renderDevice, x2, y, g_timeText, 0, 1.0f, 1.0f);
        y += step;
        int best = player->splitTimes[91];
        for (int i = 0; i < laps; i++) {
            if (player->splitTimes[91 + i] < best) {
                best = player->splitTimes[91 + i];
            }
        }
        text->Print(g_renderDevice, x1, y, GetText(0x113), 0, 1.0f, 1.0f);
        FormatTime(best, g_timeText);
        text->Print(g_renderDevice, x2, y, g_timeText, 0, 1.0f, 1.0f);
    }
    text->SetScale(g_screenScaleX, g_screenScaleY);
}

// FUNCTION: RALLYTROPHY 0x4880f0
// The second distance copies the vector field by field and subtracts z through a local (stored back to delta).
// Draws the local player's standing "N/6" with its label.
void RaceMode::DrawPosition()
{
    WrappedGlyphFont* text = g_game->text;
    Player* local = m_localPlayer;
    int rank = 1;
    if (local->finished) {
        int mine = local->GetStageTime();
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            if (player != local && player->active && player->finished && player->GetStageTime() < mine) {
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
    text->SetScale(0.65f * g_screenScaleX, g_screenScaleY * 0.65f);
    text->color.value = color.value;
    float x1 = 16.0f * g_screenScaleX;
    float x2 = g_screenScaleX * 270.0f;
    float row = g_screenScaleY * 20.0f;
    float y = row * 4.0f + g_screenScaleY * 32.0f;
    text->Print(g_renderDevice, x1, y, GetText(0x114), 0, 1.0f, 1.0f);
    text->Printf(g_renderDevice, x2, y, "%i/6", rank);
    text->SetScale(g_screenScaleX, g_screenScaleY);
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
    if (g_playerProfile[3]) {
        Player* tagged[6];
        WrappedGlyphFont* text = g_game->text;
        int count = 0;
        // 2026-12-22 (iteration 288): the tag positions are Vec3 (DrawNameTag takes Vec3*). Previous line (commit 616d4ef): `Vec3Slot positions[6];`.
        Vec3 positions[6];
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            int state = player->roundState;
            if (IsPlayerActive(player) && !player->local && state != 3) {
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
            text->SetScale(g_screenScaleX, g_screenScaleY);
            text->color.value = 0xc0ffffff;
            for (int i = 0; i < count; i++) {
                text->DrawNameTag(g_renderDevice, camera, &positions[i], tagged[i]->name, 0.015f);
            }
        }
    }
}

extern int g_lapCount;               // number of laps [0x501468]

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
    WrappedGlyphFont* text = g_game->bigText;
    int lap = m_localPlayer->laps + 1;
    int laps = g_lapCount;
    text->color.value = color.value;
    if (lap > laps) {
        lap = laps;
    }
    const char* label = GetText(0x10f);
    text->SetScale(g_screenScaleX * 0.85f, g_screenScaleY * 0.85f);
    float y = g_distancePos.y * g_screenScaleY;
    float x2 = g_distancePos.x * g_screenScaleX;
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
    float x = g_screenScaleX * 1014.0f - text->GetWidth(lapText.c_str(), 0);
    text->Print(g_renderDevice, x, y, lapText.c_str(), 0, 1.0f, 1.0f);
    float scale = 48.0f / text->GetWidth(label, 0);
    float sx = scale;
    float sy = scale;
    sx *= g_screenScaleX;
    sy *= g_screenScaleY;
    if (sx > 0.85f) {
        sx = 0.85f;
    }
    if (sy > 0.85f) {
        sy = 0.85f;
    }
    text->SetScale(g_screenScaleX * sx, g_screenScaleY * sy);
    text->Print(g_renderDevice, x2, y, label, 0, 1.0f, 1.0f);
    text->SetScale(g_screenScaleX, g_screenScaleY);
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
extern char g_emptyString[];            // empty text [0x5070b0]
extern int g_gameMode;               // game mode (0..3) [0x501464]
extern float g_mouseX, g_mouseY;   // mouse position [0x57ba00, 0x57ba04]
extern int g_leftButtonPressed, g_rightButtonPressed;     // left / right button pressed [0x57ba20, 0x57ba24]

// FUNCTION: RALLYTROPHY 0x48cf80
// In-game pause menu: three entries (continue, restart, quit) navigated with the arrow keys or the
// mouse. Returns 1 for the first entry, -1 for the second, -2 when the quit dialog was confirmed.
// `enter` and `y` are real locals that VC6 packs into the dead `reset` parameter slot (no pun on `reset`); the
// delta chain tests 1 before -1. LapString (not std::string) keeps _Tidy out of line; the row copies are the inlined assign.
// History: analysis/history/unk_4856e0.md
int RaceMode::PauseMenu(int reset, int noRestart)
{
    int result = 0;
    WrappedGlyphFont* smallFont = g_game->smallText;
    WrappedGlyphFont* big = g_game->bigText;
    LapString text;
    int atBest = 0;
    Vec2 pos;
    if (reset) {
        m_selectedItem = 0;
        pos.x = g_screenScaleX * 512.0f;
        pos.y = g_screenScaleY * 280.0f;
        // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        g_mouseInput->SetPosition(&pos);
    }
    if (g_gameMode == MODE_SINGLE_RALLY || g_gameMode == MODE_CHAMPIONSHIP) {
        int stage = m_rally;
        int time = m_stageNumber;
        int best = g_game->trackSelect.GetStageCount(stage);
        if (g_arcadeMode) {
            best = ((StageRecordBaseView*)g_game)->records[stage].best;
            time -= ((StageRecordGameView*)g_game)->records[m_rally].best;
        }
        if (time == best) {
            atBest = 1;
        }
    }
    smallFont->SetScale(g_screenScaleX, g_screenScaleY);
    int showFirst = 1;
    int showSecond = 1;
    if (g_gameMode == MODE_TIME_TRIAL || (g_gameMode == MODE_SINGLE_STAGE && g_playerCount == 1) || m_runEnded != 0
        || (g_gameMode == MODE_SINGLE_RALLY && atBest && noRestart)) {
        showFirst = 0;
    }
    if (g_networkGame || g_relayRace) {
        showSecond = 0;
    }
    int enter = 0;
    if (m_confirming == 0) {
        int delta = 0;
        if (g_keyPressed[VK_UP]) {
            delta = -1;
        }
        if (g_keyPressed[VK_DOWN]) {
            delta = 1;
        }
        m_selectedItem += delta;
        if (m_selectedItem < 0) {
            m_selectedItem = 2;
        } else if (m_selectedItem > 2) {
            m_selectedItem = 0;
        }
        if (!showFirst && m_selectedItem == 0) {
            if (delta == 1) {
                m_selectedItem = 1;
            } else if (delta == -1) {
                m_selectedItem = 2;
            } else {
                delta = 1;
                m_selectedItem = 1;
            }
        }
        bool move = true;
        if (!showSecond && m_selectedItem == 1) {
            if (delta == 1) {
                m_selectedItem = 2;
            } else if (delta == -1) {
                m_selectedItem = showFirst ? 0 : 2;
            }
        } else if (delta == 0) {
            move = false;
        }
        if (move) {
            pos.x = g_screenScaleX * 512.0f;
            switch (m_selectedItem) {
            case 0:
                pos.y = g_screenScaleY * 280.0f;
                break;
            case 1:
                pos.y = g_screenScaleY * 322.0f;
                break;
            case 2:
                pos.y = g_screenScaleY * 364.0f;
                break;
            }
            // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition(&pos);
        }
        if (g_keyPressed[VK_RETURN]) {
            enter = 1;
        }
        pos.x = g_mouseX;
        pos.y = g_mouseY;
        if (g_screenScaleY * 304.0f > pos.y) {
            if (showFirst) {
                m_selectedItem = 0;
            }
        } else if (g_screenScaleY * 346.0f < pos.y) {
            m_selectedItem = 2;
        } else {
            m_selectedItem = showSecond ? 1 : 2;
        }
        bool select = true;
        if (g_leftButtonPressed) {
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
        } else if (!enter) {
            select = false;
        }
        if (select) {
            switch (m_selectedItem) {
            case 0:
                result = 1;
                goto done;
            case 1:
                result = -1;
                goto done;
            case 2:
                g_keyboardInput->ClearKeys();
                m_confirming = 1;
                break;
            }
        }
    }
    m_image->Draw(g_renderDevice, 0);
    {
        float y = g_screenScaleY * 262.0f;
        float step = g_screenScaleY * 42.0f;
        int sel = m_selectedItem;
        for (int i = 0; i < 3; i++) {
            Color color;
            color.value = (i == sel) ? MenuColors::selected.value : MenuColors::normal.value;
            big->color.value = color.value;
            switch (i) {
            case 0:
                if (!showFirst) {
                    size_t length = strlen(g_emptyString);
                    if (text.Grow(length, true)) {
                        memcpy(text.Ptr(), g_emptyString, length);
                        text.Eos(length);
                    }
                } else {
                    if (g_gameMode == MODE_CHAMPIONSHIP) {
                        int stage = m_rally;
                        int time = m_stageNumber;
                        int best = g_game->trackSelect.GetStageCount(stage);
                        if (g_arcadeMode) {
                            best = ((StageRecordBaseView*)g_game)->records[stage].best;
                            time -= ((StageRecordGameView*)g_game)->records[m_rally].best;
                        }
                        if (time == best) {
                            if (stage == g_game->trackSelect.GetRallyCount()) {
                                text.assign(GetText(0x17));
                            } else {
                                text.assign(GetText(0x157));
                            }
                        } else {
                            text.assign(GetText(0x156));
                        }
                    } else if (g_gameMode == MODE_SINGLE_RALLY) {
                        int stage = m_rally;
                        int time = m_stageNumber;
                        int best = g_game->trackSelect.GetStageCount(stage);
                        if (g_arcadeMode) {
                            best = ((StageRecordBaseView*)g_game)->records[stage].best;
                            time -= ((StageRecordGameView*)g_game)->records[m_rally].best;
                        }
                        if (time == best) {
                            text.assign(GetText(0x17));
                        } else {
                            text.assign(GetText(0x156));
                        }
                    }
                    if (g_playerCount > 1 && !noRestart) {
                        text.assign(GetText(0x155));
                    }
                }
                break;
            case 1:
                if (g_gameMode == MODE_TIME_TRIAL || g_gameMode == MODE_SINGLE_STAGE) {
                    text.assign(GetText(0x153));
                }
                if (g_gameMode == MODE_SINGLE_RALLY || g_gameMode == MODE_CHAMPIONSHIP) {
                    text.assign(GetText(0x154));
                }
                if (!showSecond) {
                    text.assign(g_emptyString);
                    y -= step;
                }
                break;
            case 2:
                if (g_networkGame == 0) {
                    text.assign(GetText(0x1e));
                } else {
                    text.assign(GetText(0x30));
                }
                break;
            }
            float x = (float)g_renderDevice->GetWidth() * 0.5f - big->GetWidth(text.c_str(), 0) * 0.5f;
            big->Print(g_renderDevice, x, y, text.c_str(), 0, 1.0f, 1.0f);
            y += step;
        }
    }
done:
    if (m_confirming) {
        int answer = g_game->ConfirmDialog(0);
        if (answer > -1) {
            m_confirming = 0;
            if (answer == 0) {
                result = -2;
            }
        }
    }
    // 2026-12-19 (iteration 274): MouseInput's HudPoint (was `float* mouse` from the MouseView view and `DrawCursor(*(HudPoint*)mouse)`; commit 893319e)
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    HudPoint* mouse = g_mouseInput->GetPosition();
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
#define TEXT_DEVICE ((TextDevice*)g_renderDevice)
#define M_TEXT (*(LapString*)&m_text)
// Prints text that ends at `right`; both coordinates in the 1024 x 768 layout.
static inline void PrintRightAligned(WrappedGlyphFont* font, float right, float top, const char* text)
{
    float x = g_screenScaleX * right - font->GetWidth(text, 0);
    float y = g_screenScaleY * top;
    font->Print(g_renderDevice, x, y, text, 0, 1.0f, 1.0f);
}

// Forgets the keys and mouse buttons pressed so far.
static inline void ClearInput()
{
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
}

static inline void StartTextInput()
{
    TEXT_DEVICE->textInput = 1;
    TEXT_DEVICE->Flush();
}

// FUNCTION: RALLYTROPHY 0x48bd10
// Name menu: two buttons and eight name slots, chosen by mouse or keys; a filled slot opens a confirmation dialog.
// mouse is a HudPoint copy-constructed from the global; slot name is an if/else of two Print calls, empty arm first.
// Enter branch clears m_editing/textInput BEFORE fetching the profile list; LapString uses real resize/append(1,c).
// History: analysis/history/unk_4856e0.md
int RaceMode::NameMenu(int reset)
{
    int result = 0;
    m_image->Draw(g_renderDevice, 0);
    if (reset) {
        ReplayFiles* files = g_game->replayStore;
        for (int i = 0; i < 8; i++) {
            files->Load(i, (ReplayRecord*)&m_slots[i]);
        }
        TEXT_DEVICE->textInput = 0;
        m_selectedItem = 0;
        m_editing = 0;
        m_confirming = 0;
        TEXT_DEVICE->Flush();
        m_caret = 0;
    }
    bool clicked = false;
    int clickSel = 0;
    HudPoint mouse = *(HudPoint*)&g_mouseX;
    if (m_confirming == 0) {
        if (!m_editing) {
            int low, high;
            int step;
            if (mouse.x <= (g_screenScaleX * 500.0f) && g_screenScaleX * 100.0f <= mouse.x && g_screenScaleY * 150.0f <= mouse.y
                && g_screenScaleY * 182.0f >= mouse.y) {
                m_selectedItem = 0;
                goto hit;
            }
            if (g_screenScaleX * 100.0f <= mouse.x && mouse.x <= (g_screenScaleX * 500.0f) && g_screenScaleY * 520.0f <= mouse.y
                && g_screenScaleY * 552.0f >= mouse.y) {
                m_selectedItem = 1;
                goto hit;
            }
            if (g_screenScaleX * 524.0f <= mouse.x && g_screenScaleX * 1000.0f >= mouse.x) {
                float top = g_screenScaleY * 205.0f;
                for (int i = 0; i < 8; i++) {
                    if (mouse.y >= top && g_screenScaleY * 32.0f + top >= mouse.y) {
                        m_selectedItem = i + 2;
                        goto hit;
                    }
                    top += g_screenScaleY * 38.0f;
                }
            }
            goto keys;
        hit:
            if (g_leftButtonPressed) {
                clicked = true;
                clickSel = m_selectedItem;
            }
        keys:
            step = 0;
            if (g_keyPressed[VK_UP]) {
                step = -1;
            }
            if (g_keyPressed[VK_DOWN]) {
                step++;
            }
            if (m_selectedItem <= 1) {
                low = 0;
                high = 1;
            } else {
                low = 2;
                high = 9;
            }
            m_selectedItem += step;
            if (m_selectedItem < low) {
                m_selectedItem = low;
            } else if (m_selectedItem > high) {
                m_selectedItem = high;
            }
            if (step != 0) {
                switch (m_selectedItem) {
                case 0:
                    if (mouse.x > (g_screenScaleX * 500.0f)) {
                        mouse.x = g_screenScaleX * 256.0f;
                    }
                    mouse.y = g_screenScaleY * 166.0f;
                    break;
                case 1:
                    if (mouse.x > (g_screenScaleX * 500.0f)) {
                        mouse.x = g_screenScaleX * 256.0f;
                    }
                    mouse.y = g_screenScaleY * 536.0f;
                    break;
                default:
                    if (g_screenScaleX * 524.0f > mouse.x) {
                        mouse.x = g_screenScaleX * 540.0f;
                    }
                    mouse.y = ((float)(m_selectedItem - 2) * 38.0f + 221.0f) * g_screenScaleY;
                    break;
                }
                // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput and the HudPoint is a Vec2 (previous line: commit 495f1c4).
                g_mouseInput->SetPosition(&mouse);
            }
        }
        if (g_keyPressed[VK_ESCAPE]) {
            if (m_selectedItem <= 1) {
                m_selectedItem = 1;
                clickSel = 1;
                goto act;
            }
            if (m_editing) {
                m_editing = 0;
                TEXT_DEVICE->textInput = 0;
            } else {
                m_selectedItem = 0;
                if (g_screenScaleX * 500.0f < mouse.x) {
                    mouse.x = g_screenScaleX * 256.0f;
                }
                mouse.y = g_screenScaleY * 166.0f;
                // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput and the HudPoint is a Vec2 (previous line: commit 495f1c4).
                g_mouseInput->SetPosition(&mouse);
            }
        } else if (g_keyPressed[VK_RETURN]) {
            if (m_editing) {
                if (M_TEXT.size() > 0) {
                    m_editing = 0;
                    TEXT_DEVICE->textInput = 0;
                    ReplayFiles* files = g_game->replayStore;
                    files->SaveReplay(m_selectedItem - 2, M_TEXT.c_str());
                    files->Load(m_selectedItem - 2, (ReplayRecord*)&m_slots[m_selectedItem - 2]);
                }
            } else {
                switch (m_selectedItem) {
                case 0:
                    clickSel = 0;
                    break;
                case 1:
                    clickSel = 1;
                    break;
                default:
                    clickSel = m_selectedItem;
                    break;
                }
                goto act;
            }
        }
        if (clicked) {
        act:
            switch (clickSel) {
            case 0:
                m_selectedItem = 2;
                if (g_screenScaleX * 524.0f > mouse.x) {
                    mouse.x = g_screenScaleX * 540.0f;
                }
                mouse.y = g_screenScaleY * 221.0f;
                // 2026-12-19 (iteration 274): MouseInput (was the MouseView view; previous line: commit 893319e)
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput and the HudPoint is a Vec2 (previous line: commit 495f1c4).
                g_mouseInput->SetPosition(&mouse);
                break;
            case 1:
                result = 1;
                g_keyboardInput->ClearKeys();
                TEXT_DEVICE->Flush();
                TEXT_DEVICE->textInput = 0;
                break;
            default:
                if (m_slots[clickSel - 2].empty == 0) {
                    m_confirming = 1;
                    g_keyboardInput->ClearKeys();
                } else {
                    m_editing = 1;
                    M_TEXT.assign(g_emptyString);
                    StartTextInput();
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
                            M_TEXT += ch;
                            break;
                        }
                    }
                }
            }
        }
    }
    WrappedGlyphFont* big = g_game->bigText;
    big->SetScale(g_screenScaleX, g_screenScaleY);
    for (int i = 0; i < 10; i++) {
        Color rowColor;
        rowColor.value = (i == m_selectedItem) ? MenuColors::selected.value : MenuColors::normal.value;
        big->SetColorObj(rowColor);
        if (i == 0) {
            PrintRightAligned(big, 500.0f, 150.0f, GetText(0x19c));
        } else if (i == 1) {
            PrintRightAligned(big, 500.0f, 520.0f, GetText(0x18));
        } else {
            float x = g_screenScaleX * 524.0f;
            float y = ((float)(i - 2) * 38.0f + 205.0f) * g_screenScaleY;
            if (m_editing && i == m_selectedItem) {
                big->Print(g_renderDevice, x, y, M_TEXT.c_str(), 0, 1.0f, 1.0f);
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
                    g_game->slots.DrawCaret(g_renderDevice, caretX, y, rowColor);
                }
            } else {
                if (m_slots[i - 2].empty)
                    big->Print(g_renderDevice, x, y, GetText(0x27), 0, 1.0f, 1.0f);
                else
                    big->Print(g_renderDevice, x, y, m_slots[i - 2].name, 0, 1.0f, 1.0f);
            }
        }
    }
    if (m_confirming) {
        int answer = g_game->FrameConfirmDialog(0); // 2026-12-15 (iteration 241): was through `((MenuGame*)DAT_0056b0c8)`
        if (answer > -1) {
            m_confirming = 0;
            if (answer == 0) {
                m_editing = 1;
                StartTextInput();
            }
            ClearInput();
        }
    }
    // 2026-12-19 (iteration 274): MouseInput's HudPoint (was `float* position` from the MouseView view and `DrawCursor(*(HudPoint*)position)`; commit 893319e)
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    HudPoint* position = g_mouseInput->GetPosition();
    DrawCursor(*position);
    // fakematch (resolved 2026-12-24, iteration 340): the six discarded M_TEXT.size() calls stood in for real inline calls: two right-aligned
    // labels (PrintRightAligned), StartTextInput twice, ClearInput, SetColorObj. Previous lines: commit 2e8ec187.
    return result;
}
#undef M_TEXT
#undef TEXT_DEVICE
// Record tables and replay files of the race-mode base (0x4866b0-0x486d20, 0x48de10-0x48e1f0).
// Note: these functions are compiled with the module's usual flags; the std::string handling below
// reproduces the original's out-of-line calls (see PathString).
extern int g_gameMode;               // player count (> 1 skips the rally total) [0x501464]
extern int g_difficulty;               // record table mode for a single-player rally [0x50132c]
// The replay header (0x1c bytes) is written from DAT_00565370 and read into DAT_00565390.
struct ReplayHeader {
    int magic;                         // 0x20010730
    int carModel;                      // player+0x2c
    CarSetup setup;
};
ReplayHeader g_replayHeaderOut;  // 0x565370
ReplayHeader g_replayHeaderIn;  // 0x565390

#define RECORDS (&g_game->records)
// File-local views of the Game singleton (DAT_0056b0c8): the stage table at +0x3aec (Game::trackSelect) and the
// per-stage record array at +0x3680 (the +0x367c base used elsewhere is the same array minus one int).
// 2026-12-15 (iteration 200): the stage table member of the former StageTableGameView now lives in GameView (include/unk_481390.h,
// read through GetStageTable()):
//     StageTable stages;                 // 0x3aec
// (StageRecordGameView is defined with the other views near the top of the file, iteration 205.)
// 2026-12-15 (iteration 241): was `#define STAGES (DAT_0056b0c8->GetStageTable())` (StageTable is Game::trackSelect, FUN_00443620 = GetStageCount).
#define STAGES (&g_game->trackSelect)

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
    if (g_networkGame && !finished) {
        if (!g_dataCorrupted) {
            for (unsigned int i = 0; i < m_players.size(); i++) {
                Player* p = m_players[i];
                if (p->active && p->finished && !p->local) {
                    strcpy(record.name, p->name);
                    record.carModel = (BYTE)p->carModel;
                    record.nationality = (BYTE)p->nationality;
                    for (int k = 0; k < 10; k++) {
                        record.splits[k] = p->splitTimes[1 + k];
                    }
                    record.time = 0;
                    record.SetMaxSpeed(p->maxSpeed);
                    if (g_arcadeMode) {
                        for (int lap = 0; lap < p->laps; lap++) {
                            record.time = p->splitTimes[91 + lap];
                            RECORDS->InsertLapRecord(&record, m_rally - 1, m_stageNumber - 1);
                            if (g_sessionScores) {
                                g_game->remoteRecords->InsertLapRecord(&record, m_rally - 1, m_stageNumber - 1);
                            }
                        }
                    } else {
                        if (RECORDS->InsertStageRecord(&record, m_rally - 1, m_stageNumber - 1)) {
                            best = p;
                        }
                        if (g_sessionScores) {
                            g_game->remoteRecords->InsertStageRecord(&record, m_rally - 1, m_stageNumber - 1);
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
        record.carModel = (BYTE)p->carModel;
        record.nationality = (BYTE)p->nationality;
        for (int k = 0; k < 10; k++) {
            record.splits[k] = p->splitTimes[1 + k];
        }
        record.time = 0;
        record.SetMaxSpeed(p->maxSpeed);
        if (g_arcadeMode) {
            for (int lap = 0; lap < p->laps; lap++) {
                record.time = p->splitTimes[91 + lap];
                if (!g_dataCorrupted) {
                    if (RECORDS->InsertLapRecord(&record, m_rally - 1, m_stageNumber - 1)) {
                        m_newRecord = 1;
                    }
                    if (g_sessionScores) {
                        g_game->remoteRecords->InsertLapRecord(&record, m_rally - 1, m_stageNumber - 1);
                    }
                }
            }
        } else {
            RecordEntry* entry = RECORDS->GetRecordSkip3(m_rally - 1, m_stageNumber - 1, 0, 0);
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
            m_recordCarText = GetText(0x138 + entry->carModel);
            if (!g_dataCorrupted) {
                m_newRecord = RECORDS->InsertStageRecord(&record, m_rally - 1, m_stageNumber - 1);
                if (g_sessionScores) {
                    g_game->remoteRecords->InsertStageRecord(&record, m_rally - 1, m_stageNumber - 1);
                }
            }
            if (m_newRecord && p) {
                SaveReplay(p);
            }
        }
    }
    g_game->SaveHighscores();
    if (g_sessionScores) {
        g_game->remoteRecords->Save("data/highscores/sessionscores.hs");
    }
}

// FUNCTION: RALLYTROPHY 0x486d20
// At the end of a rally (last stage, single player) enters the total time in the record tables, then flushes them
// like SubmitRecords.
// History: analysis/history/unk_4856e0.md
void RaceMode::SubmitRally()
{
    if (g_arcadeMode || g_gameMode > MODE_SINGLE_RALLY) {
        return;
    }
    int rally = m_rally;
    int stages = STAGES->GetStageCount(rally);
    if (m_stageNumber != stages) {
        return;
    }
    ScoreRecord record;
    GetSystemTime(&record.date);
    int mode;
    if (g_networkGame) {
        mode = 2;
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* p = m_players[i];
            if (p->resultCount == stages && !p->local && !g_dataCorrupted) {
                strcpy(record.name, p->name);
                record.carModel = (BYTE)p->carModel;
                record.nationality = (BYTE)p->nationality;
                memset(record.splits, 0, sizeof(record.splits));
                record.time = 0;
                record.SetMaxSpeed(p->maxSpeed);
                for (int k = 0; k < stages; k++) {
                    record.time += p->results[k];
                }
                RECORDS->InsertRallyRecord(&record, rally - 1, 2);
                if (g_sessionScores) {
                    g_game->remoteRecords->InsertRallyRecord(&record, rally - 1, 2);
                }
            }
        }
    } else {
        mode = g_difficulty;
    }
    Player* p = m_localPlayer;
    if (p->resultCount == stages) {
        strcpy(record.name, p->name);
        record.carModel = (BYTE)p->carModel;
        record.nationality = (BYTE)p->nationality;
        memset(record.splits, 0, sizeof(record.splits));
        record.time = 0;
        record.SetMaxSpeed(p->maxSpeed);
        for (int k = 0; k < stages; k++) {
            record.time += p->results[k];
        }
        if (!g_dataCorrupted) {
            RECORDS->InsertRallyRecord(&record, rally - 1, mode);
            if (g_sessionScores) {
                g_game->remoteRecords->InsertRallyRecord(&record, rally - 1, mode);
            }
        }
    }
    g_game->SaveHighscores();
    if (g_sessionScores) {
        g_game->remoteRecords->Save("data/highscores/sessionscores.hs");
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
    _itoa(m_rally, number, 10);
    path += number;
    path += "_";
    _itoa(m_stageNumber, number, 10);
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
        file.Read(&g_replayHeaderIn, size);
        file.Close();
        if (g_replayHeaderIn.magic == 0x20010730) {
            Player* ghost = new Player(0, 1);
            ghost->carModel = g_replayHeaderIn.carModel;
            m_ghost = ghost;
            ghost->CreateCar();
            Car* car = ghost->car;
            car->AttachStage(m_stage, 0);
            car->LoadTyreDynamics(g_replayHeaderIn.setup.value[0]);
            car->SetGearingPreset(g_replayHeaderIn.setup.value[1]);
            car->SetSuspensionPreset(g_replayHeaderIn.setup.value[2]);
            car->SetBalancePreset(g_replayHeaderIn.setup.value[3]);
            car->SetSteeringPreset(g_replayHeaderIn.setup.value[4]);
            car->LoadReplay(rep.c_str());
            car->ReloadTextures((int)g_renderDevice);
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
    _itoa(m_rally, number, 10);
    path += number;
    path += "_";
    _itoa(m_stageNumber, number, 10);
    path += number;
    PathString ini, rep;
    ini = path;
    ini += ".ini";
    rep = path;
    rep += ".rep";
    Car* car = player->car;
    { int t = player->carModel; g_replayHeaderOut.carModel = t; }
    { int t = car->setup[0]; g_replayHeaderOut.setup.value[0] = t; }
    { int t = car->setup[1]; g_replayHeaderOut.setup.value[1] = t; }
    { int t = car->setup[2]; g_replayHeaderOut.setup.value[2] = t; }
    { int t = car->setup[3]; g_replayHeaderOut.setup.value[3] = t; }
    g_replayHeaderOut.magic = 0x20010730;
    { int t = car->setup[4]; g_replayHeaderOut.setup.value[4] = t; }
    File file;
    file.Open(ini.c_str(), 0x82);
    file.Write(&g_replayHeaderOut, 0x1c);
    file.Close();
    car->SaveReplay(rep.c_str());
}

// FUNCTION: RALLYTROPHY 0x4899a0
// The local static (ScreenPoint 340,555; guard 0x5653f8) is never read; its atexit thunk is 0x48a060.
// Rally summary screen: title, the three result columns and the continue prompt.
// Returns 1 when a key was pressed (the keys are cleared).
int RaceMode::RallySummary(int unused)
{
    WrappedGlyphFont* text = g_game->text;
    int result = 0;
    int pressed = 0;
    if (g_keyPressedReturn) {
        pressed = 1;
    }
    if (g_leftButtonPressed || pressed) {
        result = 1;
        g_keyboardInput->ClearKeys();
    }
    if (!result) {
        static ScreenPoint position(340.0f, 555.0f);
        float sx = g_renderDevice->GetWidth() * 0.0009765625f;
        float sy = g_renderDevice->GetHeight() * 0.0013020834f;
        m_image->Draw(g_renderDevice, 0);
        Color color;
        color.value = 0xffffffff;
        text->SetScale(sx, sy);
        text->color.value = color.value;
        Vec2 pos;
        pos.y = 27.0f;
        pos.x = g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(0x102), 0) * 0.5f;
        text->Print(g_renderDevice, pos.x, sy * 27.0f, GetText(0x102), 0, 1.0f, 1.0f);
        color.value = 0xfffbb44f;
        text->color.value = color.value;
        pos.x = g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(0x103), 0) * 0.5f;
        if (m_newRecord) {
            text->Print(g_renderDevice, pos.x, sy * 685.0f, GetText(0x103), 0, 1.0f, 1.0f);
        }
        text->SetScale(sx * 0.85f, sy * 0.85f);
        color.value = 0xffffffff;
        text->color.value = color.value;
        float y1 = sy * 91.0f;
        float x1 = sx * 153.0f;
        text->Print(g_renderDevice, x1, y1, GetText(0x104), 0, 1.0f, 1.0f);
        float x3 = sx * 652.0f;
        text->Print(g_renderDevice, x3, y1, GetText(0x105), 0, 1.0f, 1.0f);
        float y2 = sy * 219.0f;
        text->Print(g_renderDevice, x1, y2, GetText(0x106), 0, 1.0f, 1.0f);
        text->Print(g_renderDevice, x3, y2, GetText(0x106), 0, 1.0f, 1.0f);
        float y3 = sy * 123.0f;
        text->Print(g_renderDevice, x1, y3, m_playerName, 0, 1.0f, 1.0f);
        text->Print(g_renderDevice, x3, y3, m_recordName, 0, 1.0f, 1.0f);
        float y4 = sy * 155.0f;
        text->Print(g_renderDevice, x1, y4, m_carText, 0, 1.0f, 1.0f);
        text->Print(g_renderDevice, x3, y4, m_recordCarText, 0, 1.0f, 1.0f);
        float y = sy * 251.0f;
        float xA = sx * 243.0f;
        float xB = sx * 742.0f;
        float xC = sx * 564.0f;
        float step = sy * 32.0f;
        for (int i = 0; i < 10; i++) {
            text->Print(g_renderDevice, xA, y, m_stageTimes[i], 0, 1.0f, 1.0f);
            text->Print(g_renderDevice, xB, y, m_recordStageTimes[i], 0, 1.0f, 1.0f);
            DWORD tint;
            char sign = m_stageDeltas[i][0];
            if (sign == '+') {
                tint = g_splitBehindColor;
            } else if (sign == '-') {
                tint = g_splitAheadColor;
            } else {
                goto draw;
            }
            text->color.value = tint;
        draw:
            text->Print(g_renderDevice, xC - text->GetWidth(m_stageDeltas[i], 0), y, m_stageDeltas[i], 0, 1.0f, 1.0f);
            text->SetColor(ColorArg(0xffffffff));
            y += step;
        }
        float xr = sx * 243.0f - text->GetWidth(GetText(0x107), 0);
        float y5 = sy * 635.0f;
        text->Print(g_renderDevice, xr, y5, GetText(0x107), 0, 1.0f, 1.0f);
        text->Print(g_renderDevice, sx * 243.0f, y5, m_totalTime, 0, 1.0f, 1.0f);
        text->Print(g_renderDevice, sx * 742.0f, y5, m_recordTotalTime, 0, 1.0f, 1.0f);
        DWORD tint;
        char sign = m_totalDelta[0];
        if (sign == '+') {
            tint = g_splitBehindColor;
        } else if (sign == '-') {
            tint = g_splitAheadColor;
        } else {
            goto draw2;
        }
        text->color.value = tint;
    draw2:
        text->Print(g_renderDevice, sx * 564.0f - text->GetWidth(m_totalDelta, 0), y5, m_totalDelta, 0, 1.0f, 1.0f);
        text->SetColor(ColorArg(0xffffffff));
        text->SetScale(sx, sy);
    }
    int width = g_renderDevice->GetWidth();
    text->Print(g_renderDevice, width * 0.5f - text->GetWidth(GetText(0x117), 0) * 0.5f,
        g_screenScaleY * 710.0f, GetText(0x117), 0, 1.0f, 1.0f);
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
    WrappedGlyphFont* text = g_game->text;
    int stageCount = m_stage->stageCount;
    if (recompute) {
        resultsFinal = 0;
    } else if (resultsFinal) {
        goto draw;
    }
    {
        g_sortedPlayerCount = 0;
        int unfinished = 0;
        for (unsigned int j = 0; j < m_players.size(); j++) {
            Player* player = m_players[j];
            if (player->resultCount == stageCount) {
                g_sortedPlayers[g_sortedPlayerCount++] = player;
            } else if (player->active) {
                unfinished++;
            }
        }
        if (unfinished == 0) {
            resultsFinal = 1;
        }
        qsort(g_sortedPlayers, g_sortedPlayerCount, 4, CompareByStageTime);
        for (int i = 0; i < g_sortedPlayerCount; i++) {
            Player* p = g_sortedPlayers[i];
            p->place = i + 1;
            p->stagePlace = i + 1;
        }
        if (resultsFinal && g_networkGame) {
            SendGrid(0);
        }
    }
draw:
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int pressed = 0;
    m_image->Draw(g_renderDevice, 0);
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
    if (g_arcadeMode) {
        shown = stageCount - ((StageRecordGameView*)g_game)->records[stageIndex].best;
    } else {
        shown = stageCount;
    }
    char number[32];
    _itoa(shown, number, 10);
    title.Append(number, strlen(number));
    titlePos.y = 45.0f;
    titlePos.x = g_renderDevice->GetWidth() * 0.5f - text->GetWidth(title.c_str(), 0) * 0.5f;
    text->Print(g_renderDevice, titlePos.x, titlePos.y * sy, title.c_str(), 0, 1.0f, 1.0f);
    float sx85 = sx * 0.85f;
    text->SetScale(sx85, sy * 0.85f);
    float y76 = sy * 76.0f;
    text->Print(g_renderDevice, sx * 184.0f, y76, GetText(0x95), 0, 1.0f, 1.0f);
    text->Print(g_renderDevice, sx * 510.0f, y76, GetText(0x61), 0, 1.0f, 1.0f);
    text->Print(g_renderDevice, sx * 794.0f, y76, GetText(0xfb), 0, 1.0f, 1.0f);
    float y = sy * 116.0f;
    float x184 = sx * 184.0f;
    float x234 = sx * 234.0f;
    float x510 = sx * 510.0f;
    float x894 = sx * 894.0f;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot32(3);`: commit f85f30c).
    g_renderDevice->Flush(3);
    int refTime;
    if (g_sortedPlayerCount) {
        refTime = g_sortedPlayers[0]->GetStageTime();
    }
    int i = 0;
    if (g_sortedPlayerCount > 0) {
        Player* local = m_localPlayer;
        do {
            if (g_sortedPlayers[i] == local) {
                color.value = g_localPlayerColor;
            } else if (i == 0) {
                color.value = g_leaderColor;
            } else if (g_sortedPlayers[i]->roundState == 0 && g_playerCount > 1) {
                color.value = g_notStartedColor;
            } else {
                color.value = 0xffffffff;
            }
            text->color.value = color.value;
            char timeText[12];
            if (i == 0) {
                FormatTime(g_sortedPlayers[i]->GetStageTime(), timeText);
                g_sortedPlayers[i]->splitTimes[100] = 0;
            } else {
                FormatSessionTime(g_sortedPlayers[i]->GetStageTime() - refTime, timeText);
                g_sortedPlayers[i]->splitTimes[100] = g_sortedPlayers[i]->GetStageTime() - refTime;
            }
            char rank[32]; // 2026-11-11: sized to the original frame (was 12; 165 -> 154 insns)
            _itoa(i + 1, rank, 10);
            text->Print(g_renderDevice, x184 - text->GetWidth(rank, 0), y, rank, 0, 1.0f, 1.0f);
            text->Print(g_renderDevice, x510, y, CarTypeName(g_sortedPlayers[i]->carModel), 0, 1.0f, 1.0f);
            text->Print(g_renderDevice, x894 - text->GetWidth(timeText, 0), y, timeText, 0, 1.0f, 1.0f);
            text->scaleX = 1.0f;
            float scale = (x510 - x234 - 10.0f) / text->GetWidth(g_sortedPlayers[i]->name, 0);
            if (scale > 0.85f) {
                scale = 0.85f;
            }
            text->scaleX = scale * sx;
            text->Print(g_renderDevice, x234, y, g_sortedPlayers[i]->name, 0, 1.0f, 1.0f);
            text->scaleX = sx85;
            g_game->DrawFlag(g_screenScaleX * 194.0f, sy * 6.0f + y, 32.0f, 16.0f, g_sortedPlayers[i]->nationality);
            y += sy * 28.0f;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot32(3);`: commit f85f30c).
            g_renderDevice->Flush(3);
            i++;
        } while (i < g_sortedPlayerCount);
    }
    color.value = 0xffffffff;
    text->color.value = color.value;
    int result = 0;
    if (g_keyPressedReturn) {
        pressed = 1;
    }
    if (g_leftButtonPressed) {
        pressed = 1;
    }
    int done = resultsFinal;
    if (g_networkGame && m_localPlayer->startSlotAssigned == 0) {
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
        g_keyboardInput->ClearKeys();
    }
    text->SetScale(sx, sy);
    text->Print(g_renderDevice, g_renderDevice->GetWidth() * 0.5f - text->GetWidth(label, 0) * 0.5f,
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
    WrappedGlyphFont* text = g_game->text;
    LapText title;
    if (sort) {
        qsort(g_sortedPlayers, g_sortedPlayerCount, 4, CompareByTotal);
        for (int i = 0; i < g_sortedPlayerCount; i++) {
            Player* p = g_sortedPlayers[i];
            p->place = i + 1;
        }
    }
    int pressed = 0;
    static ScreenPoint resultPos(429.0f, 27.0f);
    static ScreenPoint promptPos(340.0f, 555.0f);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    m_image->Draw(g_renderDevice, 0);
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
    titlePos.x = g_renderDevice->GetWidth() * 0.5f - text->GetWidth(title.c_str(), 0) * 0.5f;
    text->Print(g_renderDevice, titlePos.x, titlePos.y * sy, title.c_str(), 0, 1.0f, 1.0f);
    float sx85 = sx * 0.85f;
    text->SetScale(sx85, sy * 0.85f);
    float y76 = sy * 76.0f;
    text->Print(g_renderDevice, sx * 184.0f, y76, GetText(0x95), 0, 1.0f, 1.0f);
    text->Print(g_renderDevice, sx * 510.0f, y76, GetText(0x61), 0, 1.0f, 1.0f);
    text->Print(g_renderDevice, sx * 794.0f, y76, GetText(0xfb), 0, 1.0f, 1.0f);
    float y = sy * 116.0f;
    float x184 = sx * 184.0f;
    float x234 = sx * 234.0f;
    float x510 = sx * 510.0f;
    float x894 = sx * 894.0f;
    int best = 0;
    int i = 0;
    if (g_sortedPlayerCount > 0) {
        Player* local = m_localPlayer;
        do {
            if (g_sortedPlayers[i] == local) {
                color.value = g_localPlayerColor;
            } else if (i == 0) {
                color.value = g_leaderColor;
            } else if (g_sortedPlayers[i]->roundState == 0 && g_playerCount > 1) {
                color.value = g_notStartedColor;
            } else {
                color.value = 0xffffffff;
            }
            text->color.value = color.value;
            int total = 0;
            int count = g_sortedPlayers[i]->resultCount;
            for (int k = 0; k < count; k++) {
                total += g_sortedPlayers[i]->results[k];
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
            text->Print(g_renderDevice, x184 - text->GetWidth(rank, 0), y, rank, 0, 1.0f, 1.0f);
            text->Print(g_renderDevice, x510, y, CarTypeName(g_sortedPlayers[i]->carModel), 0, 1.0f, 1.0f);
            text->Print(g_renderDevice, x894 - text->GetWidth(timeText, 0), y, timeText, 0, 1.0f, 1.0f);
            text->scaleX = 1.0f;
            float scale = (x510 - x234 - 10.0f) / text->GetWidth(g_sortedPlayers[i]->name, 0);
            if (scale > 0.85f) {
                scale = 0.85f;
            }
            text->scaleX = scale * sx;
            text->Print(g_renderDevice, x234, y, g_sortedPlayers[i]->name, 0, 1.0f, 1.0f);
            text->scaleX = sx85;
            g_game->DrawFlag(g_screenScaleX * 194.0f, sy * 6.0f + y, 32.0f, 16.0f, g_sortedPlayers[i]->nationality);
            y += sy * 28.0f;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot32(3);`: commit f85f30c).
            g_renderDevice->Flush(3);
            i++;
        } while (i < g_sortedPlayerCount);
    }
    color.value = 0xffffffff;
    text->color.value = color.value;
    int result = 0;
    if (g_keyPressedReturn) {
        pressed = 1;
    }
    if (g_leftButtonPressed || pressed) {
        result = 1;
        g_keyboardInput->ClearKeys();
    }
    text->SetScale(sx, sy);
    text->Print(g_renderDevice, g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(0x117), 0) * 0.5f,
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

extern unsigned char g_keyPressed[0x100];  // 0x57ba28


#pragma warning(disable: 4800)
// bool-returning inline: its ternary gives the original's byte-wide `and al,1 / neg al / sbb / neg`.
static inline bool OddVariant(char c) { return c & 1; }
// FUNCTION: RALLYTROPHY 0x48cca0
// Draws a titled message screen over the in-game image; returns 1 once Return or the mouse button was pressed.
// Id is a ternary over a bool inline (OddVariant); first Print's y is its own variable (y0), `float y = y2;` after.
// History: analysis/history/unk_4856e0.md
int RaceMode::DrawGameOver(int unused, int variant)
{

    WrappedGlyphFont* text = g_game->text;
    m_image->Draw(g_renderDevice, 0);
    text->SetColorObj(Color(g_localPlayerColor));
    float y0 = g_screenScaleY * 90.0f;
    float y2 = g_screenScaleY * 240.0f;
    int result = 0;
    float step = g_screenScaleY * 64.0f;
    text->SetScale(g_screenScaleX * 1.2f, g_screenScaleY * 1.2f);
    text->Print(g_renderDevice, g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(0x166), 0) * 0.5f, y0, GetText(0x166), 0, 1.0f, 1.0f);
    float y = y2;
    text->SetColor(ColorArg(0xffffffff));
    text->SetScale(g_screenScaleX, g_screenScaleY);
    if (variant) {
        int id = OddVariant((char)variant) ? 0x162 : 0x161;
        text->Print(g_renderDevice, g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(id), 0) * 0.5f, y, GetText(id), 0, 1.0f, 1.0f);
        y += step;
    }
    text->Print(g_renderDevice, g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(0x167), 0) * 0.5f, y, GetText(0x167), 0, 1.0f, 1.0f);
    text->SetScale(g_screenScaleX, g_screenScaleY);
    text->Print(g_renderDevice, g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(0x117), 0) * 0.5f, g_screenScaleY * 710.0f, GetText(0x117), 0, 1.0f, 1.0f);
    int pressed = 0; if (g_keyPressed[13]) pressed = 1;
    if (g_leftButtonPressed || pressed) {
        result = 1;
        g_keyboardInput->ClearKeys();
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
extern DWORD g_menuTitleColor;             // menu text colour [0x508bfc]
extern DWORD g_menuItemColor;             // menu entry colour [0x508c04]
extern DWORD g_menuSelectedColor;             // selected menu entry colour [0x508c0c]
extern float g_mouseX;  // 0x57ba00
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
    float scaleX = g_renderDevice->GetWidth() * 0.0009765625f;
    float scaleY = g_renderDevice->GetHeight() * (1.0f / 768.0f);
    WrappedGlyphFont* text = g_game->bigText;
    int result = 1;
    int i;
    int minusOne = -1;
    if (init) {
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
        for (i = 0; i < 5; i++) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
            if (m_ui[i]->Contains(*g_mouseInput->GetPosition())) {
                m_selectedItem = i;
            }
        }
    }
    if (g_keyPressed[0x1b]) {
        result = minusOne;
    }
    if (g_keyPressed[0x0d]) {
        if (m_selectedItem == 4) {
            result = minusOne;
        } else {
            g_game->soundSelect.Play();
        }
    }
    int dir = 0;
    if (g_keyPressed[0x28]) {
        dir = 1;
    }
    if (g_keyPressed[0x26]) {
        dir--;
    }
    if (dir) {
        m_selectedItem += dir;
        if (m_selectedItem < 0) {
            m_selectedItem = 4;
        } else if (m_selectedItem >= 5) {
            m_selectedItem = 0;
        }
        int x = (int)(m_ui[m_selectedItem]->GetTopLeft().x + (m_ui[m_selectedItem]->GetBottomRight().x - m_ui[m_selectedItem]->GetTopLeft().x) * 0.5f);
        int y = (int)(m_ui[m_selectedItem]->GetTopLeft().y + (m_ui[m_selectedItem]->GetBottomRight().y - m_ui[m_selectedItem]->GetTopLeft().y) * 0.5f);
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
        // 2026-12-19 (iteration 275): the Vec2 temporary (previous line `DAT_0056b0c0->SetPosition(&RM_Pt(x * scaleX, y * scaleY));`, this iteration).
        g_mouseInput->SetPosition(&Vec2(x * scaleX, y * scaleY));
    }
    for (i = 0; i < 5; i++) {
        if (m_selectedItem != i) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
            if (m_ui[i]->Contains(*g_mouseInput->GetPosition())) {
                m_selectedItem = i;
                g_game->soundMove.Play();
            }
        }
    }
    int step = 0;
    if (g_keyPressed[0x25]) {
        step = minusOne;
    }
    if (g_keyPressed[0x27]) {
        step++;
    }
    if (g_leftButtonPressed) {
        HudPoint mouse = *(HudPoint*)&g_mouseX;
        if (m_ui[5]->Contains(mouse)) {
            step--;
        }
        if (m_ui[6]->Contains(mouse)) {
            step++;
        }
        if (m_selectedItem == 4) {
            result = minusOne;
        }
    }
    if (step) {
        switch (m_selectedItem) {
        case 0:
            AdjustVolume(&g_soundVolumes[0], step * 10);
            break;
        case 1:
            AdjustVolume(&g_soundVolumes[1], step * 10);
            break;
        case 2:
            AdjustVolume(&g_soundVolumes[2], step * 10);
            break;
        case 3:
            AdjustVolume(&g_soundVolumes[3], step * 10);
            break;
        }
    }
    m_image->Draw(g_renderDevice, 0);
    text->SetScale(g_screenScaleX, g_screenScaleY);
    text->SetColorObj(Color(g_menuTitleColor));
    for (i = 0; i < 5; i++) {
        int selected = i == m_selectedItem;
        Color color;
        HudPoint scale;
        if (selected) { color.value = g_menuSelectedColor; scale.x = 1.0f; scale.y = 1.0f; }
        else { color.value = g_menuItemColor; scale.x = 1.0f; scale.y = 1.0f; }
        text->color.value = color.value;
        HudPoint position;
        position.x = g_screenScaleX * 600.0f;
        position.y = (i * 43.0f + 233.0f) * g_screenScaleY;
        switch (i) {
        case 0:
            DrawSlider(position.x, position.y, g_soundVolumes[0], selected);
            text->Print(g_renderDevice, g_screenScaleX * 127.0f, position.y, GetText(0x5c), 0, scale.x, scale.y);
            break;
        case 1:
            DrawSlider(position.x, position.y, g_soundVolumes[1], selected);
            text->Print(g_renderDevice, g_screenScaleX * 127.0f, position.y, GetText(0x5d), 0, scale.x, scale.y);
            break;
        case 2:
            DrawSlider(position.x, position.y, g_soundVolumes[2], selected);
            text->Print(g_renderDevice, g_screenScaleX * 127.0f, position.y, GetText(0x5e), 0, scale.x, scale.y);
            break;
        case 3:
            DrawSlider(position.x, position.y, g_soundVolumes[3], selected);
            text->Print(g_renderDevice, g_screenScaleX * 127.0f, position.y, GetText(0x5f), 0, scale.x, scale.y);
            break;
        case 4:
            text->Print(g_renderDevice, g_screenScaleX * 127.0f, g_screenScaleY * 627.0f, GetText(0x18), 0, scale.x, scale.y);
            break;
        }
    }
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
    return result;
}

extern int g_networkGame;  // 0x501454
extern char g_relayRace;  // 0x501472
extern int g_gameMode;  // 0x501464

// FUNCTION: RALLYTROPHY 0x489300
// The pause menu: resume, options, restart, quit; sub-states in unk244/unk240. Returns 1 resume, -1 restart, -2
// quit, else 0.
// Entry colour is a default-constructed Color assigned from the ternary; y is a plain float local; `int activate =
// 0;` after the showRestart test.
// Title colour via the inline SetColorObj(Color(...)) between the two scale stores.
// History: analysis/history/unk_4856e0.md
int RaceMode::InGameMenu(int reset)
{
    WrappedGlyphFont* big = g_game->bigText;
    WrappedGlyphFont* smallText = g_game->smallText;
    int result = 0;
    HudPoint position;
    if (reset) {
        m_selectedItem = 0;
        position.x = g_screenScaleX * 512.0f;
        position.y = g_screenScaleY * 280.0f;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
        g_mouseInput->SetPosition(&position);
    }
    smallText->scaleX = g_screenScaleX * 2.0f;
    smallText->SetColorObj(Color(g_menuTitleColor));
    smallText->scaleY = g_screenScaleY * 2.0f;
    smallText->Print(g_renderDevice, g_screenScaleX * 54.0f, g_screenScaleY * 142.0f, GetText(0xae), 0, 1.0f, 1.0f);
    smallText->SetScale(g_screenScaleX, g_screenScaleY);
    int showRestart = 1;
    if (g_networkGame || g_relayRace) {
        showRestart = 0;
    }
    int activate = 0;
    if (m_confirming == 0 && m_optionsOpen == 0) {
        int dir = 0;
        if (g_keyPressed[0x26]) {
            dir = -1;
        }
        if (g_keyPressed[0x28]) {
            dir = 1;
        }
        m_selectedItem += dir;
        if (m_selectedItem < 0) {
            m_selectedItem = 3;
        } else if (m_selectedItem > 3) {
            m_selectedItem = 0;
        }
        if (!showRestart && m_selectedItem == 2) {
            if (dir == 1) {
                m_selectedItem = 3;
            } else if (dir == -1) {
                m_selectedItem = 1;
            }
        } else if (!dir) {
            goto moved;
        }
        position.x = g_screenScaleX * 512.0f;
        switch (m_selectedItem) {
        case 0:
            position.y = g_screenScaleY * 280.0f;
            break;
        case 1:
            position.y = g_screenScaleY * 322.0f;
            break;
        case 2:
            position.y = g_screenScaleY * 364.0f;
            break;
        case 3:
            if (showRestart) {
                position.y = g_screenScaleY * 406.0f;
            } else {
                position.y = g_screenScaleY * 364.0f;
            }
            break;
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
        g_mouseInput->SetPosition(&position);
    moved:
        if (g_keyPressed[0x0d]) {
            activate = 1;
        }
        position = *(HudPoint*)&g_mouseX;
        if (position.y < g_screenScaleY * 304.0f) {
            m_selectedItem = 0;
        } else if (position.y < g_screenScaleY * 362.0f) {
            m_selectedItem = 1;
        } else if (position.y < g_screenScaleY * 404.0f && showRestart) {
            m_selectedItem = 2;
        } else {
            m_selectedItem = 3;
        }
        if (g_leftButtonPressed) {
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
        } else if (!activate) {
            goto menu;
        }
        switch (m_selectedItem) {
        case 0:
            result = 1;
            goto subMenu;
        case 1:
            m_optionsOpen = 1;
            break;
        case 2:
            result = -1;
            goto subMenu;
        case 3:
            g_keyboardInput->ClearKeys();
            m_confirming = 1;
            break;
        }
    }
menu:
    if (m_optionsOpen == 0) {
        m_image->Draw(g_renderDevice, 0);
        float y = g_screenScaleY * 262.0f;
        float step = g_screenScaleY * 42.0f;
        for (int i = 0; i < 4; i++) {
            if (showRestart || i != 2) {
                Color color;
                color.value = i == m_selectedItem ? MenuColors::selected.value : MenuColors::normal.value;
                big->color.value = color.value;
                switch (i) {
                case 0:
            { const float x = g_renderDevice->GetWidth() * 0.5f - big->GetWidth(GetText(0x17), 0) * 0.5f;
 big->Print(g_renderDevice, x, y, GetText(0x17), 0, 1.0f, 1.0f); }
                    break;
                case 1:
            { const float x = g_renderDevice->GetWidth() * 0.5f - big->GetWidth(GetText(0x2c), 0) * 0.5f;
 big->Print(g_renderDevice, x, y, GetText(0x2c), 0, 1.0f, 1.0f); }
                    break;
                case 2:
                    if (g_gameMode != MODE_SINGLE_RALLY && g_gameMode != MODE_CHAMPIONSHIP) {
                        { const float x = g_renderDevice->GetWidth() * 0.5f - big->GetWidth(GetText(0x153), 0) * 0.5f;
 big->Print(g_renderDevice, x, y, GetText(0x153), 0, 1.0f, 1.0f); }
                    } else {
                        { const float x = g_renderDevice->GetWidth() * 0.5f - big->GetWidth(GetText(0x154), 0) * 0.5f;
 big->Print(g_renderDevice, x, y, GetText(0x154), 0, 1.0f, 1.0f); }
                    }
                    break;
                case 3:
            { const float x = g_renderDevice->GetWidth() * 0.5f - big->GetWidth(GetText(0x1e), 0) * 0.5f;
 big->Print(g_renderDevice, x, y, GetText(0x1e), 0, 1.0f, 1.0f); }
                    break;
                }
                y += step;
            }
        }
        goto done;
    }
subMenu:
    if (m_optionsOpen) {
        if (OptionsMenu(false) == -1) {
            m_optionsOpen = 0;
        }
    }
done:
    if (m_confirming) {
        int answer = g_game->ConfirmDialog(0);
        if (answer > -1) {
            m_confirming = 0;
            if (answer == 0) {
                result = -2;
            }
        }
    }
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (MouseHud retired) (previous line: commit 495f1c4).
    HudPoint* mouse = g_mouseInput->GetPosition();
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

// FUNCTION: RALLYTROPHY 0x48b080
// 2026-12-23 (iteration 314): EXACT (766 -> 0). Traced (colouring, stack slots): with `this` unallocated the award loop keeps p, the old total
// and the bonus in registers; the zero web holds ebp through the three header Prints only if `row` is declared before the `if`; `points` below 4
// bytes sorts first and takes the dead `award` slot, so sy / sx get their own slots; with no iw / ih locals and `done` declared before sx, both
// fild temporaries share the yHead / xName slot. CarTypeName (above) gives the row loop's scratch registers. The `this` note above is superseded.
// Previous lines: commit e92556f4.
// Draws the championship points table after a race. With `award` set, the first six players of
// DAT_00565494 are scored (DAT_004ff054 = 10, 6, 4, 3, 2, 1) and ranked first. Returns 1 when a key
// press ends the screen.
// History: analysis/history/unk_4856e0.md
int RaceMode::PointsScreen(int award)
{
    WrappedGlyphFont* text = g_game->text;
    if (award) {
        int count = g_sortedPlayerCount;
        int scored = count < 6 ? count : 6;
        for (int i = 0; i < scored; i++) {
            Player* p = g_sortedPlayers[i];
            int old = p->points;
            // fakematch: 2026-12-23: the named sum; `p->unk1a54 = old + DAT_004ff054[i];` leaves `this` in a register.
            int sum = old + g_championshipPoints[i];
            p->points = sum;
        }
        qsort(g_sortedPlayers, count, 4, CompareBy1a54);
        for (int k = 0; k < g_sortedPlayerCount; k++) {
            // fakematch (resolved 2026-12-24, iteration 340: the player by reference; previous lines: commit 2e8ec187): 2026-12-23: the named player; `DAT_00565494[k]->rank = k + 1;` swaps edx / edi in the rank loop (5 bytes).
            Player& p = *g_sortedPlayers[k];
            p.rank = k + 1;
        }
    }
    int done = 0;
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    this->m_image->Draw(g_renderDevice, 0);
    Color color;
    color.value = 0xffffffff;
    text->color.value = color.value;
    text->SetScale(sx, sy);
    static Vec2 title;                    // original: function-local static with an empty ctor/dtor
    title.y = 27.0f;
    title.x = g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(0x10c), 0) * 0.5f;
    text->Print(g_renderDevice, title.x, title.y * sy, GetText(0x10c), 0, 1.0f, 1.0f);
    float sxs = sx * 0.85f;
    text->SetScale(sxs, sy * 0.85f);
    float yHead = sy * 76.0f;
    text->Print(g_renderDevice, sx * 184.0f, yHead, GetText(0x95), 0, 1.0f, 1.0f);
    text->Print(g_renderDevice, sx * 510.0f, yHead, GetText(0x61), 0, 1.0f, 1.0f);
    text->Print(g_renderDevice, sx * 794.0f, yHead, GetText(0x10d), 0, 1.0f, 1.0f);
    float y = sy * 116.0f;
    float xRank = sx * 184.0f;
    float xName = sx * 234.0f;
    float xCar = sx * 510.0f;
    float xPoints = sx * 794.0f;
    int row = 0;
    if (g_sortedPlayerCount > 0) {
        Player* local = this->m_localPlayer;
        float room = xCar - xName - 10.0f;
        Player** pp = g_sortedPlayers;
        do {
#if 0 // 2026-12-19 (iteration 274): the buffer sizes of the original frame (0x58): points is 4 bytes (the original keeps it in the dead `award`
      // argument slot, which has 4 bytes; a points total of up to 999 fits), rank is 32 bytes as in DrawStageResults / DrawTotalResults
      // (exact). Old lines:
            char points[12];
            char rank[28]; // 2026-11-11: sized to the original frame (was 12; +16 could equally be in points; 1398 -> 1413 of 1422 bytes)
#endif
            // 2026-12-23: 3 bytes (two digits). Below 4 it takes the dead `award` slot first, as in the original; the slot itself is 4 bytes.
            char points[3];
            char rank[32];
            color.value = *pp == local ? g_localPlayerColor : 0xffffffff;
            text->color.value = color.value;
            _itoa((*pp)->points, points, 10);
            row++;
            _itoa(row, rank, 10);
            text->Print(g_renderDevice, xRank - text->GetWidth(rank, 0), y, rank, 0, 1.0f, 1.0f);
            text->Print(g_renderDevice, xCar, y, CarTypeName((*pp)->carModel), 0, 1.0f, 1.0f);
            text->Print(g_renderDevice, xPoints, y, points, 0, 1.0f, 1.0f);
            text->scaleX = 1.0f;
            float scale = room / text->GetWidth((*pp)->name, 0);
            if (scale > 0.85f) {
                scale = 0.85f;
            }
            text->scaleX = scale * sx;
            text->Print(g_renderDevice, xName, y, (*pp)->name, 0, 1.0f, 1.0f);
            text->scaleX = sxs;
            g_game->DrawFlag(g_screenScaleX * 194.0f, y + sy * 6.0f, 32.0f, 16.0f, (*pp)->nationality);
            y += sy * 28.0f;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot32(3);`: commit f85f30c).
            g_renderDevice->Flush(3);
            pp++;
        } while (row < g_sortedPlayerCount);
    }
    color.value = 0xffffffff;
    text->color.value = color.value;
    int result = 0;
    if (g_keyPressedReturn) {
        done = 1;
    }
    if (g_leftButtonPressed || done) {
        result = 1;
        g_keyboardInput->ClearKeys();
    }
    text->SetScale(sx, sy);
    text->Print(g_renderDevice, g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(0x117), 0) * 0.5f, sy * 710.0f,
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
    WrappedGlyphFont* text = g_game->text;
    if (reset) {
        m_selectedItem = 0;
        m_replayCommand = -1;
        *(char*)&m_replayBarHidden = 0;
    }
    if (g_keyPressed[VK_TAB]) {
        *(char*)&m_replayBarHidden = !*(char*)&m_replayBarHidden;
    }
    if (*(char*)&m_replayBarHidden) {
        return 0;
    }
    Vec2 mouse = (*(Vec2*)&g_mouseX);
    char over = 0;
    if (mouse.y >= g_screenScaleY * 720.0f && mouse.y <= g_screenScaleY * 752.0f) {
        for (int i = 0; i < 7; i++) {
            float x = g_replayButtonColumns[i] * 32.0f;
            float left = (x + 710.0f) * g_screenScaleX;
            float right = (x + 742.0f) * g_screenScaleX;
            if (mouse.x >= left && mouse.x <= right) {
                m_selectedItem = i;
                over = 1;
                break;
            }
        }
    }
    int step = 0;
    if (g_keyPressed[VK_LEFT]) {
        step = -1;
    } else if (g_keyPressed[VK_RIGHT]) {
        step = 1;
    }
    m_selectedItem += step;
    if (m_selectedItem < 0) {
        m_selectedItem = 0;
    } else if (m_selectedItem > 6) {
        m_selectedItem = 6;
    } else if (step) {
        mouse.x = (g_replayButtonColumns[m_selectedItem] * 32.0f + 726.0f) * g_screenScaleX;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        g_mouseInput->SetPosition(&mouse);
    }
    int result = 0;
    if (g_keyPressed[VK_RETURN] || (over && g_leftButtonPressed)) {
        switch (m_selectedItem) {
        case 0:
            m_replayCommand = 0;
            break;
        case 1:
            m_replayCommand = 1;
            break;
        case 2:
            m_replayCommand = 2;
            break;
        case 3:
            m_replayCommand = 3;
            break;
        case 4:
            m_replayCommand = 4;
            break;
        case 5:
            result = m_replayCommand = -1;

            g_keyboardInput->ClearKeys();
            break;
        case 6:
            result = 1;
            g_keyboardInput->ClearKeys();
            break;
        }
    }
    Color color;
    color.value = 0x80000000;
    Vec2 position[4];
    position[1].x = position[2].x = g_screenScaleX * 1024.0f;
    position[0].y = position[1].y = g_screenScaleY * 704.0f;
    position[2].y = position[3].y = g_screenScaleY * 768.0f;
    position[0].x = position[3].x = g_screenScaleX * 1024.0f * 0.0f;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(&m_sprite254);`: commit f85f30c).
    g_renderDevice->SetMaterial(&m_sprite254);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawRect(position, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawRect(position, color, 1.0f, 1.0f);
    color.value = 0xffffffff;
    Car* car = m_camera->target;
    if (car) {
        Player* player = car->player;
        text->color.value = color.value;
        if (g_gameMode != MODE_TIME_TRIAL) {
            text->scaleX = g_screenScaleX * 1.5625f;
            text->scaleY = g_screenScaleY * 1.5625f;
            int rank = player->stagePlace;
            text->Printf(g_renderDevice, g_screenScaleX * 8.0f, g_screenScaleY * 710.0f, "%i.", rank);
        }
        char buffer[16];
        text->SetScale(g_screenScaleX, g_screenScaleY);
        text->Print(g_renderDevice, g_screenScaleX * 114.0f, g_screenScaleY * 708.0f, player->name, 0, 1.0f, 1.0f);
        FormatTime(player->GetStageTime(), buffer);
        text->Print(g_renderDevice, g_screenScaleX * 558.0f, g_screenScaleY * 708.0f, buffer, 0, 1.0f, 1.0f);
        text->scaleX = g_screenScaleX * 0.625f;
        text->scaleY = g_screenScaleY * 0.625f;
        text->Print(g_renderDevice, g_screenScaleX * 114.0f, g_screenScaleY * 738.0f, CarTypeName(player->carModel), 0, 1.0f, 1.0f);
        if (player->bestLapTime) {
            FormatSessionTime(player->bestLapTime, buffer);
            text->Print(g_renderDevice, g_screenScaleX * 558.0f, g_screenScaleY * 738.0f, buffer, 0, 1.0f, 1.0f);
        }
        int icon = player->nationality;
        g_game->DrawFlag(g_screenScaleX * 84.0f, g_screenScaleY * 716.0f, 32.0f, 16.0f, icon);
        text->SetScale(g_screenScaleX, g_screenScaleY);
    }
    color.value = 0xffffffff;
    Vec2 uv[4];
    position[0].y = position[1].y = g_screenScaleY * 720.0f;
    position[2].y = position[3].y = g_screenScaleY * 752.0f;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(&m_replaySprite);`: commit f85f30c).
    g_renderDevice->SetMaterial(&m_replaySprite);
    for (int i = 0; i < 7; i++) {
        float v = i == m_selectedItem ? 0.5f : 0.0f;
        uv[0].x = uv[3].x = g_replayButtonColumns[i] * 0.125f;
        uv[1].x = uv[2].x = uv[3].x + 0.125f;
        uv[0].y = uv[1].y = v;
        uv[2].y = uv[3].y = v + 0.5f;
        float x = g_replayButtonColumns[i] * 32.0f;
        position[0].x = position[3].x = (x + 710.0f) * g_screenScaleX;
        position[1].x = position[2].x = (x + 742.0f) * g_screenScaleX;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
    }
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    HudPoint* cursor = g_mouseInput->GetPosition();
    DrawCursor(*cursor);
    return result;
}

// Centred text line used by FUN_0048c7e0.
#define CENTER_TEXT(index, y) \
    text->Print(g_renderDevice, g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(index), 0) * 0.5f, y, \
                GetText(index), 0, 1.0f, 1.0f)

// FUNCTION: RALLYTROPHY 0x48c7e0
// Help screen of the replay/race menu: a title, then lines chosen by `flags` (1/2/4/8 = one of four texts,
// 0x10 = extra line, 0x20, 0x40 = more lines) and the "press a key" footer. Returns 1 when a key or the mouse
// button was pressed.
// Own variable for the title's y (yt) with `float y = y0;` after it; colour via inline SetColorObj(Color(...)).
// History: analysis/history/unk_4856e0.md
int RaceMode::AwardsScreen(int unused, BYTE flags)
{
    WrappedGlyphFont* text = g_game->text;
    m_image->Draw(g_renderDevice, 0);
    text->SetColorObj(Color(g_localPlayerColor));
    float yt = g_screenScaleY * 90.0f;
    float y0 = g_screenScaleY * 240.0f;
    int result = 0;
    float step = g_screenScaleY * 64.0f;
    text->SetScale(g_screenScaleX * 1.2f, g_screenScaleY * 1.2f);
    CENTER_TEXT(0x158, yt);
    text->SetColor(ColorArg(0xffffffff));
    text->SetScale(g_screenScaleX, g_screenScaleY);
    float y = y0;
    if (flags & 0x10) {
        int index = 0;
        if (flags & 1) {
            index = m_rally + 0x159;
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
    text->SetScale(g_screenScaleX, g_screenScaleY);
    CENTER_TEXT(0x117, g_screenScaleY * 710.0f);
    int done = 0;
    if (g_keyPressed[VK_RETURN]) {
        done = 1;
    }
    if (g_leftButtonPressed || done) {
        result = 1;
        g_keyboardInput->ClearKeys();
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

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
void RaceMode::Unlock() {}
void RaceMode::FinishRace() {}  // 0x18
void RaceMode::SimulateStageTimes() {}  // 0x20
void RaceMode::Slot9() {}
void RaceMode::Draw() {}
void RaceMode::Slot16() {}
void RaceMode::DrawOverlay() {}
int RaceMode::AllFinished() { return 1; }
void RaceMode::SetRemovalAllowed(int) {}
void RaceMode::SendState(int) {}

// FUNCTION: RALLYTROPHY 0x4243b0
// SYMBOL: ?SetColor@WrappedGlyphFont@@QAEXVColorArg@@@Z
// WrappedGlyphFont::SetColor(ColorArg), an inline member of include/glyph_font.h (2026-12-24, iteration 340: was defined here and in unk_4243b0.cpp).
typedef void Inst_4243b0();
