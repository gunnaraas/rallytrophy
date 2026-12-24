// PE import-address thunks are mapped here; imported API behavior is external.
// 0x4a4b06 is `jmp dword ptr [__imp__DirectInput8Create@20]`, the stub the linker generates from dinput8.lib for a call
// to DirectInput8Create. No C++ source produces it (callers just declare the import), so the bytes stay as the
// PE-exact transcription below and are not a conversion candidate.

__declspec(naked)
// PE observation: jump through the DirectInput8Create import address at 0x4e100c.
// asm-kept: linker-generated import thunk, not compiled from source.
// FUNCTION: RALLYTROPHY 0x4a4b06
// original: FUN_004a4b06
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
