#pragma once
#include "unk_4aaca0.h"
#include "unk_4aa430.h"

// Method-only views extend existing layouts without changing shared declarations.
class BitmapOps : public VidImage {
public:
    void Downsample(int xShift, int yShift, int outputFormat); // 0x4acd60
    void Resize(int width, int height, int outputFormat);      // 0x4ac920
    void Blit(VidImage* source, int x, int y, int sourceX, int sourceY, int w, int h); // 0x4ad110
};
class RenderDevice;
class Camera;
struct GlyphColor { // empty out-of-line dtor (0x402c90) gives the original's EH unwind states
    unsigned value;
    ~GlyphColor() {}
    GlyphColor& operator=(unsigned v) { value = v; return *this; }
    operator unsigned() const { return value; }
};
struct GlyphTail { char pad[8]; ~GlyphTail() {} };
class WrappedGlyphFont : public GlyphFont {
public:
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
int FUN_004ad1d0(float*, float*, float*, float*, float*, float*);
