// The import thunk of DirectInput8Create. The linker generates it from dinput8.lib, so no C++ source produces it.

__declspec(naked)
// Jumps through the import address of DirectInput8Create at 0x4e100c.
// asm-kept: linker-generated import thunk, not compiled from source.
// FUNCTION: RALLYTROPHY 0x4a4b06
void DirectInput8CreateThunk()
{
    __asm {
        _emit 0ffh
        _emit 025h
        _emit 00ch
        _emit 010h
        _emit 04eh
        _emit 000h
    }
}
