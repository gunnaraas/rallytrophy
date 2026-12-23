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
#include "stage_record.h"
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
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

extern ConfigKey DAT_004ffab0[];       // data/settings/video.ini keys
void LoadCameraPresets();                   // loads the camera presets (data/settings/camera.txt, src/unk_4563e0.cpp)
extern float DAT_00508d94, DAT_00508d98, DAT_00508d9c;
extern float DAT_00508db4, DAT_00508db8, DAT_00508dbc;

// FUNCTION: RALLYTROPHY 0x491fb0
RaceSession::RaceSession()
{
    m_unk34 = 0;
    LoadCameraPresets();
    m_countdown = 0;
    m_fps = 25;
    m_unk2c = 1;
    m_unk28 = 0;
    m_unk20 = 0;
    m_followed = 0;
    Config config;
    config.Define(DAT_004ffab0, 1);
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
        m_countdown->texture->Upload(DAT_0056b0ac);
        m_countdown->unk9c = 2;
        m_countdown->unk98 = 15;
        m_countdown->unk18 = 5;
        m_countdown->unk1c = 6;
        m_countdown->unk60[0] = 1.0f;
        m_countdown->unk60[1] = 1.0f;
        m_countdown->unk60[2] = 1.0f;
        m_countdown->unk60[3] = 1.0f;
        m_countdown->unk20 = 2;
        m_countdown->unk40[0] = 1.0f;
        m_countdown->unk40[1] = 1.0f;
        m_countdown->unk40[2] = 1.0f;
        m_countdown->unk40[3] = 1.0f;
        m_countdown->unk24 = 4;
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

extern BYTE DAT_0057ba58[];            // camera key states (0x57ba58-0x57ba61)
extern int DAT_00501328;               // selected camera
extern BYTE DAT_00501470;              // demo/attract flag

// A std::string whose append(s, n) the original calls out of line (0x403ba0) at every site.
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

extern int DAT_00565508, DAT_005654fc, DAT_00565500;
extern float DAT_005012f8;
void FUN_004701b0(void* a);            // cdecl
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
    int pad[4]; // fakematch: 16-byte frame block for the unused CarInput argument; with the sizes below it gives the original slot order
    int result;
    m_unk30 = demo;
    DAT_00565508 = 0;
    result = 1;
    m_unk19 = a;
    m_unk1a = b;
    LoadScreen* label = new LoadScreen;
    TitleString text;
    TitleString title;
    char number[5]; // fakematch: declared size sets the slot weight (refs / size), which orders the frame like the original
    int rally = mode->unk28;
    title += GetText(rally + 0xb4);
    title += " - ";
    if (!DAT_00501458) {
        title += GetText(0x1a);
        title += " ";
        int stageNumber = mode->unk2c;
        _itoa(stageNumber, number, 10);
        title += number;
    } else {
        title += GetText(0x2a);
        title += " ";
        title += GetText(0x1b);
        title += " ";
        int stageNumber = mode->unk2c;
        _itoa(stageNumber - ((StageRecordGameView*)DAT_0056b0c8)->records[rally].best, number, 10);
        title += number;
    }
    title += "\n";
    text = title;
    text += GetText(0x136);
    WrappedGlyphFont* font = DAT_0056b0c8->text;
    label->mode = 0;
    label->font = font;
    label->SetText(text.c_str());
    label->Init(rally);
    label->offset = 0.0f;
    label->scale = 0.5f;
    label->Draw(0.0f);
    DAT_0056b0c8->SwitchMusic(3, 0);
    ViewManager* view = new ViewManager;
    m_view = view;
    DrawContext* helper = new DrawContext;
    m_unk0c = helper;
    view->name.Assign("Car camera");
    float cameraDistance = DAT_005012f8;
    view->farPlane = cameraDistance;
    view->nearPlane = 0.2f;
    view->fov = 1.3508849f;
    mode->m_camera = view;   // 2026-12-15 (iteration 236): was `(RaceCamera*)view` (m_camera is the ViewManager)
    mode->unk38 = (int)helper;
    DEBUG_LOG("load track");
    mode->CreateStage((int)label, DAT_00501458);
    Stage* stage = mode->m_stage;
    m_stage = stage;
    DEBUG_LOG("setup shadows");
#if 0 // 2026-12-16 (iteration 247): the full Stage
    FUN_004701b0(&stage->unk1c4);
#endif
    FUN_004701b0(&stage->scene.ambientColor);
    DEBUG_LOG("upload textures");
    {
    TextureCacheState* tasks[8]; // fakematch: only 3 used; the original's shared tasks/name slot is 32 bytes
#if 0 // 2026-12-16 (iteration 247): Stage::texCache (the full Stage)
    tasks[0] = (TextureCacheState*)((char*)stage + 0xd4);
#endif
    tasks[0] = &stage->texCache;
    tasks[1] = &DAT_0056b0c8->textures1;
    tasks[2] = &DAT_0056b0c8->textures2;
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
    label->scale = label->offset = 0.5f; // fakematch: this chain order is part of the frame recipe (slot weights)
    int done = 1;
    for (int t = 0; t < 3; t++) {
        TextureCacheState* task = tasks[t];
        for (int i = 0; i < task->Count(); i++) {
            float all = (float)total;
            task->Step(DAT_0056b0ac);
            label->Draw((float)done / all);
            done++;
        }
    }
    }
    delete label;
    CreateCountdown();
    mode->ReloadModels((int)DAT_0056b0ac);
    DAT_0056b0c8->models.Reload(DAT_0056b0ac); // 2026-12-15 (iteration 245): was `((GameCacheView*)DAT_0056b0c8)->models.FUN_004ae1f0(DAT_0056b0ac);`
    if (DAT_0056b0b0) {
        for (int i = 0x20; i < 0x44; i++) {
            DAT_0056b0b0->LoadSpeech(i);
        }
    }
    m_mode = mode;
    DAT_005654fc = 0;
    DAT_00565500 = 0;
    m_unk34 = new CarInput(DAT_0056b0cc, pad);
    m_unk34->StopEffects();
    if (m_unk30) {
        Player* player = mode->m_localPlayers[0];
        player->active = 1;
        mode->m_localPlayer = player;
        Car* car = player->car;
        m_car = car;
        DAT_0056b0c8->SwitchMusic(1, 1);
        {
        ReplayName name;
        char digits[32]; // fakematch: 32 bytes puts digits at the original's slot (-60)
        _itoa(m_unk30, digits, 10);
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
        int step = mode->unk28;
        if (DAT_00501458) {
            step += 8;
        } else {
            step += 3;
        }
        if (DAT_00501464 >= 2) {
            int again = 1;
            do {
                if (DAT_00501464 != 3) {
                    mode->Slot8();
                }
                for (int i = 0; i < (int)mode->m_localPlayers.size(); i++) {
                    mode->m_localPlayers[i]->active = 0;
                    mode->m_localPlayers[i]->ResetStageTimes();
                }
                for (int idx = 0; idx < (int)mode->m_localPlayers.size();) {
                    if (idx + 1 == (int)mode->m_localPlayers.size() && DAT_00501464 == 2) {
                        DAT_00565500 = 1;
                    } else {
                        DAT_00565500 = 0;
                    }
                    Player* p = mode->m_localPlayers[idx];
                    Car* car = p->car;
                    p->active = 1;
                    mode->m_localPlayer = p;
                    m_car = car;
                    car->RepairAll();
                    mode->Slot10(0, 0);
                    DAT_0056b0c8->SwitchMusic(step, 1);
                    DEBUG_LOG("enter loop");
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
                    int r = FUN_00493650(0);
#endif
                    int r = RaceLoop(0);
                    mode->SendState(3);
                    again = 0;
                    if (r > 0) {
                        mode->Slot10(1, 0);
                        DEBUG_LOG("update records");
                        mode->SubmitRecords(0);
                        m_car->RepairAll();
                        DEBUG_LOG("set replay music");
                        DAT_0056b0c8->SwitchMusic(1, 1);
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
            mode->Slot8();
            for (int i = 0; i < (int)mode->m_localPlayers.size(); i++) {
                mode->m_localPlayers[i]->active = 0;
                mode->m_localPlayers[i]->ResetStageTimes();
            }
            for (int idx = 0; idx < (int)mode->m_localPlayers.size();) {
                if (idx + 1 == (int)mode->m_localPlayers.size()) {
                    int value = mode->unk248; // fakematch: named local shifts VC6's scratch-register rotation so the later Slot10 vtable load lands in eax
                    DAT_005654fc = value;
                    DAT_00565500 = 1;
                } else {
                    DAT_005654fc = 0;
                    DAT_00565500 = 0;
                }
                Player* p = mode->m_localPlayers[idx];
                Car* car = p->car;
                m_car = car;
                p->active = 1;
                mode->m_localPlayer = p;
                mode->Slot10(0, 0);
                DAT_0056b0c8->SwitchMusic(step, 1);
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
                int r = FUN_00493650(0);
#endif
                int r = RaceLoop(0);
                mode->SendState(3);
                if (r > 0) {
                    mode->Slot10(1, 0);
                    if (DAT_00501472) {
                        DAT_0056b0c8->replayStore->SaveChamp();
                        DAT_0056b0c8->save->SaveStats(); // 2026-12-15 (iteration 239): SaveGame::SaveStats (was through the SlotStore view)
                    }
                    mode->SubmitRecords(0);
                    mode->SubmitRally();
                    m_car->FUN_0048e660();
                    mode->Slot11(0, 0);
                    DAT_0056b0c8->SwitchMusic(1, 1);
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
    DAT_0056b0c8->StopMusic();   // 2026-12-15 (iteration 241): was FUN_00432b00 (GameView)
    if (DAT_0056b0b0) {
        for (int i = 0x20; i < 0x44; i++) {
            DAT_0056b0b0->ReleaseSpeech(i);
        }
    }
    {
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Clear(RectArg(0.0f, 0.0f, 0.0f, 0.0f));`: commit f85f30c).
        DAT_0056b0ac->Clear(RectArg(0.0f, 0.0f, 0.0f, 0.0f));
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot24(1);`: commit f85f30c).
        DAT_0056b0ac->vf24(1);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Present();`: commit f85f30c).
        DAT_0056b0ac->Present();
    }
    delete m_unk34;
    m_unk34 = 0;
    mode->DeleteStage();
    m_stage = 0;
    DAT_0056b0bc->ClearKeys();
    delete m_view;
    delete m_unk0c;
    return result;
}

// FUNCTION: RALLYTROPHY 0x492e40
// Variant of Run for the alternative Game entry (0x434300): loads the stage, plays the first local player.
// The 'rect' is the renderer's Clear(colour) argument: four floats (ShadowColor); zero stores are float immediates.
// Named locals stageNumber/font pick registers; CameraName::Assign uses std::char_traits<char>::copy.
// History: analysis/history/unk_491fb0.md
int RaceSession::RunAttract(RaceMode* mode)
{
    int pad[8];   // fakematch: frame filler; &pad[4] is the original's unused CarInput argument slot
    int block[4]; // fakematch: the load-task array lives in this function-scope slot in the original
    DAT_00501470 = 1;
    m_unk30 = 0;
    DAT_00565508 = 0;
    m_unk19 = 0;
    m_unk1a = 0;
    LoadScreen* label = new LoadScreen;
    TitleString text;
    TitleString title;
    char number[8];
    int rally = mode->unk28;
    title += GetText(rally + 0xb4);
    title += " - ";
    if (!DAT_00501458) {
        title += GetText(0x1a);
        title += " ";
        int stageNumber = mode->unk2c;
        _itoa(stageNumber, number, 10);
        title += number;
    } else {
        title += GetText(0x2a);
        title += " ";
        title += GetText(0x1b);
        title += " ";
        int stageNumber = mode->unk2c;
        _itoa(stageNumber - ((StageRecordGameView*)DAT_0056b0c8)->records[rally].best, number, 10);
        title += number;
    }
    title += "\n";
    text = title;
    text += GetText(0x136);
    WrappedGlyphFont* font = DAT_0056b0c8->text;
    label->mode = 0;
    label->font = font;
    label->SetText(text.c_str());
    label->Init(rally);
    label->offset = 0.0f;
    label->scale = 0.5f;
    label->Draw(0.0f);
    DAT_0056b0c8->SwitchMusic(3, 0);
    ViewManager* view = new ViewManager;
    m_view = view;
    DrawContext* helper = new DrawContext;
    m_unk0c = helper;
    view->name.Assign("Car camera");
    view->nearPlane = 0.2f;
    float cameraDistance = DAT_005012f8;
    view->farPlane = cameraDistance;
    view->fov = 1.3508849f;
    mode->m_camera = view;   // 2026-12-15 (iteration 236): was `(RaceCamera*)view` (m_camera is the ViewManager)
    mode->unk38 = (int)helper;
    mode->CreateStage((int)label, DAT_00501458);
    Stage* stage = mode->m_stage;
    m_stage = stage;
#if 0 // 2026-12-16 (iteration 247): the full Stage
    FUN_004701b0(&stage->unk1c4);
#endif
    FUN_004701b0(&stage->scene.ambientColor);
    {
    TextureCacheState** tasks = (TextureCacheState**)block;
#if 0 // 2026-12-16 (iteration 247): Stage::texCache (the full Stage)
    tasks[0] = (TextureCacheState*)((char*)stage + 0xd4);
#endif
    tasks[0] = &stage->texCache;
    tasks[1] = &DAT_0056b0c8->textures1;
    tasks[2] = &DAT_0056b0c8->textures2;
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
            task->Step(DAT_0056b0ac);
            label->Draw((float)done / all);
            done++;
        }
    }
    }
    delete label;
    CreateCountdown();
    mode->ReloadModels((int)DAT_0056b0ac);
    DAT_0056b0c8->models.Reload(DAT_0056b0ac); // 2026-12-15 (iteration 245): was `((GameCacheView*)DAT_0056b0c8)->models.FUN_004ae1f0(DAT_0056b0ac);`
    if (DAT_0056b0b0) {
        for (int i = 0x20; i < 0x44; i++) {
            DAT_0056b0b0->LoadSpeech(i);
        }
    }
    m_mode = mode;
    DAT_005654fc = 0;
    DAT_00565500 = 0;
    m_unk34 = new CarInput(DAT_0056b0cc, &pad[4]);
    m_unk34->StopEffects();
    int step = mode->unk28 + 8;
    if (!DAT_00501458) {
        step = mode->unk28 + 3;
    }
    Player* player = mode->m_localPlayers[0];
    player->active = 1;
    mode->m_localPlayer = player;
    Car* car = player->car;
    m_car = car;
    DAT_00565500 = 0;
    mode->Slot10(0, 0);
    DAT_0056b0c8->SwitchMusic(step, 1);
#if 0 // 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call). Old line:
    FUN_00493650(1);
#endif
    RaceLoop(1);
    DAT_0056b0c8->StopMusic();   // 2026-12-15 (iteration 241): was FUN_00432b00 (GameView)
    if (DAT_0056b0b0) {
        for (int i = 0x20; i < 0x44; i++) {
            DAT_0056b0b0->ReleaseSpeech(i);
        }
    }
    {
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Clear(RectArg(0.0f, 0.0f, 0.0f, 0.0f));`: commit f85f30c).
        DAT_0056b0ac->Clear(RectArg(0.0f, 0.0f, 0.0f, 0.0f));
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot24(1);`: commit f85f30c).
        DAT_0056b0ac->vf24(1);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Present();`: commit f85f30c).
        DAT_0056b0ac->Present();
    }
    delete m_unk34;
    m_unk34 = 0;
    mode->DeleteStage();
    m_stage = 0;
    DAT_0056b0bc->ClearKeys();
    delete m_view;
    delete m_unk0c;
    DAT_00501470 = 0;
    return 1;
}

// The 4x4 identity matrix the session passes to the car placement (0x45cc30);
// built inline, with an empty destructor (EH state 0 of the loop).
struct IdentityMatrix {
    ~IdentityMatrix() {}
    float m[16];
};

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
void FUN_0048e660_plain();
// 2026-12-19 (iteration 275): DebugOverlay is the class of DAT_0056aeb0 (include/unk_402d70.h, was Zeroed403190 there). Old text:
#if 0
class DebugOverlay {
public:
    void FUN_0048e660();               // 0x48e660 (empty)
    void FUN_004031e0(WrappedGlyphFont* text, int a, int b); // 0x4031e0 (empty, ret 0xc)
};
#endif
#include "unk_402d70.h"
extern DebugOverlay DAT_0056aeb0;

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
    device->vf51(z, 1.0f, x, y, 1);
}

#if 0 // 2026-12-19 (iteration 276): no user left (every DEVICE call goes through the RenderDevice DAT_0056b0ac). Old line:
#define DEVICE ((RaceDeviceSlots*)DAT_0056b0ac)
#endif

// NONMATCHING: RALLYTROPHY 0x493650
// Logic complete (all 11 menu states, replay commands, record/award flags, screenshots), ~87% of instructions
// identical after masking registers/stack slots; built 5608 vs 5672 bytes (the orig has two ladder copies for
// states 1/9 sharing tails differently), local slot order and awards/ebx allocation differ. No jump-table bytes
// are counted in the 5605 listed size (tables at 0x494c38 / 0x494c4c follow the code).
// Tried 2026-10-31: ~30 variants, 597->534 insns differ: one shared `if (awards) state = 8;` after the single/loop award branches (597->551), state 1 as switch(r) (->540), first=0 before SetVolume in its -2/-1 arms (->534). Frame (0x204) already matches; declaration order of locals has no effect on slots (usage-count driven), so quit/result, wait/accum, phase/timer/ringIndex slots stay swapped; state 9 as switch and arm reorders did not help; orig keeps per-arm SetVolume/first=0 tails and interleaves quit/result stores between push 0x7f and the call.
// Tried 2026-11-01 re-pass: Bal(1) 0-3 at start x 0-3 at end (no effect, no std::string inlining here), volatile self, volatile m_view target/local/quit stores, zero-local z, local decl reorders (all 534-557 insns differ, built 5696 vs 5672); the ~534 differing insns are structural (state-1/9 ladder copies, slot order), not scheduling.
// Pass 2026-11-13: 548 -> 496 insns differ, 5724 -> 5672 bytes (size now exact). IdentityMatrix ctor-less + stores inline (EH state before the stores), states 1/9 as 3-case switch (1,-2,-1,default so VC6 emits a compare chain) , ringIndex before memset, m_view stores after the car loads. Remaining: slot order (quit/result, wait/accum/phase/timer), register choice (eax/cl vs ecx/al for m_active loads), IsJoined edi pre-load.
// 2026-12-05 (asm->inline-helper sweep): the three raw fld/fistp blocks (fpsInt, limitInt, limit2Int) through a file-local FloatToInt: byte-identical (5676/2886), not kept.
// 2026-12-06 (iteration 62, t4): m_view loaded into a local before m_car (view->target/local stores then precede the last DAT_00508d9c store: the first 40 instructions now match), SetViewColor takes (z, x, y) so its inlined temps spill in the original's order (the first 130 instructions now match), `speech` check split into `if (!speech && running && !demo)` + `if (!demo)` like the original's jump-threaded double demo test; insdiff lines 815 -> 761, size still 5676. Left: quit/speech zero stores and demo reload order at Slot4, slot order (quit/phase/timer), esi reload at loop head, tail join duplicated after Present (ebx/edi reload hoisted into the Present edge). No effect: demo != 0, local copies of mode/input, moving accum/timer/phase before ringIndex, quit/speech order, listener local.
// 2026-12-08 (iteration 73): the +8 bytes were two opposite tail-merge errors: states 1/9 merged their -1/-2/demo arms into one SetVolume tail (-38 bytes) while both state=10 award exits duplicated the `first = 1; view = -1` tail (+39). States 1/9 now set quit/result in a 1/-1/-2 switch and call `if (r != 0) SetVolume` after it: the original's per-arm SetVolume copies, the shared -1/-2/default blocks and the D/T layout now come out (all state-1/9 calls align); chunk as `speed == 3 ? 16 : 4` (setne form), best place as its own block local `bestPlace` (shares view's slot). insns 496 -> 476, 3493 -> 3490 bytes, size 5680 -> 5716: the state=10 tail duplication is left. Its cause: the original keeps the zero in eax from the first `!DAT_00501454` test (`cmp [g],eax` chain) so the single-player exit stores awards=0 as an immediate and cross-jumps into the multi-player block; ours makes the zero late in edi (bestRank then takes ebx and `this` spills). No effect: `== 0` forms, chained first/awards, a separate `records` local, zero stores before the if, bestRank scope, inverted single test, `if (awards)` per branch, store order of quit/result (emitted in a fixed order whatever the source order), declaration order. Not kept: `speed` read before clock.Update (-3 insns, moves a global read across a call).
// 2026-12-08 (iteration 74): bestRank declared per branch (bestPlace stays shared): the zero is now born in eax at the first `!DAT_00501454` test (`cmp [g],eax` chain, first/awards stores after the chain), the single branch gets bestRank=edi, bestPlace=edx, this=ebx and immediate exit stores like the original; the loop region still gives the loop's bestRank ebx and spills `this` (original: bestRank in memory). Both state=10 exits now write the tail themselves (`first = 1; DAT_00565508 = k; state = 10; awards = 0; view = -1; break;`): VC6 cross-jumps the single exit into the multi exit's `state/awards/view` like the original. Left: the single exit CSEs `1` into eax (first and DAT_00565508), so `first = 1` cannot join the shared suffix and the shared block ends in `view=-1; jmp` instead of `jmp TAIL`; the loop allocation. insns (insdiff --norm, original side) 346 -> 319, 3490 -> 3463 bytes, size 5716 -> 5700. Findings: machine-level cross-jump needs a common suffix of 3+ stores (2 stack stores never merge; exits threaded to a tail are duplicated after the merge pass), so `state = 10; awards = 0;` alone never merges. No effect / worse: removing the redundant single-exit awards=0, per-branch `if (awards)` (else forms), a tooFar flag, a goto label (VC6 copies the label block), `if (!DAT_00501458)` order swap, both best locals per branch (368), single-only `rank` local (393), best locals or first/awards stores before the chain (stores then precede the chain), dead first=0, chain in an inline helper, typed DWORD/1u stores, RTM compiler.
// 2026-12-08 (iteration 75): 5700 -> 5688 bytes, 3463 -> 3496 differing (slot shifts), insdiff --norm original-side lines 319 -> 78. Kept: speed/chunk read DAT_0050146c directly with chunk computed before total (no `speed` local: the original keeps the global in edi and chunk in ecx, ours spilled chunk and div'd from memory); phase/accum/timer initialised in that order and before `m_unk34->unk0 = local->unk24` (fixes the scratch-register rotation of the whole loop top); `m_unk18 = 1` before SetVolume(0) and `state = 0` before FUN_00458940 in case 7 (the original stores before the call); `m_mode->Draw/Slot16/DrawOverlay` instead of the cached `mode` (the original reloads m_mode into esi there); `float* limits = m_stage->unk24d8` taken before rand() (the original holds it in esi: this also moved `this` out of ebx in the phase-0 block, fixed the Present tail join, and let a shared `int bestRank` next to bestPlace give the original's r==1 allocation: zero in eax, bestRank edi in the single branch and in memory in the loop, `this` in ebx); BUG FIX `state = (DAT_00501458 != 0) + 3` (was != 1; the original compares with the zero register). Left (+16 bytes): the state=10 exits (+17: single exit still CSEs `1` into eax for first/DAT_00565508; original exits are `DAT=k` + `state=10; awards=0; jmp` into the shared `first=1; view=-1` block, but VC6 duplicates any jmp target of <= 2 stores (probe) and only cross-jumps >= 3), the esi reload at the loop head instead of the latch (+3), demo held in ecx for the first `if (demo)` (orig longer), scratch rotation in the demo time-limit block, the m_unk34->FUN_00458b30 args and the BeginScene calls (0 bytes), ctx light/fog store schedule, `mov ecx,eax` receiver at FUN_00491110. No effect: `demo && ...` merged test, swapped compare, `if (!demo)` with swapped arms (worse layout), named `rank` in the loop, struct copies for the ctx stores (lea form), fall-through exits (duplicated, 5712-5720), `DAT; state; awards; first; view; break` exits (CSE, 5708), inline LocalPlayer() getter.
// 2026-12-08 (iteration 76): 5688 -> 5684 bytes (insdiff --norm original side 78, one of them now end padding). Kept: the single exit is `DAT_00565508 = 1; goto tooFar;` into the multi exit (`tooFar: state = 10; awards = 0; first = 1; view = -1; break;`, loop counter `i` declared before the loop so the goto may cross it): the single exit is now the original `mov [DAT],1; jmp` (no CSE of 1, a 4-store label block is not copied). Left: the multi exit still writes `first/view` itself instead of the original `jmp` into the shared `first = 1; view = -1` block (+14). Findings (real file and /FAs probes): VC6 copies any jmp target block of <= 2 stores into the jumper, also blocks shrunk by a cross-jump, and runs no cross-jump after that copy; cross-jumping only merges a jumper into the code that FALLS THROUGH into its jump target (any length, 2 stores merge there); two jumpers to the same label never merge, even with 3+ common stores (probe p7), so the original's `jmp first=1/view=-1` needs that block to fall into the exits' target at cross-jump time. No effect / worse: exits falling into `if (awards)` (VC6 threads awards=0 and copies the tail, 5712), goto into a 2-store `state/awards` label (copied, 5712), `goto done` to the shared block (5712), labels at the end of the r==1 block or of the r chain (threaded away, 5684), r chain as an inner switch (5688, 82), per-branch `if (awards)` (5716), single exit with full tail (CSE, 5708), `while (... && !quit && phase != 2)` (same code), phase/accum/timer after the m_unk34 store (141 lines). (Not merged 2026-12-08: the goto into the sibling branch costs readability for 4 bytes in a non-exact function; the committed body stays at 5688.)
// 2026-12-08 (iteration 79): nothing kept (5688, insdiff --norm 78 original-side lines). Exits: the blocker is VC6 copying the 2-store `first = 1; view = -1` join into every unconditional jumper (threaded or goto). With that join made uncopyable (test-only extra store), exits written as `DAT_00565508 = k; state = 10; awards = 0;` falling into `if (awards)` thread past it and the multi exit comes out exactly like the original (`DAT=2; state=10; awards=0; jmp join`), but the single exit then also jumps to the join (two jumpers, 2 stores: no merge into the multi exit); with awards opaque (volatile, test only) the single exit merges into the multi exit like the original but nothing threads (join stays after multi). Still copied (no gain): exits as if/else arms with `else if (awards)` (5716), inverted multi test (5716), `if (state == 10) awards = 0; else if (awards)` (5712), per-branch joins (5736), a tooFar flag (probe), screenshot block removed (still copied: no size budget). r chain as inner switch (5692, case 1 first or last: VC6 tests -1 first), r==1 as last if arm (layout follows source). Loop-head esi reload: `!= 0` test, for(;;), do/while (5628, 352 lines), renaming view, local m/input at the loop end and after it: no change. `Player* player = m->m_localPlayer` before FUN_00491110: 77 lines, same bytes. No int-indexed element stores in the differing hunks (iteration 77 lever does not apply).
// 2026-12-09 (iteration 102, rung 2): 5688 bytes, insdiff --norm 123 -> 47 lines with three one-use temps (NOT kept, steering for a partial gain): `int t = dm->m_time + dt;` in the demo time-limit test (123 -> 99, with `RaceMode* dm = m_mode` for its three uses), `int fz = mode->frozen;` before m_unk34->FUN_00458b30 (99 -> 55) and `int now = m_mode->m_time;` before FUN_00491110 (55 -> 47); size unchanged. The goto exit (iteration 76) again gives 5684. No effect: demo != 0, phase/accum/timer after the m_unk34 store (175), permutations of the six ctx light stores (VC6 hoists the loads whatever the source order), 120 orders of the demo arm and of the else arm of the state init (current order best), first/startPending chained or hoisted above the if (5676/53 lines but zero ends in edx), `if (!demo)` swapped arms (5680/59), Car local or reordered terms in the time test, `Car* lc = local->car`, reordered stores in the unk1c907 block, mm/lp locals for FUN_00491110. Left: both state=10 exits (+2 stores, ~14 bytes), esi reload at the loop head/latch (+3), zero in edx instead of eax at the first demo test, ctx store pairing.
// 2026-12-13 (iteration 132, rung 3b, ~48 compiles): nothing kept (5688, insdiff --norm 226 lines unchanged). The first differing hunk is the zero/demo test after `m_unk34->unk0 = ...` (original: `mov ecx,[demo]; xor eax,eax; cmp ecx,eax`, ours `xor edx,edx` hoisted above the store and `cmp [demo],edx`); its scratch rotation (eax/ecx/edx start) explains the later rotated hunks (time-limit test, FUN_00458b30 args, SetViewColor temps at the loop view). No effect: `int d = demo`, `demo != quit`, accum/phase swaps, ringIndex/ring/speech/soundTimer declaration orders, m_unk34 input local removed or used throughout, for(;;)-style loop test, exit through `self`, `return quit ? result : result`, five store orders of both state=10 exits (kfsav is today's order; others 5708), time-test forms (reordered/swapped/`car->`/local Car or RaceMode: no change; one-use temps give 190-205 lines as in iteration 102). New: a result variable `tooFar` (set 1/2 in the exits, then `if (tooFar) { DAT=tooFar; state=10; awards=0; } else if (awards) state=8;` before the shared first/view tail) shrinks the build to 5680 (sizegap -8) but flag stores in memory and CSE of DAT make 3520 bytes differ and the exits no longer look like the original (not kept; saved as scratch/v_n0.cpp). `if (demo == 0)` first with `else if (1)` second arm: 5680 / 3486 bytes but 251 lines (scratch/v_d3.cpp). Left: the esi reload sits in the loop head and the exit (original: once in the latch after the FUN_004b69f0 call), the zero/demo start of the rotation, the exits.
// 2026-12-14 (iteration 153, rung 3b, ~66 compiles + a 144-compile reorder.py run): kept the three raw fld/fistp blocks as the FloatToInt helper (fpsInt, both split-time limits inline; byte-identical, no asm left in the body); still 5688 / 3496 bytes, insdiff --norm 123 changed lines. Findings: (1) the this-spill / view slot swap ([ebp-0x1c]/[ebp-0x20]) comes from the exits' extra `view = -1` references: exits written as `DAT_00565508 = k; state = 10; awards = 0;` falling into `if (awards)` give the original's slots (this at -0x1c) but VC6 copies the 2-store `first/view` join into both exits (5712 / 3499; same with `state != 10 &&`/`state == 9 &&` guards, join order view/first, awards/state order); (2) every remaining non-exit hunk is one scratch-register rotation step (eax/ecx/edx) at free-choice temps right after a `mov eax,[demo]; test eax,eax` (orig reuses eax, ours takes ecx): the time test, FUN_00458b30 args, Update/Slot1 vtables, the second SetViewColor (orig has the third call's schedule), the unk1c907 block, FUN_00491110, the latch push. No effect (identical bytes): reversed / m_stage-spelled / float / ScenePoint (unk_4b7a40.h's real DrawContext types) ctx copies (ScenePoint for both groups: 3494 but other schedule), a separate startView local, view ternary, accum as int, phase/accum chained (before the store; after it 175 lines), input/mode locals at the first store, unused initialised local, input/m_unk34 spellings at FUN_00458b30/FUN_00458940, m local at the latch, inner loop braces removed, quit/phase split break, 1..12 dummy typedefs before the function (no symbol-table reactor), `demo != 0`/`dt + time`/RaceMode local in the time test. Worse: single/multi branches swapped (255 lines), first/startPending hoisted (5680 but 132 lines).
// 2026-12-14 (iteration 161, rung 3b, ~22 compiles): kept `first = 1; startPending = 1;` hoisted above the `if (demo)` state init (5688 -> 5680 bytes, 3496 -> 3476 differing; insdiff --norm lines 226 -> 246 because the arms no longer repeat the original's `mov eax,1` stores, so the size gain is partly accidental). Lead racesession_exits_fallthrough (exits falling into `if (awards)`) is 5712 here, 5700-5704 with the hoist: the 2-store first/view join is still copied. No effect/worse: wait/result/quit declared later (5684-5696; result before the loop gives 2183 differing bytes but 5692 and 295 lines), state=7 default plus demo override (5680/3471, 247 lines), single hoists of first or startPending or state (5688-5692), swapped arms (5680/251), `m_mode->m_localPlayer->unk24` direct. Left: the exits (+17), zero/demo scratch rotation (orig loads demo into ecx, then xor eax), esi reload at the latch.
// 2026-12-14 merge review: NOT kept: hoisting first/startPending out of the arms departs from the original (which keeps them in each arm); the size only moved by accident and insdiff rose 226 -> 246.
// 2026-12-19 (iteration 273): FUN_00493650 is RaceSession::RaceLoop (Run logs "enter loop" before each call) (previous line `int RaceSession::FUN_00493650(int demo)`: commit bf7c959).
// 2026-12-19 (iteration 274, ~6 compiles): nothing kept (5688 / 3496). Frame: per-slot machine references (original / ours) are equal for every slot except first -0x10 (36 / 38: the exits' own `first = 1`), the this spill (12 / 13: the extra esi reload at the loop head) and the view / bestPlace group (15 / 16), so the -0x1c / -0x20 swap is the exits, as iteration 153 found. Tried: (1) the pending replay command as its own `int replayCommand = -1` (view has two meanings: the start camera, then the replay bar's command; the original keeps both in -0x20 with bestPlace): 5688 / 3496 but raw insdiff 615 -> 669 (VC6 packs view with total at -0x2c and replayCommand with bestPlace at -0x28; this gets -0x1c, result -0x20): not kept; (2) `view = -1` hoisted next to `state = 9` and dropped from both exits and the join (same behaviour: view is not read in between): view's group falls to -0x2c (3463 differing, 713 lines): not kept; (3) the multi exit as the else arm of `if (bestPlace <= 6 || !DAT_00501480) { if (awards) state = 8; }` with the single branch's `if (awards)` in its own else arm (so the multi exit falls into the join): 5716, the r==1 head 59 bytes longer.
// 2026-12-19 (iteration 275, ~4 compiles): views retired in the body, bytes unchanged (5688 / 3496): the DEVICE (RaceDeviceSlots) calls go
// through the RenderDevice DAT_0056b0ac (rallytrophy.h now has GrabFrame 0x48 / ReleaseFrame 0x4c / vf32(int mode) with this function's
// call sites as evidence; SetViewColor calls slot 51 vf51), DebugOverlay is the real class of DAT_0056aeb0 (include/unk_402d70.h, was
// Zeroed403190). Left: DEVICE as the argument of Stage::RenderSky / UpdateWeather / UpdateSky and DrawContext::FUN_004b7c80 / 4b8160 /
// 4b82f0 (their definitions take the RaceDeviceSlots view), the listener's sound.h Matrix / Vector3 casts (sound.h is in rallytrophy.h:
// retyping them as SceneTransform / Vec3 touches every TU and the sound module's own uses).
// Evidence: Run 0x4921d0 calls it for the drive and for the replay after it (its first branch logs "enter loop" before both calls)
// and for the demo-mode replay, RunAttract 0x492e40 for the attract replay; it is the race's frame loop: PumpMessages until quit or phase 2, 4 ms steps (16 ms at the replay's quarter speed, x4 at its fast
// forward) of RaceMode::Update, the camera / draw passes, the per-state menus (7 waiting, 2 replay bar, 1 in-game menu,
// 9 pause, 3-6 results, 8 awards, 10 too far behind, 11 name entry) and the F12 screenshot; it returns the menus' result (1 go on,
// -1 / -2 restart / leave). demo = 1 plays the car's recorded replay instead of driving.
// 2026-12-22 (iteration 314): the two state = 10 exits are plain arms that fall into the shared `if (awards)` /
// first / view tail (awards = 0 threads them past the state 8 test). With the file in address order the function
// compiled before this one is RunAttract (esp frame), so the block-copy size count of the join is 21 > 20 and it
// stays shared, as in the original. Previous lines: commit e92556f4.
// Result 5688 -> 5668 bytes (original 5672), insdiff --norm 159 -> 120 changed lines: both exits are now the
// original's. The same two arms give 5712 when DrawCountdown (ebp frame) is compiled first (the old file order).
// Left: the first demo test (`xor edx` / cmp mem against the original's load of demo and `xor eax`), the esi
// reload at the loop head (original: once in the latch) and register rotation steps behind the time test.
// No effect or worse (2026-12-22): all 24 orders of phase / accum / timer / the m_unk34 store, 15 spellings of the
// time test, chunk / total / dt and the loop-head tests.
int RaceSession::RaceLoop(int demo)
{
    int quit = 0;
    int result = 1;
    int wait = 0;
    ViewManager* camera = m_view; // loaded before the car: puts the view pointer in the first register like the original
    Car* car = m_car;
    DAT_00508db4 = car->interiorLoc.x;
    DAT_00508db8 = car->interiorLoc.y;
    DAT_00508dbc = car->interiorLoc.z;
    DAT_00508d94 = car->bumperLoc.x;
    DAT_00508d98 = car->bumperLoc.y;
    camera->target = 0;
    camera->localPlayer = 1;
    DAT_00508d9c = car->bumperLoc.z;
    camera->FUN_00458150(&car->hoodLoc);
    IdentityMatrix world;
    world.m[1] = world.m[2] = world.m[3] = 0.0f;
    world.m[4] = world.m[6] = world.m[7] = 0.0f;
    world.m[8] = world.m[9] = world.m[11] = 0.0f;
    world.m[12] = world.m[13] = world.m[14] = 0.0f;
    world.m[0] = world.m[5] = world.m[10] = world.m[15] = 1.0f;
    car->FUN_0048e660();
#if 0 // 2026-12-19 (iteration 273): world is the IdentityMatrix already (identity cast dropped). Old line:
    car->PlaceAt(Vec3(0.0f, 5.0f, 3.0f), (struct IdentityMatrix*)&world);
#endif
    car->PlaceAt(Vec3(0.0f, 5.0f, 3.0f), &world);

    m_unk18 = 0;
    m_followed = 0;
    m_unk1b = 0;
    int view;
    if (demo) {
        view = -1;
    } else {
        view = DAT_004ffab8[DAT_00501328];
    }
    UpdateViewport(1);
    m_view->SelectView(view);
    m_view->PlaceCamera();
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(1, 2);`: commit 495f1c4).
    DAT_0056b0ac->SetRenderState(1, 2);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `SetViewColor(DEVICE, m_view->fov, m_view->nearPlane, m_view->farPlane);`: commit 495f1c4).
    SetViewColor(DAT_0056b0ac, m_view->fov, m_view->nearPlane, m_view->farPlane);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot41(5, 0.04f, 0.49f);`: commit 495f1c4).
    DAT_0056b0ac->vf41(5, 0.04f, 0.49f);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(5, 1);`: commit 495f1c4).
    DAT_0056b0ac->SetRenderState(5, 1);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot42(4);`: commit 495f1c4).
    DAT_0056b0ac->vf42(4);
    // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot23(1.0f);`: commit 495f1c4).
    DAT_0056b0ac->vf23(1.0f);

    int ringIndex = 0;
    float ring[8];
    memset(ring, 0, sizeof(ring));
    DAT_0056b0bc->ClearKeys();
    Player* local = m_mode->m_localPlayer;
    int phase = 0;
    DWORD accum = 0;
    int timer = 0xdac;
    m_unk34->unk0 = local->unk24;
    int state;
    int first;
    int startPending;
    if (demo) {
        state = 2;
        first = 1;
        startPending = 1;
        DAT_0050146c = 1;
        m_mode->unk23c = -1;
    } else {
        state = 7;
        first = 1;
        m_unk18 = 0;
        startPending = 1;
        DAT_0050146c = 0;
    }
    Timer clock;
    clock.Reset();
    if (DAT_00501454 && !DAT_00501470) {
        m_unk18 = 0;
    }
    m_mode->StartSounds();
    m_stage->PlayAll();
    int speech = 0;
    quit = 0;
    m_mode->Slot4(demo);
    m_view->SelectView(view);
    m_unk34->ClearOneShots();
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
                DAT_0056b0bc->ClearKeys();
                DAT_0057ba20 = 0;
                DAT_0057ba24 = 0;
            }
            if (startPending) {
                m_mode->Reset(demo);
                startPending = 0;
            }
            DAT_0056b0c8->Update();      // 2026-12-15 (iteration 241): was FUN_00432c00 (GameView)
            if (!DAT_0056b0ac->m_active) {
                m_unk18 = 1;
                DAT_0056b0b0->SetVolume(0);
                m_unk34->StopEffects();
                DAT_0056b0b0->Update();
                if (state == 0) {
                    state = 1;
                    first = 1;
                }
                if (!DAT_00501454 || DAT_00501470) {
                    wait = (int)DAT_0056b0ac;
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
                    m_mode->Slot11(0, 0);
                    m_mode->Reset(demo);
                    m_view->PlaceCamera();
                case 1:
                    DAT_0050146c = 1;
                    break;
                case 2:
                    DAT_0050146c = 2;
                    break;
                case 3:
                    DAT_0050146c = 3;
                    break;
                case 4:
                    DAT_0050146c = 4;
                    break;
                }
                view = -1;
            }
            if (DAT_0057ba28[VK_ESCAPE] && !state) {
                state = 1;
                first = 1;
                m_unk18 = 1;
                DAT_0056b0b0->SetVolume(0);
                m_unk34->StopEffects();
            }
            if (!speech && m_mode->running && !demo) {
                speech = 1;
                DAT_0056b0b0->QueueSpeech(0x20, 0, 0);
            }
            if (!demo) {
                int v = m_mode->unk7ac;
                if (lastSpeed != v) {
                    lastSpeed = v;
                    if (v == 1) {
                        DAT_0056b0b0->QueueSpeech(0x42, 1, 0);
                    }
                }
            }
            if (!m_mode->IsJoined()) {
                phase = 1;
            }
            clock.Update();
            DWORD elapsed = clock.m_delta;
            if (m_unk20) {
                elapsed = 1000 / m_fps;
            }
            DWORD chunk = DAT_0050146c == 3 ? 16 : 4;
            DWORD total = accum + elapsed;
            if (total < chunk) {
                accum = total;
                continue;
            }
            accum = total % chunk;
            total -= accum;
            int dt = total;
            if (DAT_0050146c == 3) {
                total >>= 2;
                dt = total;
            } else if (DAT_0050146c == 4) {
                total <<= 2;
                dt = total;
            }
            DAT_0056b0d0 += dt;
            float dtSec = (float)total * 0.001f;
            m_stage->UpdateAmbient(dt);
            if (demo) {
                if (m_mode->m_time + dt >= m_car->recorder.lastTime) {
                    if (m_unk30) {
                        phase = 2;
                    } else {
                        m_mode->Slot11(0, 0);
                        m_mode->Reset(demo);
                        m_view->PlaceCamera();
                    }
                }
            }
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(0xd, 0);`: commit 495f1c4).
            DAT_0056b0ac->SetRenderState(0xd, 0);
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot24(2);`: commit 495f1c4).
            DAT_0056b0ac->vf24(2);
            if (state != 0xb) {
                HandleCameraKeys(m_view, demo);
            }
            if (!demo) {
                CarInput* input = m_unk34;
                if (input->cameraButton && !DAT_00565504) {
                    if (++DAT_00501328 > 5) {
                        DAT_00501328 = 0;
                    }
                    m_view->SelectView(DAT_004ffab8[DAT_00501328]);
                }
                if (input->resetButton && m_mode->running && m_mode->m_time >= 1000) {
                    CarBody* body = car->body;
                    if (body->vel.x * body->vel.x + body->vel.y * body->vel.y + body->vel.z * body->vel.z <= 1.0f) {
                        m_mode->Slot13(local);
                    }
                }
            }
            ring[ringIndex++] = (float)elapsed * 0.001f;
            ringIndex %= 8;
            if (!m_unk18) {
                CarInput* input = m_unk34;
                input->ClearOneShots();
                if (!demo) {
                    RaceMode* mode = m_mode;
                    m_unk34->Update(car, dt, mode->frozen);
                    if (mode->unk54) {
                        car->throttle = 0;
                    }
                } else {
                    input->UpdateDemo();
                }
            }
            if (!m_unk18 || DAT_00501454) {
                if (DAT_0050146c != 2) {
                    m_mode->Update(dt);
                }
            }
            ViewManager* v = m_view;
            v->Slot1(0);   // 2026-12-15 (iteration 236): was `((VirtualObject*)v)->Slot1(0);` (SceneNode slot 1 of the camera)
            v->UpdateBasis();
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `SetViewColor(DEVICE, v->fov, v->nearPlane, v->farPlane);`: commit 495f1c4).
            SetViewColor(DAT_0056b0ac, v->fov, v->nearPlane, v->farPlane);
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetMatrix(v->world.m, 1);`: commit 495f1c4).
            DAT_0056b0ac->vf48(v->world.m, 1);
            DrawContext* ctx = m_unk0c;
            ctx->ClearViews();
            FUN_0048e660_plain();
            Stage* stage = m_stage;
            DAT_00581de4 = ctx;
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
            ctx->unk188 = stage->scene.ambientColor.x;
            ctx->unk190 = stage->scene.ambientColor.z;
            ctx->unk18c = stage->scene.ambientColor.y;
            ctx->unk174 = stage->scene.fogColor.v;
            ctx->unk17c = stage->scene.fog.y;
            ctx->unk178 = stage->scene.fog.x;
            ctx->unk180 = stage->scene.fog.z;
            ctx->unk184 = DAT_00501434 ? stage->scene.fogMode : 0;
            // 2026-12-18 (iteration 266): the scene roots (was `ctx->views.Add(v)`)
            ctx->roots.Add(v);
            RaceMode* mode = m_mode;
            // 2026-12-18 (iteration 267): the context is passed as the DrawContext (was `(int)ctx`). Old line:
#if 0
            mode->DrawSetup((int)ctx, v);   // 2026-12-15 (iteration 236): was `(ViewPoint*)v` (the ViewManager is a Camera)
#endif
            mode->DrawSetup(ctx, v);
            ctx->Slot1(v);
            // 2026-12-19 (iteration 276): the RenderDevice (previous line `ctx->FUN_004b7c80(DEVICE, v);`: commit bed2c18).
            ctx->FUN_004b7c80(DAT_0056b0ac, v);
            car->SetupMirrorCamera(v);
            // 2026-12-18 (iteration 267): the context and the camera are passed typed. Old line:
#if 0
            mode->DrawCars((int)ctx, (int)v, dt);
#endif
            mode->DrawCars(ctx, v, dt);
            // 2026-12-19 (iteration 275): the RenderDevice (previous line `if (DEVICE->BeginScene()) {`: commit 495f1c4).
            if (DAT_0056b0ac->BeginScene()) {
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetMatrix(v->world.m, 1);`: commit 495f1c4).
                DAT_0056b0ac->vf48(v->world.m, 1);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `SetViewColor(DEVICE, v->fov, v->nearPlane, v->farPlane);`: commit 495f1c4).
                SetViewColor(DAT_0056b0ac, v->fov, v->nearPlane, v->farPlane);
                // 2026-12-19 (iteration 276): the RenderDevice (previous line `m_stage->RenderSky(DEVICE, v);`: commit bed2c18).
                m_stage->RenderSky(DAT_0056b0ac, v);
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
                ctx->FUN_004b8160(DAT_0056b0ac, v);
                // 2026-12-18 (iteration 267): the context and the camera are passed typed. Old line:
#if 0
                mode->DrawLights((int)ctx, (int)v);
#endif
                mode->DrawLights(ctx, v);
                mode->DrawNameTags(v);   // 2026-12-15 (iteration 236): was `(Camera*)v`
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot44(1);`: commit 495f1c4).
                DAT_0056b0ac->vf44(1);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot32(3);`: commit 495f1c4).
                DAT_0056b0ac->vf32(3);
                // 2026-12-19 (iteration 276): the RenderDevice (previous line `m_stage->UpdateWeather(DEVICE, v, ctx, dtSec);`: commit bed2c18).
                m_stage->UpdateWeather(DAT_0056b0ac, v, ctx, dtSec);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(5, 1);`: commit 495f1c4).
                DAT_0056b0ac->SetRenderState(5, 1);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot42(4);`: commit 495f1c4).
                DAT_0056b0ac->vf42(4);
                // 2026-12-19 (iteration 276): the RenderDevice (previous line `ctx->FUN_004b82f0(DEVICE, v);`: commit bed2c18).
                ctx->FUN_004b82f0(DAT_0056b0ac, v);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot32(3);`: commit 495f1c4).
                DAT_0056b0ac->vf32(3);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(5, 0);`: commit 495f1c4).
                DAT_0056b0ac->SetRenderState(5, 0);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot42(8);`: commit 495f1c4).
                DAT_0056b0ac->vf42(8);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->SetRenderState(0xd, 0);`: commit 495f1c4).
                DAT_0056b0ac->SetRenderState(0xd, 0);
                // 2026-12-19 (iteration 276): the RenderDevice (previous line `m_stage->UpdateSky(DEVICE, v, ctx, dtSec);`: commit bed2c18).
                m_stage->UpdateSky(DAT_0056b0ac, v, ctx, dtSec);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot32(3);`: commit 495f1c4).
                DAT_0056b0ac->vf32(3);
                if (!demo && !m_unk1b) {
                    car->DrawMirror(dtSec);
                    car->DrawGauges();
                    car->FlushMessageQueue();
                    if (car->ringMonotonic) {
                        mode->FUN_00486f80();
                    }
                    mode->DrawCarMessage();
                }
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot32(3);`: commit 495f1c4).
                DAT_0056b0ac->vf32(3);
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot38(0);`: commit 495f1c4).
                DAT_0056b0ac->vf38(0);
                float sum = 0.0f;
                for (int i = 0; i < 8; i++) {
                    sum += ring[i];
                }
                float fps = 8.0f / sum;
                if (!demo) {
                    DrawCountdown(mode);
                }
                int fpsInt = FloatToInt(fps);
                WrappedGlyphFont* text = DAT_0056b0c8->text;
                text->color.value = 0xffffffff;
                if (!m_unk30 && !demo && !m_unk1b) {
                    m_mode->Draw();
                    m_mode->Slot16();
                    m_mode->DrawOverlay();
                }
                DAT_0056aeb0.FUN_0048e660();
                DAT_0056aeb0.FUN_004031e0(text, 0, 0);
                DAT_0056aeb0.FUN_0048e660();
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Slot4();`: commit 495f1c4).
                DAT_0056b0ac->vf04();
                if (state) {
                    switch (state) {
                    case 7:
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        if (m_mode->WaitingScreen(first) == 1) {
                            state = 0;
                            m_unk34->ClearOneShots();
                            m_unk18 = 0;
                        }
                        first = 0;
                        break;
                    case 2: {
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        RaceMode* m = m_mode;
                        m_unk18 = 0;
                        int r = m->ReplayBar(first);
                        int command = m->unk23c;
                        m->unk23c = -1;
                        if (command != -1) {
                            view = command;
                        }
                        if (r == 1) {
                            if (DAT_00501470) {
                                m_unk34->ClearOneShots();
                                m_unk18 = 0;
                                state = 0;
                                quit = 1;
                                result = 1;
                                break;
                            }
                            state = 9;
                            if (!DAT_00501454 && !DAT_00501464 && DAT_00565500 && DAT_005654fc) {
                                first = 0;
                                awards = 0;
                                int bestPlace = 1000;
                                int bestRank = 1000;
                                if (DAT_00501458) {
                                    Player* p = m->m_localPlayers[0];
                                    if (p->place < bestPlace) {
                                        bestPlace = p->place;
                                    }
                                    if (p->rank < bestRank) {
                                        bestRank = p->rank;
                                    }
                                    if (bestPlace > 3 && DAT_00501480) {
                                        DAT_00565508 = 1;
                                        state = 10;
                                        awards = 0;
                                    } else {
                                        if (m_unk1a) {
                                            first = DAT_0056b0c8->UnlockCarsForRank(bestRank, p);
                                            if (bestRank == 1) {
                                                awards = 1;
                                            } else {
                                                switch (DAT_0050132c) {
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
                                        if (m_unk1a) {
                                            first |= DAT_0056b0c8->UnlockCarsForRankEach(p->rank, p);
                                        }
                                    }
                                    if (first & 1) {
                                        awards = 0x20;
                                    }
                                    if (first & 2) {
                                        awards |= 0x40;
                                    }
                                    if (m_unk1a) {
                                        if (bestRank == 1) {
                                            awards |= 1;
                                        } else {
                                            switch (DAT_0050132c) {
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
                                    if (bestPlace > 6 && DAT_00501480) {
                                        DAT_00565508 = 2;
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
                            if (!DAT_00501470) {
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
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        m_unk18 = 0;
                        if (m_mode->NameMenu(first) == 1) {
                            state = 2;
                            first = 1;
                        } else {
                            first = 0;
                        }
                        break;
                    case 3:
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        m_unk18 = 0;
                        if (m_mode->RallySummary(first) == 1) {
                            if (DAT_00501464 == 3) {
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
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        m_unk18 = 0;
                        if (m_mode->DrawStageResults(first) == 1) {
                            if (DAT_00565500) {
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
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        m_unk18 = 0;
                        if (m_mode->DrawTotalResults(first) == 1) {
                            if (DAT_005654fc) {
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
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        m_unk18 = 0;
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
                            m_unk18 = 0;
                        }
                        int r = m_mode->InGameMenu(first);
                        switch (r) {
                        case 1:
                            m_unk34->ClearOneShots();
                            m_unk18 = 0;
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
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        first = 0;
                        break;
                    }
                    case 9: {
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        m_unk18 = 0;
                        int r = m_mode->PauseMenu(first, DAT_00565500);
                        switch (r) {
                        case 1:
                            m_unk34->ClearOneShots();
                            m_unk18 = 0;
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
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        first = 0;
                        break;
                    }
                    case 8:
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        m_unk18 = 0;
                        if (m_mode->AwardsScreen(first, (BYTE)awards) == 1) {
                            state = 9;
                            first = 1;
                        } else {
                            first = 0;
                        }
                        break;
                    case 10: {
                        if (DAT_0056b0ac->m_active) {
                            DAT_0056b0b0->SetVolume(0x7f);
                        }
                        RaceMode* m = m_mode;
                        m_unk18 = 0;
                        if (m->FUN_0048cca0(first, DAT_00565508) == 1) {
                            state = 9;
                            first = 1;
                            m->unk54 = 1;
                        } else {
                            first = 0;
                        }
                        break;
                    }
                    }
                }
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->EndScene();`: commit 495f1c4).
                DAT_0056b0ac->EndScene();
                if (DAT_0057ba28[VK_F12]) {
                    // 2026-12-15 (iteration 245): SessionObject is VidImage (frame, image and the new were SessionObject).
                    // 2026-12-19 (iteration 275): the RenderDevice (previous line `VidImage* frame = DEVICE->GrabFrame();`: commit 495f1c4).
                    VidImage* frame = DAT_0056b0ac->GrabFrame();
                    if (frame) {
                        char name[0x100];
                        sprintf(name, "ScreenShots/rally_%i.tga", DAT_004ffaac);
                        VidImage* image = new VidImage(frame, 0);
                        if (image->Save(name)) {
                            DAT_004ffaac++;
                        }
                        delete image;
                        // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->ReleaseFrame();`: commit 495f1c4).
                        DAT_0056b0ac->ReleaseFrame();
                    }
                }
                // 2026-12-19 (iteration 275): the RenderDevice (previous line `DEVICE->Present();`: commit 495f1c4).
                DAT_0056b0ac->Present();
            }
            if (DAT_0056b0b0) {
                soundTimer -= dt;
                if (soundTimer <= 0) {
                    soundTimer = 64 - (-soundTimer) % 64;
                    ViewManager* listener = m_view;
                    DAT_0056b0b0->SetListener(*(Matrix*)listener->world.m);
                    DAT_0056b0b0->SetListenerPosition(*(Vector3*)&listener->position);
                    DAT_0056b0b0->Update();
                }
            }
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            if (!demo) {
                if (phase == 0) {
                    if (local->unk30) {
                        timer = 0xdac;
                        RecordStageProgress();
                        m_mode->Slot6();
                        int speechId;
                        int splitTime = local->splitTimes[10];
                        phase = 1;
#if 0 // 2026-12-16 (iteration 247): the full Stage's thresholds member is vec24d8
                        float* limits = m_stage->unk24d8;
#endif
                        StVec3* limits = &m_stage->vec24d8;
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
                        if (DAT_0050147c) {
                            DAT_0056b0b0->QueueSpeech(speechId, 1, 0);
                        }
                    }
                    if (local->car->finished) {
                        timer = 0x1388;
                        phase = 1;
                        m_mode->unk54 = 1;
                    }
                } else if (phase == 1) {
                    timer -= dt;
                    if (timer < 0) {
                        if (!m_unk1b) {
                            RaceMode* m = m_mode;
                            m->SendState(3);
                            m_unk1b = 1;
                            if (m->unk54) {
                                state = 10;
                                DAT_00565508 = 0;
                            } else {
                                m->SubmitRecords(1);
                                state = (DAT_00501458 != 0) + 3;
                            }
                            first = 1;
                            if (!m->Slot7()) {
                                PickBestPlayer();
                                m_view->SelectView(-1);
                                m_view->PlaceCamera();
                            }
                        } else if (DAT_00501454) {
                            m_mode->m_localPlayer->SetRetired(1, m_mode->m_time);
                        }
                        RaceMode* m = m_mode;
                        timer = -1;
                        if (m->Slot7() || m->unk54) {
                            m->StopRecorders();
                        }
                    }
                }
            }
        }
    }
    m_unk34->StopEffects();
    m_mode->StopSounds();
    m_stage->StopAll();
    if (DAT_0056b0b0) {
        DAT_0056b0b0->StopSpeech();
        DAT_0056b0b0->Update();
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
    if (!DAT_00501454) {
        int stage = m_mode->unk28;
        int progress = m_mode->unk2c;
        if (DAT_00501458) {
            if (stage > DAT_00501498[1]) {
                DAT_00501498[1] = stage;
            }
            int delta = progress - ((StageRecordGameView*)DAT_0056b0c8)->records[stage].best;
            if (delta > DAT_00501498[stage + 6]) {
                DAT_00501498[stage + 6] = delta;
            }
        } else {
            if (stage > DAT_00501498[0]) {
                DAT_00501498[0] = stage;
            }
            if (progress > DAT_00501498[stage + 1]) {
                DAT_00501498[stage + 1] = progress;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x494d00
void RaceSession::HandleCameraKeys(ViewManager* view, int flag)
{
    int allowed = (!flag && !m_unk1b) ? 0 : 1;
    if (DAT_0057ba58[1]) {
        int select = 8;
        if (!view->localPlayer) {
            select = 7;
        }
        m_view->SelectView(select);
        DAT_00501328 = 0;
    } else if (DAT_0057ba58[2]) {
        m_view->SelectView(6);
        DAT_00501328 = 1;
    } else if (DAT_0057ba58[3]) {
        m_view->SelectView(7);
        DAT_00501328 = 2;
    } else if (DAT_0057ba58[4]) {
        m_view->SelectView(0);
        DAT_00501328 = 3;
    } else if (DAT_0057ba58[5]) {
        m_view->SelectView(1);
        DAT_00501328 = 4;
    } else if (DAT_0057ba58[6]) {
        m_view->SelectView(2);
        DAT_00501328 = 5;
    } else if (DAT_0057ba58[7] && allowed) {
        m_view->SelectView(3);
    } else if (DAT_0057ba58[8] && allowed) {
        m_view->SelectView(4);
    } else if (DAT_0057ba58[9] && allowed) {
        m_view->SelectView(5);
    } else if (DAT_0057ba58[0] && allowed) {
        m_view->SelectView(-1);
    }
    if (m_unk1b || (flag && (DAT_00501454 || DAT_00501458)) || DAT_00501470) {
        int step = m_unk34->step;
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
        DAT_00508db4 = car->interiorLoc.x;
        DAT_00508db8 = car->interiorLoc.y;
        DAT_00508dbc = car->interiorLoc.z;
        DAT_00508d94 = car->bumperLoc.x;
        DAT_00508d98 = car->bumperLoc.y;
        DAT_00508d9c = car->bumperLoc.z;
        view->FUN_00458150(&car->hoodLoc);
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
            if (!player->local && player->active && !player->unk30 && player->splitsPassed < best) {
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
                position[i].x *= DAT_0056aea8;
                position[i].y *= DAT_0056aeac;
            }
            m_countdown->unk40[3] = t;
            Color color;
            color.value = 0xffffffff;
            float scaled = t * 255.5f;
            int alpha = FloatToInt(scaled);
            color.a = 255 - (BYTE)alpha;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(m_countdown);`: commit f85f30c).
            DAT_0056b0ac->vf35(m_countdown);
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);`: commit f85f30c).
            DAT_0056b0ac->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
        }
    }
}

// Module end (0x4952b0-0x4952db): the guard-bit initialiser of the header
// statics and its atexit registration; the compiler emits both for every file
// that includes the STL headers.

// FUNCTION: RALLYTROPHY 0x4952b0
// SYMBOL: _$E23
typedef void Generated_4952b0();

// FUNCTION: RALLYTROPHY 0x4952d0
// SYMBOL: _$E22
typedef void Generated_4952d0();
