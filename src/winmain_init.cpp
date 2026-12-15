// Winmain module, last translation unit (0x4a4ae0, same segment as file.cpp / import_thunks.cpp).
#include "rallytrophy.h"
// Registers an exit handler for the sound subsystem start-up (called from T_56b0b0::Startup before AIL_startup).
#include <stdlib.h>

// Import thunk at 0x4a4b00 (jmp through IAT slot 0x4e12ec); the imported function takes no arguments and the
// original does not name it.
extern "C" void __stdcall FUN_004a4b00(void);

// Exit handler at 0x4a4af0: tail-calls the import thunk.
static void __cdecl SoundExitHandler()
{
    FUN_004a4b00();
}
// FUNCTION: RALLYTROPHY 0x4a4ae0
// original: FUN_004a4ae0
int SoundStaticInitializer()
{
    atexit(SoundExitHandler);
    return 0;
}

