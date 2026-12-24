// Game (0x4303e0-0x437e9f): the front-end/game singleton at DAT_0056b0c8. Map: analysis/range-4303e0.md; class in
// include/unk_4303e0.h.
// Work groups: G1 (lifecycle, menu label ctor/dtor, module-end stubs; prefix G1_), G2..G17 (see the map).
// #define GAME_FULL_LAYOUT                // the full Game class of unk_4303e0.h replaces rallytrophy.h's
// 2026-12-15 (iteration 200): the define above is gone with rallytrophy.h's opaque Game; include/unk_4303e0.h is the one Game.
// 2026-12-15 (iteration 225): the full T_56b0b4 (0x497010 Refresh / 0x497060 Unacquire), included before rallytrophy.h like src/unk_495640.cpp.
// 2026-12-18 (iteration 269): T_56b0b4 is now named ControllerInput (the DirectInput 8 game-controller manager).
#include "unk_495640.h"
#include "nullstr.h"
#include "debug_log.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "hud_prims.h"
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44ea60.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "sound.h"
#include "unk_4303e0.h"
#include "unk_4acd60.h"
#include "config_type.h"
#include "game_options.h"
#include <math.h>
#include <memory>
#include <stdlib.h>
#include <string.h>
#include <vector>

// ---- Group G1 ----

typedef char G1_sizeChk[sizeof(Game) == 0x139894 ? 1 : -1];
typedef char G1_menuChk[offsetof(Game, menu) == 0x2df4 ? 1 : -1];
typedef char G1_recChk[offsetof(Game, remoteRecords) == 0x139074 ? 1 : -1];
typedef char G1_namesChk[offsetof(Game, sfx) == 0x139490 ? 1 : -1];

// FUNCTION: RALLYTROPHY 0x4303e0
Game::Game()
{
    models.grouped = 1;               // 2026-12-15 (iteration 239): was models.flag0 (ModelCacheState::grouped)
    selection = 0;
    screensActive = 0;
    bigText = 0;
    rankText = 0;
    text1390c0 = 0;
    smallText = 0;
    text = 0;
    menuItems = 0;
    sprite1390d8 = 0;
    sprite1390dc = 0;
    sprite1390e0 = 0;
    sprite1390e4 = 0;
    sprite1390e8 = 0;
    remoteRecords = 0;
    background = 0;
    video = 0;
    cursorWidth = cursorHeight = 24.0f;
    g_game = this;                // 2026-12-15 (iteration 241): was `DAT_0056b0c8 = (GameView*)this;`
    musicSet = 0;
    nextMusicSet = 0;
    fadeState = 2;
    fadeStart = 0;
    defaultMusicVolume = 100;
    dialogChoice = 1;
    unk0 = 0;
    save = new SaveGame;
    replayStore = new ReplayFiles;
    if (g_sessionScores) {
        remoteRecords = new RecordTable;
    }
}

// FUNCTION: RALLYTROPHY 0x430700
// SYMBOL: ??0MenuLabel@@QAE@XZ
// MenuLabel's inline constructor out of line for the vector iterators (folded with the other std::string-only ones).
typedef void Generated_430700();

// FUNCTION: RALLYTROPHY 0x430720
// SYMBOL: ??1MenuLabel@@QAE@XZ
typedef void Generated_430720();

// FUNCTION: RALLYTROPHY 0x430760
Game::~Game()
{
    DeleteTextRenderers();
    ReleaseFrontEnd();
    delete remoteRecords;
    g_game = 0;
    delete save;
    delete replayStore;
}

// FUNCTION: RALLYTROPHY 0x4309b0
void Game::SaveHighscores()
{
    records.Save("data/highscores/highscores.hs");
}

// ---- Group G2 ----

// Private layout view used only by this source group; rallytrophy.h owns Game's declaration.
// 2026-12-15 (iteration 241): 0x432aa0 is Game::StartMusic (G5_beginFrame below). Old text:
#if 0
extern "C" void __fastcall FUN_00432aa0(Game*);
#endif
// 2026-12-15 (iteration 240): 0x432b00 is Game::StopMusic (G5_endFrame below; the callers pass the Game in ecx). Old text:
#if 0
extern "C" void __fastcall FUN_00432b00(Game*);
#endif
extern "C" void __fastcall ReleaseMenus(Game*);
extern "C" void __fastcall RunCredits(Game*);
// 2026-12-15 (iteration 235): the font ctor / dtor stand-ins are WrappedGlyphFont::WrappedGlyphFont / ~WrappedGlyphFont (unused here now):
#if 0
extern "C" void __fastcall FUN_004a9520(void*, void*, const char*, float, float);
extern "C" void __fastcall FUN_004a95d0(void*);
#endif
extern int DAT_00501460;
extern int g_damageEnabled;  // 0x50145c
extern int DAT_00508bdc;
extern float g_cpuGapsNovice, g_cpuGapsIntermediate, g_cpuGapsExpert, g_resetTimeAir, g_resetTimeJam, g_resetTimeOutOfTrack, g_resetTimeIllegal1, g_resetTimeIllegal2;  // 0x50150c, 0x501510, 0x501514, 0x501518, 0x50151c, 0x501520, 0x501524, 0x501528
extern const ConfigKey G9_GameIniKeys[12];
extern "C" void fun_0049a550();
extern "C" void fun_0049a4f0();
extern "C" void fun_0049a580();
extern "C" void fun_0049a5a0();
extern "C" void __fastcall FUN_004af120(void*);
extern "C" void __fastcall FUN_004adf50(void*);

// FUNCTION: RALLYTROPHY 0x4309d0
// while(1){if(DAT_0057b9f4) goto cleanup;..} loop with the audio tail written out in each of cases 0-2 (no goto).
// History: analysis/history/unk_4303e0.md
void Game::Run() {
    Config config;
    config.Define(G9_GameIniKeys, 12);
    config.Load("data/settings/game.ini", true, false, 0);
    // 2026-12-16 (iteration 246): was `screen59e4.numCars = ...` (GameScreen59E4 is StageScreen, numCars = count 0x23c)
    screen59e4.count = config.GetInt("NumberOfCars");
    trackSelect.rallyCount = config.GetInt("NumberOfTracks");
    torqueMultiplier = config.GetFloat("TorqueMultiplier");
    defaultMusicVolume = config.GetInt("DefaultMusicVolume");
    g_resetTimeAir = config.GetFloat("ResetTimeAir");
    g_resetTimeJam = config.GetFloat("ResetTimeJam");
    g_resetTimeOutOfTrack = config.GetFloat("ResetTimeOutOfTrack");
    g_resetTimeIllegal1 = config.GetFloat("ResetTimeIllegal1");
    g_resetTimeIllegal2 = config.GetFloat("ResetTimeIllegal2");
    g_cpuGapsNovice = config.GetFloat("CPUGapsNovice");
    g_cpuGapsIntermediate = config.GetFloat("CPUGapsIntermediate");
    g_cpuGapsExpert = config.GetFloat("CPUGapsExpert");
    config.Close();
    records.LoadRecords("data/highscores/highscores.hs");
    CreateTextRenderers();
    CreateUiResources();
    BuildFrontEnd();
    if (video)
        ((RaceMode*)video)->RaceMode::Lock();
    menu.ApplyDetailSettings(0);
    StartMusic();
    while (1) {
        if (g_quitRequested) goto G2_cleanup;
        int state = RunMainMenu();
        DAT_00501460 = 0;
        if ((unsigned int)state <= 6) {
            switch (state) {
            case 0:
                SaveProgressFile("data/options.cfg"); g_arcadeMode = 0; g_damageEnabled = 1; g_dataCorrupted = 0;
                StartRace(); g_relayRace = 0;
                FUN_004af120(&textures1);
                FUN_004af120(&textures2);
                FUN_004adf50(&models);
                break;
            case 1:
                g_relayRace = 0; SaveProgressFile("data/options.cfg"); g_arcadeMode = 1; g_damageEnabled = 0; g_dataCorrupted = 0;
                // 2026-12-18 (iteration 269): was FUN_00433bc0() (previous text: commit 403cd46).
                RunArcade();
                FUN_004af120(&textures1);
                FUN_004af120(&textures2);
                FUN_004adf50(&models);
                break;
            case 4:
                g_relayRace = 0; SaveProgressFile("data/options.cfg"); g_arcadeMode = 0; g_damageEnabled = 1; g_dataCorrupted = 0;
                RunReplays();
                FUN_004af120(&textures1);
                FUN_004af120(&textures2);
                FUN_004adf50(&models);
                break;
            case 3: RunHighscores(); break;
            case 5: StopMusic(); RunCredits(this); SwitchMusic(0, 0); break;
            case 6: if (DAT_00508bdc) RunDemo(); else goto G2_cleanup; break;
            case 2: RunOptionsMenu(); break;
            }
        }
    }
G2_cleanup:
    StopMusic();
    records.Save("data/highscores/highscores.hs");
    ReleaseMenus(this);
    ReleaseFrontEnd();
    DeleteTextRenderers();
}

// FUNCTION: RALLYTROPHY 0x430eb0
// 2026-12-15 (iteration 235): the fonts are WrappedGlyphFont*, so `delete` calls ~WrappedGlyphFont 0x4a95d0 (was
// `p = bigText; if (p) { FUN_004a95d0(p); ::operator delete(p); }` per font through a void* p).
void Game::DeleteTextRenderers() {
    delete bigText;
    delete rankText;
    delete text1390c0;
    delete smallText;
    delete text;
    bigText = 0;
    rankText = 0;
    text1390c0 = 0;
    smallText = 0;
    text = 0;
}

// ---- Group G3 ----

// Label layout constants (separate .rdata objects; the original multiplies const * scale).
static float G3_firstY = 262.0f;         // 0x4f75d8
static float G3_step = 42.0f;            // 0x4f75dc
static float G3_textX = 54.0f;           // 0x4f75e0
static float G3_backY = 610.0f;          // 0x4f75ec

// Sets all four components of a colour quad (four consecutive stores through the pointer).
static inline void G3_Quad(float* v, float f)
{
    v[0] = f;
    v[1] = f;
    v[2] = f;
    v[3] = f;
}

// fakematch: the four line sprites' quads are open-coded while the later three go through G3_Quad (and only the
// first Setup goes through G3_Setup); this mix reproduces the original's inlining decisions for the string code.
#define G3_QUADM(v, f) do { float* q_ = (v); q_[0] = (f); q_[1] = (f); q_[2] = (f); q_[3] = (f); } while (0)

static inline void G3_Setup(MenuScreen* screen, Game* game)
{
    screen->Setup(game);
}

// FUNCTION: RALLYTROPHY 0x430f60
// Plain std::string code (labels[i].text = ..., name += ...); style stores go through this->sprite->field, colour
// quads via a float* helper. Builds the front-end once: background image, line sprites, cursor, the seven main-menu
// labels, the embedded screens' Setup, and a random background video data/video/menu<1..11>.bik.
// Inline budget: 8 open-coded colour quads + 1 wrapped Setup call + SetX is what keeps this exact.
// History: analysis/history/unk_4303e0.md
void Game::BuildFrontEnd()
{
    if (screensActive != 0) {
        return;
    }
    float xs = g_renderDevice->GetWidth() * 0.0009765625f;
    screensActive = 1;
    float ys = g_renderDevice->GetHeight() * 0.0013020834f;
    background = new LoadingScreen(g_renderDevice, "data/menu/ImageMainMenu.tga", 1, 1); // 2026-12-16 (iteration 246): was OverlayImage / SetGrid
    background->SetBlend(5, 6);
    sprite1390dc = new Sprite("linemain");
    sprite1390e0 = new Sprite("linequit");
    sprite1390e4 = new Sprite("lineselect");
    sprite1390e8 = new Sprite("linelong");
    sprite1390dc->texture = new Texture("data/menu/linemain.tga", 0x841, 1);
    sprite1390e0->texture = new Texture("data/menu/linequit.tga", 0x841, 1);
    sprite1390e4->texture = new Texture("data/menu/lineselect.tga", 0x841, 1);
    sprite1390e8->texture = new Texture("data/menu/linelong.tga", 0x841, 1);
    sprite1390dc->texture->Upload(g_renderDevice);
    sprite1390e0->texture->Upload(g_renderDevice);
    sprite1390e4->texture->Upload(g_renderDevice);
    sprite1390e8->texture->Upload(g_renderDevice);
    sprite1390dc->unk9c = 2;
    sprite1390dc->unk98 = 15;
    G3_QUADM(sprite1390dc->unk60, 1.0f);
    sprite1390dc->unk18 = 5;
    sprite1390dc->unk1c = 6;
    G3_QUADM(sprite1390dc->unk40, 1.0f);
    sprite1390dc->unk24 = 2;
    sprite1390e0->unk9c = 2;
    sprite1390e0->unk98 = 15;
    G3_QUADM(sprite1390e0->unk60, 1.0f);
    sprite1390e0->unk18 = 5;
    sprite1390e0->unk1c = 6;
    G3_QUADM(sprite1390e0->unk40, 1.0f);
    sprite1390e0->unk24 = 2;
    sprite1390e4->unk9c = 2;
    sprite1390e4->unk98 = 15;
    G3_QUADM(sprite1390e4->unk60, 1.0f);
    sprite1390e4->unk18 = 5;
    sprite1390e4->unk1c = 6;
    G3_QUADM(sprite1390e4->unk40, 1.0f);
    sprite1390e4->unk24 = 2;
    sprite1390e8->unk9c = 2;
    sprite1390e8->unk98 = 15;
    G3_QUADM(sprite1390e8->unk60, 1.0f);
    sprite1390e8->unk18 = 5;
    sprite1390e8->unk1c = 6;
    G3_QUADM(sprite1390e8->unk40, 1.0f);
    sprite1390e8->unk24 = 2;
    sprite1390ec = new Sprite();
    sprite1390ec->texture = new Texture("data/menu/linebox.tga", 0x841, 0);
    sprite1390ec->texture->Upload(g_renderDevice);
    sprite1390ec->unk9c = 2;
    sprite1390ec->unk98 = 15;
    sprite1390ec->unk18 = 5;
    G3_Quad(sprite1390ec->unk60, 1.0f);
    sprite1390ec->unk1c = 6;
    G3_Quad(sprite1390ec->unk40, 1.0f);
    sprite1390ec->unk24 = 2;
    sprite1390f0 = new Sprite();
    sprite1390f0->texture = new Texture("data/menu/lineloadsave.tga", 0x841, 0);
    sprite1390f0->texture->Upload(g_renderDevice);
    sprite1390f0->unk9c = 2;
    sprite1390f0->unk98 = 15;
    sprite1390f0->unk18 = 5;
    G3_Quad(sprite1390f0->unk60, 1.0f);
    sprite1390f0->unk1c = 6;
    G3_Quad(sprite1390f0->unk40, 1.0f);
    sprite1390f0->unk24 = 2;
    sprite1390d8 = new Sprite("MouseCursor");
    sprite1390d8->texture = new Texture("data/menu/MouseCursor.tga", 0x41, 1);
    sprite1390d8->texture->Upload(g_renderDevice);
    sprite1390d8->unk9c = 2;
    sprite1390d8->unk98 = 15;
    sprite1390d8->unk18 = 5;
    G3_Quad(sprite1390d8->unk60, 1.0f);
    sprite1390d8->unk1c = 6;
    G3_Quad(sprite1390d8->unk40, 1.0f);
    sprite1390d8->unk24 = 2;
    labels[0].text = GetText(0x29);
    labels[1].text = GetText(0x2a);
    labels[2].text = GetText(0x2c);
    labels[3].text = GetText(0x2d);
    labels[4].text = GetText(0x19e);
    labels[5].text = GetText(0x2f);
    labels[6].text = GetText(0x30);
    float y = G3_firstY * ys;
    for (int i = 0; i < 7; i++) {
        labels[i].unk20 = -1;
        labels[i].height = (float)smallText->lineHeight;
        labels[i].width = smallText->GetWidth(labels[i].text.c_str(), 1);
        labels[i].SetX(G3_textX * xs);
        labels[i].y = y;
        y += G3_step * ys;
    }
    labels[6].y = G3_backY * ys;
    G3_Setup(&menu, this);
    if (!g_networkGame) {
        ((MenuScreen*)&screen2dd4)->Setup(this);
    }
    ((MenuScreen*)&lobby)->Setup(this);
    ((MenuScreen*)&playerName)->Setup(this);
    if (!g_networkGame) {
        ((MenuScreen*)&screen11a4)->Setup(this);
        ((MenuScreen*)&screen1e9c)->Setup(this);
        ((MenuScreen*)&screen24fc)->Setup(this);
        ((MenuScreen*)&replays)->Setup(this);
        ((MenuScreen*)&slots)->Setup(this);
    }
    std::string name("data/video/menu");
    char number[8];
    itoa(rand() % 11 + 1, number, 10);
    name += number;
    name += ".bik";
    video = new BinkVideo(name.c_str(), g_renderDevice, 0);
    unk139890 = 0;
    LoadMainMenuLayout();
}

// ---- Group G4 ----

// A point whose copy constructor is out of line (0x424300), and the HUD rectangle taking it by value (0x4390a0).
// 2026-12-15 (iteration 203): G4_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): G4_Rect is HudRectNew in include/hud_prims.h.

// std::string::assign(const char*) as the original expands it: _Grow inline with max_size() and _Tidy() as calls,
// _Eos expanded. The view has the layout of std::string (allocator, _Ptr, _Len, _Res).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-24 (iteration 336): G4_Str is a real std::string now. Previous lines: commit f36ec135.

ConfigKey g_mainMenuKeys[14] = {   // 0x4f7618
    { "RallyText_UpperLeft", CONFIG_VECTOR2 },
    { "RallyText_LowerRight", CONFIG_VECTOR2 },
    { "ArcadeText_UpperLeft", CONFIG_VECTOR2 },
    { "ArcadeText_LowerRight", CONFIG_VECTOR2 },
    { "NetworkText_UpperLeft", CONFIG_VECTOR2 },
    { "NetworkText_LowerRight", CONFIG_VECTOR2 },
    { "OptionsText_UpperLeft", CONFIG_VECTOR2 },
    { "OptionsText_LowerRight", CONFIG_VECTOR2 },
    { "HighScoreText_UpperLeft", CONFIG_VECTOR2 },
    { "HighScoreText_LowerRight", CONFIG_VECTOR2 },
    { "ReplayText_UpperLeft", CONFIG_VECTOR2 },
    { "ReplayText_LowerRight", CONFIG_VECTOR2 },
    { "QuitText_UpperLeft", CONFIG_VECTOR2 },
    { "QuitText_LowerRight", CONFIG_VECTOR2 },
};
ConfigKey g_soundsKeys[128] = {   // 0x4f76e8
    { "Sfx00File", CONFIG_STRING },
    { "Sfx00Height", CONFIG_FLOAT },
    { "Sfx00Volume", CONFIG_INT },
    { "Sfx00Attenuation", CONFIG_VECTOR2 },
    { "Sfx01File", CONFIG_STRING },
    { "Sfx01Height", CONFIG_FLOAT },
    { "Sfx01Volume", CONFIG_INT },
    { "Sfx01Attenuation", CONFIG_VECTOR2 },
    { "Sfx02File", CONFIG_STRING },
    { "Sfx02Height", CONFIG_FLOAT },
    { "Sfx02Volume", CONFIG_INT },
    { "Sfx02Attenuation", CONFIG_VECTOR2 },
    { "Sfx03File", CONFIG_STRING },
    { "Sfx03Height", CONFIG_FLOAT },
    { "Sfx03Volume", CONFIG_INT },
    { "Sfx03Attenuation", CONFIG_VECTOR2 },
    { "Sfx04File", CONFIG_STRING },
    { "Sfx04Height", CONFIG_FLOAT },
    { "Sfx04Volume", CONFIG_INT },
    { "Sfx04Attenuation", CONFIG_VECTOR2 },
    { "Sfx05File", CONFIG_STRING },
    { "Sfx05Height", CONFIG_FLOAT },
    { "Sfx05Volume", CONFIG_INT },
    { "Sfx05Attenuation", CONFIG_VECTOR2 },
    { "Sfx06File", CONFIG_STRING },
    { "Sfx06Height", CONFIG_FLOAT },
    { "Sfx06Volume", CONFIG_INT },
    { "Sfx06Attenuation", CONFIG_VECTOR2 },
    { "Sfx07File", CONFIG_STRING },
    { "Sfx07Height", CONFIG_FLOAT },
    { "Sfx07Volume", CONFIG_INT },
    { "Sfx07Attenuation", CONFIG_VECTOR2 },
    { "Sfx08File", CONFIG_STRING },
    { "Sfx08Height", CONFIG_FLOAT },
    { "Sfx08Volume", CONFIG_INT },
    { "Sfx08Attenuation", CONFIG_VECTOR2 },
    { "Sfx09File", CONFIG_STRING },
    { "Sfx09Height", CONFIG_FLOAT },
    { "Sfx09Volume", CONFIG_INT },
    { "Sfx09Attenuation", CONFIG_VECTOR2 },
    { "Sfx10File", CONFIG_STRING },
    { "Sfx10Height", CONFIG_FLOAT },
    { "Sfx10Volume", CONFIG_INT },
    { "Sfx10Attenuation", CONFIG_VECTOR2 },
    { "Sfx11File", CONFIG_STRING },
    { "Sfx11Height", CONFIG_FLOAT },
    { "Sfx11Volume", CONFIG_INT },
    { "Sfx11Attenuation", CONFIG_VECTOR2 },
    { "Sfx12File", CONFIG_STRING },
    { "Sfx12Height", CONFIG_FLOAT },
    { "Sfx12Volume", CONFIG_INT },
    { "Sfx12Attenuation", CONFIG_VECTOR2 },
    { "Sfx13File", CONFIG_STRING },
    { "Sfx13Height", CONFIG_FLOAT },
    { "Sfx13Volume", CONFIG_INT },
    { "Sfx13Attenuation", CONFIG_VECTOR2 },
    { "Sfx14File", CONFIG_STRING },
    { "Sfx14Height", CONFIG_FLOAT },
    { "Sfx14Volume", CONFIG_INT },
    { "Sfx14Attenuation", CONFIG_VECTOR2 },
    { "Sfx15File", CONFIG_STRING },
    { "Sfx15Height", CONFIG_FLOAT },
    { "Sfx15Volume", CONFIG_INT },
    { "Sfx15Attenuation", CONFIG_VECTOR2 },
    { "Sfx16File", CONFIG_STRING },
    { "Sfx16Height", CONFIG_FLOAT },
    { "Sfx16Volume", CONFIG_INT },
    { "Sfx16Attenuation", CONFIG_VECTOR2 },
    { "Sfx17File", CONFIG_STRING },
    { "Sfx17Height", CONFIG_FLOAT },
    { "Sfx17Volume", CONFIG_INT },
    { "Sfx17Attenuation", CONFIG_VECTOR2 },
    { "Sfx18File", CONFIG_STRING },
    { "Sfx18Height", CONFIG_FLOAT },
    { "Sfx18Volume", CONFIG_INT },
    { "Sfx18Attenuation", CONFIG_VECTOR2 },
    { "Sfx19File", CONFIG_STRING },
    { "Sfx19Height", CONFIG_FLOAT },
    { "Sfx19Volume", CONFIG_INT },
    { "Sfx19Attenuation", CONFIG_VECTOR2 },
    { "Sfx20File", CONFIG_STRING },
    { "Sfx20Height", CONFIG_FLOAT },
    { "Sfx20Volume", CONFIG_INT },
    { "Sfx20Attenuation", CONFIG_VECTOR2 },
    { "Sfx21File", CONFIG_STRING },
    { "Sfx21Height", CONFIG_FLOAT },
    { "Sfx21Volume", CONFIG_INT },
    { "Sfx21Attenuation", CONFIG_VECTOR2 },
    { "Sfx22File", CONFIG_STRING },
    { "Sfx22Height", CONFIG_FLOAT },
    { "Sfx22Volume", CONFIG_INT },
    { "Sfx22Attenuation", CONFIG_VECTOR2 },
    { "Sfx23File", CONFIG_STRING },
    { "Sfx23Height", CONFIG_FLOAT },
    { "Sfx23Volume", CONFIG_INT },
    { "Sfx23Attenuation", CONFIG_VECTOR2 },
    { "Sfx24File", CONFIG_STRING },
    { "Sfx24Height", CONFIG_FLOAT },
    { "Sfx24Volume", CONFIG_INT },
    { "Sfx24Attenuation", CONFIG_VECTOR2 },
    { "Sfx25File", CONFIG_STRING },
    { "Sfx25Height", CONFIG_FLOAT },
    { "Sfx25Volume", CONFIG_INT },
    { "Sfx25Attenuation", CONFIG_VECTOR2 },
    { "Sfx26File", CONFIG_STRING },
    { "Sfx26Height", CONFIG_FLOAT },
    { "Sfx26Volume", CONFIG_INT },
    { "Sfx26Attenuation", CONFIG_VECTOR2 },
    { "Sfx27File", CONFIG_STRING },
    { "Sfx27Height", CONFIG_FLOAT },
    { "Sfx27Volume", CONFIG_INT },
    { "Sfx27Attenuation", CONFIG_VECTOR2 },
    { "Sfx28File", CONFIG_STRING },
    { "Sfx28Height", CONFIG_FLOAT },
    { "Sfx28Volume", CONFIG_INT },
    { "Sfx28Attenuation", CONFIG_VECTOR2 },
    { "Sfx29File", CONFIG_STRING },
    { "Sfx29Height", CONFIG_FLOAT },
    { "Sfx29Volume", CONFIG_INT },
    { "Sfx29Attenuation", CONFIG_VECTOR2 },
    { "Sfx30File", CONFIG_STRING },
    { "Sfx30Height", CONFIG_FLOAT },
    { "Sfx30Volume", CONFIG_INT },
    { "Sfx30Attenuation", CONFIG_VECTOR2 },
    { "Sfx31File", CONFIG_STRING },
    { "Sfx31Height", CONFIG_FLOAT },
    { "Sfx31Volume", CONFIG_INT },
    { "Sfx31Attenuation", CONFIG_VECTOR2 },
};
MusicSet g_musicSets[14] = {   // 0x4f7ae8
    { 1, 0, { "data/music/menu.mp3", "" } },
    { 1, 0, { "data/music/replay.mp3", "" } },
    { 1, 0, { "data/music/credits.mp3", "" } },
    { 1, 0, { "data/music/loader.mp3", "" } },
    { 2, 0, { "data/music/tr1_1.mp3", "data/music/tr1_2.mp3" } },
    { 2, 0, { "data/music/tr2_1.mp3", "data/music/tr2_2.mp3" } },
    { 2, 0, { "data/music/tr3_1.mp3", "data/music/tr3_2.mp3" } },
    { 2, 0, { "data/music/tr4_1.mp3", "data/music/tr4_2.mp3" } },
    { 2, 0, { "data/music/tr5_1.mp3", "data/music/tr5_2.mp3" } },
    { 1, 0, { "data/music/tr1_a.mp3", "" } },
    { 1, 0, { "data/music/tr2_a.mp3", "" } },
    { 1, 0, { "data/music/tr3_a.mp3", "" } },
    { 1, 0, { "data/music/tr4_a.mp3", "" } },
    { 1, 0, { "data/music/tr5_a.mp3", "" } },
};
int g_opponentCarClasses[3][5] = {   // 0x4f7bc8
    { 1, 3, 7, 5, 1 },
    { 3, 9, 15, 17, 13 },
    { 21, 19, 17, 11, 13 },
};
int g_arcadeTyreDynamics[5][2] = {   // 0x4f7c08
    { 1, 1 },
    { 1, 3 },
    { 0, 0 },
    { 4, 4 },
    { 1, 1 },
};
struct G8_Opponent {
    const char* name;
    int icon;
};
G8_Opponent g_opponents[3][5] = {   // 0x4f7c30
    { { "P. Svensson", 28 },
      { "C. Keeling", 14 },
      { "M. Schubert", 3 },
      { "J. H\344rm\344", 11 },
      { "N. Kritidis", 15 } },
    { { "P. McGuire", 14 },
      { "H. Beck", 29 },
      { "T. Weidemann", 13 },
      { "S. Gonzales", 27 },
      { "M. Kautoro", 18 } },
    { { "R. Miettinen", 11 },
      { "S. Ribienski", 13 },
      { "A. Mayer", 12 },
      { "H. Koppinen", 11 },
      { "U. Aureli", 16 } },
};
// The key names are patched in place with the record number (two digits at offsets 3 and 4).
static char G4_fileKey[] = "Sfx00File";
static char G4_heightKey[] = "Sfx00Height";
static char G4_volumeKey[] = "Sfx00Volume";
static char G4_attenuationKey[] = "Sfx00Attenuation";

// Sets all four components of a colour/scale quad of a sprite (inline in the original: four consecutive stores).
static inline void G4_Quad(float* v, float f)
{
    v[0] = f;
    v[1] = f;
    v[2] = f;
    v[3] = f;
}


// FUNCTION: RALLYTROPHY 0x431c50
void Game::ReleaseFrontEnd()
{
    if (screensActive) {
        screensActive = 0;
        ((MenuScreen*)&menu)->Release();
        if (!g_networkGame) {
            ((MenuScreen*)&screen2dd4)->Release();
        }
        ((MenuScreen*)&lobby)->Release();
        ((MenuScreen*)&playerName)->Release();
        if (!g_networkGame) {
            ((MenuScreen*)&screen11a4)->Release();
            ((MenuScreen*)&screen1e9c)->Release();
            ((MenuScreen*)&screen24fc)->Release();
            ((MenuScreen*)&replays)->Release();
            ((MenuScreen*)&slots)->Release();
        }
        if (sprite1390d8) {
            delete sprite1390d8->texture;
        }
        delete sprite1390d8;
        delete background;
        delete video;
        if (sprite1390dc) {
            delete sprite1390dc->texture;
        }
        if (sprite1390e0) {
            delete sprite1390e0->texture;
        }
        if (sprite1390e4) {
            delete sprite1390e4->texture;
        }
        if (sprite1390e8) {
            delete sprite1390e8->texture;
        }
        Sprite* a = sprite1390ec;
        if (a) {
            delete a->texture;
        }
        Sprite* b = sprite1390f0;
        if (b) {
            delete b->texture;
        }
        delete sprite1390dc;
        delete sprite1390e0;
        delete sprite1390e4;
        delete sprite1390e8;
        delete a;
        delete b;
        sprite1390dc = 0;
        sprite1390e0 = 0;
        sprite1390e4 = 0;
        sprite1390e8 = 0;
        sprite1390ec = 0;
        sprite1390f0 = 0;
        background = 0;
        video = 0;
        for (unsigned int i = 0; i < rects.size(); i++) {
            UIRect* rect = rects[i];
            delete rect;
        }
        rects.resize(0);
    }
}

// FUNCTION: RALLYTROPHY 0x431f40
// Keep the record alias local to each iteration to reproduce the original instruction schedule.
void Game::CreateUiResources()
{
    menuItems = new Sprite("MenuItems");
    menuItems->texture = new Texture("data/menu/MenuItems.tga", 0x41, 1);
    menuItems->texture->Upload(g_renderDevice);
    menuItems->unk9c = 2;
    menuItems->unk98 = 0xf;
    menuItems->unk18 = 5;
    G4_Quad(menuItems->unk60, 1.0f);
    menuItems->unk1c = 6;
    G4_Quad(menuItems->unk40, 1.0f);
    menuItems->unk24 = 2;

    Sprite* pace = new Sprite();
    pace->texture = new Texture("data/global/overlay/pacenotes.tga", 0x41, 1);
    pace->texture->Upload(g_renderDevice);
    G4_Quad(pace->unk60, 1.0f);
    pace->unk9c = 2;
    pace->unk98 = 0xf;
    G4_Quad(pace->unk40, 1.0f);
    pace->unk18 = 5;
    pace->unk1c = 6;
    pace->unk24 = 4;
    paceNotes = pace;

    flags = new Sprite();
    flags->texture = new Texture("data/extras/Flags.tga", 0x45, 1);
    flags->texture->Upload(g_renderDevice);
    flags->unk9c = 2;
    flags->unk98 = 0xf;
    flags->unk18 = 5;
    G4_Quad(flags->unk60, 1.0f);
    flags->unk1c = 6;
    G4_Quad(flags->unk40, 1.0f);
    flags->unk24 = 2;

    sureBox = new Sprite();
    sureBox->texture = new Texture("data/menu/surebox.tga", 0x841, 1);
    sureBox->texture->Upload(g_renderDevice);
    sureBox->unk9c = 2;
    sureBox->unk98 = 0xf;
    sureBox->unk18 = 5;
    G4_Quad(sureBox->unk60, 1.0f);
    sureBox->unk1c = 6;
    G4_Quad(sureBox->unk40, 1.0f);
    sureBox->unk24 = 2;

    Pair p1;
    HudPoint p2;
    p1.x = 420.0f;
    p2.x = 512.0f;
    p1.y = 385.0f;
    p2.y = 427.0f;
    yesRect = (UIRect*)new A_Rect(p1, p2);
    p1.x = 512.0f;
    p2.x = 604.0f;
    noRect = (UIRect*)new A_Rect(p1, p2);

    Config config;
    config.Define(g_soundsKeys, 0x80);
    config.Load("data/soundfx/3dsounds.ini", true, false, 0);
    for (int i = 0; i < 32; i++) {
        SfxRecord& record = sfx[i];
        int tens = '0' + i / 10;
        int ones = '0' + i % 10;
        G4_fileKey[3] = tens;
        G4_heightKey[3] = tens;
        G4_volumeKey[3] = tens;
        G4_attenuationKey[3] = tens;
        G4_fileKey[4] = ones;
        G4_heightKey[4] = ones;
        G4_volumeKey[4] = ones;
        G4_attenuationKey[4] = ones;
        record.file = config.GetString(G4_fileKey);
        record.height = config.GetFloat(G4_heightKey);
        record.volume = config.GetInt(G4_volumeKey);
        const ConfigVector2& att = config.GetVector2(G4_attenuationKey);
        record.attenuation[0] = att.values[0];
        record.attenuation[1] = att.values[1];
    }
    config.Close();

    SoundSource* source = &soundMove;
    source->SetSample(g_soundSystem->LoadSample("data/soundfx/click.wav"));
    source->SetVolume(0);
    source = &soundSelect;
    source->SetSample(g_soundSystem->LoadSample("data/soundfx/clickselect.wav"));
    source->SetVolume(0);
    source = &soundBack;
    source->SetSample(g_soundSystem->LoadSample("data/soundfx/clickback.wav"));
    source->SetVolume(0);
    source = &soundLimit;
    source->SetSample(g_soundSystem->LoadSample("data/soundfx/clickillegal.wav"));
    source->SetVolume(0);

    ((MenuScreen*)&trackSelect)->Setup(this);
    ((MenuScreen*)&screen59e4)->Setup(this);

    meters = new Sprite();
    meters->texture = new Texture("data/global/overlay/overlayMetersDis.tga", 0x45, 1);
    meters->texture->Upload(g_renderDevice);
    meters->unk18 = 5;
    meters->unk1c = 6;
    meters->unk20 = 2;
    meters->unk24 = 2;
    meters->unk98 = 0xf;
    G4_Quad(meters->unk60, 1.0f);
    G4_Quad(meters->unk40, 1.0f);
    meters->unk9c = 2;

    indicators = new Sprite();
    indicators->texture = new Texture("data/global/overlay/overlayIndicators.tga", 0x45, 1);
    indicators->texture->Upload(g_renderDevice);
    indicators->unk18 = 5;
    indicators->unk1c = 6;
    indicators->unk20 = 2;
    indicators->unk24 = 2;
    indicators->unk98 = 0xf;
    G4_Quad(indicators->unk60, 0.0f);
    G4_Quad(indicators->unk40, 1.0f);
    indicators->unk9c = 2;

    gearFonts = new Sprite();
    gearFonts->texture = new Texture("data/global/overlay/overlayGearFonts.tga", 0x45, 1);
    gearFonts->texture->Upload(g_renderDevice);
    gearFonts->unk18 = 5;
    gearFonts->unk1c = 6;
    gearFonts->unk20 = 2;
    gearFonts->unk24 = 2;
    gearFonts->unk98 = 0xf;
    G4_Quad(gearFonts->unk60, 0.0f);
    G4_Quad(gearFonts->unk40, 1.0f);
    gearFonts->unk9c = 2;

    service.LoadTextures(this);
}

// ---- Group G5 ----

extern int g_ingameMusicVolume, g_menuMusicVolume;  // 0x501444, 0x501448
extern int g_effectsVolume;  // 0x50143c
class G5_Releaseable { public: virtual void Release(int); };

extern "C" void __fastcall ReleaseMenus(Game*);
#pragma comment(linker, "/alternatename:?ReleaseMenus@G9_Game@@QAEXXZ=@ReleaseMenus@4")

// FUNCTION: RALLYTROPHY 0x4327d0
// SYMBOL: @ReleaseMenus@4
// Frees the menu sprites and hit rectangles, stops and releases the four menu sounds, then unloads the screens.
void __fastcall ReleaseMenus(Game* self)
{
    if (self->menuItems) delete self->menuItems->texture;
    delete self->menuItems;
    self->menuItems = 0;
    if (self->flags) delete self->flags->texture;
    delete self->flags;
    if (self->sureBox) delete self->sureBox->texture;
    delete self->sureBox;
    delete self->paceNotes->texture;
    delete self->paceNotes;
    delete self->yesRect;
    delete self->noRect;
    delete self->meters->texture;
    delete self->meters;
    delete self->indicators->texture;
    delete self->indicators;
    delete self->gearFonts->texture;
    delete self->gearFonts;
    g_soundSystem->Stop(&self->soundMove);
    g_soundSystem->Stop(&self->soundSelect);
    g_soundSystem->Stop(&self->soundBack);
    g_soundSystem->Stop(&self->soundLimit);
    g_soundSystem->ReleaseSample(self->soundMove.sample);
    g_soundSystem->ReleaseSample(self->soundSelect.sample);
    g_soundSystem->ReleaseSample(self->soundBack.sample);
    g_soundSystem->ReleaseSample(self->soundLimit.sample);
    self->trackSelect.Release();
    self->screen59e4.Release();
    self->service.UnloadTextures();
}

// FUNCTION: RALLYTROPHY 0x4329e0
// 2026-12-16 (iteration 248): was `HudPoint* MenuGame::GetScale()` through `Game* g = (Game*)this;` (MenuGame is Game).
HudPoint* Game::GetScale()
{
    scale.x = 1.0f;
    scale.y = 1.0f;
    return &scale;
}

// FUNCTION: RALLYTROPHY 0x432a00
// 2026-12-15 (iteration 241): was `void* GameView::GetMenuItems() { return ((Game*)this)->menuItems; }` (GameView is this class).
// 2026-12-19 (iteration 277): returns the Sprite (previous line `void* Game::GetMenuItems() { return menuItems; }`: commit f85f30c).
Sprite* Game::GetMenuItems() { return menuItems; }

// FUNCTION: RALLYTROPHY 0x432a10
// 2026-12-16 (iteration 248): was `void MenuGame::UpdateVideo()` through `Game* g = (Game*)this;`.
void Game::UpdateVideo()
{
    if (unk139890 == 0 && video != 0 && video->Update() == -1)
        unk139890 = 1;
}

// FUNCTION: RALLYTROPHY 0x432a40
// 2026-12-16 (iteration 248): was `void MenuGame::RenderVideo()` with `BinkVideo* video = ((Game*)this)->video;`.
void Game::RenderVideo()
{
    if (video) video->Render(g_renderDevice);
}

// FUNCTION: RALLYTROPHY 0x432a60
// fakematch (resolved 2026-12-24, iteration 338): the volatile parameter is not needed when the reads are not named first. Previous lines: commit 4b5812f9.
void Game::DrawVideo(int flag)
{
    int a = 2, b = 1;
    if (flag) {
        a = 5;
        b = 6;
    }
    background->SetBlend(a, b);
    background->Draw(g_renderDevice, 0);
}
// 2026-12-16 (iteration 248): defined on Game (MenuGame is Game); the MenuGame form was:
#if 0
void MenuGame::DrawVideo(volatile int flag)
{
    int f = flag;
    int a = 2, b = 1;
    if (f) { a = 5; b = 6; }
    LoadingScreen* renderer = ((Game*)this)->background; // 2026-12-16 (iteration 246): was OverlayImage / SetGrid
    renderer->SetBlend(a, b);
    renderer->Draw(DAT_0056b0ac, 0);
}
#endif

// FUNCTION: RALLYTROPHY 0x432aa0
// History: analysis/history/unk_4303e0.md
// 2026-12-15 (iteration 241): was `void __fastcall G5_beginFrame(GameView* self)` (fields through `Game* g = (Game*)self;`): a Game member,
// called with the Game in ecx (the extern "C" FUN_00432aa0 stand-in). Starts the menu music: set 0, track 0, volume 0.
void Game::StartMusic()
{
    int zero = 0;
    musicSet = zero;
    nextMusicSet = zero;
    fadeState = zero;
    fadeStart = timeGetTime();
    musicVolume = zero;
    if (g_soundSystem != 0) {
        g_soundSystem->OpenStream(g_musicSets[0].tracks[0]);
        g_soundSystem->StartStream();
        g_soundSystem->SetStreamVolume(0);
    }
}

// FUNCTION: RALLYTROPHY 0x432b00
// 2026-12-15 (iteration 240): was `void __fastcall G5_endFrame(GameView* self)` (fields through `((Game*)self)->`): a Game member.
// Closes the menu music stream; no set is playing or queued afterwards.
void Game::StopMusic()
{
    if (g_soundSystem) {
        g_soundSystem->CloseStream();
        musicSet = -1;
        nextMusicSet = -1;
    }
}

// original: FUN_00432b30
// Switches the menu music to set `mode`; with `value` set and music already playing it fades out first.
// FUNCTION: RALLYTROPHY 0x432b30
// 2026-12-15 (iteration 241): was `void GameView::SwitchMusic(int mode, int value)` with `Game* g = (Game*)this;` (GameView is this class).
void Game::SwitchMusic(int mode, int value)
{
    if (musicSet != -1 && value) {
        fadeStart = timeGetTime();
        fadeState = 1;
        nextMusicSet = mode;
        return;
    }
    g_soundSystem->CloseStream();
    g_soundSystem->OpenStream(g_musicSets[mode].tracks[0]);
    g_soundSystem->StartStream();
    musicSet = mode;
    nextMusicSet = mode;
    fadeState = 0;
    int volume = g_ingameMusicVolume * 127 / 100;
    if (mode == 0 || mode == 3 || mode == 2) {
        volume = g_menuMusicVolume;
    }
    g_soundSystem->SetStreamVolume(volume);
    musicVolume = volume;
}

// FUNCTION: RALLYTROPHY 0x432c00
// Per-frame: runs the music crossfade (500 ms out, then 500 ms in) and applies the music and effect volumes.
// 2026-12-15 (iteration 241): was `void MenuGame::Update()` with `Game* g = (Game*)this;`: defined on the real class (MenuGame::Update and
// GameView::FUN_00432c00 declared it on the views).
void Game::Update()
{
    int fade = 127;  // reused for the stream volume, then the effects volume
    if (fadeState != 0) {
        int now = timeGetTime();
        if (fadeState == 1) {
            int dt = now - fadeStart;
            if (dt >= 500) {
                int next = nextMusicSet;
                fadeStart += 500;
                fade = 0;
                fadeState = 2;
                musicSet = next;
                if (g_soundSystem) {
                    int track = g_musicSets[next].current;
                    g_soundSystem->CloseStream();
                    g_soundSystem->SetStreamVolume(fade);
                    g_soundSystem->OpenStream(g_musicSets[nextMusicSet].tracks[track]);
                    g_soundSystem->StartStream();
                    track++;
                    if (track >= g_musicSets[next].count) {
                        track = 0;
                    }
                    g_musicSets[next].current = track;
                }
            } else {
                fade = 127 - dt * 127 / 500;
            }
        }
        if (fadeState == 2) {
            int dt = now - fadeStart;
            if (dt >= 500) {
                fade = 127;
                fadeState = 0;
            } else {
                fade = dt * 127 / 500;
            }
        }
    }
    if (musicSet && nextMusicSet && musicSet != 3 && nextMusicSet != 3 && musicSet != 2 &&
        nextMusicSet != 2) {
        fade = g_ingameMusicVolume * fade / 100;
    } else {
        fade = g_menuMusicVolume * fade / 100;
    }
    if (fade != musicVolume && g_soundSystem) {
        g_soundSystem->SetStreamVolume(fade);
    }
    musicVolume = fade;
    fade = g_effectsVolume * 100 / 100;
    soundMove.SetVolume(fade);
    soundSelect.SetVolume(fade);
    soundBack.SetVolume(fade);
    soundLimit.SetVolume(fade);
}



// ---- Group G6 ----

class G6_RectLookup {
public:
    UIRect*& Get(int index); // 0x4242f0
};

// FUNCTION: RALLYTROPHY 0x432e10
// History: analysis/history/unk_4303e0.md
int Game::RunMainMenu()
{
    int oldSelection;
    int leave;
    RenderDevice* wait;
    int changed;
    int first;
    int selected;
    int i;
    int x, y;
    float widthScale, heightScale;
    DAT_00508bdc = 0;
    wait = 0;
    changed = 0;
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->vf42(8);
    widthScale = (float)g_renderDevice->GetWidth() * 0.0009765625f;
    leave = 0;
    heightScale = (float)g_renderDevice->GetHeight() * 0.0013020834f;
    g_keyboardInput->ClearKeys();
    first = 1;
    timeGetTime();
    oldSelection = selection;
    while (PumpMessages((int)wait)) {
        if (changed)
            goto six;
        if (leave)
            break;
        Update();
        if (!g_renderDevice->m_active) {
            wait = g_renderDevice;
            continue;
        }
        if (wait != 0)
            timeGetTime();
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            timeGetTime();
            for (i = 0; i < 7; ++i) {
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                if (((G6_RectLookup*)&rects)->Get(i)->Contains(*g_mouseInput->GetPosition()))
                    selection = i;
            }
        }
        if (g_keyPressedEscape && ConfirmExit(0)) {
            changed = 1;
        }
        wait = 0;
        if (g_keyPressedReturn || g_leftButtonPressed) {
            if (selection != 6) {
                soundSelect.Play();
                leave = 1;
                continue;
            } else {
                soundSelect.Play();
                if (ConfirmExit(0)) {
                    leave = 1;
                    continue;
                }
            }
        }

        selected = 0;
        if (g_keyPressedDown)
            selected = 1;
        if (g_keyPressedUp)
            --selected;
        if (selected) {
            selection += selected;
            soundMove.Play();
            if (selection < 0)
                selection = 6;
            else if (selection >= 7)
                selection = 0;

            x = (int)(rects[selection]->GetTopLeft().x +
                          (rects[selection]->GetBottomRight().x - rects[selection]->GetTopLeft().x) * 0.5f);
            y = (int)(rects[selection]->GetTopLeft().y +
                          (rects[selection]->GetBottomRight().y - rects[selection]->GetTopLeft().y) * 0.5f);
#undef RV
            SetCursorPos((int)(x * widthScale), (int)(y * heightScale));
        }

        for (i = 0; i < 7; ++i) {
            if (selection != i &&
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                ((G6_RectLookup*)&rects)->Get(i)->Contains(*g_mouseInput->GetPosition())) {
                selection = i;
                soundMove.Play();
            }
        }
        if (selection != oldSelection) {
            oldSelection = selection;
            timeGetTime();
        }
        DrawMainMenu(0);
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
    }
    if (changed || g_quitRequested) {
    six:
        selection = 6;
        soundBack.Play();
    }
    return selection;
}

// ---- Group G7 ----

// Embedded screens whose modules are not reconstructed yet (size-correct placeholders).
// 2026-12-15 (iteration 204): G7_Screen11A4/24FC/2DD4/59E4 and GameG7 are gone: Game::StartRace (include/unk_4303e0.h) uses the real screens; the old text follows.
// class G7_Screen11A4 {                 // 0x1d4 bytes at +0x11a4 (ctor 0x427630, dtor 0x427a70)
// public:
//     G7_Screen11A4();
//     ~G7_Screen11A4();
//     int Run(MenuGame* game);           // 0x427b40: -1 back, 3 continue (career), 4 ...
//     BYTE unk0[0x1d4];
// };
// class G7_Screen24FC {                 // 0x4e8 bytes at +0x24fc (ctor 0x42e930, dtor 0x42e9c0)
// public:
//     G7_Screen24FC();
//     ~G7_Screen24FC();
//     int Run(MenuGame* game);           // 0x42ec40: -1 back
//     BYTE unk0[0x4e8];
// };
// class G7_Screen2DD4 {                 // 0x20 bytes at +0x2dd4 (ctor 0x4266c0, dtor 0x426700)
// public:
//     G7_Screen2DD4();
//     ~G7_Screen2DD4();
//     int Run(MenuGame* game);           // 0x426770: race mode (stored in DAT_00501464), -1 quit
//     BYTE unk0[0x20];
// };
// class G7_Screen59E4 {                 // 0x24c bytes at +0x59e4 (ctor 0x4205e0, dtor 0x420730): car selection
// public:
//     G7_Screen59E4();
//     ~G7_Screen59E4();
//     int Run(MenuGame* game, int player, int unused); // 0x421e30: -1 back
//     BYTE unk0[0x124];
//     int unk124;                        // 0x124: selected entry
//     BYTE unk128[4];
//     int unk12c[0x20][2];               // 0x12c: (car class, ...) per entry
//     int unk22c;                        // 0x22c
//     BYTE unk230[0x24c - 0x230];
//     int SelectedClass() { return unk12c[unk124][0]; }
//     int SelectedValue() { return unk22c; }
// };
//
// class GameG7 {
// public:
//     void BuildFrontEnd();               // 0x430f60: build the UI resources
//     void ReleaseFrontEnd();               // 0x431c50: release the UI resources
//     void FUN_00432b00();               // 0x432b00
//     void SwitchMusic(int a, int b);   // 0x432b30
//     int StartRace();                   // 0x433220
//     void PlayVictoryVideo();           // 0x452530 (never reads this)
//     void ShowCountryVideo(int n);      // 0x4526e0
//
//     BYTE unk0[4];
//     ServiceMenu service;               // 0x4
//     G7_Screen11A4 screen11a4;         // 0x11a4
//     BYTE unk1378[0x14cc - 0x1378];     // 0x1378: Screen1378
//     PlayerNameMenu nameMenu;           // 0x14cc
//     BYTE unk1e9c[0x24fc - 0x1e9c];     // 0x1e9c: screen (ctor 0x42c2b0), SlotMenu at 0x2008
//     G7_Screen24FC screen24fc;         // 0x24fc
//     BYTE unk29e4[0x2dcc - 0x29e4];     // 0x29e4: ReplayMenu
//     SlotStore* slots;                  // 0x2dcc
//     void* unk2dd0;                     // 0x2dd0
//     G7_Screen2DD4 screen2dd4;         // 0x2dd4
//     BYTE unk2df4[0x3aec - 0x2df4];     // 0x2df4: MenuManager
//     TrackSelectMenu trackSelect;       // 0x3aec
//     G7_Screen59E4 screen59e4;         // 0x59e4
//     BYTE unk5c30[0x139080 - 0x5c30];   // 0x5c30: RecordTable, 0x139074 remote RecordTable*
//     RaceSession session;               // 0x139080
// };
//
extern int g_carsCreated;               // number of cars created so far [0x508f60]
extern int DAT_00501460;

// Members called with this in ecx whose declarations elsewhere say otherwise.
// 2026-12-15 (iteration 240): G7_RaceMode is retired: 0x48e800 is RaceMode::GetTyreDynamicsId (include/unk_481390.h). Old text:
#if 0
class G7_RaceMode {
public:
    int GetTyreDynamicsId(int rally, int stage); // 0x48e800 (never reads this)
};
#endif
// 2026-12-15 (iteration 239): G7_SlotStore is retired: LoadRelay / SaveRelay are SaveGame members (include/unk_44d260.h). Old text:
#if 0
class G7_SlotStore {
public:
    int LoadRelay();                   // 0x44deb0 (returns int: test eax,eax)
    void SaveRelay(int level, int advance); // 0x44e3e0 (int arguments: the level is pushed from an int)
};
#endif
// 2026-12-23 (iteration 321): RunArcade uses them too, for the player and the five opponents (three uses each).
// fakematch: one-use inline setters; they serialise the new-player stores (load, store, load, store) as in the original.
class G7_Player : public Player {
public:
    void SetIcon(int v) { unk20 = v; }
    void SetCarClass(int v) { carModel = v; }
    void SetCarValue(int v) { unk24 = v; }
};
// The victory video is the free function PlayVictoryVideo() (unk_452530.cpp, 0x452530) but the original calls it with
// the Game in ecx (this is never read).
// 2026-12-15 (iteration 240): it is Game::PlayVictoryVideo (include/unk_4303e0.h, defined in unk_452530.cpp). Old text:
#if 0
class G7_VideoCaller {
public:
    void PlayVictoryVideo();           // 0x452530
};
#endif
class G7_Session : public RaceSession {   // also the G8/G9 views (iteration 204)
public:
    void FUN_0048e660();               // 0x48e660 (empty, folded)
};

// 2026-12-23 (iteration 321): the menu's choice read through accessors (header wish: TrackSelectMenu members). A value from an accessor is a register
// web of its own: StartRace needs it for the stage (its one-use local `picked` is retired), RunArcade for the rally.
static inline int SelectedRally(const TrackSelectMenu& tracks) { return tracks.curRally; }
static inline int SelectedStage(const TrackSelectMenu& tracks) { return tracks.curStage; }

// FUNCTION: RALLYTROPHY 0x433220
// Matches with: case 0 sets state, then limit from `r != 0` in its own if/else; the selection read through the
// screen's SelectedClass/SelectedValue accessors; saved stages/first stored after the player loops; the car local
// before service.Run and the split SaveRelay test; plus two fakematch pieces (the case-4 `picked` local and the
// G7_Player setters).
// 2026-12-23 (iteration 321): the case-4 `picked` local is gone (SelectedStage). Previous line: commit 2339871e.
// History: analysis/history/unk_4303e0.md
// Front-end race start: runs the mode / career / name / car / track screens as a state machine, creates the
// players and runs every stage of the selected rallies (service area before each pair of stages).
int Game::StartRace()
{
    g_carsCreated = 0;
    GhostRace race;
    int state = 0;
    int stage = 1;
    int rally = 1;
    int resumed = 0;
    int carClass[6];
    int carValue[6];
    if (g_relayRace && save->LoadRelay()) {
        rally = race.unk28;
        stage = race.unk2c;
        state = 5;
        resumed = 1;
    }
    int limit = 4;
    while (state < limit) {
        switch (state) {
        case 0: {
            int r = screen2dd4.Run(this);
            if (r == -1) {
                state = 99;
                break;
            }
            g_gameMode = r;
            if (r == 3) {
                state = 2;
                g_playerCount = 1;
            } else {
                state = 1;
            }
            if (r != 0) {
                limit = 5;
            } else {
                limit = 4;
            }
            break;
        }
        case 1: {
            int r = screen11a4.Run(this);
            if (r == -1) {
                state = 0;
            } else if (r == 4) {
                state = 2;
            } else if (r == 3) {
                if (screen24fc.Run(this) == -1) {
                    state = 1;
                } else {
                    state = 5;
                    resumed = 1;
                    rally = race.unk28;
                    stage = race.unk2c;
                }
            }
            break;
        }
        case 2:
            if (playerName.Open(this, 0) == -1) {
                state = g_gameMode != MODE_TIME_TRIAL;
            } else {
                state = 3;
            }
            break;
        case 3: {
            int i;
            for (i = 0; i < g_playerCount;) {
                // 2026-12-16 (iteration 246): was `screen59e4.Run(...)` (StageScreen::Start 0x421e30)
                if (screen59e4.Start(this, i, 0) == -1) {
                    if (i == 0) {
                        state = 2;
                        break;
                    }
                    i--;
                } else {
                    // 2026-12-16 (iteration 246): was `screen59e4.SelectedClass()` / `SelectedValue()` (entries[selected].carClass / value)
                    carClass[i] = screen59e4.SelectedCar();
                    carValue[i] = screen59e4.SelectedPair();
                    i++;
                }
            }
            if (i != 0) {
                state = 4;
            }
            break;
        }
        case 4:
            if (trackSelect.Open(this, 0) == -1) {
                state = 3;
            } else {
                rally = SelectedRally(trackSelect) + 1;
                state = 5;
                if (g_gameMode >= MODE_SINGLE_STAGE) {
                    stage = SelectedStage(trackSelect) + 1;
                }
            }
            break;
        }
    }
    if (state == 99) {
        return -1;
    }
    g_lapCount = 1;
    int rallies = 1;
    if (g_gameMode == MODE_CHAMPIONSHIP) {
        rallies = trackSelect.GetRallyCount();
        if (resumed) {
            rallies += 1 - rally;
        }
        if (rallies <= 0) {
            rallies = 1;
        }
    }
    if (!resumed) {
        int i;
        DAT_00501460 = 0;
        if (g_playerCount == 1 && (carClass[0] & 1)) {
            DAT_00501460 = 1;
        }
        for (i = 0; i < g_playerCount; i++) {
            Player* player = new Player(i + 1, 0);
            player->SetName(g_playerNames[i]);
            ((G7_Player*)player)->SetIcon(g_playerIcons[i]); // fakematch: see G7_Player
            ((G7_Player*)player)->SetCarClass(carClass[i] + 1);
            ((G7_Player*)player)->SetCarValue(carValue[i]);
            player->CreateCar();
            player->active = 0;
            race.AddPlayer(player);
        }
        if (g_gameMode != MODE_TIME_TRIAL) {
            for (i = 0; i < 20 - g_playerCount; i++) {
                race.AddPlayer(new Player(PLAYER_AI, i + 1));
            }
        }
    }
    TrackSelectMenu* tracks = &trackSelect;
    tracks->LoadRallyData();
    for (; rallies > 0; rallies--, rally++) {
        int stages;
        int first;
        int savedStages;
        int savedFirst;
        int i;
        if (!resumed) {
            if (g_gameMode >= MODE_SINGLE_STAGE) {
                first = stage;
                stages = 1;
            } else {
                first = 1;
                stages = tracks->GetStageCount(rally);
            }
            for (i = 0; i < (int)race.m_players.size(); i++) {
                race.m_players[i]->ResetRallyProgress();
                race.m_players[i]->SaveChampionship();
            }
            for (i = 0; i < (int)race.m_localPlayers.size(); i++) {
                race.m_players[i]->car->RepairAll();
                Car* car = race.m_players[i]->car;
                car->LoadTyreDynamics(race.GetTyreDynamicsId(rally, first));
            }
            savedStages = stages;
            savedFirst = first;
        } else {
            first = race.unk2c;
            stages = tracks->GetStageCount(rally);
            savedStages = stages;
            savedFirst = 1;
            stages += 1 - first;
            resumed = 0;
            for (int k = 1; k < rally; k++) {
                int n = tracks->GetStageCount(k);
                if (n > g_unlockState[k + 1]) {
                    g_unlockState[k + 1] = n;
                }
            }
            if (first <= 1) {
                if (rally - 1 > g_unlockState[0]) {
                    g_unlockState[0] = rally - 1;
                }
            } else {
                if (rally > g_unlockState[0]) {
                    g_unlockState[0] = rally;
                }
                if (first > g_unlockState[rally + 1]) {
                    g_unlockState[rally + 1] = first;
                }
            }
        }
        if (g_gameMode == MODE_CHAMPIONSHIP && first == 1) {
            ShowCountryVideo(rally);
        }
        while (stages > 0) {
            int batch = stages;
            if (stages >= 2) {
                batch = 2;
            }
            service.Init(rally, first, batch);
            ((MenuScreen*)&service)->Setup(this);
            race.Slot10(2, 1);
            for (int p = 0; p < g_playerCount; p++) {
                race.m_localPlayer = race.m_localPlayers[p];
                Car* car = race.m_localPlayer->car;
                if (service.Run(this, p, car) == -1) {
                    ((MenuScreen*)&service)->Release();
                    return -1;
                }
            }
            ((MenuScreen*)&service)->Release();
            if (g_relayRace) {
                save->SaveRelay(first, 1);
            }
            for (int j = 0; j < batch; j++) {
                if (g_quitRequested) {
                    SwitchMusic(0, 0);
                    return -1;
                }
                BYTE a = 0;
                BYTE b = 0;
                if (stages == 1) {
                    if (g_gameMode == MODE_CHAMPIONSHIP) {
                        DEBUG_LOG("SetChampionshipUpdate");
                        race.unk248 = 1;
                        if (rallies == 1) {
                            b = 1;
                        }
                    }
                    if (g_gameMode <= MODE_SINGLE_RALLY) {
                        a = 1;
                    }
                } else {
                    race.unk248 = 0;
                }
                race.unk28 = rally;
                race.unk2c = first;
                ReleaseFrontEnd();
                RaceSession* s = &session;
                ((G7_Session*)s)->FUN_0048e660();
                int result = s->Run(&race, 0, a, b);
                race.Slot11(1, 1);
                s->Shutdown();
                if (g_relayRace && !(first & 1)) {
                    Player* lead = race.m_localPlayers[0];
                    if (lead->resultCount >= first) {
                        save->SaveRelay(first + 1, 0);
                    }
                }
                BuildFrontEnd();
                if (result != 1) {
                    if (result == -2) {
                        DEBUG_LOG("set sound track");
                        SwitchMusic(0, 0);
                        DEBUG_LOG("ok");
                        return -1;
                    }
                    race.unk54 = 0;
                    race.Slot11(2, 1);
                    stages = savedStages;
                    first = savedFirst;
                    for (i = 0; i < (int)race.m_players.size(); i++) {
                        race.m_players[i]->ResetRallyProgress();
                        race.m_players[i]->RestoreChampionship();
                    }
                    for (i = 0; i < (int)race.m_localPlayers.size(); i++) {
                        race.m_players[i]->car->RepairAll();
                        Car* car = race.m_players[i]->car;
                        car->LoadTyreDynamics(race.GetTyreDynamicsId(rally, savedFirst));
                    }
                    break;
                }
                first++;
                stages--;
            }
            SwitchMusic(0, 0);
        }
    }
    if (g_gameMode == MODE_CHAMPIONSHIP) {
        int best = 1000;
        for (int i = 0; i < (int)race.m_localPlayers.size(); i++) {
            int rank = race.m_localPlayers[i]->rank;
            if (rank < best) {
                best = rank;
            }
        }
        if (best == 1) {
            StopMusic();
            PlayVictoryVideo();
            SwitchMusic(0, 0);
        }
    }
    return -1;
}

// ---- Group G8 ----

// 2026-12-15 (iteration 204): Screen11A4/24FC/2DD4, CareerData, G8_Session and GameG8 are gone: Game::FUN_00433bc0 uses the real screens (CareerData is GameScreen59E4); the old text follows.
// class GameG8;
//
// Embedded screens whose modules are not reconstructed yet (size-correct placeholders).
// class Screen11A4 {                     // +0x11a4, ctor 0x427630, 0x1d4 bytes
// public:
//     int FUN_00427b40(GameG8* game);      // 0x427b40
//     BYTE unk0[0x1d4];
// };
// class Screen24FC {                     // +0x24fc, ctor 0x42e930, 0x4e8 bytes
// public:
//     int FUN_0042ec40(GameG8* game);      // 0x42ec40
//     BYTE unk0[0x4e8];
// };
// class Screen2DD4 {                     // +0x2dd4, ctor 0x4266c0, 0x20 bytes
// public:
//     int FUN_00426770(GameG8* game);      // 0x426770
//     BYTE unk0[0x20];
// };
// +0x59e4, ctor 0x4205e0 (0x22c bytes; the dword at game+0x5c10 follows)
// class CareerData {
// public:
//     int FUN_00421e30(GameG8* game, int a, int b); // 0x421e30
//     BYTE unk0[0x124];
//     int unk124;                        // 0x124: selected entry
//     BYTE unk128[4];
//     struct { int a; int b; } entries[32]; // 0x12c
//     int unk22c;                        // 0x22c (game+0x5c10)
//     int SelectedClass() { return entries[unk124].a; }
//     int SelectedValue() { return unk22c; }
// };
// The race session object at +0x139080 with the empty function 0x48e660.
// class G8_Session : public RaceSession {
// public:
//     void FUN_0048e660();               // 0x48e660 (empty)
// };
//
// class GameG8 {
// public:
//     int FUN_00433bc0();                // 0x433bc0
//     void BuildFrontEnd();               // 0x430f60
//     void ReleaseFrontEnd();               // 0x431c50
//     void FUN_00432b00();               // 0x432b00
//     void SwitchMusic(int a, int b);   // 0x432b30
//     void ShowCountryVideo(int n);      // 0x4526e0
//     void PlayVictory();                // 0x452530 (this unused)
//
//     BYTE unk0[4];
//     ServiceMenu service;               // 0x0004
//     Screen11A4 screen11a4;             // 0x11a4
//     BYTE unk1378[0x14cc - 0x1378];
//     PlayerNameMenu names;              // 0x14cc
//     BYTE unk1e9c[0x24fc - 0x1e9c];
//     Screen24FC screen24fc;             // 0x24fc
//     BYTE unk29e4[0x2dd4 - 0x29e4];
//     Screen2DD4 net;                    // 0x2dd4
//     BYTE unk2df4[0x3aec - 0x2df4];
//     TrackSelectMenu trackSelect;       // 0x3aec
//     CareerData career;                 // 0x59e4
//     BYTE unk5c14[0x139080 - 0x5c14];
//     G8_Session session;                // 0x139080
// };
//
extern int g_carsCreated;  // 0x508f60
extern int g_unlockedArcadeRallies;               // rallies unlocked [0x50149c]
extern int g_unlockedArcadeStages[];             // unlocked arcade stages per rally [0x5014b0]

// FUNCTION: RALLYTROPHY 0x433bc0
// 2026-12-23 (iteration 321): EXACT (1091 -> 0). Previous lines: commit 2339871e. What did it, each step from the register trace:
// 1. Case 3 sets `state = 4` first and reads the choice through SelectedCar() / SelectedPair(), as StartRace does: state is then live while the
//    screen's address is held, so the address takes ebx, the zero is reloaded on the back edge and the state loop has the original's shape.
// 2. `this` (priority 320, then 336) has to outrank r2 (336; a tie goes to r2). One more web in a block with `this` does it: SelectedRally().
// 3. The four exits are `return -1;` as in StartRace, not `goto done`. The first predecessor of the final block decides which split region the
//    state loop belongs to; with the gotos every definition of rally there was stored to memory at once, now the loop keeps rally in ebp.
// 4. Scratch rotor: the opponents through the G7_Player setters; first, leg and tyres as values of their own.
// The two-dimensional opponent and tyre tables are for reading only (no byte depends on them).
// 2026-12-18 (iteration 269): renamed FUN_00433bc0 -> RunArcade (previous line `int Game::FUN_00433bc0()`: commit 403cd46). Evidence: Game::Run calls it
// for main menu entry 1 after setting DAT_00501458 = 1 / DAT_0050145c = 0; DAT_00501458 is the arcade flag (TrackSelectMenu::LoadRallyData shows
// record->arcadeTime instead of record->time when it is set; SaveGame::SaveSlot writes savegame/arcade<slot>.SAV for it) and DAT_0050145c the damage
// switch (off here). The body races the player against five AI cars (data/AI/ai1.ini, names / icons / classes from the per-rally opponent tables
// DAT_004f7c30 / DAT_004f7bc8) over each rally's arcade stages (TrackSelectMenu::rally[].firstArcade / numArcade, GetArcadeStageCount) and on a
// resumed save unlocks the arcade stages (DAT_005014b0) and rallies (DAT_0050149c) reached. StartRace 0x433220 is entry 0, the rally mode.
// History: analysis/history/unk_4303e0.md
int Game::RunArcade()
{
    g_carsCreated = 0;
    SingleRace mode;
    // Locals as the frame shows them: rally/stage/count/n/s are the current rally, its stage, the number of rallies
    // left to drive, the stages left in this rally and the next stage; state is the front-end state machine.
    int state, carClass, stage, rally, carValue, resumed, limit, count, k;
    Player* local;
    state = 0;
    carClass = 0;
    stage = 1;
    rally = 1;
    carValue = 1;
    resumed = 0;
    limit = 4;
    for (;;) {
        switch (state) {
        case 0: {
            int r = screen2dd4.Run(this);
            if (r == -1) {
                state = 99;
                break;
            }
            state = 1;
            g_gameMode = r;
            limit = (r != 0) + 4;
            continue;
        }
        case 1: {
            int r = screen11a4.Run(this);
            if (r == -1) {
                state = 0;
            } else if (r == 4) {
                state = 2;
            } else if (r == 3) {
                if (screen24fc.Run(this) == -1) {
                    state = 1;
                } else {
                    rally = mode.unk28;
                    state = 5;
                    resumed = 1;
                    stage = mode.unk2c;
                }
            }
            break;
        }
        case 2: {
            int r = playerName.Open(this, 0);
            state = (r == -1) ? 1 : 3;
            break;
        }
        case 3:
            // 2026-12-16 (iteration 246): was `screen59e4.Run(...)` (StageScreen::Start 0x421e30)
            if (screen59e4.Start(this, 0, 0) == -1) {
                state = 0;
            } else {
                // 2026-12-16 (iteration 246): was `screen59e4.SelectedClass()` / `SelectedValue()` (entries[selected].carClass / value)
                state = 4;
                carClass = screen59e4.SelectedCar();
                carValue = screen59e4.SelectedPair();
            }
            break;
        case 4:
            if (trackSelect.Open(this, 1) == -1) {
                state = 3;
            } else {
#if 0 // 2026-12-17 (iteration 255): one-use temp dropped (identical bytes). Old lines:
                int cr = trackSelect.curRally;
                rally = cr + 1;
#endif
                rally = SelectedRally(trackSelect) + 1;
                state = 5;
                if (g_gameMode == MODE_SINGLE_STAGE) {
                    stage = SelectedStage(trackSelect) + 1;
                }
            }
            break;
        }
        if (state >= limit) {
            break;
        }
    }
    if (state == 99) {
        return -1;
    }
    g_playerCount = 1;
    count = 1;
    if (g_gameMode == MODE_CHAMPIONSHIP) {
        count = trackSelect.GetRallyCount();
        if (resumed) {
            count += 1 - rally;
        }
        if (count <= 0) {
            count = 1;
        }
    }
    if (!resumed) {
        Player* p = new Player(1, 0);
        p->SetName(g_playerNames[0]);
        ((G7_Player*)p)->SetIcon(g_playerIcons[0]);
        ((G7_Player*)p)->SetCarClass(carClass + 1);
        p->startSlot = 6;
        ((G7_Player*)p)->SetCarValue(carValue);
        p->CreateCar();
        mode.AddPlayer(p);
        for (k = 0; k < 5; k++) {
            Player* ai = new Player((int)"data/AI/ai1.ini");
            ((G7_Player*)ai)->SetCarClass(g_opponentCarClasses[g_difficulty][k]);
            ((G7_Player*)ai)->SetCarValue(1);
            ai->startSlot = k + 1;
            ai->SetName(g_opponents[g_difficulty][k].name);
            ((G7_Player*)ai)->SetIcon(g_opponents[g_difficulty][k].icon);
            mode.AddPlayer(ai);
        }
    }
    local = mode.m_localPlayer;
    trackSelect.LoadRallyData();
    for (; count > 0; count--, rally++) {
        int s, n, s0, n0;
        if (g_gameMode == MODE_SINGLE_STAGE) {
            s = stage;
            n = 1;
        } else {
            s = trackSelect.rally[rally - 1].firstArcade + 1;
            n = trackSelect.rally[rally - 1].numArcade;
        }
        if (resumed) {
            for (k = 1; k < rally; k++) {
                int stages = trackSelect.GetArcadeStageCount(k);
                if (stages > g_unlockedArcadeStages[k]) {
                    g_unlockedArcadeStages[k] = stages;
                }
            }
            int reached = s - trackSelect.rally[rally - 1].firstArcade;
            if (reached <= 1) {
                if (rally - 1 > g_unlockedArcadeRallies) {
                    g_unlockedArcadeRallies = rally - 1;
                }
            } else {
                if (rally > g_unlockedArcadeRallies) {
                    g_unlockedArcadeRallies = rally;
                }
                if (reached > g_unlockedArcadeStages[rally]) {
                    g_unlockedArcadeStages[rally] = reached;
                }
            }
            resumed = 0;
        }
        for (k = 0; k < (int)mode.m_players.size(); k++) {
            mode.m_players[k]->ResetRallyProgress();
            mode.m_players[k]->CreateCar();
            mode.m_players[k]->car->RepairAll();
            mode.m_players[k]->SaveChampionship();
        }
        n0 = n;
        s0 = s;
        if (g_gameMode == MODE_CHAMPIONSHIP && s == trackSelect.rally[rally - 1].firstArcade + 1) {
            ShowCountryVideo(rally);
        }
        while (n > 0) {
            int m = n;
            if (n >= 2) {
                m = 2;
            }
            service.Init(rally, s, m);
            service.Setup(this);
            Car* car = local->car;
            int status = service.Run(this, 0, car);
            service.Release();
            if (status == -1) {
                return -1;
            }
            for (int t = 0; t < m; t++) {
                if (g_quitRequested) {
                    SwitchMusic(0, 0);
                    return -1;
                }
                BYTE lastA = 0;
                BYTE lastB = 0;
                if (n == 1) {
                    if (g_gameMode == MODE_CHAMPIONSHIP) {
                        mode.unk248 = 1;
                        if (count == 1) {
                            lastB = 1;
                        }
                    }
                    if (g_gameMode <= MODE_SINGLE_RALLY) {
                        lastA = 1;
                    }
                } else {
                    mode.unk248 = 0;
                }
                mode.unk28 = rally;
                mode.unk2c = s;
                ReleaseFrontEnd();
                ((G7_Session*)&session)->FUN_0048e660();
                // The original holds each of these three values in a register of its own.
                int first = trackSelect.rally[rally - 1].firstArcade + 1;
                int leg = s - first;
                int tyres = g_arcadeTyreDynamics[rally - 1][leg]; // fakematch: one-use locals (2026-12-23)
                mode.SetUnk844(tyres);
                mode.SendGrid(0);
                int r2 = session.Run(&mode, 0, lastA, lastB);
                session.Shutdown();
                BuildFrontEnd();
                if (r2 == 1) {
                    s++;
                    n--;
                } else if (r2 == -2) {
                    SwitchMusic(0, 0);
                    return -1;
                } else {
                    for (k = 0; k < (int)mode.m_players.size(); k++) {
                        mode.m_players[k]->RestoreChampionship();
                        mode.m_players[k]->ResetRallyProgress();
                    }
                    s = s0;
                    mode.unk54 = 0;
                    n = n0;
                    break;
                }
            }
            SwitchMusic(0, 0);
        }
    }
    if (g_gameMode == MODE_CHAMPIONSHIP && mode.m_localPlayer->rank == 1) {
        StopMusic();
        PlayVictoryVideo();
        SwitchMusic(0, 0);
    }
    return -1;
}

// ---- Group G9 ----

// The screens whose modules are not reconstructed: size-correct placeholders (ctor/dtor + the methods called here).
// 2026-12-15 (iteration 204): Screen1E9C, StageData, SoundObject20 and SoundObject3C are gone: Game::RunNetworkGame / RunHighscores use GameScreen1E9C, GameScreen59E4 and the FUN_004af120 / FUN_004adf50 calls Game::Run makes; the old text follows.
// class Screen1E9C {                      // 0x42c2b0, dtor 0x42c380
// public:
//     int Run(MenuGame* game);            // 0x42c8c0
// };
// class StageData {                       // +0x59e4, ctor 0x4205e0, dtor 0x420730
// public:
//     int FUN_00421e30(MenuGame* game, int a, NetRace* net); // 0x421e30: -1 on back
// };
// class SoundObject20 {                   // +0x1393e4 / +0x139404, ctor 0x4aee00, dtor 0x4aee20
// public:
//     void FUN_004af120();
// };
// class SoundObject3C {                   // +0x139424, ctor 0x4ade40, dtor 0x4ade80
// public:
//     void FUN_004adf50();
// };
// The input object at DAT_0056b0b4 (include/unk_495640.h has the full class; rallytrophy.h only an opaque one).
// 2026-12-15 (iteration 225): G9_Input retired: Refresh / Unacquire are T_56b0b4's own (0x497010 / 0x497060); the old text follows.
// class G9_Input {
// public:
//     void Refresh();                     // 0x497010
//     void Unacquire();                   // 0x497060
// };
// The race session at Game+0x139080 (RaceSession): 0x48e660 is an empty method it is called with.
// 2026-12-15 (iteration 204): G9_Session is G7_Session (one empty 0x48e660 view of RaceSession); the old text follows.
// class G9_Session : public RaceSession {
// public:
//     void FUN_0048e660();
// };
// The network race as the setup code sees it: 0x48e800 is a thiscall that never reads this.
// 2026-12-15 (iteration 240): G9_NetRace is retired: 0x48e800 is RaceMode::GetTyreDynamicsId, NetRace's base. Old text:
#if 0
class G9_NetRace : public NetRace {
public:
    int GetTyreDynamicsId(int a, int b);     // 0x48e800 (ret 8)
};
#endif
// 2026-12-15 (iteration 204): G9_EmptyObject is gone: the video object is called as ((RaceMode*)video)->RaceMode::Lock() like Game::Run; the old text follows.
// class G9_EmptyObject {                  // *(Game + 0x13910c)
// public:
//     void FUN_0048e660();
// };
//
// 2026-12-15 (iteration 204): G9_Game is gone: RunNetworkGame, RunReplays, RunDemo, RunOptionsMenu and RunHighscores are Game members (include/unk_4303e0.h); the old text follows.
// class G9_Game {
// public:
//     void CreateTextRenderers();                // 0x430cf0: create the text renderers
//     void DeleteTextRenderers();                // 0x430eb0: release them
//     void BuildFrontEnd();                // 0x430f60: build the UI resources and labels
//     void ReleaseFrontEnd();                // 0x431c50: release them
//     void CreateUiResources();                // 0x431f40
//     void FUN_004327d0();                // 0x4327d0
//     void FUN_00432aa0();                // 0x432aa0
//     void FUN_00432b00();                // 0x432b00
//     void SwitchMusic(int a, int b);    // 0x432b30
//     int RunReplays();                 // 0x434a50: replay (attract) race from the front end
//     int RunDemo();                 // 0x434ba0: demo ghost race
//     int RunOptionsMenu();                 // 0x434dd0
//     int RunHighscores();                 // 0x434df0
//
    // The screens and objects embedded in the full Game layout (unk_4303e0.h) under the views this group needs.
//     Game* G() { return (Game*)this; }
//     ServiceMenu* Service() { return &G()->service; }
//     Screen1378* Lobby() { return &G()->lobby; }
//     PlayerNameMenu* Names() { return &G()->playerName; }
//     Screen1E9C* Screen1e9c() { return (Screen1E9C*)&G()->screen1e9c; }
//     ReplayMenu* Replays() { return &G()->replays; }
//     MenuManager* Menus() { return &G()->menu; }
//     TrackSelectMenu* Tracks() { return &G()->trackSelect; }
//     StageData* Stages() { return (StageData*)&G()->screen59e4; }
//     RecordTable* Records() { return &G()->records; }
//     G9_Session* Session() { return (G9_Session*)&G()->session; }
//     SoundObject20* Sound1() { return (SoundObject20*)&G()->textures1; }
//     SoundObject20* Sound2() { return (SoundObject20*)&G()->textures2; }
//     SoundObject3C* Sound3() { return (SoundObject3C*)&G()->models; }
// };
//
extern int g_damageEnabled;  // 0x50145c
extern int g_carsCreated;  // 0x508f60
extern int g_demoIndex;  // 0x508be0
// game.ini keys (0x4f7688)
const ConfigKey G9_GameIniKeys[12] = {
    { "NumberOfCars", CONFIG_INT },        { "NumberOfTracks", CONFIG_INT },       { "TorqueMultiplier", CONFIG_FLOAT },
    { "DefaultMusicVolume", CONFIG_INT },  { "ResetTimeAir", CONFIG_FLOAT },         { "ResetTimeJam", CONFIG_FLOAT },
    { "ResetTimeOutOfTrack", CONFIG_FLOAT }, { "ResetTimeIllegal1", CONFIG_FLOAT },    { "ResetTimeIllegal2", CONFIG_FLOAT },
    { "CPUGapsNovice", CONFIG_FLOAT },       { "CPUGapsIntermediate", CONFIG_FLOAT },  { "CPUGapsExpert", CONFIG_FLOAT },
};
// demo.ini keys (0x4f7ce0)
static const ConfigKey G9_DemoKeys[9] = {
    { "Demo1Car", CONFIG_INT }, { "Demo1Track", CONFIG_INT }, { "Demo1Stage", CONFIG_INT },
    { "Demo2Car", CONFIG_INT }, { "Demo2Track", CONFIG_INT }, { "Demo2Stage", CONFIG_INT },
    { "Demo3Car", CONFIG_INT }, { "Demo3Track", CONFIG_INT }, { "Demo3Stage", CONFIG_INT },
};

// original: FUN_00434300 (thiscall; the alternative entry used when T_56b0b8::FUN_004853d0() is set)
// FUNCTION: RALLYTROPHY 0x434300
void Game::RunNetworkGame()
{
    g_carsCreated = 0;
    LoadingScreen* image = new LoadingScreen(g_renderDevice, "data/menu/loading0.tga", 0, 1); // 2026-12-16 (iteration 246): was OverlayImage
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->vf42(8);
    g_renderDevice->BeginScene();
    g_renderDevice->vf38(0);
    image->Draw(g_renderDevice, 0);
    g_renderDevice->EndScene();
    g_renderDevice->Present();
    delete image;
    g_networkGame = 1;
    g_arcadeMode = 0;
    g_damageEnabled = 1;
    g_gameMode = MODE_SINGLE_STAGE;
    g_playerCount = 1;
    Config config;
    config.Define(G9_GameIniKeys, 12);
    config.Load("data/settings/game.ini", 1, 0, 0);
    // 2026-12-16 (iteration 246): was `screen59e4.numCars = ...` (numCars = count 0x23c)
    screen59e4.count = config.GetInt("NumberOfCars");
    trackSelect.rallyCount = config.GetInt("NumberOfTracks");
    torqueMultiplier = config.GetFloat("TorqueMultiplier");
    defaultMusicVolume = config.GetInt("DefaultMusicVolume");
    g_resetTimeAir = config.GetFloat("ResetTimeAir");
    g_resetTimeJam = config.GetFloat("ResetTimeJam");
    g_resetTimeOutOfTrack = config.GetFloat("ResetTimeOutOfTrack");
    g_resetTimeIllegal1 = config.GetFloat("ResetTimeIllegal1");
    g_resetTimeIllegal2 = config.GetFloat("ResetTimeIllegal2");
    g_cpuGapsNovice = config.GetFloat("CPUGapsNovice");
    g_cpuGapsIntermediate = config.GetFloat("CPUGapsIntermediate");
    g_cpuGapsExpert = config.GetFloat("CPUGapsExpert");
    config.Close();
    NetRace net;
    net.SetUnk850(1);
    g_netSession->m_race = &net;
    net.unk28 = 1;
    net.unk2c = 1;
    if (net.StartSession()) {
        records.LoadRecords("data/highscores/highscores.hs");
        CreateTextRenderers();
        CreateUiResources();
        BuildFrontEnd();
        if (video) {
            ((RaceMode*)video)->RaceMode::Lock();
        }
        menu.ApplyDetailSettings(0);
        StartMusic();
        // Front-end state machine: 0 = player names, 1 = stage data, 2 = lobby, 3 = start the races, 99 = quit.
        int state = 0;
        while (state < 3) {
            switch (state) {
            case 0:
                if (g_netSession->GetStatus() == 1) {
                    CopyWideToAnsi(g_playerNames[0], g_netSession->m_playerName, 0x1e);
                }
                if (playerName.Open(this, &net) == -1) {
                    state = 99;
                } else {
                    state = 1;
                }
                break;
            case 1:
                // 2026-12-16 (iteration 246): was `screen59e4.Run(...)` (StageScreen::Start 0x421e30)
                if (screen59e4.Start(this, 0, &net) == -1) {
                    state = 0;
                } else {
                    state = 2;
                }
                break;
            case 2: {
                int result = lobby.Open(this, &net);
                if (result == -1) {
                    state = 99;
                } else if (result == 1) {
                    state = 3;
                } else {
                    state = 1;
                }
                break;
            }
            }
        }
        if (state != 99) {
            trackSelect.LoadRallyData();
            NetSession* n = g_netSession;
            g_arcadeMode = n->m_rallyInfo[2];
            g_gameMode = n->m_rallyInfo[3];
            g_ghostMode = n->m_ghostMode;
            g_damageEnabled = n->m_damage;
            int rally = n->m_rallyInfo[0];
            int firstStage = n->m_rallyInfo[1];
            g_lapCount = n->m_rallyInfo[2] ? 3 : 1;
            int tracks = 1;
            if (g_gameMode == MODE_CHAMPIONSHIP) {
                tracks = trackSelect.rallyCount;
            }
            Player* local = net.m_localPlayer;
            local->CreateCar();
            if (tracks > 0) {
                // Walks RallyInfo.firstArcade of rally-1 onwards (rally numbers are 1-based here); numArcade is the
                // int just before it.
                int* table = &trackSelect.rally[rally - 1].firstArcade;
                do {
                    int stageCount;
                    int stageNo;
                    int offset = 0;
                    if (g_gameMode == MODE_SINGLE_STAGE) {
                        stageNo = firstStage;
                        stageCount = 1;
                    } else {
                        stageNo = 1;
                        if (g_arcadeMode == 0) {
                            stageCount = trackSelect.GetStageCount(rally);
                        } else {
                            stageCount = table[-1];
                        }
                    }
                    if (g_arcadeMode != 0) {
                        offset = table[0];
                    }
                    for (int i = 0; i < (int)net.m_players.size(); i++) {
                        net.m_players[i]->ResetRallyProgress();
                        net.m_players[i]->CreateCar();
                        if (g_arcadeMode == 0) {
                            net.m_players[i]->car->RepairAll();
                        }
                        Car* car = net.m_players[i]->car;
                        car->LoadTyreDynamics(net.GetTyreDynamicsId(rally, stageNo + offset));
                    }
                    while (stageCount > 0) {
                        int count = stageCount;
                        if (count >= 2) {
                            count = 2;
                        }
                        net.Slot10(2, 1);
                        service.Init(rally, stageNo + offset, count);
                        service.Setup(this);
                        Car* localCar = local->car;
                        int result = service.Run(this, 0, localCar);
                        service.Release();
                        if (result == -1) {
                            goto done;
                        }
                        net.SendSetup(service.repair[0] != 0);
                        for (int j = 0; j < count; j++) {
                            if (g_quitRequested) {
                                goto done;
                            }
                            if (stageCount == 1 && g_gameMode == MODE_CHAMPIONSHIP) {
                                net.unk248 = 1;
                            } else {
                                net.unk248 = 0;
                            }
                            net.SendState(4);
                            net.ServiceNetwork();
                            net.unk2c = stageNo + offset;
                            net.unk28 = rally;
                            ReleaseFrontEnd();
                            ((G7_Session*)&session)->FUN_0048e660();
                            net.ServiceNetwork();
                            net.SetUnk850(0);
                            net.ServiceNetwork();
                            int ran = ((G7_Session*)&session)->Run(&net, 0, 0, 0);
                            net.SetUnk850(1);
                            net.Slot11(1, 1);
                            net.ServiceNetwork();
                            ((G7_Session*)&session)->Shutdown();
                            BuildFrontEnd();
                            if (ran != 1) {
                                goto done;
                            }
                            stageNo++;
                            stageCount--;
                        }
                        SwitchMusic(0, 0);
                    }
                    tracks--;
                    rally++;
                    table += sizeof(RallyInfo) / sizeof(int);
                } while (tracks > 0);
            }
        }
    done:
        net.CloseSession();
        StopMusic();
        records.Save("data/highscores/highscores.hs");
        ReleaseMenus(this);
        ReleaseFrontEnd();
        DeleteTextRenderers();
        FUN_004af120(&textures1);
        FUN_004af120(&textures2);
        FUN_004adf50(&models);
    }
}

// original: FUN_00434a50 (thiscall)
// FUNCTION: RALLYTROPHY 0x434a50
int Game::RunReplays()
{
    g_carsCreated = 0;
    g_lapCount = 1;
    ReplayRace race;
    if (replays.Run(this) == -1) {
        return -1;
    }
    if (g_quitRequested) {
        SwitchMusic(0, 0);
        return -1;
    }
    g_demoMode = 1;
    trackSelect.LoadRallyData();
    race.Slot10(2, 1);
    ReleaseFrontEnd();
    ((G7_Session*)&session)->FUN_0048e660();
    session.RunAttract(&race);
    session.Shutdown();
    BuildFrontEnd();
    SwitchMusic(0, 0);
    g_demoMode = 0;
    return -1;
}

// The two stores sit in an inline member in the original (writing them in the body schedules differently).
class G9_PlayerSet : public Player {
public:
    void Set(int car)
    {
        carModel = car;
        unk24 = 1;
    }
};

// Same: an inline helper reproduces the original's store/argument scheduling.
class G9_RaceSet : public GhostRace {
public:
    void Set(int track, int stage, Player* player)
    {
        unk2c = stage;
        unk28 = track;
        AddPlayer(player);
    }
};

// original: FUN_00434ba0 (thiscall)
// FUNCTION: RALLYTROPHY 0x434ba0
int Game::RunDemo()
{
    Config config;
    config.Define(G9_DemoKeys, 9);
    config.Load("data/replay/demo.ini", 1, 0, 0);
    int a[3], b[3], c[3];
    c[0] = config.GetInt("Demo1Car");
    c[1] = config.GetInt("Demo2Car");
    c[2] = config.GetInt("Demo3Car");
    a[0] = config.GetInt("Demo1Track");
    a[1] = config.GetInt("Demo2Track");
    a[2] = config.GetInt("Demo3Track");
    b[0] = config.GetInt("Demo1Stage");
    b[1] = config.GetInt("Demo2Stage");
    b[2] = config.GetInt("Demo3Stage");
    config.Close();
    g_demoIndex++;
    if (g_demoIndex > 2) {
        g_demoIndex = 0;
    }
    ReleaseFrontEnd();
    g_controllerInput->Refresh();
    Player player(1, 0);
    ((G9_PlayerSet&)player).Set(c[g_demoIndex]);
    GhostRace race;
    ((G9_RaceSet&)race).Set(a[g_demoIndex], b[g_demoIndex], &player);
    ((G7_Session*)&session)->FUN_0048e660();
    session.Run(&race, g_demoIndex + 1, 0, 0);
    session.Shutdown();
    g_controllerInput->Unacquire();
    BuildFrontEnd();
    return -1;
}

// original: FUN_00434dd0 (thiscall)
// FUNCTION: RALLYTROPHY 0x434dd0
int Game::RunOptionsMenu()
{
    menu.Run(this, 0);
    return -1;
}

// original: FUN_00434df0 (thiscall)
// FUNCTION: RALLYTROPHY 0x434df0
int Game::RunHighscores()
{
    screen1e9c.Run(this);
    return -1;
}

// ---- Group G10 (draft GA) ----

// 2026-12-15 (iteration 203): G10_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): G10_Rect is HudRectNew in include/hud_prims.h.
// A std::string (same layout) whose _Grow (0x402980) and _Eos (0x402960) stay out of line, as in the original.
// 2026-12-15 (iteration 203): G10_String is PinnedString in include/hud_prims.h.

#pragma comment(linker, "/alternatename:??0G10_Point@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0G10_Rect@@QAE@UG10_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
// VC6 vector layout with each call/inline boundary pinned to the target loader.
// 2026-12-24 (iteration 336): G10_RectVector is retired: the real std::vector (include/hit_rects.h). Previous lines: commit f36ec135.
#include "hit_rects.h"

/* FUNCTION: RALLYTROPHY 0x434e00 */
// Exact 1572-byte match / 81 relocations. G10_RectVector pins six insert calls and the final inline prefix copy.
// Local comparison and operand audit: docs/analysis/main-menu-layout.md.
// original: FUN_00434e00 (thiscall; Game main-menu layout loader)
// 2026-12-24 (iteration 336): real std::string, std::vector push_back and UIRect (include/hit_rects.h). Previous lines: commit f36ec135.
void Game::LoadMainMenuLayout()
{
    Config config;
    UIRect* rect;
    config.Define(g_mainMenuKeys, 0xe);
    std::string filename("data/extras/mainmenu.ini");
    // fakematch: 2026-12-24 (iteration 336): the local for the name adds the last nodes of inline budget this loader needs.
    const char* name = filename.c_str();
    config.Load(name, true, false, 0);
    ADD_HIT_RECT(rect, rects, "RallyText");
    ADD_HIT_RECT(rect, rects, "ArcadeText");
    ADD_HIT_RECT(rect, rects, "NetworkText");
    ADD_HIT_RECT(rect, rects, "OptionsText");
    ADD_HIT_RECT(rect, rects, "HighScoreText");
    ADD_HIT_RECT(rect, rects, "ReplayText");
    ADD_HIT_RECT(rect, rects, "QuitText");
}

// ---- Group G11 (draft GB) ----

// Private Game view for group G11. The complete Game layout is being assembled
// in parallel; only fields touched by this group are named here.
extern RenderDevice* g_renderDevice;  // 0x56b0ac
extern float g_screenScaleX, g_screenScaleY;  // 0x56aea8, 0x56aeac

// FUNCTION: RALLYTROPHY 0x490ad0
// The shared empty constructor (every class with an empty ctor folds into it): returns this.
void* __fastcall FUN_00490ad0(void* self)
{
    return self;
}

// FUNCTION: RALLYTROPHY 0x435430
// Draws the mouse cursor (sprite 0x1390d8, texture inset 0.01) at `p`; the point arrives by value (callee destroys it).
void Game::DrawCursor(HudPoint p)
{
    Vec2 uvs[4], positions[4];
    Color color;
    uvs[0].x = uvs[3].x = 0.01f;
    uvs[0].y = uvs[1].y = 0.01f;
    uvs[1].x = uvs[2].x = 0.99f;
    uvs[2].y = uvs[3].y = 0.99f;
    positions[0].x = p.x;
    positions[0].y = p.y;
    positions[1].x = g_screenScaleX * cursorWidth + p.x;
    positions[1].y = p.y;
    positions[2].x = positions[1].x;
    positions[2].y = g_screenScaleY * cursorHeight + p.y;
    positions[3].x = p.x;
    positions[3].y = positions[2].y;
    color.value = 0xffffffff;

    g_renderDevice->vf35(sprite1390d8);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4355a0
// Draws the 512 x 32 strip of sprite1390dc at (x, y), scaled to the screen.
void Game::DrawMainLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = g_screenScaleX * 512.0f;
    float h = g_screenScaleY * 32.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->vf35(sprite1390dc);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435710
// Draws the 256 x 32 strip of sprite1390e0 at (x, y), scaled to the screen.
void Game::DrawQuitLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = g_screenScaleX * 256.0f;
    float h = g_screenScaleY * 32.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->vf35(sprite1390e0);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435880
// Draws the 512 x 32 strip of sprite1390e4 at (x, y), scaled to the screen.
void Game::DrawSelectLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = g_screenScaleX * 512.0f;
    float h = g_screenScaleY * 32.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->vf35(sprite1390e4);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4359f0
// Draws the 1024 x 16 strip of sprite1390e8 at (x, y), scaled to the screen.
void Game::DrawLongLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = g_screenScaleX * 1024.0f;
    float h = g_screenScaleY * 16.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->vf35(sprite1390e8);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435b60
// Menu frame: b rows (42 px apart, the first at row a) of the 0x4355a0 strip (c set) or the 0x435880 strip, then if d
// a cap strip (0x435710 when e, else 0x4355a0) whose y is f in 1024x768 units (-1: 604).
void Game::DrawMenuFrame(int a, int b, int c, int d, int e, float f)
{
    float x = g_screenScaleX * 48.0f;
    float y = (a * 42.0f + 214.0f) * g_screenScaleY;
    for (; b > 0; b--) {
        if (c) {
            DrawMainLine(x, y);
        } else {
            DrawSelectLine(x, y);
        }
        y = g_screenScaleY * 42.0f + y;
    }
    if (e) {
        if (d) {
            if (f == -1.0f) {
                DrawQuitLine(g_screenScaleX * 48.0f, g_screenScaleY * 604.0f);
            } else {
                DrawQuitLine(g_screenScaleX * 48.0f, g_screenScaleY * f);
            }
        }
    } else if (d) {
        if (f == -1.0f) {
            DrawMainLine(g_screenScaleX * 48.0f, g_screenScaleY * 604.0f);
        } else {
            DrawMainLine(g_screenScaleX * 48.0f, g_screenScaleY * f);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x435ca0
// Same layout as FUN_00435b60 with the 0x4359f0 strip instead of 0x435880 and rows starting 4 units lower.
void Game::DrawMenuFrameLong(int a, int b, int c, int d, int e, float f)
{
    float x = g_screenScaleX * 48.0f;
    float y = (a * 42.0f + 218.0f) * g_screenScaleY;
    for (; b > 0; b--) {
        if (c) {
            DrawMainLine(x, y);
        } else {
            DrawLongLine(x, y);
        }
        y = g_screenScaleY * 42.0f + y;
    }
    if (e) {
        if (d) {
            if (f == -1.0f) {
                DrawQuitLine(g_screenScaleX * 48.0f, g_screenScaleY * 604.0f);
            } else {
                DrawQuitLine(g_screenScaleX * 48.0f, g_screenScaleY * f);
            }
        }
    } else if (d) {
        if (f == -1.0f) {
            DrawMainLine(g_screenScaleX * 48.0f, g_screenScaleY * 604.0f);
        } else {
            DrawMainLine(g_screenScaleX * 48.0f, g_screenScaleY * f);
        }
    }
}

// ---- Group G13 (draft GD) ----

// Private stand-in for Game (rallytrophy.h declares a stub Game).
// 2026-12-15 (iteration 204): GameObj is gone: Game::FUN_00436250 (include/unk_4303e0.h; Update is MenuGame::Update, text is Game::smallText); the old text follows.
// class GameObj : public MenuGame {
// public:
//     int FUN_00436250(MenuScreen* screen); // 0x436250: yes/no confirmation dialog, 1 = confirmed
//     void DrawConfirmBackground();               // 0x436ed0: overlay drawing helper
//     void DrawMainMenu(int a);          // 0x437040: selection update helper
//     BYTE unk1390fc[0x139470 - 0x1390fc];
//     UIRect* yesRect;                   // 0x139470
//     UIRect* noRect;                    // 0x139474
// };
//
// The mouse-warp temporary: inline constructor and empty destructor.
// 2026-12-15 (iteration 203): G13_WarpPoint is WarpPoint in include/hud_prims.h.

// FUNCTION: RALLYTROPHY 0x436250
// Modal "question / Yes / No" dialog: Left/Right or the mouse pick the answer, Enter or a click confirms, Esc
// cancels.
// Returns 1 for Yes. Real std::string (ctor, += twice, c_str) and the house inline TextRenderer::SetColorObj for
// the five
// text colours; the last two colour assignments are Color temporaries (sets the back-edge 1-before-0 reload order).
// History: analysis/history/unk_4303e0.md
int Game::RunConfirmDialog(MenuScreen* screen)
{
    float x, y;
    int wait = 0;
    int choice = 1;
    int first = 1;
    Color color;
    g_keyboardInput->ClearKeys();
    while (1) {
        if (!PumpMessages(wait)) {
            break;
        }
        Update();                       // 2026-12-15 (iteration 241): was `((MenuGame*)this)->Update();`
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
        }
        if (g_keyPressed[VK_LEFT] && choice == 1) {
            choice = 0;
            float wx = g_screenScaleX * 496.0f;
            float wy = g_screenScaleY * 400.0f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition((Vec2*)&WarpPoint(wx, wy));
            g_keyboardInput->ClearKeys();
            soundMove.Play();
        }
        if (g_keyPressed[VK_RIGHT] && choice == 0) {
            choice = 1;
            float wx = g_screenScaleX * 528.0f;
            float wy = g_screenScaleY * 400.0f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition((Vec2*)&WarpPoint(wx, wy));
            g_keyboardInput->ClearKeys();
            soundMove.Play();
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (yesRect->Contains(*g_mouseInput->GetPosition()) && choice == 1) {
            choice = 0;
            soundMove.Play();
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        } else if (noRect->Contains(*g_mouseInput->GetPosition()) && choice == 0) {
            choice = 1;
            soundMove.Play();
        }
        if (g_keyPressed[VK_RETURN] || g_leftButtonPressed) {
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            soundSelect.Play();
            break;
        }
        if (g_keyPressed[VK_ESCAPE]) {
            choice = 1;
            soundSelect.Play();
            break;
        }
        if (screen) {
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
            screen->Slot3(1);
#endif
            screen->Draw(1);
        } else {
            DrawMainMenu(1);
        }
        if (!g_renderDevice->BeginScene()) {
            continue;
        }
        g_renderDevice->vf38(0);
        DrawConfirmBackground();
        y = g_screenScaleY * 350.0f;
        color.value = g_menuItemColor;
        WrappedGlyphFont* t = smallText;
        t->SetColorObj(color);
        x = g_screenScaleX * 512.0f - t->GetWidth(GetText(0xa2), 0) * 0.5f;
        t->Print(g_renderDevice, x, y, GetText(0xa2), 0, 1.0f, 1.0f);
        std::string line(GetText(0x22));
        line += "/";
        line += GetText(0x23);
        y = g_screenScaleY * 387.0f;
        const char* p = line.c_str();
        x = g_screenScaleX * 512.0f - t->GetWidth(p, 0) * 0.5f;
        if (choice == 0) {
            color.value = g_menuSelectedColor;
        }
        t->SetColorObj(color);
        t->Print(g_renderDevice, x, y, GetText(0x22), 0, 1.0f, 1.0f);
        color.value = g_menuItemColor;
        t->SetColorObj(color);
        x = x + t->GetWidth(GetText(0x22), 0);
        t->Print(g_renderDevice, x, y, "/", 0, 1.0f, 1.0f);
        x = x + t->GetWidth("/", 0);
        // fakematch: these last two colours are assigned as Color temporaries (the earlier ones store the member);
        // the two extra inline constructor calls set the inline budget that decides how the string members expand.
        if (choice == 1) {
            color = Color(g_menuSelectedColor);
        }
        t->SetColorObj(color);
        t->Print(g_renderDevice, x, y, GetText(0x23), 0, 1.0f, 1.0f);
        color = Color(g_menuItemColor);
        t->SetColorObj(color);
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        g_renderDevice->Present();
    }
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
    return choice == 0;
}

// ---- Group G14 (draft GE) ----

// rallytrophy.h already declares an opaque `Game`; this module-local view is the one the parent merges into class Game.
// 2026-12-15 (iteration 200): rallytrophy.h no longer declares Game (include/unk_4303e0.h is the one definition).
// 2026-12-15 (iteration 203): G14_Game is gone: Game::ConfirmExit (include/unk_4303e0.h; text is Game::smallText at 0x1390c4, Update is MenuGame::Update).
// class G14_Game : public MenuGame {
// public:
//     int ConfirmExit(MenuScreen* screen); // 0x4368a0: Yes/No confirmation dialog (1 = confirmed)
//     void DrawConfirmBackground();               // 0x436ed0: draws the dialog background
//     void DrawMainMenu(int noPresent);  // 0x437040
//     BYTE unk1390fc[0x139470 - 0x1390fc];
//     UIRect* yesRect;                   // 0x139470
//     UIRect* noRect;                    // 0x139474
// };

extern unsigned char g_keyPressedReturn, g_keyPressedEscape, g_keyPressedLeft, g_keyPressedRight;  // 0x57ba35, 0x57ba43, 0x57ba4d, 0x57ba4f

// The mouse-warp temporary: inline constructor and empty destructor.
// 2026-12-15 (iteration 203): G14_WarpPoint is WarpPoint in include/hud_prims.h.

// std::string layout twin: the constructor stays out of line (_Tidy 0x402700, allocator byte read), the destructor
// is expanded inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class G14_Str {
public:
    G14_Str(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        str() = s;
    }
    ~G14_Str()
    {
        if (ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, res + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, res = 0;
    }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    std::string& str() { return *(std::string*)this; }
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    // operator+=(const char*): _Grow and _Eos as calls
    void Append(const char* s)
    {
        unsigned int count = strlen(s);
        if (std::string::npos - len <= count) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < count && Grow(n = count + len, false)) {
            std::char_traits<char>::copy(ptr + len, s, count);
            Eos(n);
        }
    }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

// original: FUN_004368a0
// FUNCTION: RALLYTROPHY 0x4368a0
int Game::ConfirmExit(MenuScreen* screen)
{
    float x, y;
    int wait = 0;
    int sel = 1;
    int first = 1;
    Color color;
    g_keyboardInput->ClearKeys();
    while (1) {
        if (!PumpMessages(wait)) {
            break;
        }
        Update();                       // 2026-12-15 (iteration 241): was `((MenuGame*)this)->Update();`
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
        }
        if (g_keyPressedLeft && sel == 1) {
            sel = 0;
            float wx = g_screenScaleX * 496.0f;
            float wy = g_screenScaleY * 400.0f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition((Vec2*)&WarpPoint(wx, wy));
            g_keyboardInput->ClearKeys();
            soundMove.Play();
        }
        if (g_keyPressedRight && sel == 0) {
            sel = 1;
            float wx = g_screenScaleX * 528.0f;
            float wy = g_screenScaleY * 400.0f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition((Vec2*)&WarpPoint(wx, wy));
            g_keyboardInput->ClearKeys();
            soundMove.Play();
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (yesRect->Contains(*g_mouseInput->GetPosition()) && sel == 1) {
            sel = 0;
            soundMove.Play();
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        } else if (noRect->Contains(*g_mouseInput->GetPosition()) && sel == 0) {
            sel = 1;
            soundMove.Play();
        }
        if (g_keyPressedReturn || g_leftButtonPressed) {
            soundSelect.Play();
            break;
        }
        if (g_keyPressedEscape) {
            sel = 1;
            soundSelect.Play();
            break;
        }
        if (screen) {
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
            screen->Slot3(1);
#endif
            screen->Draw(1);
        } else {
            DrawMainMenu(1);
        }
        if (!g_renderDevice->BeginScene()) {
            continue;
        }
        g_renderDevice->vf38(0);
        DrawConfirmBackground();
        y = g_screenScaleY * 350.0f;
        color.value = g_menuItemColor;
        WrappedGlyphFont* t = smallText;
        t->color.value = color.value;
        x = g_screenScaleX * 512.0f - t->GetWidth(GetText(0x21), 0) * 0.5f;
        t->Print(g_renderDevice, x, y, GetText(0x21), 0, 1.0f, 1.0f);
        G14_Str line(GetText(0x22));
        line.Append("/");
        line.Append(GetText(0x23));
        y = g_screenScaleY * 387.0f;
        const char* p = line.str().c_str();
        x = g_screenScaleX * 512.0f - t->GetWidth(p, 0) * 0.5f;
        if (sel == 0) {
            color.value = g_menuSelectedColor;
        }
        t->color.value = color.value;
        t->Print(g_renderDevice, x, y, GetText(0x22), 0, 1.0f, 1.0f);
        color.value = g_menuItemColor;
        t->color.value = color.value;
        x = x + t->GetWidth(GetText(0x22), 0);
        t->Print(g_renderDevice, x, y, "/", 0, 1.0f, 1.0f);
        x = x + t->GetWidth("/", 0);
        if (sel == 1) {
            color.value = g_menuSelectedColor;
        }
        t->color.value = color.value;
        t->Print(g_renderDevice, x, y, GetText(0x23), 0, 1.0f, 1.0f);
        color.value = g_menuItemColor;
        t->color.value = color.value;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        g_renderDevice->Present();
    }
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
    return sel == 0;
}

// ---- Group G17 (draft GH) ----




// ---- Group G15 (draft GF) ----

// Module-local view of the Game object (cast from this; the real class is in rallytrophy.h).
// The mouse-warp temporary: inline constructor and empty destructor (see FA2_Point in unk_44b930.cpp).
// Note the parameter order: VC6 evaluates the arguments right to left, so passing (y, x) puts x on the x87 stack first
// and y has to be spilled to a stack slot, as in the original.
struct G15_Point {
    G15_Point(float py, float px)
    {
        x = px;
        y = py;
    }
    ~G15_Point() {}
    float x, y;
};

// A std::string whose _Tidy/_Grow/_Eos stay out of line: constructor from a literal, append and an expanded destructor.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-24 (iteration 336): G15_Str (unused) is retired. Previous lines: commit f36ec135.

// ---- Group G16 (draft GG) ----

extern unsigned char g_keyPressedReturn, g_keyPressedEscape, g_keyPressedLeft, g_keyPressedRight;  // 0x57ba35, 0x57ba43, 0x57ba4d, 0x57ba4f

// The mouse-warp temporary: inline constructor and empty destructor.
struct G16_WarpPoint {
    G16_WarpPoint(float py, float px)
    {
        x = px;
        y = py;
    }
    ~G16_WarpPoint() {}
    float x, y;
};

// std::string as the original expands it here: out-of-line _Tidy (0x402700), _Grow (0x402980), _Eos (0x402960); the
// destructor is _Tidy(true) inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class G16_String {
public:
    G16_String(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    ~G16_String() { Free(); }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free()
    {
        if (ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, reserve = 0;
    }
    void Tidy(bool built);
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
    void Append(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            std::_Xlen();
        }
        if (0 < n) {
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

// FUNCTION: RALLYTROPHY 0x437220
// original: FUN_00437220 (fastcall; confirmation dialog, -1 while open, else the chosen answer)
// Twin of 0x437770 (tools/twins.py): same body on the same class; originals differ only in title id and EH table.
// History: analysis/history/unk_4303e0.md
int Game::ConfirmDialog(int a)
{
    int pressed = 0;
    Color color;
    if (g_keyPressedLeft && dialogChoice == 1) {
        dialogChoice = 0;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        g_mouseInput->SetPosition((Vec2*)&G16_WarpPoint(g_screenScaleY * 400.0f, g_screenScaleX * 496.0f));
        g_keyboardInput->ClearKeys();
    }
    if (g_keyPressedRight && dialogChoice == 0) {
        dialogChoice = 1;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        g_mouseInput->SetPosition((Vec2*)&G16_WarpPoint(g_screenScaleY * 400.0f, g_screenScaleX * 528.0f));
        g_keyboardInput->ClearKeys();
    }
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    if (yesRect->Contains(*g_mouseInput->GetPosition())) {
        dialogChoice = 0;
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    } else if (noRect->Contains(*g_mouseInput->GetPosition())) {
        dialogChoice = 1;
    }
    if (g_keyPressedReturn || g_leftButtonPressed) {
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
        g_keyboardInput->ClearKeys();
        soundSelect.Play();
        pressed = 1;
    }
    if (g_keyPressedEscape) {
        dialogChoice = 1;
        soundSelect.Play();
        pressed = 1;
        g_keyboardInput->ClearKeys();
    }
    DrawConfirmBackground();
    WrappedGlyphFont* t = smallText;
    float y = g_screenScaleY * 350.0f;
    color.value = g_menuItemColor;
    float x = g_screenScaleX * 512.0f;
    t->color.value = color.value;
    x -= t->GetWidth(GetText(0x21), 0) * 0.5f;
    t->Print(g_renderDevice, x, y, GetText(0x21), 0, 1.0f, 1.0f);
    G16_String text(GetText(0x22));
    text.Append("/");
    text.Append(GetText(0x23));
    y = g_screenScaleY * 387.0f;
    x = g_screenScaleX * 512.0f - t->GetWidth(text.c_str(), 0) * 0.5f;
    int sel = dialogChoice;
    if (sel == 0) {
        color.value = g_menuSelectedColor;
    }
    t->color.value = color.value;
    t->Print(g_renderDevice, x, y, GetText(0x22), 0, 1.0f, 1.0f);
    color.value = g_menuItemColor;
    t->color.value = color.value;
    x += t->GetWidth(GetText(0x22), 0);
    t->Print(g_renderDevice, x, y, "/", 0, 1.0f, 1.0f);
    x += t->GetWidth("/", 0);
    if (sel == 1) {
        color.value = g_menuSelectedColor;
    }
    t->color.value = color.value;
    t->Print(g_renderDevice, x, y, GetText(0x23), 0, 1.0f, 1.0f);
    t->SetColorObj(Color(g_menuItemColor));
    if (pressed) return dialogChoice;
    return -1;
}

// FUNCTION: RALLYTROPHY 0x437770
// Second modal confirmation (answers drawn as `a/b` under a title). Returns the answer, or -1 while the dialog
// stays open.
// Colour store goes through the inline SetColorObj(Color(...)) setter.
// History: analysis/history/unk_4303e0.md
int Game::FrameConfirmDialog(int unused)
{
    int pressed = 0;
    Color color;
    if (g_keyPressedLeft && dialogChoice == 1) {
        dialogChoice = 0;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        g_mouseInput->SetPosition((Vec2*)&G16_WarpPoint(g_screenScaleY * 400.0f, g_screenScaleX * 496.0f));
        g_keyboardInput->ClearKeys();
    }
    if (g_keyPressedRight && dialogChoice == 0) {
        dialogChoice = 1;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        g_mouseInput->SetPosition((Vec2*)&G16_WarpPoint(g_screenScaleY * 400.0f, g_screenScaleX * 528.0f));
        g_keyboardInput->ClearKeys();
    }
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    if (yesRect->Contains(*g_mouseInput->GetPosition())) {
        dialogChoice = 0;
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    } else if (noRect->Contains(*g_mouseInput->GetPosition())) {
        dialogChoice = 1;
    }
    if (g_keyPressedReturn || g_leftButtonPressed) {
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
        g_keyboardInput->ClearKeys();
        soundSelect.Play();
        pressed = 1;
    }
    if (g_keyPressedEscape) {
        dialogChoice = 1;
        soundSelect.Play();
        pressed = 1;
        g_keyboardInput->ClearKeys();
    }
    DrawConfirmBackground();
    WrappedGlyphFont* t = smallText;
    float y = g_screenScaleY * 350.0f;
    color.value = g_menuItemColor;
    float x = g_screenScaleX * 512.0f;
    t->color.value = color.value;
    x -= t->GetWidth(GetText(0x19d), 0) * 0.5f;
    t->Print(g_renderDevice, x, y, GetText(0x19d), 0, 1.0f, 1.0f);
    G16_String text(GetText(0x22));
    text.Append("/");
    text.Append(GetText(0x23));
    y = g_screenScaleY * 387.0f;
    x = g_screenScaleX * 512.0f - t->GetWidth(text.c_str(), 0) * 0.5f;
    int sel = dialogChoice;
    if (sel == 0) {
        color.value = g_menuSelectedColor;
    }
    t->color.value = color.value;
    t->Print(g_renderDevice, x, y, GetText(0x22), 0, 1.0f, 1.0f);
    color.value = g_menuItemColor;
    t->color.value = color.value;
    x += t->GetWidth(GetText(0x22), 0);
    t->Print(g_renderDevice, x, y, "/", 0, 1.0f, 1.0f);
    x += t->GetWidth("/", 0);
    if (sel == 1) {
        color.value = g_menuSelectedColor;
    }
    t->color.value = color.value;
    t->Print(g_renderDevice, x, y, GetText(0x23), 0, 1.0f, 1.0f);
    t->SetColorObj(Color(g_menuItemColor));
    if (pressed) return dialogChoice;
    return -1;
}

// ---- Group G17 (draft GH, continued) ----
// FUNCTION: RALLYTROPHY 0x437cc0
// Draws a size x 32 slice (u 0.2-0.3 of the full height) of the sprite at 0x1390dc at (x, y): one step of a bar.
// History: VC6 emits `fld x; fadd size` for `size + x` in any operand order; computing the right edge as
// `right = size; right += x` gives the original `fld size; fadd x`.
void Game::DrawBarStep(float x, float y, float size)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float h = g_screenScaleY * 32.0f;
    uvs[0].x = uvs[3].x = 0.2f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 0.3f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    float right = size;
    right += x;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = right;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->vf35(sprite1390dc);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x437e20
void Game::DrawBarSteps(float x, float y, float size, float step, int count)
{
    float cy = y;
    for (int i = 0; i < count; ++i) {
        DrawBarStep(x, cy, size);
        cy += step;
    }
}

// ---- module end (G1): the STL header statics' guard initialiser and atexit registration ----
// The numbers can shift if the TU gains function-local statics or reference-bound temporaries.

// FUNCTION: RALLYTROPHY 0x437e70
// SYMBOL: _$E23
typedef void Generated_437e70();

// FUNCTION: RALLYTROPHY 0x437e90
// SYMBOL: _$E22
typedef void Generated_437e90();

// TextRenderer allocation layout (constructor at 0x4a9520).
// 2026-12-15 (iteration 231): GameFont retired; the fonts are WrappedGlyphFont (include/unk_4acd60.h, ctor 0x4a9520, 0x150 bytes). Old text:
#if 0
class GameFont {
public:
    GameFont(RenderDevice* device, const char* name, float sx, float sy);
    BYTE data[0x150];
};
#endif

// FUNCTION: RALLYTROPHY 0x430cf0
// 2026-12-15 (iteration 219, EH findings C): tools/ehcheck.py: the original's FuncInfo has maxState 11 (states 0-4 = the five `new` expressions with operator delete cleanups,
// states 5-10 with no cleanup and no state store in the code) against 5 here. Whatever allocated the six dead states left no code; any declaration that reproduces them
// would be a phantom, so the function stays as it is (code exact, EH table short).
// 2026-12-15 (iteration 231, rung 0b): cause found. In the whole binary only this function and Config::Validate 0x4079c0 have no-cleanup unwind entries outside try blocks. VC6 makes exactly that from EH constructs in code it removes as dead: in a scratch compile `if (0) { G = new T(1); }` (T with an out-of-line ctor) or a `new` after a `return` gives one entry, parent = the enclosing state, no action, no state store; a dead call with a std::string temporary does too. Probe here: an `if (0)` block after the `if (!bigText)` block with six `new WrappedGlyphFont(...)` gives maxState 11, the original's parents, all bytes exact (ehcheck identical). Not landed: what the six dead statements were is unknown (no extra font name in the exe; only five font pointers), and invented dead code is not source. GameFont retired for the real WrappedGlyphFont (same bytes, its phantom ctor row is gone); the (TextRenderer*) casts stay until Game's five font members are typed WrappedGlyphFont* (include/unk_4303e0.h).
// 2026-12-15 (iteration 235): the casts are gone: Game's five font members are WrappedGlyphFont* (TextRenderer was the same class).
// 2026-12-24 (iteration 337): the 1.00 build has the same code here (0x42ee90) and maxState 5, exactly this source: the six dead states came with 1.01. They are numbered by
// text position, so the six dead `new` stand after the five live ones, each at function level (parent -1). A literal used only in dead code is not written to the object file, so
// the missing font names in the exe prove nothing. 16 live constructs tried: only an empty `try` leaves such states (two each), and it changes the code (438 or 442 bytes).
void Game::CreateTextRenderers()
{
    if (!bigText) {
        bigText = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/CounterFont", g_screenScaleX, g_screenScaleY);
        rankText = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/mpFont16", g_screenScaleX, g_screenScaleY);
        text1390c0 = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/mpfont20", g_screenScaleX, g_screenScaleY);
        smallText = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/mpFont32", g_screenScaleX, g_screenScaleY);
        text = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/mpfont32ariel", g_screenScaleX, g_screenScaleY);
    }
}

// FUNCTION: RALLYTROPHY 0x435de0
void Game::DrawLineBox(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    positions[0].x = positions[3].x = g_screenScaleX * x;
    positions[0].y = positions[1].y = g_screenScaleY * y;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[1].x = positions[2].x = (x + 512.0f) * g_screenScaleX;
    positions[2].y = positions[3].y = (y + 512.0f) * g_screenScaleY;
    g_renderDevice->vf35(sprite1390ec);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435f50
void Game::DrawLineLoadSave(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    positions[0].x = positions[3].x = g_screenScaleX * x;
    positions[0].y = positions[1].y = g_screenScaleY * y;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[1].x = positions[2].x = (x + 512.0f) * g_screenScaleX;
    positions[2].y = positions[3].y = (y + 128.0f) * g_screenScaleY;
    g_renderDevice->vf35(sprite1390f0);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4360c0
// Draws one cell of the flags atlas (sprite 0x1390f8: 4 columns x 16 rows) at (x, y), size (w, h) scaled to the screen.
// History: the frame was 8 bytes too small until the colour was initialised before the column/row temps (so they
// no longer share its slot); the x stores of vertices 1/2 are written 2-then-1 to match the original store order.
void Game::DrawFlag(float x, float y, float w, float h, int flag)
{
    Vec2 uvs[4], positions[4];
    Color color;
    color.value = 0xffffffff;
    int column = flag & 3;
    int row = flag >> 2;
    uvs[0].x = uvs[3].x = column * 0.25f;
    uvs[0].y = uvs[1].y = row * 0.0625f;
    uvs[2].x = uvs[1].x = (column + 1.0f) * 0.25f;
    uvs[2].y = uvs[3].y = (row + 1.0f) * 0.0625f;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[2].x = positions[1].x = g_screenScaleX * w + x;
    positions[2].y = positions[3].y = g_screenScaleY * h + y;
    g_renderDevice->vf35(flags);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

extern DWORD g_menuTitleColor;  // 0x508bfc

// The title position is a pair of plain (non-const) statics in the original: it multiplies memory by the scale.
static float G17_titleX = 54.0f;       // 0x4f75e4
static float G17_titleY = 142.0f;      // 0x4f75e8

// FUNCTION: RALLYTROPHY 0x437040
// Draws the main menu: background video, title, the seven labels (the current one highlighted), the frame and the
// mouse cursor. Presents unless noPresent is 1.
void Game::DrawMainMenu(int noPresent)
{
    // 2026-12-16 (iteration 248): was `MenuGame* game = (MenuGame*)this;` with the four video calls and DrawMenuFrame through `game->` (MenuGame is Game).
    HudPoint scale = *GetScale();
    WrappedGlyphFont* t = smallText;
    int i = 0;
    UpdateVideo();
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->vf38(0);
        RenderVideo();
        DrawVideo(1);
        t->SetColorObj(Color(g_menuTitleColor));
        t->scaleX = g_screenScaleX * 2.0f;
        t->scaleY = g_screenScaleY * 2.0f;
        t->Print(g_renderDevice, G17_titleX * g_screenScaleX, G17_titleY * g_screenScaleY, GetText(0x31), 0, 1.0f,
                 1.0f);
        t->SetScale(g_screenScaleX, g_screenScaleY);
        do {
            int current = (i == selection);
            Color col;
            HudPoint one;
            one.x = 1.0f;
            one.y = 1.0f;
            col.value = current ? g_menuSelectedColor : g_menuItemColor;
            t->color.value = col.value;
            t->Print(g_renderDevice, labels[i].x, labels[i].y, labels[i].text.c_str(), 0, one.x, one.y);
            i++;
        } while (i < 7);
        DrawMenuFrame(1, 6, 1, 1, 0, -1.0f);
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        if (noPresent != 1) {
            g_renderDevice->Present();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x436ed0
// Draws the dialog background: the sureBox sprite stretched over (256, 320)-(768, 448) of the 1024x768 layout.
void Game::DrawConfirmBackground()
{
    Vec2 uvs[4], positions[4];
    Color color;
    positions[0].x = positions[3].x = g_screenScaleX * 256.0f;
    positions[0].y = positions[1].y = g_screenScaleY * 320.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[1].x = positions[2].x = g_screenScaleX * 768.0f;
    positions[2].y = positions[3].y = g_screenScaleY * 448.0f;
    g_renderDevice->vf35(sureBox);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}
