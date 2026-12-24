// Winmain module, last translation unit (0x4a4ae0, same segment as file.cpp / import_thunks.cpp).
// Registers an exit handler for the sound subsystem start-up (called from T_56b0b0::Startup before AIL_startup).
#include <stdlib.h>

// Import thunk at 0x4a4b00 (jmp through IAT slot 0x4e12ec, `_AIL_shutdown@0` of mss32.dll in the original's import table).
extern "C" void __stdcall AIL_shutdown(void);

// Exit handler at 0x4a4af0: tail-calls the import thunk.
static void __cdecl SoundExitHandler()
{
    AIL_shutdown();
}
// FUNCTION: RALLYTROPHY 0x4a4ae0
// original: FUN_004a4ae0
int SoundStaticInitializer()
{
    atexit(SoundExitHandler);
    return 0;
}

