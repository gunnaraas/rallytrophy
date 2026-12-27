#pragma once
// Formerly include/unk_4acd60.h.
#include "vid_image.h"
#include "glyph_record.h"

// Method-only views extend existing layouts without changing shared declarations.
class BitmapOps : public VidImage {
public:
    void Downsample(int xShift, int yShift, int outputFormat); // 0x4acd60
    // 2026-12-18 (iteration 268): Resize is defined here now (src/unk_4aaca0.cpp, was the free ResizeBilinear / FUN_004ac920); parameters
    // unsigned (the div / jb code).
    void Resize(unsigned int newWidth, unsigned int newHeight, unsigned int outputFormat); // 0x4ac920: bilinear, outputFormat -1 keeps the format
    void Blit(VidImage* source, int x, int y, int sourceX, int sourceY, int w, int h); // 0x4ad110
};
#include "glyph_font.h"
// 2026-12-15 (iteration 235): GlyphColor, GlyphTail and WrappedGlyphFont moved to include/glyph_font.h (one font class with the
// former TextRenderer of include/unk_481390.h: lineH is lineHeight, unknown138 holds wrapLineHeight).
int BoxesOverlap(float*, float*, float*, float*, float*, float*);
