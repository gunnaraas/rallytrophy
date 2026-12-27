// Bitmap font (0x4aa430-0x4aac50): glyph table + wide-char measuring. Layout from the loader 0x4aa9c0.
// Formerly include/unk_4aa430.h.
#ifndef UNK_W1_H
#define UNK_W1_H
#include "race.h"
#include "vid_image.h"

struct FontGlyph {          // 0x1c bytes, read from the .inf file
    int spaceBefore;        // 0x0
    int width;              // 0x4 (0 = glyph absent)
    int spaceAfter;         // 0x8
    float u0, v0, u1, v1;   // 0xc: texture rectangle of the glyph
};

// 2026-12-15 (iteration 219): GlyphFont is merged into WrappedGlyphFont (include/unk_4acd60.h): the original's WrappedGlyphFont
// unwinds the atlas Sprite at 0x48 directly (ehcheck.py), not through a GlyphFont base destructor.

#endif
