// Bitmap font helpers 0x4aa430-0x4aac50 (GetWidth/Measure/Load) plus tiny stubs.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "unk_4aa430.h"
#include "rallytrophy.h"

void FUN_004b7670(unsigned short* dst, const char* src, int len); // 0x4b7670
extern "C" size_t __cdecl FUN_004c2414(const unsigned short* s);   // wcslen
extern unsigned short DAT_0057a7d8[];
extern float DAT_004e134c;
extern float DAT_00579bd0;
extern float DAT_00579bd4;
extern void __cdecl FUN_004aac00();

// FUNCTION: RALLYTROPHY 0x4aa430
float GlyphFont::GetWidth(const char* text, int raw)
{
    FUN_004b7670(DAT_0057a7d8, text, -1);
    return GetWidthW(DAT_0057a7d8, raw);
}

// FUNCTION: RALLYTROPHY 0x4aa460
// Re-read the glyph through `glyphs[map[idx]]` at every use (no FontGlyph* local) so the sum is emitted b, w, a.
// Guarded do-while: `if (i < len) { p = text; do {...} while (i < len); }`.
// History: analysis/history/unk_4aa430.md
float GlyphFont::GetWidthW(const unsigned short* text, int raw)
{
    float maxW = 0.0f;
    float w = 0.0f;
    for (unsigned i = 0; i < FUN_004c2414(text); i++) {
        int notLast = i < FUN_004c2414(text) - 1;
        unsigned short c = text[i];
        if (c == ' ') {
            w += spaceW;
        } else if (c == '\n') {
            if (w > maxW) maxW = w;
            w = 0.0f;
        } else {
            int idx = c - firstChar;
            if (idx < 0 || idx >= mapCount) idx = 5;
            if (glyphs[map[idx]].w) {
                w += glyphs[map[idx]].a + glyphs[map[idx]].w + glyphs[map[idx]].b;
                if (notLast) w += spacing;
            }
        }
    }
    if (w > maxW) maxW = w;
    if (raw == 0) return maxW * scaleX;
    return maxW;
}
// FUNCTION: RALLYTROPHY 0x4aa5a0
// NOTE: real signature is (out, text, sx, sy); the old (text, sx, sy, out) order was wrong
// Returns the size through a hidden by-value Vec2 return pointer (eax = out); the caller PrintWide 0x4a97f0 gets
// an extra EH state.
// History: analysis/history/unk_4aa430.md
Vec2 GlyphFont::Measure(const unsigned short* text, float sx, float sy)
{
    Vec2 size;
    size.x = 0.0f;
    int n = (int)FUN_004c2414(text);
    size.y = 0.0f;
    size.x = DAT_004e134c;
    for (int i = 0; i < n; i++) {
        unsigned short c = text[i];
        if (c == ' ') {
            size.x += spaceW * scaleX * sx;
        } else if (c == '\n') {
            size.x = DAT_004e134c;
            size.y += lineH * scaleY * sy;
        } else {
            int idx = c - firstChar;
            if (idx < 0 || idx >= mapCount) idx = 5;
            if (glyphs[map[idx]].w) {
                size.x += ((float)glyphs[map[idx]].a + glyphs[map[idx]].w + glyphs[map[idx]].b + spacing) * scaleX * sx;
            }
        }
    }
    size.y += lineH * scaleY * sy;
    return size;
}

// FUNCTION: RALLYTROPHY 0x4aabd0
void FUN_004aabd0()
{
    DAT_00579bd0 = 0;
    DAT_00579bd4 = 0;
}

// FUNCTION: RALLYTROPHY 0x4aabf0
void FUN_004aabf0()
{
    atexit(FUN_004aac00);
}

// FUNCTION: RALLYTROPHY 0x4aac50
int __cdecl FUN_004aac50(unsigned v)
{
    switch (v) {
    case 1: case 2: case 5: case 6: return 2;
    case 3: return 3;
    case 4: case 7: return 4;
    case 0: return 1;
    default: return 1;
    }
}

// FUNCTION: RALLYTROPHY 0x4aa9c0
void GlyphFont::Load(const char* name)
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
    f->Read(&lineH, 4);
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
