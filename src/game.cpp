// Game (0x4303e0-0x437e9f): the front-end/game singleton at DAT_0056b0c8. Map: analysis/range-4303e0.md; class in
// include/game.h.
// Work groups: G1 (lifecycle, menu label ctor/dtor, module-end stubs; prefix G1_), G2..G17 (see the map).
// controller_input.h: the full ControllerInput (Refresh 0x497010, Unacquire 0x497060), included before rallytrophy.h.
#include "controller_input.h"
#include "debug_log.h"
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "hud_prims.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "slot_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "sound.h"
// The classes from here on are outside the precompiled part: MenuLabel::MenuLabel 0x430700 stands behind the first function that needs it, as in the original,
// not behind the ctype guard.
#pragma hdrstop
#include "game.h"
#include "bink_video.h"
#include "bitmap_ops.h"
#include "config_type.h"
#include "game_options.h"

// One menu music set (0x10 bytes, table at 0x4f7ae8): the tracks are played in turn.
struct MusicSet {
    int count;                         // 0x00: number of tracks in use
    int current;                       // 0x04: next track
    const char* tracks[2];             // 0x08
};
#include <math.h>
#include <memory>
#include <stdlib.h>
#include <string.h>
#include <vector>

// ---- Group G1 ----

#ifdef RT_LAYOUT_CHECKS
typedef char G1_sizeChk[sizeof(Game) == 0x139894 ? 1 : -1];
typedef char G1_menuChk[offsetof(Game, menu) == 0x2df4 ? 1 : -1];
typedef char G1_recChk[offsetof(Game, remoteRecords) == 0x139074 ? 1 : -1];
typedef char G1_namesChk[offsetof(Game, sfx) == 0x139490 ? 1 : -1];
#endif

// FUNCTION: RALLYTROPHY 0x4303e0
Game::Game()
{
    models.grouped = 1;
    selection = 0;
    screensActive = 0;
    bigText = 0;
    rankText = 0;
    text20 = 0;
    smallText = 0;
    text = 0;
    menuItems = 0;
    mouseCursor = 0;
    lineMain = 0;
    lineQuit = 0;
    lineSelect = 0;
    lineLong = 0;
    remoteRecords = 0;
    background = 0;
    video = 0;
    cursorWidth = cursorHeight = 24.0f;
    g_game = this;
    musicSet = 0;
    nextMusicSet = 0;
    fadeState = 2;
    fadeStart = 0;
    defaultMusicVolume = 100;
    dialogChoice = 1;
    unk0 = 0;
    save = new SaveGame;
    replayStore = new ReplayFiles;
    if (g_race.sessionScores) {
        remoteRecords = new RecordTable;
    }
}

// FUNCTION: RALLYTROPHY 0x430700
// SYMBOL: ??0MenuLabel@@QAE@XZ
// MenuLabel's inline constructor out of line for the vector iterators (folded with the other std::string-only ones).

// FUNCTION: RALLYTROPHY 0x430720
// SYMBOL: ??1MenuLabel@@QAE@XZ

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

extern char g_highscoresFile[];   // 0x4f75f0

// FUNCTION: RALLYTROPHY 0x4309b0
void Game::SaveHighscores()
{
    records.Save(g_highscoresFile);
}

// ---- Group G2 ----

// Defined without initialiser in the original's order: with a precompiled header the compiler lays them out from the last to the first.
int g_demoIndex;  // 0x508be0
int g_startDemo;  // 0x508bdc
extern float g_cpuGapsNovice, g_cpuGapsIntermediate, g_cpuGapsExpert, g_resetTimeAir, g_resetTimeJam, g_resetTimeOutOfTrack, g_resetTimeIllegal1, g_resetTimeIllegal2;  // 0x50150c, 0x501510, 0x501514, 0x501518, 0x50151c, 0x501520, 0x501524, 0x501528
extern ConfigKey g_gameIniKeys[12];

// FUNCTION: RALLYTROPHY 0x4309d0
// while(1){if(DAT_0057b9f4) goto cleanup;..} loop with the audio tail written out in each of cases 0-2 (no goto).
// History: analysis/history/game.md
void Game::Run() {
    Config config;
    config.Define(g_gameIniKeys, 12);
    config.Load("data/settings/game.ini", true, false, 0);
    carSelect.count = config.GetInt("NumberOfCars");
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
    records.LoadRecords(g_highscoresFile);
    CreateTextRenderers();
    CreateUiResources();
    BuildFrontEnd();
    if (video)
        video->EmptyStub();
    menu.ApplyDetailSettings(0);
    StartMusic();
    while (1) {
        if (g_quitRequested) goto G2_cleanup;
        int state = RunMainMenu();
        g_race.ftcRace = 0;
        if ((unsigned int)state <= 6) {
            switch (state) {
            case 0:
                SaveProgressFile("data/options.cfg"); g_race.arcadeMode = 0; g_race.damageEnabled = 1; g_race.dataCorrupted = 0;
                StartRace(); g_race.relayRace = 0;
                textures1.Clear();
                textures2.Clear();
                models.Clear();
                break;
            case 1:
                g_race.relayRace = 0; SaveProgressFile("data/options.cfg"); g_race.arcadeMode = 1; g_race.damageEnabled = 0; g_race.dataCorrupted = 0;
                RunArcade();
                textures1.Clear();
                textures2.Clear();
                models.Clear();
                break;
            case 4:
                g_race.relayRace = 0; SaveProgressFile("data/options.cfg"); g_race.arcadeMode = 0; g_race.damageEnabled = 1; g_race.dataCorrupted = 0;
                RunReplays();
                textures1.Clear();
                textures2.Clear();
                models.Clear();
                break;
            case 3: RunHighscores(); break;
            case 5: StopMusic(); RunCredits(); SwitchMusic(0, 0); break;
            case 6: if (g_startDemo) RunDemo(); else goto G2_cleanup; break;
            case 2: RunOptionsMenu(); break;
            }
        }
    }
G2_cleanup:
    StopMusic();
    records.Save(g_highscoresFile);
    ReleaseMenus();
    ReleaseFrontEnd();
    DeleteTextRenderers();
}

// ---- Group G11 (draft GB) ----

// Private Game view for group G11. The complete Game layout is being assembled
// in parallel; only fields touched by this group are named here.
extern RenderDevice* g_renderDevice;  // 0x56b0ac

// FUNCTION: RALLYTROPHY 0x430cf0
// The original's unwind table has maxState 11 (states 0-4 are the five `new` expressions, 5-10 have no cleanup and no state store in the code) against 5
// here, so its EH table is not reproduced (the code is exact). In the whole binary only this function and Config::Validate 0x4079c0 have no-cleanup unwind
// entries outside try blocks. VC6 makes such entries from EH constructs in code it removes as dead: in a scratch compile `if (0) { G = new T(1); }` (T with an
// out-of-line constructor) or a `new` after a `return` gives one entry, and an `if (0)` block with six `new WrappedGlyphFont(...)` after the `if (!bigText)`
// block gives the original's maxState 11 and parents, all bytes exact. It is not in the source: what the six dead statements were is unknown (no extra font
// name in the exe, but a literal used only in dead code is not written to the object file). The 1.00 build (0x42ee90) has maxState 5, exactly this source:
// the dead states came with 1.01. Value classes with empty constructors and destructors as arguments or temporaries and inline helpers do not make such
// states; an empty `try` does (two each) but changes the code, and three dead `try` blocks move the frame slot in all five cleanups. In the linked program
// these 48 bytes (0x4e7a98) are what .rdata is short of.
void Game::CreateTextRenderers()
{
    if (!bigText) {
        bigText = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/CounterFont", g_screenScale.x, g_screenScale.y);
        rankText = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/mpFont16", g_screenScale.x, g_screenScale.y);
        text20 = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/mpfont20", g_screenScale.x, g_screenScale.y);
        smallText = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/mpFont32", g_screenScale.x, g_screenScale.y);
        text = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/mpfont32ariel", g_screenScale.x, g_screenScale.y);
    }
}

// FUNCTION: RALLYTROPHY 0x430eb0
void Game::DeleteTextRenderers() {
    delete bigText;
    delete rankText;
    delete text20;
    delete smallText;
    delete text;
    bigText = 0;
    rankText = 0;
    text20 = 0;
    smallText = 0;
    text = 0;
}

// ---- Group G3 ----

// Label layout constants (separate .rdata objects; the original multiplies const * scale).
static float g_mainMenuFirstRowY = 262.0f;         // 0x4f75d8
static float g_mainMenuRowStep = 42.0f;            // 0x4f75dc
static float g_mainMenuTextX = 54.0f;           // 0x4f75e0
static float g_mainMenuTitleX = 54.0f;       // 0x4f75e4
static float g_mainMenuTitleY = 142.0f;      // 0x4f75e8
static float g_mainMenuBackY = 610.0f;          // 0x4f75ec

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
// History: analysis/history/game.md
void Game::BuildFrontEnd()
{
    if (screensActive != 0) {
        return;
    }
    float xs = g_renderDevice->GetWidth() * 0.0009765625f;
    screensActive = 1;
    float ys = g_renderDevice->GetHeight() * 0.0013020834f;
    background = new LoadingScreen(g_renderDevice, "data/menu/ImageMainMenu.tga", 1, 1);
    background->SetBlend(5, 6);
    lineMain = new Sprite("linemain");
    lineQuit = new Sprite("linequit");
    lineSelect = new Sprite("lineselect");
    lineLong = new Sprite("linelong");
    lineMain->texture = new Texture("data/menu/linemain.tga", 0x841, 1);
    lineQuit->texture = new Texture("data/menu/linequit.tga", 0x841, 1);
    lineSelect->texture = new Texture("data/menu/lineselect.tga", 0x841, 1);
    lineLong->texture = new Texture("data/menu/linelong.tga", 0x841, 1);
    lineMain->texture->Upload(g_renderDevice);
    lineQuit->texture->Upload(g_renderDevice);
    lineSelect->texture->Upload(g_renderDevice);
    lineLong->texture->Upload(g_renderDevice);
    lineMain->flags = 2;
    lineMain->materialSources = 15;
    G3_QUADM(lineMain->emissive, 1.0f);
    lineMain->srcBlend = 5;
    lineMain->destBlend = 6;
    G3_QUADM(lineMain->diffuse, 1.0f);
    lineMain->alphaOp = 2;
    lineQuit->flags = 2;
    lineQuit->materialSources = 15;
    G3_QUADM(lineQuit->emissive, 1.0f);
    lineQuit->srcBlend = 5;
    lineQuit->destBlend = 6;
    G3_QUADM(lineQuit->diffuse, 1.0f);
    lineQuit->alphaOp = 2;
    lineSelect->flags = 2;
    lineSelect->materialSources = 15;
    G3_QUADM(lineSelect->emissive, 1.0f);
    lineSelect->srcBlend = 5;
    lineSelect->destBlend = 6;
    G3_QUADM(lineSelect->diffuse, 1.0f);
    lineSelect->alphaOp = 2;
    lineLong->flags = 2;
    lineLong->materialSources = 15;
    G3_QUADM(lineLong->emissive, 1.0f);
    lineLong->srcBlend = 5;
    lineLong->destBlend = 6;
    G3_QUADM(lineLong->diffuse, 1.0f);
    lineLong->alphaOp = 2;
    lineBox = new Sprite();
    lineBox->texture = new Texture("data/menu/linebox.tga", 0x841, 0);
    lineBox->texture->Upload(g_renderDevice);
    lineBox->flags = 2;
    lineBox->materialSources = 15;
    lineBox->srcBlend = 5;
    G3_Quad(lineBox->emissive, 1.0f);
    lineBox->destBlend = 6;
    G3_Quad(lineBox->diffuse, 1.0f);
    lineBox->alphaOp = 2;
    lineLoadSave = new Sprite();
    lineLoadSave->texture = new Texture("data/menu/lineloadsave.tga", 0x841, 0);
    lineLoadSave->texture->Upload(g_renderDevice);
    lineLoadSave->flags = 2;
    lineLoadSave->materialSources = 15;
    lineLoadSave->srcBlend = 5;
    G3_Quad(lineLoadSave->emissive, 1.0f);
    lineLoadSave->destBlend = 6;
    G3_Quad(lineLoadSave->diffuse, 1.0f);
    lineLoadSave->alphaOp = 2;
    mouseCursor = new Sprite("MouseCursor");
    mouseCursor->texture = new Texture("data/menu/MouseCursor.tga", 0x41, 1);
    mouseCursor->texture->Upload(g_renderDevice);
    mouseCursor->flags = 2;
    mouseCursor->materialSources = 15;
    mouseCursor->srcBlend = 5;
    G3_Quad(mouseCursor->emissive, 1.0f);
    mouseCursor->destBlend = 6;
    G3_Quad(mouseCursor->diffuse, 1.0f);
    mouseCursor->alphaOp = 2;
    labels[0].text = GetText(0x29);
    labels[1].text = GetText(0x2a);
    labels[2].text = GetText(0x2c);
    labels[3].text = GetText(0x2d);
    labels[4].text = GetText(0x19e);
    labels[5].text = GetText(0x2f);
    labels[6].text = GetText(0x30);
    float y = g_mainMenuFirstRowY * ys;
    for (int i = 0; i < 7; i++) {
        labels[i].unk20 = -1;
        labels[i].height = (float)smallText->lineHeight;
        labels[i].width = smallText->GetWidth(labels[i].text.c_str(), 1);
        labels[i].SetX(g_mainMenuTextX * xs);
        labels[i].y = y;
        y += g_mainMenuRowStep * ys;
    }
    labels[6].y = g_mainMenuBackY * ys;
    G3_Setup(&menu, this);
    if (!g_race.networkGame) {
        ((MenuScreen*)&gameModes)->Setup(this);
    }
    ((MenuScreen*)&lobby)->Setup(this);
    ((MenuScreen*)&playerName)->Setup(this);
    if (!g_race.networkGame) {
        ((MenuScreen*)&gameSettings)->Setup(this);
        ((MenuScreen*)&highScores)->Setup(this);
        ((MenuScreen*)&loadGame)->Setup(this);
        ((MenuScreen*)&replays)->Setup(this);
        ((MenuScreen*)&slots)->Setup(this);
    }
    std::string name("data/video/menu");
    char number[8];
    itoa(rand() % 11 + 1, number, 10);
    name += number;
    name += ".bik";
    video = new BinkVideo(name.c_str(), g_renderDevice, 0);
    videoFinished = 0;
    LoadMainMenuLayout();
}

// ---- Group G4 ----

char g_highscoresFile[] = "data/highscores/highscores.hs";  // 0x4f75f0
char g_unusedText[] = " N";                                  // 0x4f7610: nothing reads it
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
// game.ini keys (0x4f7688)
ConfigKey g_gameIniKeys[12] = {
    { "NumberOfCars", CONFIG_INT },        { "NumberOfTracks", CONFIG_INT },       { "TorqueMultiplier", CONFIG_FLOAT },
    { "DefaultMusicVolume", CONFIG_INT },  { "ResetTimeAir", CONFIG_FLOAT },         { "ResetTimeJam", CONFIG_FLOAT },
    { "ResetTimeOutOfTrack", CONFIG_FLOAT }, { "ResetTimeIllegal1", CONFIG_FLOAT },    { "ResetTimeIllegal2", CONFIG_FLOAT },
    { "CPUGapsNovice", CONFIG_FLOAT },       { "CPUGapsIntermediate", CONFIG_FLOAT },  { "CPUGapsExpert", CONFIG_FLOAT },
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
int g_opponentCarModels[3][5] = {   // 0x4f7bc8
    { 1, 3, 7, 5, 1 },
    { 3, 9, 15, 17, 13 },
    { 21, 19, 17, 11, 13 },
};
// A structure per rally (the table is aligned to 8 in the original, an array of int is not).
struct ArcadeRallyTyres { int leg[2]; };
ArcadeRallyTyres g_arcadeTyreDynamics[5] = {   // 0x4f7c08
    { 1, 1 },
    { 1, 3 },
    { 0, 0 },
    { 4, 4 },
    { 1, 1 },
};
struct ArcadeOpponent {
    const char* name;
    int nationality;
};
ArcadeOpponent g_opponents[3][5] = {   // 0x4f7c30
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
static char g_sfxFileKey[] = "Sfx00File";
static char g_sfxHeightKey[] = "Sfx00Height";
static char g_sfxVolumeKey[] = "Sfx00Volume";
static char g_sfxAttenuationKey[] = "Sfx00Attenuation";
// demo.ini keys (0x4f7ce0)
static ConfigKey g_demoKeys[9] = {
    { "Demo1Car", CONFIG_INT }, { "Demo1Track", CONFIG_INT }, { "Demo1Stage", CONFIG_INT },
    { "Demo2Car", CONFIG_INT }, { "Demo2Track", CONFIG_INT }, { "Demo2Stage", CONFIG_INT },
    { "Demo3Car", CONFIG_INT }, { "Demo3Track", CONFIG_INT }, { "Demo3Stage", CONFIG_INT },
};



// FUNCTION: RALLYTROPHY 0x431c50
void Game::ReleaseFrontEnd()
{
    if (screensActive) {
        screensActive = 0;
        ((MenuScreen*)&menu)->Release();
        if (!g_race.networkGame) {
            ((MenuScreen*)&gameModes)->Release();
        }
        ((MenuScreen*)&lobby)->Release();
        ((MenuScreen*)&playerName)->Release();
        if (!g_race.networkGame) {
            ((MenuScreen*)&gameSettings)->Release();
            ((MenuScreen*)&highScores)->Release();
            ((MenuScreen*)&loadGame)->Release();
            ((MenuScreen*)&replays)->Release();
            ((MenuScreen*)&slots)->Release();
        }
        if (mouseCursor) {
            delete mouseCursor->texture;
        }
        delete mouseCursor;
        delete background;
        delete video;
        if (lineMain) {
            delete lineMain->texture;
        }
        if (lineQuit) {
            delete lineQuit->texture;
        }
        if (lineSelect) {
            delete lineSelect->texture;
        }
        if (lineLong) {
            delete lineLong->texture;
        }
        Sprite* a = lineBox;
        if (a) {
            delete a->texture;
        }
        Sprite* b = lineLoadSave;
        if (b) {
            delete b->texture;
        }
        delete lineMain;
        delete lineQuit;
        delete lineSelect;
        delete lineLong;
        delete a;
        delete b;
        lineMain = 0;
        lineQuit = 0;
        lineSelect = 0;
        lineLong = 0;
        lineBox = 0;
        lineLoadSave = 0;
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
    menuItems->flags = 2;
    menuItems->materialSources = 0xf;
    menuItems->srcBlend = 5;
    Sprite::SetColor(menuItems->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    menuItems->destBlend = 6;
    Sprite::SetColor(menuItems->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    menuItems->alphaOp = 2;

    Sprite* pace = new Sprite();
    pace->texture = new Texture("data/global/overlay/pacenotes.tga", 0x41, 1);
    pace->texture->Upload(g_renderDevice);
    Sprite::SetColor(pace->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    pace->flags = 2;
    pace->materialSources = 0xf;
    Sprite::SetColor(pace->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    pace->srcBlend = 5;
    pace->destBlend = 6;
    pace->alphaOp = 4;
    paceNotes = pace;

    flags = new Sprite();
    flags->texture = new Texture("data/extras/Flags.tga", 0x45, 1);
    flags->texture->Upload(g_renderDevice);
    flags->flags = 2;
    flags->materialSources = 0xf;
    flags->srcBlend = 5;
    Sprite::SetColor(flags->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    flags->destBlend = 6;
    Sprite::SetColor(flags->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    flags->alphaOp = 2;

    sureBox = new Sprite();
    sureBox->texture = new Texture("data/menu/surebox.tga", 0x841, 1);
    sureBox->texture->Upload(g_renderDevice);
    sureBox->flags = 2;
    sureBox->materialSources = 0xf;
    sureBox->srcBlend = 5;
    Sprite::SetColor(sureBox->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    sureBox->destBlend = 6;
    Sprite::SetColor(sureBox->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    sureBox->alphaOp = 2;

    Vec2 p1;
    Vec2 p2;
    p1.x = 420.0f;
    p2.x = 512.0f;
    p1.y = 385.0f;
    p2.y = 427.0f;
    yesRect = new UIRect(p1, p2);
    p1.x = 512.0f;
    p2.x = 604.0f;
    noRect = new UIRect(p1, p2);

    Config config;
    config.Define(g_soundsKeys, 0x80);
    config.Load("data/soundfx/3dsounds.ini", true, false, 0);
    for (int i = 0; i < 32; i++) {
        SfxRecord& record = sfx[i];
        int tens = '0' + i / 10;
        int ones = '0' + i % 10;
        g_sfxFileKey[3] = tens;
        g_sfxHeightKey[3] = tens;
        g_sfxVolumeKey[3] = tens;
        g_sfxAttenuationKey[3] = tens;
        g_sfxFileKey[4] = ones;
        g_sfxHeightKey[4] = ones;
        g_sfxVolumeKey[4] = ones;
        g_sfxAttenuationKey[4] = ones;
        record.file = config.GetString(g_sfxFileKey);
        record.height = config.GetFloat(g_sfxHeightKey);
        record.volume = config.GetInt(g_sfxVolumeKey);
        const Vec2& att = config.GetVector2(g_sfxAttenuationKey);
        record.attenuation[0] = att.x;
        record.attenuation[1] = att.y;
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
    ((MenuScreen*)&carSelect)->Setup(this);

    meters = new Sprite();
    meters->texture = new Texture("data/global/overlay/overlayMetersDis.tga", 0x45, 1);
    meters->texture->Upload(g_renderDevice);
    meters->srcBlend = 5;
    meters->destBlend = 6;
    meters->colorOp = 2;
    meters->alphaOp = 2;
    meters->materialSources = 0xf;
    Sprite::SetColor(meters->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    Sprite::SetColor(meters->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    meters->flags = 2;

    indicators = new Sprite();
    indicators->texture = new Texture("data/global/overlay/overlayIndicators.tga", 0x45, 1);
    indicators->texture->Upload(g_renderDevice);
    indicators->srcBlend = 5;
    indicators->destBlend = 6;
    indicators->colorOp = 2;
    indicators->alphaOp = 2;
    indicators->materialSources = 0xf;
    Sprite::SetColor(indicators->emissive, 0.0f, 0.0f, 0.0f, 0.0f);
    Sprite::SetColor(indicators->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    indicators->flags = 2;

    gearFonts = new Sprite();
    gearFonts->texture = new Texture("data/global/overlay/overlayGearFonts.tga", 0x45, 1);
    gearFonts->texture->Upload(g_renderDevice);
    gearFonts->srcBlend = 5;
    gearFonts->destBlend = 6;
    gearFonts->colorOp = 2;
    gearFonts->alphaOp = 2;
    gearFonts->materialSources = 0xf;
    Sprite::SetColor(gearFonts->emissive, 0.0f, 0.0f, 0.0f, 0.0f);
    Sprite::SetColor(gearFonts->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    gearFonts->flags = 2;

    service.LoadTextures(this);
}

// ---- Group G5 ----

// FUNCTION: RALLYTROPHY 0x4327d0
// Frees the menu sprites and hit rectangles, stops and releases the four menu sounds, then unloads the screens.
void Game::ReleaseMenus()
{
    if (menuItems) delete menuItems->texture;
    delete menuItems;
    menuItems = 0;
    if (flags) delete flags->texture;
    delete flags;
    if (sureBox) delete sureBox->texture;
    delete sureBox;
    delete paceNotes->texture;
    delete paceNotes;
    delete yesRect;
    delete noRect;
    delete meters->texture;
    delete meters;
    delete indicators->texture;
    delete indicators;
    delete gearFonts->texture;
    delete gearFonts;
    g_soundSystem->Stop(&soundMove);
    g_soundSystem->Stop(&soundSelect);
    g_soundSystem->Stop(&soundBack);
    g_soundSystem->Stop(&soundLimit);
    g_soundSystem->ReleaseSample(soundMove.sample);
    g_soundSystem->ReleaseSample(soundSelect.sample);
    g_soundSystem->ReleaseSample(soundBack.sample);
    g_soundSystem->ReleaseSample(soundLimit.sample);
    trackSelect.Release();
    carSelect.Release();
    service.UnloadTextures();
}

// FUNCTION: RALLYTROPHY 0x4329e0
Vec2* Game::GetScale()
{
    scale.x = 1.0f;
    scale.y = 1.0f;
    return &scale;
}

// FUNCTION: RALLYTROPHY 0x432a00
Sprite* Game::GetMenuItems() { return menuItems; }

// FUNCTION: RALLYTROPHY 0x432a10
void Game::UpdateVideo()
{
    if (videoFinished == 0 && video != 0 && video->Update() == -1)
        videoFinished = 1;
}

// FUNCTION: RALLYTROPHY 0x432a40
void Game::RenderVideo()
{
    if (video) video->Render(g_renderDevice);
}

// FUNCTION: RALLYTROPHY 0x432a60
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

// FUNCTION: RALLYTROPHY 0x432aa0
// History: analysis/history/game.md
// Starts the menu music: set 0, track 0, volume 0.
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
    int volume = g_volumes.ingameMusic * 127 / 100;
    if (mode == 0 || mode == 3 || mode == 2) {
        volume = g_volumes.menuMusic;
    }
    g_soundSystem->SetStreamVolume(volume);
    musicVolume = volume;
}

// FUNCTION: RALLYTROPHY 0x432c00
// Per-frame: runs the music crossfade (500 ms out, then 500 ms in) and applies the music and effect volumes.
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
        fade = g_volumes.ingameMusic * fade / 100;
    } else {
        fade = g_volumes.menuMusic * fade / 100;
    }
    if (fade != musicVolume && g_soundSystem) {
        g_soundSystem->SetStreamVolume(fade);
    }
    musicVolume = fade;
    fade = g_volumes.effects * 100 / 100;
    soundMove.SetVolume(fade);
    soundSelect.SetVolume(fade);
    soundBack.SetVolume(fade);
    soundLimit.SetVolume(fade);
}



// ---- Group G6 ----

// FUNCTION: RALLYTROPHY 0x432e10
// History: analysis/history/game.md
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
    g_startDemo = 0;
    wait = 0;
    changed = 0;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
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
                if (rects[i]->Contains(*g_mouseInput->GetPosition()))
                    selection = i;
            }
        }
        if (g_keyPressed[VK_ESCAPE] && ConfirmExit(0)) {
            changed = 1;
        }
        wait = 0;
        if (g_keyPressed[VK_RETURN] || g_leftButtonPressed) {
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
        if (g_keyPressed[VK_DOWN])
            selected = 1;
        if (g_keyPressed[VK_UP])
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
                rects[i]->Contains(*g_mouseInput->GetPosition())) {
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

extern int g_carsCreated;               // number of cars created so far [0x508f60]

// The menu's choice read through accessors: a value from an accessor is a register web of its own, which StartRace needs for the stage and
// RunArcade for the rally.
// fakematch: 2026-12-25 (iteration 363, untagged until now): the two accessors are ours; with the member curStage StartRace is 2452 bytes long instead of 2435, with curRally 1096 bytes of RunArcade differ.
static inline int SelectedRally(const TrackSelectMenu& tracks) { return tracks.curRally; }
static inline int SelectedStage(const TrackSelectMenu& tracks) { return tracks.curStage; }
// The tyres of a leg (0 or 1) of an arcade rally (1 to 5); inferred from the register its value has in RunArcade.
// fakematch: 2026-12-25 (iteration 363, untagged until now): ours and used once; the table read written out gives 12 differing bytes in RunArcade.
static inline int ArcadeTyres(int rally, int leg) { return g_arcadeTyreDynamics[rally - 1].leg[leg]; }

// FUNCTION: RALLYTROPHY 0x433220
// Matches with: case 0 sets state, then limit from `r != 0` in its own if/else; the selection read through accessors of the screen; saved
// stages/first stored after the player loops; the car local before service.Run and the split SaveRelay test.
// History: analysis/history/game.md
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
    int carModel[6];
    int automaticGears[6];
    if (g_race.relayRace && save->LoadRelay()) {
        rally = race.m_rally;
        stage = race.m_stageNumber;
        state = 5;
        resumed = 1;
    }
    int limit = 4;
    while (state < limit) {
        switch (state) {
        case 0: {
            int r = gameModes.Run(this);
            if (r == -1) {
                state = 99;
                break;
            }
            g_race.gameMode = r;
            if (r == 3) {
                state = 2;
                g_options.playerCount = 1;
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
            int r = gameSettings.Run(this);
            if (r == -1) {
                state = 0;
            } else if (r == 4) {
                state = 2;
            } else if (r == 3) {
                if (loadGame.Run(this) == -1) {
                    state = 1;
                } else {
                    state = 5;
                    resumed = 1;
                    rally = race.m_rally;
                    stage = race.m_stageNumber;
                }
            }
            break;
        }
        case 2:
            if (playerName.Open(this, 0) == -1) {
                state = g_race.gameMode != MODE_TIME_TRIAL;
            } else {
                state = 3;
            }
            break;
        case 3: {
            int i;
            for (i = 0; i < g_options.playerCount;) {
                if (carSelect.Run(this, i, 0) == -1) {
                    if (i == 0) {
                        state = 2;
                        break;
                    }
                    i--;
                } else {
                    carModel[i] = carSelect.SelectedCar();
                    automaticGears[i] = carSelect.SelectedAutomaticGears();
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
                if (g_race.gameMode >= MODE_SINGLE_STAGE) {
                    stage = SelectedStage(trackSelect) + 1;
                }
            }
            break;
        }
    }
    if (state == 99) {
        return -1;
    }
    g_race.lapCount = 1;
    int rallies = 1;
    if (g_race.gameMode == MODE_CHAMPIONSHIP) {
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
        g_race.ftcRace = 0;
        if (g_options.playerCount == 1 && (carModel[0] & 1)) {
            g_race.ftcRace = 1;
        }
        for (i = 0; i < g_options.playerCount; i++) {
            Player* player = new Player(i + 1, 0);
            player->SetName(g_options.playerNames[i]);
            player->SetNationality(g_options.playerNationalities[i]);
            player->SetCarModel(carModel[i] + 1);
            player->SetAutomaticGears(automaticGears[i]);
            player->CreateCar();
            player->active = 0;
            race.AddPlayer(player);
        }
        if (g_race.gameMode != MODE_TIME_TRIAL) {
            for (i = 0; i < 20 - g_options.playerCount; i++) {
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
            if (g_race.gameMode >= MODE_SINGLE_STAGE) {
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
            first = race.m_stageNumber;
            stages = tracks->GetStageCount(rally);
            savedStages = stages;
            savedFirst = 1;
            stages += 1 - first;
            resumed = 0;
            for (int k = 1; k < rally; k++) {
                int n = tracks->GetStageCount(k);
                if (n > g_unlocks.stages[k - 1]) {
                    g_unlocks.stages[k - 1] = n;
                }
            }
            if (first <= 1) {
                if (rally - 1 > g_unlocks.rallies) {
                    g_unlocks.rallies = rally - 1;
                }
            } else {
                if (rally > g_unlocks.rallies) {
                    g_unlocks.rallies = rally;
                }
                if (first > g_unlocks.stages[rally - 1]) {
                    g_unlocks.stages[rally - 1] = first;
                }
            }
        }
        if (g_race.gameMode == MODE_CHAMPIONSHIP && first == 1) {
            ShowCountryVideo(rally);
        }
        while (stages > 0) {
            int batch = stages;
            if (stages >= 2) {
                batch = 2;
            }
            service.Init(rally, first, batch);
            ((MenuScreen*)&service)->Setup(this);
            race.SaveSnapshots(2, 1);
            for (int p = 0; p < g_options.playerCount; p++) {
                race.m_localPlayer = race.m_localPlayers[p];
                Car* car = race.m_localPlayer->car;
                if (service.Run(this, p, car) == -1) {
                    ((MenuScreen*)&service)->Release();
                    return -1;
                }
            }
            ((MenuScreen*)&service)->Release();
            if (g_race.relayRace) {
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
                    if (g_race.gameMode == MODE_CHAMPIONSHIP) {
                        DEBUG_LOG("SetChampionshipUpdate");
                        race.m_finalStage = 1;
                        if (rallies == 1) {
                            b = 1;
                        }
                    }
                    if (g_race.gameMode <= MODE_SINGLE_RALLY) {
                        a = 1;
                    }
                } else {
                    race.m_finalStage = 0;
                }
                race.m_rally = rally;
                race.m_stageNumber = first;
                ReleaseFrontEnd();
                session.EmptyStub();
                int result = session.Run(&race, 0, a, b);
                race.RestoreSnapshots(1, 1);
                session.Shutdown();
                if (g_race.relayRace && !(first & 1)) {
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
                    race.m_runEnded = 0;
                    race.RestoreSnapshots(2, 1);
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
    if (g_race.gameMode == MODE_CHAMPIONSHIP) {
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

extern int g_carsCreated;  // 0x508f60

// FUNCTION: RALLYTROPHY 0x433bc0
// What makes it match:
// - Case 3 sets `state = 4` first and reads the choice through SelectedCar() / SelectedPair(), as StartRace does: state is then live while the screen's
//   address is held, so the address takes ebx, the zero is reloaded on the back edge and the state loop has the original's shape.
// - `this` has to outrank r2 (a tie goes to r2): SelectedRally() adds one web in a block with `this`.
// - The four exits are `return -1;` as in StartRace, not `goto done`: with the gotos every definition of rally was stored to memory at once, now the state
//   loop keeps rally in ebp.
// - The opponents go through Player's setters; first, leg and tyres are values of their own.
// The two-dimensional opponent and tyre tables are for reading only (no byte depends on them).
// Game::Run calls RunArcade for main menu entry 1 after setting DAT_00501458 = 1 / DAT_0050145c = 0; DAT_00501458 is the arcade flag
// (TrackSelectMenu::LoadRallyData shows record->arcadeTime instead of record->time when it is set; SaveGame::SaveSlot writes savegame/arcade<slot>.SAV for
// it) and DAT_0050145c the damage switch (off here). The body races the player against five AI cars (data/AI/ai1.ini, names / icons / classes from the
// per-rally opponent tables DAT_004f7c30 / DAT_004f7bc8) over each rally's arcade stages (TrackSelectMenu::rally[].firstArcade / numArcade,
// GetArcadeStageCount) and on a resumed save unlocks the arcade stages (DAT_005014b0) and rallies (DAT_0050149c) reached. StartRace 0x433220 is entry 0,
// the rally mode.
// History: analysis/history/game.md
int Game::RunArcade()
{
    g_carsCreated = 0;
    SingleRace mode;
    // Locals as the frame shows them: rally/stage/count/n/s are the current rally, its stage, the number of rallies
    // left to drive, the stages left in this rally and the next stage; state is the front-end state machine.
    int state, carModel, stage, rally, automaticGears, resumed, limit, count, k;
    Player* local;
    state = 0;
    carModel = 0;
    stage = 1;
    rally = 1;
    automaticGears = 1;
    resumed = 0;
    limit = 4;
    for (;;) {
        switch (state) {
        case 0: {
            int r = gameModes.Run(this);
            if (r == -1) {
                state = 99;
                break;
            }
            state = 1;
            g_race.gameMode = r;
            limit = (r != 0) + 4;
            continue;
        }
        case 1: {
            int r = gameSettings.Run(this);
            if (r == -1) {
                state = 0;
            } else if (r == 4) {
                state = 2;
            } else if (r == 3) {
                if (loadGame.Run(this) == -1) {
                    state = 1;
                } else {
                    rally = mode.m_rally;
                    state = 5;
                    resumed = 1;
                    stage = mode.m_stageNumber;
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
            if (carSelect.Run(this, 0, 0) == -1) {
                state = 0;
            } else {
                state = 4;
                carModel = carSelect.SelectedCar();
                automaticGears = carSelect.SelectedAutomaticGears();
            }
            break;
        case 4:
            if (trackSelect.Open(this, 1) == -1) {
                state = 3;
            } else {
                rally = SelectedRally(trackSelect) + 1;
                state = 5;
                if (g_race.gameMode == MODE_SINGLE_STAGE) {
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
    g_options.playerCount = 1;
    count = 1;
    if (g_race.gameMode == MODE_CHAMPIONSHIP) {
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
        p->SetName(g_options.playerNames[0]);
        p->SetNationality(g_options.playerNationalities[0]);
        p->SetCarModel(carModel + 1);
        p->startSlot = 6;
        p->SetAutomaticGears(automaticGears);
        p->CreateCar();
        mode.AddPlayer(p);
        for (k = 0; k < 5; k++) {
            Player* ai = new Player((int)"data/AI/ai1.ini");
            ai->SetCarModel(g_opponentCarModels[g_options.difficulty][k]);
            ai->SetAutomaticGears(1);
            ai->startSlot = k + 1;
            ai->SetName(g_opponents[g_options.difficulty][k].name);
            ai->SetNationality(g_opponents[g_options.difficulty][k].nationality);
            mode.AddPlayer(ai);
        }
    }
    local = mode.m_localPlayer;
    trackSelect.LoadRallyData();
    for (; count > 0; count--, rally++) {
        int s, n, s0, n0;
        if (g_race.gameMode == MODE_SINGLE_STAGE) {
            s = stage;
            n = 1;
        } else {
            s = trackSelect.rally[rally - 1].firstArcade + 1;
            n = trackSelect.rally[rally - 1].numArcade;
        }
        if (resumed) {
            for (k = 1; k < rally; k++) {
                int stages = trackSelect.GetArcadeStageCount(k);
                if (stages > g_unlocks.arcadeStages[k - 1]) {
                    g_unlocks.arcadeStages[k - 1] = stages;
                }
            }
            int reached = s - trackSelect.rally[rally - 1].firstArcade;
            if (reached <= 1) {
                if (rally - 1 > g_unlocks.arcadeRallies) {
                    g_unlocks.arcadeRallies = rally - 1;
                }
            } else {
                if (rally > g_unlocks.arcadeRallies) {
                    g_unlocks.arcadeRallies = rally;
                }
                if (reached > g_unlocks.arcadeStages[rally - 1]) {
                    g_unlocks.arcadeStages[rally - 1] = reached;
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
        if (g_race.gameMode == MODE_CHAMPIONSHIP && s == trackSelect.rally[rally - 1].firstArcade + 1) {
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
                    if (g_race.gameMode == MODE_CHAMPIONSHIP) {
                        mode.m_finalStage = 1;
                        if (count == 1) {
                            lastB = 1;
                        }
                    }
                    if (g_race.gameMode <= MODE_SINGLE_RALLY) {
                        lastA = 1;
                    }
                } else {
                    mode.m_finalStage = 0;
                }
                mode.m_rally = rally;
                mode.m_stageNumber = s;
                ReleaseFrontEnd();
                session.EmptyStub();
                // The original holds each of these three values in a register of its own.
                int first = trackSelect.rally[rally - 1].firstArcade + 1;
                int leg = s - first;
                mode.SetTyreDynamics(ArcadeTyres(rally, leg));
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
                    mode.m_runEnded = 0;
                    n = n0;
                    break;
                }
            }
            SwitchMusic(0, 0);
        }
    }
    if (g_race.gameMode == MODE_CHAMPIONSHIP && mode.m_localPlayer->rank == 1) {
        StopMusic();
        PlayVictoryVideo();
        SwitchMusic(0, 0);
    }
    return -1;
}

// ---- Group G9 ----

extern int g_carsCreated;  // 0x508f60

// original: FUN_00434300 (thiscall; the alternative entry used when T_56b0b8::FUN_004853d0() is set)
// FUNCTION: RALLYTROPHY 0x434300
void Game::RunNetworkGame()
{
    g_carsCreated = 0;
    LoadingScreen* image = new LoadingScreen(g_renderDevice, "data/menu/loading0.tga", 0, 1);
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    g_renderDevice->BeginScene();
    g_renderDevice->EnableLights(0);
    image->Draw(g_renderDevice, 0);
    g_renderDevice->EndScene();
    g_renderDevice->Present();
    delete image;
    g_race.networkGame = 1;
    g_race.arcadeMode = 0;
    g_race.damageEnabled = 1;
    g_race.gameMode = MODE_SINGLE_STAGE;
    g_options.playerCount = 1;
    Config config;
    config.Define(g_gameIniKeys, 12);
    config.Load("data/settings/game.ini", 1, 0, 0);
    carSelect.count = config.GetInt("NumberOfCars");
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
    net.SetRemovalAllowed(1);
    g_netSession->m_race = &net;
    net.m_rally = 1;
    net.m_stageNumber = 1;
    if (net.StartSession()) {
        records.LoadRecords(g_highscoresFile);
        CreateTextRenderers();
        CreateUiResources();
        BuildFrontEnd();
        if (video) {
            video->EmptyStub();
        }
        menu.ApplyDetailSettings(0);
        StartMusic();
        // Front-end state machine: 0 = player names, 1 = stage data, 2 = lobby, 3 = start the races, 99 = quit.
        int state = 0;
        while (state < 3) {
            switch (state) {
            case 0:
                if (g_netSession->GetStatus() == 1) {
                    CopyWideToAnsi(g_options.playerNames[0], g_netSession->m_playerName, 0x1e);
                }
                if (playerName.Open(this, &net) == -1) {
                    state = 99;
                } else {
                    state = 1;
                }
                break;
            case 1:
                if (carSelect.Run(this, 0, &net) == -1) {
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
            g_race.arcadeMode = n->m_rallyInfo[2];
            g_race.gameMode = n->m_rallyInfo[3];
            g_options.ghostMode = n->m_ghostMode;
            g_race.damageEnabled = n->m_damage;
            int rally = n->m_rallyInfo[0];
            int firstStage = n->m_rallyInfo[1];
            g_race.lapCount = n->m_rallyInfo[2] ? 3 : 1;
            int tracks = 1;
            if (g_race.gameMode == MODE_CHAMPIONSHIP) {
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
                    if (g_race.gameMode == MODE_SINGLE_STAGE) {
                        stageNo = firstStage;
                        stageCount = 1;
                    } else {
                        stageNo = 1;
                        if (g_race.arcadeMode == 0) {
                            stageCount = trackSelect.GetStageCount(rally);
                        } else {
                            stageCount = table[-1];
                        }
                    }
                    if (g_race.arcadeMode != 0) {
                        offset = table[0];
                    }
                    for (int i = 0; i < (int)net.m_players.size(); i++) {
                        net.m_players[i]->ResetRallyProgress();
                        net.m_players[i]->CreateCar();
                        if (g_race.arcadeMode == 0) {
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
                        net.SaveSnapshots(2, 1);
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
                            if (stageCount == 1 && g_race.gameMode == MODE_CHAMPIONSHIP) {
                                net.m_finalStage = 1;
                            } else {
                                net.m_finalStage = 0;
                            }
                            net.SendState(4);
                            net.ServiceNetwork();
                            net.m_stageNumber = stageNo + offset;
                            net.m_rally = rally;
                            ReleaseFrontEnd();
                            session.EmptyStub();
                            net.ServiceNetwork();
                            net.SetRemovalAllowed(0);
                            net.ServiceNetwork();
                            int ran = session.Run(&net, 0, 0, 0);
                            net.SetRemovalAllowed(1);
                            net.RestoreSnapshots(1, 1);
                            net.ServiceNetwork();
                            session.Shutdown();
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
        records.Save(g_highscoresFile);
        ReleaseMenus();
        ReleaseFrontEnd();
        DeleteTextRenderers();
        textures1.Clear();
        textures2.Clear();
        models.Clear();
    }
}

// original: FUN_00434a50 (thiscall)
// FUNCTION: RALLYTROPHY 0x434a50
int Game::RunReplays()
{
    g_carsCreated = 0;
    g_race.lapCount = 1;
    ReplayRace race;
    if (replays.Run(this) == -1) {
        return -1;
    }
    if (g_quitRequested) {
        SwitchMusic(0, 0);
        return -1;
    }
    g_race.demoMode = 1;
    trackSelect.LoadRallyData();
    race.SaveSnapshots(2, 1);
    ReleaseFrontEnd();
    session.EmptyStub();
    session.RunAttract(&race);
    session.Shutdown();
    BuildFrontEnd();
    SwitchMusic(0, 0);
    g_race.demoMode = 0;
    return -1;
}

// The two stores sit in an inline member in the original (writing them in the body schedules differently).

// original: FUN_00434ba0 (thiscall)
// FUNCTION: RALLYTROPHY 0x434ba0
int Game::RunDemo()
{
    Config config;
    config.Define(g_demoKeys, 9);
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
    player.SetCarModel(c[g_demoIndex]);
    player.SetAutomaticGears(1);
    GhostRace race;
    race.SetStage(a[g_demoIndex], b[g_demoIndex]);
    race.AddPlayer(&player);
    session.EmptyStub();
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
    highScores.Run(this);
    return -1;
}

// ---- Group G10 (draft GA) ----

#include "hit_rects.h"

/* FUNCTION: RALLYTROPHY 0x434e00 */
// Exact 1572-byte match / 81 relocations.
// Local comparison and operand audit: docs/analysis/main-menu-layout.md.
// original: FUN_00434e00 (thiscall; Game main-menu layout loader)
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

// FUNCTION: RALLYTROPHY 0x490ad0
// The shared empty constructor (every class with an empty ctor folds into it): returns this.
// original: FUN_00490ad0
// SYMBOL: ??0Vec2@@QAE@XZ
// Vec2's own inline constructor. The out-of-line empty constructors (ReplayFiles, SaveGame) are the other copy, 0x403c90: the linker does not fold the
// two kinds.

// FUNCTION: RALLYTROPHY 0x435430
// Draws the mouse cursor (sprite 0x1390d8, texture inset 0.01) at `p`; the point arrives by value (callee destroys it).
void Game::DrawCursor(Vec2 p)
{
    Vec2 uvs[4], positions[4];
    Color color;
    uvs[0].x = uvs[3].x = 0.01f;
    uvs[0].y = uvs[1].y = 0.01f;
    uvs[1].x = uvs[2].x = 0.99f;
    uvs[2].y = uvs[3].y = 0.99f;
    positions[0].x = p.x;
    positions[0].y = p.y;
    positions[1].x = g_screenScale.x * cursorWidth + p.x;
    positions[1].y = p.y;
    positions[2].x = positions[1].x;
    positions[2].y = g_screenScale.y * cursorHeight + p.y;
    positions[3].x = p.x;
    positions[3].y = positions[2].y;
    color.value = 0xffffffff;

    g_renderDevice->SetMaterial(mouseCursor);
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4355a0
// Draws the 512 x 32 strip of sprite1390dc at (x, y), scaled to the screen.
void Game::DrawMainLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = g_screenScale.x * 512.0f;
    float h = g_screenScale.y * 32.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->SetMaterial(lineMain);
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435710
// Draws the 256 x 32 strip of sprite1390e0 at (x, y), scaled to the screen.
void Game::DrawQuitLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = g_screenScale.x * 256.0f;
    float h = g_screenScale.y * 32.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->SetMaterial(lineQuit);
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435880
// Draws the 512 x 32 strip of sprite1390e4 at (x, y), scaled to the screen.
void Game::DrawSelectLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = g_screenScale.x * 512.0f;
    float h = g_screenScale.y * 32.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->SetMaterial(lineSelect);
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4359f0
// Draws the 1024 x 16 strip of sprite1390e8 at (x, y), scaled to the screen.
void Game::DrawLongLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = g_screenScale.x * 1024.0f;
    float h = g_screenScale.y * 16.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->SetMaterial(lineLong);
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435b60
// Menu frame: b rows (42 px apart, the first at row a) of the 0x4355a0 strip (c set) or the 0x435880 strip, then if d
// a cap strip (0x435710 when e, else 0x4355a0) whose y is f in 1024x768 units (-1: 604).
void Game::DrawMenuFrame(int a, int b, int c, int d, int e, float f)
{
    float x = g_screenScale.x * 48.0f;
    float y = (a * 42.0f + 214.0f) * g_screenScale.y;
    for (; b > 0; b--) {
        if (c) {
            DrawMainLine(x, y);
        } else {
            DrawSelectLine(x, y);
        }
        y = g_screenScale.y * 42.0f + y;
    }
    if (e) {
        if (d) {
            if (f == -1.0f) {
                DrawQuitLine(g_screenScale.x * 48.0f, g_screenScale.y * 604.0f);
            } else {
                DrawQuitLine(g_screenScale.x * 48.0f, g_screenScale.y * f);
            }
        }
    } else if (d) {
        if (f == -1.0f) {
            DrawMainLine(g_screenScale.x * 48.0f, g_screenScale.y * 604.0f);
        } else {
            DrawMainLine(g_screenScale.x * 48.0f, g_screenScale.y * f);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x435ca0
// Same layout as FUN_00435b60 with the 0x4359f0 strip instead of 0x435880 and rows starting 4 units lower.
void Game::DrawMenuFrameLong(int a, int b, int c, int d, int e, float f)
{
    float x = g_screenScale.x * 48.0f;
    float y = (a * 42.0f + 218.0f) * g_screenScale.y;
    for (; b > 0; b--) {
        if (c) {
            DrawMainLine(x, y);
        } else {
            DrawLongLine(x, y);
        }
        y = g_screenScale.y * 42.0f + y;
    }
    if (e) {
        if (d) {
            if (f == -1.0f) {
                DrawQuitLine(g_screenScale.x * 48.0f, g_screenScale.y * 604.0f);
            } else {
                DrawQuitLine(g_screenScale.x * 48.0f, g_screenScale.y * f);
            }
        }
    } else if (d) {
        if (f == -1.0f) {
            DrawMainLine(g_screenScale.x * 48.0f, g_screenScale.y * 604.0f);
        } else {
            DrawMainLine(g_screenScale.x * 48.0f, g_screenScale.y * f);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x435de0
void Game::DrawLineBox(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    positions[0].x = positions[3].x = g_screenScale.x * x;
    positions[0].y = positions[1].y = g_screenScale.y * y;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[1].x = positions[2].x = (x + 512.0f) * g_screenScale.x;
    positions[2].y = positions[3].y = (y + 512.0f) * g_screenScale.y;
    g_renderDevice->SetMaterial(lineBox);
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435f50
void Game::DrawLineLoadSave(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    positions[0].x = positions[3].x = g_screenScale.x * x;
    positions[0].y = positions[1].y = g_screenScale.y * y;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[1].x = positions[2].x = (x + 512.0f) * g_screenScale.x;
    positions[2].y = positions[3].y = (y + 128.0f) * g_screenScale.y;
    g_renderDevice->SetMaterial(lineLoadSave);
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
    positions[2].x = positions[1].x = g_screenScale.x * w + x;
    positions[2].y = positions[3].y = g_screenScale.y * h + y;
    g_renderDevice->SetMaterial(flags);
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// ---- Group G13 (draft GD) ----

// FUNCTION: RALLYTROPHY 0x436250
// Modal "question / Yes / No" dialog: Left/Right or the mouse pick the answer, Enter or a click confirms, Esc
// cancels.
// Returns 1 for Yes. Real std::string (ctor, += twice, c_str) and the house inline TextRenderer::SetColorObj for
// the five
// text colours; the last two colour assignments are Color temporaries (sets the back-edge 1-before-0 reload order).
// History: analysis/history/game.md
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
        Update();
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
            float wx = g_screenScale.x * 496.0f;
            float wy = g_screenScale.y * 400.0f;
            g_mouseInput->SetPosition(&Vec2(wx, wy));
            g_keyboardInput->ClearKeys();
            soundMove.Play();
        }
        if (g_keyPressed[VK_RIGHT] && choice == 0) {
            choice = 1;
            float wx = g_screenScale.x * 528.0f;
            float wy = g_screenScale.y * 400.0f;
            g_mouseInput->SetPosition(&Vec2(wx, wy));
            g_keyboardInput->ClearKeys();
            soundMove.Play();
        }
        if (yesRect->Contains(*g_mouseInput->GetPosition()) && choice == 1) {
            choice = 0;
            soundMove.Play();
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
            screen->Draw(1);
        } else {
            DrawMainMenu(1);
        }
        if (!g_renderDevice->BeginScene()) {
            continue;
        }
        g_renderDevice->EnableLights(0);
        DrawConfirmBackground();
        y = g_screenScale.y * 350.0f;
        color = TextColors::item.value;
        WrappedGlyphFont* t = smallText;
        t->SetColorObj(color);
        x = g_screenScale.x * 512.0f - t->GetWidth(GetText(0xa2), 0) * 0.5f;
        t->Print(g_renderDevice, x, y, GetText(0xa2), 0, 1.0f, 1.0f);
        std::string line(GetText(0x22));
        line += "/";
        line += GetText(0x23);
        y = g_screenScale.y * 387.0f;
        const char* p = line.c_str();
        x = g_screenScale.x * 512.0f - t->GetWidth(p, 0) * 0.5f;
        if (choice == 0) {
            color = TextColors::selected.value;
        }
        t->SetColorObj(color);
        t->Print(g_renderDevice, x, y, GetText(0x22), 0, 1.0f, 1.0f);
        color = TextColors::item.value;
        t->SetColorObj(color);
        x = x + t->GetWidth(GetText(0x22), 0);
        t->Print(g_renderDevice, x, y, "/", 0, 1.0f, 1.0f);
        x = x + t->GetWidth("/", 0);
        // fakematch: these last two colours are assigned as Color temporaries (the earlier ones store the member);
        // the two extra inline constructor calls set the inline budget that decides how the string members expand.
    // Only the last one is now (it copies through Color::operator=(const Color&), one site more); the other four are plain `color = argb`.
    // Which of the five assignments copies a Color makes no difference (32 combinations of `TextColors::x` and `.value`: 6 bytes each).
        if (choice == 1) {
            color = TextColors::selected.value;
        }
        t->SetColorObj(color);
        t->Print(g_renderDevice, x, y, GetText(0x23), 0, 1.0f, 1.0f);
        color = Color(TextColors::item.value);
        t->SetColorObj(color);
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
        Update();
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
        if (g_keyPressed[VK_LEFT] && sel == 1) {
            sel = 0;
            float wx = g_screenScale.x * 496.0f;
            float wy = g_screenScale.y * 400.0f;
            g_mouseInput->SetPosition(&Vec2(wx, wy));
            g_keyboardInput->ClearKeys();
            soundMove.Play();
        }
        if (g_keyPressed[VK_RIGHT] && sel == 0) {
            sel = 1;
            float wx = g_screenScale.x * 528.0f;
            float wy = g_screenScale.y * 400.0f;
            g_mouseInput->SetPosition(&Vec2(wx, wy));
            g_keyboardInput->ClearKeys();
            soundMove.Play();
        }
        if (yesRect->Contains(*g_mouseInput->GetPosition()) && sel == 1) {
            sel = 0;
            soundMove.Play();
        } else if (noRect->Contains(*g_mouseInput->GetPosition()) && sel == 0) {
            sel = 1;
            soundMove.Play();
        }
        if (g_keyPressed[VK_RETURN] || g_leftButtonPressed) {
            soundSelect.Play();
            break;
        }
        if (g_keyPressed[VK_ESCAPE]) {
            sel = 1;
            soundSelect.Play();
            break;
        }
        if (screen) {
            screen->Draw(1);
        } else {
            DrawMainMenu(1);
        }
        if (!g_renderDevice->BeginScene()) {
            continue;
        }
        g_renderDevice->EnableLights(0);
        DrawConfirmBackground();
        y = g_screenScale.y * 350.0f;
        color = TextColors::item.value;
        WrappedGlyphFont* t = smallText;
        t->SetColorObj(color);
        x = g_screenScale.x * 512.0f - t->GetWidth(GetText(0x21), 0) * 0.5f;
        t->Print(g_renderDevice, x, y, GetText(0x21), 0, 1.0f, 1.0f);
        std::string line(GetText(0x22));
        line += "/";
        line += GetText(0x23);
        y = g_screenScale.y * 387.0f;
        const char* p = line.c_str();
        x = g_screenScale.x * 512.0f - t->GetWidth(p, 0) * 0.5f;
        if (sel == 0) {
            color = TextColors::selected.value;
        }
        t->SetColorObj(color);
        t->Print(g_renderDevice, x, y, GetText(0x22), 0, 1.0f, 1.0f);
        color = TextColors::item.value;
        t->SetColorObj(color);
        x = x + t->GetWidth(GetText(0x22), 0);
        t->Print(g_renderDevice, x, y, "/", 0, 1.0f, 1.0f);
        x = x + t->GetWidth("/", 0);
        if (sel == 1) {
            color = TextColors::selected.value;
        }
        t->SetColorObj(color);
        t->Print(g_renderDevice, x, y, GetText(0x23), 0, 1.0f, 1.0f);
        color = TextColors::item.value;
        t->SetColorObj(color);
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        g_renderDevice->Present();
    }
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
    return sel == 0;
}

// FUNCTION: RALLYTROPHY 0x436ed0
// Draws the dialog background: the sureBox sprite stretched over (256, 320)-(768, 448) of the 1024x768 layout.
void Game::DrawConfirmBackground()
{
    Vec2 uvs[4], positions[4];
    Color color;
    positions[0].x = positions[3].x = g_screenScale.x * 256.0f;
    positions[0].y = positions[1].y = g_screenScale.y * 320.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[1].x = positions[2].x = g_screenScale.x * 768.0f;
    positions[2].y = positions[3].y = g_screenScale.y * 448.0f;
    g_renderDevice->SetMaterial(sureBox);
    g_renderDevice->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}


// The title position is a pair of plain (non-const) statics in the original: it multiplies memory by the scale.

// FUNCTION: RALLYTROPHY 0x437040
// Draws the main menu: background video, title, the seven labels (the current one highlighted), the frame and the
// mouse cursor. Presents unless noPresent is 1.
void Game::DrawMainMenu(int noPresent)
{
    Vec2 scale = *GetScale();
    WrappedGlyphFont* t = smallText;
    int i = 0;
    UpdateVideo();
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->EnableLights(0);
        RenderVideo();
        DrawVideo(1);
        t->SetColorObj(Color(TextColors::title.value));
        t->scaleX = g_screenScale.x * 2.0f;
        t->scaleY = g_screenScale.y * 2.0f;
        t->Print(g_renderDevice, g_mainMenuTitleX * g_screenScale.x, g_mainMenuTitleY * g_screenScale.y, GetText(0x31), 0, 1.0f,
                 1.0f);
        t->SetScale(g_screenScale.x, g_screenScale.y);
        do {
            int current = (i == selection);
            Color col;
            Vec2 one;
            one.x = 1.0f;
            one.y = 1.0f;
            col.value = current ? TextColors::selected.value : TextColors::item.value;
            t->color.value = col.value;
            t->Print(g_renderDevice, labels[i].x, labels[i].y, labels[i].text.c_str(), 0, one.x, one.y);
            i++;
        } while (i < 7);
        DrawMenuFrame(1, 6, 1, 1, 0, -1.0f);
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        if (noPresent != 1) {
            g_renderDevice->Present();
        }
    }
}

// ---- Group G17 (draft GH) ----




// ---- Group G15 (draft GF) ----

// ---- Group G16 (draft GG) ----


// The mouse-warp temporary: inline constructor and empty destructor. Note the parameter order: VC6 evaluates the arguments right to left, so passing
// (y, x) puts x on the x87 stack first and y has to be spilled to a stack slot, as in the original.
// LEAD (2026-12-25, iteration 355): as Vec2(x, y) ConfirmDialog has 1330 of 1346 bytes and FrameConfirmDialog 1336 of 1352: the original computes x first.
struct GameWarpPoint {
    GameWarpPoint(float py, float px)
    {
        x = px;
        y = py;
    }
    ~GameWarpPoint() {}
    float x, y;
};

// FUNCTION: RALLYTROPHY 0x437220
// original: FUN_00437220 (fastcall; confirmation dialog, -1 while open, else the chosen answer)
// Twin of 0x437770 (tools/twins.py): same body on the same class; originals differ only in title id and EH table.
// History: analysis/history/game.md
int Game::ConfirmDialog(int a)
{
    int pressed = 0;
    Color color;
    if (g_keyPressed[VK_LEFT] && dialogChoice == 1) {
        dialogChoice = 0;
        g_mouseInput->SetPosition((Vec2*)&GameWarpPoint(g_screenScale.y * 400.0f, g_screenScale.x * 496.0f));
        g_keyboardInput->ClearKeys();
    }
    if (g_keyPressed[VK_RIGHT] && dialogChoice == 0) {
        dialogChoice = 1;
        g_mouseInput->SetPosition((Vec2*)&GameWarpPoint(g_screenScale.y * 400.0f, g_screenScale.x * 528.0f));
        g_keyboardInput->ClearKeys();
    }
    if (yesRect->Contains(*g_mouseInput->GetPosition())) {
        dialogChoice = 0;
    } else if (noRect->Contains(*g_mouseInput->GetPosition())) {
        dialogChoice = 1;
    }
    if (g_keyPressed[VK_RETURN] || g_leftButtonPressed) {
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
        g_keyboardInput->ClearKeys();
        soundSelect.Play();
        pressed = 1;
    }
    if (g_keyPressed[VK_ESCAPE]) {
        dialogChoice = 1;
        soundSelect.Play();
        pressed = 1;
        g_keyboardInput->ClearKeys();
    }
    DrawConfirmBackground();
    WrappedGlyphFont* t = smallText;
    float y = g_screenScale.y * 350.0f;
    color = TextColors::item;
    float x = g_screenScale.x * 512.0f;
    t->SetColorObj(color);
    x -= t->GetWidth(GetText(0x21), 0) * 0.5f;
    t->Print(g_renderDevice, x, y, GetText(0x21), 0, 1.0f, 1.0f);
    std::string text(GetText(0x22));
    text += "/";
    text += GetText(0x23);
    y = g_screenScale.y * 387.0f;
    x = g_screenScale.x * 512.0f - t->GetWidth(text.c_str(), 0) * 0.5f;
    int sel = dialogChoice;
    if (sel == 0) {
        color = TextColors::selected;
    }
    t->SetColorObj(color);
    t->Print(g_renderDevice, x, y, GetText(0x22), 0, 1.0f, 1.0f);
    color.value = TextColors::item.value;
    t->SetColorObj(color);
    x += t->GetWidth(GetText(0x22), 0);
    t->Print(g_renderDevice, x, y, "/", 0, 1.0f, 1.0f);
    x += t->GetWidth("/", 0);
    if (sel == 1) {
        color.value = TextColors::selected.value;
    }
    t->SetColorObj(color);
    t->Print(g_renderDevice, x, y, GetText(0x23), 0, 1.0f, 1.0f);
    t->SetColorObj(Color(TextColors::item.value));
    if (pressed) return dialogChoice;
    return -1;
}

// FUNCTION: RALLYTROPHY 0x437770
// Second modal confirmation (answers drawn as `a/b` under a title). Returns the answer, or -1 while the dialog
// stays open.
// Colour store goes through the inline SetColorObj(Color(...)) setter.
// History: analysis/history/game.md
int Game::FrameConfirmDialog(int unused)
{
    int pressed = 0;
    Color color;
    if (g_keyPressed[VK_LEFT] && dialogChoice == 1) {
        dialogChoice = 0;
        g_mouseInput->SetPosition((Vec2*)&GameWarpPoint(g_screenScale.y * 400.0f, g_screenScale.x * 496.0f));
        g_keyboardInput->ClearKeys();
    }
    if (g_keyPressed[VK_RIGHT] && dialogChoice == 0) {
        dialogChoice = 1;
        g_mouseInput->SetPosition((Vec2*)&GameWarpPoint(g_screenScale.y * 400.0f, g_screenScale.x * 528.0f));
        g_keyboardInput->ClearKeys();
    }
    if (yesRect->Contains(*g_mouseInput->GetPosition())) {
        dialogChoice = 0;
    } else if (noRect->Contains(*g_mouseInput->GetPosition())) {
        dialogChoice = 1;
    }
    if (g_keyPressed[VK_RETURN] || g_leftButtonPressed) {
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
        g_keyboardInput->ClearKeys();
        soundSelect.Play();
        pressed = 1;
    }
    if (g_keyPressed[VK_ESCAPE]) {
        dialogChoice = 1;
        soundSelect.Play();
        pressed = 1;
        g_keyboardInput->ClearKeys();
    }
    DrawConfirmBackground();
    WrappedGlyphFont* t = smallText;
    float y = g_screenScale.y * 350.0f;
    color = TextColors::item;
    float x = g_screenScale.x * 512.0f;
    t->SetColorObj(color);
    x -= t->GetWidth(GetText(0x19d), 0) * 0.5f;
    t->Print(g_renderDevice, x, y, GetText(0x19d), 0, 1.0f, 1.0f);
    std::string text(GetText(0x22));
    text += "/";
    text += GetText(0x23);
    y = g_screenScale.y * 387.0f;
    x = g_screenScale.x * 512.0f - t->GetWidth(text.c_str(), 0) * 0.5f;
    int sel = dialogChoice;
    if (sel == 0) {
        color = TextColors::selected;
    }
    t->SetColorObj(color);
    t->Print(g_renderDevice, x, y, GetText(0x22), 0, 1.0f, 1.0f);
    color.value = TextColors::item.value;
    t->SetColorObj(color);
    x += t->GetWidth(GetText(0x22), 0);
    t->Print(g_renderDevice, x, y, "/", 0, 1.0f, 1.0f);
    x += t->GetWidth("/", 0);
    if (sel == 1) {
        color.value = TextColors::selected.value;
    }
    t->SetColorObj(color);
    t->Print(g_renderDevice, x, y, GetText(0x23), 0, 1.0f, 1.0f);
    t->SetColorObj(Color(TextColors::item.value));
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
    float h = g_screenScale.y * 32.0f;
    uvs[0].x = uvs[3].x = 0.2f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 0.3f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the sum in two statements; `size + x` gives 42 differing bytes.
    float right = size;
    right += x;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = right;
    positions[2].y = positions[3].y = h + y;
    g_renderDevice->SetMaterial(lineMain);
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
// SYMBOL: _$E33

// FUNCTION: RALLYTROPHY 0x437e90
// SYMBOL: _$E32

// Empty or one-line members the linker folded with an identical function of another class.
RaceSession::~RaceSession() {}
void RaceSession::EmptyStub() {}
