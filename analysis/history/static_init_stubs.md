# static_init_stubs.cpp (removed 2026-12-14, iteration 158)

Verbatim contents of the former asm file (PE-exact transcriptions of 0x48f100 / 0x48f120):

```
// Module-end STL static initialiser pair of the race-mode TU (src/unk_4856e0.cpp), kept as PE-exact assembly.
// It is the guard + atexit(0x402c90) pair the compiler emits when std::ctype<unsigned short>::id is instantiated;
// unk_4856e0.cpp includes <string> with `#define private public`, which suppresses that instantiation, so the pair
// cannot be generated there yet (referencing ctype<unsigned short>::id did not bring it back).

__declspec(naked)
// PE observation: set guard bit 0 at 0x5826d5, then tail-call the atexit registrar.
// FUNCTION: RALLYTROPHY 0x48f100
void FUN_0048f100()
{
    __asm {
        _emit 08ah
        _emit 00dh
        _emit 0d5h
        _emit 026h
        _emit 058h
        _emit 000h
        _emit 0b0h
        _emit 001h
        _emit 084h
        _emit 0c8h
        _emit 075h
        _emit 008h
        _emit 00ah
        _emit 0c8h
        _emit 088h
        _emit 00dh
        _emit 0d5h
        _emit 026h
        _emit 058h
        _emit 000h
        _emit 0e9h
        _emit 007h
        _emit 000h
        _emit 000h
        _emit 000h
    }
}

__declspec(naked)
// PE observation: 12-byte atexit registration thunk calling the vector element destructor.
// FUNCTION: RALLYTROPHY 0x48f120
void FUN_0048f120()
{
    __asm {
        _emit 068h
        _emit 090h
        _emit 02ch
        _emit 040h
        _emit 000h
        _emit 0e8h
        _emit 0d7h
        _emit 01bh
        _emit 003h
        _emit 000h
        _emit 059h
        _emit 0c3h
    }
}
```
