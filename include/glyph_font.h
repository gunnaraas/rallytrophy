// The game's bitmap font (WrappedGlyphFont: ctor 0x4a9520, dtor 0x4a95d0, 0x150 bytes; code in src/glyph_font.cpp).
// 2026-12-15 (iteration 235): one font class. It was declared twice: as WrappedGlyphFont in include/unk_4acd60.h (the font
// TU's view) and as TextRenderer in include/unk_481390.h / include/loading_replay.h (the callers' view, with lineHeight,
// SetScale / SetScaleX / SetColorObj and the 0x4243b0 SetColor); Game's five font pointers hold WrappedGlyphFont objects
// (Game::CreateTextRenderers 0x430cf0). Include after Sprite, Color and ColorArg (include/unk_481390.h includes this file
// where TextRenderer was).
#ifndef GLYPH_FONT_H
#define GLYPH_FONT_H

class RenderDevice;
class Camera;
class VidImage;
class Vec2;
// 2026-12-22 (iteration 288): the name-tag position is a Vec3 (DrawNameTagWide copies it with Vec3's copy constructor; Vec3Slot is
// the spline parameter block). Previous line (commit 616d4ef): `class Vec3Slot;`.
class Vec3;
struct FontGlyph;
// 2026-12-15 (iteration 238): GlyphColor is Color (include/color.h: the same ARGB word with the empty out-of-line dtor 0x402c90; its
// operator unsigned moved there). Old text:
#if 0
struct GlyphColor { // empty out-of-line dtor (0x402c90) gives the original's EH unwind states
    unsigned value;
    ~GlyphColor() {}
    operator unsigned() const { return value; } // the font's own quads read the colour through it (PrintWide keeps 9 differing bytes)
};
#endif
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
    int lineHeight;         // 0x2c (was lineH here, lineHeight in TextRenderer)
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
#if 0 // 2026-12-22 (iteration 288): the position is a Vec3 (commit 616d4ef). Old lines:
    void DrawNameTag(RenderDevice* device, Camera* camera, Vec3Slot* position, const char* name, float scale); // 0x4a9b00
    void DrawNameTagWide(RenderDevice* device, Camera* camera, Vec3Slot* position,
                         const unsigned short* text, float scale); // 0x4a9b40: camera-facing billboard text
#endif
    void DrawNameTag(RenderDevice* device, Camera* camera, Vec3* position, const char* name, float scale); // 0x4a9b00
    void DrawNameTagWide(RenderDevice* device, Camera* camera, Vec3* position,
                         const unsigned short* text, float scale); // 0x4a9b40: camera-facing billboard text
    void PrintWrapped(RenderDevice* device, float x, float y,
                      const unsigned short* text, int flags, float sx, float sy); // 0x4aa690
    void PrintWide(RenderDevice* device, float x, float y,
                   const unsigned short* text, int flags, float sx, float sy); // 0x4a97f0
    // From TextRenderer: the setters its callers use.
    void SetScaleX(float x) { scaleX = x; }
    // 2026-12-24 (iteration 340): inline call sites that TrackSelectMenu::Run needs (include/input_state.h); the names are ours.
    void SetScaleY(float y) { scaleY = y; }
    float GetScaleX() const { return scaleX; }
    float GetScaleY() const { return scaleY; }
    void SetScale(float x, float y)
    {
        scaleX = x;
        scaleY = y;
    }
    void SetColor(ColorArg c) { color.value = c.value; } // 0x4243b0: stores the argb at +0x120 (ret 4); never expanded (by-value class argument)
    // The plain-dword overload, folded with the one above (identical code): TrackSelectMenu::DrawDetails / DrawDescription push the
    // colour word to 0x4243b0 while the other callers build the ColorArg in the argument slot (iteration 235; it was declared on the
    // TF_Text / TSG_Font views of src/track_select_menu.cpp).
    // 2026-12-24 (iteration 343): that one takes a Color and is an inline member too: the linker folds inline functions only with each other, and the original has one copy.
    void SetColor(Color c) { color.value = c.value; }
    // Inline colour setter taking a Color temporary; the menu frames' title blocks need this form (0x43cc50).
    void SetColorObj(const Color& c) { color.value = c.value; }
    // 2026-12-15 (iteration 238): GlyphColor is Color; old text:
#if 0
    GlyphColor color;           // 0x120
#endif
    Color color;                // 0x120 (empty dtor: an EH unwind state of the ctor 0x4a9520)
    char unknown124[0xc];
    // 2026-12-15 (iteration 235): fakematch: the explicit padding `char unknown131[3];` of the former declaration is left out (the float
    // at 0x134 aligns by itself, layout unchanged); chosen for its count: LoadConfig 0x411600 (symbol count mod 64) is exact with it
    // gone and off with it (k-probes in analysis/NOTES.md, iteration 235). All six reactors exact.
    char wrapping;              // 0x130: Print goes through PrintWrapped (0x131..0x133 are alignment padding)
    float wrapWidth;            // 0x134: line width of PrintWrapped
    float wrapLineHeight;       // 0x138: the callers store lineHeight * scale here with wrapping
    char unknown13c[0xc];
    GlyphTail tail;             // 0x148; allocated size is 0x150
};

#endif
