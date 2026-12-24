// Race session (in-race game loop object, 0x491fb0-0x4952af): the small
// functions. Types are in include/unk_481390.h.
#include "nullstr.h"
#include "stage.h"               // 2026-12-16 (iteration 247): the one Stage (was the compact view of unk_481390.h)
#include <string>
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "model_triangle_cache.h"
#include "unk_450ee0.h"
#include "unk_44ea60.h"
#include "unk_44d260.h"                 // 2026-12-15 (iteration 239): SaveGame (SaveStats)
#include "unk_404100.h"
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
#include "debug_log.h"
#include "unk_4563e0.h"                 // CameraTable::presets
#include "config_type.h"
#include "game_options.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

ConfigKey g_videoKeys[1] = {   // 0x4ffab0
    { "VideoOutFps", CONFIG_INT },
};
void LoadCameraPresets();                   // loads the camera presets (data/settings/camera.txt, src/unk_4563e0.cpp)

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

// 2026-12-22 (iteration 314): definitions put in address order (Run, RunAttract, RaceLoop, RecordStageProgress,
// HandleCameraKeys, UpdateViewport, PickBestPlayer, DrawCountdown), the order of the original source.

extern BYTE g_keyPressedDigits[];            // camera key states (0x57ba58-0x57ba61)
extern int g_selectedCamera;               // selected camera [0x501328]
extern BYTE g_demoMode;              // demo/attract flag [0x501470]

// A std::string whose append(s, n) the original calls out of line (0x403ba0) at every site.
// 2026-12-24 (iteration 340): Run 0x4921d0 and RunAttract 0x492e40 with std::string (ReplayName too) are 4238 / 3171 and 2890 / 2050 bytes: every
// append is expanded, so many inline sites are missing in both; not found.
class TitleString : public std::string {
public:
    TitleString() {}
    void AppendN(const char* s, size_t n);
    TitleString& operator+=(const char* s)
    {
        AppendN(s, strlen(s));
        return *this;
    }
};
#pragma auto_inline(off)
void TitleString::AppendN(const char* s, size_t n)
{
    append(s, n);
}
#pragma auto_inline(on)

// 2026-12-15 (iteration 236): CameraName is SceneName (the camera's SceneNode::name).
inline void SceneName::Assign(const char* text)
{
    unsigned int n = strlen(text);
    if (Grow(n, true)) {
        std::char_traits<char>::copy(ptr, text, n);
        Eos(n);
    }
}


// A std::string (VC6 layout) whose _Tidy, _Grow and _Eos the original calls out of line
// (0x402700, 0x402980, 0x402960) while assign/append are expanded inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class ReplayName {
public:
    ReplayName(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    ~ReplayName() { Tidy(true); }
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    void Assign(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            len = n;
            ptr[n] = 0;
        }
    }
    void Append(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            std::_Xlen();
        }
        if (n > 0) {
            unsigned int total = len + n;
            if (Grow(total, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                Eos(total);
            }
        }
    }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};

extern int g_gameOverVariant, g_finalStageOfRally, g_lastLocalPlayer;  // 0x565508 [0x5654fc, 0x565500]
extern float g_drawDistance;  // 0x5012f8
void BuildColourLuts(const Vec3* light);  // 0x4701b0 (include/unk_46fdf0.h)
// 2026-12-15 (iteration 245): ObjA and GameCacheView retired: the caches are Game::textures1 / textures2 (TextureCacheState) and Game::models
// (ModelCacheState, Reload 0x4ae1f0; DAT_0056b0c8 is the Game). Old text:
#if 0
class ObjA {
public:
    void FUN_004ae1f0(RenderDevice* device);
};
// 2026-12-15 (iteration 245): LoadTask is TextureCacheState (include/texture_cache.h, 0x20 bytes: Count 0x4af1b0, Step 0x4af1c0); in this TU
// the task locals below are TextureCacheState* (were LoadTask*). Old lines:
#if 0
struct GameCacheView {
    BYTE pad0[0x1393e4];
    LoadTask textures1;                // 0x1393e4: CarTextureCache
    BYTE data1[0x1f];
    LoadTask textures2;                // 0x139404: CarTextureCache
    BYTE data2[0x1f];
#endif
struct GameCacheView {
    BYTE pad0[0x1393e4];
    TextureCacheState textures1;       // 0x1393e4: CarTextureCache
    TextureCacheState textures2;       // 0x139404: CarTextureCache
    ObjA models;                       // 0x139424: CarModelCache
};
#endif

// FUNCTION: RALLYTROPHY 0x4921d0
// demo != 0: replays data/replay/demomode<N>.rep; else one pass per local player. Returns the last loop result.
// Exact with tagged steering: the frame follows VC6's slot weight (references / declared size, heaviest nearest esp),
// so pad, number, tasks and digits are declared at the sizes that give the original's slot order; a named local in the
// last-player branch shifts the scratch-register rotation so the Slot10 vtable load lands in eax.
// History: analysis/history/unk_491fb0.md
int RaceSession::Run(RaceMode* mode, int demo, BYTE a, BYTE b)
{
    // fakematch (resolved 2026-12-24, iteration 340): the frame has 16 bytes whose address goes to CarInput and nothing else uses; RunAttract has the same block. Previous lines: commit 2e8ec187.
    int inputArgument[4];
    int result;
    m_demo = demo;
    g_gameOverVariant = 0;
    result = 1;
    m_lastStage = a;
    m_lastRally = b;
    LoadScreen* label = new LoadScreen;
    TitleString text;
    TitleString title;
    char number[5]; // fakematch (resolved 2026-12-24, iteration 340): an ordinary buffer; RunAttract is exact with the same size
    int rally = mode->m_rally;
    title += GetText(rally + 0xb4);
    title += " - ";
    if (!g_arcadeMode) {
        title += GetText(0x1a);
        title += " ";
        int stageNumber = mode->m_stageNumber;
        _itoa(stageNumber, number, 10);
        title += number;
    } else {
        title += GetText(0x2a);
        title += " ";
        title += GetText(0x1b);
        title += " ";
        int stageNumber = mode->m_stageNumber;
        _itoa(stageNumber - g_game->trackSelect.rally[rally - 1].firstArcade, number, 10);
        title += number;
    }
    title += "\n";
    text = title;
    text += GetText(0x136);
    WrappedGlyphFont* font = g_game->text;
    label->mode = 0;
    label->font = font;
    label->SetText(text.c_str());
    label->Init(rally);
    label->offset = 0.0f;
    label->scale = 0.5f;
    label->Draw(0.0f);
    g_game->SwitchMusic(3, 0);
    ViewManager* view = new ViewManager;
    m_view = view;
    DrawContext* helper = new DrawContext;
    m_drawContext = helper;
    view->name.Assign("Car camera");
    float cameraDistance = g_drawDistance;
    view->farPlane = cameraDistance;
    view->nearPlane = 0.2f;
    view->fov = 1.3508849f;
    mode->m_camera = view;   // 2026-12-15 (iteration 236): was `(RaceCamera*)view` (m_camera is the ViewManager)
    mode->m_drawContext = (int)helper;
    DEBUG_LOG("load track");
    mode->CreateStage((int)label, g_arcadeMode);
    Stage* stage = mode->m_stage;
    m_stage = stage;
    DEBUG_LOG("setup shadows");
#if 0 // 2026-12-16 (iteration 247): the full Stage
    FUN_004701b0(&stage->unk1c4);
#endif
    BuildColourLuts(&stage->scene.ambientColor);
    DEBUG_LOG("upload textures");
    {
    TextureCacheState* tasks[8]; // fakematch (resolved 2026-12-24, iteration 340): only 3 used, but both Run and RunAttract have 32 bytes for it
#if 0 // 2026-12-16 (iteration 247): Stage::texCache (the full Stage)
    tasks[0] = (TextureCacheState*)((char*)stage + 0xd4);
#endif
    tasks[0] = &stage->texCache;
    tasks[1] = &g_game->textures1;
    tasks[2] = &g_game->textures2;
    int total = 0;
    for (int i = 0; i < 3; i++) {
        total += tasks[i]->Count();
    }
    text = title;
    text += GetText(0x138);
    label->mode = 50;
    label->SetText(text.c_str());
#if 0 // 2026-12-15 (iteration 238): LoadingLabel is LoadScreen (include/load_screen.h; y / x are scale / offset)
    label->y = label->x = 0.5f; // fakematch: this chain order is part of the frame recipe (slot weights)
#endif
    // fakematch (resolved 2026-12-24, iteration 340): two plain stores, as at the first screen. Previous lines: commit 2e8ec187.
    label->offset = 0.5f;
    label->scale = 0.5f;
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
    g_game->models.Reload(g_renderDevice); // 2026-12-15 (iteration 245): was `((GameCacheView*)DAT_0056b0c8)->models.FUN_004ae1f0(DAT_0056b0ac);`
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
        player->active = 1;
        mode->m_localPlayer = player;
        Car* car = player->car;
        m_car = car;
        g_game->SwitchMusic(1, 1);
        {
        ReplayName name;
        char digits[32]; // fakematch (resolved 2026-12-24, iteration 340): an ordinary buffer; the original's frame has 32 bytes here
        _itoa(m_demo, digits, 10);
        name.Assign("data/replay/demomode");
        name.Append(digits);
        name.Append(".rep");
        car->LoadReplay(name.c_str());
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
        FUN_00493650(1);
#endif
        RaceLoop(1);
        }
    } else {
        int step = mode->m_rally;
        if (g_arcadeMode) {
            step += 8;
        } else {
            step += 3;
        }
        if (g_gameMode >= MODE_SINGLE_STAGE) {
            int again = 1;
            do {
                if (g_gameMode != MODE_TIME_TRIAL) {
                    mode->SimulateStageTimes();
                }
                for (int i = 0; i < (int)mode->m_localPlayers.size(); i++) {
                    mode->m_localPlayers[i]->active = 0;
                    mode->m_localPlayers[i]->ResetStageTimes();
                }
                for (int idx = 0; idx < (int)mode->m_localPlayers.size();) {
                    if (idx + 1 == (int)mode->m_localPlayers.size() && g_gameMode == MODE_SINGLE_STAGE) {
                        g_lastLocalPlayer = 1;
                    } else {
                        g_lastLocalPlayer = 0;
                    }
                    Player* p = mode->m_localPlayers[idx];
                    Car* car = p->car;
                    p->active = 1;
                    mode->m_localPlayer = p;
                    m_car = car;
                    car->RepairAll();
                    mode->SaveSnapshots(0, 0);
                    g_game->SwitchMusic(step, 1);
                    DEBUG_LOG("enter loop");
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
                    int r = FUN_00493650(0);
#endif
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
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
                        r = FUN_00493650(1);
#endif
                        r = RaceLoop(1);
                        p->active = 0;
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
                mode->m_localPlayers[i]->active = 0;
                mode->m_localPlayers[i]->ResetStageTimes();
            }
            for (int idx = 0; idx < (int)mode->m_localPlayers.size();) {
                if (idx + 1 == (int)mode->m_localPlayers.size()) {
                    int value = mode->m_finalStage; // fakematch: named local shifts VC6's scratch-register rotation so the later Slot10 vtable load lands in eax
                    g_finalStageOfRally = value;
                    g_lastLocalPlayer = 1;
                } else {
                    g_finalStageOfRally = 0;
                    g_lastLocalPlayer = 0;
                }
                Player* p = mode->m_localPlayers[idx];
                Car* car = p->car;
                m_car = car;
                p->active = 1;
                mode->m_localPlayer = p;
                mode->SaveSnapshots(0, 0);
                g_game->SwitchMusic(step, 1);
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
                int r = FUN_00493650(0);
#endif
                int r = RaceLoop(0);
                mode->SendState(3);
                if (r > 0) {
                    mode->SaveSnapshots(1, 0);
                    if (g_relayRace) {
                        g_game->replayStore->SaveChamp();
                        g_game->save->SaveStats(); // 2026-12-15 (iteration 239): SaveGame::SaveStats (was through the SlotStore view)
                    }
                    mode->SubmitRecords(0);
                    mode->SubmitRally();
                    m_car->EmptyStub();
                    mode->RestoreSnapshots(0, 0);
                    g_game->SwitchMusic(1, 1);
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
                    result = FUN_00493650(1);
#endif
                    result = RaceLoop(1);
                    p->active = 0;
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
    g_game->StopMusic();   // 2026-12-15 (iteration 241): was FUN_00432b00 (GameView)
    if (g_soundSystem) {
        for (int i = 0x20; i < 0x44; i++) {
            g_soundSystem->ReleaseSpeech(i);
        }
    }
    {
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Clear(RectArg(0.0f, 0.0f, 0.0f, 0.0f));`: commit f85f30c).
        g_renderDevice->SetClearColor(RectArg(0.0f, 0.0f, 0.0f, 0.0f));
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot24(1);`: commit f85f30c).
        g_renderDevice->Clear(1);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Present();`: commit f85f30c).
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
// The 'rect' is the renderer's Clear(colour) argument: four floats (ShadowColor); zero stores are float immediates.
// Named locals stageNumber/font pick registers; CameraName::Assign uses std::char_traits<char>::copy.
// History: analysis/history/unk_491fb0.md
int RaceSession::RunAttract(RaceMode* mode)
{
    // fakematch (resolved 2026-12-24, iteration 340): the filler and the function-scope block are gone: the same 16-byte argument and tasks[8] as in Run. Previous lines: commit 2e8ec187.
    int inputArgument[4];
    g_demoMode = 1;
    m_demo = 0;
    g_gameOverVariant = 0;
    m_lastStage = 0;
    m_lastRally = 0;
    LoadScreen* label = new LoadScreen;
    TitleString text;
    TitleString title;
    char number[5];
    int rally = mode->m_rally;
    title += GetText(rally + 0xb4);
    title += " - ";
    if (!g_arcadeMode) {
        title += GetText(0x1a);
        title += " ";
        int stageNumber = mode->m_stageNumber;
        _itoa(stageNumber, number, 10);
        title += number;
    } else {
        title += GetText(0x2a);
        title += " ";
        title += GetText(0x1b);
        title += " ";
        int stageNumber = mode->m_stageNumber;
        _itoa(stageNumber - g_game->trackSelect.rally[rally - 1].firstArcade, number, 10);
        title += number;
    }
    title += "\n";
    text = title;
    text += GetText(0x136);
    WrappedGlyphFont* font = g_game->text;
    label->mode = 0;
    label->font = font;
    label->SetText(text.c_str());
    label->Init(rally);
    label->offset = 0.0f;
    label->scale = 0.5f;
    label->Draw(0.0f);
    g_game->SwitchMusic(3, 0);
    ViewManager* view = new ViewManager;
    m_view = view;
    DrawContext* helper = new DrawContext;
    m_drawContext = helper;
    view->name.Assign("Car camera");
    view->nearPlane = 0.2f;
    float cameraDistance = g_drawDistance;
    view->farPlane = cameraDistance;
    view->fov = 1.3508849f;
    mode->m_camera = view;   // 2026-12-15 (iteration 236): was `(RaceCamera*)view` (m_camera is the ViewManager)
    mode->m_drawContext = (int)helper;
    mode->CreateStage((int)label, g_arcadeMode);
    Stage* stage = mode->m_stage;
    m_stage = stage;
#if 0 // 2026-12-16 (iteration 247): the full Stage
    FUN_004701b0(&stage->unk1c4);
#endif
    BuildColourLuts(&stage->scene.ambientColor);
    {
    TextureCacheState* tasks[8];
#if 0 // 2026-12-16 (iteration 247): Stage::texCache (the full Stage)
    tasks[0] = (TextureCacheState*)((char*)stage + 0xd4);
#endif
    tasks[0] = &stage->texCache;
    tasks[1] = &g_game->textures1;
    tasks[2] = &g_game->textures2;
    int total = 0;
    for (int i = 0; i < 3; i++) {
        total += tasks[i]->Count();
    }
    text = title;
    static_cast<std::string&>(text) += GetText(0x138);
    label->mode = 50;
    label->SetText(text.c_str());
    label->scale = label->offset = 0.5f;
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
    g_game->models.Reload(g_renderDevice); // 2026-12-15 (iteration 245): was `((GameCacheView*)DAT_0056b0c8)->models.FUN_004ae1f0(DAT_0056b0ac);`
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
    int step = mode->m_rally + 8;
    if (!g_arcadeMode) {
        step = mode->m_rally + 3;
    }
    Player* player = mode->m_localPlayers[0];
    player->active = 1;
    mode->m_localPlayer = player;
    Car* car = player->car;
    m_car = car;
    g_lastLocalPlayer = 0;
    mode->SaveSnapshots(0, 0);
    g_game->SwitchMusic(step, 1);
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
    FUN_00493650(1);
#endif
    RaceLoop(1);
    g_game->StopMusic();   // 2026-12-15 (iteration 241): was FUN_00432b00 (GameView)
    if (g_soundSystem) {
        for (int i = 0x20; i < 0x44; i++) {
            g_soundSystem->ReleaseSpeech(i);
        }
    }
    {
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Clear(RectArg(0.0f, 0.0f, 0.0f, 0.0f));`: commit f85f30c).
        g_renderDevice->SetClearColor(RectArg(0.0f, 0.0f, 0.0f, 0.0f));
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot24(1);`: commit f85f30c).
        g_renderDevice->Clear(1);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Present();`: commit f85f30c).
        g_renderDevice->Present();
    }
    delete m_input;
    m_input = 0;
    mode->DeleteStage();
    m_stage = 0;
    g_keyboardInput->ClearKeys();
    delete m_view;
    delete m_drawContext;
    g_demoMode = 0;
    return 1;
}

// The 4x4 identity matrix the session passes to the car placement (0x45cc30);
// built inline, with an empty destructor (EH state 0 of the loop).
// 2026-12-24 (iteration 340): IdentityMatrix was the SceneTransform (include/scene_object.h). Previous lines: commit a8c87605.

// 2026-12-15 (iteration 236): VirtualObject was the ViewManager seen through its slot 1 (SceneNode::Slot1 of the Camera). Old text:
#if 0
// A virtual object seen only through its slot 1 (the view manager and the draw
// context have a vtable that the module-local views above hide in unk0).
struct VirtualObject {
    virtual void Slot0();
    virtual void Slot1(void* argument);
};
#endif

// The folded empty function 0x48e660 called without an object, and the empty
// debug overlay at DAT_0056aeb0.
void EmptyFunction();
// 2026-12-19 (iteration 275): DebugOverlay is the class of DAT_0056aeb0 (include/unk_402d70.h, was Zeroed403190 there). Old text:
#if 0
class DebugOverlay {
public:
    void FUN_0048e660();               // 0x48e660 (empty)
    void FUN_004031e0(WrappedGlyphFont* text, int a, int b); // 0x4031e0 (empty, ret 0xc)
};
#endif
#include "unk_402d70.h"
extern DebugOverlay g_debugOverlay;  // 0x56aeb0

// Sets the viewport clear/fog colour from a view (inlined at both draw passes).
// 2026-12-19 (iteration 275): on the RenderDevice (slot 51 = the view's SetClear). Old text:
#if 0
inline void SetViewColor(RaceDeviceSlots* device, float z, float x, float y)
{
    device->SetClear(z, 1.0f, x, y, 1);
}
#endif
inline void SetViewColor(RenderDevice* device, float z, float x, float y)
{
    device->SetPerspective(z, 1.0f, x, y, 1);
}

#if 0 // 2026-12-19 (iteration 276): no user left (every DEVICE call goes through the RenderDevice DAT_0056b0ac). Old line:
#define DEVICE ((RaceDeviceSlots*)DAT_0056b0ac)
#endif

// 2026-12-23 (iteration 320): accessors of RaceMode and Player as RaceLoop reads them. In the original each of these values has a register
// web of its own (it does not take a turn of the eax / ecx / edx rotor), which is what an inlined accessor leaves behind and a plain
// member read does not. Used for every read of the member through m_mode / local in RaceLoop. Header wish: members of RaceMode / Player.
// fakematch: 2026-12-23 (iteration 320) IsFrozen, CarOf, GearMode and HasFinished have one use each; free functions only until the classes have them.
inline int RaceTime(RaceMode* mode) { return mode->m_time; }
inline int IsFrozen(RaceMode* mode) { return mode->frozen; }
inline Player* LocalPlayer(RaceMode* mode) { return mode->m_localPlayer; }
inline int IsRunEnded(RaceMode* mode) { return mode->m_runEnded; }       // set when the car is out or the player was too far behind
inline void EndRun(RaceMode* mode) { mode->m_runEnded = 1; }
inline Car* CarOf(Player* player) { return player->car; }
inline int GearMode(Player* player) { return player->automaticGears; }       // goes to CarInput::unk0, which gates the gear-shift path
inline int HasFinished(Player* player) { return player->finished; }    // starts the stage's end (record, end speech, timer)

// A float triple as the vector it is: ambient colour and fog range are copied with Vec3::operator=.
// fakematch: 2026-12-23 (iteration 320) the cast stays only until DrawContext 0x178 / 0x188 and StageScene::fog / ambientColor are Vec3 in
// the headers (the float-row AsVec3 of src/unk_464ab0.cpp was retired in iteration 282 the same way, by typing the rows).
static inline Vec3& AsVec3(float* row) { return *(Vec3*)row; }
// fakematch: 2026-12-23 (iteration 320) one use: the colour's class assignment (the original's schedule has the alias edges of an operator=
// through a reference). Header wish: DrawContext 0x174 and StageScene::fogColor as one colour class with a user-written operator=.
inline int& SetFogColor(int& to, const SceneDt4& from) { to = from.v; return to; }

// FUNCTION: RALLYTROPHY 0x493650
// 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call) (previous line `int RaceSession::FUN_00493650(int demo)`: commit bf7c959).
// Evidence: Run 0x4921d0 calls it for the drive and for the replay after it (its first branch logs "enter loop" before both calls)
// and for the demo-mode replay, RunAttract 0x492e40 for the attract replay; it is the race's frame loop: PumpMessages until quit or phase 2, 4 ms steps (16 ms at the replay's quarter speed, x4 at its fast
// forward) of RaceMode::Update, the camera / draw passes, the per-state menus (7 waiting, 2 replay bar, 1 in-game menu,
// 9 pause, 3-6 results, 8 awards, 10 too far behind, 11 name entry) and the F12 screenshot; it returns the menus' result (1 go on,
// -1 / -2 restart / leave). demo = 1 plays the car's recorded replay instead of driving.
// 2026-12-23 (iteration 320): EXACT (3512 -> 0, 5668 -> 5672 bytes). Previous lines: commit ec81b350. What did it:
// - Scratch rotor: the time test, the `frozen` argument, SetRetired's arguments, `local->car` and the `unk54 = 1` store used one rotor turn
//   that the original does not; read through accessors they become webs (raw 156 -> 21 lines, jump targets masked). LocalPlayer() at
//   SetRetired is also the original's `mov ecx,eax` (2 of the 4 missing bytes).
// - m_unk34->unk0 is stored before phase / accum / timer, its value read through an accessor: demo is loaded and the zero is in eax.
// - Light and fog block: the registers follow the rotor in source order, so the order is x, y, z, colour, near, far, density; the store
//   order needs the alias edges of three class assignments.
// - The `this` reload in the latch (original: once, before the loop test): back edge and exit edge must both start with it, and reloads on
//   an edge go in ascending web number. unk54 read through the accessor gives that order.
// History: analysis/history/unk_491fb0.md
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
    world.m[1] = world.m[2] = world.m[3] = 0.0f;
    world.m[4] = world.m[6] = world.m[7] = 0.0f;
    world.m[8] = world.m[9] = world.m[11] = 0.0f;
    world.m[12] = world.m[13] = world.m[14] = 0.0f;
    world.m[0] = world.m[5] = world.m[10] = world.m[15] = 1.0f;
    car->EmptyStub();
#if 0 // 2026-12-19 (iteration 273): world is the IdentityMatrix already (identity cast dropped). Old line:
    car->PlaceAt(Vec3(0.0f, 5.0f, 3.0f), (struct IdentityMatrix*)&world);
#endif
    car->PlaceAt(Vec3(0.0f, 5.0f, 3.0f), world);

    m_paused = 0;
    m_followed = 0;
    m_raceOver = 0;
    int view;
    if (demo) {
        view = -1;
    } else {
        view = g_cameraViews[g_selectedCamera];
    }
    UpdateViewport(1);
    m_view->SelectView(view);
    m_view->PlaceCamera();
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(1, 2);`: commit 495f1c4).
    g_renderDevice->SetRenderState(1, 2);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `SetViewColor(DEVICE, m_view->fov, m_view->nearPlane, m_view->farPlane);`: commit 495f1c4).
    SetViewColor(g_renderDevice, m_view->fov, m_view->nearPlane, m_view->farPlane);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot41(5, 0.04f, 0.49f);`: commit 495f1c4).
    g_renderDevice->SetAlphaTest(5, 0.04f, 0.49f);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(5, 1);`: commit 495f1c4).
    g_renderDevice->SetRenderState(5, 1);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot42(4);`: commit 495f1c4).
    g_renderDevice->SetDepthFunc(4);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot23(1.0f);`: commit 495f1c4).
    g_renderDevice->SetClearDepth(1.0f);

    int ringIndex = 0;
    float ring[8];
    memset(ring, 0, sizeof(ring));
    g_keyboardInput->ClearKeys();
    Player* local = LocalPlayer(m_mode);
    m_input->automaticGears = GearMode(local);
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
        g_replaySpeed = 1;
        m_mode->m_replayCommand = -1;
    } else {
        state = 7;
        first = 1;
        m_paused = 0;
        startPending = 1;
        g_replaySpeed = 0;
    }
    Timer clock;
    clock.Reset();
    if (g_networkGame && !g_demoMode) {
        m_paused = 0;
    }
    m_mode->StartSounds();
    m_stage->PlayAll();
    int speech = 0;
    quit = 0;
    m_mode->PlaceAtStart(demo);
    m_view->SelectView(view);
    m_input->ClearOneShots();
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
            g_game->Update();      // 2026-12-15 (iteration 241): was FUN_00432c00 (GameView)
            if (!g_renderDevice->m_active) {
                m_paused = 1;
                g_soundSystem->SetVolume(0);
                m_input->StopEffects();
                g_soundSystem->Update();
                if (state == 0) {
                    state = 1;
                    first = 1;
                }
                if (!g_networkGame || g_demoMode) {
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
                    g_replaySpeed = 1;
                    break;
                case 2:
                    g_replaySpeed = 2;
                    break;
                case 3:
                    g_replaySpeed = 3;
                    break;
                case 4:
                    g_replaySpeed = 4;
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
            DWORD chunk = g_replaySpeed == 3 ? 16 : 4;
            DWORD total = accum + elapsed;
            if (total < chunk) {
                accum = total;
                continue;
            }
            accum = total % chunk;
            total -= accum;
            int dt = total;
            if (g_replaySpeed == 3) {
                total >>= 2;
                dt = total;
            } else if (g_replaySpeed == 4) {
                total <<= 2;
                dt = total;
            }
            g_raceLoopTime += dt;
            float dtSec = (float)total * 0.001f;
            m_stage->UpdateAmbient(dt);
            if (demo) {
                if (RaceTime(m_mode) + dt >= m_car->recorder.lastTime) {
                    if (m_demo) {
                        phase = 2;
                    } else {
                        m_mode->RestoreSnapshots(0, 0);
                        m_mode->Reset(demo);
                        m_view->PlaceCamera();
                    }
                }
            }
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(0xd, 0);`: commit 495f1c4).
            g_renderDevice->SetRenderState(0xd, 0);
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot24(2);`: commit 495f1c4).
            g_renderDevice->Clear(2);
            if (state != 0xb) {
                HandleCameraKeys(m_view, demo);
            }
            if (!demo) {
                CarInput* input = m_input;
                if (input->cameraButton && !g_cameraKeyLocked) {
                    if (++g_selectedCamera > 5) {
                        g_selectedCamera = 0;
                    }
                    m_view->SelectView(g_cameraViews[g_selectedCamera]);
                }
                if (input->resetButton && m_mode->running && RaceTime(m_mode) >= 1000) {
                    CarBody* body = car->body;
                    if (body->vel.x * body->vel.x + body->vel.y * body->vel.y + body->vel.z * body->vel.z <= 1.0f) {
                        m_mode->RespawnPlayer(local);
                    }
                }
            }
            ring[ringIndex++] = (float)elapsed * 0.001f;
            ringIndex %= 8;
            if (!m_paused) {
                CarInput* input = m_input;
                input->ClearOneShots();
                if (!demo) {
                    RaceMode* mode = m_mode;
                    m_input->Update(car, dt, IsFrozen(mode));
                    if (IsRunEnded(mode)) {
                        car->throttle = 0;
                    }
                } else {
                    input->UpdateDemo();
                }
            }
            if (!m_paused || g_networkGame) {
                if (g_replaySpeed != 2) {
                    m_mode->Update(dt);
                }
            }
            ViewManager* v = m_view;
            v->UpdateWorldTransforms(0);   // 2026-12-15 (iteration 236): was `((VirtualObject*)v)->Slot1(0);` (SceneNode slot 1 of the camera)
            v->UpdateBasis();
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `SetViewColor(DEVICE, v->fov, v->nearPlane, v->farPlane);`: commit 495f1c4).
            SetViewColor(g_renderDevice, v->fov, v->nearPlane, v->farPlane);
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetMatrix(v->world.m, 1);`: commit 495f1c4).
            g_renderDevice->SetCameraMatrix(v->world.m, 1);
            DrawContext* ctx = m_drawContext;
            ctx->ClearViews();
            EmptyFunction();
            Stage* stage = m_stage;
            g_drawContext = ctx;
            stage->CollectVisible(v, ctx);
            // 2026-12-16 (iteration 247): the light and fog settings are the full Stage's scene members; old lines:
#if 0
            ctx->unk188 = stage->unk1c4;
            ctx->unk190 = stage->unk1cc;
            ctx->unk18c = stage->unk1c8;
            ctx->unk174 = stage->unk1a8;
            ctx->unk17c = stage->unk1b0;
            ctx->unk178 = stage->unk1ac;
            ctx->unk180 = stage->unk1b4;
            ctx->unk184 = DAT_00501434 ? stage->unk1a4 : 0;
#endif
            // 2026-12-23 (iteration 320): whole assignments (previous lines, member by member: commit ec81b350)
            AsVec3(&ctx->ambientR) = AsVec3(&stage->scene.ambientColor.x);
            SetFogColor(ctx->fogColor, stage->scene.fogColor);
            AsVec3(&ctx->fogNear) = AsVec3(&stage->scene.fog.x);
            ctx->fogMode = g_fogEnabled ? stage->scene.fogMode : 0;
            // 2026-12-18 (iteration 266): the scene roots (was `ctx->views.Add(v)`)
            ctx->roots.Add(v);
            RaceMode* mode = m_mode;
            // 2026-12-18 (iteration 267): the context is passed as the DrawContext (was `(int)ctx`). Old line:
#if 0
            mode->DrawSetup((int)ctx, v);   // 2026-12-15 (iteration 236): was `(ViewPoint*)v` (the ViewManager is a Camera)
#endif
            mode->DrawSetup(ctx, v);
            ctx->UpdateWorldTransforms(v);
            // 2026-12-19 (iteration 276): the RenderDevice (previous line `ctx->FUN_004b7c80(DEVICE, v);`: commit bed2c18).
            ctx->CullViews(g_renderDevice, v);
            car->SetupMirrorCamera(v);
            // 2026-12-18 (iteration 267): the context and the camera are passed typed. Old line:
#if 0
            mode->DrawCars((int)ctx, (int)v, dt);
#endif
            mode->DrawCars(ctx, v, dt);
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `if (DEVICE->BeginScene()) {`: commit 495f1c4).
            if (g_renderDevice->BeginScene()) {
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetMatrix(v->world.m, 1);`: commit 495f1c4).
                g_renderDevice->SetCameraMatrix(v->world.m, 1);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `SetViewColor(DEVICE, v->fov, v->nearPlane, v->farPlane);`: commit 495f1c4).
                SetViewColor(g_renderDevice, v->fov, v->nearPlane, v->farPlane);
                // 2026-12-19 (iteration 276): the RenderDevice (previous line `m_stage->RenderSky(DEVICE, v);`: commit bed2c18).
                m_stage->RenderSky(g_renderDevice, v);
                mode->UpdateSounds(dt);
                // 2026-12-18 (iteration 265): the view is passed as the Camera (was `(int)v`). Old line:
#if 0
                mode->DrawShadows((int)ctx, (int)v);
#endif
                // 2026-12-18 (iteration 266): the context is passed as the DrawContext (was `(int)ctx`). Old line:
#if 0
                mode->DrawShadows((int)ctx, v);
#endif
                mode->DrawShadows(ctx, v);
                // 2026-12-19 (iteration 276): the RenderDevice (previous line `ctx->FUN_004b8160(DEVICE, v);`: commit bed2c18).
                ctx->DrawViews(g_renderDevice, v);
                // 2026-12-18 (iteration 267): the context and the camera are passed typed. Old line:
#if 0
                mode->DrawLights((int)ctx, (int)v);
#endif
                mode->DrawLights(ctx, v);
                mode->DrawNameTags(v);   // 2026-12-15 (iteration 236): was `(Camera*)v`
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot44(1);`: commit 495f1c4).
                g_renderDevice->ResetWorldMatrix(1);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot32(3);`: commit 495f1c4).
                g_renderDevice->Flush(3);
                // 2026-12-19 (iteration 276): the RenderDevice (previous line `m_stage->UpdateWeather(DEVICE, v, ctx, dtSec);`: commit bed2c18).
                m_stage->UpdateWeather(g_renderDevice, v, ctx, dtSec);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(5, 1);`: commit 495f1c4).
                g_renderDevice->SetRenderState(5, 1);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot42(4);`: commit 495f1c4).
                g_renderDevice->SetDepthFunc(4);
                // 2026-12-19 (iteration 276): the RenderDevice (previous line `ctx->FUN_004b82f0(DEVICE, v);`: commit bed2c18).
                ctx->BeginQueue(g_renderDevice, v);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot32(3);`: commit 495f1c4).
                g_renderDevice->Flush(3);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(5, 0);`: commit 495f1c4).
                g_renderDevice->SetRenderState(5, 0);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot42(8);`: commit 495f1c4).
                g_renderDevice->SetDepthFunc(8);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(0xd, 0);`: commit 495f1c4).
                g_renderDevice->SetRenderState(0xd, 0);
                // 2026-12-19 (iteration 276): the RenderDevice (previous line `m_stage->UpdateSky(DEVICE, v, ctx, dtSec);`: commit bed2c18).
                m_stage->UpdateSky(g_renderDevice, v, ctx, dtSec);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot32(3);`: commit 495f1c4).
                g_renderDevice->Flush(3);
                if (!demo && !m_raceOver) {
                    car->DrawMirror(dtSec);
                    car->DrawGauges();
                    car->FlushMessageQueue();
                    if (car->ringMonotonic) {
                        mode->DrawWrongWay();
                    }
                    mode->DrawCarMessage();
                }
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot32(3);`: commit 495f1c4).
                g_renderDevice->Flush(3);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot38(0);`: commit 495f1c4).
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
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot4();`: commit 495f1c4).
                g_renderDevice->vf04();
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
                            if (g_demoMode) {
                                m_input->ClearOneShots();
                                m_paused = 0;
                                state = 0;
                                quit = 1;
                                result = 1;
                                break;
                            }
                            state = 9;
                            if (!g_networkGame && !g_gameMode && g_lastLocalPlayer && g_finalStageOfRally) {
                                first = 0;
                                awards = 0;
                                int bestPlace = 1000;
                                int bestRank = 1000;
                                if (g_arcadeMode) {
                                    Player* p = m->m_localPlayers[0];
                                    if (p->place < bestPlace) {
                                        bestPlace = p->place;
                                    }
                                    if (p->rank < bestRank) {
                                        bestRank = p->rank;
                                    }
                                    if (bestPlace > 3 && g_qualifyRequired) {
                                        g_gameOverVariant = 1;
                                        state = 10;
                                        awards = 0;
                                    } else {
                                        if (m_lastRally) {
                                            first = g_game->UnlockCarsForRank(bestRank, p);
                                            if (bestRank == 1) {
                                                awards = 1;
                                            } else {
                                                switch (g_difficulty) {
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
                                            switch (g_difficulty) {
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
                                    if (bestPlace > 6 && g_qualifyRequired) {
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
                            if (!g_demoMode) {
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
                            if (g_gameMode == MODE_TIME_TRIAL) {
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
                            EndRun(m);
                        } else {
                            first = 0;
                        }
                        break;
                    }
                    }
                }
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->EndScene();`: commit 495f1c4).
                g_renderDevice->EndScene();
                if (g_keyPressed[VK_F12]) {
                    // 2026-12-15 (iteration 245): SessionObject is VidImage (frame, image and the new were SessionObject).
                    // 2026-12-19 (iteration 275): the RenderDevice (previous line `VidImage* frame = DEVICE->GrabFrame();`: commit 495f1c4).
                    VidImage* frame = g_renderDevice->GrabFrame();
                    if (frame) {
                        char name[0x100];
                        sprintf(name, "ScreenShots/rally_%i.tga", g_nextScreenshot);
                        VidImage* image = new VidImage(frame, 0);
                        if (image->Save(name)) {
                            g_nextScreenshot++;
                        }
                        delete image;
                        // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->ReleaseFrame();`: commit 495f1c4).
                        g_renderDevice->ReleaseFrame();
                    }
                }
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Present();`: commit 495f1c4).
                g_renderDevice->Present();
            }
            if (g_soundSystem) {
                soundTimer -= dt;
                if (soundTimer <= 0) {
                    soundTimer = 64 - (-soundTimer) % 64;
                    ViewManager* listener = m_view;
                    g_soundSystem->SetListener(*(Matrix*)listener->world.m);
                    g_soundSystem->SetListenerPosition(*(Vector3*)&listener->position);
                    g_soundSystem->Update();
                }
            }
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            if (!demo) {
                if (phase == 0) {
                    if (HasFinished(local)) {
                        timer = 0xdac;
                        RecordStageProgress();
                        m_mode->FinishRace();
                        int speechId;
                        int splitTime = local->splitTimes[10];
                        phase = 1;
#if 0 // 2026-12-16 (iteration 247): the full Stage's thresholds member is vec24d8
                        float* limits = m_stage->unk24d8;
#endif
                        Vec3* limits = &m_stage->vec24d8;   // 2026-12-23 (iteration 323): was StVec3*
                        if ((rand() & 0xff) < 0x5c) {
                            speechId = 0x21;
                        } else {
                            if (splitTime < FloatToInt(limits->x * 1000.0f)) {
                                speechId = rand() % 3 + 0x2c;
                            } else {
                                if (splitTime < FloatToInt(limits->y * 1000.0f)) {
                                    speechId = rand() % 6 + 0x26;
                                } else {
                                    speechId = rand() % 4 + 0x22;
                                }
                            }
                        }
                        if (g_speechEnabled) {
                            g_soundSystem->QueueSpeech(speechId, 1, 0);
                        }
                    }
                    if (CarOf(local)->finished) {
                        timer = 0x1388;
                        phase = 1;
                        EndRun(m_mode);
                    }
                } else if (phase == 1) {
                    timer -= dt;
                    if (timer < 0) {
                        if (!m_raceOver) {
                            RaceMode* m = m_mode;
                            m->SendState(3);
                            m_raceOver = 1;
                            if (IsRunEnded(m)) {
                                state = 10;
                                g_gameOverVariant = 0;
                            } else {
                                m->SubmitRecords(1);
                                state = (g_arcadeMode != 0) + 3;
                            }
                            first = 1;
                            if (!m->HasAllResults()) {
                                PickBestPlayer();
                                m_view->SelectView(-1);
                                m_view->PlaceCamera();
                            }
                        } else if (g_networkGame) {
                            LocalPlayer(m_mode)->SetRetired(1, RaceTime(m_mode));
                        }
                        RaceMode* m = m_mode;
                        timer = -1;
                        if (m->HasAllResults() || IsRunEnded(m)) {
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
    return result;
}

// 2026-12-15 (iteration 206): StageProgress and GameProgressView are gone (StageRecord / StageRecordGameView, include/stage_record.h). Old text:
// struct StageProgress {                 // DAT_0056b0c8 + 0x3680, 0x5e8 bytes each
//     int best;
//     BYTE unk4[0x5e8 - 4];
// };
// 
// 2026-12-15 (iteration 205): file-local view of the two GameView regions that are BYTE padding in the header
// (GameView::unk2dd4 holds the StageProgress records at 0x3680; textures1/textures2/models are BYTE arrays).
// struct GameProgressView {
//     BYTE pad0[0x3680];
//     StageProgress stages[1];           // 0x3680
// };

// FUNCTION: RALLYTROPHY 0x494c80
void RaceSession::RecordStageProgress()
{
    if (!g_networkGame) {
        int stage = m_mode->m_rally;
        int progress = m_mode->m_stageNumber;
        if (g_arcadeMode) {
            if (stage > g_unlockState[1]) {
                g_unlockState[1] = stage;
            }
            int delta = progress - g_game->trackSelect.rally[stage - 1].firstArcade;
            if (delta > g_unlockState[stage + 6]) {
                g_unlockState[stage + 6] = delta;
            }
        } else {
            if (stage > g_unlockState[0]) {
                g_unlockState[0] = stage;
            }
            if (progress > g_unlockState[stage + 1]) {
                g_unlockState[stage + 1] = progress;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x494d00
void RaceSession::HandleCameraKeys(ViewManager* view, int flag)
{
    int allowed = (!flag && !m_raceOver) ? 0 : 1;
    if (g_keyPressedDigits[1]) {
        int select = 8;
        if (!view->localPlayer) {
            select = 7;
        }
        m_view->SelectView(select);
        g_selectedCamera = 0;
    } else if (g_keyPressedDigits[2]) {
        m_view->SelectView(6);
        g_selectedCamera = 1;
    } else if (g_keyPressedDigits[3]) {
        m_view->SelectView(7);
        g_selectedCamera = 2;
    } else if (g_keyPressedDigits[4]) {
        m_view->SelectView(0);
        g_selectedCamera = 3;
    } else if (g_keyPressedDigits[5]) {
        m_view->SelectView(1);
        g_selectedCamera = 4;
    } else if (g_keyPressedDigits[6]) {
        m_view->SelectView(2);
        g_selectedCamera = 5;
    } else if (g_keyPressedDigits[7] && allowed) {
        m_view->SelectView(3);
    } else if (g_keyPressedDigits[8] && allowed) {
        m_view->SelectView(4);
    } else if (g_keyPressedDigits[9] && allowed) {
        m_view->SelectView(5);
    } else if (g_keyPressedDigits[0] && allowed) {
        m_view->SelectView(-1);
    }
    if (m_raceOver || (flag && (g_networkGame || g_arcadeMode)) || g_demoMode) {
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
            float t = fraction * 0.001f;
            float g = t * 320.0f;
            float h = t * 320.0f;
            position[0].x = position[3].x = 480.0f - g;
            position[0].y = position[1].y = 352.0f - h;
            position[1].x = position[2].x = g + 544.0f;
            position[2].y = position[3].y = h + 416.0f;
            for (int i = 0; i < 4; i++) {
                position[i].x *= g_screenScaleX;
                position[i].y *= g_screenScaleY;
            }
            m_countdown->diffuse[3] = t;
            Color color;
            color.value = 0xffffffff;
            float scaled = t * 255.5f;
            int alpha = FloatToInt(scaled);
            color.a = 255 - (BYTE)alpha;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(m_countdown);`: commit f85f30c).
            g_renderDevice->SetMaterial(m_countdown);
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
            g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
        }
    }
}

// Module end (0x4952b0-0x4952db): the guard-bit initialiser of the header
// statics and its atexit registration; the compiler emits both for every file
// that includes the STL headers.

// FUNCTION: RALLYTROPHY 0x4952b0
// SYMBOL: _$E24
typedef void Generated_4952b0();

// FUNCTION: RALLYTROPHY 0x4952d0
// SYMBOL: _$E23
typedef void Generated_4952d0();

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
void DebugOverlay::EmptyStub() {}
