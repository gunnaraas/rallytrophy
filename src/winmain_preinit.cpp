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
    DAT_0056ae78[4] = '-';
    DAT_0056ae78[9] = '-';
    DAT_0056ae78[14] = '-';
    DAT_0056ae78[19] = 0;
    for (int i = 0; i < 4; i++) {
        DAT_0056ae78[i] = (DAT_0056b0d8[1 + i] ^ DAT_0056b0d8[0]) + i * 7 + 0x6e;
        DAT_0056ae78[5 + i] = (DAT_0056b0d8[6 + i] + i * 13 - 0x5f) ^ DAT_0056b0d8[5];
        DAT_0056ae78[10 + i] = (DAT_0056b0d8[11 + i] ^ DAT_0056b0d8[10]) + i * 23 + 0x4c;
        DAT_0056ae78[15 + i] = (DAT_0056b0d8[16 + i] + i * 54 - 0x16) ^ DAT_0056b0d8[15];
    }
    return DAT_0056ae78;
}

// FUNCTION: RALLYTROPHY 0x4a18d0
// Frame limiter: owes `microseconds` of waiting, sleeps it off in whole
// milliseconds once more than 1 ms is owed and carries the overshoot forward.
void LimitFrameRate(int microseconds)
{
    if (!DAT_0056b0f4) {
        DAT_0056b0f4 = 1;
        QueryPerformanceFrequency(&DAT_00501530);
    }
    DAT_0056b0ec += microseconds;
    int owed = DAT_0056b0ec - DAT_0056b0f0;
    if (owed > 1000) {
        LARGE_INTEGER start, end;
        DAT_0056b0ec = owed;
        QueryPerformanceCounter(&start);
        Sleep(DAT_0056b0ec / 1000);
        QueryPerformanceCounter(&end);
        end.QuadPart = (unsigned __int64)((end.QuadPart - start.QuadPart) * 1000000) / DAT_00501530.QuadPart;
        DAT_0056b0f0 = end.LowPart - DAT_0056b0ec;
        DAT_0056b0ec %= 1000;
    }
}

#include "scene_object.h"
#include "unk_402d70.h"
#include "unk_481390.h"
#include "unk_47c460.h"

// 2026-12-19 (iteration 275): Zeroed403190 is DebugOverlay (previous line `Zeroed403190 DAT_0056aeb0;`: commit 495f1c4).
DebugOverlay DAT_0056aeb0;
ScenePoint g_unusedPoint;                // empty constructor and destructor
ParticlePool DAT_0056ae90;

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
void __stdcall FUN_004a17b0(void)
{
}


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


