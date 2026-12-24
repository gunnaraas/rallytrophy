#pragma once
// 2026-12-24 (iteration 345): tables of the pace-note editor that nothing in the program reads. Every unit that includes this header has its own copy
// in the original: 0x4f555c (src/unk_414fe0.cpp), 0x4ff918 (src/unk_491fb0.cpp) and 0x501138 (src/unk_4a1730.cpp).
// (static variables with an initialiser stay in the object file, used or not). The names are ours.
struct StageIcon {
    const char* name;
    float x, y;
};
static const char* g_stageIconsPicture = "data/global/editor/SPIcons.tga";
static StageIcon g_stageIcons[32] = {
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
static int g_stageIconUnknown0 = 11;
static int g_stageIconUnknown1 = 11;
static int g_stageIconUnknown2 = 10;
