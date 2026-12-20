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
    DAT_0056b0c8 = this;                // 2026-12-15 (iteration 241): was `DAT_0056b0c8 = (GameView*)this;`
    musicSet = 0;
    nextMusicSet = 0;
    fadeState = 2;
    fadeStart = 0;
    defaultMusicVolume = 100;
    dialogChoice = 1;
    unk0 = 0;
    save = new SaveGame;
    replayStore = new ReplayFiles;
    if (DAT_00501471) {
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
    DAT_0056b0c8 = 0;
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
extern "C" void __fastcall FUN_004327d0(Game*);
extern "C" void __fastcall FUN_00425e50(Game*);
// 2026-12-15 (iteration 235): the font ctor / dtor stand-ins are WrappedGlyphFont::WrappedGlyphFont / ~WrappedGlyphFont (unused here now):
#if 0
extern "C" void __fastcall FUN_004a9520(void*, void*, const char*, float, float);
extern "C" void __fastcall FUN_004a95d0(void*);
#endif
extern int DAT_00501460;
extern int DAT_0050145c;
extern int DAT_00508bdc;
extern float DAT_0050150c, DAT_00501510, DAT_00501514, DAT_00501518, DAT_0050151c, DAT_00501520, DAT_00501524, DAT_00501528;
extern int (__cdecl *DAT_0059b2f8)();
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
    DAT_00501518 = config.GetFloat("ResetTimeAir");
    DAT_0050151c = config.GetFloat("ResetTimeJam");
    DAT_00501520 = config.GetFloat("ResetTimeOutOfTrack");
    DAT_00501524 = config.GetFloat("ResetTimeIllegal1");
    DAT_00501528 = config.GetFloat("ResetTimeIllegal2");
    DAT_0050150c = config.GetFloat("CPUGapsNovice");
    DAT_00501510 = config.GetFloat("CPUGapsIntermediate");
    DAT_00501514 = config.GetFloat("CPUGapsExpert");
    config.Close();
    records.FUN_00490470("data/highscores/highscores.hs");
    CreateTextRenderers();
    CreateUiResources();
    BuildFrontEnd();
    if (video)
        ((RaceMode*)video)->RaceMode::Lock();
    menu.ApplyDetailSettings(0);
    StartMusic();
    while (1) {
        if (DAT_0057b9f4) goto G2_cleanup;
        int state = RunMainMenu();
        DAT_00501460 = 0;
        if ((unsigned int)state <= 6) {
            switch (state) {
            case 0:
                SaveProgressFile("data/options.cfg"); DAT_00501458 = 0; DAT_0050145c = 1; DAT_00501473 = 0;
                StartRace(); DAT_00501472 = 0;
                FUN_004af120(&textures1);
                FUN_004af120(&textures2);
                FUN_004adf50(&models);
                break;
            case 1:
                DAT_00501472 = 0; SaveProgressFile("data/options.cfg"); DAT_00501458 = 1; DAT_0050145c = 0; DAT_00501473 = 0;
                // 2026-12-18 (iteration 269): was FUN_00433bc0() (previous text: commit 403cd46).
                RunArcade();
                FUN_004af120(&textures1);
                FUN_004af120(&textures2);
                FUN_004adf50(&models);
                break;
            case 4:
                DAT_00501472 = 0; SaveProgressFile("data/options.cfg"); DAT_00501458 = 0; DAT_0050145c = 1; DAT_00501473 = 0;
                RunReplays();
                FUN_004af120(&textures1);
                FUN_004af120(&textures2);
                FUN_004adf50(&models);
                break;
            case 3: RunHighscores(); break;
            case 5: StopMusic(); FUN_00425e50(this); SwitchMusic(0, 0); break;
            case 6: if (DAT_00508bdc) RunDemo(); else goto G2_cleanup; break;
            case 2: RunOptionsMenu(); break;
            }
        }
    }
G2_cleanup:
    StopMusic();
    records.Save("data/highscores/highscores.hs");
    FUN_004327d0(this);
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
    float xs = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    screensActive = 1;
    float ys = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    background = new LoadingScreen(DAT_0056b0ac, "data/menu/ImageMainMenu.tga", 1, 1); // 2026-12-16 (iteration 246): was OverlayImage / SetGrid
    background->SetBlend(5, 6);
    sprite1390dc = new Sprite("linemain");
    sprite1390e0 = new Sprite("linequit");
    sprite1390e4 = new Sprite("lineselect");
    sprite1390e8 = new Sprite("linelong");
    sprite1390dc->texture = new Texture("data/menu/linemain.tga", 0x841, 1);
    sprite1390e0->texture = new Texture("data/menu/linequit.tga", 0x841, 1);
    sprite1390e4->texture = new Texture("data/menu/lineselect.tga", 0x841, 1);
    sprite1390e8->texture = new Texture("data/menu/linelong.tga", 0x841, 1);
    sprite1390dc->texture->Upload(DAT_0056b0ac);
    sprite1390e0->texture->Upload(DAT_0056b0ac);
    sprite1390e4->texture->Upload(DAT_0056b0ac);
    sprite1390e8->texture->Upload(DAT_0056b0ac);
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
    sprite1390ec->texture->Upload(DAT_0056b0ac);
    sprite1390ec->unk9c = 2;
    sprite1390ec->unk98 = 15;
    sprite1390ec->unk18 = 5;
    G3_Quad(sprite1390ec->unk60, 1.0f);
    sprite1390ec->unk1c = 6;
    G3_Quad(sprite1390ec->unk40, 1.0f);
    sprite1390ec->unk24 = 2;
    sprite1390f0 = new Sprite();
    sprite1390f0->texture = new Texture("data/menu/lineloadsave.tga", 0x841, 0);
    sprite1390f0->texture->Upload(DAT_0056b0ac);
    sprite1390f0->unk9c = 2;
    sprite1390f0->unk98 = 15;
    sprite1390f0->unk18 = 5;
    G3_Quad(sprite1390f0->unk60, 1.0f);
    sprite1390f0->unk1c = 6;
    G3_Quad(sprite1390f0->unk40, 1.0f);
    sprite1390f0->unk24 = 2;
    sprite1390d8 = new Sprite("MouseCursor");
    sprite1390d8->texture = new Texture("data/menu/MouseCursor.tga", 0x41, 1);
    sprite1390d8->texture->Upload(DAT_0056b0ac);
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
    if (!DAT_00501454) {
        ((MenuScreen*)&screen2dd4)->Setup(this);
    }
    ((MenuScreen*)&lobby)->Setup(this);
    ((MenuScreen*)&playerName)->Setup(this);
    if (!DAT_00501454) {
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
    video = new BinkVideo(name.c_str(), DAT_0056b0ac, 0);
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
struct G4_Str {
    BYTE alloc[4];
    char* ptr;
    unsigned int len;
    unsigned int res;
    void Tidy(bool built);             // 0x402700
    unsigned int MaxSize() const;      // 0x402aa0
    void Copy(unsigned int n);         // 0x402ab0
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Assign(const char* s)
    {
        unsigned int n = strlen(s);
        if (MaxSize() < n) {
            std::_Xlen();
        }
        bool ok;
        if (ptr != 0 && Refcnt(ptr) != 0 && Refcnt(ptr) != 255) {
            if (n == 0) {
                --Refcnt(ptr), Tidy(false);
                ok = false;
            } else {
                Copy(n);
                ok = true;
            }
        } else if (n == 0) {
            Tidy(true);
            ok = false;
        } else {
            if (31 < res || res < n) {
                Tidy(true);
                Copy(n);
            }
            ok = true;
        }
        if (ok) {
            std::char_traits<char>::copy(ptr, s, n);
            ptr[len = n] = 0;
        }
    }
};

extern ConfigKey DAT_004f76e8[];       // 3dsounds.ini keys (128 entries)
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
        if (!DAT_00501454) {
            ((MenuScreen*)&screen2dd4)->Release();
        }
        ((MenuScreen*)&lobby)->Release();
        ((MenuScreen*)&playerName)->Release();
        if (!DAT_00501454) {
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
    menuItems->texture->Upload(DAT_0056b0ac);
    menuItems->unk9c = 2;
    menuItems->unk98 = 0xf;
    menuItems->unk18 = 5;
    G4_Quad(menuItems->unk60, 1.0f);
    menuItems->unk1c = 6;
    G4_Quad(menuItems->unk40, 1.0f);
    menuItems->unk24 = 2;

    Sprite* pace = new Sprite();
    pace->texture = new Texture("data/global/overlay/pacenotes.tga", 0x41, 1);
    pace->texture->Upload(DAT_0056b0ac);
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
    flags->texture->Upload(DAT_0056b0ac);
    flags->unk9c = 2;
    flags->unk98 = 0xf;
    flags->unk18 = 5;
    G4_Quad(flags->unk60, 1.0f);
    flags->unk1c = 6;
    G4_Quad(flags->unk40, 1.0f);
    flags->unk24 = 2;

    sureBox = new Sprite();
    sureBox->texture = new Texture("data/menu/surebox.tga", 0x841, 1);
    sureBox->texture->Upload(DAT_0056b0ac);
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
    config.Define(DAT_004f76e8, 0x80);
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
        ((G4_Str*)&record.file)->Assign(config.GetString(G4_fileKey));
        record.height = config.GetFloat(G4_heightKey);
        record.volume = config.GetInt(G4_volumeKey);
        const ConfigVector2& att = config.GetVector2(G4_attenuationKey);
        record.attenuation[0] = att.values[0];
        record.attenuation[1] = att.values[1];
    }
    config.Close();

    SoundSource* source = &soundMove;
    source->SetSample(DAT_0056b0b0->LoadSample("data/soundfx/click.wav"));
    source->SetVolume(0);
    source = &soundSelect;
    source->SetSample(DAT_0056b0b0->LoadSample("data/soundfx/clickselect.wav"));
    source->SetVolume(0);
    source = &soundBack;
    source->SetSample(DAT_0056b0b0->LoadSample("data/soundfx/clickback.wav"));
    source->SetVolume(0);
    source = &soundLimit;
    source->SetSample(DAT_0056b0b0->LoadSample("data/soundfx/clickillegal.wav"));
    source->SetVolume(0);

    ((MenuScreen*)&trackSelect)->Setup(this);
    ((MenuScreen*)&screen59e4)->Setup(this);

    meters = new Sprite();
    meters->texture = new Texture("data/global/overlay/overlayMetersDis.tga", 0x45, 1);
    meters->texture->Upload(DAT_0056b0ac);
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
    indicators->texture->Upload(DAT_0056b0ac);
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
    gearFonts->texture->Upload(DAT_0056b0ac);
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

extern int DAT_00501444, DAT_00501448;
extern int DAT_0050143c;
class G5_Releaseable { public: virtual void Release(int); };

extern "C" void __fastcall FUN_004327d0(Game*);
#pragma comment(linker, "/alternatename:?FUN_004327d0@G9_Game@@QAEXXZ=@FUN_004327d0@4")

// FUNCTION: RALLYTROPHY 0x4327d0
// SYMBOL: @FUN_004327d0@4
// Frees the menu sprites and hit rectangles, stops and releases the four menu sounds, then unloads the screens.
void __fastcall FUN_004327d0(Game* self)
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
    DAT_0056b0b0->Stop(&self->soundMove);
    DAT_0056b0b0->Stop(&self->soundSelect);
    DAT_0056b0b0->Stop(&self->soundBack);
    DAT_0056b0b0->Stop(&self->soundLimit);
    DAT_0056b0b0->ReleaseSample(self->soundMove.sample);
    DAT_0056b0b0->ReleaseSample(self->soundSelect.sample);
    DAT_0056b0b0->ReleaseSample(self->soundBack.sample);
    DAT_0056b0b0->ReleaseSample(self->soundLimit.sample);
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
    if (video) video->Render(DAT_0056b0ac);
}

// FUNCTION: RALLYTROPHY 0x432a60
// fakematch: the volatile parameter forces the one reload of the argument the original does (steers the branch layout).
void Game::DrawVideo(volatile int flag)
{
    int f = flag;
    int a = 2, b = 1;
    if (f) { a = 5; b = 6; }
    LoadingScreen* renderer = background;
    renderer->SetBlend(a, b);
    renderer->Draw(DAT_0056b0ac, 0);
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
    fadeStart = DAT_0059b2f8();
    musicVolume = zero;
    if (DAT_0056b0b0 != 0) {
        DAT_0056b0b0->OpenStream(DAT_004f7ae8[0].tracks[0]);
        DAT_0056b0b0->StartStream();
        DAT_0056b0b0->SetStreamVolume(0);
    }
}

// FUNCTION: RALLYTROPHY 0x432b00
// 2026-12-15 (iteration 240): was `void __fastcall G5_endFrame(GameView* self)` (fields through `((Game*)self)->`): a Game member.
// Closes the menu music stream; no set is playing or queued afterwards.
void Game::StopMusic()
{
    if (DAT_0056b0b0) {
        DAT_0056b0b0->CloseStream();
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
        fadeStart = DAT_0059b2f8();
        fadeState = 1;
        nextMusicSet = mode;
        return;
    }
    DAT_0056b0b0->CloseStream();
    DAT_0056b0b0->OpenStream(DAT_004f7ae8[mode].tracks[0]);
    DAT_0056b0b0->StartStream();
    musicSet = mode;
    nextMusicSet = mode;
    fadeState = 0;
    int volume = DAT_00501444 * 127 / 100;
    if (mode == 0 || mode == 3 || mode == 2) {
        volume = DAT_00501448;
    }
    DAT_0056b0b0->SetStreamVolume(volume);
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
        int now = DAT_0059b2f8();
        if (fadeState == 1) {
            int dt = now - fadeStart;
            if (dt >= 500) {
                int next = nextMusicSet;
                fadeStart += 500;
                fade = 0;
                fadeState = 2;
                musicSet = next;
                if (DAT_0056b0b0) {
                    int track = DAT_004f7ae8[next].current;
                    DAT_0056b0b0->CloseStream();
                    DAT_0056b0b0->SetStreamVolume(fade);
                    DAT_0056b0b0->OpenStream(DAT_004f7ae8[nextMusicSet].tracks[track]);
                    DAT_0056b0b0->StartStream();
                    track++;
                    if (track >= DAT_004f7ae8[next].count) {
                        track = 0;
                    }
                    DAT_004f7ae8[next].current = track;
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
        fade = DAT_00501444 * fade / 100;
    } else {
        fade = DAT_00501448 * fade / 100;
    }
    if (fade != musicVolume && DAT_0056b0b0) {
        DAT_0056b0b0->SetStreamVolume(fade);
    }
    musicVolume = fade;
    fade = DAT_0050143c * 100 / 100;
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
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    widthScale = (float)DAT_0056b0ac->GetWidth() * 0.0009765625f;
    leave = 0;
    heightScale = (float)DAT_0056b0ac->GetHeight() * 0.0013020834f;
    DAT_0056b0bc->ClearKeys();
    first = 1;
    timeGetTime();
    oldSelection = selection;
    while (PumpMessages((int)wait)) {
        if (changed)
            goto six;
        if (leave)
            break;
        Update();
        if (!DAT_0056b0ac->m_active) {
            wait = DAT_0056b0ac;
            continue;
        }
        if (wait != 0)
            timeGetTime();
        if (first) {
            first = 0;
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            timeGetTime();
            for (i = 0; i < 7; ++i) {
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                if (((G6_RectLookup*)&rects)->Get(i)->Contains(*DAT_0056b0c0->GetPosition()))
                    selection = i;
            }
        }
        if (DAT_0057ba43 && ConfirmExit(0)) {
            changed = 1;
        }
        wait = 0;
        if (DAT_0057ba35 || DAT_0057ba20) {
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
        if (DAT_0057ba50)
            selected = 1;
        if (DAT_0057ba4e)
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
                ((G6_RectLookup*)&rects)->Get(i)->Contains(*DAT_0056b0c0->GetPosition())) {
                selection = i;
                soundMove.Play();
            }
        }
        if (selection != oldSelection) {
            oldSelection = selection;
            timeGetTime();
        }
        DrawMainMenu(0);
        DAT_0056b0bc->ClearKeys();
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
    }
    if (changed || DAT_0057b9f4) {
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
extern int DAT_00508f60;               // number of cars created so far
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

// FUNCTION: RALLYTROPHY 0x433220
// Matches with: case 0 sets state, then limit from `r != 0` in its own if/else; the selection read through the
// screen's SelectedClass/SelectedValue accessors; saved stages/first stored after the player loops; the car local
// before service.Run and the split SaveRelay test; plus two fakematch pieces (the case-4 `picked` local and the
// G7_Player setters).
// History: analysis/history/unk_4303e0.md
// Front-end race start: runs the mode / career / name / car / track screens as a state machine, creates the
// players and runs every stage of the selected rallies (service area before each pair of stages).
int Game::StartRace()
{
    DAT_00508f60 = 0;
    GhostRace race;
    int state = 0;
    int stage = 1;
    int rally = 1;
    int resumed = 0;
    int carClass[6];
    int carValue[6];
    if (DAT_00501472 && save->LoadRelay()) {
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
            DAT_00501464 = r;
            if (r == 3) {
                state = 2;
                DAT_00501334 = 1;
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
                state = DAT_00501464 != 3;
            } else {
                state = 3;
            }
            break;
        case 3: {
            int i;
            for (i = 0; i < DAT_00501334;) {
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
                rally = trackSelect.curRally + 1;
                state = 5;
                if (DAT_00501464 >= 2) {
                    int picked = trackSelect.curStage; // fakematch: single-use local puts the stage in esi
                    stage = picked + 1;
                }
            }
            break;
        }
    }
    if (state == 99) {
        return -1;
    }
    DAT_00501468 = 1;
    int rallies = 1;
    if (DAT_00501464 == 0) {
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
        if (DAT_00501334 == 1 && (carClass[0] & 1)) {
            DAT_00501460 = 1;
        }
        for (i = 0; i < DAT_00501334; i++) {
            Player* player = new Player(i + 1, 0);
            player->SetName(DAT_00501338[i]);
            ((G7_Player*)player)->SetIcon(DAT_005013ec[i]); // fakematch: see G7_Player
            ((G7_Player*)player)->SetCarClass(carClass[i] + 1);
            ((G7_Player*)player)->SetCarValue(carValue[i]);
            player->CreateCar();
            player->active = 0;
            race.AddPlayer(player);
        }
        if (DAT_00501464 != 3) {
            for (i = 0; i < 20 - DAT_00501334; i++) {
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
            if (DAT_00501464 >= 2) {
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
                if (n > DAT_00501498[k + 1]) {
                    DAT_00501498[k + 1] = n;
                }
            }
            if (first <= 1) {
                if (rally - 1 > DAT_00501498[0]) {
                    DAT_00501498[0] = rally - 1;
                }
            } else {
                if (rally > DAT_00501498[0]) {
                    DAT_00501498[0] = rally;
                }
                if (first > DAT_00501498[rally + 1]) {
                    DAT_00501498[rally + 1] = first;
                }
            }
        }
        if (DAT_00501464 == 0 && first == 1) {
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
            for (int p = 0; p < DAT_00501334; p++) {
                race.m_localPlayer = race.m_localPlayers[p];
                Car* car = race.m_localPlayer->car;
                if (service.Run(this, p, car) == -1) {
                    ((MenuScreen*)&service)->Release();
                    return -1;
                }
            }
            ((MenuScreen*)&service)->Release();
            if (DAT_00501472) {
                save->SaveRelay(first, 1);
            }
            for (int j = 0; j < batch; j++) {
                if (DAT_0057b9f4) {
                    SwitchMusic(0, 0);
                    return -1;
                }
                BYTE a = 0;
                BYTE b = 0;
                if (stages == 1) {
                    if (DAT_00501464 == 0) {
                        DEBUG_LOG("SetChampionshipUpdate");
                        race.unk248 = 1;
                        if (rallies == 1) {
                            b = 1;
                        }
                    }
                    if (DAT_00501464 <= 1) {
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
                if (DAT_00501472 && !(first & 1)) {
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
    if (DAT_00501464 == 0) {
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
extern int DAT_00508f60;
extern int DAT_0050149c;               // rallies unlocked
extern int DAT_005014b0[];             // unlocked arcade stages per rally
extern int DAT_004f7bc8[];             // car class of each opponent (5 per rally)
extern int DAT_004f7c08[];             // two values per rally for SetUnk844
struct G8_Opponent {
    const char* name;
    int icon;
};
extern G8_Opponent DAT_004f7c30[];

// NONMATCHING: RALLYTROPHY 0x433bc0
// 2026-11-17: EH lead was a misread (the trailing 'state 1' stores are lastA/lastB bytes). Roles: orig this=edi, zero=ebx, 1=ebp; ours this=ebp, zero=edi, 1=ebx. Forceinline free-function body cannot inline (EH object); zero-store probes do not flip roles.
// Championship / career continuation: front-end state machine (network screen, 0x11a4 screen, name entry, career data,
// track select), then the player setup and the per-rally service-area + race loop. Same flow and instruction stream
// (register-blind diff ratio 0.963, 1836 vs 1826+table bytes); VC6 gives `this` ebp/zero edi/rally ebx where the
// original has edi/ebx/ebp (and different frame-slot order), so most bytes differ. Tried: init/declaration order,
// `this` alias, zero as a variable, volatile locals, fastcall free function: none flips the allocation.
// Tried 2026-10-30 night: ~30 variants (declaration order permutations, init order/chained inits, do-while vs for(;;), ternary vs if, lastA/lastB decl swap, volatile info, reordered career stores): declaration order has no effect at all; original keeps carClass at [esp+0x20] and info at [esp+0x24] (ours swapped), lastA above lastB, 12 bytes longer; still 191 insns differ.
// Tried 2026-11-01 re-pass: 17 more variants (volatile self/this alias, local g for this, init order/chains, zero-store tweaks, decl moves of mode/limit/arcade, load order); none beats 191 insns; diff is the edi/ebx/ebp priority swap (orig this=edi zero=ebx one=ebp; ours zero=edi one=ebx this=ebp), not within permuter range.
// Tried 2026-11-15 (round 18, ~45 compiles): inline vs local menu/career alias, d/e temp folding, rally-1 local, lastA/lastB store forms and orders, `1 == n`/`n-1 == 0`/one-variable compares, init/zero-store order, dropping constant stores to probe weights (this/zero/one allocation never flips; this stays lowest). Best stays 186 insns; no kept change.
// Tried 2026-12-06 (rung 10, ~85 compiles, Sonnet): 1.00 witness has this=edi/one=ebx/rally=ebp (no DAT_00508f60 store; 1.01 added it, which only moves `xor ebx,ebx` first). Truncation probes: roles match the original (this=edi, zero=ebx, one=ebp) while `this` is dead in the AI-player loop (return before `trackSelect.LoadRallyData()`), and flip to this=ebp once `this` is live through it. `this` loses the allocation to the CSE'd `&service` temp (volatile `menu` flips it: 186 -> 159 insns) and the k+1 temp; ONE extra live `this` use at loop depth (`DAT_00508f60 = (int)this;` in the AI loop, inner t loop or while(n>0)) gives this=edi, 807 -> ~740 bytes, 186 -> 130 insns, size 1848 (not a legit statement; dead uses do not count). No natural statement found: r2->r merge, menu as reference/inner-scope/direct service., k loop as do-while/slot var/idx local, statement reorders in the AI loop, m ternary, `return -1` for goto done, local via mode.m_localPlayer: all neutral or worse.
// 2026-12-08 (Opus, ~45 compiles + one reorder.py run): insdiff --norm 374 -> 395 lines (807 -> 1329 differing, size 1840 -> 1848 = original) because of a BEHAVIOUR FIX: the original jumps from the victory test straight to the `mode` destructor (0x4342b2) and calls FUN_00432b30 only after the victory video or on quit (tail-merged at 0x4342a7); the old `quit:` label ran it on every exit (the minimal label-in-if fix alone is 497 lines). Now the quit sites call FUN_00432b30 then `goto done`, as StartRace does. StartRace lessons applied: lastA/lastB as two separate ifs (`mode == 0` sets unk248 and lastB on the last rally, then `mode <= 1` sets lastA; VC6 threads the jumps like the original's block order; the else-if chain is +3 lines, +4 bytes); CareerData gets SelectedClass/SelectedValue (unk22c replaces GameG8::unk5c10), `menu`/`info`/`fa`/`c` aliases dropped for direct `service.`/`trackSelect.rally[rally - 1].firstArcade/numArcade` (neutral or -4 lines). Register map is still this=ebp/zero=edi/limit=ebx (original this=edi/zero=ebx/rally=ebp, limit in memory); the `goto done` tail form decides which webs win: `goto done` after the victory block gives zero=ebx and limit in memory but this/rally swapped (426 lines). No effect or worse: do-while state loop (+4 bytes), named AI index/opponent pointer (removes the original's recompute after the call), TrackSelectMenu* tracks alias (467), reorder.py (s/n stores, 1 byte).
// 2026-12-09 (Sonnet, ~95 compiles): insdiff --norm 393 -> 180 lines (size 1848 -> 1852, 1329 -> 1350 differing bytes) with a member GameG8::RunService (Init/Setup/Run/Release, implicitly inlined): the extra `this` use at rally-loop depth flips this=ebp -> edi and zero=ebx like the original (a dead `DAT_00508f60 = (int)this;` there does the same). Left: the original keeps `limit` in [esp+0x28] and rally in ebp across the state loop; ours puts limit in ebp (rally in memory), +4 bytes. A volatile limit gives 314 -> (with RunService) 158 but is illegitimate; a dead `DAT_00508f60 = rally;` in the state loop gives 107 total. No effect: loop forms (while/do-while/for-step), declaration orders, local scopes of r/r2/k/t, r2->r merge, case-0 limit forms, chained/aliased initial stores, a separate state-loop rally variable (456), CountRallies helper (185).
// Merge review 2026-12-09: the RunService member was NOT merged (one-use helper = steering for a partial gain; GameG7::StartRace runs a different service sequence, so it cannot be a shared helper). Lead kept: one more use of `this` at rally-loop depth gives the original's this=edi / zero=ebx map, so the original probably reads a member there that we don't.
// 2026-12-09 (rung 3, Sonnet, ~80 compiles, no kept change; insdiff --norm 247 -> 247): rally is a register-resident web in the original from its init (`mov ebp,1` feeds the three stores of 1, `mov [esp+0x10],ebp` after the state loop is only the spill, `sub edx,ebp` in the count code still reads ebp), limit stays in memory. With a dead `this` use (`DAT_00508f60 = (int)this;` at while(n>0)) roles flip to this=edi/zero=ebx and insdiff drops 247 -> 99, left is limit=ebp vs rally in memory; a dead `DAT_005014b0[0] = rally;` at the state-loop bottom gives 76 (size +24). Removing the `limit = 4` init (unsafe: state 99 test reads it) drops limit out of the register (size 1836, 205), so limit's ref count decides it; rally gets no natural extra read. No effect: chained init in all 6 orders, case-1 statement orders (7), case-4 `rally = curRally; rally++`, limit as bool `wide` (4 + wide: size -4), while-test-top, if/else limit, ternary limit, unsigned limit, `&limit` taken (119), global re-read as limit (153-270), declaration order of limit/rally.
// 2026-12-13 (iteration 136, rung 3b, ~45 compiles): insdiff --norm 470 -> 426 lines (size 1848 -> 1840, 1329 -> 1355 differing bytes) by writing `state = 4;` after `carClass = career.SelectedClass();` in case 3 (zero=ebx now like the original; this=ebp, limit=edi, loop-top xor/jmp pair missing). No effect: limit merged with count, AI-loop temps/references/store order (size -12), inline m_localPlayer (-8 bytes, 463), state-store order in cases 0/1/2/4, end-of-loop/s++ n-- orders; dead `this` use at while(n>0) plus dead `rally` ref in the state loop still gives 259 on this base (160 on the old base), so the allocation (this>zero>rally>limit in the original) is still unreachable naturally.
// 2026-12-14 (iteration 147, rung 3b, ~8 compiles): state loop as `while (state < limit)` (test at top, no trailing if/break) gives insdiff --norm 426 -> 421 lines, size 1840 -> 1844, 1355 -> 1297 differing bytes (natural). No effect: `limit = r ? 5 : 4`, case 0 `continue` -> `break`. Worse (460): `goto done` from case 0 (drops the state-99 test), `state != 99` in the loop test, a `cur` copy of state for the switch. Register map still this=ebp/zero=edi/limit in edi vs the original's this=edi/zero=ebx/rally=ebp.
// 2026-12-15 (iteration 245, ~35 compiles): state loop back to `for (;;) { switch (state) {...} if (state >= limit) break; }`, on control-flow evidence: the original's case 0 success path jumps straight to the switch dispatch (`jmp 0x433c20`), skipping the loop test; a `continue` in `while (state < limit)` jumps to the test (VC6 does not thread 1 < limit), only a loop whose top is the switch gives the original's edge. Undoes iteration 147's metric gain (1844 -> 1840 bytes, 1297 -> 1355 differing, insdiff --norm 421 -> 426 lines); the register map is unchanged. Lead (probe, not kept): with all three case-3 screen accesses through a local `GameScreen59E4* cars = &screen59e4;` the loop gets the original's whole skeleton (entry `jmp` over a back-edge `xor zero,zero`, `push 0; push 0` immediates in case 3, case 1's stage store no longer tail-merged) and the exact size 1848, but SelectedValue is then read as [cars+0x22c] where the original reads [this+0x5c10]; with only Run/SelectedClass through it VC6 folds it back (identical bytes). So in the original the &screen59e4 temp outranks the pooled zero in case 3 because esi (state) is not free there; no source form found that keeps state live across that call. No effect: names of limit/rally (maxState, stateLimit, lastState, curRally, rallyNo: identical bytes, no name tie), limit in a block scope around the loop, `state++` in case 3 (VC6 knows state == 3 in the case and folds it), index forms `s + e - d` / `e + s - d` / `e + (s - d)` / `s - (d - e)` (canonicalised; the original's (s - d) + e order is a register effect), Run(game) with defaulted player/net (header prototype in a scratch copy, identical). Probes: dead `this` use at while(n>0) on this base gives this=edi but zero=ebp, limit=ebx (insdiff changed lines 208 -> 161); plus a dead rally use at the loop bottom rally=ebx, limit=ebp (121).
// 2026-12-17 (iteration 255, ~30 compiles, 1848 / 1091 differing, 165 insns, no byte change): kept the case-4 `rally = trackSelect.curRally + 1` (the one-use cr temp gone, identical). Case-3 lead (measured, not kept): `carClass = screen59e4.SelectedCar();` (StageScreen's inline accessor, as StartRace uses it) reproduces the original's case-3 code shape exactly: `lea reg,[this+0x59e4]` shared by the Start call's ecx and the carSel / list reads ([reg+0x124], [reg+edx*8+0x12c]) while pairIndex is read through this ([this+0x5c10]), and the zero pool goes to ebx as in the original; but limit takes edi, this ebp, rally stays in memory (1840 B, 1355 differing, 204 insns, --norm 208 vs 159). On that form: renaming limit (4 names), limit declared first, SelectedPair() for unk1c: identical (no name / declaration tie: limit outweighs rally for a reason in the counts). A local `StageScreen* cars` for all three accesses gives 1848 B but reads pairIndex through cars and puts this in ebp (1328, 224 insns). No effect on the current form: `limit <= state` / `!(state < limit)` loop tests, `4 + (r != 0)`, limit stored before DAT_00501464, `for (limit = 4;;)`, `while (1)`, rally / stage init order, case-1 store order (1844 B), unk1c before state in case 3. Left: the original's ranks in the state loop are zero (ebx) > state (esi) > this (edi) > rally (ebp) > limit (memory); every form here ranks limit above rally.
// 2026-12-18 (iteration 269): renamed FUN_00433bc0 -> RunArcade (previous line `int Game::FUN_00433bc0()`: commit 403cd46). Evidence: Game::Run calls it
// for main menu entry 1 after setting DAT_00501458 = 1 / DAT_0050145c = 0; DAT_00501458 is the arcade flag (TrackSelectMenu::LoadRallyData shows
// record->arcadeTime instead of record->time when it is set; SaveGame::SaveSlot writes savegame/arcade<slot>.SAV for it) and DAT_0050145c the damage
// switch (off here). The body races the player against five AI cars (data/AI/ai1.ini, names / icons / classes from the per-rally opponent tables
// DAT_004f7c30 / DAT_004f7bc8) over each rally's arcade stages (TrackSelectMenu::rally[].firstArcade / numArcade, GetArcadeStageCount) and on a
// resumed save unlocks the arcade stages (DAT_005014b0) and rallies (DAT_0050149c) reached. StartRace 0x433220 is entry 0, the rally mode.
// 2026-12-18 (iteration 269, ~40 compiles, 1848 / 1091 unchanged, raw insdiff 329 -/+ lines; previous body: commit 403cd46): kept, identical bytes:
// the screen result `r` is block-scoped per case (the exact sibling StartRace 0x433220 spells `case 0: { int r = screen2dd4.Run(this); ...`), and
// its other three meanings get their own names (`stages` = an unlocked rally's arcade stage count, `reached` = stages reached in the resumed rally,
// `status` = the service area's result); the rally loop is `for (; count > 0; count--, rally++)` with its locals (s, n, s0, n0, m, t, lastA,
// lastB, d, e, r2) declared in the loop as in StartRace; `arcade` is `resumed` (StartRace's name: set when screen24fc loads a save, it skips the
// player setup and unlocks the reached stages once) and `unk1c` is `carValue` (the car screen's pairIndex, StartRace's carValue). Not kept:
// case 2 without r (`state = (playerName.Open(this, 0) == -1) ? 1 : 3;` or if/else): 1832 B / 1316; SelectedCar() / SelectedPair() in case 3
// on this base 1840 / 1355 (as iteration 255); `RaceSession* rs = &session` (StartRace's form) for the session calls: identical; stage / rally /
// carValue initialised from rally (`rally = 1; stage = rally; carValue = rally;`, `stage = rally = carValue = 1`, `carValue = stage = rally = 1`):
// copy-propagated, 1093 (one store moves). Probes (not kept): `(void)&limit` is dropped (identical); a dead `DAT_00508f60 = rally;` at the
// loop bottom gives rally ebx, limit ebp and no zero register (1328, 319 lines); `volatile int limit` gives the original's zero = ebx, the
// original's slots for limit [0x28] and resumed [0x2c] and the IV slots of the rally loop follow (raw insdiff 329 -> 259, 1840 B / 1324),
// but ebp becomes a pooled constant 1 (the 1.00 build's one = ebx role) instead of rally. So the whole frame difference is downstream of
// limit holding a register: the original ranks rally above both limit and the constant 1 in the state loop. Copy-propagated references
// do not count, so the missing rally weight must be a reference that survives into the code.
// 2026-12-18 (iteration 270, ~8 compiles, 1848 / 1091 unchanged): read the original's state loop and count block for a rally use ours lacks.
// There is none in the final code: rally is ebp from `mov ebp,1` (whose value also feeds the stage / carValue init stores and rally's own home
// store [esp+0x10]), defined in case 1 (`mov ebp,[esp+0x78]`) and case 4 (`lea ebp,[eax+1]`), spilled at the loop exit and read once by the
// count block (`sub edx,ebp`); every other state-loop instruction matches ours. The rest of the function (player setup, rally loop) is the same
// code with ebp / ebx and the rally-loop IV slots renamed, so the whole difference is the state-loop allocation. Probes: without the 1.01
// `DAT_00508f60 = 0;` store the allocation is unchanged (zero ebp, limit ebx; 1840 / 1332), so the 1.01 store is not what ranks limit over rally.
// No effect: case 1 stage stored before rally (loads unk2c first as the original: 1093, registers unchanged); `count -= rally - 1;` and
// `count = count - rally + 1;` (identical). Worse: `return -1;` for the state-99 exit (1828 / 1348).
int Game::RunArcade()
{
    DAT_00508f60 = 0;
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
            DAT_00501464 = r;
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
                carClass = screen59e4.list[screen59e4.carSel[0]].car;
                state = 4;
                carValue = screen59e4.pairIndex;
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
                rally = trackSelect.curRally + 1;
                state = 5;
                if (DAT_00501464 == 2) {
                    stage = trackSelect.curStage + 1;
                }
            }
            break;
        }
        if (state >= limit) {
            break;
        }
    }
    if (state == 99) {
        goto done;
    }
    DAT_00501334 = 1;
    count = 1;
    if (DAT_00501464 == 0) {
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
        p->SetName(DAT_00501338[0]);
        p->unk20 = DAT_005013ec[0];
        p->carModel = carClass + 1;
        p->startSlot = 6;
        p->unk24 = carValue;
        p->CreateCar();
        mode.AddPlayer(p);
        for (k = 0; k < 5; k++) {
            Player* ai = new Player((int)"data/AI/ai1.ini");
            ai->carModel = DAT_004f7bc8[DAT_0050132c * 5 + k];
            ai->unk24 = 1;
            ai->startSlot = k + 1;
            ai->SetName(DAT_004f7c30[DAT_0050132c * 5 + k].name);
            ai->unk20 = DAT_004f7c30[DAT_0050132c * 5 + k].icon;
            mode.AddPlayer(ai);
        }
    }
    local = mode.m_localPlayer;
    trackSelect.LoadRallyData();
    for (; count > 0; count--, rally++) {
        int s, n, s0, n0;
        if (DAT_00501464 == 2) {
            s = stage;
            n = 1;
        } else {
            s = trackSelect.rally[rally - 1].firstArcade + 1;
            n = trackSelect.rally[rally - 1].numArcade;
        }
        if (resumed) {
            for (k = 1; k < rally; k++) {
                int stages = trackSelect.GetArcadeStageCount(k);
                if (stages > DAT_005014b0[k]) {
                    DAT_005014b0[k] = stages;
                }
            }
            int reached = s - trackSelect.rally[rally - 1].firstArcade;
            if (reached <= 1) {
                if (rally - 1 > DAT_0050149c) {
                    DAT_0050149c = rally - 1;
                }
            } else {
                if (rally > DAT_0050149c) {
                    DAT_0050149c = rally;
                }
                if (reached > DAT_005014b0[rally]) {
                    DAT_005014b0[rally] = reached;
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
        if (DAT_00501464 == 0 && s == trackSelect.rally[rally - 1].firstArcade + 1) {
            ShowCountryVideo(rally);
        }
        while (n > 0) {
            int m = n;
            if (n >= 2) {
                m = 2;
            }
            service.Init(rally, s, m);
            service.Setup(this);
            int status = service.Run(this, 0, local->car);
            service.Release();
            if (status == -1) {
                goto done;
            }
            for (int t = 0; t < m; t++) {
                if (DAT_0057b9f4) {
                    SwitchMusic(0, 0);
                    goto done;
                }
                BYTE lastA = 0;
                BYTE lastB = 0;
                if (n == 1) {
                    if (DAT_00501464 == 0) {
                        mode.unk248 = 1;
                        if (count == 1) {
                            lastB = 1;
                        }
                    }
                    if (DAT_00501464 <= 1) {
                        lastA = 1;
                    }
                } else {
                    mode.unk248 = 0;
                }
                mode.unk28 = rally;
                mode.unk2c = s;
                ReleaseFrontEnd();
                ((G7_Session*)&session)->FUN_0048e660();
                int d = trackSelect.rally[rally - 1].firstArcade + 1;
                int e = (rally - 1) * 2;
                mode.SetUnk844(DAT_004f7c08[s - d + e]);
                mode.SendGrid(0);
                int r2 = session.Run(&mode, 0, lastA, lastB);
                session.Shutdown();
                BuildFrontEnd();
                if (r2 == 1) {
                    s++;
                    n--;
                } else if (r2 == -2) {
                    SwitchMusic(0, 0);
                    goto done;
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
    if (DAT_00501464 == 0 && mode.m_localPlayer->rank == 1) {
        StopMusic();
        PlayVictoryVideo();
        SwitchMusic(0, 0);
    }
done:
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
extern int DAT_0050145c;
extern int DAT_00508f60;
extern int DAT_00508be0;
// game.ini keys (0x4f7688)
const ConfigKey G9_GameIniKeys[12] = {
    { "NumberOfCars", 1 },        { "NumberOfTracks", 1 },       { "TorqueMultiplier", 2 },
    { "DefaultMusicVolume", 1 },  { "ResetTimeAir", 2 },         { "ResetTimeJam", 2 },
    { "ResetTimeOutOfTrack", 2 }, { "ResetTimeIllegal1", 2 },    { "ResetTimeIllegal2", 2 },
    { "CPUGapsNovice", 2 },       { "CPUGapsIntermediate", 2 },  { "CPUGapsExpert", 2 },
};
// demo.ini keys (0x4f7ce0)
static const ConfigKey G9_DemoKeys[9] = {
    { "Demo1Car", 1 }, { "Demo1Track", 1 }, { "Demo1Stage", 1 },
    { "Demo2Car", 1 }, { "Demo2Track", 1 }, { "Demo2Stage", 1 },
    { "Demo3Car", 1 }, { "Demo3Track", 1 }, { "Demo3Stage", 1 },
};

// original: FUN_00434300 (thiscall; the alternative entry used when T_56b0b8::FUN_004853d0() is set)
// FUNCTION: RALLYTROPHY 0x434300
void Game::RunNetworkGame()
{
    DAT_00508f60 = 0;
    LoadingScreen* image = new LoadingScreen(DAT_0056b0ac, "data/menu/loading0.tga", 0, 1); // 2026-12-16 (iteration 246): was OverlayImage
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    DAT_0056b0ac->BeginScene();
    DAT_0056b0ac->vf38(0);
    image->Draw(DAT_0056b0ac, 0);
    DAT_0056b0ac->EndScene();
    DAT_0056b0ac->Present();
    delete image;
    DAT_00501454 = 1;
    DAT_00501458 = 0;
    DAT_0050145c = 1;
    DAT_00501464 = 2;
    DAT_00501334 = 1;
    Config config;
    config.Define(G9_GameIniKeys, 12);
    config.Load("data/settings/game.ini", 1, 0, 0);
    // 2026-12-16 (iteration 246): was `screen59e4.numCars = ...` (numCars = count 0x23c)
    screen59e4.count = config.GetInt("NumberOfCars");
    trackSelect.rallyCount = config.GetInt("NumberOfTracks");
    torqueMultiplier = config.GetFloat("TorqueMultiplier");
    defaultMusicVolume = config.GetInt("DefaultMusicVolume");
    DAT_00501518 = config.GetFloat("ResetTimeAir");
    DAT_0050151c = config.GetFloat("ResetTimeJam");
    DAT_00501520 = config.GetFloat("ResetTimeOutOfTrack");
    DAT_00501524 = config.GetFloat("ResetTimeIllegal1");
    DAT_00501528 = config.GetFloat("ResetTimeIllegal2");
    DAT_0050150c = config.GetFloat("CPUGapsNovice");
    DAT_00501510 = config.GetFloat("CPUGapsIntermediate");
    DAT_00501514 = config.GetFloat("CPUGapsExpert");
    config.Close();
    NetRace net;
    net.SetUnk850(1);
    DAT_0056b0b8->m_race = &net;
    net.unk28 = 1;
    net.unk2c = 1;
    if (net.StartSession()) {
        records.FUN_00490470("data/highscores/highscores.hs");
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
                if (DAT_0056b0b8->GetStatus() == 1) {
                    CopyWideToAnsi(DAT_00501338[0], DAT_0056b0b8->m_playerName, 0x1e);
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
            NetSession* n = DAT_0056b0b8;
            DAT_00501458 = n->m_rallyInfo[2];
            DAT_00501464 = n->m_rallyInfo[3];
            DAT_00501314 = n->m_ghostMode;
            DAT_0050145c = n->m_damage;
            int rally = n->m_rallyInfo[0];
            int firstStage = n->m_rallyInfo[1];
            DAT_00501468 = n->m_rallyInfo[2] ? 3 : 1;
            int tracks = 1;
            if (DAT_00501464 == 0) {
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
                    if (DAT_00501464 == 2) {
                        stageNo = firstStage;
                        stageCount = 1;
                    } else {
                        stageNo = 1;
                        if (DAT_00501458 == 0) {
                            stageCount = trackSelect.GetStageCount(rally);
                        } else {
                            stageCount = table[-1];
                        }
                    }
                    if (DAT_00501458 != 0) {
                        offset = table[0];
                    }
                    for (int i = 0; i < (int)net.m_players.size(); i++) {
                        net.m_players[i]->ResetRallyProgress();
                        net.m_players[i]->CreateCar();
                        if (DAT_00501458 == 0) {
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
                            if (DAT_0057b9f4) {
                                goto done;
                            }
                            if (stageCount == 1 && DAT_00501464 == 0) {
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
        FUN_004327d0(this);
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
    DAT_00508f60 = 0;
    DAT_00501468 = 1;
    ReplayRace race;
    if (replays.Run(this) == -1) {
        return -1;
    }
    if (DAT_0057b9f4) {
        SwitchMusic(0, 0);
        return -1;
    }
    DAT_00501470 = 1;
    trackSelect.LoadRallyData();
    race.Slot10(2, 1);
    ReleaseFrontEnd();
    ((G7_Session*)&session)->FUN_0048e660();
    session.RunAttract(&race);
    session.Shutdown();
    BuildFrontEnd();
    SwitchMusic(0, 0);
    DAT_00501470 = 0;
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
    DAT_00508be0++;
    if (DAT_00508be0 > 2) {
        DAT_00508be0 = 0;
    }
    ReleaseFrontEnd();
    DAT_0056b0b4->Refresh();
    Player player(1, 0);
    ((G9_PlayerSet&)player).Set(c[DAT_00508be0]);
    GhostRace race;
    ((G9_RaceSet&)race).Set(a[DAT_00508be0], b[DAT_00508be0], &player);
    ((G7_Session*)&session)->FUN_0048e660();
    session.Run(&race, DAT_00508be0 + 1, 0, 0);
    session.Shutdown();
    DAT_0056b0b4->Unacquire();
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
struct G10_RectVector {
    std::allocator<UIRect*> alloc;
    UIRect** first;
    UIRect** last;
    UIRect** end;
    void Insert(UIRect** pos, unsigned int n, UIRect* const& value); // 0x4bc680
    void InsertOne(UIRect** pos, UIRect* const& value) { Insert(pos, 1, value); }
    void PushBack(UIRect* const& value) { InsertOne(last, value); }
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    unsigned int SizeCall() const; // 0x414460
    UIRect** Ucopy(UIRect* const* f, UIRect* const* l, UIRect** d); // 0x424320
    void Ufill(UIRect** d, unsigned int n, UIRect* const& value); // 0x424350
    void Destroy(UIRect** f, UIRect** l); // 0x403130
    static void Construct(UIRect** p, UIRect* const& value); // 0x403140
    UIRect** CopyInline(UIRect* const* from, UIRect* const* finish, UIRect** out)
    {
        for (; from != finish; ++out, ++from)
            Construct(out, *from);
        return out;
    }
    void FillInline(UIRect** out, unsigned int count, UIRect* const& value)
    {
        for (; 0 < count; --count, ++out)
            Construct(out, value);
    }
    void PushBackExpanded(UIRect* const& value)
    {
        UIRect** pos = last;
        if ((unsigned int)(end - last) < 1) {
            unsigned int count = Size() + (1 < Size() ? Size() : 1);
            UIRect** storage = alloc.allocate(count, (void*)0);
            UIRect** out = CopyInline(first, pos, storage);
            Ufill(out, 1, value);
            Ucopy(pos, last, out + 1);
            Destroy(first, last);
            alloc.deallocate(first, end - first);
            end = storage + count;
            last = storage + SizeCall() + 1;
            first = storage;
        } else if ((unsigned int)(last - pos) < 1) {
            Ucopy(pos, last, pos + 1);
            Ufill(last, 1 - (last - pos), value);
            for (UIRect** from = pos; from != last; ++from)
                *from = value;
            last += 1;
        } else {
            Ucopy(last - 1, last, last);
            UIRect** to = last;
            UIRect** from = last - 1;
            while (pos != from)
                *--to = *--from;
            for (from = pos; from != pos + 1; ++from)
                *from = value;
            last += 1;
        }
    }
};
#pragma comment(linker, "/alternatename:?Insert@G10_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?SizeCall@G10_RectVector@@QBEIXZ=?size@?$vector@PAXV?$allocator@PAX@std@@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?Ucopy@G10_RectVector@@QAEPAPAVUIRect@@PBQAV2@0PAPAV2@@Z=?_Ucopy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEPAPAXPBQAX0PAPAX@Z")
#pragma comment(linker, "/alternatename:?Ufill@G10_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?_Ufill@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?Destroy@G10_RectVector@@QAEXPAPAVUIRect@@0@Z=?_Destroy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAX0@Z")
#pragma comment(linker, "/alternatename:?Construct@G10_RectVector@@SAXPAPAVUIRect@@ABQAV2@@Z=?_Construct@std@@YAXPAPAXABQAX@Z")
typedef char G10_RectVectorLayoutCheck[sizeof(G10_RectVector) == sizeof(std::vector<UIRect*>) ? 1 : -1];
#define G10_ADD(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((G10_RectVector*)&rects)->PushBack(rect); \
    } while (0)
#define G10_ADD_LAST(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((G10_RectVector*)&rects)->PushBackExpanded(rect); \
    } while (0)
extern ConfigKey DAT_004f7618[];   // mainmenu.ini key table (14 keys)

/* FUNCTION: RALLYTROPHY 0x434e00 */
// Exact 1572-byte match / 81 relocations. G10_RectVector pins six insert calls and the final inline prefix copy.
// Local comparison and operand audit: docs/analysis/main-menu-layout.md.
// original: FUN_00434e00 (thiscall; Game main-menu layout loader)
void Game::LoadMainMenuLayout()
{
    Config config;
    UIRect* rect;
    config.Define(DAT_004f7618, 0xe);
    PinnedString path("data/extras/mainmenu.ini");
    config.Load(path.c_str(), true, false, 0);
    G10_ADD("RallyText_UpperLeft", "RallyText_LowerRight");
    G10_ADD("ArcadeText_UpperLeft", "ArcadeText_LowerRight");
    G10_ADD("NetworkText_UpperLeft", "NetworkText_LowerRight");
    G10_ADD("OptionsText_UpperLeft", "OptionsText_LowerRight");
    G10_ADD("HighScoreText_UpperLeft", "HighScoreText_LowerRight");
    G10_ADD("ReplayText_UpperLeft", "ReplayText_LowerRight");
    G10_ADD_LAST("QuitText_UpperLeft", "QuitText_LowerRight");
}

// ---- Group G11 (draft GB) ----

// Private Game view for group G11. The complete Game layout is being assembled
// in parallel; only fields touched by this group are named here.
extern RenderDevice* DAT_0056b0ac;
extern float DAT_0056aea8, DAT_0056aeac;
extern float DAT_004e14e8, DAT_004e14c0, DAT_004e14e0, DAT_004e1350, DAT_004e14bc;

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
    positions[1].x = DAT_0056aea8 * cursorWidth + p.x;
    positions[1].y = p.y;
    positions[2].x = positions[1].x;
    positions[2].y = DAT_0056aeac * cursorHeight + p.y;
    positions[3].x = p.x;
    positions[3].y = positions[2].y;
    color.value = 0xffffffff;

    DAT_0056b0ac->vf35(sprite1390d8);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4355a0
// Draws the 512 x 32 strip of sprite1390dc at (x, y), scaled to the screen.
void Game::DrawMainLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = DAT_0056aea8 * 512.0f;
    float h = DAT_0056aeac * 32.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    DAT_0056b0ac->vf35(sprite1390dc);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435710
// Draws the 256 x 32 strip of sprite1390e0 at (x, y), scaled to the screen.
void Game::DrawQuitLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = DAT_0056aea8 * 256.0f;
    float h = DAT_0056aeac * 32.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    DAT_0056b0ac->vf35(sprite1390e0);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435880
// Draws the 512 x 32 strip of sprite1390e4 at (x, y), scaled to the screen.
void Game::DrawSelectLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = DAT_0056aea8 * 512.0f;
    float h = DAT_0056aeac * 32.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    DAT_0056b0ac->vf35(sprite1390e4);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4359f0
// Draws the 1024 x 16 strip of sprite1390e8 at (x, y), scaled to the screen.
void Game::DrawLongLine(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float w = DAT_0056aea8 * 1024.0f;
    float h = DAT_0056aeac * 16.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[0].x = positions[3].x = x;
    positions[0].y = positions[1].y = y;
    positions[1].x = positions[2].x = w + x;
    positions[2].y = positions[3].y = h + y;
    DAT_0056b0ac->vf35(sprite1390e8);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435b60
// Menu frame: b rows (42 px apart, the first at row a) of the 0x4355a0 strip (c set) or the 0x435880 strip, then if d
// a cap strip (0x435710 when e, else 0x4355a0) whose y is f in 1024x768 units (-1: 604).
void Game::DrawMenuFrame(int a, int b, int c, int d, int e, float f)
{
    float x = DAT_0056aea8 * 48.0f;
    float y = (a * 42.0f + 214.0f) * DAT_0056aeac;
    for (; b > 0; b--) {
        if (c) {
            DrawMainLine(x, y);
        } else {
            DrawSelectLine(x, y);
        }
        y = DAT_0056aeac * 42.0f + y;
    }
    if (e) {
        if (d) {
            if (f == -1.0f) {
                DrawQuitLine(DAT_0056aea8 * 48.0f, DAT_0056aeac * 604.0f);
            } else {
                DrawQuitLine(DAT_0056aea8 * 48.0f, DAT_0056aeac * f);
            }
        }
    } else if (d) {
        if (f == -1.0f) {
            DrawMainLine(DAT_0056aea8 * 48.0f, DAT_0056aeac * 604.0f);
        } else {
            DrawMainLine(DAT_0056aea8 * 48.0f, DAT_0056aeac * f);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x435ca0
// Same layout as FUN_00435b60 with the 0x4359f0 strip instead of 0x435880 and rows starting 4 units lower.
void Game::DrawMenuFrameLong(int a, int b, int c, int d, int e, float f)
{
    float x = DAT_0056aea8 * 48.0f;
    float y = (a * 42.0f + 218.0f) * DAT_0056aeac;
    for (; b > 0; b--) {
        if (c) {
            DrawMainLine(x, y);
        } else {
            DrawLongLine(x, y);
        }
        y = DAT_0056aeac * 42.0f + y;
    }
    if (e) {
        if (d) {
            if (f == -1.0f) {
                DrawQuitLine(DAT_0056aea8 * 48.0f, DAT_0056aeac * 604.0f);
            } else {
                DrawQuitLine(DAT_0056aea8 * 48.0f, DAT_0056aeac * f);
            }
        }
    } else if (d) {
        if (f == -1.0f) {
            DrawMainLine(DAT_0056aea8 * 48.0f, DAT_0056aeac * 604.0f);
        } else {
            DrawMainLine(DAT_0056aea8 * 48.0f, DAT_0056aeac * f);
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
int Game::FUN_00436250(MenuScreen* screen)
{
    float x, y;
    int wait = 0;
    int choice = 1;
    int first = 1;
    Color color;
    DAT_0056b0bc->ClearKeys();
    while (1) {
        if (!PumpMessages(wait)) {
            break;
        }
        Update();                       // 2026-12-15 (iteration 241): was `((MenuGame*)this)->Update();`
        if (!DAT_0056b0ac->m_active) {
            wait = (int)DAT_0056b0ac;
            continue;
        }
        wait = 0;
        if (first) {
            first = 0;
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
        }
        if (DAT_0057ba28[VK_LEFT] && choice == 1) {
            choice = 0;
            float wx = DAT_0056aea8 * 496.0f;
            float wy = DAT_0056aeac * 400.0f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DAT_0056b0c0->SetPosition((Vec2*)&WarpPoint(wx, wy));
            DAT_0056b0bc->ClearKeys();
            soundMove.Play();
        }
        if (DAT_0057ba28[VK_RIGHT] && choice == 0) {
            choice = 1;
            float wx = DAT_0056aea8 * 528.0f;
            float wy = DAT_0056aeac * 400.0f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DAT_0056b0c0->SetPosition((Vec2*)&WarpPoint(wx, wy));
            DAT_0056b0bc->ClearKeys();
            soundMove.Play();
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (yesRect->Contains(*DAT_0056b0c0->GetPosition()) && choice == 1) {
            choice = 0;
            soundMove.Play();
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        } else if (noRect->Contains(*DAT_0056b0c0->GetPosition()) && choice == 0) {
            choice = 1;
            soundMove.Play();
        }
        if (DAT_0057ba28[VK_RETURN] || DAT_0057ba20) {
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            soundSelect.Play();
            break;
        }
        if (DAT_0057ba28[VK_ESCAPE]) {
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
        if (!DAT_0056b0ac->BeginScene()) {
            continue;
        }
        DAT_0056b0ac->vf38(0);
        DrawConfirmBackground();
        y = DAT_0056aeac * 350.0f;
        color.value = DAT_00508c04;
        WrappedGlyphFont* t = smallText;
        t->SetColorObj(color);
        x = DAT_0056aea8 * 512.0f - t->GetWidth(GetText(0xa2), 0) * 0.5f;
        t->Print(DAT_0056b0ac, x, y, GetText(0xa2), 0, 1.0f, 1.0f);
        std::string line(GetText(0x22));
        line += "/";
        line += GetText(0x23);
        y = DAT_0056aeac * 387.0f;
        const char* p = line.c_str();
        x = DAT_0056aea8 * 512.0f - t->GetWidth(p, 0) * 0.5f;
        if (choice == 0) {
            color.value = DAT_00508c0c;
        }
        t->SetColorObj(color);
        t->Print(DAT_0056b0ac, x, y, GetText(0x22), 0, 1.0f, 1.0f);
        color.value = DAT_00508c04;
        t->SetColorObj(color);
        x = x + t->GetWidth(GetText(0x22), 0);
        t->Print(DAT_0056b0ac, x, y, "/", 0, 1.0f, 1.0f);
        x = x + t->GetWidth("/", 0);
        // fakematch: these last two colours are assigned as Color temporaries (the earlier ones store the member);
        // the two extra inline constructor calls set the inline budget that decides how the string members expand.
        if (choice == 1) {
            color = Color(DAT_00508c0c);
        }
        t->SetColorObj(color);
        t->Print(DAT_0056b0ac, x, y, GetText(0x23), 0, 1.0f, 1.0f);
        color = Color(DAT_00508c04);
        t->SetColorObj(color);
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*DAT_0056b0c0->GetPosition());
        DAT_0056b0ac->EndScene();
        DAT_0056b0ac->Present();
    }
    DAT_0056b0bc->ClearKeys();
    DAT_0057ba20 = 0;
    DAT_0057ba24 = 0;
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

extern unsigned char DAT_0057ba35, DAT_0057ba43, DAT_0057ba4d, DAT_0057ba4f;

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
    DAT_0056b0bc->ClearKeys();
    while (1) {
        if (!PumpMessages(wait)) {
            break;
        }
        Update();                       // 2026-12-15 (iteration 241): was `((MenuGame*)this)->Update();`
        if (!DAT_0056b0ac->m_active) {
            wait = (int)DAT_0056b0ac;
            continue;
        }
        wait = 0;
        if (first) {
            first = 0;
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
        }
        if (DAT_0057ba4d && sel == 1) {
            sel = 0;
            float wx = DAT_0056aea8 * 496.0f;
            float wy = DAT_0056aeac * 400.0f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DAT_0056b0c0->SetPosition((Vec2*)&WarpPoint(wx, wy));
            DAT_0056b0bc->ClearKeys();
            soundMove.Play();
        }
        if (DAT_0057ba4f && sel == 0) {
            sel = 1;
            float wx = DAT_0056aea8 * 528.0f;
            float wy = DAT_0056aeac * 400.0f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DAT_0056b0c0->SetPosition((Vec2*)&WarpPoint(wx, wy));
            DAT_0056b0bc->ClearKeys();
            soundMove.Play();
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (yesRect->Contains(*DAT_0056b0c0->GetPosition()) && sel == 1) {
            sel = 0;
            soundMove.Play();
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        } else if (noRect->Contains(*DAT_0056b0c0->GetPosition()) && sel == 0) {
            sel = 1;
            soundMove.Play();
        }
        if (DAT_0057ba35 || DAT_0057ba20) {
            soundSelect.Play();
            break;
        }
        if (DAT_0057ba43) {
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
        if (!DAT_0056b0ac->BeginScene()) {
            continue;
        }
        DAT_0056b0ac->vf38(0);
        DrawConfirmBackground();
        y = DAT_0056aeac * 350.0f;
        color.value = DAT_00508c04;
        WrappedGlyphFont* t = smallText;
        t->color.value = color.value;
        x = DAT_0056aea8 * 512.0f - t->GetWidth(GetText(0x21), 0) * 0.5f;
        t->Print(DAT_0056b0ac, x, y, GetText(0x21), 0, 1.0f, 1.0f);
        G14_Str line(GetText(0x22));
        line.Append("/");
        line.Append(GetText(0x23));
        y = DAT_0056aeac * 387.0f;
        const char* p = line.str().c_str();
        x = DAT_0056aea8 * 512.0f - t->GetWidth(p, 0) * 0.5f;
        if (sel == 0) {
            color.value = DAT_00508c0c;
        }
        t->color.value = color.value;
        t->Print(DAT_0056b0ac, x, y, GetText(0x22), 0, 1.0f, 1.0f);
        color.value = DAT_00508c04;
        t->color.value = color.value;
        x = x + t->GetWidth(GetText(0x22), 0);
        t->Print(DAT_0056b0ac, x, y, "/", 0, 1.0f, 1.0f);
        x = x + t->GetWidth("/", 0);
        if (sel == 1) {
            color.value = DAT_00508c0c;
        }
        t->color.value = color.value;
        t->Print(DAT_0056b0ac, x, y, GetText(0x23), 0, 1.0f, 1.0f);
        color.value = DAT_00508c04;
        t->color.value = color.value;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*DAT_0056b0c0->GetPosition());
        DAT_0056b0ac->EndScene();
        DAT_0056b0ac->Present();
    }
    DAT_0056b0bc->ClearKeys();
    DAT_0057ba20 = 0;
    DAT_0057ba24 = 0;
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
struct G15_Str {
    G15_Str(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    ~G15_Str()
    {
        if (ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, res + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, res = 0;
    }
    void Append(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            Xlen();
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
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    static void Xlen();                // 0x4bd00b
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

// ---- Group G16 (draft GG) ----

extern unsigned char DAT_0057ba35, DAT_0057ba43, DAT_0057ba4d, DAT_0057ba4f;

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
    if (DAT_0057ba4d && dialogChoice == 1) {
        dialogChoice = 0;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DAT_0056b0c0->SetPosition((Vec2*)&G16_WarpPoint(DAT_0056aeac * 400.0f, DAT_0056aea8 * 496.0f));
        DAT_0056b0bc->ClearKeys();
    }
    if (DAT_0057ba4f && dialogChoice == 0) {
        dialogChoice = 1;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DAT_0056b0c0->SetPosition((Vec2*)&G16_WarpPoint(DAT_0056aeac * 400.0f, DAT_0056aea8 * 528.0f));
        DAT_0056b0bc->ClearKeys();
    }
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    if (yesRect->Contains(*DAT_0056b0c0->GetPosition())) {
        dialogChoice = 0;
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    } else if (noRect->Contains(*DAT_0056b0c0->GetPosition())) {
        dialogChoice = 1;
    }
    if (DAT_0057ba35 || DAT_0057ba20) {
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
        DAT_0056b0bc->ClearKeys();
        soundSelect.Play();
        pressed = 1;
    }
    if (DAT_0057ba43) {
        dialogChoice = 1;
        soundSelect.Play();
        pressed = 1;
        DAT_0056b0bc->ClearKeys();
    }
    DrawConfirmBackground();
    WrappedGlyphFont* t = smallText;
    float y = DAT_0056aeac * 350.0f;
    color.value = DAT_00508c04;
    float x = DAT_0056aea8 * 512.0f;
    t->color.value = color.value;
    x -= t->GetWidth(GetText(0x21), 0) * 0.5f;
    t->Print(DAT_0056b0ac, x, y, GetText(0x21), 0, 1.0f, 1.0f);
    G16_String text(GetText(0x22));
    text.Append("/");
    text.Append(GetText(0x23));
    y = DAT_0056aeac * 387.0f;
    x = DAT_0056aea8 * 512.0f - t->GetWidth(text.c_str(), 0) * 0.5f;
    int sel = dialogChoice;
    if (sel == 0) {
        color.value = DAT_00508c0c;
    }
    t->color.value = color.value;
    t->Print(DAT_0056b0ac, x, y, GetText(0x22), 0, 1.0f, 1.0f);
    color.value = DAT_00508c04;
    t->color.value = color.value;
    x += t->GetWidth(GetText(0x22), 0);
    t->Print(DAT_0056b0ac, x, y, "/", 0, 1.0f, 1.0f);
    x += t->GetWidth("/", 0);
    if (sel == 1) {
        color.value = DAT_00508c0c;
    }
    t->color.value = color.value;
    t->Print(DAT_0056b0ac, x, y, GetText(0x23), 0, 1.0f, 1.0f);
    t->SetColorObj(Color(DAT_00508c04));
    if (pressed) return dialogChoice;
    return -1;
}

// FUNCTION: RALLYTROPHY 0x437770
// Second modal confirmation (answers drawn as `a/b` under a title). Returns the answer, or -1 while the dialog
// stays open.
// Colour store goes through the inline SetColorObj(Color(...)) setter.
// History: analysis/history/unk_4303e0.md
int Game::FUN_00437770(int unused)
{
    int pressed = 0;
    Color color;
    if (DAT_0057ba4d && dialogChoice == 1) {
        dialogChoice = 0;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DAT_0056b0c0->SetPosition((Vec2*)&G16_WarpPoint(DAT_0056aeac * 400.0f, DAT_0056aea8 * 496.0f));
        DAT_0056b0bc->ClearKeys();
    }
    if (DAT_0057ba4f && dialogChoice == 0) {
        dialogChoice = 1;
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DAT_0056b0c0->SetPosition((Vec2*)&G16_WarpPoint(DAT_0056aeac * 400.0f, DAT_0056aea8 * 528.0f));
        DAT_0056b0bc->ClearKeys();
    }
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    if (yesRect->Contains(*DAT_0056b0c0->GetPosition())) {
        dialogChoice = 0;
    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
    } else if (noRect->Contains(*DAT_0056b0c0->GetPosition())) {
        dialogChoice = 1;
    }
    if (DAT_0057ba35 || DAT_0057ba20) {
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
        DAT_0056b0bc->ClearKeys();
        soundSelect.Play();
        pressed = 1;
    }
    if (DAT_0057ba43) {
        dialogChoice = 1;
        soundSelect.Play();
        pressed = 1;
        DAT_0056b0bc->ClearKeys();
    }
    DrawConfirmBackground();
    WrappedGlyphFont* t = smallText;
    float y = DAT_0056aeac * 350.0f;
    color.value = DAT_00508c04;
    float x = DAT_0056aea8 * 512.0f;
    t->color.value = color.value;
    x -= t->GetWidth(GetText(0x19d), 0) * 0.5f;
    t->Print(DAT_0056b0ac, x, y, GetText(0x19d), 0, 1.0f, 1.0f);
    G16_String text(GetText(0x22));
    text.Append("/");
    text.Append(GetText(0x23));
    y = DAT_0056aeac * 387.0f;
    x = DAT_0056aea8 * 512.0f - t->GetWidth(text.c_str(), 0) * 0.5f;
    int sel = dialogChoice;
    if (sel == 0) {
        color.value = DAT_00508c0c;
    }
    t->color.value = color.value;
    t->Print(DAT_0056b0ac, x, y, GetText(0x22), 0, 1.0f, 1.0f);
    color.value = DAT_00508c04;
    t->color.value = color.value;
    x += t->GetWidth(GetText(0x22), 0);
    t->Print(DAT_0056b0ac, x, y, "/", 0, 1.0f, 1.0f);
    x += t->GetWidth("/", 0);
    if (sel == 1) {
        color.value = DAT_00508c0c;
    }
    t->color.value = color.value;
    t->Print(DAT_0056b0ac, x, y, GetText(0x23), 0, 1.0f, 1.0f);
    t->SetColorObj(Color(DAT_00508c04));
    if (pressed) return dialogChoice;
    return -1;
}

// ---- Group G17 (draft GH, continued) ----
// FUNCTION: RALLYTROPHY 0x437cc0
// Draws a size x 32 slice (u 0.2-0.3 of the full height) of the sprite at 0x1390dc at (x, y): one step of a bar.
// History: VC6 emits `fld x; fadd size` for `size + x` in any operand order; computing the right edge as
// `right = size; right += x` gives the original `fld size; fadd x`.
void Game::FUN_00437cc0(float x, float y, float size)
{
    Vec2 uvs[4], positions[4];
    Color color;
    float h = DAT_0056aeac * 32.0f;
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
    DAT_0056b0ac->vf35(sprite1390dc);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x437e20
void Game::FUN_00437e20(float x, float y, float size, float step, int count)
{
    float cy = y;
    for (int i = 0; i < count; ++i) {
        FUN_00437cc0(x, cy, size);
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
void Game::CreateTextRenderers()
{
    if (!bigText) {
        bigText = new WrappedGlyphFont(DAT_0056b0ac, "data/global/fonts/CounterFont", DAT_0056aea8, DAT_0056aeac);
        rankText = new WrappedGlyphFont(DAT_0056b0ac, "data/global/fonts/mpFont16", DAT_0056aea8, DAT_0056aeac);
        text1390c0 = new WrappedGlyphFont(DAT_0056b0ac, "data/global/fonts/mpfont20", DAT_0056aea8, DAT_0056aeac);
        smallText = new WrappedGlyphFont(DAT_0056b0ac, "data/global/fonts/mpFont32", DAT_0056aea8, DAT_0056aeac);
        text = new WrappedGlyphFont(DAT_0056b0ac, "data/global/fonts/mpfont32ariel", DAT_0056aea8, DAT_0056aeac);
    }
}

// FUNCTION: RALLYTROPHY 0x435de0
void Game::DrawLineBox(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    positions[0].x = positions[3].x = DAT_0056aea8 * x;
    positions[0].y = positions[1].y = DAT_0056aeac * y;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[1].x = positions[2].x = (x + 512.0f) * DAT_0056aea8;
    positions[2].y = positions[3].y = (y + 512.0f) * DAT_0056aeac;
    DAT_0056b0ac->vf35(sprite1390ec);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x435f50
void Game::DrawLineLoadSave(float x, float y)
{
    Vec2 uvs[4], positions[4];
    Color color;
    positions[0].x = positions[3].x = DAT_0056aea8 * x;
    positions[0].y = positions[1].y = DAT_0056aeac * y;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[1].x = positions[2].x = (x + 512.0f) * DAT_0056aea8;
    positions[2].y = positions[3].y = (y + 128.0f) * DAT_0056aeac;
    DAT_0056b0ac->vf35(sprite1390f0);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4360c0
// Draws one cell of the flags atlas (sprite 0x1390f8: 4 columns x 16 rows) at (x, y), size (w, h) scaled to the screen.
// History: the frame was 8 bytes too small until the colour was initialised before the column/row temps (so they
// no longer share its slot); the x stores of vertices 1/2 are written 2-then-1 to match the original store order.
void Game::FUN_004360c0(float x, float y, float w, float h, int flag)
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
    positions[2].x = positions[1].x = DAT_0056aea8 * w + x;
    positions[2].y = positions[3].y = DAT_0056aeac * h + y;
    DAT_0056b0ac->vf35(flags);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}

extern DWORD DAT_00508bfc;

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
    if (DAT_0056b0ac->BeginScene()) {
        DAT_0056b0ac->vf38(0);
        RenderVideo();
        DrawVideo(1);
        t->SetColorObj(Color(DAT_00508bfc));
        t->scaleX = DAT_0056aea8 * 2.0f;
        t->scaleY = DAT_0056aeac * 2.0f;
        t->Print(DAT_0056b0ac, G17_titleX * DAT_0056aea8, G17_titleY * DAT_0056aeac, GetText(0x31), 0, 1.0f,
                 1.0f);
        t->SetScale(DAT_0056aea8, DAT_0056aeac);
        do {
            int current = (i == selection);
            Color col;
            HudPoint one;
            one.x = 1.0f;
            one.y = 1.0f;
            col.value = current ? DAT_00508c0c : DAT_00508c04;
            t->color.value = col.value;
            t->Print(DAT_0056b0ac, labels[i].x, labels[i].y, labels[i].text.c_str(), 0, one.x, one.y);
            i++;
        } while (i < 7);
        DrawMenuFrame(1, 6, 1, 1, 0, -1.0f);
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*DAT_0056b0c0->GetPosition());
        DAT_0056b0ac->EndScene();
        if (noPresent != 1) {
            DAT_0056b0ac->Present();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x436ed0
// Draws the dialog background: the sureBox sprite stretched over (256, 320)-(768, 448) of the 1024x768 layout.
void Game::DrawConfirmBackground()
{
    Vec2 uvs[4], positions[4];
    Color color;
    positions[0].x = positions[3].x = DAT_0056aea8 * 256.0f;
    positions[0].y = positions[1].y = DAT_0056aeac * 320.0f;
    uvs[0].x = uvs[3].x = 0.0f;
    uvs[0].y = uvs[1].y = 0.0f;
    uvs[1].x = uvs[2].x = 1.0f;
    uvs[2].y = uvs[3].y = 1.0f;
    color.value = 0xffffffff;
    positions[1].x = positions[2].x = DAT_0056aea8 * 768.0f;
    positions[2].y = positions[3].y = DAT_0056aeac * 448.0f;
    DAT_0056b0ac->vf35(sureBox);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)positions, (Vec2*)uvs, color, 1.0f, 1.0f);
}
