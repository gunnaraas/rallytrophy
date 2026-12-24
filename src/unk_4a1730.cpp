// Module 0x4a1730-0x4a175f: a source file whose only code in this
// range is the compiler-generated static initialiser pair of the STL headers it
// includes; its functions (if any) are not identified yet.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x4a1730
// SYMBOL: _$E23
typedef void Generated_4a1730();

// FUNCTION: RALLYTROPHY 0x4a1750
// SYMBOL: _$E22
typedef void Generated_4a1750();

// 2026-12-24 (iteration 344): 0x500ea0..0x5012cf, data that nothing in the program reads: the tables of a pace-note editor. They lie between the data of
// src/unk_49fee0.cpp (0x500e98) and src/winmain_preinit.cpp (0x5012d0), and the only units between these two are the seven without functions
// (0x4a1500..0x4a1750). That it is this one of the seven is a guess. The variables have external linkage: VC6 drops an unused static one. The names are ours.
struct PaceNoteSample {
    const char* sample;    // the first word of the note
    const char* text;
    int sign;              // ? equal for the two directions; -1 without one
};
struct PaceNoteIcon {
    float x, y;            // pixels
};
struct StageIcon {
    const char* name;
    float x, y;
};
const char* g_noteIconsPicture = "data/global/editor/notes.tga";  // 0x500ea0
PaceNoteSample g_paceNoteSamples[32] = {   // 0x500ea8
    { "vavvi1.wav", "Left one", 6 },
    { "vavvi2.wav", "Left two", 6 },
    { "vavvi1.wav", "Left three", 6 },
    { "vavvi2.wav", "Left four", 6 },
    { "vavvi1.wav", "Left five", 6 },
    { "vavvi2.wav", "Left hairpin", 6 },
    { "vavvi2.wav", "Left turn", 6 },
    { "vavvi1.wav", "Right one", 13 },
    { "vavvi2.wav", "Right two", 13 },
    { "vavvi1.wav", "Right three", 13 },
    { "vavvi2.wav", "Right four", 13 },
    { "vavvi1.wav", "Right five", 13 },
    { "vavvi2.wav", "Right hairpin", 13 },
    { "vavvi1.wav", "Right turn", 13 },
    { "vavvi2.wav", "Tightens", -1 },
    { "vavvi2.wav", "Opens", -1 },
    { "vavvi1.wav", "Straight", -1 },
    { "vavvi2.wav", "Careful", 0 },
    { "vavvi1.wav", "Careful bridge", 0 },
    { "vavvi2.wav", "Careful tunnel", 0 },
    { "vavvi1.wav", "Jump", 0 },
    { "vavvi2.wav", "Jump maybe", 0 },
    { "vavvi1.wav", "Caution", 0 },
    { "vavvi2.wav", "Caution rocks", 0 },
    { "vavvi2.wav", "Caution ditch", 0 },
    { "vavvi1.wav", "Caution logs", 0 },
    { "vavvi2.wav", "Caution post", 0 },
    { "vavvi1.wav", "Don't cut", 0 },
    { "vavvi2.wav", "Don't cut rocks", 0 },
    { "vavvi1.wav", "Don't cut ditch", 0 },
    { "vavvi2.wav", "Don't cut logs", 0 },
    { "vavvi1.wav", "Don't cut post", 0 },
};
PaceNoteIcon g_paceNoteIcons[32] = {   // 0x501028
    {0.0f, 0.0f}, {80.0f, 0.0f}, {160.0f, 0.0f}, {240.0f, 0.0f},
    {320.0f, 0.0f}, {400.0f, 0.0f}, {160.0f, 243.0f}, {0.0f, 81.0f},
    {80.0f, 81.0f}, {160.0f, 81.0f}, {240.0f, 81.0f}, {320.0f, 81.0f},
    {400.0f, 81.0f}, {240.0f, 243.0f}, {0.0f, 162.0f}, {80.0f, 162.0f},
    {160.0f, 162.0f}, {240.0f, 162.0f}, {320.0f, 162.0f}, {400.0f, 162.0f},
    {0.0f, 243.0f}, {80.0f, 243.0f}, {0.0f, 324.0f}, {80.0f, 324.0f},
    {160.0f, 324.0f}, {240.0f, 324.0f}, {320.0f, 324.0f}, {0.0f, 405.0f},
    {80.0f, 405.0f}, {160.0f, 405.0f}, {240.0f, 405.0f}, {320.0f, 405.0f},
};
int g_paceNoteIconUnknown0 = 14;  // 0x501128
int g_paceNoteIconUnknown1 = 13;  // 0x50112c
int g_paceNoteIconUnknown2 = 5;  // 0x501130
const char* g_stageIconsPicture = "data/global/editor/SPIcons.tga";  // 0x501138
StageIcon g_stageIcons[32] = {   // 0x501140
    { "SAMPLE 1", 0.0f, 0.0f },
    { "SAMPLE 2", 32.0f, 0.0f },
    { "SAMPLE 3", 64.0f, 0.0f },
    { "SAMPLE 4", 96.0f, 0.0f },
    { "SAMPLE 5", 128.0f, 0.0f },
    { "SAMPLE 6", 160.0f, 0.0f },
    { "MERIROSVON PAPUKAIJA PUHUU RIVOJA", 0.0f, 32.0f },
    { "SAMPLE 8", 32.0f, 32.0f },
    { "SAMPLE 9", 64.0f, 32.0f },
    { "SAMPLE 10", 96.0f, 32.0f },
    { "SAMPLE 11", 128.0f, 32.0f },
    { "SAMPLE 12", 160.0f, 32.0f },
    { "SAMPLE 13", 0.0f, 64.0f },
    { "SAMPLE 14", 32.0f, 64.0f },
    { "SAMPLE 15", 64.0f, 64.0f },
    { "SAMPLE 16", 96.0f, 64.0f },
    { "SAMPLE 17", 128.0f, 64.0f },
    { "SAMPLE 18", 160.0f, 64.0f },
    { "SAMPLE 19", 0.0f, 96.0f },
    { "SAMPLE 20", 32.0f, 96.0f },
    { "SAMPLE 21", 64.0f, 96.0f },
    { "SAMPLE 22", 96.0f, 96.0f },
    { "SAMPLE 23", 128.0f, 96.0f },
    { "SAMPLE 24", 160.0f, 96.0f },
    { "SAMPLE 25", 0.0f, 128.0f },
    { "SAMPLE 26", 32.0f, 128.0f },
    { "SAMPLE 27", 64.0f, 128.0f },
    { "VALTAISA TURSAS", 96.0f, 128.0f },
    { "SAMPLE 29", 128.0f, 128.0f },
    { "SAMPLE 30", 160.0f, 128.0f },
    { "SAMPLE 31", 0.0f, 160.0f },
    { "SAMPLE 32", 32.0f, 160.0f },
};
int g_stageIconUnknown0 = 11;  // 0x5012c0
int g_stageIconUnknown1 = 11;  // 0x5012c4
int g_stageIconUnknown2 = 10;  // 0x5012c8
