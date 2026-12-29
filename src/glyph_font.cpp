// The WrappedGlyphFont/GlyphFont text module, one translation unit (0x4a9520..0x4aac20, ending at the ctype<wchar_t>::id pair).
// Evidence: 0x579bd8 (Printf text), 0x579fd8 (its wide copy) and 0x57a7d8 (Print/GetWidth/DrawNameTag wide copy) are
// referenced only from this range (0x4a974b..0x4a97d3, 0x4a9b09/0x4a9b29, 0x4aa439/0x4aa44d), so they are file-statics of
// one source file; the three buffers are contiguous in .bss.
// The sprite's colour is indexed through its array: indexing the member itself costs 34 bytes in DrawNameTagWide.
#define LOADING_SCREEN_FULL_LAYOUT
#define SPRITE_EH_LAYOUT
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "model_triangle_cache.h"
#include "loading_screen.h"
#include "bitmap_ops.h"
#include "x87_xform.h"
#include <stdlib.h>
#include "race.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "glyph_record.h"
// Bitmap font helpers 0x4aa430-0x4aac50 (GetWidth/Measure/Load) plus tiny stubs.

extern "C" size_t __cdecl wcslen(const unsigned short* s);   // wcslen

extern "C" size_t __cdecl wcslen(const unsigned short* s);   // wcslen
#include "font_pen.h"
// The definitions without initialiser are in the original's order: with a precompiled header the compiler
// lays them out from the last to the first.
static unsigned short g_printText[0x800];  // wide copy of Print's text [0x57a7d8]
static unsigned short g_printfWideText[0x400];  // its wide copy [0x579fd8]
static char g_printfText[0x400];            // formatted text of Printf [0x579bd8]
// g_printText is 0x800 entries: nothing else uses the 2048 bytes behind it.

// FUNCTION: RALLYTROPHY 0x4a9520
// The two EH states before the Sprite unwinds come from the GlyphColor (0x120) and GlyphTail (0x148) members
// with empty inline destructors (original calls the shared empty dtor 0x402c90).
WrappedGlyphFont::WrappedGlyphFont(RenderDevice* device, const char* fontName, float sx, float sy)
{
    texture = 0;
    color.value = 0xffffffff;
    Load(fontName);
    CreateTexture(device, texture);
    VidImage* image = texture;
    wrapping = 0;
    scaleX = sx;
    scaleY = sy;
    delete image;
    texture = 0;
}

// FUNCTION: RALLYTROPHY 0x4a95d0
WrappedGlyphFont::~WrappedGlyphFont()
{
    delete map;
    delete glyphs;
    delete ids;
    delete sprite.texture;
    delete texture;
}

// FUNCTION: RALLYTROPHY 0x4a9660
// Uploads the font image as the glyph atlas texture and sets up the atlas material.
// A local reads sprite.flags right after the texture store, because the original loads it before the zero stores.
void WrappedGlyphFont::CreateTexture(RenderDevice* device, VidImage* image)
{
    VidDevice* textures = device->textures;
    sprite.texture = textures->MakeTextureFromImage(new Texture("font"), image, 0x840, 0);
    int flags = sprite.flags;
    sprite.emissive.v[0] = 0;
    sprite.emissive.v[1] = 0;
    sprite.emissive.v[2] = 0;
    sprite.emissive[3] = 0;
    sprite.ambient[0] = 0;
    sprite.ambient[1] = 0;
    sprite.ambient[2] = 0;
    sprite.ambient[3] = 0;
    sprite.unk14 = 0;
    sprite.unk10 = 0;
    sprite.materialSources = 13;
    sprite.srcBlend = 5;
    sprite.destBlend = 6;
    sprite.flags = flags | 2;
    sprite.alphaOp = 4;
}

// FUNCTION: RALLYTROPHY 0x4a9740
void WrappedGlyphFont::Printf(RenderDevice* device, float x, float y, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    vsprintf(g_printfText, format, args);
    AnsiToWide(g_printfWideText, g_printfText, -1);
    PrintWide(device, x, y, g_printfWideText, 0, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x4a97a0
void WrappedGlyphFont::Print(RenderDevice* device, float x, float y, const char* text, int flags, float sx, float sy)
{
    AnsiToWide(g_printText, text, -1);
    PrintWide(device, x, y, g_printText, flags, sx, sy);
}

// FUNCTION: RALLYTROPHY 0x4a97f0
// Draws a wide string glyph by glyph at (x, y), scaled by sx and sy; the pen position is kept unscaled. With flags bit 0 the text is centred on (x, y),
// otherwise it grows and shrinks about its own centre. A character that the font lacks is drawn as entry 5 of the map.
// pen is one variable (no `left`) and the scaled steps are written out at each use, as in the sibling Measure 0x4aa5a0. With a
// `bearing` local, `pen += bearing` and the later `pen += advance` are fused into one tree behind the vf68 call, and pen then
// leaves the x87 stack (768 bytes).
// History: analysis/history/glyph_font.md
void WrappedGlyphFont::PrintWide(RenderDevice* device, float x, float y, const unsigned short* text, int flags,
                                 float sx, float sy)
{
    if (wrapping) {
        PrintWrapped(device, x, y, text, flags, sx, sy);
        return;
    }
    int count = wcslen((const wchar_t*)text);
    if (count == 0)
        return;
    float pen = x; // unscaled x position of the next glyph, reported through FontPen::end
    float baseY = y;
    device->SetMaterial(&sprite);
    SpriteQuad quad;
    quad.color = color;
    quad.scale = 1.0f;
    Vec2 size = Measure(text, sx, sy); // the text size, then reused as the pen position (same slots as the original)
    if (!(flags & 1)) {
        size.x = x - (size.x - size.x / sx) * 0.5;
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the outer parentheses mean nothing to a reader; without them, as in the x line, 776 bytes instead of 782.
        size.y = y - ((size.y - size.y / sy) * 0.5);
    } else {
        size.x = x - size.x * 0.5;
        size.y = y - size.y * 0.5;
    }
    for (int i = 0; i < count; i++) {
        unsigned short c = text[i];
        if (c == 32) {
            pen += spaceW * scaleX;
            size.x += spaceW * scaleX * sx;
        } else if (c == 10) {
            pen = x;
            size.x = x;
            baseY += lineHeight * scaleY;
            size.y += lineHeight * scaleY * sy;
        } else {
            int index = c - firstChar;
            if (index < 0 || index >= mapCount)
                index = 5;
            FontGlyph* glyph = &glyphs[map[index]];
            if (glyph->width != 0) {
                pen += glyph->spaceBefore * scaleX;
                size.x += glyph->spaceBefore * scaleX * sx;
                quad.position[0].x = size.x;
                quad.position[1].x = (glyph->width * scaleX) * sx + size.x;
                quad.position[0].y = size.y;
                quad.position[1].y = lineHeight * scaleY * sy + size.y;
                quad.uv[0].x = glyph->u0;
                quad.uv[0].y = glyph->v0;
                quad.uv[1].x = glyph->u1;
                quad.uv[1].y = glyph->v1;
                device->DrawSpriteQuad(&quad);
                pen += ((float)glyph->spaceAfter + spacing + glyph->width) * scaleX;
                size.x += ((float)glyph->spaceAfter + spacing + glyph->width) * scaleX * sx;
            }
        }
    }
    FontPen::end.x = pen;
    FontPen::end.y = baseY;
}

// FUNCTION: RALLYTROPHY 0x4a9b00
// Draws a name above `position` in the scene, see DrawNameTagWide.
void WrappedGlyphFont::DrawNameTag(RenderDevice* device, Camera* camera, Vec3* position, const char* name, float scale)
{
    AnsiToWide(g_printText, name, -1);
    DrawNameTagWide(device, camera, position, g_printText, scale);
}

// FUNCTION: RALLYTROPHY 0x4a9b40
// Compute depth first, then `Vec3 cursor = *(const Vec3*)position;`; Vec3 copies are component-wise `.x = .x`
// assignments. Keep all four colour stores before the normals, u2 stores before v2, and `if (count > 0) for (...)`
// around the loop. Draws a wide string as camera-facing glyph quads (a player's name tag), one DrawQuad per glyph.
// History: analysis/history/text_renderer_name_tag.md
void WrappedGlyphFont::DrawNameTagWide(RenderDevice* device, Camera* camera, Vec3* position,
                                       const unsigned short* text, float scale)
{
    int count = (int)wcslen((const wchar_t*)text);
    if (count == 0)
        return;
    float width = GetWidthW(text, 1) * scale;
    float height = lineHeight * scale;
    Vec3* right = &camera->Right();
    Vec3* up = &camera->Up();
    int mirrored = device->GetRenderState(RS_MIRRORED);
    const float* m = device->GetViewMatrix();
    float depth = m[6] * position->y + m[10] * position->z + m[2] * position->x + m[14];
    Vec3 cursor = *position;
    cursor -= *right * (width * 0.5f);
    cursor += *up * (height * 0.5f);
    sprite.emissive.v[0] = color.r * (1.0f / 255.0f);
    sprite.emissive.v[1] = color.g * (1.0f / 255.0f);
    sprite.emissive.v[2] = color.b * (1.0f / 255.0f);
    SceneVertex v[4];
    v[0].color = color;
    v[1].color = color;
    v[2].color = color;
    v[3].color = color;
    v[0].normal = -camera->Forward();
    v[1].normal = -camera->Forward();
    v[2].normal = -camera->Forward();
    v[3].normal = -camera->Forward();
    v[0].u2 = 0;
    v[1].u2 = 0;
    v[2].u2 = 0;
    v[3].u2 = 0;
    v[0].v2 = 0;
    v[1].v2 = 0;
    v[2].v2 = 0;
    v[3].v2 = 0;
    Vec3 lineStart = cursor;
    if (count > 0)
    for (const unsigned short* p = text; count > 0; p++, count--) {
        unsigned short c = *p;
        if (c == ' ') {
            cursor += *right * (float)spaceW * scale;
        } else if (c == '\n') {
            lineStart -= *up * scale * (float)lineHeight;
            cursor = lineStart;
        } else {
            int index = c - firstChar;
            if (index < 0 || index >= mapCount)
                index = 5;
            FontGlyph* glyph = &glyphs[map[index]];
            int glyphW = glyph->width;
            if (glyphW == 0)
                continue;
            cursor += *right * (float)glyph->spaceBefore * scale;
            float quadW = glyphW * scale;
            v[0].position.x = cursor.x; v[0].position.y = cursor.y; v[0].position.z = cursor.z;
            v[1].position.x = cursor.x; v[1].position.y = cursor.y; v[1].position.z = cursor.z;
            v[2].position.x = cursor.x; v[2].position.y = cursor.y; v[2].position.z = cursor.z;
            v[3].position.x = cursor.x; v[3].position.y = cursor.y; v[3].position.z = cursor.z;
            if (!mirrored) {
                v[1].position += *right * quadW;
                v[2].position += *right * quadW;
                v[2].position -= *up * scale * (float)lineHeight;
                v[3].position -= *up * scale * (float)lineHeight;
                v[0].u = v[3].u = glyph->u0;
                v[0].v = v[1].v = glyph->v0;
                v[1].u = v[2].u = glyph->u1;
                v[2].v = v[3].v = glyph->v1;
            } else {
                v[2].position += *right * quadW;
                v[3].position += *right * quadW;
                v[1].position -= *up * scale * (float)lineHeight;
                v[2].position -= *up * scale * (float)lineHeight;
                v[0].u = v[1].u = glyph->u0;
                v[0].v = v[3].v = glyph->v0;
                v[2].u = v[3].u = glyph->u1;
                v[1].v = v[2].v = glyph->v1;
            }
            cursor += *right * scale * ((float)glyph->spaceAfter + spacing + glyph->width);
            device->DrawQuad(v, &sprite, depth);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4aa430
// The width of the widest line; raw = 1 leaves out scaleX.
float WrappedGlyphFont::GetWidth(const char* text, int raw)
{
    AnsiToWide(g_printText, text, -1);
    return GetWidthW(g_printText, raw);
}

// FUNCTION: RALLYTROPHY 0x4aa460
// Re-read the glyph through `glyphs[map[idx]]` at every use (no FontGlyph* local) so the sum is emitted b, w, a.
// Guarded do-while: `if (i < len) { p = text; do {...} while (i < len); }`.
// History: analysis/history/glyph_font.md
float WrappedGlyphFont::GetWidthW(const unsigned short* text, int raw)
{
    float maxW = 0.0f;
    float w = 0.0f;
    for (unsigned i = 0; i < wcslen(text); i++) {
        int notLast = i < wcslen(text) - 1;
        unsigned short c = text[i];
        if (c == ' ') {
            w += spaceW;
        } else if (c == '\n') {
            if (w > maxW) maxW = w;
            w = 0.0f;
        } else {
            int idx = c - firstChar;
            if (idx < 0 || idx >= mapCount) idx = 5;
            if (glyphs[map[idx]].width) {
                w += glyphs[map[idx]].spaceBefore + glyphs[map[idx]].width + glyphs[map[idx]].spaceAfter;
                if (notLast) w += spacing;
            }
        }
    }
    if (w > maxW) maxW = w;
    if (raw == 0) return maxW * scaleX;
    return maxW;
}
// FUNCTION: RALLYTROPHY 0x4aa5a0
// The size of a text on the screen. After a line break the width starts again, so it is that of the last line only.
// Returns the size through a hidden by-value Vec2 return pointer (eax = out); the caller PrintWide 0x4a97f0 gets
// an extra EH state.
// History: analysis/history/glyph_font.md
Vec2 WrappedGlyphFont::Measure(const unsigned short* text, float sx, float sy)
{
    Vec2 size;
    size.x = 0.0f;
    int n = (int)wcslen(text);
    size.y = 0.0f;
    size.x = 0.0f;
    for (int i = 0; i < n; i++) {
        unsigned short c = text[i];
        if (c == ' ') {
            size.x += spaceW * scaleX * sx;
        } else if (c == '\n') {
            size.x = 0.0f;
            size.y += lineHeight * scaleY * sy;
        } else {
            int idx = c - firstChar;
            if (idx < 0 || idx >= mapCount) idx = 5;
            if (glyphs[map[idx]].width) {
                size.x += ((float)glyphs[map[idx]].spaceBefore + glyphs[map[idx]].width + glyphs[map[idx]].spaceAfter + spacing) * scaleX * sx;
            }
        }
    }
    size.y += lineHeight * scaleY * sy;
    return size;
}

unsigned short g_wrappedText[4096];  // 0x577bcc

// FUNCTION: RALLYTROPHY 0x4aa690
// Breaks the text into lines of at most wrapWidth pixels (in g_wrappedText) and prints them.
// The lw temp is assigned inside the else branch (not in the condition); keep decl order float line, word, int
// start, out, i.
// History: analysis/history/boxes_overlap.md
void WrappedGlyphFont::PrintWrapped(RenderDevice* device, float x, float y,
                                   const unsigned short* text, int flags, float sx, float sy)
{
    int n = (int)wcslen(text);
    if (n) {
        device->SetMaterial(&sprite);
        SpriteQuad quad;
        quad.color = color;
        quad.scale = 1.0f;
        float line = 0.0f;
        float word = 0.0f;
        int start = 0, out = 0, i = 0;
        for (; i < n; ++i) {
            unsigned short c = text[i];
            char separator = 0;
            if (c == 32 || c == 10) separator = 1;
            int advance = 0;
            if (c == 32) advance = spaceW;
            else if (!separator) {
                int index = c - firstChar;
                int glyph = 0;
                if (index >= 0 && index < mapCount) glyph = map[index];
                FontGlyph* g = glyphs + glyph;
                advance = g->spaceAfter + g->width + spacing + g->spaceBefore;
            }
            advance = (int)((float)advance * scaleX);
            if (separator || word + (float)advance >= wrapWidth) {
                float fa = (float)advance;
                float lw;
                if (word + fa >= wrapWidth) {
                    word = 0.0f;
                    for (int k = start; k < i; k++) g_wrappedText[out++] = text[k];
                    g_wrappedText[out++] = 10;
                    start = i;
                    --i;
                    line = 0.0f;
                } else if (line + word >= wrapWidth) {
                    g_wrappedText[out++] = 10;
                    line = 0.0f;
                } else {
                    lw = line + word; word = 0.0f;
                    for (int k = start; k < i; k++) g_wrappedText[out++] = text[k];
                    line = lw + fa;
                    g_wrappedText[out++] = text[i];
                    start = i + 1;
                }
            } else word += (float)advance;
        }
        if (word + line >= wrapWidth) g_wrappedText[out++] = 10;
        for (int k = start; k < i; k++) g_wrappedText[out++] = text[k];
        g_wrappedText[out] = 0;
        wrapping = 0;
        PrintWide(device, x, y, g_wrappedText, flags, sx, sy);
        wrapping = 1;
    }
}

// FUNCTION: RALLYTROPHY 0x4aa9c0
// Reads the picture <name>.tga and the glyph table. The path with .inf is built but not used: the original opens `name` without an extension.
void WrappedGlyphFont::Load(const char* name)
{
    char path[256];
    sprintf(path, "%s%s", name, ".tga");
    texture = new VidImage(path);
    sprintf(path, "%s%s", name, ".inf");
    File* f = new File(name, 0x81);
    f->Read(&spaceW, 4);
    f->Read(&spacing, 4);
    f->Read(&scaleX, 4);
    f->Read(&scaleY, 4);
    f->Read(&lineHeight, 4);
    f->Read(&firstChar, 4);
    f->Read(&mapCount, 4);
    f->Read(&glyphCount, 4);
    int n = glyphCount;
    unsigned short* ids2 = (unsigned short*)operator new(n * 2);
    ids = ids2;
    glyphs = (FontGlyph*)operator new(n * 0x1c);
    int m = mapCount;
    map = (unsigned short*)operator new(m * 2);
    for (int i = 0; i < n; i++) f->Read(ids2 + i, 2);
    for (int j = 0; j < n; j++) f->Read(glyphs + j, 0x1c);
    for (int k = 0; k < m; k++) f->Read(map + k, 2);
    f->Close();
    delete f;
}

// 0x579bd0, where the last printed line ended (unscaled x, base y; read by GetDefaultPoint 0x439080). The original guards its
// destructor, which VC6 does for static data members; the class name is ours.
// The member is kept out of include/glyph_font.h: a static member there renumbers the _$E symbols of every includer.
// The _$E block is the initialiser of the static member (wrapper 0x4aabc0, ctor thunk 0x4aabd0, atexit registration 0x4aabf0,
// guarded empty destructor 0x4aac00).
Vec2 FontPen::end(0.0f, 0.0f);

// FUNCTION: RALLYTROPHY 0x4aabc0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4aabd0
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x4aabf0
// SYMBOL: _$E22

// FUNCTION: RALLYTROPHY 0x4aac00
// SYMBOL: _$E20
