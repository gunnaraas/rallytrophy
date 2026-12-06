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
// Was: NONMATCHING, built 2294 / orig 2277 bytes, most bytes differ: the original copies the position/axes through int moves and keeps the
// Vec3 cursor/lineStart in different stack slots; control flow, calls (0x40b0c0 chains) and stores follow the original. Not iterated further.
// 2026-12-06 (rung 10, ~50 compiles): 2294 -> 2277 bytes (same size), 1692 -> 57 differing bytes. The 17 extra bytes were struct
// copies: the original's Vec3 position/cursor copies are component-wise float assignments (VC6 turns float load/store pairs
// into int moves, but keeps values live on the x87 stack where they are just computed: `fst`, `fld st(1)`), so `v[i].position
// = cursor` / `cursor = lineStart` / `Vec3 cursor(x,y,z)` (implicit memberwise ints, or fld/fst) all differ; write
// `.x = .x; .y = .y; .z = .z`. Also: all four `v[i].color` stores come before the four normals (colour then lives in eax, forward
// address in edi), `u2` stores for all four vertices before the `v2` stores, and the loop is guarded `if (count > 0) for (...)`
// so `p = text` is loaded after the test. Remaining: the original stores cursor.x before the depth fstp but sets the EH state of
// `cursor` after it (ours hoists the state store and the lea of the operator* temp, and stores cursor.y/z late); tried cursor
// decl at 6 positions, x/y/z split before/after depth, ctor form, px local, struct copy forms.
// 2026-12-06 (rung 10, 2nd pass): exact. The depth is computed first, then `Vec3 cursor = *(const Vec3*)position;` (a copy-construct
// from the position slot): the state store then lands after the copy, just before the first operator* call, as in the original.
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
