// Winmain module, first translation unit: static initialisers (0x4a1760..0x4a1810) and two helpers.
// 2026-12-14 (TU split, iteration 172): the merged winmain.cpp held three original TUs, cut at the ctype<wchar_t>::id initialiser pairs
// (tools/tu/boundary_map.py): 0x4a1760..0x4a19b0 (pair 0x4a19b0: winmain_preinit.cpp), 0x4a19f0..0x4a49b0 (pair 0x4a4a80: this file) and 0x4a4ae0
// (winmain_init.cpp, same segment as file.cpp/import_thunks.cpp, after the empty pair 0x4a4ab0). The interleave that justified the merge was only
// the static-initialiser stubs, which the linker places per TU: the globals they initialise (Zeroed403190, ScenePoint, ParticlePool) belong to
// the first TU, the iostream statics and the adapter array to the second.
// Compiler-generated static initialisers of the WinMain module (0x4a1760-0x4a1ac0): each global with a constructor
// and destructor gives a wrapper (ctor call + atexit registration), the constructor thunk, the atexit registration
// and the destructor thunk. The functions are bound to the generated symbols below.
#include "rallytrophy.h"

#include "scene_object.h"
#include "hash_map.h"
#include "race.h"
#include "car_particles.h"
#include "car_input.h"           // InputExponents

// 2026-12-19 (iteration 275): Zeroed403190 is DebugOverlay (previous line `Zeroed403190 DAT_0056aeb0;`: commit 495f1c4).
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
int g_frameLimiterReady;  // 0x56b0f4
int g_frameLimitOvershoot;  // 0x56b0f0
int g_frameLimitDebt;  // 0x56b0ec
unsigned char g_productKeyBlob[20];  // 0x56b0d8
int g_raceLoopTime;  // 0x56b0d0
HWND g_gameWindow;  // 0x56b0cc
Game* g_game;  // 0x56b0c8
CommandLine* g_commandLine;  // 0x56b0c4
MouseInput* g_mouseInput;  // 0x56b0c0
KeyboardInput* g_keyboardInput;  // 0x56b0bc
NetSession* g_netSession;  // 0x56b0b8
ControllerInput* g_controllerInput;  // 0x56b0b4
SoundSystem* g_soundSystem;  // 0x56b0b0
RenderDevice* g_renderDevice;  // 0x56b0ac
HKEY g_registryKey;  // 0x56b0a8
DebugOverlay g_debugOverlay;  // 0x56aeb0
// 2026-12-24 (iteration 347): the screen scale is one Vec2 (iteration 345 had the evidence: in .bss it lies between the pool and the overlay, whose
// initialisers stand on both sides of this one). The stand-in g_unusedPoint and the two floats g_screenScaleX / Y are gone. Previous lines: commit eb74bfbf.
Vec2 g_screenScale;  // 0x56aea8: owns the empty initialiser between the overlay's and the pool's
ParticlePool g_particlePool;  // 0x56ae90
char g_productKey[20];  // 0x56ae78

// FUNCTION: RALLYTROPHY 0x4a1760
// SYMBOL: _$E21

// FUNCTION: RALLYTROPHY 0x4a1770
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x4a1780
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x4a1790
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x4a17a0
// SYMBOL: _$E26
// Plain assembly observation: this helper consists of a single RET
// (Evidence `ev_49873fac4d43975b3306764fba9078e2d2cc7113517defca195fd7daf764fbb8`).
// FUNCTION: RALLYTROPHY 0x4a17b0
// SYMBOL: _$E23
// original: FUN_004a17b0. 2026-12-24 (iteration 342): the compiler's initialiser of g_screenScale (g_unusedPoint until iteration 347) (0x4a17a0 calls it, then 0x4a17c0). Previous lines: commit 5498de5a.


// FUNCTION: RALLYTROPHY 0x4a17c0
// SYMBOL: _$E25

// FUNCTION: RALLYTROPHY 0x4a17d0
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x4a17e0
// SYMBOL: _$E31

// FUNCTION: RALLYTROPHY 0x4a17f0
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x4a1800
// SYMBOL: _$E30

// FUNCTION: RALLYTROPHY 0x4a1810
// SYMBOL: _$E29

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
DebugOverlay::~DebugOverlay() {}

// The game's globals. That they belong to this unit: the last item, g_performanceFrequency, is used only here, and the texts of the pointers
// at 0x5014f0 (below) follow it; in .bss the block 0x56ae78..0x56b0f7 begins and ends with variables only this unit uses.
#include "game_options.h"
GUID g_applicationGuid = {0x8ac78490, 0x7261, 0x6c6c, {'y', 't', 'r', 'o', 'p', 'h', 'y', 0}};  // 0x5012d0: ends in "rallytrophy"
RenderOptions g_renderOptions = {0, 1, 0, 0, 0, 0, 300.0f};  // 0x5012e0
GameOptions g_options = {   // 0x501300
    0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, DIFFICULTY_INTERMEDIATE, 0, 1,
    {"Player 1", "Player 2", "Player 3", "Player 4", "Player 5", "Player 6"},
};
ForceOptions g_forceOptions = {0, 50, 50, 5};  // 0x501408
DetailOptions g_detail = {30, 2, 0, 3, 1, 0, 0, 1};  // 0x501418
SoundVolumes g_volumes = {80, 80, 80, 40, 80, 1};  // 0x501438
RaceSetup g_race = {0, 0, 0, 1, 0, MODE_SINGLE_STAGE, 1};  // 0x501450
AssistOptions g_assists = {1, 1, 1};  // 0x501478
InputExponents g_inputExponents = {1.0f, 1.0f, 1.0f};  // 0x501488
UnlockState g_unlocks = {   // 0x501498
    1, 1, {4}, {2}, 0, 0, 0x155555, 0x155555,
    {0xff, 0x3f3ff, 0x3fffff}, {0x55, 0x15155, 0x155555, 0x3fffff},
};
// Nothing reads the next seven.
const char* g_unusedPictures[4] = {"data/menu/credits.tga", "data/menu/creditsger.tga", "data/menu/loading0.tga", "data/menu/loading0ger.tga"};  // 0x5014f0
float g_unusedFactorHigh = 1.2f;  // 0x501500
float g_unusedFactorMiddle = 1.0f;  // 0x501504
float g_unusedFactorLow = 0.9f;  // 0x501508
float g_cpuGapsNovice = 0.25f;  // 0x50150c
float g_cpuGapsIntermediate = 0.25f;  // 0x501510
float g_cpuGapsExpert = 0.25f;  // 0x501514
float g_resetTimeAir = 5.0f;  // 0x501518: seconds
float g_resetTimeJam = 1.0f;  // 0x50151c
float g_resetTimeOutOfTrack = 2.0f;  // 0x501520
float g_resetTimeIllegal1 = 2.0f;  // 0x501524
float g_resetTimeIllegal2 = 0.1f;  // 0x501528
LARGE_INTEGER g_performanceFrequency = {1000};  // 0x501530
// FUNCTION: RALLYTROPHY 0x4a1820
// Decodes the stored product key into "XXXX-XXXX-XXXX-XXXX".
const char* GetProductKey(void)
{
    g_productKey[4] = '-';
    g_productKey[9] = '-';
    g_productKey[14] = '-';
    g_productKey[19] = 0;
    for (int i = 0; i < 4; i++) {
        g_productKey[i] = (g_productKeyBlob[1 + i] ^ g_productKeyBlob[0]) + i * 7 + 0x6e;
        g_productKey[5 + i] = (g_productKeyBlob[6 + i] + i * 13 - 0x5f) ^ g_productKeyBlob[5];
        g_productKey[10 + i] = (g_productKeyBlob[11 + i] ^ g_productKeyBlob[10]) + i * 23 + 0x4c;
        g_productKey[15 + i] = (g_productKeyBlob[16 + i] + i * 54 - 0x16) ^ g_productKeyBlob[15];
    }
    return g_productKey;
}

// FUNCTION: RALLYTROPHY 0x4a18d0
// Frame limiter: owes `microseconds` of waiting, sleeps it off in whole
// milliseconds once more than 1 ms is owed and carries the overshoot forward.
void LimitFrameRate(int microseconds)
{
    if (!g_frameLimiterReady) {
        g_frameLimiterReady = 1;
        QueryPerformanceFrequency(&g_performanceFrequency);
    }
    g_frameLimitDebt += microseconds;
    int owed = g_frameLimitDebt - g_frameLimitOvershoot;
    if (owed > 1000) {
        LARGE_INTEGER start, end;
        g_frameLimitDebt = owed;
        QueryPerformanceCounter(&start);
        Sleep(g_frameLimitDebt / 1000);
        QueryPerformanceCounter(&end);
        end.QuadPart = (unsigned __int64)((end.QuadPart - start.QuadPart) * 1000000) / g_performanceFrequency.QuadPart;
        g_frameLimitOvershoot = end.LowPart - g_frameLimitDebt;
        g_frameLimitDebt %= 1000;
    }
}
