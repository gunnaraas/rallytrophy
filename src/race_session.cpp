// RaceSession (0x491fb0-0x4952af): loading of a stage and the frame loop of a race, a replay or the demo.
// Types are in include/race.h.
#include "color_f.h"
#include "stage.h"
#include <string>
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "model_triangle_cache.h"
#include "menu_screen.h"
#include "slot_menu.h"
#include "save_game.h"                 // SaveGame (SaveStats)
#include "replay_files.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "game.h"
#include "debug_log.h"
#include "camera_preset.h"                 // CameraTable::presets
#include "config_type.h"
#include "game_options.h"
#include "game_state.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// The tables stand behind the precompiled part: with /Yu the compiler drops unread statics of precompiled headers,
// and the original has every copy (0x4f52c8, 0x4ff918, 0x500180).
#pragma hdrstop
#include "editor_stage_icons.h" // this unit's copy at 0x4ff918, behind it g_nextScreenshot
int g_nextScreenshot = 1;  // 0x4ffaac
ConfigKey g_videoKeys[1] = {   // 0x4ffab0
    { "VideoOutFps", CONFIG_INT },
};
int g_cameraViews[6] = {8, 6, 7, 0, 1, 2};  // 0x4ffab8: camera view per GameOptions::selectedCamera
void LoadCameraPresets();                   // loads the camera presets (data/settings/camera.txt, src/view_manager.cpp)

// FUNCTION: RALLYTROPHY 0x491fb0
RaceSession::RaceSession()
{
    m_input = 0;
    LoadCameraPresets();
    m_countdown = 0;
    m_fps = 25;
    m_unk2c = 1;
    m_unk28 = 0;
    m_videoOut = 0;
    m_followed = 0;
    Config config;
    config.Define(g_videoKeys, 1);
    config.Load("data/settings/video.ini", true, false, 0);
    m_fps = config.GetInt("VideoOutFps");
    config.Close();
}

// FUNCTION: RALLYTROPHY 0x492060
void RaceSession::Shutdown()
{
    delete m_unk28;
    m_unk28 = 0;
    DestroyCountdown();
}

// FUNCTION: RALLYTROPHY 0x492090
void RaceSession::CreateCountdown()
{
    if (!m_countdown) {
        m_countdown = new Sprite("CountDown");
        m_countdown->texture = new Texture("Data/Global/Overlay/CountDown.tga", 0x840, 1);
        m_countdown->texture->Upload(g_renderDevice);
        m_countdown->flags = 2;
        m_countdown->materialSources = 15;
        m_countdown->srcBlend = 5;
        m_countdown->destBlend = 6;
        m_countdown->emissive[0] = 1.0f;
        m_countdown->emissive[1] = 1.0f;
        m_countdown->emissive[2] = 1.0f;
        m_countdown->emissive[3] = 1.0f;
        m_countdown->colorOp = 2;
        m_countdown->diffuse[0] = 1.0f;
        m_countdown->diffuse[1] = 1.0f;
        m_countdown->diffuse[2] = 1.0f;
        m_countdown->diffuse[3] = 1.0f;
        m_countdown->alphaOp = 4;
    }
}

// FUNCTION: RALLYTROPHY 0x492190
void RaceSession::DestroyCountdown()
{
    if (m_countdown) {
        delete m_countdown->texture;
        delete m_countdown;
        m_countdown = 0;
    }
}

// Definitions are in address order (Run, RunAttract, RaceLoop, RecordStageProgress, HandleCameraKeys, UpdateViewport,
// PickBestPlayer, DrawCountdown), the order of the original source.

// The accessors of game_state.h, LoadScreen, Player, RaceMode and Camera are the inline sites that make the compiler call
// std::string::append out of line in Run and RunAttract (inferred with tools/c2trace; their names are ours).

// The definitions without initialiser are in the original's order: with a precompiled header the compiler
// lays them out from the last to the first.
int g_gameOverVariant;  // 0x565508
int g_cameraKeyLocked;  // 0x565504
int g_lastLocalPlayer;  // 0x565500
int g_finalStageOfRally;  // 0x5654fc
extern int g_gameOverVariant, g_lastLocalPlayer, g_finalStageOfRally;  // 0x565508 [0x565500, 0x5654fc]
void BuildColourLuts(const Vec3* light);  // 0x4701b0 (include/parallel_shadow.h)

// FUNCTION: RALLYTROPHY 0x4921d0
// demo != 0: replays data/replay/demomode<N>.rep; else one pass per local player. Returns the last loop result.
// Exact with tagged steering: the frame follows VC6's slot weight (references / declared size, heaviest nearest esp),
// so pad, number, tasks and digits are declared at the sizes that give the original's slot order; a named local in the
// last-player branch shifts the scratch-register rotation so the Slot10 vtable load lands in eax.
// History: analysis/history/race_session.md
int RaceSession::Run(RaceMode* mode, int demo, BYTE a, BYTE b)
{
    // The frame has 16 bytes whose address goes to CarInput and nothing else uses; RunAttract has the same block.
    int inputArgument[4];
    int result;
    m_demo = demo;
    g_gameOverVariant = 0;
    result = 1;
    m_lastStage = a;
    m_lastRally = b;
    LoadScreen* label = new LoadScreen;
    std::string text;
    std::string title;
    char number[5]; // an ordinary buffer; RunAttract is exact with the same size
    int rally = mode->GetRally();
    title += GetText(rally + 0xb4);
    title += " - ";
    if (!IsArcadeMode()) {
        title += GetText(0x1a);
        title += " ";
        int stageNumber = mode->GetStage();
        _itoa(stageNumber, number, 10);
        title += number;
    } else {
        title += GetText(0x2a);
        title += " ";
        title += GetText(0x1b);
        title += " ";
        int stageNumber = mode->GetStage();
        _itoa(stageNumber - g_game->trackSelect.rally[rally - 1].firstArcade, number, 10);
        title += number;
    }
    title += "\n";
    text = title;
    text += GetText(0x136);
    WrappedGlyphFont* font = g_game->text;
    label->SetMode(0);
    label->SetFont(font);
    label->SetText(text.c_str());
    label->Init(rally);
    label->SetOffset(0.0f);
    label->SetScale(0.5f);
    label->Draw(0.0f);
    g_game->SwitchMusic(3, 0);
    ViewManager* view = new ViewManager;
    m_view = view;
    DrawContext* helper = new DrawContext;
    m_drawContext = helper;
    view->name = "Car camera";
    float cameraDistance = g_renderOptions.drawDistance;
    view->SetFarPlane(cameraDistance);
    view->SetNearPlane(0.2f);
    view->SetFov(1.3508849f);
    mode->SetCamera(view);
    mode->SetDrawContext(helper);
    DEBUG_LOG("load track");
    mode->CreateStage((int)label, IsArcadeMode());
    Stage* stage = mode->m_stage;
    m_stage = stage;
    DEBUG_LOG("setup shadows");
    BuildColourLuts(&stage->scene.ambientColor);
    DEBUG_LOG("upload textures");
    {
    TextureCacheState* tasks[8]; // only 3 used, but both Run and RunAttract have 32 bytes for it
    tasks[0] = &stage->texCache;
    tasks[1] = &g_game->textures1;
    tasks[2] = &g_game->textures2;
    int total = 0;
    for (int i = 0; i < 3; i++) {
        total += tasks[i]->Count();
    }
    text = title;
    text += GetText(0x138);
    label->SetMode(50);
    label->SetText(text.c_str());
    label->SetOffset(0.5f);
    label->SetScale(0.5f);
    int done = 1;
    for (int t = 0; t < 3; t++) {
        TextureCacheState* task = tasks[t];
        for (int i = 0; i < task->Count(); i++) {
            float all = (float)total;
            task->Step(g_renderDevice);
            label->Draw((float)done / all);
            done++;
        }
    }
    }
    delete label;
    CreateCountdown();
    mode->ReloadModels((int)g_renderDevice);
    g_game->models.Reload(g_renderDevice);
    if (g_soundSystem) {
        for (int i = 0x20; i < 0x44; i++) {
            g_soundSystem->LoadSpeech(i);
        }
    }
    m_mode = mode;
    g_finalStageOfRally = 0;
    g_lastLocalPlayer = 0;
    m_input = new CarInput(g_gameWindow, inputArgument);
    m_input->StopEffects();
    if (m_demo) {
        Player* player = mode->m_localPlayers[0];
        player->SetActive(1);
        mode->SetLocalPlayer(player);
        Car* car = player->GetCar();
        m_car = car;
        g_game->SwitchMusic(1, 1);
        {
        std::string name;
        char digits[32]; // an ordinary buffer; the original's frame has 32 bytes here
        _itoa(m_demo, digits, 10);
        name = "data/replay/demomode";
        name += digits;
        name += ".rep";
        car->LoadReplay(name.c_str());
        RaceLoop(1);
        }
    } else {
        int step = mode->GetRally();
        if (IsArcadeMode()) {
            step += 8;
        } else {
            step += 3;
        }
        if (GetGameMode() >= MODE_SINGLE_STAGE) {
            int again = 1;
            do {
                if (GetGameMode() != MODE_TIME_TRIAL) {
                    mode->SimulateStageTimes();
                }
                for (int i = 0; i < (int)mode->m_localPlayers.size(); i++) {
                    mode->m_localPlayers[i]->SetActive(0);
                    mode->m_localPlayers[i]->ResetStageTimes();
                }
                for (int idx = 0; idx < (int)mode->m_localPlayers.size();) {
                    if (idx + 1 == (int)mode->m_localPlayers.size() && GetGameMode() == MODE_SINGLE_STAGE) {
                        g_lastLocalPlayer = 1;
                    } else {
                        g_lastLocalPlayer = 0;
                    }
                    Player* p = mode->m_localPlayers[idx];
                    Car* car = p->GetCar();
                    p->SetActive(1);
                    mode->SetLocalPlayer(p);
                    m_car = car;
                    car->RepairAll();
                    mode->SaveSnapshots(0, 0);
                    g_game->SwitchMusic(step, 1);
                    DEBUG_LOG("enter loop");
                    int r = RaceLoop(0);
                    mode->SendState(3);
                    again = 0;
                    if (r > 0) {
                        mode->SaveSnapshots(1, 0);
                        DEBUG_LOG("update records");
                        mode->SubmitRecords(0);
                        m_car->RepairAll();
                        DEBUG_LOG("set replay music");
                        g_game->SwitchMusic(1, 1);
                        DEBUG_LOG("enter loop");
                        r = RaceLoop(1);
                        p->SetActive(0);
                    }
                    if (r == -1) {
                        again = 1;
                        break;
                    }
                    if (r == -2) {
                        again = 0;
                        goto multiDone;
                    }
                    idx = idx + 1;
                }
            } while (again);
        multiDone:
            result = -2;
        } else {
            mode->SimulateStageTimes();
            for (int i = 0; i < (int)mode->m_localPlayers.size(); i++) {
                mode->m_localPlayers[i]->SetActive(0);
                mode->m_localPlayers[i]->ResetStageTimes();
            }
            for (int idx = 0; idx < (int)mode->m_localPlayers.size();) {
                if (idx + 1 == (int)mode->m_localPlayers.size()) {
                    // Through the accessor (name ours), which keeps the value in a register of its own.
                    g_finalStageOfRally = mode->IsFinalStage();
                    g_lastLocalPlayer = 1;
                } else {
                    g_finalStageOfRally = 0;
                    g_lastLocalPlayer = 0;
                }
                Player* p = mode->m_localPlayers[idx];
                Car* car = p->GetCar();
                m_car = car;
                p->SetActive(1);
                mode->SetLocalPlayer(p);
                mode->SaveSnapshots(0, 0);
                g_game->SwitchMusic(step, 1);
                int r = RaceLoop(0);
                mode->SendState(3);
                if (r > 0) {
                    mode->SaveSnapshots(1, 0);
                    if (g_race.relayRace) {
                        g_game->replayStore->SaveChamp();
                        g_game->save->SaveStats();
                    }
                    mode->SubmitRecords(0);
                    mode->SubmitRally();
                    m_car->EmptyStub();
                    mode->RestoreSnapshots(0, 0);
                    g_game->SwitchMusic(1, 1);
                    result = RaceLoop(1);
                    p->SetActive(0);
                } else {
                    result = r;
                }
                if (result <= 0) {
                    break;
                }
                idx = idx + 1;
            }
        }
    }
    g_game->StopMusic();
    if (g_soundSystem) {
        for (int i = 0x20; i < 0x44; i++) {
            g_soundSystem->ReleaseSpeech(i);
        }
    }
    {
        g_renderDevice->SetClearColor(ColorF(0.0f, 0.0f, 0.0f, 0.0f));
        g_renderDevice->Clear(CLEAR_COLOR);
        g_renderDevice->Present();
    }
    delete m_input;
    m_input = 0;
    mode->DeleteStage();
    m_stage = 0;
    g_keyboardInput->ClearKeys();
    delete m_view;
    delete m_drawContext;
    return result;
}

// FUNCTION: RALLYTROPHY 0x492e40
// Variant of Run for the alternative Game entry (0x434300): loads the stage, plays the first local player.
// The renderer's Clear takes its colour as four floats (ColorF); the zero stores are float immediates.
// Named locals stageNumber/font pick registers.
// History: analysis/history/race_session.md
int RaceSession::RunAttract(RaceMode* mode)
{
    // The same 16-byte argument and tasks[8] as in Run.
    int inputArgument[4];
    g_race.demoMode = 1;
    m_demo = 0;
    g_gameOverVariant = 0;
    m_lastStage = 0;
    m_lastRally = 0;
    LoadScreen* label = new LoadScreen;
    std::string text;
    std::string title;
    char number[5];
    int rally = mode->GetRally();
    title += GetText(rally + 0xb4);
    title += " - ";
    if (!IsArcadeMode()) {
        title += GetText(0x1a);
        title += " ";
        int stageNumber = mode->GetStage();
        _itoa(stageNumber, number, 10);
        title += number;
    } else {
        title += GetText(0x2a);
        title += " ";
        title += GetText(0x1b);
        title += " ";
        int stageNumber = mode->GetStage();
        _itoa(stageNumber - g_game->trackSelect.rally[rally - 1].firstArcade, number, 10);
        title += number;
    }
    title += "\n";
    text = title;
    text += GetText(0x136);
    WrappedGlyphFont* font = g_game->text;
    label->SetMode(0);
    label->SetFont(font);
    label->SetText(text.c_str());
    label->Init(rally);
    label->SetOffset(0.0f);
    label->SetScale(0.5f);
    label->Draw(0.0f);
    g_game->SwitchMusic(3, 0);
    ViewManager* view = new ViewManager;
    m_view = view;
    DrawContext* helper = new DrawContext;
    m_drawContext = helper;
    view->name = "Car camera";
    view->SetNearPlane(0.2f);
    float cameraDistance = g_renderOptions.drawDistance;
    view->SetFarPlane(cameraDistance);
    view->SetFov(1.3508849f);
    mode->SetCamera(view);
    mode->SetDrawContext(helper);
    mode->CreateStage((int)label, IsArcadeMode());
    Stage* stage = mode->m_stage;
    m_stage = stage;
    BuildColourLuts(&stage->scene.ambientColor);
    {
    TextureCacheState* tasks[8];
    tasks[0] = &stage->texCache;
    tasks[1] = &g_game->textures1;
    tasks[2] = &g_game->textures2;
    int total = 0;
    for (int i = 0; i < 3; i++) {
        total += tasks[i]->Count();
    }
    text = title;
    text += GetText(0x138);
    label->SetMode(50);
    label->SetText(text.c_str());
    label->SetOffset(0.5f);
    label->SetScale(0.5f);
    int done = 1;
    for (int t = 0; t < 3; t++) {
        TextureCacheState* task = tasks[t];
        for (int i = 0; i < task->Count(); i++) {
            float all = (float)total;
            task->Step(g_renderDevice);
            label->Draw((float)done / all);
            done++;
        }
    }
    }
    delete label;
    CreateCountdown();
    mode->ReloadModels((int)g_renderDevice);
    g_game->models.Reload(g_renderDevice);
    if (g_soundSystem) {
        for (int i = 0x20; i < 0x44; i++) {
            g_soundSystem->LoadSpeech(i);
        }
    }
    m_mode = mode;
    g_finalStageOfRally = 0;
    g_lastLocalPlayer = 0;
    m_input = new CarInput(g_gameWindow, inputArgument);
    m_input->StopEffects();
    int step = mode->GetRally() + 8;
    if (!IsArcadeMode()) {
        step = mode->GetRally() + 3;
    }
    Player* player = mode->m_localPlayers[0];
    player->SetActive(1);
    mode->SetLocalPlayer(player);
    Car* car = player->GetCar();
    m_car = car;
    g_lastLocalPlayer = 0;
    mode->SaveSnapshots(0, 0);
    g_game->SwitchMusic(step, 1);
    RaceLoop(1);
    g_game->StopMusic();
    if (g_soundSystem) {
        for (int i = 0x20; i < 0x44; i++) {
            g_soundSystem->ReleaseSpeech(i);
        }
    }
    {
        g_renderDevice->SetClearColor(ColorF(0.0f, 0.0f, 0.0f, 0.0f));
        g_renderDevice->Clear(CLEAR_COLOR);
        g_renderDevice->Present();
    }
    delete m_input;
    m_input = 0;
    mode->DeleteStage();
    m_stage = 0;
    g_keyboardInput->ClearKeys();
    delete m_view;
    delete m_drawContext;
    g_race.demoMode = 0;
    return 1;
}

// The folded empty function 0x48e660 called without an object, and the empty
// debug overlay at 0x56aeb0.
void EmptyFunction();
#include "hash_map.h"
extern DebugOverlay g_debugOverlay;  // 0x56aeb0

// Sets the projection from a view (inlined at both draw passes).
inline void SetViewPerspective(RenderDevice* device, float z, float x, float y)
{
    device->SetPerspective(z, 1.0f, x, y, 1);
}

// FUNCTION: RALLYTROPHY 0x493650
// The frame loop of a race: runs until a menu ends it or the program quits. Returns 1 go on, -1 restart, -2 leave.
// demo = 1 plays the recorded replay instead of driving. RaceMode::Update runs in steps of 4 ms (a replay: 16 ms at a
// quarter of the speed, or four times the speed).
// States: 0 driving, 1 in-game menu, 2 replay bar, 3 comparison with the record, 4 stage results, 5 totals, 6 points,
// 7 waiting for the other players, 8 awards, 9 menu after the stage, 10 game over, 11 saving the replay.
// What makes it exact:
// - Scratch rotor: the time test, the `frozen` argument, SetGhosted's arguments, the car and the store of 1 are read through
//   accessors, which makes them register webs. GetLocalPlayer() at SetGhosted is also the original's `mov ecx,eax`.
// - The value stored before phase / accum / timer is read through an accessor: demo is loaded and the zero is in eax.
// - Light and fog block: the registers follow the rotor in source order, so the order is x, y, z, colour, near, far, density;
//   the store order needs the alias edges of three class assignments.
// - The `this` reload in the latch (original: once, before the loop test): back edge and exit edge must both start with it,
//   and reloads on an edge go in ascending web number. The accessor read gives that order.
// History: analysis/history/race_session.md
int RaceSession::RaceLoop(int demo)
{
    int quit = 0;
    int result = 1;
    int wait = 0;
    ViewManager* camera = m_view; // loaded before the car: puts the view pointer in the first register like the original
    Car* car = m_car;
    CameraTable::presets[8].position.x = car->interiorLoc.x;
    CameraTable::presets[8].position.y = car->interiorLoc.y;
    CameraTable::presets[8].position.z = car->interiorLoc.z;
    CameraTable::presets[7].position.x = car->bumperLoc.x;
    CameraTable::presets[7].position.y = car->bumperLoc.y;
    camera->target = 0;
    camera->localPlayer = 1;
    CameraTable::presets[7].position.z = car->bumperLoc.z;
    camera->SetInCarCamera(&car->hoodLoc);
    SceneTransform world;
    world.SetIdentity();
    car->EmptyStub();
    car->PlaceAt(Vec3(0.0f, 5.0f, 3.0f), world);

    m_paused = 0;
    m_followed = 0;
    m_raceOver = 0;
    int view;
    if (demo) {
        view = -1;
    } else {
        view = g_cameraViews[g_options.selectedCamera];
    }
    UpdateViewport(1);
    m_view->SelectView(view);
    m_view->PlaceCamera();
    g_renderDevice->SetRenderState(RS_CULL_MODE, CULL_COUNTERCLOCKWISE);
    SetViewPerspective(g_renderDevice, m_view->fov, m_view->nearPlane, m_view->farPlane);
    g_renderDevice->SetAlphaTest(5, 0.04f, 0.49f);
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 1);
    g_renderDevice->SetDepthFunc(DEPTH_LESS_EQUAL);
    g_renderDevice->SetClearDepth(1.0f);

    int ringIndex = 0;
    float ring[8];
    memset(ring, 0, sizeof(ring));
    g_keyboardInput->ClearKeys();
    Player* local = m_mode->GetLocalPlayer();
    m_input->automaticGears = local->GetAutomaticGears();
    int phase = 0;
    DWORD accum = 0;
    int timer = 0xdac;
    int state;
    int first;
    int startPending;
    if (demo) {
        state = 2;
        first = 1;
        startPending = 1;
        g_race.replaySpeed = 1;
        m_mode->m_replayCommand = -1;
    } else {
        state = 7;
        first = 1;
        m_paused = 0;
        startPending = 1;
        g_race.replaySpeed = 0;
    }
    Timer clock;
    clock.Reset();
    if (g_race.networkGame && !g_race.demoMode) {
        m_paused = 0;
    }
    m_mode->StartSounds();
    DEBUG_LOG("Call mpTrack->audiostart");
    m_stage->PlayAll();
    int speech = 0;
    quit = 0;
    m_mode->PlaceAtStart(demo);
    m_view->SelectView(view);
    DEBUG_LOG("clear events");
    m_input->ClearOneShots();
    DEBUG_LOG("enter gameloop");
    int awards;
    int soundTimer = 0;
    int resumed = 1;
    int lastSpeed = -1;
    view = -1;
    while (PumpMessages(wait)) {
        {
            if (quit || phase == 2) {
                break;
            }
            if (resumed) {
                resumed = 0;
                g_keyboardInput->ClearKeys();
                g_leftButtonPressed = 0;
                g_rightButtonPressed = 0;
            }
            if (startPending) {
                m_mode->Reset(demo);
                startPending = 0;
            }
            g_game->Update();
            if (!g_renderDevice->m_active) {
                m_paused = 1;
                g_soundSystem->SetVolume(0);
                m_input->StopEffects();
                g_soundSystem->Update();
                if (state == 0) {
                    state = 1;
                    first = 1;
                }
                if (!g_race.networkGame || g_race.demoMode) {
                    wait = (int)g_renderDevice;
                    continue;
                }
            }
            if (wait) {
                clock.Update();
                accum = 0;
                wait = 0;
                resumed = 1;
                continue;
            }
            if (view != -1 && demo) {
                switch (view) {
                case 0:
                    m_mode->RestoreSnapshots(0, 0);
                    m_mode->Reset(demo);
                    m_view->PlaceCamera();
                case 1:
                    g_race.replaySpeed = 1;
                    break;
                case 2:
                    g_race.replaySpeed = 2;
                    break;
                case 3:
                    g_race.replaySpeed = 3;
                    break;
                case 4:
                    g_race.replaySpeed = 4;
                    break;
                }
                view = -1;
            }
            if (g_keyPressed[VK_ESCAPE] && !state) {
                state = 1;
                first = 1;
                m_paused = 1;
                g_soundSystem->SetVolume(0);
                m_input->StopEffects();
            }
            if (!speech && m_mode->running && !demo) {
                speech = 1;
                g_soundSystem->QueueSpeech(0x20, 0, 0);
            }
            if (!demo) {
                int v = m_mode->m_localRank;
                if (lastSpeed != v) {
                    lastSpeed = v;
                    if (v == 1) {
                        g_soundSystem->QueueSpeech(0x42, 1, 0);
                    }
                }
            }
            if (!m_mode->IsJoined()) {
                phase = 1;
            }
            clock.Update();
            DWORD elapsed = clock.m_delta;
            if (m_videoOut) {
                elapsed = 1000 / m_fps;
            }
            DWORD chunk = g_race.replaySpeed == 3 ? 16 : 4;
            DWORD total = accum + elapsed;
            if (total < chunk) {
                accum = total;
                continue;
            }
            accum = total % chunk;
            total -= accum;
            int dt = total;
            if (g_race.replaySpeed == 3) {
                total >>= 2;
                dt = total;
            } else if (g_race.replaySpeed == 4) {
                total <<= 2;
                dt = total;
            }
            g_raceLoopTime += dt;
            // The original divides (the constant has its own place in .rdata, 0x4e1400: VC6 names an unrounded reciprocal differently).
            float dtSec = (float)total / 1000.0f;
            m_stage->UpdateAmbient(dt);
            if (demo) {
                if (m_mode->GetTime() + dt >= m_car->recorder.lastTime) {
                    if (m_demo) {
                        phase = 2;
                    } else {
                        m_mode->RestoreSnapshots(0, 0);
                        m_mode->Reset(demo);
                        m_view->PlaceCamera();
                    }
                }
            }
            g_renderDevice->SetRenderState(RS_FOG, 0);
            g_renderDevice->Clear(CLEAR_DEPTH);
            if (state != 0xb) {
                HandleCameraKeys(m_view, demo);
            }
            if (!demo) {
                CarInput* input = m_input;
                if (input->cameraButton && !g_cameraKeyLocked) {
                    if (++g_options.selectedCamera > 5) {
                        g_options.selectedCamera = 0;
                    }
                    m_view->SelectView(g_cameraViews[g_options.selectedCamera]);
                }
                if (input->resetButton && m_mode->running && m_mode->GetTime() >= 1000) {
                    CarBody* body = car->body;
                    if (body->vel.x * body->vel.x + body->vel.y * body->vel.y + body->vel.z * body->vel.z <= 1.0f) {
                        m_mode->RespawnPlayer(local);
                    }
                }
            }
            ring[ringIndex++] = (float)elapsed / 1000.0f;
            ringIndex %= 8;
            if (!m_paused) {
                CarInput* input = m_input;
                input->ClearOneShots();
                if (!demo) {
                    RaceMode* mode = m_mode;
                    m_input->Update(car, dt, mode->IsFrozen());
                    if (mode->IsRunEnded()) {
                        car->throttle = 0;
                    }
                } else {
                    input->UpdateDemo();
                }
            }
            if (!m_paused || g_race.networkGame) {
                if (g_race.replaySpeed != 2) {
                    m_mode->Update(dt);
                }
            }
            ViewManager* v = m_view;
            v->UpdateWorldTransforms(0);
            v->UpdateBasis();
            SetViewPerspective(g_renderDevice, v->fov, v->nearPlane, v->farPlane);
            g_renderDevice->SetCameraMatrix(v->world.m, 1);
            DrawContext* ctx = m_drawContext;
            ctx->ClearViews();
            EmptyFunction();
            Stage* stage = m_stage;
            g_drawContext = ctx;
            stage->CollectVisible(v, ctx);
            ctx->ambient = stage->scene.ambientColor;
            ctx->fogColor = stage->scene.fogColor;
            ctx->fog = stage->scene.fog;
            ctx->fogMode = g_detail.fog ? stage->scene.fogMode : 0;
            ctx->roots.Add(v);
            RaceMode* mode = m_mode;
            mode->DrawSetup(ctx, v);
            ctx->UpdateWorldTransforms(v);
            ctx->CullViews(g_renderDevice, v);
            car->SetupMirrorCamera(v);
            mode->DrawCars(ctx, v, dt);
            if (g_renderDevice->BeginScene()) {
                g_renderDevice->SetCameraMatrix(v->world.m, 1);
                SetViewPerspective(g_renderDevice, v->fov, v->nearPlane, v->farPlane);
                m_stage->RenderSky(g_renderDevice, v);
                mode->UpdateSounds(dt);
                mode->UpdateCarLighting(ctx, v);
                ctx->DrawViews(g_renderDevice, v);
                mode->DrawCarShadows(ctx, v);
                mode->DrawNameTags(v);
                g_renderDevice->ResetWorldMatrix(1);
                g_renderDevice->Flush(3);
                m_stage->UpdateWeather(g_renderDevice, v, ctx, dtSec);
                g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 1);
                g_renderDevice->SetDepthFunc(DEPTH_LESS_EQUAL);
                ctx->FlushDrawLast(g_renderDevice, v);
                g_renderDevice->Flush(3);
                g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
                g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
                g_renderDevice->SetRenderState(RS_FOG, 0);
                m_stage->UpdateSky(g_renderDevice, v, ctx, dtSec);
                g_renderDevice->Flush(3);
                if (!demo && !m_raceOver) {
                    car->DrawMirror(dtSec);
                    car->DrawGauges();
                    car->FlushMessageQueue();
                    if (car->wrongWay) {
                        mode->DrawWrongWay();
                    }
                    mode->DrawCarMessage();
                }
                g_renderDevice->Flush(3);
                g_renderDevice->EnableLights(0);
                float sum = 0.0f;
                for (int i = 0; i < 8; i++) {
                    sum += ring[i];
                }
                float fps = 8.0f / sum;
                if (!demo) {
                    DrawCountdown(mode);
                }
                int fpsInt = FloatToInt(fps);
                WrappedGlyphFont* text = g_game->text;
                text->color.value = 0xffffffff;
                if (!m_demo && !demo && !m_raceOver) {
                    m_mode->Draw();
                    m_mode->Slot16();
                    m_mode->DrawOverlay();
                }
                g_debugOverlay.EmptyStub();
                g_debugOverlay.DrawDebugText(text, 0, 0);
                g_debugOverlay.EmptyStub();
                g_renderDevice->GetStatistics();
                if (state) {
                    switch (state) {
                    case 7:
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        if (m_mode->WaitingScreen(first) == 1) {
                            state = 0;
                            m_input->ClearOneShots();
                            m_paused = 0;
                        }
                        first = 0;
                        break;
                    case 2: {
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        RaceMode* m = m_mode;
                        m_paused = 0;
                        int r = m->ReplayBar(first);
                        int command = m->m_replayCommand;
                        m->m_replayCommand = -1;
                        if (command != -1) {
                            view = command;
                        }
                        if (r == 1) {
                            if (g_race.demoMode) {
                                m_input->ClearOneShots();
                                m_paused = 0;
                                state = 0;
                                quit = 1;
                                result = 1;
                                break;
                            }
                            state = 9;
                            if (!g_race.networkGame && !g_race.gameMode && g_lastLocalPlayer && g_finalStageOfRally) {
                                first = 0;
                                awards = 0;
                                int bestPlace = 1000;
                                int bestRank = 1000;
                                if (g_race.arcadeMode) {
                                    Player* p = m->m_localPlayers[0];
                                    if (p->place < bestPlace) {
                                        bestPlace = p->place;
                                    }
                                    if (p->rank < bestRank) {
                                        bestRank = p->rank;
                                    }
                                    if (bestPlace > 3 && g_assists.qualifyRequired) {
                                        g_gameOverVariant = 1;
                                        state = 10;
                                        awards = 0;
                                    } else {
                                        if (m_lastRally) {
                                            first = g_game->UnlockCarsForRank(bestRank, p);
                                            if (bestRank == 1) {
                                                awards = 1;
                                            } else {
                                                switch (g_options.difficulty) {
                                                case 1:
                                                    if (bestRank <= 2) {
                                                        awards = 2;
                                                    }
                                                    break;
                                                case 2:
                                                    if (bestRank <= 3) {
                                                        awards = 4;
                                                    }
                                                    break;
                                                }
                                            }
                                        } else {
                                            awards = 0x10;
                                            if (bestPlace == 1) {
                                                awards = 0x11;
                                            } else if (bestPlace <= 3) {
                                                awards = 0x14;
                                            }
                                        }
                                        if (first & 1) {
                                            awards |= 0x20;
                                        }
                                        if (first & 2) {
                                            awards |= 0x40;
                                        }
                                    }
                                } else {
                                    for (int i = 0; i < (int)m->m_localPlayers.size(); i++) {
                                        Player* p = m->m_localPlayers[i];
                                        if (p->place < bestPlace) {
                                            bestPlace = p->place;
                                        }
                                        if (p->rank < bestRank) {
                                            bestRank = p->rank;
                                        }
                                        if (m_lastRally) {
                                            first |= g_game->UnlockCarsForRankEach(p->rank, p);
                                        }
                                    }
                                    if (first & 1) {
                                        awards = 0x20;
                                    }
                                    if (first & 2) {
                                        awards |= 0x40;
                                    }
                                    if (m_lastRally) {
                                        if (bestRank == 1) {
                                            awards |= 1;
                                        } else {
                                            switch (g_options.difficulty) {
                                            case 1:
                                                if (bestRank <= 3) {
                                                    awards |= 4;
                                                }
                                                break;
                                            case 2:
                                                if (bestRank <= 6) {
                                                    awards |= 8;
                                                }
                                                break;
                                            }
                                        }
                                    } else {
                                        awards |= 0x10;
                                        if (bestPlace == 1) {
                                            awards |= 1;
                                        } else if (bestPlace <= 6) {
                                            awards |= 8;
                                        }
                                    }
                                    if (bestPlace > 6 && g_assists.qualifyRequired) {
                                        g_gameOverVariant = 2;
                                        state = 10;
                                        awards = 0;
                                    }
                                }
                                if (awards) {
                                    state = 8;
                                }
                            }
                            first = 1;
                            view = -1;
                        } else if (r == -1) {
                            view = -1;
                            if (!g_race.demoMode) {
                                state = 0xb;
                                first = 1;
                            } else {
                                first = 0;
                            }
                        } else {
                            first = 0;
                        }
                        break;
                    }
                    case 11:
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        m_paused = 0;
                        if (m_mode->NameMenu(first) == 1) {
                            state = 2;
                            first = 1;
                        } else {
                            first = 0;
                        }
                        break;
                    case 3:
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        m_paused = 0;
                        if (m_mode->RallySummary(first) == 1) {
                            if (g_race.gameMode == MODE_TIME_TRIAL) {
                                quit = 1;
                                result = 1;
                                state = 0;
                            } else {
                                state = 4;
                                first = 1;
                            }
                        } else {
                            first = 0;
                        }
                        break;
                    case 4:
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        m_paused = 0;
                        if (m_mode->DrawStageResults(first) == 1) {
                            if (g_lastLocalPlayer) {
                                state = 5;
                                first = 1;
                            } else {
                                quit = 1;
                                result = 1;
                                state = 0;
                                first = 0;
                            }
                        } else {
                            first = 0;
                        }
                        break;
                    case 5:
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        m_paused = 0;
                        if (m_mode->DrawTotalResults(first) == 1) {
                            if (g_finalStageOfRally) {
                                state = 6;
                                first = 1;
                            } else {
                                quit = 1;
                                result = 1;
                                state = 0;
                                first = 0;
                            }
                        } else {
                            first = 0;
                        }
                        break;
                    case 6:
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        m_paused = 0;
                        if (m_mode->PointsScreen(first) == 1) {
                            quit = 1;
                            result = 1;
                            state = 0;
                        } else {
                            first = 0;
                        }
                        break;
                    case 1: {
                        if (demo) {
                            m_paused = 0;
                        }
                        int r = m_mode->InGameMenu(first);
                        switch (r) {
                        case 1:
                            m_input->ClearOneShots();
                            m_paused = 0;
                            state = 0;
                            if (demo) {
                                quit = 1;
                                result = 1;
                            }
                            break;
                        case -1:
                            quit = 1;
                            result = -1;
                            break;
                        case -2:
                            quit = 1;
                            result = -2;
                            break;
                        }
                        if (r != 0) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        first = 0;
                        break;
                    }
                    case 9: {
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        m_paused = 0;
                        int r = m_mode->PauseMenu(first, g_lastLocalPlayer);
                        switch (r) {
                        case 1:
                            m_input->ClearOneShots();
                            m_paused = 0;
                            state = 0;
                            if (demo) {
                                quit = 1;
                                result = 1;
                            }
                            break;
                        case -1:
                            quit = 1;
                            result = -1;
                            break;
                        case -2:
                            quit = 1;
                            result = -2;
                            break;
                        }
                        if (r != 0) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        first = 0;
                        break;
                    }
                    case 8:
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        m_paused = 0;
                        if (m_mode->AwardsScreen(first, (BYTE)awards) == 1) {
                            state = 9;
                            first = 1;
                        } else {
                            first = 0;
                        }
                        break;
                    case 10: {
                        if (g_renderDevice->m_active) {
                            g_soundSystem->SetVolume(0x7f);
                        }
                        RaceMode* m = m_mode;
                        m_paused = 0;
                        if (m->DrawGameOver(first, g_gameOverVariant) == 1) {
                            state = 9;
                            first = 1;
                            m->EndRun();
                        } else {
                            first = 0;
                        }
                        break;
                    }
                    }
                }
                g_renderDevice->EndScene();
                if (g_keyPressed[VK_F12]) {
                    VidImage* frame = g_renderDevice->GrabFrame();
                    if (frame) {
                        char name[0x100];
                        sprintf(name, "ScreenShots/rally_%i.tga", g_nextScreenshot);
                        VidImage* image = new VidImage(frame, 0);
                        if (image->Save(name)) {
                            g_nextScreenshot++;
                        }
                        delete image;
                        g_renderDevice->ReleaseFrame();
                    }
                }
                g_renderDevice->Present();
            }
            if (g_soundSystem) {
                soundTimer -= dt;
                if (soundTimer <= 0) {
                    soundTimer = 64 - (-soundTimer) % 64;
                    ViewManager* listener = m_view;
                    g_soundSystem->SetListener(listener->world);
                    g_soundSystem->SetListenerPosition(listener->position);
                    g_soundSystem->Update();
                }
            }
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            if (!demo) {
                if (phase == 0) {
                    if (local->HasFinished()) {
                        timer = 0xdac;
                        RecordStageProgress();
                        m_mode->FinishRace();
                        int speechId;
                        int splitTime = local->splitTimes[10];
                        phase = 1;
                        const Vec3& limits = m_stage->commentTimes;
                        if ((rand() & 0xff) < 0x5c) {
                            speechId = 0x21;
                        } else {
                            if (splitTime < FloatToInt(limits.x * 1000.0f)) {
                                speechId = rand() % 3 + 0x2c;
                            } else {
                                if (splitTime < FloatToInt(limits.y * 1000.0f)) {
                                    speechId = rand() % 6 + 0x26;
                                } else {
                                    speechId = rand() % 4 + 0x22;
                                }
                            }
                        }
                        if (g_assists.speechEnabled) {
                            g_soundSystem->QueueSpeech(speechId, 1, 0);
                        }
                    }
                    if (local->GetCar()->wrecked) {
                        timer = 0x1388;
                        phase = 1;
                        m_mode->EndRun();
                    }
                } else if (phase == 1) {
                    timer -= dt;
                    if (timer < 0) {
                        if (!m_raceOver) {
                            RaceMode* m = m_mode;
                            m->SendState(3);
                            m_raceOver = 1;
                            if (m->IsRunEnded()) {
                                state = 10;
                                g_gameOverVariant = 0;
                            } else {
                                m->SubmitRecords(1);
                                state = (g_race.arcadeMode != 0) + 3;
                            }
                            first = 1;
                            if (!m->HasAllResults()) {
                                PickBestPlayer();
                                m_view->SelectView(-1);
                                m_view->PlaceCamera();
                            }
                        } else if (g_race.networkGame) {
                            m_mode->GetLocalPlayer()->SetGhosted(1, m_mode->GetTime());
                        }
                        RaceMode* m = m_mode;
                        timer = -1;
                        if (m->HasAllResults() || m->IsRunEnded()) {
                            m->StopRecorders();
                        }
                    }
                }
            }
        }
    }
    m_input->StopEffects();
    m_mode->StopSounds();
    m_stage->StopAll();
    if (g_soundSystem) {
        g_soundSystem->StopSpeech();
        g_soundSystem->Update();
    }
    DEBUG_LOG("Exit gameloop");
    return result;
}

// FUNCTION: RALLYTROPHY 0x494c80
// Unlocks the rally and stage the player has reached (not in network games).
void RaceSession::RecordStageProgress()
{
    if (!g_race.networkGame) {
        int stage = m_mode->m_rally;
        int progress = m_mode->m_stageNumber;
        if (g_race.arcadeMode) {
            if (stage > g_unlocks.arcadeRallies) {
                g_unlocks.arcadeRallies = stage;
            }
            int delta = progress - g_game->trackSelect.rally[stage - 1].firstArcade;
            if (delta > g_unlocks.arcadeStages[stage - 1]) {
                g_unlocks.arcadeStages[stage - 1] = delta;
            }
        } else {
            if (stage > g_unlocks.rallies) {
                g_unlocks.rallies = stage;
            }
            if (progress > g_unlocks.stages[stage - 1]) {
                g_unlocks.stages[stage - 1] = progress;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x494d00
// The keys that change the camera; flag = 1 in a replay.
void RaceSession::HandleCameraKeys(ViewManager* view, int flag)
{
    int allowed = (!flag && !m_raceOver) ? 0 : 1;
    if (g_keyPressed['1']) {
        int select = 8;
        if (!view->localPlayer) {
            select = 7;
        }
        m_view->SelectView(select);
        g_options.selectedCamera = 0;
    } else if (g_keyPressed['2']) {
        m_view->SelectView(6);
        g_options.selectedCamera = 1;
    } else if (g_keyPressed['3']) {
        m_view->SelectView(7);
        g_options.selectedCamera = 2;
    } else if (g_keyPressed['4']) {
        m_view->SelectView(0);
        g_options.selectedCamera = 3;
    } else if (g_keyPressed['5']) {
        m_view->SelectView(1);
        g_options.selectedCamera = 4;
    } else if (g_keyPressed['6']) {
        m_view->SelectView(2);
        g_options.selectedCamera = 5;
    } else if (g_keyPressed['7'] && allowed) {
        m_view->SelectView(3);
    } else if (g_keyPressed['8'] && allowed) {
        m_view->SelectView(4);
    } else if (g_keyPressed['9'] && allowed) {
        m_view->SelectView(5);
    } else if (g_keyPressed['0'] && allowed) {
        m_view->SelectView(-1);
    }
    if (m_raceOver || (flag && (g_race.networkGame || g_race.arcadeMode)) || g_race.demoMode) {
        int step = m_input->step;
        if (step) {
            m_followed += step;
            int count = m_mode->m_players.size();
            if (m_followed >= count) {
                m_followed = 0;
            } else if (m_followed < 0) {
                m_followed = count - 1;
            }
            if (!m_mode->m_players[m_followed]->car) {
                for (int i = 0; i < count; i++) {
                    if (step > 0) {
                        if (++m_followed >= count) {
                            m_followed = 0;
                        }
                    } else if (--m_followed < 0) {
                        m_followed = count - 1;
                    }
                    if (m_mode->m_players[m_followed]->car) {
                        break;
                    }
                }
            }
            UpdateViewport(0);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x494f00
// Lets the camera follow the player m_followed, or with keep = 1 the local player.
void RaceSession::UpdateViewport(int keep)
{
    RaceMode* mode = m_mode;
    int count = mode->m_players.size();
    if (count) {
        if (keep) {
            Player* local = mode->m_localPlayer;
            for (int i = 0; i < (int)mode->m_players.size(); i++) {
                if (mode->m_players[i] == local) {
                    m_followed = i;
                    break;
                }
            }
        }
        if (m_followed >= count) {
            m_followed = 0;
        } else if (m_followed < 0) {
            m_followed = count - 1;
        }
        Player* player = mode->m_players[m_followed];
        Car* car = player->car;
        ViewManager* view = m_view;
        view->localPlayer = player->local != 0;
        CameraTable::presets[8].position.x = car->interiorLoc.x;
        CameraTable::presets[8].position.y = car->interiorLoc.y;
        CameraTable::presets[8].position.z = car->interiorLoc.z;
        CameraTable::presets[7].position.x = car->bumperLoc.x;
        CameraTable::presets[7].position.y = car->bumperLoc.y;
        CameraTable::presets[7].position.z = car->bumperLoc.z;
        view->SetInCarCamera(&car->hoodLoc);
        view->SetTarget(car, m_stage);
        view->PlaceCamera();
    }
}

// FUNCTION: RALLYTROPHY 0x495000
// Follows another player. In spite of the name it takes the active, unfinished remote player with the fewest splits.
void RaceSession::PickBestPlayer()
{
    RaceMode* mode = m_mode;
    int count = mode->m_players.size();
    if (count) {
        int best = 1000;
        for (int i = 0; i < (int)mode->m_players.size(); i++) {
            Player* player = mode->m_players[i];
            if (!player->local && player->active && !player->finished && player->splitsPassed < best) {
                best = player->splitsPassed;
                m_followed = i;
            }
        }
        UpdateViewport(0);
    }
}

// FUNCTION: RALLYTROPHY 0x495080
// Draws the start countdown from -3000 to 1000 ms: one picture per second, which grows and fades.
void RaceSession::DrawCountdown(RaceMode* mode)
{
    int active = mode->running;
    if (active) {
        int time = mode->m_time;
        if (time >= 1000) {
            DestroyCountdown();
            return;
        }
        CreateCountdown();
        int ms = time + 3000;
        if (ms >= 0 && ms < 4000) {
            int fraction = ms % 1000;
            int second = ms / 1000;
            Vec2 position[4];
            Vec2 uv[4];
            float u = 0.0f;
            float v = 0.0f;
            if (second & 1) {
                u = 0.5f;
            }
            if (second & 2) {
                v = 0.5f;
            }
            uv[0].y = uv[1].y = v;
            uv[0].x = uv[3].x = u;
            uv[1].x = uv[2].x = u + 0.5f;
            uv[2].y = uv[3].y = v + 0.5f;
            float t = fraction / 1000.0f; // a division, as the original
            float g = t * 320.0f;
            float h = t * 320.0f;
            position[0].x = position[3].x = 480.0f - g;
            position[0].y = position[1].y = 352.0f - h;
            position[1].x = position[2].x = g + 544.0f;
            position[2].y = position[3].y = h + 416.0f;
            for (int i = 0; i < 4; i++) {
                position[i].x *= g_screenScale.x;
                position[i].y *= g_screenScale.y;
            }
            m_countdown->diffuse[3] = t;
            Color color;
            color.value = 0xffffffff;
            float scaled = t * 255.5f;
            int alpha = FloatToInt(scaled);
            color.a = 255 - (BYTE)alpha;
            g_renderDevice->SetMaterial(m_countdown);
            g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
        }
    }
}

// Module end (0x4952b0-0x4952db): the guard-bit initialiser of the header
// statics and its atexit registration; the compiler emits both for every file
// that includes the STL headers.

// FUNCTION: RALLYTROPHY 0x4952b0
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x4952d0
// SYMBOL: _$E23

// Empty or one-line members the linker folded with an identical function of another class.
void DebugOverlay::EmptyStub() {}
