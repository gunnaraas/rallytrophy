#pragma once
#include "vid_image.h"
#include "glyph_record.h"

// Method-only views extend existing layouts without changing shared declarations.
class BitmapOps : public VidImage {
public:
    void Downsample(int xShift, int yShift, int outputFormat); // 0x4acd60
    // parameters unsigned (the div / jb code).
    void Resize(unsigned int newWidth, unsigned int newHeight, unsigned int outputFormat); // 0x4ac920: bilinear, outputFormat -1 keeps the format
    void Blit(VidImage* source, int x, int y, int sourceX, int sourceY, int w, int h); // 0x4ad110
};
#include "glyph_font.h"
int BoxesOverlap(float*, float*, float*, float*, float*, float*);
