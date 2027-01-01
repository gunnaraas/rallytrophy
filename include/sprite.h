// The 2D sprite/material class Sprite.
#ifndef SPRITE_H
#define SPRITE_H

#include "texture.h"

// A 2D sprite/material (0xd4 bytes; ctors 0x4a8580/0x4a85e0, dtor 0x4a86d0).
#ifdef SPRITE_EH_LAYOUT
// Four floats (color or rectangle), indexable and copied as a 16-byte struct.
struct SpriteColor {
#ifdef SPRITE_EH_LAYOUT
    SpriteColor() {}                   // the empty constructor and destructor must stay for the match
    ~SpriteColor() {}
#endif
    operator float*() { return v; }
    operator const float*() const { return v; }
    operator volatile float*() volatile { return v; }
    float v[4];
};

// The original's Sprite has a member with a destructor at 0x84; this class stands for it.
struct SpriteFlag {
    SpriteFlag() {}
    ~SpriteFlag() {}
    int v;
};

#endif

class Sprite {
public:
    Sprite();                          // 0x4a8580
    Sprite(const char* name);          // 0x4a85e0
    ~Sprite();                         // 0x4a86d0
    void InitDefaults();               // 0x4a8710
    void Assign(const Sprite* other);  // 0x4a87f0
    // fakematch: 2026-12-25: setters for Car::LoadTextures and Car::Car; with plain stores their lengths
    // differ.
    void SetTexture(Texture* value) { texture = value; }
    void SetEffect(int value) { effect = value; }
    // Sets one color (r, g, b, a) of a sprite: diffuse, specular, emissive, ambient, factorColor or a SpriteColor such
    // as LoadingScreen::tint.
    static void SetColor(float* c, float r, float g, float b, float a) { c[0] = r; c[1] = g; c[2] = b; c[3] = a; }
    Texture* texture;                  // 0x00
    // 0x04 is the second texture: ModelFile's material reader stores the BMF material's texture2 there, the car and
    // rally info photos keep InfoPhotoFull.tga there and free it with the first (CarSelectMenu::LoadCars / Release,
    // TrackSelectMenu), WaterAnimator::Update writes its animation frame there. Stage's water materials and Car's
    // windows and reflective materials (SetEnvironmentMap) get their second textures there too.
    Texture* texture2;                 // 0x04
    Texture* texture3;                 // 0x08
    // 0x0c, 0x10 and 0x14 come from the .bmf file (0x10 is 1 or 2, 0x14 is 0 or 2); SetMaterial of bbdx8.dll does not
    // read them.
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
    // 0x40..0x83: four float[4] colors and the power at 0x80. ModelFile::ReadMaterial (src/model_file.cpp) reads the
    // colors of the .bmf material in the order ambient, diffuse (with the alpha of the record), emissive, specular, and
    // stores power * 100.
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
    // Bit 0 ambient, 1 diffuse, 2 emissive, 3 specular: set = color of the material, clear = color of the vertex.
    int materialSources;               // 0x98
    int flags;                         // 0x9c
    int zBias;                         // 0xa0
    std::string name;                  // 0xa4
    // From the .bmf file, only copied.
    int unkb4;                         // 0xb4
    int surfaceId;                     // 0xb8: number of the surface (0..19), -1 = none
    int effectKind;                    // 0xbc: kind of effect
    int drawLast;                      // 0xc0: drawn after the other transparent parts; Assign clears it
    // Only set to 0 (they are not copied by Assign).
    int unkc4;                         // 0xc4
    int unkc8;                         // 0xc8
    int unkcc;                         // 0xcc
    int unkd0;                         // 0xd0
};

#endif
