// The 2D sprite/material class Sprite.
#ifndef SPRITE_H
#define SPRITE_H

#include "texture.h"
#include "color.h"

// Four floats (r, g, b, a). The empty constructor and destructor must stay for the match.
struct SpriteColor {
    SpriteColor() {}
    ~SpriteColor() {}
    float v[4];
};

// A 2D sprite/material (0xd4 bytes; ctors 0x4a8580/0x4a85e0, dtor 0x4a86d0).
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
    SpriteColor diffuse;               // 0x40
    SpriteColor specular;              // 0x50
    SpriteColor emissive;              // 0x60
    SpriteColor ambient;               // 0x70
    float power;                       // 0x80
    Color textureFactor;               // 0x84
    SpriteColor factorColor;           // 0x88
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
