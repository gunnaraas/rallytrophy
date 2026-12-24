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

#include "scene_object.h"
#include "unk_402d70.h"
#include "unk_481390.h"
#include "unk_47c460.h"

// 2026-12-19 (iteration 275): Zeroed403190 is DebugOverlay (previous line `Zeroed403190 DAT_0056aeb0;`: commit 495f1c4).
DebugOverlay g_debugOverlay;  // 0x56aeb0
ScenePoint g_unusedPoint;                // empty constructor and destructor
ParticlePool g_particlePool;  // 0x56ae90

// FUNCTION: RALLYTROPHY 0x4a1760
// SYMBOL: _$E21
void Anchor4a1760();

// FUNCTION: RALLYTROPHY 0x4a1770
// SYMBOL: _$E18
void Anchor4a1770();

// FUNCTION: RALLYTROPHY 0x4a1780
// SYMBOL: _$E20
void Anchor4a1780();

// FUNCTION: RALLYTROPHY 0x4a1790
// SYMBOL: _$E19
void Anchor4a1790();

// FUNCTION: RALLYTROPHY 0x4a17a0
// SYMBOL: _$E26
void Anchor4a17a0();
// Plain assembly observation: this helper consists of a single RET
// (Evidence `ev_49873fac4d43975b3306764fba9078e2d2cc7113517defca195fd7daf764fbb8`).
// FUNCTION: RALLYTROPHY 0x4a17b0
// SYMBOL: _$E23
// original: FUN_004a17b0. 2026-12-24 (iteration 342): the compiler's initialiser of g_unusedPoint (0x4a17a0 calls it, then 0x4a17c0). Previous lines: commit 5498de5a.
void Anchor4a17b0();


// FUNCTION: RALLYTROPHY 0x4a17c0
// SYMBOL: _$E25
void Anchor4a17c0();

// FUNCTION: RALLYTROPHY 0x4a17d0
// SYMBOL: _$E24
void Anchor4a17d0();

// FUNCTION: RALLYTROPHY 0x4a17e0
// SYMBOL: _$E31
void Anchor4a17e0();

// FUNCTION: RALLYTROPHY 0x4a17f0
// SYMBOL: _$E28
void Anchor4a17f0();

// FUNCTION: RALLYTROPHY 0x4a1800
// SYMBOL: _$E30
void Anchor4a1800();

// FUNCTION: RALLYTROPHY 0x4a1810
// SYMBOL: _$E29
void Anchor4a1810();

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
DebugOverlay::~DebugOverlay() {}
