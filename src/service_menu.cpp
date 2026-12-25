// ServiceMenu (0x445e80-0x44b92f): the rally service-area screen. Map: analysis/range-445e80.md; class in
// include/service_menu.h.
// Formerly src/unk_445e80.cpp.
// Work groups: SM-A (ctor, dtors, Release, UnloadTextures, module end: prefix SMA_), and the other eight groups.
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "service_menu.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "slot_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "hud_prims.h"
#include "game.h"
#include "config_type.h"


// File-local view of the Game singleton: the slot screen embedded at +0x2008 (Game::slots in game.h).
// 2026-12-15: the view is gone; MenuGame::GetSlotMenu() (include/unk_450ee0.h) returns it.
// 2026-12-16 (iteration 248): MenuGame is Game: `m_game->slots` (was `m_game->GetSlotMenu()`).
// ---- Data of the unit, in the order of the original (0x4f9ca8..0x4fa010) ----
// 2026-12-24 (iteration 348): the definitions stood at their first users, in another order. Previous lines: commit 136fa465.
// 2026-12-24 (iteration 343): in the order of the original, and not const: they lie in .data. The G_ tables were `static const` in the function
// that reads them. Previous lines: commit 2be866bc.
int g_rallyTabTextIds[6] = {120, 121, 122, 124, 23, 30};             // tab text ids {120, 121, 122, 124, 23, 30} [0x4f9ca8]
// 2026-12-24 (iteration 348): these two have a zero behind the five values that is no padding (an int array starts at any multiple of 4): six elements.
int G_names[6] = { 126, 127, 128, 129, 130 };  // 0x4f9cc0
int G_icon[6] = { 0, 2, 6, 5, 7 };  // 0x4f9cd8
int SMH_PartText[7] = {131, 127, 132, 133, 134, 128, 130};  // 0x4f9cf0
int SMH_PartSprite[7] = {1, 2, 3, 4, 5, 6, 7};  // 0x4f9d0c
int G_values[5] = { 135, 136, 137, 138, 139 };  // 0x4f9d28
int G_left[5] = { 0, 140, 142, 144, 146 };  // 0x4f9d3c
int G_right[5] = { 0, 141, 143, 145, 147 };  // 0x4f9d50
ConfigKey g_rallyInfoKeys[66] = {   // 0x4f9d68: info.ini keys
    { "NumberOfStages", CONFIG_INT },
    { "NumberOfNoviceStages", CONFIG_INT },
    { "NumberOfIntermediateStages", CONFIG_INT },
    { "NumberOfExpertStages", CONFIG_INT },
    { "NumberOfArcadeStages", CONFIG_INT },
    { "FirstArcadeStage", CONFIG_INT },
    { "Stage1Length", CONFIG_FLOAT },
    { "Stage1Time", CONFIG_INT },
    { "Stage1Surface1Type", CONFIG_INT },
    { "Stage1Surface1Amount", CONFIG_INT },
    { "Stage1Surface2Type", CONFIG_INT },
    { "Stage1Surface2Amount", CONFIG_INT },
    { "Stage2Length", CONFIG_FLOAT },
    { "Stage2Time", CONFIG_INT },
    { "Stage2Surface1Type", CONFIG_INT },
    { "Stage2Surface1Amount", CONFIG_INT },
    { "Stage2Surface2Type", CONFIG_INT },
    { "Stage2Surface2Amount", CONFIG_INT },
    { "Stage3Length", CONFIG_FLOAT },
    { "Stage3Time", CONFIG_INT },
    { "Stage3Surface1Type", CONFIG_INT },
    { "Stage3Surface1Amount", CONFIG_INT },
    { "Stage3Surface2Type", CONFIG_INT },
    { "Stage3Surface2Amount", CONFIG_INT },
    { "Stage4Length", CONFIG_FLOAT },
    { "Stage4Time", CONFIG_INT },
    { "Stage4Surface1Type", CONFIG_INT },
    { "Stage4Surface1Amount", CONFIG_INT },
    { "Stage4Surface2Type", CONFIG_INT },
    { "Stage4Surface2Amount", CONFIG_INT },
    { "Stage5Length", CONFIG_FLOAT },
    { "Stage5Time", CONFIG_INT },
    { "Stage5Surface1Type", CONFIG_INT },
    { "Stage5Surface1Amount", CONFIG_INT },
    { "Stage5Surface2Type", CONFIG_INT },
    { "Stage5Surface2Amount", CONFIG_INT },
    { "Stage6Length", CONFIG_FLOAT },
    { "Stage6Time", CONFIG_INT },
    { "Stage6Surface1Type", CONFIG_INT },
    { "Stage6Surface1Amount", CONFIG_INT },
    { "Stage6Surface2Type", CONFIG_INT },
    { "Stage6Surface2Amount", CONFIG_INT },
    { "Stage7Length", CONFIG_FLOAT },
    { "Stage7Time", CONFIG_INT },
    { "Stage7Surface1Type", CONFIG_INT },
    { "Stage7Surface1Amount", CONFIG_INT },
    { "Stage7Surface2Type", CONFIG_INT },
    { "Stage7Surface2Amount", CONFIG_INT },
    { "Stage8Length", CONFIG_FLOAT },
    { "Stage8Time", CONFIG_INT },
    { "Stage8Surface1Type", CONFIG_INT },
    { "Stage8Surface1Amount", CONFIG_INT },
    { "Stage8Surface2Type", CONFIG_INT },
    { "Stage8Surface2Amount", CONFIG_INT },
    { "Stage9Length", CONFIG_FLOAT },
    { "Stage9Time", CONFIG_INT },
    { "Stage9Surface1Type", CONFIG_INT },
    { "Stage9Surface1Amount", CONFIG_INT },
    { "Stage9Surface2Type", CONFIG_INT },
    { "Stage9Surface2Amount", CONFIG_INT },
    { "Stage10Length", CONFIG_FLOAT },
    { "Stage10Time", CONFIG_INT },
    { "Stage10Surface1Type", CONFIG_INT },
    { "Stage10Surface1Amount", CONFIG_INT },
    { "Stage10Surface2Type", CONFIG_INT },
    { "Stage10Surface2Amount", CONFIG_INT },
};
static char s_digits[] = "0123456789";  // 0x4f9f78: one array for both uses (was two literals)
static float g_serviceTitleX = 54.0f; // 0x4f9f84 (writable .data in the original, not .rdata)
static float g_serviceTitleY = 142.0f; // 0x4f9f88
static float SMI_UNREAD = 970.0f; // 0x4f9f8c: nothing in the image reads it (2026-12-24, iteration 348)
static float g_rallyNameY = 630.0f; // 0x4f9f90
// Layout values of the 1024x768 design space. The original keeps these in .data (0x4f9f94..0x4f9fa8), so they are
// plain (non-const) globals here too.
static float g_tabX = 52.0f;      // 0x4f9f94: tab column x
static float g_repairRowX = 339.0f;     // 0x4f9f98: repair row x
static float g_tuneCellX = 598.0f;    // 0x4f9f9c: tune cell x
static float g_tuneCellY = 552.0f;    // 0x4f9fa0: tune cell y
static float g_serviceRowStep = 42.0f;     // 0x4f9fa4: row pitch
static float g_serviceFirstRowY = 262.0f;      // 0x4f9fa8: first tab row

// ---- Group SM-A ----
// The repairtimes.ini key table (12 integer keys).
ConfigKey SMA_Keys[12] = {
    { "TuneTime_Tyres", CONFIG_INT },
    { "TuneTime_Gearbox", CONFIG_INT },
    { "TuneTime_Suspension", CONFIG_INT },
    { "TuneTime_BrakeBalance", CONFIG_INT },
    { "TuneTime_Steering", CONFIG_INT },
    { "RepairTime_Body", CONFIG_INT },
    { "RepairTime_Gearbox", CONFIG_INT },
    { "RepairTime_Engine", CONFIG_INT },
    { "RepairTime_Driveshaft", CONFIG_INT },
    { "RepairTime_Brakes", CONFIG_INT },
    { "RepairTime_Suspension", CONFIG_INT },
    { "RepairTime_Steering", CONFIG_INT },
};

// The inline Sprite set-up of the constructor (the same field writes as the ping-indicator sprite). The two colour
// quads go through float pointers (the original's address arithmetic).
#define SMA_C(s) \
    { \
        float* c = (s).emissive; \
        c[0] = 1.0f; \
        c[1] = 1.0f; \
        c[2] = 1.0f; \
        c[3] = 1.0f; \
    }
#define SMA_D(s) \
    { \
        float* d = (s).diffuse; \
        d[0] = 1.0f; \
        d[1] = 1.0f; \
        d[2] = 1.0f; \
        d[3] = 1.0f; \
    }
// The loops write the two int fields first.
#define SMA_LOOP_SPRITE(s, last) \
    (s).flags = (last); \
    (s).materialSources = 15; \
    SMA_C(s) \
    SMA_D(s) \
    (s).srcBlend = 5; \
    (s).destBlend = 6; \
    (s).alphaOp = 2; \
    (s).colorOp = 2;


// ---- from group draft V2 ----

// ---- from group draft V3 ----


// 2026-12-24 (iteration 343): C_Str was the std::string. Previous lines: commit 8124cf5a.


// ---- from group draft V4 ----
#include "hud_pair.h"
#include "game_options.h"
#include "game_state.h"
#include "mouse_cursor.h"
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct SMD_Point {
    SMD_Point() {}
    SMD_Point(const SMD_Point& other); // 0x424300
    ~SMD_Point() {}
    float x, y;
};
#endif
// The HUD rectangle as BuildRects calls it: constructor 0x4390a0 out of line.
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class SMD_Rect {
public:
    SMD_Rect(SMD_Point topLeft, HudPoint bottomRight); // 0x4390a0
    int f[5];
};
#endif



// ---- from group draft V5 ----
#ifdef RT_LAYOUT_CHECKS
typedef char SME_SizeCheck[sizeof(ServiceMenu) == 0x11a0 ? 1 : -1];
#endif

// ---- Group SM-E: Frame ----
// The mouse-warp temporary: inline constructor and empty destructor (see C_WarpPoint in slot_menu.cpp).
// 2026-12-24 (iteration 348): SME_WarpPoint was the Vec2 (its constructor and empty destructor). Previous lines: commit 136fa465.
// The game object's confirmation dialog (0x4368a0).
// Layout constants of the 1024x768 design space (the original does not fold the sum).
// SME_ROWY (552.0f) and SME_COLX (598.0f) are the .data globals SMD_TUNEY / SMD_TUNEX (0x4f9fa0 / 0x4f9f9c): one definition serves both (iteration 188).
// SME_ROWPAD (16.0f) and SME_COLW (400.0f, 0x4e15c4) are pooled float literals in the original: written as the literals (iteration 188).
// 2026-12-15 (iteration 204): SME_Game is gone: Game::ConfirmExit (include/unk_4303e0.h); the old text follows.
// class SME_Game : public MenuGame {
// public:
//     int ConfirmExit(MenuScreen* screen);
// };


// ---- from group draft V6 ----

// 2026-12-24 (iteration 340): the std::string stand-in SMF_Str is gone. Previous lines: commit 1742f9c1.


// ---- from group draft V7 ----

// ---- from group draft V8 ----
// 2026-12-15 (iteration 235): was `#define SMH_FONT2(game) (*(TextRenderer**)((BYTE*)(game) + 0x1390bc))` (MenuGame::rankText).


// ---- from group draft V9 ----
// 2026-12-15 (iteration 204): SMI_Name is gone: DAT_00501338 is unk_43d770.h's char[6][30]; the old text follows.
// struct SMI_Name {
//     char text[30];
// };
// extern SMI_Name DAT_00501338[];        // player-name table (stride 30)

// FUNCTION: RALLYTROPHY 0x445e80
// Colour quads are written through float pointers (SMA_C/SMA_D); the sprite order damageIcons ... load is required.
// History: analysis/history/service_menu.md
ServiceMenu::ServiceMenu()
{
    m_selected = 0;
    mode = 0;
    totalTime = 60;
    stageRow = 0;
    tuneRow = 0;
    timeLeft = 60;
    repairRow = 0;
    SMA_C(damageIcons)
    SMA_D(damageIcons)
    damageIcons.flags = 2;
    damageIcons.materialSources = 15;
    damageIcons.srcBlend = 5;
    damageIcons.destBlend = 6;
    damageIcons.alphaOp = 2;
    damageIcons.colorOp = 2;
    damageBar.flags = 2;
    SMA_C(damageBar)
    SMA_D(damageBar)
    damageBar.materialSources = 15;
    damageBar.srcBlend = 5;
    damageBar.destBlend = 6;
    damageBar.alphaOp = 2;
    damageBar.colorOp = 2;
    tuneSelectors.flags = 2;
    tuneSelectors.materialSources = 15;
    SMA_C(tuneSelectors)
    SMA_D(tuneSelectors)
    tuneSelectors.srcBlend = 5;
    tuneSelectors.destBlend = 6;
    tuneSelectors.alphaOp = 2;
    tuneSelectors.colorOp = 2;
    SMA_C(repairSprite)
    SMA_D(repairSprite)
    repairSprite.flags = 2;
    repairSprite.srcBlend = 5;
    repairSprite.materialSources = 15;
    repairSprite.destBlend = 6;
    repairSprite.alphaOp = 2;
    repairSprite.colorOp = 2;
    SMA_C(tuneSprite)
    tuneSprite.materialSources = 15;
    tuneSprite.flags = 2;
    tuneSprite.srcBlend = 5;
    tuneSprite.destBlend = 6;
    tuneSprite.alphaOp = 2;
    tuneSprite.colorOp = 2;
    SMA_D(tuneSprite)
    SMA_C(infoMap)
    infoMap.materialSources = 15;
    SMA_D(infoMap)
    infoMap.flags = 14;
    infoMap.srcBlend = 5;
    infoMap.destBlend = 6;
    infoMap.alphaOp = 2;
    infoMap.colorOp = 2;
    startRace.materialSources = 15;
    SMA_C(startRace)
    SMA_D(startRace)
    startRace.flags = 2;
    startRace.srcBlend = 5;
    loadSprite.materialSources = 15;
    startRace.destBlend = 6;
    startRace.alphaOp = 2;
    SMA_C(loadSprite)
    startRace.colorOp = 2;
    loadSprite.flags = 2;
    SMA_D(loadSprite)
    loadSprite.srcBlend = 5;
    loadSprite.destBlend = 6;
    loadSprite.alphaOp = 2;
    loadSprite.colorOp = 2;
    for (int i = 0; i < 8; i++) {
        SMA_LOOP_SPRITE(partSprites[i], 2)
    }
    for (int j = 0; j < 3; j++) {
        SMA_LOOP_SPRITE(stageSprites[j], 14)
    }
    Config config;
    config.Define(SMA_Keys, 12);
    config.Load("data/menu/repairtimes.ini", true, false, 0);
    tuneTime[0] = config.GetInt("TuneTime_Tyres");
    tuneTime[1] = config.GetInt("TuneTime_Gearbox");
    tuneTime[2] = config.GetInt("TuneTime_Suspension");
    tuneTime[3] = config.GetInt("TuneTime_BrakeBalance");
    tuneTime[4] = config.GetInt("TuneTime_Steering");
    repairTime[0] = config.GetInt("RepairTime_Body");
    repairTime[1] = config.GetInt("RepairTime_Gearbox");
    repairTime[2] = config.GetInt("RepairTime_Engine");
    repairTime[3] = config.GetInt("RepairTime_Driveshaft");
    repairTime[4] = config.GetInt("RepairTime_Brakes");
    repairTime[5] = config.GetInt("RepairTime_Suspension");
    repairTime[6] = config.GetInt("RepairTime_Steering");
}

// FUNCTION: RALLYTROPHY 0x4464d0
// SYMBOL: ??_GServiceMenu@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x4464f0
ServiceMenu::~ServiceMenu()
{
}

// FUNCTION: RALLYTROPHY 0x4466b0
void ServiceMenu::Setup(Game* game)
{
    if (m_state) {
        return;
    }
    m_game = game;
    m_state = 1;
    char number[32];
    itoa(rally + 1, number, 10);
    std::string base = "data/tracks/track";
    base += number;
    std::string path = base;
    path += "/textures/infomap.tga";
    infoMap.texture = new Texture(path.c_str(), 0x841, 1);
    infoMap.texture->Upload(g_renderDevice);
    for (int i = 0; i < stageCount; i++) {
        path = base;
        path += "/textures/RTMStage";
        itoa(stage + i + 1, number, 10);
        path += number;
        path += ".tga";
        stageSprites[i].texture = new Texture(path.c_str(), 0x841, 1);
        stageSprites[i].texture->Upload(g_renderDevice);
    }
}

// FUNCTION: RALLYTROPHY 0x446a90
void ServiceMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
        delete infoMap.texture;
        infoMap.texture = 0;
        for (int i = 0; i < stageCount; i++) {
            delete stageSprites[i].texture;
            stageSprites[i].texture = 0;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x446b00
void ServiceMenu::LoadTextures(Game* game)
{
    overlay = new LoadingScreen(g_renderDevice, "data/menu/ImageRepair.tga", 1, 1); // 2026-12-16 (iteration 246): was OverlayImage
    damageIcons.texture = new Texture("data/menu/damageicons.tga", 0x841, 1);
    damageIcons.texture->Upload(g_renderDevice);
    damageBar.texture = new Texture("data/menu/damagebar.tga", 0x841, 1);
    damageBar.texture->Upload(g_renderDevice);
    tuneSelectors.texture = new Texture("data/menu/tuneselectors.tga", 0x841, 1);
    tuneSelectors.texture->Upload(g_renderDevice);
    partSprites[0].texture = new Texture("data/menu/tyres.tga", 0x841, 1);
    partSprites[0].texture->Upload(g_renderDevice);
    partSprites[1].texture = new Texture("data/menu/body.tga", 0x841, 1);
    partSprites[1].texture->Upload(g_renderDevice);
    partSprites[2].texture = new Texture("data/menu/gearbox.tga", 0x841, 1);
    partSprites[2].texture->Upload(g_renderDevice);
    partSprites[3].texture = new Texture("data/menu/engine.tga", 0x841, 1);
    partSprites[3].texture->Upload(g_renderDevice);
    partSprites[4].texture = new Texture("data/menu/driveshaft.tga", 0x841, 1);
    partSprites[4].texture->Upload(g_renderDevice);
    partSprites[5].texture = new Texture("data/menu/brakes.tga", 0x841, 1);
    partSprites[5].texture->Upload(g_renderDevice);
    partSprites[6].texture = new Texture("data/menu/suspension.tga", 0x841, 1);
    partSprites[6].texture->Upload(g_renderDevice);
    partSprites[7].texture = new Texture("data/menu/steering.tga", 0x841, 1);
    partSprites[7].texture->Upload(g_renderDevice);
    repairSprite.texture = new Texture("data/menu/repair.tga", 0x841, 1);
    repairSprite.texture->Upload(g_renderDevice);
    tuneSprite.texture = new Texture("data/menu/tune.tga", 0x841, 1);
    tuneSprite.texture->Upload(g_renderDevice);
    startRace.texture = new Texture("data/menu/startrace.tga", 0x841, 1);
    startRace.texture->Upload(g_renderDevice);
    loadSprite.texture = new Texture("data/menu/load.tga", 0x841, 1);
    loadSprite.texture->Upload(g_renderDevice);
}

// FUNCTION: RALLYTROPHY 0x446fc0
void ServiceMenu::UnloadTextures()
{
    delete overlay;
    delete damageIcons.texture;
    delete damageBar.texture;
    delete tuneSelectors.texture;
    delete repairSprite.texture;
    delete tuneSprite.texture;
    delete startRace.texture;
    delete loadSprite.texture;
    damageIcons.texture = 0;
    damageBar.texture = 0;
    tuneSelectors.texture = 0;
    repairSprite.texture = 0;
    tuneSprite.texture = 0;
    startRace.texture = 0;
    loadSprite.texture = 0;
    for (int i = 0; i < 8; i++) {
        delete partSprites[i].texture;
        partSprites[i].texture = 0;
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// Float to int with the x87 default rounding (inline assembler, as in the original).
// 2026-12-15 (iteration 204): FloatToInt is the one in unk_479170.h (included through unk_45e480.h); the old text follows.
// inline int FloatToInt(float f)
// {
//     int i;
//     __asm {
//         fld f
//         fistp i
//     }
//     return i;
// }

// FUNCTION: RALLYTROPHY 0x4470a0
// 2026-12-23 (iteration 321): EXACT (25 -> 0). Previous lines: commit 2339871e. (a) The 0-based stage index `k` and the text id
// `rallyNo * 10 + k + 0xbf`, as in the exact TrackSelectMenu::Setup sibling (src/unk_441370.cpp, 0x4418d0); the number is k + 1 everywhere. This puts
// stageNo + 1 (eax) before the hoisted rally term in the preheader. (b) Without the named fraction `fr` the reloads of the rally term and
// of the running number come in the original's order on the back edge, so the second one merges with the preheader's.
// original: FUN_004470a0 (thiscall, ret 0xc; info.ini loader: per-stage strings)
// History: analysis/history/service_menu.md
void ServiceMenu::Init(int rallyNo, int stageNo, int count)
{
    stageCount = count;
    rallyNo--;
    stageNo--;
    rally = rallyNo;
    stage = stageNo;
    Config config;
    config.Define(g_rallyInfoKeys, 0x42);
    char b1[0x20];
    char b2[0x20];
    char b3[0x20];
    _itoa(rallyNo + 1, b1, 10);
    std::string path("data/tracks/track");
    path += b1;
    std::string full(path);
    full += "/data/info.ini";
    config.Load(full.c_str(), true, false, 0);
    rallyName = GetText(0xb5 + rallyNo);
    config.GetInt("NumberOfStages");
    config.GetInt("NumberOfExpertStages");
    config.GetInt("NumberOfArcadeStages");
    int firstArcade = config.GetInt("FirstArcadeStage") - 1;
    for (int i = 0; i < count; i++) {
        int k = stageNo + i;
        stageNames[i] = GetText(rallyNo * 10 + k + 0xbf);
        std::string section("Stage");
        if (IsArcadeMode()) {
            _itoa(k + 1 - firstArcade, b1, 10);
            _itoa(k + 1 - firstArcade, b2, 10);
        } else {
            _itoa(k + 1, b1, 10);
            _itoa(k + 1, b2, 10);
        }
        _itoa(k + 1, b3, 10);
        section += b3;
        std::string key;
        stageCaptions[i] = GetText(0x1b);
        stageCaptions[i] += ' ';
        stageCaptions[i] += b2;
        key = section + "Length";
        float len = config.GetFloat(key.c_str());
        if (!rallyNo && k == 5)
            len = 4.8f;
        if (UseImperialUnits())
            len *= 0.6213712f;
                int whole = FloatToInt((float)floor(len));
        int tenth = FloatToInt((float)((len - floor(len)) * 10.0));
        char text[5] = "0.0 ";
        text[0] = s_digits[whole];
        text[2] = s_digits[tenth];
        stageLengths[i] = text;
        if (UseImperialUnits())
            stageLengths[i] += GetText(0xf);
        else
            stageLengths[i] += GetText(0xe);
        key = section + "Time";
        int t = config.GetInt(key.c_str());
        _itoa(t / 100, b1, 10);
        stageTimes[i] = b1;
        stageTimes[i] += ':';
        int a = (t / 10) % 10;
        int b = t & 1;
        stageTimes[i] += (char)('0' + a);
        stageTimes[i] += (char)('0' + b);
        key = section + "Surface1Type";
        int type = config.GetInt(key.c_str());
        key = section + "Surface1Amount";
        int amount1 = config.GetInt(key.c_str());
        // fakematch: 2026-12-24 (iteration 343): _Eos stays a call in this assignment (share 45, it needs 46): the three unbraced statements and
        // `!rallyNo` above keep the function 10 nodes smaller than the braced form with `rallyNo == 0`.
        // 2026-12-24 (iteration 344): with IsArcadeMode and UseImperialUnits (include/game_state.h) again exact; any one pair of braces is still too much.
        stageSurfaces[i] = "";
        if (amount1 > 0) {
            _itoa(amount1, b2, 10);
            stageSurfaces[i] = b2;
            stageSurfaces[i] += "% ";
            stageSurfaces[i] += GetText(type + 0xf1);
            stageSurfaces[i] += "\n";
        }
        key = section + "Surface2Type";
        type = config.GetInt(key.c_str());
        key = section + "Surface2Amount";
        int amount2 = config.GetInt(key.c_str());
        if (amount2 > 0) {
            _itoa(amount2, b2, 10);
            stageSurfaces[i] += b2;
            stageSurfaces[i] += "% ";
            stageSurfaces[i] += GetText(type + 0xf1);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x447ba0
int ServiceMenu::CanTune(int i)
{
    int r = 0;
    if (tune[i] != tuneOrig[i] || timeLeft >= tuneTime[i]) {
        r = 1;
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x447bd0
int ServiceMenu::CanRepair(int i)
{
    int ok = 0;
    if (repair[i] == 0) {
        if (damage[i] == 0.0f) {
            return 0;
        }
        if (timeLeft >= repairTime[i]) {
            ok = 1;
        }
    } else {
        ok = 1;
    }
    return ok;
}

// FUNCTION: RALLYTROPHY 0x447c20
void ServiceMenu::RecalcTimeLeft()
{
    timeLeft = totalTime;
    for (int i = 0; i < 7; i++) {
        if (repair[i]) {
            timeLeft -= repairTime[i];
        }
    }
    for (int j = 0; j < 5; j++) {
        if (tune[j] != tuneOrig[j]) {
            timeLeft -= tuneTime[j];
        }
    }
}

// Car damage fields the screen reads (Car+0x1c74c.., see drivetrain.h).
#define SMD_CARF(car, off) (*(float*)((BYTE*)(car) + (off)))

// FUNCTION: RALLYTROPHY 0x447c70
int ServiceMenu::Run(Game* game, int playerIndex, Car* car)
{
    player = playerIndex;
    Setup(game);
    mode = 0;
    tuneOrig[0] = car->setup[0];
    tuneOrig[1] = car->setup[1];
    tuneOrig[2] = car->setup[2];
    tuneOrig[3] = car->setup[3];
    tuneOrig[4] = car->setup[4];
    for (int i = 0; i < 5; i++) {
        tune[i] = tuneOrig[i];
    }
    for (int j = 0; j < 7; j++) {
        repair[j] = 0;
        damage[j] = 0;
    }
    damage[0] = SMD_CARF(car, 0x1c74c);
    damage[1] = SMD_CARF(car, 0x1c758);
    damage[2] = SMD_CARF(car, 0x1c750);
    damage[3] = SMD_CARF(car, 0x1c754);
    damage[4] = car->GetBrakeDamage();
    damage[5] = car->GetWheelDamage();
    damage[6] = car->GetSteeringDamage();
    for (int k = 0; k < 7; k++) {
        if (damage[k] < 0.01f) {
            damage[k] = 0.0f;
        } else if (damage[k] > 0.95f) {
            damage[k] = 0.95f;
        }
    }
    timeLeft = totalTime;
    m_selected = 0;
    int r = Frame();
    if (r != -1) {
        car->LoadTyreDynamics(tune[0]);
        car->SetGearingPreset(tune[1]);
        car->SetSuspensionPreset(tune[2]);
        car->SetBalancePreset(tune[3]);
        car->SetSteeringPreset(tune[4]);
        if (repair[0]) {
            car->RepairBody();
        }
        if (repair[1]) {
            car->RepairGearbox();
        }
        if (repair[2]) {
            car->RepairEngine();
        }
        if (repair[3]) {
            car->RepairDriveshaft();
        }
        if (repair[4]) {
            car->ResetBrakeDamage();
        }
        if (repair[5]) {
            car->ResetWheelDamage();
        }
        if (repair[6]) {
            car->ResetSteeringDamage();
        }
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x447e50
// original: FUN_00447e50. The mouse warps build an inline-constructed temporary (SME_WarpPoint). The first arcade-tab
// test reads DAT_00501454 directly while the later ones use the hoisted local copy (a local there lets the compiler
// thread the hidden-tab jump, the original does not).
int ServiceMenu::Frame()
{
    int done = 0;
    Vec2 mouse;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int picked = 0;
    g_keyboardInput->ClearKeys();
    BuildRects();
    int first = 1;
    int wait = 0;
    while (PumpMessages(wait) && !done && !picked) {
        int hit;
        if (g_race.networkGame) {
            g_race.netRace->ServiceNetwork();
        }
        mouse = MouseState::cursor;
        m_game->Update();
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            hit = HitTest(mouse, 0, 5);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        int back = 0;
        int vert = 0;
        int horiz = 0;
        int activate = 0;
        if (mode == 0 || mode == 1) {
            hit = HitTest(mouse, 0, 5);
            if (hit != -1) {
                if (m_selected != hit) {
                    m_game->Play(0);
                }
                m_selected = hit;
                if (g_leftButtonPressed) {
                    g_leftButtonPressed = 0;
                    g_rightButtonPressed = 0;
                    activate = 1;
                }
                if (mode == 1) {
                    mode = 0;
                }
            }
        }
        if (mode == 1) {
            switch (m_selected) {
            case 0:
                hit = HitTest(mouse, 6, stageCount + 5);
                if (hit != -1) {
                    int row = hit - 6;
                    if (stageRow != row) {
                        m_game->Play(0);
                    }
                    stageRow = row;
                    if (g_leftButtonPressed) {
                        g_leftButtonPressed = 0;
                        g_rightButtonPressed = 0;
                        activate = 1;
                    }
                }
                break;
            case 1:
                hit = HitTest(mouse, 6, 10);
                if (hit != -1) {
                    int row = hit - 6;
                    if (tuneRow != row) {
                        m_game->Play(0);
                    }
                    tuneRow = row;
                    if (g_leftButtonPressed) {
                        g_leftButtonPressed = 0;
                        g_rightButtonPressed = 0;
                        activate = 1;
                    }
                }
                break;
            case 2:
                hit = HitTest(mouse, 6, 12);
                if (hit != -1) {
                    int row = hit - 6;
                    if (repairRow != row) {
                        m_game->Play(0);
                    }
                    repairRow = row;
                    if (g_leftButtonPressed) {
                        g_leftButtonPressed = 0;
                        g_rightButtonPressed = 0;
                        activate = 1;
                    }
                }
                break;
            }
        } else if (mode == 2) {
            if (m_selected == 1) {
                hit = HitTest(mouse, tuneRectFirst, tuneRectFirst + 4);
                if (hit != -1) {
                    tune[tuneRow] = hit - tuneRectFirst;
                    if (g_leftButtonPressed) {
                        g_leftButtonPressed = 0;
                        g_rightButtonPressed = 0;
                        activate = 1;
                    }
                }
            }
        }
        if (g_keyPressed[VK_ESCAPE]) {
            back = 1;
        }
        if (g_keyPressed[VK_RETURN]) {
            activate = 1;
        }
        if (g_keyPressed[VK_DOWN]) {
            vert = 1;
        }
        if (g_keyPressed[VK_UP]) {
            vert--;
        }
        if (g_keyPressed[VK_LEFT]) {
            horiz = -1;
        }
        if (g_keyPressed[VK_RIGHT]) {
            horiz++;
        }
        if (vert != 0) {
            m_game->Play(0);
        }
        if (back) {
            if (mode == 0 && m_game->ConfirmExit(this)) {
                done = 1;
            } else if (mode == 1) {
                int idx = m_selected;
                float cx = m_items[idx]->GetTopLeft().x +
                           (m_items[idx]->GetBottomRight().x - m_items[idx]->GetTopLeft().x) * 0.5f;
                float cy = m_items[idx]->GetTopLeft().y +
                           (m_items[idx]->GetBottomRight().y - m_items[idx]->GetTopLeft().y) * 0.5f;
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                g_mouseInput->SetPosition(&Vec2(cx * g_screenScale.x, cy * g_screenScale.y));
                mode = 0;
            } else if (mode == 2) {
                int idx = rowRectFirst;
                if (m_selected == 1) {
                    idx += tuneRow;
                } else if (m_selected == 2) {
                    idx += repairRow;
                }
                float cx = m_items[idx]->GetTopLeft().x +
                           (m_items[idx]->GetBottomRight().x - m_items[idx]->GetTopLeft().x) * 0.5f;
                float cy = m_items[idx]->GetTopLeft().y +
                           (m_items[idx]->GetBottomRight().y - m_items[idx]->GetTopLeft().y) * 0.5f;
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                g_mouseInput->SetPosition(&Vec2(cx * g_screenScale.x, cy * g_screenScale.y));
                mode = 1;
            }
        } else if (activate) {
            if (mode == 0) {
                switch (m_selected) {
                case 3:
                    m_game->slots.Run(m_game);
                    g_keyboardInput->ClearKeys();
                    continue;
                case 4:
                    m_game->Play(1);
                    picked = 1;
                    break;
                case 5:
                    if (m_game->ConfirmExit(this)) {
                        done = 1;
                    }
                    break;
                default: {
                    int idx = rowRectFirst;
                    mode = 1;
                    float cx = m_items[idx]->GetTopLeft().x +
                               (m_items[idx]->GetBottomRight().x - m_items[idx]->GetTopLeft().x) * 0.5f;
                    float cy = m_items[idx]->GetTopLeft().y +
                               (m_items[idx]->GetBottomRight().y - m_items[idx]->GetTopLeft().y) * 0.5f;
                    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                    g_mouseInput->SetPosition(&Vec2(cx * g_screenScale.x, cy * g_screenScale.y));
                    break;
                }
                }
            } else if (mode == 1) {
                switch (m_selected) {
                case 1:
                    if (CanTune(tuneRow)) {
                        mode = 2;
                        int idx = tune[tuneRow] + tuneRectFirst;
                        float cx = m_items[idx]->GetTopLeft().x +
                                   (m_items[idx]->GetBottomRight().x - m_items[idx]->GetTopLeft().x) * 0.5f;
                        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                        g_mouseInput->SetPosition(
                            &Vec2(cx * g_screenScale.x, (g_tuneCellY + 16.0f) * g_screenScale.y));
                    } else {
                        m_game->Play(3);
                    }
                    break;
                case 2:
                    if (CanRepair(repairRow)) {
                        repair[repairRow] ^= 1;
                    } else {
                        m_game->Play(3);
                    }
                    break;
                }
            } else if (mode == 2) {
                mode = 1;
                if (m_selected == 1) {
                    int idx = rowRectFirst + tuneRow;
                    float cx = m_items[idx]->GetTopLeft().x +
                               (m_items[idx]->GetBottomRight().x - m_items[idx]->GetTopLeft().x) * 0.5f;
                    float cy = m_items[idx]->GetTopLeft().y +
                               (m_items[idx]->GetBottomRight().y - m_items[idx]->GetTopLeft().y) * 0.5f;
                    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                    g_mouseInput->SetPosition(&Vec2(cx * g_screenScale.x, cy * g_screenScale.y));
                }
            }
        } else if (vert) {
            if (mode == 0) {
                m_game->Play(0);
                int hidden;
                int career = g_race.gameMode;
                int net = g_race.networkGame;
                for (;;) {
                    hidden = 0;
                    m_selected += vert;
                    if (m_selected < 0) {
                        m_selected = 5;
                    } else if (m_selected > 5) {
                        m_selected = 0;
                    }
                    if (g_race.arcadeMode && !g_race.networkGame && (m_selected == 1 || m_selected == 2)) {
                        hidden = 1;
                    } else {
                        if (!career && !net) {
                            break;
                        }
                        if (m_selected == 3 ||
                            ((career == 3 || career == 2) && m_selected == 2)) {
                            hidden = 1;
                        }
                    }
                    if (net && m_selected == 2 && !g_race.damageEnabled) {
                        continue;
                    }
                    if (!hidden) {
                        break;
                    }
                }
                float cx = m_items[m_selected]->GetTopLeft().x +
                           (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f;
                float cy = m_items[m_selected]->GetTopLeft().y +
                           (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f;
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                g_mouseInput->SetPosition(&Vec2(cx * sx, cy * sy));
            } else if (mode == 1) {
                switch (m_selected) {
                case 0: {
                    stageRow += vert;
                    if (stageRow < 0) {
                        stageRow = stageCount - 1;
                    } else if (stageRow > stageCount - 1) {
                        stageRow = 0;
                    }
                    int idx = rowRectFirst + stageRow;
                    float cx = m_items[idx]->GetTopLeft().x +
                               (m_items[idx]->GetBottomRight().x - m_items[idx]->GetTopLeft().x) * 0.5f;
                    float cy = m_items[idx]->GetTopLeft().y +
                               (m_items[idx]->GetBottomRight().y - m_items[idx]->GetTopLeft().y) * 0.5f;
                    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                    g_mouseInput->SetPosition(&Vec2(cx * g_screenScale.x, cy * g_screenScale.y));
                    break;
                }
                case 1: {
                    tuneRow += vert;
                    if (tuneRow < 0) {
                        tuneRow = 4;
                    } else if (tuneRow > 4) {
                        tuneRow = 0;
                    }
                    int idx = rowRectFirst + tuneRow;
                    float cx = m_items[idx]->GetTopLeft().x +
                               (m_items[idx]->GetBottomRight().x - m_items[idx]->GetTopLeft().x) * 0.5f;
                    float cy = m_items[idx]->GetTopLeft().y +
                               (m_items[idx]->GetBottomRight().y - m_items[idx]->GetTopLeft().y) * 0.5f;
                    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                    g_mouseInput->SetPosition(&Vec2(cx * g_screenScale.x, cy * g_screenScale.y));
                    m_game->Play(0);
                    break;
                }
                case 2: {
                    repairRow += vert;
                    if (repairRow < 0) {
                        repairRow = 6;
                    } else if (repairRow > 6) {
                        repairRow = 0;
                    }
                    int idx = rowRectFirst + repairRow;
                    float cx = m_items[idx]->GetTopLeft().x +
                               (m_items[idx]->GetBottomRight().x - m_items[idx]->GetTopLeft().x) * 0.5f;
                    float cy = m_items[idx]->GetTopLeft().y +
                               (m_items[idx]->GetBottomRight().y - m_items[idx]->GetTopLeft().y) * 0.5f;
                    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                    g_mouseInput->SetPosition(&Vec2(cx * g_screenScale.x, cy * g_screenScale.y));
                    m_game->Play(0);
                    break;
                }
                }
            }
        } else if (horiz != 0) {
            if (m_selected == 1) {
                if (mode == 2) {
                    AdjustValue(&tune[tuneRow], horiz, 0, 4);
                    int idx = tune[tuneRow] + tuneRectFirst;
                    float cx = m_items[idx]->GetTopLeft().x +
                               (m_items[idx]->GetBottomRight().x - m_items[idx]->GetTopLeft().x) * 0.5f;
                    // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                    g_mouseInput->SetPosition(
                        &Vec2(cx * g_screenScale.x, (g_tuneCellY + 16.0f) * g_screenScale.y));
                }
            }
        }
        if (mode == 2) {
            float x = MouseState::cursor.x;
            float lo = g_tuneCellX * g_screenScale.x;
            if (x < lo) {
                x = lo;
            } else {
                float hi = (g_tuneCellX + 400.0f) * g_screenScale.x;
                if (x > hi) {
                    x = hi;
                }
            }
            float y = (g_tuneCellY + 16.0f) * g_screenScale.y;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition(&Vec2(x, y));
        }
        RecalcTimeLeft();
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
        Slot3(0);
#endif
        Draw(0);
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
    }
    DeleteItemRects();
    int r = m_selected;
    if (done || g_quitRequested) {
        r = -1;
        m_game->Play(2);
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x448f80
// 2026-12-24 (iteration 341): the track select members (were raw offsets from the game object). Previous lines: commit a8c87605.
// original: FUN_00448f80 (page 0 of ServiceMenu::Slot3)
// Page 0 of ServiceMenu::Slot3.
// 2026-12-24 (iteration 340): the string table at Game+0x39a4 is the record texts of the track selection screen (TrackSelectMenu::GetRecordTime ...,
// n and m from 1); with these inline calls the unused std::string has the original's calls. Previous lines (SMF_Rally, SMF_Str): commit 1742f9c1.
// History: analysis/history/service_menu.md
void ServiceMenu::DrawInfo()
{
    std::string unused;
    float x = g_screenScale.x * 339.0f;
    WrappedGlyphFont* text = m_game->smallText;
    float y = g_screenScale.y * 262.0f;
    Vec2 uv[4];
    Vec2 pos[4];
    Color color;
    if (mode > 0) {
        int i;
        for (i = 0; i < stageCount; i++) {
            bool selected = (stageRow == i);
            if (selected) {
                pos[0].x = pos[3].x = g_screenScale.x * 602.0f;
                uv[0].x = uv[3].x = 0.0f;
                uv[1].x = uv[2].x = 1.0f;
                uv[0].y = uv[1].y = 0.0f;
                uv[2].y = uv[3].y = 1.0f;
                pos[1].x = pos[2].x = g_screenScale.x * 1001.0f;
                color.value = 0xffffffff;
                pos[0].y = pos[1].y = g_screenScale.y * 239.0f;
                pos[2].y = pos[3].y = g_screenScale.y * 551.0f;
                g_renderDevice->SetMaterial(&stageSprites[i]);
                // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
                g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
                color.value = TextColors::selected.value;
            } else {
                color.value = TextColors::item.value;
            }
            text->SetColorObj(color);
            text->Print(g_renderDevice, x, y, stageCaptions[i].c_str(), 0, 1.0f, 1.0f);
            y = g_screenScale.y * 42.0f + y;
        }
        int sel = stageRow;
        y = g_screenScale.y * 212.0f;
        x = g_screenScale.x * 785.0f;
        x = x - text->GetWidth(stageTimes[sel].c_str(), 0);
        color.value = 0xff000000;
        text->SetColorObj(color);
        text->Print(g_renderDevice, x, y, stageTimes[sel].c_str(), 0, 1.0f, 1.0f);
        x = g_screenScale.x * 985.0f;
        x = x - text->GetWidth(stageLengths[sel].c_str(), 0);
        text->Print(g_renderDevice, x, y, stageLengths[sel].c_str(), 0, 1.0f, 1.0f);
        y = g_screenScale.y * 550.0f;
        x = g_screenScale.x * 608.0f;
        text->Print(g_renderDevice, x, y, GetText(0xfe), 0, 1.0f, 1.0f);
        x = g_screenScale.x * 999.0f - text->GetWidth(GetText(0xf9), 0);
        text->Print(g_renderDevice, x, y, GetText(0xf9), 0, 1.0f, 1.0f);
        y = g_screenScale.y * 200.0f;
        text = m_game->rankText;
        x = g_screenScale.x * 601.0f;
        text->color.value = 0xff000000;
        text->Print(g_renderDevice, x, y, GetText(0x72), 0, 1.0f, 1.0f);
        x = g_screenScale.x * 806.0f;
        text->Print(g_renderDevice, x, y, GetText(0xfa), 0, 1.0f, 1.0f);
        y = g_screenScale.y * 580.0f;
        x = g_screenScale.x * 613.0f;
        text->Print(g_renderDevice, x, y, stageSurfaces[sel].c_str(), 0, 1.0f, 1.0f);
        x = g_screenScale.x * 995.0f - text->GetWidth(stageNames[sel].c_str(), 0);
        text->Print(g_renderDevice, x, y, stageNames[sel].c_str(), 0, 1.0f, 1.0f);
        x = g_screenScale.x * 613.0f;
        int rally1 = rally + 1;
        y = g_screenScale.y * 620.0f;
        int stage1 = stage + sel + 1;
        text->Print(g_renderDevice, x, y, GetText(0xff), 0, 1.0f, 1.0f);
        y = g_screenScale.y * 15.0f + y;
        
        x = g_screenScale.x * 32.0f + x;
        text->Print(g_renderDevice, x, y, g_game->trackSelect.GetRecordTime(rally1, stage1).c_str(), 0, 1.0f, 1.0f);
        y = g_screenScale.y * 15.0f + y;
        text->Print(g_renderDevice, x, y, g_game->trackSelect.GetRecordTopSpeed(rally1, stage1).c_str(), 0, 1.0f, 1.0f);
        y = g_screenScale.y * 15.0f + y;
        text->Print(g_renderDevice, x, y, GetText(0x138 + g_game->trackSelect.GetRecordCarModel(rally1, stage1)),
                    0, 1.0f, 1.0f);
        std::string& extra = g_game->trackSelect.GetRecordSpeed(rally1, stage1);
        if (extra.size() > 0) {
            y = g_screenScale.y * 30.0f + y;
            x = x - g_screenScale.x * 32.0f;
            text->Print(g_renderDevice, x, y, GetText(0x100), 0, 1.0f, 1.0f);
            y = g_screenScale.y * 15.0f + y;
            x = g_screenScale.x * 32.0f + x;
            text->Print(g_renderDevice, x, y, extra.c_str(), 0, 1.0f, 1.0f);
        }
    } else {
        pos[0].x = pos[3].x = g_screenScale.x * 602.0f;
        uv[0].x = uv[3].x = 0.0f;
        uv[1].x = uv[2].x = 1.0f;
        uv[0].y = uv[1].y = 0.0f;
        uv[2].y = uv[3].y = 1.0f;
        pos[1].x = pos[2].x = g_screenScale.x * 1001.0f;
        color.value = 0xffffffff;
        pos[0].y = pos[1].y = g_screenScale.y * 239.0f;
        pos[2].y = pos[3].y = g_screenScale.y * 551.0f;
        g_renderDevice->SetMaterial(&infoMap);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
    }
}

// 2026-12-15 (iteration 235): WrapTextView retired: wrap / wrapWidth / wrapLineHeight are WrappedGlyphFont::wrapping / wrapWidth /
// wrapLineHeight (include/glyph_font.h). Old text:
#if 0
// File-local view of the wrapped-text fields of TextRenderer (+0x130..0x138) used by the tune description.
struct WrapTextView : WrappedGlyphFont {
    BYTE unk124[0x130 - 0x124];
    BYTE wrap;                         // 0x130
    float wrapWidth;                   // 0x134
    float wrapLineHeight;              // 0x138
};
#endif

// FUNCTION: RALLYTROPHY 0x449860
// original: FUN_00449860 (page 1, the Tune tab)
// Page 1, the Tune tab. All colour stores use `lil->SetColorObj(Color(...))`: the Color temporary takes a scratch
// register, which moves the row spill and the later eax/ecx/edx rotation. buf[32]; scaleX/scaleY are direct member
// stores.
// History: analysis/history/service_menu.md
void ServiceMenu::DrawTune()
{
    std::string unused;
    WrappedGlyphFont* lil = m_game->smallText;
    float x = g_screenScale.x * 339.0f;
    float y = g_screenScale.y * 262.0f;
    Vec2 uv[4];
    Vec2 pos[4];
    Color color(0xFFFFFFFF);
    char buf[32];
    int i;
    uv[0].x = uv[3].x = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].x = pos[3].x = g_screenScale.x * 684.0f;
    pos[1].x = pos[2].x = g_screenScale.x * 943.0f;
    pos[0].y = pos[1].y = g_screenScale.y * 266.0f;
    pos[2].y = pos[3].y = g_screenScale.y * 522.0f;
    if (mode > 0) {
        color = Color(0xFFFFFFFF);
        g_renderDevice->SetMaterial(&partSprites[G_icon[tuneRow]]);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        for (i = 0; i < 5; i++) {
            bool selected = tuneRow == i;
            color.value = selected ? TextColors::selected.value : TextColors::item.value;
            lil->color.value = color.value;
            lil->Print(g_renderDevice, x, y, GetText(G_names[i]), 0, 1.0f, 1.0f);
            y = g_screenScale.y * 42.0f + y;
        }
        g_renderDevice->SetMaterial(&damageIcons);
        color = Color(0xFFFFFFFF);
        x = g_screenScale.x * 601.0f;
        y = g_screenScale.y * 248.0f;
        for (i = 0; i < 5; i++) {
            if (tune[i] != tuneOrig[i]) {
                pos[0].x = pos[3].x = x;
                pos[0].y = pos[1].y = y;
                pos[1].x = pos[2].x = g_screenScale.x * 32.0f + x;
                pos[2].y = pos[3].y = g_screenScale.y * 65.0f + y;
                uv[0].x = uv[3].x = 0.0f;
                uv[0].y = uv[1].y = 0.0f;
                uv[1].x = uv[2].x = 0.5f;
                uv[2].y = uv[3].y = 0.5f;
                // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
                g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
            }
            y = g_screenScale.y * 42.0f + y;
        }
        x = g_screenScale.x * 600.0f;
        y = g_screenScale.y * 551.0f;
        pos[0].x = pos[3].x = x;
        pos[0].y = pos[1].y = y;
        pos[1].x = pos[2].x = g_screenScale.x * 402.0f + x;
        pos[2].y = pos[3].y = g_screenScale.y * 22.0f + y;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.0f;
        uv[1].x = uv[2].x = 0.779296875f;
        uv[2].y = uv[3].y = 0.28125f;
        g_renderDevice->SetMaterial(&damageBar);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[3].x = x - g_screenScale.x;
        pos[0].y = pos[1].y = y;
        pos[1].x = pos[2].x = g_screenScale.x * 403.0f + x;
        pos[2].y = pos[3].y = g_screenScale.y * 32.0f + y;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.5f;
        uv[1].x = uv[2].x = 0.787109375f;
        uv[2].y = uv[3].y = 1.0f;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        // selector marker for the original tuning
        x = ((float)tuneOrig[tuneRow] * 80.0f + 601.0f) * g_screenScale.x;
        y = g_screenScale.y * 551.0f;
        pos[0].x = pos[3].x = x;
        pos[0].y = pos[1].y = y;
        pos[1].x = pos[2].x = g_screenScale.x * 128.0f + x;
        pos[2].y = pos[3].y = g_screenScale.y * 35.0f + y;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.0f;
        uv[1].x = uv[2].x = 0.5f;
        uv[2].y = uv[3].y = 0.5f;
        g_renderDevice->SetMaterial(&tuneSelectors);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        if (mode > 1) {
            uv[0].x = uv[3].x = 0.0f;
            uv[0].y = uv[1].y = 0.5f;
            uv[1].x = uv[2].x = 0.5f;
            uv[2].y = uv[3].y = 1.0f;
        } else {
            uv[0].x = uv[3].x = 0.5f;
            uv[0].y = uv[1].y = 0.0f;
            uv[1].x = uv[2].x = 1.0f;
            uv[2].y = uv[3].y = 0.5f;
        }
        int row = tuneRow;
        x = ((float)tune[row] * 80.0f + 601.0f) * g_screenScale.x;
        y = g_screenScale.y * 551.0f;
        pos[0].x = pos[3].x = x;
        pos[0].y = pos[1].y = y;
        pos[1].x = pos[2].x = g_screenScale.x * 128.0f + x;
        pos[2].y = pos[3].y = g_screenScale.y * 35.0f + y;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        WrappedGlyphFont* bigText = m_game->rankText;
        y = g_screenScale.y * 580.0f;
        color.value = 0xFF000000;
        bigText->color.value = color.value;
        if (tuneRow == 0) {
            for (i = 0; i < 5; i++) {
                x = ((float)i * 80.0f + 641.0f) * g_screenScale.x;
                const char* text = GetText(G_values[i]);
                float half = bigText->GetWidth(text, 0) * 0.5f;
                bigText->Print(g_renderDevice, x - half, y, text, 0, 1.0f, 1.0f);
            }
        } else {
            const char* left = GetText(G_left[tuneRow]);
            const char* right = GetText(G_right[tuneRow]);
            bigText->Print(g_renderDevice, g_screenScale.x * 617.0f, y, left, 0, 1.0f, 1.0f);
            x = g_screenScale.x * 985.0f - bigText->GetWidth(right, 0);
            bigText->Print(g_renderDevice, x, y, right, 0, 1.0f, 1.0f);
        }
        lil->scaleX = g_screenScale.x * 0.75f;
        lil->scaleY = g_screenScale.y * 0.75f;
        lil->SetColorObj(Color(TextColors::item.value));
        x = g_screenScale.x * 804.0f;
        y = g_screenScale.y * 192.0f;
        lil->Print(g_renderDevice, x, y, GetText(0x73), 0, 1.0f, 1.0f);
        x = g_screenScale.x * 604.0f;
        lil->Print(g_renderDevice, x, y, GetText(0x77), 0, 1.0f, 1.0f);
        lil->SetColorObj(Color(TextColors::item.value));
        int cost = tuneTime[row];
        lil->scaleX = g_screenScale.x * 1.5f;
        lil->scaleY = g_screenScale.y * 1.5f;
        itoa(cost, buf, 10);
        y = g_screenScale.y * 200.0f;
        x = g_screenScale.x * 785.0f;
        x = x - lil->GetWidth(buf, 0);
        lil->Print(g_renderDevice, x, y, buf, 0, 1.0f, 1.0f);
        itoa(timeLeft, buf, 10);
        x = g_screenScale.x * 985.0f;
        x = x - lil->GetWidth(buf, 0);
        if (timeLeft < cost && tune[row] == tuneOrig[row]) {
            lil->SetColor(ColorArg(0xFFD14A4F));
        } else {
            lil->SetColorObj(Color(TextColors::item.value));
        }
        lil->Print(g_renderDevice, x, y, buf, 0, 1.0f, 1.0f);
        lil->SetScale(g_screenScale.x, g_screenScale.y);
        lil->SetColorObj(Color(TextColors::item.value));
        bigText->wrapping = 1;
        x = g_screenScale.x * 608.0f;
        y = g_screenScale.y * 606.0f;
        bigText->wrapLineHeight = (float)bigText->lineHeight * g_screenScale.y;
        bigText->wrapWidth = g_screenScale.x * 387.0f;
        switch (row) {
        case 0:
            bigText->Print(g_renderDevice, x, y, GetText(393), 0, 1.0f, 1.0f);
            break;
        case 1:
            bigText->Print(g_renderDevice, x, y, GetText(390), 0, 1.0f, 1.0f);
            break;
        case 2:
            bigText->Print(g_renderDevice, x, y, GetText(396), 0, 1.0f, 1.0f);
            break;
        case 3:
            bigText->Print(g_renderDevice, x, y, GetText(400), 0, 1.0f, 1.0f);
            break;
        case 4:
            bigText->Print(g_renderDevice, x, y, GetText(404), 0, 1.0f, 1.0f);
            break;
        }
        bigText->wrapping = 0;
    } else {
        color = Color(0xFFFFFFFF);
        g_renderDevice->SetMaterial(&tuneSprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
    }
}

// FUNCTION: RALLYTROPHY 0x44a420
// Exact since iteration 127: the first bar quad's pos[0].y store is volatile, so VC6 keeps it after the uv[2].x fst like the original.
// original: FUN_0044a420 (page 2 of Draw)
// History: analysis/history/service_menu.md
void ServiceMenu::DrawRepair()
{
    WrappedGlyphFont* text = m_game->smallText;
    float x = g_screenScale.x * 339.0f;
    float y = g_screenScale.y * 262.0f;
    Vec2 uv[4];
    Vec2 pos[4];
    Color col;
    char buf[32];
    pos[0].x = pos[3].x = g_screenScale.x * 684.0f;
    uv[0].x = uv[3].x = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[1].x = pos[2].x = g_screenScale.x * 943.0f;
    pos[0].y = pos[1].y = g_screenScale.y * 266.0f;
    pos[2].y = pos[3].y = g_screenScale.y * 522.0f;
    if (mode > 0) {
        int i;
        col.value = -1;
        g_renderDevice->SetMaterial(&partSprites[SMH_PartSprite[repairRow]]);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
        for (i = 0; i < 7; i++) {
            bool selected = (repairRow == i);
            col.value = selected ? TextColors::selected.value : TextColors::item.value;
            text->color.value = col.value;
            text->Print(g_renderDevice, x, y, GetText(SMH_PartText[i]), 0, 1.0f, 1.0f);
            y = g_screenScale.y * 42.0f + y;
        }
        g_renderDevice->SetMaterial(&damageIcons);
        x = g_screenScale.x * 601.0f;
        col.value = -1;
        y = g_screenScale.y * 248.0f;
        for (i = 0; i < 7; i++) {
            if (damage[i] > 0.0f) {
                pos[0].x = pos[3].x = x;
                pos[1].x = pos[2].x = g_screenScale.x * 32.0f + x;
                pos[0].y = pos[1].y = y;
                pos[2].y = pos[3].y = g_screenScale.y * 65.0f + y;
                int level;
                if (repair[i]) {
                    level = 0;
                } else if (damage[i] > 0.66f) {
                    level = 3;
                } else if (damage[i] > 0.33f) {
                    level = 2;
                } else {
                    level = 1;
                }
                float u = 0.0f;
                float v = 0.0f;
                if (level & 1) {
                    u = 0.5f;
                }
                if (level & 2) {
                    v = 0.5f;
                }
                uv[0].x = uv[3].x = u;
                uv[0].y = uv[1].y = v;
                uv[1].x = uv[2].x = u + 0.5f;
                uv[2].y = uv[3].y = v + 0.5f;
                // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
                g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
            }
            y = g_screenScale.y * 42.0f + y;
        }
        float d = damage[repairRow];
        if (repair[repairRow]) {
            d = 0.0f;
        }
        x = g_screenScale.x * 600.0f;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.0f;
        uv[2].y = uv[3].y = 0.28125f;
        y = g_screenScale.y * 551.0f;
        pos[0].x = pos[3].x = x;
        pos[1].y = y;
        uv[2].x = d * 0.779296875f;
        *(volatile float*)&pos[0].y = y; // fakematch: volatile store keeps this copy behind the uv[2].x fst, as in the original
        uv[1].x = d * 0.779296875f;
        pos[1].x = pos[2].x = (d * g_screenScale.x) * 402.0f + x;
        pos[2].y = pos[3].y = g_screenScale.y * 22.0f + y;
        g_renderDevice->SetMaterial(&damageBar);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
        pos[0].x = pos[3].x = x - g_screenScale.x;
        pos[0].y = pos[1].y = y;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.5f;
        uv[1].x = uv[2].x = 0.787109375f;
        uv[2].y = uv[3].y = 1.0f;
        pos[1].x = pos[2].x = g_screenScale.x * 403.0f + x;
        pos[2].y = pos[3].y = g_screenScale.y * 32.0f + y;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
        col.value = 0xff000000;
        WrappedGlyphFont* text2 = m_game->rankText;
        y = g_screenScale.y * 580.0f;
        text2->color.value = col.value;
        x = g_screenScale.x * 607.0f;
        text2->Print(g_renderDevice, x, y, "0%", 0, 1.0f, 1.0f);
        x = g_screenScale.x * 995.0f - text2->GetWidth("100%", 0);
        text2->Print(g_renderDevice, x, y, "100%", 0, 1.0f, 1.0f);
        x = g_screenScale.x * 801.0f - text2->GetWidth(GetText(0x74), 0) * 0.5f;
        text2->Print(g_renderDevice, x, y, GetText(0x74), 0, 1.0f, 1.0f);
        text->scaleX = g_screenScale.x * 0.75f;
        text->scaleY = g_screenScale.y * 0.75f;
        x = g_screenScale.x * 804.0f;
        y = g_screenScale.y * 192.0f;
        text->SetColorObj(Color(TextColors::item.value));
        text->Print(g_renderDevice, x, y, GetText(0x73), 0, 1.0f, 1.0f);
        x = g_screenScale.x * 604.0f;
        text->Print(g_renderDevice, x, y, GetText(0x76), 0, 1.0f, 1.0f);
        text->scaleX = g_screenScale.x * 1.5f;
        text->scaleY = g_screenScale.y * 1.5f;
        text->SetColorObj(Color(TextColors::item.value));
        int cost = repairTime[repairRow];
        itoa(cost, buf, 10);
        y = g_screenScale.y * 200.0f;
        x = g_screenScale.x * 785.0f;
        x -= text->GetWidth(buf, 0);
        text->Print(g_renderDevice, x, y, buf, 0, 1.0f, 1.0f);
        int left = timeLeft;
        if (left < cost && !repair[repairRow]) {
            text->SetColor(ColorArg(0xffd14a4f));
        } else {
            text->SetColorObj(Color(TextColors::item.value));
        }
        itoa(left, buf, 10);
        x = g_screenScale.x * 985.0f;
        x -= text->GetWidth(buf, 0);
        text->Print(g_renderDevice, x, y, buf, 0, 1.0f, 1.0f);
        text->SetScale(g_screenScale.x, g_screenScale.y);
        text->SetColorObj(Color(TextColors::item.value));
    } else {
        col.value = -1;
        g_renderDevice->SetMaterial(&repairSprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
    }
}

// FUNCTION: RALLYTROPHY 0x44acf0
// Evidence: ev_6fc0b140bd6335fa62960afcee5a4cf1fbfee81964a056e964e6bfc884dfecfb.
// Color lifetime and UV store order preserve the target instruction schedule.
void ServiceMenu::DrawSavePage()
{
    Vec2 pos[4];
    Vec2 uv[4];
    Color white;
    uv[0].x = uv[3].x = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].x = pos[3].x = g_screenScale.x * 684.0f;
    pos[1].x = pos[2].x = g_screenScale.x * 943.0f;
    pos[0].y = pos[1].y = g_screenScale.y * 266.0f;
    pos[2].y = pos[3].y = g_screenScale.y * 522.0f;
    white.value = -1;
    g_renderDevice->SetMaterial(&loadSprite);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x44ae60
// Evidence: ev_a8f6e0372fbee2ac1dccb990627abad0c70a0937029c31261834cc13f03597b4.
// Color lifetime and UV store order preserve the target instruction schedule.
void ServiceMenu::DrawContinuePage()
{
    Vec2 pos[4];
    Vec2 uv[4];
    Color white;
    uv[0].x = uv[3].x = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].x = pos[3].x = g_screenScale.x * 684.0f;
    pos[1].x = pos[2].x = g_screenScale.x * 943.0f;
    pos[0].y = pos[1].y = g_screenScale.y * 266.0f;
    pos[2].y = pos[3].y = g_screenScale.y * 522.0f;
    white.value = -1;
    g_renderDevice->SetMaterial(&startRace);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x44afd0
// Evidence: ev_8d4506e624020115e9343d63b221610b94babd90b3c05083705beb2b24128ca2.
// Reuse one counter and reset it before n += 7 to preserve target slots and scheduling.
void ServiceMenu::BuildRects()
{
    float top;
    float shift;
    int i;
    int n;
    UIRect* rect;
    Vec2 a;
    Vec2 b;
    top = g_serviceFirstRowY - 10.0f;
    n = 0;
    shift = 0;
    for (i = 0; i < 5; i++) {
        b.x = g_tabX + 260.0f;
        a.x = g_tabX;
        a.y = i * g_serviceRowStep + shift + top;
        b.y = (i + 1) * g_serviceRowStep + shift + top;
        rect = new UIRect(a, b);
        if (((i == 1 || i == 2) && g_race.arcadeMode && !g_race.networkGame) || ((g_race.gameMode || g_race.networkGame) && i == 3) ||
            (g_race.networkGame && i == 2 && !g_race.damageEnabled) || (i == 2 && (g_race.gameMode == MODE_TIME_TRIAL || g_race.gameMode == MODE_SINGLE_STAGE))) {
            rect->enabled = 0;
            shift -= g_serviceRowStep;
        }
        m_items.push_back(rect);
        n++;
    }
    b.x = g_tabX + 420.0f;
    a.x = g_tabX;
    a.y = 607.0f;
    b.y = g_serviceRowStep * 607.0f;
    rect = new UIRect(a, b);
    m_items.push_back(rect);
    n++;
    rowRectFirst = n;
    i = 0;
    n += 7;
    for (; i < 7; i++) {
        b.x = g_repairRowX + 240.0f;
        a.x = g_repairRowX;
        a.y = i * g_serviceRowStep + top;
        b.y = (i + 1) * g_serviceRowStep + top;
        rect = new UIRect(a, b);
        m_items.push_back(rect);
    }
    tuneRectFirst = n;
    for (i = 0; i < 5; i++) {
        a.x = i * 80.8f + g_tuneCellX;
        a.y = g_tuneCellY;
        b.x = (i + 1) * 80.8f + g_tuneCellX;
        b.y = g_tuneCellY + 32.0f;
        rect = new UIRect(a, b);
        // fakematch: 2026-12-25 (iteration 363, untagged until now): a second name for m_items; m_items.insert(m_items.end(), rect) gives 1334 bytes instead of 1331, push_back 1003.
        std::vector<UIRect*>& v = m_items;
        v.insert(v.end(), rect);
    }
}

// FUNCTION: RALLYTROPHY 0x44b510
// original: FUN_0044b510 (vtable slot 3, Draw; the jump table 0x44b8e8 is its switch)
// Inline SetColorObj(Color(...)) for both title colours, `rally + 0xb5` written twice, inline SetScale for the 0.75
// block. ONE x variable for the rally title and the item list (its lifetime decides which stack slot the title
// temporaries share). Vtable slot 3 (Draw); the jump table 0x44b8e8 is its switch.
// History: analysis/history/service_menu.md
// 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1) (previous line `void ServiceMenu::Slot3(int skipPresent)`: commit bf7c959).
void ServiceMenu::Draw(int skipPresent)
{
    WrappedGlyphFont* text = m_game->smallText;
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->EnableLights(0);
        overlay->Draw(g_renderDevice, 0);
        text->scaleX = g_screenScale.x * 2.0f;
        text->SetColorObj(Color(TextColors::title.value));
        text->scaleY = g_screenScale.y * 2.0f;
        text->Print(g_renderDevice, g_serviceTitleX * g_screenScale.x, g_serviceTitleY * g_screenScale.y, GetText(0x75), 0, 1.0f,
                    1.0f);
        text->scaleX = g_screenScale.x * 3.0f;
        text->SetColorObj(Color(TextColors::title.value));
        text->scaleY = g_screenScale.y * 3.0f;
        float x = g_renderDevice->GetWidth() * 0.5f - text->GetWidth(GetText(rally + 0xb5), 0) * 0.5f;
        text->Print(g_renderDevice, x, g_rallyNameY * g_screenScale.y, GetText(rally + 0xb5), 0, 1.0f, 1.0f);
        text->SetScale(g_screenScale.x, g_screenScale.y);
        x = g_screenScale.x * 54.0f;
        float y = g_screenScale.y * 262.0f;
        for (int i = 0; i < 6; i++) {
            if (g_race.arcadeMode && !g_race.networkGame && (i == 1 || i == 2)) {
                continue;
            }
            if (g_race.gameMode || g_race.networkGame) {
                if (i == 3) {
                    continue;
                }
                if (g_race.networkGame && i == 2 && !g_race.damageEnabled) {
                    continue;
                }
                if ((g_race.gameMode == MODE_TIME_TRIAL || g_race.gameMode == MODE_SINGLE_STAGE) && i == 2) {
                    continue;
                }
            }
            if (i == 5) {
                y = g_screenScale.y * 610.0f;
            }
            Color col;
            bool selected = m_selected == i;
            col.value = selected ? TextColors::selected.value : TextColors::item.value;
            text->color.value = col.value;
            text->Print(g_renderDevice, x, y, GetText(g_rallyTabTextIds[i]), 0, 1.0f, 1.0f);
            y = g_screenScale.y * 42.0f + y;
        }
        switch (m_selected) {
        case 0:
            DrawInfo();
            break;
        case 1:
            DrawTune();
            break;
        case 2:
            DrawRepair();
            break;
        case 3:
            DrawSavePage();
            break;
        case 4:
            DrawContinuePage();
            break;
        }
        if (g_options.playerCount > 1) {
            text->SetScale(g_screenScale.x * 0.75f, g_screenScale.y * 0.75f);
            text->color.value = 0x99000000;
            text->Printf(g_renderDevice, g_screenScale.x * 58.0f, g_screenScale.y * 184.0f, "%s %i: %s", GetText(0x94),
                         player + 1, g_options.playerNames[player]);
            text->SetScale(g_screenScale.x, g_screenScale.y);
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*g_mouseInput->GetPosition());
        g_renderDevice->EndScene();
        if (skipPresent != 1) {
            g_renderDevice->Present();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x44b900
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x44b920
// SYMBOL: _$E33
