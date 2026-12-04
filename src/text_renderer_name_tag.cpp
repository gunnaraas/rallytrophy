#include <string.h>
#include "unk_481390.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_4acd60.h"

extern unsigned short DAT_0057a7d8[];

// FUNCTION: RALLYTROPHY 0x4a9b00
// original: FUN_004a9b00 (the caller declares TextRenderer::DrawNameTag with the Player; the 4th argument is really the name)
void WrappedGlyphFont::DrawNameTag(RenderDevice* device, Camera* camera, Vec3Slot* position, const char* name, float scale)
{
    FUN_004b7670(DAT_0057a7d8, name, -1);
    DrawNameTagWide(device, camera, position, DAT_0057a7d8, scale);
}

// NONMATCHING: RALLYTROPHY 0x4a9b40
// built 2294 / orig 2277 bytes, most bytes differ: the original copies the position/axes through int moves and keeps the
// Vec3 cursor/lineStart in different stack slots; control flow, calls (0x40b0c0 chains) and stores follow the original. Not iterated further.
// PE observation: draws a wide string as camera-facing glyph quads (a player's name tag): the text is laid out along the
// camera's right/up axes, centred on the world position, one DrawQuad per glyph.
void WrappedGlyphFont::DrawNameTagWide(RenderDevice* device, Camera* camera, Vec3Slot* position,
                                       const unsigned short* text, float scale)
{
    int count = (int)wcslen((const wchar_t*)text);
    if (count == 0)
        return;
    float width = GetWidthW(text, 1) * scale;
    float height = lineH * scale;
    Vec3* right = &camera->right;
    Vec3* up = &camera->up;
    int mirrored = device->GetRenderState(0xe);
    const float* m = device->GetViewMatrix();
    float depth = m[6] * position->y + m[10] * position->z + m[2] * position->x + m[14];
    Vec3 cursor(position->x, position->y, position->z);
    cursor -= *right * (width * 0.5f);
    cursor += *up * (height * 0.5f);
    const BYTE* argb = (const BYTE*)&color;
    sprite.unk60[0] = argb[2] * (1.0f / 255.0f);
    sprite.unk60[1] = argb[1] * (1.0f / 255.0f);
    sprite.unk60[2] = argb[0] * (1.0f / 255.0f);
    EffectVertex v[4];
    v[0].color = color;
    v[0].normal = -camera->forward;
    v[1].color = color;
    v[1].normal = -camera->forward;
    v[2].color = color;
    v[2].normal = -camera->forward;
    v[3].color = color;
    v[3].normal = -camera->forward;
    v[0].u2 = v[0].v2 = 0;
    v[1].u2 = v[1].v2 = 0;
    v[2].u2 = v[2].v2 = 0;
    v[3].u2 = v[3].v2 = 0;
    Vec3 lineStart = cursor;
    for (const unsigned short* p = text; count > 0; p++, count--) {
        unsigned short c = *p;
        if (c == ' ') {
            cursor += *right * (float)spaceW * scale;
        } else if (c == '\n') {
            lineStart -= *up * scale * (float)lineH;
            cursor = lineStart;
        } else {
            int index = c - firstChar;
            if (index < 0 || index >= mapCount)
                index = 5;
            FontGlyph* glyph = &glyphs[map[index]];
            int glyphW = glyph->w;
            if (glyphW == 0)
                continue;
            cursor += *right * (float)glyph->a * scale;
            float quadW = glyphW * scale;
            v[0].position = cursor;
            v[1].position = cursor;
            v[2].position = cursor;
            v[3].position = cursor;
            if (!mirrored) {
                v[1].position += *right * quadW;
                v[2].position += *right * quadW;
                v[2].position -= *up * scale * (float)lineH;
                v[3].position -= *up * scale * (float)lineH;
                v[0].u = v[3].u = glyph->u0;
                v[0].v = v[1].v = glyph->v0;
                v[1].u = v[2].u = glyph->u1;
                v[2].v = v[3].v = glyph->v1;
            } else {
                v[2].position += *right * quadW;
                v[3].position += *right * quadW;
                v[1].position -= *up * scale * (float)lineH;
                v[2].position -= *up * scale * (float)lineH;
                v[0].u = v[1].u = glyph->u0;
                v[0].v = v[3].v = glyph->v0;
                v[2].u = v[3].u = glyph->u1;
                v[1].v = v[2].v = glyph->v1;
            }
            cursor += *right * scale * ((float)glyph->b + spacing + glyph->w);
            device->DrawQuad(v, &sprite, depth);
        }
    }
}
