// Module 0x4a1730-0x4a175f: a source file whose only code in this
// range is the compiler-generated static initialiser pair of the STL headers it
// includes; its functions (if any) are not identified yet.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x4a1730
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4a1750
// SYMBOL: _$E22

// 2026-12-24 (iteration 344): 0x500ea0..0x5012cf, data that nothing in the program reads: the tables of a pace-note editor. They lie between the data of
// src/unk_49fee0.cpp (0x500e98) and src/winmain_preinit.cpp (0x5012d0), and the only units between these two are the seven without functions
// (0x4a1500..0x4a1750). That it is this one of the seven is a guess.
// 2026-12-24 (iteration 345): the tables are static in two headers; other units have their own copies. Previous lines: commit 2ab26e6c.
// 2026-12-24 (iteration 345): the tables stand behind the precompiled part: with /Yu the compiler drops unread statics of precompiled headers,
// and the original has every copy (0x4f52c8, 0x4ff918, 0x500180).
#pragma hdrstop
// 2026-12-24 (iteration 348): only the second table. Its data starts at a multiple of 8 with a word that needs 4, so an object starts here (0x501138), and
// the tables of editor_note_icons.h in front of it belong to an earlier one of these units (src/unk_4a1700.cpp).
#include "editor_stage_icons.h"
