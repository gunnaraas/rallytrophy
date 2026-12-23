// ServiceMenu (0x445e80-0x44b92f): the rally service-area screen. Map: analysis/range-445e80.md; class in
// include/unk_445e80.h.
// Work groups: SM-A (ctor, dtors, Release, UnloadTextures, module end: prefix SMA_), and the other eight groups.
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_445e80.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "unk_44ea60.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "hud_prims.h"
#include "unk_4303e0.h"


// File-local view of the Game singleton: the slot screen embedded at +0x2008 (Game::slots in unk_4303e0.h).
// 2026-12-15: the view is gone; MenuGame::GetSlotMenu() (include/unk_450ee0.h) returns it.
// 2026-12-16 (iteration 248): MenuGame is Game: `m_game->slots` (was `m_game->GetSlotMenu()`).
// ---- Group SM-A ----
// The repairtimes.ini key table (12 integer keys).
ConfigKey SMA_Keys[12] = {
    { "TuneTime_Tyres", 1 },
    { "TuneTime_Gearbox", 1 },
    { "TuneTime_Suspension", 1 },
    { "TuneTime_BrakeBalance", 1 },
    { "TuneTime_Steering", 1 },
    { "RepairTime_Body", 1 },
    { "RepairTime_Gearbox", 1 },
    { "RepairTime_Engine", 1 },
    { "RepairTime_Driveshaft", 1 },
    { "RepairTime_Brakes", 1 },
    { "RepairTime_Suspension", 1 },
    { "RepairTime_Steering", 1 },
};

// The inline Sprite set-up of the constructor (the same field writes as the ping-indicator sprite). The two colour
// quads go through float pointers (the original's address arithmetic).
#define SMA_C(s) \
    { \
        float* c = (s).unk60; \
        c[0] = 1.0f; \
        c[1] = 1.0f; \
        c[2] = 1.0f; \
        c[3] = 1.0f; \
    }
#define SMA_D(s) \
    { \
        float* d = (s).unk40; \
        d[0] = 1.0f; \
        d[1] = 1.0f; \
        d[2] = 1.0f; \
        d[3] = 1.0f; \
    }
// The loops write the two int fields first.
#define SMA_LOOP_SPRITE(s, last) \
    (s).unk9c = (last); \
    (s).unk98 = 15; \
    SMA_C(s) \
    SMA_D(s) \
    (s).unk18 = 5; \
    (s).unk1c = 6; \
    (s).unk24 = 2; \
    (s).unk20 = 2;


// ---- from group draft V2 ----

// ---- from group draft V3 ----
extern char DAT_005070b0[];            // global text buffer appended first to every stage's surface string

// A view of std::string whose assign(const char*) is expanded by hand at two sites (VC6 spends a small inline budget
// per function): AssignOut calls _Grow and _Eos (0x402960), AssignInline calls _Grow and writes the terminator inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct C_Str {
    BYTE alloc[4];
    char* ptr;
    unsigned int len;
    unsigned int res;
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    void AssignOut(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    void AssignInline(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            ptr[len = n] = 0;
        }
    }
};


// ---- from group draft V4 ----
#include "hud_pair.h"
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

// Layout values of the 1024x768 design space. The original keeps these in .data (0x4f9f94..0x4f9fa8), so they are
// plain (non-const) globals here too.
static float SMD_TABX = 52.0f;      // 0x4f9f94: tab column x
static float SMD_ROWX = 339.0f;     // 0x4f9f98: repair row x
static float SMD_TUNEX = 598.0f;    // 0x4f9f9c: tune cell x
static float SMD_TUNEY = 552.0f;    // 0x4f9fa0: tune cell y
static float SMD_PITCH = 42.0f;     // 0x4f9fa4: row pitch
static float SMD_TOP = 262.0f;      // 0x4f9fa8: first tab row
extern int DAT_0050145c;


// ---- from group draft V5 ----
extern int DAT_0050145c;
typedef char SME_SizeCheck[sizeof(ServiceMenu) == 0x11a0 ? 1 : -1];

// ---- Group SM-E: Frame ----
// The mouse-warp temporary: inline constructor and empty destructor (see C_WarpPoint in unk_44ea60.cpp).
struct SME_WarpPoint {
    SME_WarpPoint(float px, float py)
    {
        x = px;
        y = py;
    }
    ~SME_WarpPoint() {}
    float x, y;
};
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
#define SMF_STR(off) (*(std::string*)((BYTE*)DAT_0056b0c8 + (off)))

// A std::string whose constructor stays out of line (_Tidy, 0x402700) while its destructor is expanded inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct SMF_Str {
    SMF_Str(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    ~SMF_Str()
    {
        if (ptr) {
            if (((BYTE*)ptr)[-1] == 0 || ((BYTE*)ptr)[-1] == 0xff) {
                delete[] (ptr - 1);
            } else {
                BYTE ref = ((BYTE*)ptr)[-1];
                ((BYTE*)ptr)[-1] = ref - 1;
            }
        }
    }
    void Tidy(bool built);             // 0x402700
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};


// ---- from group draft V7 ----

// ---- from group draft V8 ----
extern const int SMH_PartText[7];   // 0x4f9cf0
extern const int SMH_PartSprite[7]; // 0x4f9d0c
// 2026-12-15 (iteration 235): was `#define SMH_FONT2(game) (*(TextRenderer**)((BYTE*)(game) + 0x1390bc))` (MenuGame::rankText).


// ---- from group draft V9 ----
extern int DAT_00501334;               // human player count
// 2026-12-15 (iteration 204): SMI_Name is gone: DAT_00501338 is unk_43d770.h's char[6][30]; the old text follows.
// struct SMI_Name {
//     char text[30];
// };
// extern SMI_Name DAT_00501338[];        // player-name table (stride 30)
extern int DAT_0050145c;
extern int DAT_00501458;
static float SMI_TITLEX = 54.0f; // 0x4f9f84 (writable .data in the original, not .rdata)
static float SMI_TITLEY = 142.0f; // 0x4f9f88
static float SMI_RALLYY = 630.0f; // 0x4f9f90
extern int DAT_004f9ca8[];             // tab text ids {120, 121, 122, 124, 23, 30}

// FUNCTION: RALLYTROPHY 0x445e80
// Colour quads are written through float pointers (SMA_C/SMA_D); the sprite order damageIcons ... load is required.
// History: analysis/history/unk_445e80.md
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
    damageIcons.unk9c = 2;
    damageIcons.unk98 = 15;
    damageIcons.unk18 = 5;
    damageIcons.unk1c = 6;
    damageIcons.unk24 = 2;
    damageIcons.unk20 = 2;
    damageBar.unk9c = 2;
    SMA_C(damageBar)
    SMA_D(damageBar)
    damageBar.unk98 = 15;
    damageBar.unk18 = 5;
    damageBar.unk1c = 6;
    damageBar.unk24 = 2;
    damageBar.unk20 = 2;
    tuneSelectors.unk9c = 2;
    tuneSelectors.unk98 = 15;
    SMA_C(tuneSelectors)
    SMA_D(tuneSelectors)
    tuneSelectors.unk18 = 5;
    tuneSelectors.unk1c = 6;
    tuneSelectors.unk24 = 2;
    tuneSelectors.unk20 = 2;
    SMA_C(repairSprite)
    SMA_D(repairSprite)
    repairSprite.unk9c = 2;
    repairSprite.unk18 = 5;
    repairSprite.unk98 = 15;
    repairSprite.unk1c = 6;
    repairSprite.unk24 = 2;
    repairSprite.unk20 = 2;
    SMA_C(tuneSprite)
    tuneSprite.unk98 = 15;
    tuneSprite.unk9c = 2;
    tuneSprite.unk18 = 5;
    tuneSprite.unk1c = 6;
    tuneSprite.unk24 = 2;
    tuneSprite.unk20 = 2;
    SMA_D(tuneSprite)
    SMA_C(infoMap)
    infoMap.unk98 = 15;
    SMA_D(infoMap)
    infoMap.unk9c = 14;
    infoMap.unk18 = 5;
    infoMap.unk1c = 6;
    infoMap.unk24 = 2;
    infoMap.unk20 = 2;
    startRace.unk98 = 15;
    SMA_C(startRace)
    SMA_D(startRace)
    startRace.unk9c = 2;
    startRace.unk18 = 5;
    loadSprite.unk98 = 15;
    startRace.unk1c = 6;
    startRace.unk24 = 2;
    SMA_C(loadSprite)
    startRace.unk20 = 2;
    loadSprite.unk9c = 2;
    SMA_D(loadSprite)
    loadSprite.unk18 = 5;
    loadSprite.unk1c = 6;
    loadSprite.unk24 = 2;
    loadSprite.unk20 = 2;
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
typedef void Generated_4464d0();

// FUNCTION: RALLYTROPHY 0x4464f0
ServiceMenu::~ServiceMenu()
{
}

// FUNCTION: RALLYTROPHY 0x4466b0
void ServiceMenu::Setup(MenuGame* game)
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
    infoMap.texture->Upload(DAT_0056b0ac);
    for (int i = 0; i < stageCount; i++) {
        path = base;
        path += "/textures/RTMStage";
        itoa(stage + i + 1, number, 10);
        path += number;
        path += ".tga";
        stageSprites[i].texture = new Texture(path.c_str(), 0x841, 1);
        stageSprites[i].texture->Upload(DAT_0056b0ac);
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
void ServiceMenu::LoadTextures(MenuGame* game)
{
    overlay = new LoadingScreen(DAT_0056b0ac, "data/menu/ImageRepair.tga", 1, 1); // 2026-12-16 (iteration 246): was OverlayImage
    damageIcons.texture = new Texture("data/menu/damageicons.tga", 0x841, 1);
    damageIcons.texture->Upload(DAT_0056b0ac);
    damageBar.texture = new Texture("data/menu/damagebar.tga", 0x841, 1);
    damageBar.texture->Upload(DAT_0056b0ac);
    tuneSelectors.texture = new Texture("data/menu/tuneselectors.tga", 0x841, 1);
    tuneSelectors.texture->Upload(DAT_0056b0ac);
    partSprites[0].texture = new Texture("data/menu/tyres.tga", 0x841, 1);
    partSprites[0].texture->Upload(DAT_0056b0ac);
    partSprites[1].texture = new Texture("data/menu/body.tga", 0x841, 1);
    partSprites[1].texture->Upload(DAT_0056b0ac);
    partSprites[2].texture = new Texture("data/menu/gearbox.tga", 0x841, 1);
    partSprites[2].texture->Upload(DAT_0056b0ac);
    partSprites[3].texture = new Texture("data/menu/engine.tga", 0x841, 1);
    partSprites[3].texture->Upload(DAT_0056b0ac);
    partSprites[4].texture = new Texture("data/menu/driveshaft.tga", 0x841, 1);
    partSprites[4].texture->Upload(DAT_0056b0ac);
    partSprites[5].texture = new Texture("data/menu/brakes.tga", 0x841, 1);
    partSprites[5].texture->Upload(DAT_0056b0ac);
    partSprites[6].texture = new Texture("data/menu/suspension.tga", 0x841, 1);
    partSprites[6].texture->Upload(DAT_0056b0ac);
    partSprites[7].texture = new Texture("data/menu/steering.tga", 0x841, 1);
    partSprites[7].texture->Upload(DAT_0056b0ac);
    repairSprite.texture = new Texture("data/menu/repair.tga", 0x841, 1);
    repairSprite.texture->Upload(DAT_0056b0ac);
    tuneSprite.texture = new Texture("data/menu/tune.tga", 0x841, 1);
    tuneSprite.texture->Upload(DAT_0056b0ac);
    startRace.texture = new Texture("data/menu/startrace.tga", 0x841, 1);
    startRace.texture->Upload(DAT_0056b0ac);
    loadSprite.texture = new Texture("data/menu/load.tga", 0x841, 1);
    loadSprite.texture->Upload(DAT_0056b0ac);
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

// NONMATCHING: RALLYTROPHY 0x4470a0
// Was: 2806 vs 2806 bytes; 65 differing bytes. The code and every std::string inline/out-of-line decision match; left: the
// loop prologue schedule (the original keeps the induction start in eax, mine in esi) and the frame slots of the
// double d / float f temporaries (original -0x1c/-0x14 above the 5-byte text array at -0x24, mine 8 bytes lower).
// 2806 vs 2806 bytes; 25 differing bytes (was 65, then 61). Code, std::string inline decisions and every frame slot
// match; left: the loop prologue schedule (the original computes the induction start stageNo + 1 into eax and stores
// it first, then reloads esi at the loop top; ours computes it into esi after the rallyNo*5 lea and skips the reload).
// Tried 2026-10-30 night: ~30 variants (decl order of d/f/text/whole/tenth, function-scope vs loop-scope, text[6]/[8], struct text, hoisting text init); slot order never moved (mine d,f,text low-to-high vs original text,d,f) and the eax-vs-esi stageNo+1 prologue is untouched.
// Tried 2026-10-31 re-pass: 17 more variants (text declared first/function-top/nested block, d/f function-scope/nested/no named d/volatile d, 8-byte text holder struct); layout of d,f,text is invariant (the named d is folded to a temp, p.cpp == base) so slots stay 8 low, 40 insns differ; permute skipped (>10 insns).
// Tried 2026-11-12: an inline FloatToInt-style helper for the two roundings moves d/f/text and whole/tenth (177 bytes,
// worse); text declared first with a late int/struct/memcpy init: unchanged. Probes: extra stores to text do not move
// it, one reference fewer on d moves d above f. So the original has fewer counted references on d and f than ours.
// 2026-11-12: 15 more variants (separate f/g, double fr via qword asm, no d, text first/last with explicit stores, stage1 local, loop-counter forms): unchanged 40 insns.
// 2026-11-16 (r20): ~55 more variants (stageNo++ before the loop with shifted uses, 45 operand-order forms of n/b3/==5, hoisted s1/base2 locals, rallyNo*10+0xbe): none below 40 insns; sizegap now shows only the hoisted stageNo+1 temp in esi vs the original's eax (3 hunks, +-6 bytes).
// 2026-11-16 (helper lever): inline free helpers (Inc1/Setv/Adv/Digits) for stageNo+1, leading member stores, stageNo++ and the text digit stores: 40 insns unchanged or much worse (150-1800 bytes); nothing kept.
// 2026-11-18: LEVER10 pass (~25 compiles). KEPT: `double fr = d - floor(d); f = (float)(fr * 10.0);` 65 -> 61 bytes (fixes the eax/esi reload order in the loop head; text/d/f slots unchanged). Failed: SM_F2I float/double/int& inline helpers (177-1779 bytes, helper param takes the lowest slot, n locals leave -0x8c/-0x7c), len as double (+12 bytes), two floats f/g (177), text declared first (103), stageNo++ forms (+-12..1777), extra/redundant text stores (folded, no slot change).
// 2026-12-04 (rung 9, 1.00 witness): 61 -> 25. One `type` variable reused for both surfaces (not type1/type2): the
// slot packing of every loop temporary flips to the original's (text -0x24, d -0x1c, f -0x14; type shares f's slot as
// in 1.00 and 1.01). The roundings now use the house FloatToInt helper (same bytes, no __asm in the body). A 1.00
// reconstruction of this body (bench: no 4.8 hack/b2/b3, `- 0.5`, char appends, `if (arcade) _itoa(n - firstArcade)`
// else `_itoa(n)`) matches 1.00 except the same prologue (lea esi) and a swapped dead-param slot (IV +8 vs +0xc), so
// the prologue is a source-shape problem present in both builds. ~200 compiles + permute.py 25 min: 30 n/loop/for/
// do-while/s-counter/++stageNo/prologue-decrement forms, arcade forms, float spellings, nested C_Str assigns,
// weight probes (extra b/type/t uses): the prologue never moved.
// 2026-12-04 (rung 10, ~150 compiles, nothing kept): the residual is register allocation, not schedule. Ours computes
// the IV start stageNo+1 straight into esi (the loop-top register of n, rallyNo dead after the R lea); the original
// (1.00 and 1.01) computes it into eax while esi still holds rallyNo, so its IV init precedes the R=(rallyNo*5+0x5f)*2
// hoist. Canonicalised away (preheader unchanged): 16 spellings of R, n/b3/hack operand forms, inline helpers for the
// name id and the itoa pair, R/rallyNo/stage locals inside or before the loop, b1-b3 decl orders, reference locals,
// unsigned n, prologue forms. Only CFG changes flip the order (no arcade branch, or the branch moved before n's itoa
// uses: IV init first, but R then takes esi and the body changes, 1650+ bytes); `R + stageNo + 1 + i` written in the
// call gives the 1.00-style IV-first preheader with an explicit esi reload but folds R into a second IV (1724).
// Explicit guard / stageNo++ / separate first-stage counters break i elimination (1750+).
// original: FUN_004470a0 (thiscall, ret 0xc; info.ini loader: per-stage strings)
// 2026-12-05 (math.h f-wrapper sweep): floorf: 25 -> 1440 bytes (size 2810); not kept.
// 2026-12-08 (iteration 65-71 levers, ~30 compiles, nothing kept): compare operands as locals (cur/rn/stage0/firstRally), earlier-branch named locals (NumberOfStages, rid, rallyDisp, arcade), own temps for nameBase/r5/nid, stageBase/slot copies, decrement order, ++i, operand swaps: prologue unchanged at 25 (3 insns); several (a1/a4/a8/a9/c5) 100-1900 worse.
// 2026-12-08 (c4, ~45 compiles, nothing kept): stageNo (the [ebp+0xc] home) as the loop variable (for-increment, top ++stageNo, pre-loop ++, copy n0): i elimination breaks, 1758-1963 bytes; per-iteration pointer locals at the loop top (all five string arrays / names only / captions only): 148 / 25 / 1777; rallyNo/stageNo/count re-stored after the loop to keep esi live: +25..+1989 bytes worse; `first = stageNo + 1` local before Config / before the loop / as loop bound, do-while, n-driven loop: 1775-2061; R as local, `1 + stageNo + i`, `n + R`: 49 / 25. The 3-insn prologue stays at 25.
// 2026-12-08 (rung 7, types, ~62 compiles, nothing kept): unsigned n/i/firstArcade/count/stageNo/rallyNo params and rally/stage/stageCount members, short/long i, i declared outside the loop, n written as i+stageNo+1 / 1+i+stageNo / stageNo+i+1, members (stage, rally) read instead of the params, --rallyNo/-= 1 forms, cached cur/firstStage/nStages locals, rallyNo*10+0xbe, i != count / i <= count-1 (25 / 27 / 31 bytes, or 1600-1970 when the IV changes); the 3-insn prologue (IV in esi vs eax) stays at 25.
// 2026-12-08 (rank.txt lever, ~40 compiles, nothing kept): stageNo copies (pre-decrement `first`, post-decrement s at function top / after Config / after path / in loop, `first` after firstArcade), stageNo left unmutated with members stage=stageNo-1 (2786-2789 bytes, 1965 worse), rallyNo copies rn/r0 for the ==0 test and the name id, loop copies k=i / m=n / cnt=count, n declared outside the loop, member-store orders (stage/rally/stageCount/decrement positions: 29-53 or 1683-1986), --x in the member stores: all canonicalise to the same 25 bytes or worse; the IV start stays in esi.
// 2026-12-13 (iteration 126, rung 3b, ~46 compiles, nothing kept): levers (i)/(j): folded second reads `(x ? x : x)` on stageNo/rallyNo/count/firstArcade/i at each use site and member store (n, b3, ==5, R, ==0, name id, itoa, rally/stage/stageCount stores): the preheader stays at 25 bytes / 3 insns when the fold is on a store or an unused site, and 1744-2010 bytes worse when it hits a loop use (IV changes); reference locals for rallyNo/stageNo, member reads (rally/stage/stageCount), hoisted `zero` bool (1981), firstArcade moved to the loop head, dead nn/sn temps: all 25 or much worse.
// 2026-12-13 (iteration 140, rung 3b, ~54 compiles, nothing kept): levers (s)/(t)/(p)/(q): extra initialised locals (zz/z1/pz), temp-reuse n forms (n+=i, i+1+stageNo, stageNo+(i+1), n=stageNo+i;n++), separate nn for b3, hoisted first/base/sn1 locals (1727-1812 worse), hoisted rallyNo==0 test and nested ifs, rn const copy, decrement/member-store order (29-53), count>i, do-while, section declared late, early return on count<=0: all 25 bytes / 3 insns or far worse; IV start stays in esi.
// 2026-12-14 (iteration 164, rung 3b, ~13 compiles, nothing kept): fresh angles: key declared per use (81 insns off), stageNames before/after the section string (137), stage/rally/stageCount members read instead of params (128/4/46), i declared outside the for, const n0 copy, firstArcade decrement split, rallyName after the GetInt calls (10), float len split decl, n = i + 1 + stageNo operand order: all 4 insns (the IV start stageNo+1 in esi instead of eax) or far worse. Original stores the IV to the stageNo home slot [ebp+0xc] from eax before the R lea; still a register-allocation difference.
// 2026-12-17 (iteration 250, ~6 compiles, nothing kept): the original stores the IV start stageNo+1 into the stageNo home slot [ebp+0xc] from eax (so the original's loop variable may share the parameter's slot); pre-loop `stageNo = first` with the loop using stageNo + i (2793 bytes, 1759 diff), a pointer-walked `std::string* pn = stageNames; ... pn++` (2827, 1795): worse; prologue stays at 25 bytes. The typed-container lever that fixed RasteriseObject (raw view -> typed members) has no counterpart here: the members already are std::string[3].
// 2026-12-22 (iteration 297, ~6 compiles, nothing kept): scheduling-window lever (NOTES iteration 296): commuted spellings before the loop (`GetText(rallyNo + 0xb5)`, `_itoa(1 + rallyNo, ..)`, `n = i + stageNo + 1`) and `firstArcade--` as its own statement: 25, preheader unchanged. Probes (removed): 1-6 extra global stores at the function top shift every later instruction by 1-6, yet the preheader keeps R first and the IV start in esi, so no instruction-count window reaches it: R-before-IV is fixed before scheduling (register allocation already sees rallyNo dead at the IV start).
// 2026-12-22 (iteration 306, traced, 212 variants, nothing kept): the loop pass puts every hoisted expression before every start value it makes, so the original has
// stageNo + 1 evaluated between the guard and the loop (live into it), or R not hoisted by that pass, while i is still replaced by number + (-1 - stageNo). No form found.
void ServiceMenu::Init(int rallyNo, int stageNo, int count)
{
    stageCount = count;
    rallyNo--;
    stageNo--;
    rally = rallyNo;
    stage = stageNo;
    Config config;
    config.Define(DAT_004f9d68, 0x42);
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
        int n = stageNo + 1 + i;
        stageNames[i] = GetText((rallyNo * 5 + 0x5f) * 2 + n);
        std::string section("Stage");
        if (DAT_00501458) {
            n -= firstArcade;
            _itoa(n, b1, 10);
            _itoa(n, b2, 10);
        } else {
            _itoa(n, b1, 10);
            _itoa(n, b2, 10);
        }
        _itoa(stageNo + 1 + i, b3, 10);
        section += b3;
        std::string key;
        stageCaptions[i] = GetText(0x1b);
        stageCaptions[i] += ' ';
        stageCaptions[i] += b2;
        key = section + "Length";
        float len = config.GetFloat(key.c_str());
        if (rallyNo == 0 && stageNo + i == 5) {
            len = 4.8f;
        }
        if (DAT_00501300[0]) {
            len *= 0.6213712f;
        }
        double d = len;
        int whole = FloatToInt((float)floor(d));
        double fr = d - floor(d);
        int tenth = FloatToInt((float)(fr * 10.0));
        char text[5] = "0.0 ";
        text[0] = "0123456789"[whole];
        text[2] = "0123456789"[tenth];
        stageLengths[i] = text;
        if (DAT_00501300[0]) {
            stageLengths[i] += GetText(0xf);
        } else {
            stageLengths[i] += GetText(0xe);
        }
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
        ((C_Str*)&stageSurfaces[i])->AssignOut(DAT_005070b0);
        if (amount1 > 0) {
            _itoa(amount1, b2, 10);
            ((C_Str*)&stageSurfaces[i])->AssignInline(b2);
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

// Car damage fields the screen reads (Car+0x1c74c.., see unk_46a8a0.h).
#define SMD_CARF(car, off) (*(float*)((BYTE*)(car) + (off)))

// FUNCTION: RALLYTROPHY 0x447c70
int ServiceMenu::Run(MenuGame* game, int playerIndex, Car* car)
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
            car->ResetZone1();
        }
        if (repair[2]) {
            car->ResetZone2();
        }
        if (repair[3]) {
            car->ResetZone3();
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
    HudPoint mouse;
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    int picked = 0;
    DAT_0056b0bc->ClearKeys();
    BuildRects();
    int first = 1;
    int wait = 0;
    while (PumpMessages(wait) && !done && !picked) {
        int hit;
        if (DAT_00501454) {
            DAT_00501450->ServiceNetwork();
        }
        mouse = *(HudPoint*)&DAT_0057ba00;
        m_game->Update();
        if (first) {
            first = 0;
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            hit = HitTest(mouse, 0, 5);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (!DAT_0056b0ac->m_active) {
            wait = (int)DAT_0056b0ac;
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
                if (DAT_0057ba20) {
                    DAT_0057ba20 = 0;
                    DAT_0057ba24 = 0;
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
                    if (DAT_0057ba20) {
                        DAT_0057ba20 = 0;
                        DAT_0057ba24 = 0;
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
                    if (DAT_0057ba20) {
                        DAT_0057ba20 = 0;
                        DAT_0057ba24 = 0;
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
                    if (DAT_0057ba20) {
                        DAT_0057ba20 = 0;
                        DAT_0057ba24 = 0;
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
                    if (DAT_0057ba20) {
                        DAT_0057ba20 = 0;
                        DAT_0057ba24 = 0;
                        activate = 1;
                    }
                }
            }
        }
        if (DAT_0057ba28[VK_ESCAPE]) {
            back = 1;
        }
        if (DAT_0057ba28[VK_RETURN]) {
            activate = 1;
        }
        if (DAT_0057ba28[VK_DOWN]) {
            vert = 1;
        }
        if (DAT_0057ba28[VK_UP]) {
            vert--;
        }
        if (DAT_0057ba28[VK_LEFT]) {
            horiz = -1;
        }
        if (DAT_0057ba28[VK_RIGHT]) {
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
                DAT_0056b0c0->SetPosition((Vec2*)&SME_WarpPoint(cx * DAT_0056aea8, cy * DAT_0056aeac));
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
                DAT_0056b0c0->SetPosition((Vec2*)&SME_WarpPoint(cx * DAT_0056aea8, cy * DAT_0056aeac));
                mode = 1;
            }
        } else if (activate) {
            if (mode == 0) {
                switch (m_selected) {
                case 3:
                    m_game->slots.Run(m_game);
                    DAT_0056b0bc->ClearKeys();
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
                    DAT_0056b0c0->SetPosition((Vec2*)&SME_WarpPoint(cx * DAT_0056aea8, cy * DAT_0056aeac));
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
                        DAT_0056b0c0->SetPosition(
                            (Vec2*)&SME_WarpPoint(cx * DAT_0056aea8, (SMD_TUNEY + 16.0f) * DAT_0056aeac));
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
                    DAT_0056b0c0->SetPosition((Vec2*)&SME_WarpPoint(cx * DAT_0056aea8, cy * DAT_0056aeac));
                }
            }
        } else if (vert) {
            if (mode == 0) {
                m_game->Play(0);
                int hidden;
                int career = DAT_00501464;
                int net = DAT_00501454;
                for (;;) {
                    hidden = 0;
                    m_selected += vert;
                    if (m_selected < 0) {
                        m_selected = 5;
                    } else if (m_selected > 5) {
                        m_selected = 0;
                    }
                    if (DAT_00501458 && !DAT_00501454 && (m_selected == 1 || m_selected == 2)) {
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
                    if (net && m_selected == 2 && !DAT_0050145c) {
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
                DAT_0056b0c0->SetPosition((Vec2*)&SME_WarpPoint(cx * sx, cy * sy));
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
                    DAT_0056b0c0->SetPosition((Vec2*)&SME_WarpPoint(cx * DAT_0056aea8, cy * DAT_0056aeac));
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
                    DAT_0056b0c0->SetPosition((Vec2*)&SME_WarpPoint(cx * DAT_0056aea8, cy * DAT_0056aeac));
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
                    DAT_0056b0c0->SetPosition((Vec2*)&SME_WarpPoint(cx * DAT_0056aea8, cy * DAT_0056aeac));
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
                    DAT_0056b0c0->SetPosition(
                        (Vec2*)&SME_WarpPoint(cx * DAT_0056aea8, (SMD_TUNEY + 16.0f) * DAT_0056aeac));
                }
            }
        }
        if (mode == 2) {
            float x = DAT_0057ba00;
            float lo = SMD_TUNEX * DAT_0056aea8;
            if (x < lo) {
                x = lo;
            } else {
                float hi = (SMD_TUNEX + 400.0f) * DAT_0056aea8;
                if (x > hi) {
                    x = hi;
                }
            }
            float y = (SMD_TUNEY + 16.0f) * DAT_0056aeac;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DAT_0056b0c0->SetPosition((Vec2*)&SME_WarpPoint(x, y));
        }
        RecalcTimeLeft();
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
        Slot3(0);
#endif
        Draw(0);
        DAT_0056b0bc->ClearKeys();
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
    }
    DeleteItemRects();
    int r = m_selected;
    if (done || DAT_0057b9f4) {
        r = -1;
        m_game->Play(2);
    }
    return r;
}

struct SMF_Rally { std::string a[12]; std::string b[12]; std::string c[12]; BYTE gap[0x24f-0x240]; BYTE flag[1512-0x24f]; };
// FUNCTION: RALLYTROPHY 0x448f80
// original: FUN_00448f80 (page 0 of ServiceMenu::Slot3)
// String table reached as ((Rally*)(game + 0x39a4))[rally1].a[stage1] (keeps 0x39a4 out of the lea); SMF_Str dtor
// re-reads ptr[-1] per use. Page 0 of ServiceMenu::Slot3.
// History: analysis/history/unk_445e80.md
void ServiceMenu::DrawInfo()
{
    SMF_Str unused;
    float x = DAT_0056aea8 * 339.0f;
    WrappedGlyphFont* text = m_game->smallText;
    float y = DAT_0056aeac * 262.0f;
    HudPoint uv[4];
    HudPoint pos[4];
    Color color;
    if (mode > 0) {
        int i;
        for (i = 0; i < stageCount; i++) {
            bool selected = (stageRow == i);
            if (selected) {
                pos[0].x = pos[3].x = DAT_0056aea8 * 602.0f;
                uv[0].x = uv[3].x = 0.0f;
                uv[1].x = uv[2].x = 1.0f;
                uv[0].y = uv[1].y = 0.0f;
                uv[2].y = uv[3].y = 1.0f;
                pos[1].x = pos[2].x = DAT_0056aea8 * 1001.0f;
                color.value = 0xffffffff;
                pos[0].y = pos[1].y = DAT_0056aeac * 239.0f;
                pos[2].y = pos[3].y = DAT_0056aeac * 551.0f;
                DAT_0056b0ac->vf35(&stageSprites[i]);
                // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
                DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
                color.value = DAT_00508c0c;
            } else {
                color.value = DAT_00508c04;
            }
            text->color.value = color.value;
            text->Print(DAT_0056b0ac, x, y, stageCaptions[i].c_str(), 0, 1.0f, 1.0f);
            y = DAT_0056aeac * 42.0f + y;
        }
        int sel = stageRow;
        y = DAT_0056aeac * 212.0f;
        x = DAT_0056aea8 * 785.0f;
        x = x - text->GetWidth(stageTimes[sel].c_str(), 0);
        color.value = 0xff000000;
        text->color.value = color.value;
        text->Print(DAT_0056b0ac, x, y, stageTimes[sel].c_str(), 0, 1.0f, 1.0f);
        x = DAT_0056aea8 * 985.0f;
        x = x - text->GetWidth(stageLengths[sel].c_str(), 0);
        text->Print(DAT_0056b0ac, x, y, stageLengths[sel].c_str(), 0, 1.0f, 1.0f);
        y = DAT_0056aeac * 550.0f;
        x = DAT_0056aea8 * 608.0f;
        text->Print(DAT_0056b0ac, x, y, GetText(0xfe), 0, 1.0f, 1.0f);
        x = DAT_0056aea8 * 999.0f - text->GetWidth(GetText(0xf9), 0);
        text->Print(DAT_0056b0ac, x, y, GetText(0xf9), 0, 1.0f, 1.0f);
        y = DAT_0056aeac * 200.0f;
        text = m_game->rankText;
        x = DAT_0056aea8 * 601.0f;
        text->color.value = 0xff000000;
        text->Print(DAT_0056b0ac, x, y, GetText(0x72), 0, 1.0f, 1.0f);
        x = DAT_0056aea8 * 806.0f;
        text->Print(DAT_0056b0ac, x, y, GetText(0xfa), 0, 1.0f, 1.0f);
        y = DAT_0056aeac * 580.0f;
        x = DAT_0056aea8 * 613.0f;
        text->Print(DAT_0056b0ac, x, y, stageSurfaces[sel].c_str(), 0, 1.0f, 1.0f);
        x = DAT_0056aea8 * 995.0f - text->GetWidth(stageNames[sel].c_str(), 0);
        text->Print(DAT_0056b0ac, x, y, stageNames[sel].c_str(), 0, 1.0f, 1.0f);
        x = DAT_0056aea8 * 613.0f;
        int rally1 = rally + 1;
        y = DAT_0056aeac * 620.0f;
        int stage1 = stage + sel + 1;
        text->Print(DAT_0056b0ac, x, y, GetText(0xff), 0, 1.0f, 1.0f);
        y = DAT_0056aeac * 15.0f + y;
        
        x = DAT_0056aea8 * 32.0f + x;
        text->Print(DAT_0056b0ac, x, y, ((SMF_Rally*)((BYTE*)DAT_0056b0c8 + 0x39a4))[rally1].a[stage1].c_str(), 0, 1.0f, 1.0f);
        y = DAT_0056aeac * 15.0f + y;
        text->Print(DAT_0056b0ac, x, y, ((SMF_Rally*)((BYTE*)DAT_0056b0c8 + 0x39a4))[rally1].c[stage1].c_str(), 0, 1.0f, 1.0f);
        y = DAT_0056aeac * 15.0f + y;
        text->Print(DAT_0056b0ac, x, y, GetText(0x138 + *((BYTE*)DAT_0056b0c8 + rally1 * 1512 + stage1 + 0x3bf3)),
                    0, 1.0f, 1.0f);
        std::string& extra = ((SMF_Rally*)((BYTE*)DAT_0056b0c8 + 0x39a4))[rally1].b[stage1];
        if (extra.size() > 0) {
            y = DAT_0056aeac * 30.0f + y;
            x = x - DAT_0056aea8 * 32.0f;
            text->Print(DAT_0056b0ac, x, y, GetText(0x100), 0, 1.0f, 1.0f);
            y = DAT_0056aeac * 15.0f + y;
            x = DAT_0056aea8 * 32.0f + x;
            text->Print(DAT_0056b0ac, x, y, extra.c_str(), 0, 1.0f, 1.0f);
        }
    } else {
        pos[0].x = pos[3].x = DAT_0056aea8 * 602.0f;
        uv[0].x = uv[3].x = 0.0f;
        uv[1].x = uv[2].x = 1.0f;
        uv[0].y = uv[1].y = 0.0f;
        uv[2].y = uv[3].y = 1.0f;
        pos[1].x = pos[2].x = DAT_0056aea8 * 1001.0f;
        color.value = 0xffffffff;
        pos[0].y = pos[1].y = DAT_0056aeac * 239.0f;
        pos[2].y = pos[3].y = DAT_0056aeac * 551.0f;
        DAT_0056b0ac->vf35(&infoMap);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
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
// History: analysis/history/unk_445e80.md
void ServiceMenu::DrawTune()
{
    std::string unused;
    WrappedGlyphFont* lil = m_game->smallText;
    float x = DAT_0056aea8 * 339.0f;
    float y = DAT_0056aeac * 262.0f;
    HudPoint uv[4];
    HudPoint pos[4];
    Color color(0xFFFFFFFF);
    char buf[32];
    int i;
    uv[0].x = uv[3].x = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].x = pos[3].x = DAT_0056aea8 * 684.0f;
    pos[1].x = pos[2].x = DAT_0056aea8 * 943.0f;
    pos[0].y = pos[1].y = DAT_0056aeac * 266.0f;
    pos[2].y = pos[3].y = DAT_0056aeac * 522.0f;
    if (mode > 0) {
        static const int G_names[5] = { 126, 127, 128, 129, 130 };
        static const int G_icon[5] = { 0, 2, 6, 5, 7 };
        static const int G_values[5] = { 135, 136, 137, 138, 139 };
        static const int G_left[5] = { 0, 140, 142, 144, 146 };
        static const int G_right[5] = { 0, 141, 143, 145, 147 };
        color = Color(0xFFFFFFFF);
        DAT_0056b0ac->vf35(&partSprites[G_icon[tuneRow]]);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        for (i = 0; i < 5; i++) {
            bool selected = tuneRow == i;
            color.value = selected ? DAT_00508c0c : DAT_00508c04;
            lil->color.value = color.value;
            lil->Print(DAT_0056b0ac, x, y, GetText(G_names[i]), 0, 1.0f, 1.0f);
            y = DAT_0056aeac * 42.0f + y;
        }
        DAT_0056b0ac->vf35(&damageIcons);
        color = Color(0xFFFFFFFF);
        x = DAT_0056aea8 * 601.0f;
        y = DAT_0056aeac * 248.0f;
        for (i = 0; i < 5; i++) {
            if (tune[i] != tuneOrig[i]) {
                pos[0].x = pos[3].x = x;
                pos[0].y = pos[1].y = y;
                pos[1].x = pos[2].x = DAT_0056aea8 * 32.0f + x;
                pos[2].y = pos[3].y = DAT_0056aeac * 65.0f + y;
                uv[0].x = uv[3].x = 0.0f;
                uv[0].y = uv[1].y = 0.0f;
                uv[1].x = uv[2].x = 0.5f;
                uv[2].y = uv[3].y = 0.5f;
                // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
                DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
            }
            y = DAT_0056aeac * 42.0f + y;
        }
        x = DAT_0056aea8 * 600.0f;
        y = DAT_0056aeac * 551.0f;
        pos[0].x = pos[3].x = x;
        pos[0].y = pos[1].y = y;
        pos[1].x = pos[2].x = DAT_0056aea8 * 402.0f + x;
        pos[2].y = pos[3].y = DAT_0056aeac * 22.0f + y;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.0f;
        uv[1].x = uv[2].x = 0.779296875f;
        uv[2].y = uv[3].y = 0.28125f;
        DAT_0056b0ac->vf35(&damageBar);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[3].x = x - DAT_0056aea8;
        pos[0].y = pos[1].y = y;
        pos[1].x = pos[2].x = DAT_0056aea8 * 403.0f + x;
        pos[2].y = pos[3].y = DAT_0056aeac * 32.0f + y;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.5f;
        uv[1].x = uv[2].x = 0.787109375f;
        uv[2].y = uv[3].y = 1.0f;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        // selector marker for the original tuning
        x = ((float)tuneOrig[tuneRow] * 80.0f + 601.0f) * DAT_0056aea8;
        y = DAT_0056aeac * 551.0f;
        pos[0].x = pos[3].x = x;
        pos[0].y = pos[1].y = y;
        pos[1].x = pos[2].x = DAT_0056aea8 * 128.0f + x;
        pos[2].y = pos[3].y = DAT_0056aeac * 35.0f + y;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.0f;
        uv[1].x = uv[2].x = 0.5f;
        uv[2].y = uv[3].y = 0.5f;
        DAT_0056b0ac->vf35(&tuneSelectors);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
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
        x = ((float)tune[row] * 80.0f + 601.0f) * DAT_0056aea8;
        y = DAT_0056aeac * 551.0f;
        pos[0].x = pos[3].x = x;
        pos[0].y = pos[1].y = y;
        pos[1].x = pos[2].x = DAT_0056aea8 * 128.0f + x;
        pos[2].y = pos[3].y = DAT_0056aeac * 35.0f + y;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        WrappedGlyphFont* bigText = m_game->rankText;
        y = DAT_0056aeac * 580.0f;
        color.value = 0xFF000000;
        bigText->color.value = color.value;
        if (tuneRow == 0) {
            for (i = 0; i < 5; i++) {
                x = ((float)i * 80.0f + 641.0f) * DAT_0056aea8;
                const char* text = GetText(G_values[i]);
                float half = bigText->GetWidth(text, 0) * 0.5f;
                bigText->Print(DAT_0056b0ac, x - half, y, text, 0, 1.0f, 1.0f);
            }
        } else {
            const char* left = GetText(G_left[tuneRow]);
            const char* right = GetText(G_right[tuneRow]);
            bigText->Print(DAT_0056b0ac, DAT_0056aea8 * 617.0f, y, left, 0, 1.0f, 1.0f);
            x = DAT_0056aea8 * 985.0f - bigText->GetWidth(right, 0);
            bigText->Print(DAT_0056b0ac, x, y, right, 0, 1.0f, 1.0f);
        }
        lil->scaleX = DAT_0056aea8 * 0.75f;
        lil->scaleY = DAT_0056aeac * 0.75f;
        lil->SetColorObj(Color(DAT_00508c04));
        x = DAT_0056aea8 * 804.0f;
        y = DAT_0056aeac * 192.0f;
        lil->Print(DAT_0056b0ac, x, y, GetText(0x73), 0, 1.0f, 1.0f);
        x = DAT_0056aea8 * 604.0f;
        lil->Print(DAT_0056b0ac, x, y, GetText(0x77), 0, 1.0f, 1.0f);
        lil->SetColorObj(Color(DAT_00508c04));
        int cost = tuneTime[row];
        lil->scaleX = DAT_0056aea8 * 1.5f;
        lil->scaleY = DAT_0056aeac * 1.5f;
        itoa(cost, buf, 10);
        y = DAT_0056aeac * 200.0f;
        x = DAT_0056aea8 * 785.0f;
        x = x - lil->GetWidth(buf, 0);
        lil->Print(DAT_0056b0ac, x, y, buf, 0, 1.0f, 1.0f);
        itoa(timeLeft, buf, 10);
        x = DAT_0056aea8 * 985.0f;
        x = x - lil->GetWidth(buf, 0);
        if (timeLeft < cost && tune[row] == tuneOrig[row]) {
            lil->SetColor(ColorArg(0xFFD14A4F));
        } else {
            lil->SetColorObj(Color(DAT_00508c04));
        }
        lil->Print(DAT_0056b0ac, x, y, buf, 0, 1.0f, 1.0f);
        lil->SetScale(DAT_0056aea8, DAT_0056aeac);
        lil->SetColorObj(Color(DAT_00508c04));
        bigText->wrapping = 1;
        x = DAT_0056aea8 * 608.0f;
        y = DAT_0056aeac * 606.0f;
        bigText->wrapLineHeight = (float)bigText->lineHeight * DAT_0056aeac;
        bigText->wrapWidth = DAT_0056aea8 * 387.0f;
        switch (row) {
        case 0:
            bigText->Print(DAT_0056b0ac, x, y, GetText(393), 0, 1.0f, 1.0f);
            break;
        case 1:
            bigText->Print(DAT_0056b0ac, x, y, GetText(390), 0, 1.0f, 1.0f);
            break;
        case 2:
            bigText->Print(DAT_0056b0ac, x, y, GetText(396), 0, 1.0f, 1.0f);
            break;
        case 3:
            bigText->Print(DAT_0056b0ac, x, y, GetText(400), 0, 1.0f, 1.0f);
            break;
        case 4:
            bigText->Print(DAT_0056b0ac, x, y, GetText(404), 0, 1.0f, 1.0f);
            break;
        }
        bigText->wrapping = 0;
    } else {
        color = Color(0xFFFFFFFF);
        DAT_0056b0ac->vf35(&tuneSprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
    }
}

// FUNCTION: RALLYTROPHY 0x44a420
// Exact since iteration 127: the first bar quad's pos[0].y store is volatile, so VC6 keeps it after the uv[2].x fst like the original.
// original: FUN_0044a420 (page 2 of Draw)
// History: analysis/history/unk_445e80.md
void ServiceMenu::DrawRepair()
{
    WrappedGlyphFont* text = m_game->smallText;
    float x = DAT_0056aea8 * 339.0f;
    float y = DAT_0056aeac * 262.0f;
    HudPoint uv[4];
    HudPoint pos[4];
    Color col;
    char buf[32];
    pos[0].x = pos[3].x = DAT_0056aea8 * 684.0f;
    uv[0].x = uv[3].x = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[1].x = pos[2].x = DAT_0056aea8 * 943.0f;
    pos[0].y = pos[1].y = DAT_0056aeac * 266.0f;
    pos[2].y = pos[3].y = DAT_0056aeac * 522.0f;
    if (mode > 0) {
        int i;
        col.value = -1;
        DAT_0056b0ac->vf35(&partSprites[SMH_PartSprite[repairRow]]);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
        for (i = 0; i < 7; i++) {
            bool selected = (repairRow == i);
            col.value = selected ? DAT_00508c0c : DAT_00508c04;
            text->color.value = col.value;
            text->Print(DAT_0056b0ac, x, y, GetText(SMH_PartText[i]), 0, 1.0f, 1.0f);
            y = DAT_0056aeac * 42.0f + y;
        }
        DAT_0056b0ac->vf35(&damageIcons);
        x = DAT_0056aea8 * 601.0f;
        col.value = -1;
        y = DAT_0056aeac * 248.0f;
        for (i = 0; i < 7; i++) {
            if (damage[i] > 0.0f) {
                pos[0].x = pos[3].x = x;
                pos[1].x = pos[2].x = DAT_0056aea8 * 32.0f + x;
                pos[0].y = pos[1].y = y;
                pos[2].y = pos[3].y = DAT_0056aeac * 65.0f + y;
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
                DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
            }
            y = DAT_0056aeac * 42.0f + y;
        }
        float d = damage[repairRow];
        if (repair[repairRow]) {
            d = 0.0f;
        }
        x = DAT_0056aea8 * 600.0f;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.0f;
        uv[2].y = uv[3].y = 0.28125f;
        y = DAT_0056aeac * 551.0f;
        pos[0].x = pos[3].x = x;
        pos[1].y = y;
        uv[2].x = d * 0.779296875f;
        *(volatile float*)&pos[0].y = y; // fakematch: volatile store keeps this copy behind the uv[2].x fst, as in the original
        uv[1].x = d * 0.779296875f;
        pos[1].x = pos[2].x = (d * DAT_0056aea8) * 402.0f + x;
        pos[2].y = pos[3].y = DAT_0056aeac * 22.0f + y;
        DAT_0056b0ac->vf35(&damageBar);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
        pos[0].x = pos[3].x = x - DAT_0056aea8;
        pos[0].y = pos[1].y = y;
        uv[0].x = uv[3].x = 0.0f;
        uv[0].y = uv[1].y = 0.5f;
        uv[1].x = uv[2].x = 0.787109375f;
        uv[2].y = uv[3].y = 1.0f;
        pos[1].x = pos[2].x = DAT_0056aea8 * 403.0f + x;
        pos[2].y = pos[3].y = DAT_0056aeac * 32.0f + y;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
        col.value = 0xff000000;
        WrappedGlyphFont* text2 = m_game->rankText;
        y = DAT_0056aeac * 580.0f;
        text2->color.value = col.value;
        x = DAT_0056aea8 * 607.0f;
        text2->Print(DAT_0056b0ac, x, y, "0%", 0, 1.0f, 1.0f);
        x = DAT_0056aea8 * 995.0f - text2->GetWidth("100%", 0);
        text2->Print(DAT_0056b0ac, x, y, "100%", 0, 1.0f, 1.0f);
        x = DAT_0056aea8 * 801.0f - text2->GetWidth(GetText(0x74), 0) * 0.5f;
        text2->Print(DAT_0056b0ac, x, y, GetText(0x74), 0, 1.0f, 1.0f);
        text->scaleX = DAT_0056aea8 * 0.75f;
        text->scaleY = DAT_0056aeac * 0.75f;
        x = DAT_0056aea8 * 804.0f;
        y = DAT_0056aeac * 192.0f;
        text->SetColorObj(Color(DAT_00508c04));
        text->Print(DAT_0056b0ac, x, y, GetText(0x73), 0, 1.0f, 1.0f);
        x = DAT_0056aea8 * 604.0f;
        text->Print(DAT_0056b0ac, x, y, GetText(0x76), 0, 1.0f, 1.0f);
        text->scaleX = DAT_0056aea8 * 1.5f;
        text->scaleY = DAT_0056aeac * 1.5f;
        text->SetColorObj(Color(DAT_00508c04));
        int cost = repairTime[repairRow];
        itoa(cost, buf, 10);
        y = DAT_0056aeac * 200.0f;
        x = DAT_0056aea8 * 785.0f;
        x -= text->GetWidth(buf, 0);
        text->Print(DAT_0056b0ac, x, y, buf, 0, 1.0f, 1.0f);
        int left = timeLeft;
        if (left < cost && !repair[repairRow]) {
            text->SetColor(ColorArg(0xffd14a4f));
        } else {
            text->SetColorObj(Color(DAT_00508c04));
        }
        itoa(left, buf, 10);
        x = DAT_0056aea8 * 985.0f;
        x -= text->GetWidth(buf, 0);
        text->Print(DAT_0056b0ac, x, y, buf, 0, 1.0f, 1.0f);
        text->SetScale(DAT_0056aea8, DAT_0056aeac);
        text->SetColorObj(Color(DAT_00508c04));
    } else {
        col.value = -1;
        DAT_0056b0ac->vf35(&repairSprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);`: commit f85f30c).
        DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, col, 1.0f, 1.0f);
    }
}

// FUNCTION: RALLYTROPHY 0x44acf0
// Evidence: ev_6fc0b140bd6335fa62960afcee5a4cf1fbfee81964a056e964e6bfc884dfecfb.
// Color lifetime and UV store order preserve the target instruction schedule.
void ServiceMenu::DrawSavePage()
{
    HudPoint pos[4];
    HudPoint uv[4];
    Color white;
    uv[0].x = uv[3].x = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].x = pos[3].x = DAT_0056aea8 * 684.0f;
    pos[1].x = pos[2].x = DAT_0056aea8 * 943.0f;
    pos[0].y = pos[1].y = DAT_0056aeac * 266.0f;
    pos[2].y = pos[3].y = DAT_0056aeac * 522.0f;
    white.value = -1;
    DAT_0056b0ac->vf35(&loadSprite);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x44ae60
// Evidence: ev_a8f6e0372fbee2ac1dccb990627abad0c70a0937029c31261834cc13f03597b4.
// Color lifetime and UV store order preserve the target instruction schedule.
void ServiceMenu::DrawContinuePage()
{
    HudPoint pos[4];
    HudPoint uv[4];
    Color white;
    uv[0].x = uv[3].x = 0.0f;
    uv[1].x = uv[2].x = 1.0f;
    uv[0].y = uv[1].y = 0.0f;
    uv[2].y = uv[3].y = 1.0f;
    pos[0].x = pos[3].x = DAT_0056aea8 * 684.0f;
    pos[1].x = pos[2].x = DAT_0056aea8 * 943.0f;
    pos[0].y = pos[1].y = DAT_0056aeac * 266.0f;
    pos[2].y = pos[3].y = DAT_0056aeac * 522.0f;
    white.value = -1;
    DAT_0056b0ac->vf35(&startRace);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);`: commit f85f30c).
    DAT_0056b0ac->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, white, 1.0f, 1.0f);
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
    Pair a;
    HudPoint b;
    top = SMD_TOP - 10.0f;
    n = 0;
    shift = 0;
    for (i = 0; i < 5; i++) {
        b.x = SMD_TABX + 260.0f;
        a.x = SMD_TABX;
        a.y = i * SMD_PITCH + shift + top;
        b.y = (i + 1) * SMD_PITCH + shift + top;
        rect = (UIRect*)new A_Rect(a, b);
        if (((i == 1 || i == 2) && DAT_00501458 && !DAT_00501454) || ((DAT_00501464 || DAT_00501454) && i == 3) ||
            (DAT_00501454 && i == 2 && !DAT_0050145c) || (i == 2 && (DAT_00501464 == 3 || DAT_00501464 == 2))) {
            rect->enabled = 0;
            shift -= SMD_PITCH;
        }
        m_items.push_back(rect);
        n++;
    }
    b.x = SMD_TABX + 420.0f;
    a.x = SMD_TABX;
    a.y = 607.0f;
    b.y = SMD_PITCH * 607.0f;
    rect = (UIRect*)new A_Rect(a, b);
    m_items.push_back(rect);
    n++;
    rowRectFirst = n;
    i = 0;
    n += 7;
    for (; i < 7; i++) {
        b.x = SMD_ROWX + 240.0f;
        a.x = SMD_ROWX;
        a.y = i * SMD_PITCH + top;
        b.y = (i + 1) * SMD_PITCH + top;
        rect = (UIRect*)new A_Rect(a, b);
        m_items.push_back(rect);
    }
    tuneRectFirst = n;
    for (i = 0; i < 5; i++) {
        a.x = i * 80.8f + SMD_TUNEX;
        a.y = SMD_TUNEY;
        b.x = (i + 1) * 80.8f + SMD_TUNEX;
        b.y = SMD_TUNEY + 32.0f;
        rect = (UIRect*)new A_Rect(a, b);
        std::vector<UIRect*>& v = m_items;
        v.insert(v.end(), rect);
    }
}

// FUNCTION: RALLYTROPHY 0x44b510
// original: FUN_0044b510 (vtable slot 3, Draw; the jump table 0x44b8e8 is its switch)
// Inline SetColorObj(Color(...)) for both title colours, `rally + 0xb5` written twice, inline SetScale for the 0.75
// block. ONE x variable for the rally title and the item list (its lifetime decides which stack slot the title
// temporaries share). Vtable slot 3 (Draw); the jump table 0x44b8e8 is its switch.
// History: analysis/history/unk_445e80.md
// 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1) (previous line `void ServiceMenu::Slot3(int skipPresent)`: commit bf7c959).
void ServiceMenu::Draw(int skipPresent)
{
    WrappedGlyphFont* text = m_game->smallText;
    if (DAT_0056b0ac->BeginScene()) {
        DAT_0056b0ac->vf38(0);
        overlay->Draw(DAT_0056b0ac, 0);
        text->scaleX = DAT_0056aea8 * 2.0f;
        text->SetColorObj(Color(DAT_00508bfc));
        text->scaleY = DAT_0056aeac * 2.0f;
        text->Print(DAT_0056b0ac, SMI_TITLEX * DAT_0056aea8, SMI_TITLEY * DAT_0056aeac, GetText(0x75), 0, 1.0f,
                    1.0f);
        text->scaleX = DAT_0056aea8 * 3.0f;
        text->SetColorObj(Color(DAT_00508bfc));
        text->scaleY = DAT_0056aeac * 3.0f;
        float x = DAT_0056b0ac->GetWidth() * 0.5f - text->GetWidth(GetText(rally + 0xb5), 0) * 0.5f;
        text->Print(DAT_0056b0ac, x, SMI_RALLYY * DAT_0056aeac, GetText(rally + 0xb5), 0, 1.0f, 1.0f);
        text->SetScale(DAT_0056aea8, DAT_0056aeac);
        x = DAT_0056aea8 * 54.0f;
        float y = DAT_0056aeac * 262.0f;
        for (int i = 0; i < 6; i++) {
            int f464 = DAT_00501464;
            if (DAT_00501458 && !DAT_00501454 && (i == 1 || i == 2)) {
                continue;
            }
            if (f464 || DAT_00501454) {
                if (i == 3) {
                    continue;
                }
                if (DAT_00501454 && i == 2 && !DAT_0050145c) {
                    continue;
                }
                if ((DAT_00501464 == 3 || DAT_00501464 == 2) && i == 2) {
                    continue;
                }
            }
            if (i == 5) {
                y = DAT_0056aeac * 610.0f;
            }
            Color col;
            bool selected = m_selected == i;
            col.value = selected ? DAT_00508c0c : DAT_00508c04;
            text->color.value = col.value;
            text->Print(DAT_0056b0ac, x, y, GetText(DAT_004f9ca8[i]), 0, 1.0f, 1.0f);
            y = DAT_0056aeac * 42.0f + y;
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
        if (DAT_00501334 > 1) {
            text->SetScale(DAT_0056aea8 * 0.75f, DAT_0056aeac * 0.75f);
            text->color.value = 0x99000000;
            text->Printf(DAT_0056b0ac, DAT_0056aea8 * 58.0f, DAT_0056aeac * 184.0f, "%s %i: %s", GetText(0x94),
                         player + 1, DAT_00501338[player]);
            text->SetScale(DAT_0056aea8, DAT_0056aeac);
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*DAT_0056b0c0->GetPosition());
        DAT_0056b0ac->EndScene();
        if (skipPresent != 1) {
            DAT_0056b0ac->Present();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x44b900
// SYMBOL: _$E23
typedef void Generated_44b900();

// FUNCTION: RALLYTROPHY 0x44b920
// SYMBOL: _$E22
typedef void Generated_44b920();
