// 2026-12-24 (units): not a unit of the game but a member of mss32.lib: the original has it (0x4a4ae0, 0x4a4af0) directly in front of the
// linker's call thunk for mss32.dll (0x4a4b00), without a ctype guard, and the only call stands directly in front of AIL_startup(), as the
// macro of mss.h writes it (its name there should be MSS_auto_cleanup: from memory, not checked). The Rich header counts 4 C objects:
// gcdkeyc, md5c, nonport and this one.
// 2026-12-24 (iteration 345): gcdkeyc is two objects (src/gcdkeyc.c, src/gcdkeys.c), so the 4 may be these two, md5c and nonport, without this one.
// Registers an exit handler for the sound subsystem start-up (called from SoundSystem::Startup before AIL_startup).
#include <stdlib.h>

// Import thunk at 0x4a4b00 (jmp through IAT slot 0x4e12ec, `_AIL_shutdown@0` of mss32.dll in the original's import table).
void __stdcall AIL_shutdown(void);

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

