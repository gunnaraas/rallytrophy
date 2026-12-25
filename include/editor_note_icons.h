#pragma once
// 2026-12-24 (iteration 345): tables of the pace-note editor that nothing in the program reads. Every unit that includes this header has its own copy
// in the original: 0x4f52c8 (src/unk_414fe0.cpp) and 0x500ea0 (src/unk_4a1730.cpp).
// (static variables with an initialiser stay in the object file, used or not). The names are ours.
struct PaceNoteSample {
    const char* sample;    // the first word of the note
    const char* text;
    int sign;              // ? equal for the two directions; -1 without one
};
// LEAD (2026-12-25, iteration 355): the layout is that of the Vec2, but the table is constant data: a class with constructors cannot be initialised with braces.
struct PaceNoteIcon {
    float x, y;            // pixels
};
static const char* g_noteIconsPicture = "data/global/editor/notes.tga";
static PaceNoteSample g_paceNoteSamples[32] = {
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
static PaceNoteIcon g_paceNoteIcons[32] = {
    {0.0f, 0.0f}, {80.0f, 0.0f}, {160.0f, 0.0f}, {240.0f, 0.0f},
    {320.0f, 0.0f}, {400.0f, 0.0f}, {160.0f, 243.0f}, {0.0f, 81.0f},
    {80.0f, 81.0f}, {160.0f, 81.0f}, {240.0f, 81.0f}, {320.0f, 81.0f},
    {400.0f, 81.0f}, {240.0f, 243.0f}, {0.0f, 162.0f}, {80.0f, 162.0f},
    {160.0f, 162.0f}, {240.0f, 162.0f}, {320.0f, 162.0f}, {400.0f, 162.0f},
    {0.0f, 243.0f}, {80.0f, 243.0f}, {0.0f, 324.0f}, {80.0f, 324.0f},
    {160.0f, 324.0f}, {240.0f, 324.0f}, {320.0f, 324.0f}, {0.0f, 405.0f},
    {80.0f, 405.0f}, {160.0f, 405.0f}, {240.0f, 405.0f}, {320.0f, 405.0f},
};
static int g_paceNoteIconUnknown0 = 14;
static int g_paceNoteIconUnknown1 = 13;
static int g_paceNoteIconUnknown2 = 5;
