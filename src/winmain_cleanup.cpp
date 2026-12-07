#include "rallytrophy.h"

// Shuts down the game's subsystems and frees loaded files.
// FUNCTION: RALLYTROPHY 0x4a3a00
// original: FUN_004a3a00
// The tested pointer stays in ecx as the destructor's `this`; operator delete gets a local copy taken inside the if.
// History: analysis/history/winmain_cleanup.md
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
