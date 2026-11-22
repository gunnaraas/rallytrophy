// Compiler-generated static initialisers of the WinMain module (0x4a1760-0x4a1ac0): each global with a constructor
// and destructor gives a wrapper (ctor call + atexit registration), the constructor thunk, the atexit registration
// and the destructor thunk. The functions are bound to the generated symbols below.
#include "rallytrophy.h"
#include "scene_object.h"
#include "unk_402d70.h"
#include "unk_481390.h"
#include "unk_47c460.h"

Zeroed403190 DAT_0056aeb0;
ScenePoint g_unusedPoint;                // empty constructor and destructor
ParticlePool DAT_0056ae90;

// <iostream> declares the static ios_base::Init (0x56b97d) and _Winit (0x56b97c) objects; in this module it is
// included after the particle pool.
#include <iostream>

// The display adapter list (DAT_0056b968, declared as an Array<AdapterEntry> in rallytrophy.h): preallocates 64
// entries and frees the storage in an inline destructor. Defined under its own name here, because making the
// derived class visible in rallytrophy.h shifts the code generated for unrelated files (SnowFall::SnowFall).
class AdapterArray : public Array<AdapterEntry> {
public:
    AdapterArray() : Array<AdapterEntry>(64, 64) {}
    ~AdapterArray() { operator delete(m_data); }
};
AdapterArray g_displayAdapters;

// FUNCTION: RALLYTROPHY 0x4a1760
// SYMBOL: _$E21
void Anchor4a1760();

// FUNCTION: RALLYTROPHY 0x4a1770
// SYMBOL: _$E18
void Anchor4a1770();

// FUNCTION: RALLYTROPHY 0x4a1780
// SYMBOL: _$E20
void Anchor4a1780();

// FUNCTION: RALLYTROPHY 0x4a1790
// SYMBOL: _$E19
void Anchor4a1790();

// FUNCTION: RALLYTROPHY 0x4a17a0
// SYMBOL: _$E26
void Anchor4a17a0();

// FUNCTION: RALLYTROPHY 0x4a17c0
// SYMBOL: _$E25
void Anchor4a17c0();

// FUNCTION: RALLYTROPHY 0x4a17d0
// SYMBOL: _$E24
void Anchor4a17d0();

// FUNCTION: RALLYTROPHY 0x4a17e0
// SYMBOL: _$E31
void Anchor4a17e0();

// FUNCTION: RALLYTROPHY 0x4a17f0
// SYMBOL: _$E28
void Anchor4a17f0();

// FUNCTION: RALLYTROPHY 0x4a1800
// SYMBOL: _$E30
void Anchor4a1800();

// FUNCTION: RALLYTROPHY 0x4a1810
// SYMBOL: _$E29
void Anchor4a1810();

// FUNCTION: RALLYTROPHY 0x4a19f0
// SYMBOL: _$E33
void Anchor4a19f0();

// FUNCTION: RALLYTROPHY 0x4a1a00
// SYMBOL: _$E35
void Anchor4a1a00();

// FUNCTION: RALLYTROPHY 0x4a1a30
// SYMBOL: _$E39
void Anchor4a1a30();

// FUNCTION: RALLYTROPHY 0x4a1a40
// SYMBOL: _$E41
void Anchor4a1a40();

// FUNCTION: RALLYTROPHY 0x4a1a70
// SYMBOL: _$E44
void Anchor4a1a70();

// FUNCTION: RALLYTROPHY 0x4a1ab0
// SYMBOL: _$E46
void Anchor4a1ab0();
