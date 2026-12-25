#pragma once
// Formerly include/unk_4acd60.h.
#include "vid_image.h"
#include "glyph_record.h"

// Method-only views extend existing layouts without changing shared declarations.
class BitmapOps : public VidImage {
public:
    void Downsample(int xShift, int yShift, int outputFormat); // 0x4acd60
    // 2026-12-18 (iteration 268): Resize is defined here now (src/unk_4aaca0.cpp, was the free ResizeBilinear / FUN_004ac920); parameters
    // unsigned (the div / jb code). Old line:
#if 0
    void Resize(int width, int height, int outputFormat);      // 0x4ac920
#endif
    void Resize(unsigned int newWidth, unsigned int newHeight, unsigned int outputFormat); // 0x4ac920: bilinear, outputFormat -1 keeps the format
    void Blit(VidImage* source, int x, int y, int sourceX, int sourceY, int w, int h); // 0x4ad110
};
#include "glyph_font.h"
// 2026-12-15 (iteration 235): GlyphColor, GlyphTail and WrappedGlyphFont moved to include/glyph_font.h (one font class with the
// former TextRenderer of include/unk_481390.h: lineH is lineHeight, unknown138 holds wrapLineHeight). Old text:
#if 0
class RenderDevice;
class Camera;
struct GlyphColor { // empty out-of-line dtor (0x402c90) gives the original's EH unwind states
    unsigned value;
    ~GlyphColor() {}
    GlyphColor& operator=(unsigned v) { value = v; return *this; }
    operator unsigned() const { return value; }
};
struct GlyphTail { char pad[8]; ~GlyphTail() {} };
class WrappedGlyphFont {
public:
    // Former GlyphFont members (merged 2026-12-15, iteration 219; see include/unk_4aa430.h).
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
    WrappedGlyphFont(RenderDevice* device, const char* fontName, float scaleX, float scaleY); // 0x4a9520
    ~WrappedGlyphFont();                                         // 0x4a95d0
    void CreateTexture(RenderDevice* device, VidImage* image);   // 0x4a9660
    void Printf(RenderDevice* device, float x, float y, const char* format, ...); // 0x4a9740 (cdecl)
    void Print(RenderDevice* device, float x, float y, const char* text, int flags, float sx, float sy); // 0x4a97a0
    void DrawNameTag(RenderDevice* device, Camera* camera, Vec3Slot* position, const char* name, float scale); // 0x4a9b00
    void DrawNameTagWide(RenderDevice* device, Camera* camera, Vec3Slot* position,
                         const unsigned short* text, float scale); // 0x4a9b40: camera-facing billboard text
    void PrintWrapped(RenderDevice* device, float x, float y,
                      const unsigned short* text, int flags, float sx, float sy); // 0x4aa690
    void PrintWide(RenderDevice* device, float x, float y,
                   const unsigned short* text, int flags, float sx, float sy); // 0x4a97f0
    GlyphColor color;           // 0x120
    char unknown124[0xc];
    char wrapping;              // 0x130
    char unknown131[3];
    float wrapWidth;            // 0x134
    char unknown138[0x10];
    GlyphTail tail;             // 0x148; allocated size is 0x150
};
#endif
int BoxesOverlap(float*, float*, float*, float*, float*, float*);
