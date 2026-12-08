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

// FUNCTION: RALLYTROPHY 0x4a9b40
// Compute depth first, then `Vec3 cursor = *(const Vec3*)position;`; Vec3 copies are component-wise `.x = .x`
// assignments. Keep all four colour stores before the normals, u2 stores before v2, and `if (count > 0) for (...)`
// around the loop. Draws a wide string as camera-facing glyph quads (a player's name tag), one DrawQuad per glyph.
// History: analysis/history/text_renderer_name_tag.md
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
    Vec3 cursor = *(const Vec3*)position; // Vec3Slot has the layout of Vec3
    cursor -= *right * (width * 0.5f);
    cursor += *up * (height * 0.5f);
    const BYTE* argb = (const BYTE*)&color;
    sprite.unk60[0] = argb[2] * (1.0f / 255.0f);
    sprite.unk60[1] = argb[1] * (1.0f / 255.0f);
    sprite.unk60[2] = argb[0] * (1.0f / 255.0f);
    EffectVertex v[4];
    v[0].color = color;
    v[1].color = color;
    v[2].color = color;
    v[3].color = color;
    v[0].normal = -camera->forward;
    v[1].normal = -camera->forward;
    v[2].normal = -camera->forward;
    v[3].normal = -camera->forward;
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
            lineStart -= *up * scale * (float)lineH;
            cursor.x = lineStart.x;
            cursor.y = lineStart.y;
            cursor.z = lineStart.z;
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
            v[0].position.x = cursor.x; v[0].position.y = cursor.y; v[0].position.z = cursor.z;
            v[1].position.x = cursor.x; v[1].position.y = cursor.y; v[1].position.z = cursor.z;
            v[2].position.x = cursor.x; v[2].position.y = cursor.y; v[2].position.z = cursor.z;
            v[3].position.x = cursor.x; v[3].position.y = cursor.y; v[3].position.z = cursor.z;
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
