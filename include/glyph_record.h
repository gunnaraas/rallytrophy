// Bitmap font: glyph table and wide-character measuring. The loader is 0x4aa9c0.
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

#endif
