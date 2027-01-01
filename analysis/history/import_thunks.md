# Attempt history: src/import_thunks.cpp

## Notes moved from the source (2027-01-01)

### DirectInput8CreateThunk (0x4a4b06)

PE import-address thunks are mapped here; imported API behavior is external.
0x4a4b06 is `jmp dword ptr [__imp__DirectInput8Create@20]`, the stub the linker generates from dinput8.lib for a call
to DirectInput8Create. No C++ source produces it (callers just declare the import), so the bytes stay as the
PE-exact transcription below and are not a conversion candidate.
