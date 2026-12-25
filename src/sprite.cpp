// Sprite (0x4a8580..0x4a87f0).
// Formerly src/unk_4a8560.cpp.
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
#include "bitmap_ops.h"
#include "x87_xform.h"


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

// FUNCTION: RALLYTROPHY 0x4a86d0
Sprite::~Sprite()
{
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
    texture3 = 0;
    unk10 = 0;
    unk14 = 0;
    srcBlend = 2;
    destBlend = 1;
    colorOp = 4;
    alphaOp = 1;
    colorArg1 = 3;
    colorArg2 = 1;
    alphaArg1 = 3;
    alphaArg2 = 1;
    SetColor(diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    SetColor(specular, 0.0f, 0.0f, 0.0f, 0.0f);
    SetColor(ambient, 1.0f, 1.0f, 1.0f, 1.0f);
    SetColor(emissive, 0.0f, 0.0f, 0.0f, 0.0f);
    effect = 0;
    fogColorMode = 0;
    power = 0;
    textureFactor.v = -1;
    SetColor(factorColor, 0.0f, 0.0f, 0.0f, 0.0f);
    materialSources = 11;
    flags = 0;
    unkb4 = 0;
    zBias = 0;
    unkc4 = 0;
    unkc8 = 0;
    unkcc = 0;
    unkd0 = 0;
    drawLast = 0;
}


// FUNCTION: RALLYTROPHY 0x4a87f0
void Sprite::Assign(const Sprite* other)
{
    texture = other->texture;
    // 2026-12-20 (iteration 278): Sprite::texture2 (previous line `unk04 = other->unk04;`: commit d3332be).
    texture2 = other->texture2;
    texture3 = other->texture3;
    unk0c = other->unk0c;
    unk10 = other->unk10;
    unk14 = other->unk14;
    srcBlend = other->srcBlend;
    destBlend = other->destBlend;
    colorOp = other->colorOp;
    alphaOp = other->alphaOp;
    colorArg1 = other->colorArg1;
    colorArg2 = other->colorArg2;
    alphaArg1 = other->alphaArg1;
    alphaArg2 = other->alphaArg2;
    effect = other->effect;
    fogColorMode = other->fogColorMode;
    diffuse = other->diffuse;
    specular = other->specular;
    emissive = other->emissive;
    ambient = other->ambient;
    textureFactor = other->textureFactor;
    factorColor = other->factorColor;
    materialSources = other->materialSources;
    flags = other->flags;
    zBias = other->zBias;
    name = other->name;
    unkb4 = other->unkb4;
    surfaceId = other->surfaceId;
    effectKind = other->effectKind;
    unkc4 = 0;
    unkc8 = 0;
    unkcc = 0;
    unkd0 = 0;
    drawLast = 0;
}
