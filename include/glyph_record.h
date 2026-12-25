// Bitmap font (0x4aa430-0x4aac50): glyph table + wide-char measuring. Layout from the loader 0x4aa9c0.
// Formerly include/unk_4aa430.h.
#ifndef UNK_W1_H
#define UNK_W1_H
#include "race.h"
#include "vid_image.h"

struct FontGlyph {          // 0x1c bytes, read from the .inf file
    int a;                  // 0x0
    int w;                  // 0x4 (0 = glyph absent)
    int b;                  // 0x8
    float u0, v0, u1, v1;   // 0xc: texture rectangle of the glyph
};

// 2026-12-15 (iteration 219): GlyphFont is merged into WrappedGlyphFont (include/unk_4acd60.h): the original's WrappedGlyphFont
// unwinds the atlas Sprite at 0x48 directly (ehcheck.py), not through a GlyphFont base destructor. Old declaration:
#if 0
class GlyphFont {
public:
    FontGlyph* glyphs;      // 0x0
    char unk4[4];
    unsigned short* ids;    // 0x8
    unsigned short* map;    // 0xc
    char unk10[0xc];
    float scaleX;           // 0x1c
    float scaleY;           // 0x20
    int spaceW;             // 0x24
    int spacing;            // 0x28
    int lineH;              // 0x2c
    int mapCount;           // 0x30
    int firstChar;          // 0x34
    char unk38[4];
    int glyphCount;         // 0x3c
    char unk40[8];
    Sprite sprite;          // 0x48: the glyph atlas as a material
    VidImage* texture;      // 0x11c: font image, freed once it is uploaded

    float GetWidth(const char* text, int raw);                 // 0x4aa430
    float GetWidthW(const unsigned short* text, int raw);      // 0x4aa460
    Vec2 Measure(const unsigned short* text, float sx, float sy); // 0x4aa5a0: size of the text block
    void Load(const char* name);                               // 0x4aa9c0
};
#endif

#endif
