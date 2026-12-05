#include "rallytrophy.h"

// Shuts down the game's subsystems and frees loaded files.
// FUNCTION: RALLYTROPHY 0x4a3a00
// Was: 266/266 bytes; the renderer-loader pointer lands in esi instead of ecx (mov ecx,[0x56b980]; cmp ecx,edi; mov esi,ecx).
// Tried local copies, if-init, for-once, explicit dtor + operator delete, store before delete.
// 2026-12-03: also tried ~20 more forms (global-first store, loop-once, Release-block reorder/local device, tail variants); all stay at 3 bytes.
// 2026-12-03 (agent): ~34 more forms: typed ref/pointer to the global, forceinline Kill(T*&)/Kill(T**) helpers, local read before the loop, local device in the Release block, block reordering, explicit dtor; all 3 bytes or worse.
// 2026-12-04 (rung 5): ~30 more forms (loader in local before/after/inside the if, both locals at top in either order, if-init, for-once, explicit dtor, chained/hoisted stores, goto skip, release block variants) plus permute.py (~20 min); all 3 bytes or worse.
// original: FUN_004a3a00
// 2026-12-04 rung 6 (agent ~70 compiles + own 3): the original loads the loader pointer into ecx (as a `this` for ~T_56b980) and copies it to esi for operator delete; ours loads esi and copies to ecx. Moving the function into winmain.cpp at its address position (between 0x4a3930 and 0x4a3b10, its real TU), Release return types, bare deletes, explicit dtor + operator delete (270 bytes), an inline `Delete() { delete this; }` member called directly / through a local / an if-init local: same 3 bytes.
// 2026-12-04 rung 7 (agent, ~45 compiles): const/if-init/for-once/comma/ternary-and/goto/else forms, local device or loader pointer reused across the Release and loader blocks, forceinline Del(T*) helpers (placed before the marker), store inside/outside the if, explicit ~T_56b980 + operator delete through a local: all 3 bytes or worse (8-24).
// 2026-12-04 (loop rung 8/9): per-function #pragma optimize a/g/y/t/s/p/w and auto_inline(off): same or worse. v100.py: 1.00 has none of the delete blocks (added in 1.01). SafeDelete/SafeRelease `T*&` templates (inline and forceinline, for b980 and/or b0ac): still 3.
// 2026-12-04 rung 10: exact. The original keeps the tested pointer in ecx as the destructor's `this` and makes the esi copy only inside the if: two values, so the destructor runs on the global and operator delete gets a local copy taken inside the if (a copy taken before the if puts `mov esi,ecx` ahead of the je; a local tested by the if stays at 3).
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
        // fakematch: destroyed through the global and freed through a copy taken inside the if; a plain
        // `delete DAT_0056b980` keeps the pointer in esi and copies it to ecx (3 bytes off).
        T_56b980* loader = DAT_0056b980;
        DAT_0056b980->~T_56b980();
        operator delete(loader);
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
