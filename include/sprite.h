// The 2D sprite/material class Sprite (moved from include/race.h, 2026-12-15, iteration 238; unk_481390.h includes this
// file where it was, so the declarations of its translation units are unchanged).
#ifndef SPRITE_H
#define SPRITE_H

#include "texture.h"

// A 2D sprite/material (0xd4 bytes; ctors 0x4a8580/0x4a85e0, dtor 0x4a86d0).
#ifdef SPRITE_EH_LAYOUT
// Four floats (colour or rectangle); indexable, copied as a 16-byte struct.
struct SpriteColor {
#ifdef SPRITE_EH_LAYOUT
    SpriteColor() {}                   // empty ctor/dtor: each member is an EH unwind state of Sprite's ctor
    ~SpriteColor() {}
#endif
    operator float*() { return v; }
    operator const float*() const { return v; }
    operator volatile float*() volatile { return v; }
    float v[4];
};

// Empty base with an (empty) destructor: gives Sprite's constructor its sixth EH unwind state without changing the layout.
// Only the translation unit that defines the Sprite constructor/destructor (define SPRITE_EH_LAYOUT) sees the
// unwind states; elsewhere the extra destructors would change the callers' code.
// 2026-12-24 (iteration 339): SpriteBase, which nothing uses any more, is retired. Previous line: commit aa0cbe30.

// 2026-12-15 (iteration 219): the original's Sprite has an EH-destroyed member at 0x84 (unwind state between unk70 and unk88),
// not a base at 0 (ehcheck.py): the dword at 0x84 is this word-sized class with an (empty) destructor.
struct SpriteFlag {
    SpriteFlag() {}
    ~SpriteFlag() {}
    int v;
};

#endif

// 2026-12-15 (iteration 219): was `class Sprite : public SpriteBase` under SPRITE_EH_LAYOUT (the base gave the extra unwind state; see SpriteFlag).
class Sprite {
public:
    Sprite();                          // 0x4a8580
    Sprite(const char* name);          // 0x4a85e0
    ~Sprite();                         // 0x4a86d0
    // 2026-12-18 (iteration 264): InitDefaults is declared for every user, like Assign (it was under SPRITE_EH_LAYOUT; the one real
    // Sprite member left out of the shared declaration). fakematch: 2026-12-18 (iteration 264): residue choice (symbol count, NOTES
    // iteration 199): with SetColor added and SetRect retired, StageConfigLoader::LoadConfig 0x411600 needs +1 symbol (typedef probe:
    // exact at +1, +4, +6; the other five reactors exact at +1 and +4); this real declaration is that +1. Old text:
#if 0
#ifdef SPRITE_EH_LAYOUT
    void InitDefaults();               // 0x4a8710
#endif
#endif
    void InitDefaults();               // 0x4a8710
    // 2026-12-15 (iteration 239): Assign is declared for every user (the Car's material copy loop calls it; was MaterialSprite::Assign);
    // it was under SPRITE_EH_LAYOUT with InitDefaults.
    void Assign(const Sprite* other);  // 0x4a87f0
    // 2026-12-18 (iteration 264): one colour (r, g, b, a) of the sprite's material block, by-value floats (arguments loaded right
    // to left). The engine's single inline setter: Sprite::InitDefaults, LoadingScreen (src/unk_4a8ae0.cpp), ParallelShadow::Create
    // (src/unk_46fdf0.cpp) and Stage::InitEnvironment (src/unk_40c790.cpp) each had a file-local copy (SetColor / SetColour /
    // SetColor4), retired. Static: it takes the colour (unk40 / unk50 / unk60 / unk70 / unk88, or a SpriteColor like LoadingScreen::tint).
    static void SetColor(float* c, float r, float g, float b, float a) { c[0] = r; c[1] = g; c[2] = b; c[3] = a; }
    Texture* texture;                  // 0x00
    // 2026-12-20 (iteration 278): 0x04 is the second texture: ModelFile's material reader stores the BMF material's texture2 there
    // (src/unk_4af230.cpp), the car and rally info photos keep InfoPhotoFull.tga there and free it with the first
    // (StageScreen::LoadCars / Free, TrackSelectMenu), WaterAnimator::Update writes its animation frame there. Old line:
#if 0
    int unk04;                         // 0x04
#endif
    Texture* texture2;                 // 0x04
    Texture* texture3;                 // 0x08
    // 2026-12-24 (iteration 342): 0x0c, 0x10 and 0x14 come from the .bmf file (0x10 is 1 or 2, 0x14 is 0 or 2); SetMaterial of bbdx8.dll does not read them.
    int unk0c;                         // 0x0c
    int unk10;                         // 0x10
    int unk14;                         // 0x14
    int srcBlend;                      // 0x18
    int destBlend;                     // 0x1c
    int colorOp;  // 0x20
    int alphaOp;                       // 0x24
    int colorArg1;                     // 0x28
    int colorArg2;  // 0x2c
    int alphaArg1;                     // 0x30
    int alphaArg2;                     // 0x34
    int effect;                        // 0x38
    int fogColorMode;                  // 0x3c
    // 0x40..0x83: four float[4] colours and the float at 0x80 (inference: a D3DMATERIAL7-sized block; ModelFile's material reader
    // (src/model_file.cpp) fills the four colours from the BMF material's four RGB triples, 0x40's alpha from the record, and
    // stores power * 100 at 0x80). Which colour is diffuse / ambient / specular / emissive is not settled, so the names stay.
#ifdef SPRITE_EH_LAYOUT
    SpriteColor diffuse;               // 0x40
    SpriteColor specular;              // 0x50
    SpriteColor emissive;              // 0x60
    SpriteColor ambient;               // 0x70
#else
    float diffuse[4];                  // 0x40
    float specular[4];                 // 0x50
    float emissive[4];                 // 0x60
    float ambient[4];                  // 0x70
#endif
    // 2026-12-24 (iteration 341): a float (was int). Previous lines: commit a8c87605.
    float power;                       // 0x80
#ifdef SPRITE_EH_LAYOUT
    SpriteFlag textureFactor;          // 0x84
#else
    int textureFactor;                 // 0x84
#endif
#ifdef SPRITE_EH_LAYOUT
    SpriteColor factorColor;           // 0x88
#else
    float factorColor[4];              // 0x88
#endif
    int materialSources;               // 0x98
    int flags;                         // 0x9c
    int zBias;                         // 0xa0
    std::string name;                  // 0xa4
    // 2026-12-25 (iteration 355): from the .bmf file, only copied.
    int unkb4;                         // 0xb4
    // 2026-12-24 (iteration 342): were unkb8, unkbc and unkc0: the number of the surface (0..19, -1 none), the kind of effect, drawn after the other transparent parts.
    int surfaceId;                     // 0xb8
    int effectKind;                    // 0xbc
    int drawLast;                      // 0xc0
    // 2026-12-25 (iteration 355): unkc4 .. unkd0 are only set to 0 (they are not copied by Assign).
    int unkc4;                         // 0xc4
    int unkc8;                         // 0xc8
    int unkcc;                         // 0xcc
    int unkd0;                         // 0xd0
};

#endif
