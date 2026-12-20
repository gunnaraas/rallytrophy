// Sprite (0x4a8580..0x4a87f0).
// 2026-12-14 (iteration 173): split from model_triangle_cache.cpp: one TU per ctype<wchar_t>::id pair segment of 0x4a65b1..0x4aac40;
// this TU ends with the pair at 0x4a8ab0 (tools/tu/boundary_map.py). History: analysis/history/model_triangle_cache.md
#define LOADING_SCREEN_FULL_LAYOUT
#define SPRITE_EH_LAYOUT
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "model_triangle_cache.h"
#include "loading_screen.h"
#include "unk_4acd60.h"
#include "x87_xform.h"

extern double DAT_004e2958;

// FUNCTION: RALLYTROPHY 0x4a8580
// SYMBOL: ??0Sprite@@QAE@XZ
Sprite::Sprite()
{
    InitDefaults();
}

// FUNCTION: RALLYTROPHY 0x4a85e0
// SYMBOL: ??0Sprite@@QAE@PBD@Z
Sprite::Sprite(const char* text)
{
    name = text;
    InitDefaults();
}

// 2026-12-18 (iteration 264): the colour setter is the shared Sprite::SetColor (include/sprite.h). Old text:
#if 0
static __forceinline void SetColor(float* c, float r, float g, float b, float a)
{
    c[0] = r;
    c[1] = g;
    c[2] = b;
    c[3] = a;
}
#endif

// FUNCTION: RALLYTROPHY 0x4a8710
// Members are written in plain address order (0x18..0x34 are four value/1 pairs); each colour goes through an inline
// four-float setter, which lets VC6 hoist the 1 stores and keep 3 as an immediate.
// History: analysis/history/model_triangle_cache.md
void Sprite::InitDefaults()
{
    texture = 0;
    // 2026-12-20 (iteration 278): Sprite::texture2 (previous line `unk04 = 0;`: commit d3332be).
    texture2 = 0;
    unk08 = 0;
    unk10 = 0;
    unk14 = 0;
    unk18 = 2;
    unk1c = 1;
    unk20 = 4;
    unk24 = 1;
    unk28 = 3;
    unk2c = 1;
    unk30 = 3;
    unk34 = 1;
    SetColor(unk40, 1.0f, 1.0f, 1.0f, 1.0f);
    SetColor(unk50, 0.0f, 0.0f, 0.0f, 0.0f);
    SetColor(unk70, 1.0f, 1.0f, 1.0f, 1.0f);
    SetColor(unk60, 0.0f, 0.0f, 0.0f, 0.0f);
    unk38 = 0;
    unk3c = 0;
    unk80 = 0;
    unk84.v = -1;
    SetColor(unk88, 0.0f, 0.0f, 0.0f, 0.0f);
    unk98 = 11;
    unk9c = 0;
    unkb4 = 0;
    unka0 = 0;
    unkc4 = 0;
    unkc8 = 0;
    unkcc = 0;
    unkd0 = 0;
    unkc0 = 0;
}

// FUNCTION: RALLYTROPHY 0x4a86d0
Sprite::~Sprite()
{
}


// FUNCTION: RALLYTROPHY 0x4a87f0
void Sprite::Assign(const Sprite* other)
{
    texture = other->texture;
    // 2026-12-20 (iteration 278): Sprite::texture2 (previous line `unk04 = other->unk04;`: commit d3332be).
    texture2 = other->texture2;
    unk08 = other->unk08;
    unk0c = other->unk0c;
    unk10 = other->unk10;
    unk14 = other->unk14;
    unk18 = other->unk18;
    unk1c = other->unk1c;
    unk20 = other->unk20;
    unk24 = other->unk24;
    unk28 = other->unk28;
    unk2c = other->unk2c;
    unk30 = other->unk30;
    unk34 = other->unk34;
    unk38 = other->unk38;
    unk3c = other->unk3c;
    unk40 = other->unk40;
    unk50 = other->unk50;
    unk60 = other->unk60;
    unk70 = other->unk70;
    unk84 = other->unk84;
    unk88 = other->unk88;
    unk98 = other->unk98;
    unk9c = other->unk9c;
    unka0 = other->unka0;
    name = other->name;
    unkb4 = other->unkb4;
    unkb8 = other->unkb8;
    unkbc = other->unkbc;
    unkc4 = 0;
    unkc8 = 0;
    unkcc = 0;
    unkd0 = 0;
    unkc0 = 0;
}
