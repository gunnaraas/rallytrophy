// The 2D sprite/material class Sprite (moved from include/unk_481390.h, 2026-12-15, iteration 238; unk_481390.h includes this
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
struct SpriteBase {
    ~SpriteBase() {}
};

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
#ifdef SPRITE_EH_LAYOUT
    void InitDefaults();               // 0x4a8710
#endif
    // 2026-12-15 (iteration 239): Assign is declared for every user (the Car's material copy loop calls it; was MaterialSprite::Assign);
    // it was under SPRITE_EH_LAYOUT with InitDefaults.
    void Assign(const Sprite* other);  // 0x4a87f0
    Texture* texture;                  // 0x00
    int unk04;                         // 0x04
    int unk08;                         // 0x08
    int unk0c;                         // 0x0c
    int unk10;                         // 0x10
    int unk14;                         // 0x14
    int unk18;                         // 0x18
    int unk1c;                         // 0x1c
    int unk20;
    int unk24;                         // 0x24
    int unk28;                         // 0x28
    int unk2c;
    int unk30;                         // 0x30
    int unk34;                         // 0x34
    int unk38;                         // 0x38
    int unk3c;                         // 0x3c
#ifdef SPRITE_EH_LAYOUT
    SpriteColor unk40;                 // 0x40
    SpriteColor unk50;                 // 0x50
    SpriteColor unk60;                 // 0x60
    SpriteColor unk70;                 // 0x70
#else
    float unk40[4];                    // 0x40
    float unk50[4];                    // 0x50
    float unk60[4];                    // 0x60
    float unk70[4];                    // 0x70
#endif
    int unk80;                         // 0x80
#ifdef SPRITE_EH_LAYOUT
    SpriteFlag unk84;                  // 0x84
#else
    int unk84;                         // 0x84
#endif
#ifdef SPRITE_EH_LAYOUT
    SpriteColor unk88;                 // 0x88
#else
    float unk88[4];                    // 0x88
#endif
    int unk98;                         // 0x98
    int unk9c;                         // 0x9c
    int unka0;                         // 0xa0
    std::string name;                  // 0xa4
    int unkb4;                         // 0xb4
    int unkb8;                         // 0xb8
    int unkbc;                         // 0xbc
    int unkc0;                         // 0xc0
    int unkc4;                         // 0xc4
    int unkc8;                         // 0xc8
    int unkcc;                         // 0xcc
    int unkd0;                         // 0xd0
};

#endif
