// A unit with no identified code: only the static initializer of the STL headers that it includes.
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x4a1700
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4a1720
// SYMBOL: _$E22

// The tables at 0x500ea0..0x501134, which nothing reads, are probably of this unit (a guess; see src/unk_4a1730.cpp).
// `#pragma hdrstop` must stay: with /Yu the compiler drops unread statics of the precompiled part.
#pragma hdrstop
#include "editor_note_icons.h"
