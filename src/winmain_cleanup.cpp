#include "rallytrophy.h"

// Shuts down the game's subsystems and frees loaded files.
// NONMATCHING: RALLYTROPHY 0x4a3a00
// 266/266 bytes; the renderer-loader pointer lands in esi instead of ecx (mov ecx,[0x56b980]; cmp ecx,edi; mov esi,ecx).
// Tried local copies, if-init, for-once, explicit dtor + operator delete, store before delete.
// 2026-12-03: also tried ~20 more forms (global-first store, loop-once, Release-block reorder/local device, tail variants); all stay at 3 bytes.
// 2026-12-03 (agent): ~34 more forms: typed ref/pointer to the global, forceinline Kill(T*&)/Kill(T**) helpers, local read before the loop, local device in the Release block, block reordering, explicit dtor; all 3 bytes or worse.
// 2026-12-04 (rung 5): ~30 more forms (loader in local before/after/inside the if, both locals at top in either order, if-init, for-once, explicit dtor, chained/hoisted stores, goto skip, release block variants) plus permute.py (~20 min); all 3 bytes or worse.
// original: FUN_004a3a00
void FUN_004a3a00(void)
{
    for (int i = 0; i < 0x40; i++) {
        if (DAT_0056b0fc[i]) {
            operator delete(DAT_0056b0fc[i]);
        }
    }
    if (DAT_0056b0bc) {
        delete DAT_0056b0bc;
    }
    DAT_0056b0bc = 0;
    if (DAT_0056b0c0) {
        delete DAT_0056b0c0;
    }
    DAT_0056b0c0 = 0;
    if (DAT_0056b0b4) {
        delete DAT_0056b0b4;
    }
    DAT_0056b0b4 = 0;
    if (DAT_0056b0b0) {
        delete DAT_0056b0b0;
    }
    DAT_0056b0b0 = 0;
    if (DAT_0056b0ac) {
        DAT_0056b0ac->Release();
        DAT_0056b0ac = 0;
    }
    if (DAT_0056b980) {
        delete DAT_0056b980;
        DAT_0056b980 = 0;
    }
    if (DAT_0056b0b8) {
        delete DAT_0056b0b8;
    }
    DAT_0056b0b8 = 0;
    FUN_004052f0();
    FUN_004a4cb0();
    FUN_004a7da0();
}
