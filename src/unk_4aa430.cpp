// 2026-12-14 (iteration 165): merged here from model_triangle_cache.cpp (ctor..PrintWide), text_renderer_name_tag.cpp and
// unk_4acd60.cpp (PrintWrapped). The merged TU needs the full-layout defines (SPRITE_EH_LAYOUT makes Sprite::unk60 a
// SpriteColor), under which `sprite.unk60[i]` regressed DrawNameTagWide by 34 bytes (movzx load and int temp slot 0x30 vs
// 0x34); indexing the member's array directly (`sprite.unk60.v[i]`) restores the exact code. Measured: all 15 font
// functions exact, PrintWide 9 differing bytes before and after; reloccheck 0 definite.
// 2026-12-14 (TU split, iteration 172): FUN_004aac50 (0x4aac50, a pixel-format size table) moved to unk_4aaca0.cpp: the ctype<wchar_t>::id pair 0x4aac20 ends this TU, so 0x4aac50 is the first function of the image TU (which already calls it as fun_004aac50). The .bss text buffers stay file-statics here: nothing outside 0x4a974b..0x4aa44d references them, and the image TU's FUN_004aac50 uses none. (The merged range below ends at the pair 0x4aac20.)
// Merged translation unit (0x4a9520..0x4aac50): the WrappedGlyphFont/GlyphFont text module, formerly spread over
// model_triangle_cache.cpp (ctor..PrintWide), text_renderer_name_tag.cpp, unk_4aa430.cpp and unk_4acd60.cpp (PrintWrapped)
// (iteration 165 TU audit). Evidence: 0x579bd8 (Printf text), 0x579fd8 (its wide copy) and 0x57a7d8 (Print/GetWidth/DrawNameTag
// wide copy) are referenced only from this range (0x4a974b..0x4a97d3, 0x4a9b09/0x4a9b29, 0x4aa439/0x4aa44d), so they are
// file-statics of one source file; the three buffers are contiguous in .bss.
#define LOADING_SCREEN_FULL_LAYOUT
#define SPRITE_EH_LAYOUT
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "model_triangle_cache.h"
#include "loading_screen.h"
#include "unk_4acd60.h"
#include "x87_xform.h"
#include <stdlib.h>
#include "unk_481390.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_4aa430.h"
// Bitmap font helpers 0x4aa430-0x4aac50 (GetWidth/Measure/Load) plus tiny stubs.

extern "C" size_t __cdecl FUN_004c2414(const unsigned short* s);   // wcslen
extern float DAT_004e134c;
extern float DAT_00579bd0;
extern float DAT_00579bd4;
extern void __cdecl FUN_004aac00();


void AnsiToWide(unsigned short* dst, const char* src, int len); // 0x4b7670: widen a string
extern "C" size_t __cdecl FUN_004c2414(const unsigned short* s);   // wcslen
extern unsigned short DAT_00577bcc[];
extern float DAT_004e134c, DAT_004e138c;
extern float DAT_00579bd0;
extern float DAT_00579bd4;
extern void __cdecl FUN_004aac00();
static char DAT_00579bd8[0x400];            // formatted text of Printf
static unsigned short DAT_00579fd8[0x400];  // its wide copy
static unsigned short DAT_0057a7d8[0x400];  // wide copy of Print's text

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
// History: sprite.unk9c |= 2 differed (original loads unk9c before the zero stores); a local read right after
// the texture store matches.
// Uploads the font image as the glyph atlas texture and sets up the atlas material.
void WrappedGlyphFont::CreateTexture(RenderDevice* device, VidImage* image)
{
    VidDevice* textures = device->textures;
    sprite.texture = textures->MakeTextureFromImage(new Texture("font"), image, 0x840, 0);
    int unk9c = sprite.unk9c;
    sprite.unk60.v[0] = 0;
    sprite.unk60.v[1] = 0;
    sprite.unk60.v[2] = 0;
    sprite.unk60[3] = 0;
    sprite.unk70[0] = 0;
    sprite.unk70[1] = 0;
    sprite.unk70[2] = 0;
    sprite.unk70[3] = 0;
    sprite.unk14 = 0;
    sprite.unk10 = 0;
    sprite.unk98 = 13;
    sprite.unk18 = 5;
    sprite.unk1c = 6;
    sprite.unk9c = unk9c | 2;
    sprite.unk24 = 4;
}

// FUNCTION: RALLYTROPHY 0x4a97a0
void WrappedGlyphFont::Print(RenderDevice* device, float x, float y, const char* text, int flags, float sx, float sy)
{
    AnsiToWide(DAT_0057a7d8, text, -1);
    PrintWide(device, x, y, DAT_0057a7d8, flags, sx, sy);
}

// FUNCTION: RALLYTROPHY 0x4a9740
void WrappedGlyphFont::Printf(RenderDevice* device, float x, float y, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    vsprintf(DAT_00579bd8, format, args);
    AnsiToWide(DAT_00579fd8, DAT_00579bd8, -1);
    PrintWide(device, x, y, DAT_00579fd8, 0, 1.0f, 1.0f);
}

// NONMATCHING: RALLYTROPHY 0x4a97f0
// Readable port: draws the wide string glyph by glyph through the device (one vf68 call per glyph), keeping the
// unscaled pen position on the x87 stack. Control flow, calls and every float expression follow the original;
// register allocation and the exact x87 spill layout differ.
// 2026-12-06 (rung 10, ~75 compiles): 769 -> 776 bytes (orig 782), 547 -> ~400 differing bytes, 3 insns left. Evidence: the original
// stores x (pen) and y (baseY) to their homes BEFORE the vf35 call, penX/penY live in the Measure result's slots
// (size.x/size.y updated in place), `pen` is an x87 register variable (needs the named `left = pen + bearing` held
// across vf68, then `pen = left + advance`), advance is (float)b + spacing + w (fild/fiadd), and the quad stores go
// pos0.x, pos1.x, pos0.y, pos1.y. Measure now returns Vec2 (hidden return slot gives the extra EH state).
// Remaining: the original keeps `fmul 0.5` inside both y arms (join starts at `test ebp`), ours cross-jumps the fmul;
// tried per-arm /2, 0.5f, casts, double/float temps, ternary, loop-guard forms (none keeps both fmuls).
// 2026-12-08 (rung 3, ~30 compiles): the missing 6 bytes are that fmul 0.5 (original: A arm fmul; jmp to `test ebp`, B arm
// fmul; test; fsubp). No gain from: swapped if/else arms, separate x/y ifs (780 bytes, regs change), ternary on the whole
// or the subtrahend, shared `half` local (393), CenterOrigin forceinline helper / ternary subtrahend (782 bytes but 465
// differing, ebx/ebp swap), 0.5* operand order, count<=0 guard, while/countdown loops, cached lw/lh locals.
// 2026-12-09 (rung 2, ~65 compiles): 776 -> 782 bytes (= original), insdiff --norm 3 -> 0 lines, 9 differing bytes left.
// Levers: the extra parentheses in `size.y = y - ((size.y - size.y / sy) * 0.5)` stop VC6 cross-jumping the fmul 0.5 of the
// two arms (the arm's own fmul stays before the jmp, as in the original); `(glyph->w * scaleX) * sx` gives the original
// fmul order. Left: only frame slots, the original keeps pen in the dead `text` parameter slot (0x5c) and baseY in the local
// at 0xc, ours has them swapped (and `left` in its own slot). No change from: declaration order and placement of
// pen/baseY (top, before wcslen, before vf35, after quad, after Measure), y->baseY / x->pen in the size init, extra baseY
// references, left at function/loop scope, `pen += bearing` in place (768 bytes, 345 differing), ternary y (second flags
// test, ebx/ebp map shifts), comma-ternary, per-arm /2.0 /2 0.5f (1.0/2) (double) casts, float/double temps.
// 2026-12-09 (rung 1, ~95 compiles, /FAs slot names): ours has baseY=text slot, pen fresh, left=flags; VC6 defers the
// x87-register pen's home (pen gets the text slot only when baseY is gone, pen is volatile, or pen is not enregistered).
// No slot change from: pen refs in size init/newline, extra left/bearing refs, register/volatile, block scopes, if/else
// vs continue vs switch, inline float& AddTo, pen = left copy, one reused temp for bearing/advance/line/space advance.
// 2026-12-09 (rung 1 slot pass, ~75 compiles): target slots are bearing/advance=y, left=text, baseY=new, pen=text (shared with
// left). Memory locals pack by weighted count (needs bearing > left > baseY; ours baseY > bearing > left), then the x87 pen.
// Probes that reach the target slots but change code: baseY stored before wcslen (29 bytes) or before the wrapping test;
// extra real refs ranking bearing > left > baseY (+8 bearing, +4 left; +1/+4 gives left > bearing and left takes y).
// No change: self-assignments, t/u reused temps (x87-only roles add no rank), `w == 0` continue, `count != 0` /
// wrapping-else bodies, one-line pen/baseY decl, line temp removed, address-taken baseY.
// 2026-12-09 (rung 5, ~230 compiles): permute.py (2 seeds, 26 rounds), reorder.py (10 rounds), declorder.py (no asm groups) and 6 own variants
// (pointer/do-while loops, pen as x reference, left folded into pen, bearing+pen operand order, pen/baseY decl order): best stays 9 differing bytes at 782.
// 2026-12-09 (rung 6, 93 compiles): not a symbol-table reactor: 0..30 unused typedefs at the file top, after the last include, and 0..30
// dummy static functions right before PrintWide all leave 9 differing bytes at 782 (other 52 functions stay exact).
// 2026-12-13 (iteration 129, rung 3b, ~45 compiles): still 782 bytes, 9 differing (slots only). No change from: pen/baseY in a file-local
// struct (all three forms; both moved = 86 bytes), baseY declared after vf35, pen assigned late, y/baseY merged in place (774, 510), p/text pointer
// loops (784-799), swapped left/advance operand order, double left/bearing, pen=left;pen+=advance (95), left+=bearing (15), dummy bearing=bearing.
// 2026-12-13 (iteration 130, slot study, ~30 compiles / ~350 probe functions, see NOTES "stack slots" study): counts are post-CSE, pre-tail-merge, flat
// (loop/if weight 1, `+=` = 2): baseY 4, bearing 3, advance 3, left 2, x87 pen = 3 home refs packed last. Target slots need left +2 and bearing +1
// (measured exact slots); only cross-jumped duplicates add refs code-neutrally and none fits here. No change: left/bearing reused for x87-only line/space
// advance (byte-identical, no rank), volatile baseY/left/bearing, baseY as float[1]/struct, baseY declared before wcslen, phantom (void)/copy/CSE refs.
// 2026-12-13 (iteration 142, rung 3b, ~10 compiles): still 782 bytes, 9 differing (slots only). No change: continue instead of `if (w != 0)`, split
// clamp `if (index<0) ..; else if (index>=mapCount) ..`, size.x = size.x + .., (float)glyph->a, advance + left. w>0 / w<0 duplicated body: 968 bytes (767 differing).
// 2026-12-14 (iteration 166, rung 3b, ~4 compiles): still 782 bytes, 9 differing (slots only), insdiff --norm 0 lines. New context (merged TU, typed Sprite, static buffers) changes nothing: pointer loop `for (p = text; count > 0; p++, count--)` 776 bytes/82 differing; vf35 before pen/baseY decls 40 differing; quad.scale/color store order swapped 9 (unchanged).
// 2026-12-18 (iteration 268, ~9 compiles, levers of iterations 264-267): still 782 / 9 (slots only). Lever (d) probe: pen and left as
// one variable (`pen += bearing; ... pen += advance;`) puts every slot where the original has them (pen in the text slot, baseY at
// 0xc, bearing / advance in y) but pen leaves the x87 stack (768 / 345, as 2026-12-09), and `left += advance; pen = left;` is the
// same 768 / 345: the original ranks pen's home above baseY while keeping pen an x87 variable in the loop. Probes (lever (a), count
// ties): an extra read of pen after the loop is an x87 read (788 B, slots unchanged); baseY without its final store (3 refs, probe
// only) keeps baseY in the text slot. Lever (b): bearing / advance written at each use (CSE) identical. Final stores swapped:
// identical; newline `size.y` before `baseY`: 17.
// 2026-12-22 (iteration 302, c2 slot rule, NOTES): locals are placed by size, then by reference count (highest first; on a tie the one that
// reached the count first). Ours: baseY 4, bearing / advance / pen 3, left 2, so baseY takes the free `text` parameter slot. The original
// needs pen or left placed before baseY, e.g. pen with 4 counted references. No natural source found.
// 2026-12-23 (iteration 324, 9 differing, unchanged): traced pen and left as one variable (`pen += bearing; ... pen += advance;`, 9
// spellings, all identical, 768 bytes): pen then lives across the vf68 call and is not offered to the x87 stack at all, so the
// original has two variables here (pen not live across the call, left sharing pen's home slot).
// 2026-12-23 (iteration 331, 101 forms): body unchanged (9 bytes). `left = x` at the top with `pen = left` (96 mixes of place, newline, space and end
// forms): 68 to 268 raw lines, 18 now: pen = left is copy-propagated or pen lives across the call. Glyph body written twice (5): 39 to 301, not merged.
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
    float pen = x; // unscaled x position of the next glyph, reported through DAT_00579bd0
    float baseY = y;
    device->vf35(&sprite);
    SpriteQuad quad;
    quad.color = color;
    quad.scale = 1.0f;
    Vec2 size = Measure(text, sx, sy); // the text size, then reused as the pen position (same slots as the original)
    if (!(flags & 1)) {
        size.x = x - (size.x - size.x / sx) * 0.5;
        size.y = y - ((size.y - size.y / sy) * 0.5);
    } else {
        size.x = x - size.x * 0.5;
        size.y = y - size.y * 0.5;
    }
    for (int i = 0; i < count; i++) {
        unsigned short c = text[i];
        if (c == 32) {
            float advance = spaceW * scaleX;
            pen += advance;
            size.x += advance * sx;
        } else if (c == 10) {
            pen = x;
            size.x = x;
            float line = lineHeight * scaleY;
            baseY += line;
            size.y += line * sy;
        } else {
            int index = c - firstChar;
            if (index < 0 || index >= mapCount)
                index = 5;
            FontGlyph* glyph = &glyphs[map[index]];
            if (glyph->w != 0) {
                float bearing = glyph->a * scaleX;
                float left = pen + bearing;
                size.x += bearing * sx;
                quad.position[0].x = size.x;
                quad.position[1].x = (glyph->w * scaleX) * sx + size.x;
                quad.position[0].y = size.y;
                quad.position[1].y = lineHeight * scaleY * sy + size.y;
                quad.uv[0].x = glyph->u0;
                quad.uv[0].y = glyph->v0;
                quad.uv[1].x = glyph->u1;
                quad.uv[1].y = glyph->v1;
                device->vf68(&quad);
                float advance = ((float)glyph->b + spacing + glyph->w) * scaleX;
                pen = left + advance;
                size.x += advance * sx;
            }
        }
    }
    DAT_00579bd0 = pen;
    DAT_00579bd4 = baseY;
}



// FUNCTION: RALLYTROPHY 0x4a9b00
// original: FUN_004a9b00 (the caller declares TextRenderer::DrawNameTag with the Player; the 4th argument is really the name)
// 2026-12-22 (iteration 288): position is a Vec3*. Previous line (commit 616d4ef): `void WrappedGlyphFont::DrawNameTag(RenderDevice* device, Camera* camera, Vec3Slot* position, const char* name, float scale)`.
void WrappedGlyphFont::DrawNameTag(RenderDevice* device, Camera* camera, Vec3* position, const char* name, float scale)
{
    AnsiToWide(DAT_0057a7d8, name, -1);
    DrawNameTagWide(device, camera, position, DAT_0057a7d8, scale);
}

// FUNCTION: RALLYTROPHY 0x4a9b40
// Compute depth first, then `Vec3 cursor = *(const Vec3*)position;`; Vec3 copies are component-wise `.x = .x`
// assignments. Keep all four colour stores before the normals, u2 stores before v2, and `if (count > 0) for (...)`
// around the loop. Draws a wide string as camera-facing glyph quads (a player's name tag), one DrawQuad per glyph.
// History: analysis/history/text_renderer_name_tag.md
// 2026-12-22 (iteration 288): position is a Vec3* and the cursor a plain copy of it. Previous lines (commit 616d4ef):
// `void WrappedGlyphFont::DrawNameTagWide(RenderDevice* device, Camera* camera, Vec3Slot* position,` and
// `    Vec3 cursor = *(const Vec3*)position; // Vec3Slot has the layout of Vec3`.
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
    int mirrored = device->GetRenderState(0xe);
    const float* m = device->GetViewMatrix();
    float depth = m[6] * position->y + m[10] * position->z + m[2] * position->x + m[14];
    Vec3 cursor = *position;
    cursor -= *right * (width * 0.5f);
    cursor += *up * (height * 0.5f);
    // 2026-12-15 (iteration 238): was `const BYTE* argb = (const BYTE*)&color;` and argb[2] / argb[1] / argb[0] (color is Color).
    sprite.unk60.v[0] = color.r * (1.0f / 255.0f);
    sprite.unk60.v[1] = color.g * (1.0f / 255.0f);
    sprite.unk60.v[2] = color.b * (1.0f / 255.0f);
    EffectVertex v[4];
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
            cursor += *right * scale * ((float)glyph->b + spacing + glyph->w);
            device->DrawQuad(v, &sprite, depth);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4aa430
float WrappedGlyphFont::GetWidth(const char* text, int raw)
{
    AnsiToWide(DAT_0057a7d8, text, -1);
    return GetWidthW(DAT_0057a7d8, raw);
}

// FUNCTION: RALLYTROPHY 0x4aa460
// Re-read the glyph through `glyphs[map[idx]]` at every use (no FontGlyph* local) so the sum is emitted b, w, a.
// Guarded do-while: `if (i < len) { p = text; do {...} while (i < len); }`.
// History: analysis/history/unk_4aa430.md
float WrappedGlyphFont::GetWidthW(const unsigned short* text, int raw)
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
Vec2 WrappedGlyphFont::Measure(const unsigned short* text, float sx, float sy)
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
            size.y += lineHeight * scaleY * sy;
        } else {
            int idx = c - firstChar;
            if (idx < 0 || idx >= mapCount) idx = 5;
            if (glyphs[map[idx]].w) {
                size.x += ((float)glyphs[map[idx]].a + glyphs[map[idx]].w + glyphs[map[idx]].b + spacing) * scaleX * sx;
            }
        }
    }
    size.y += lineHeight * scaleY * sy;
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

// FUNCTION: RALLYTROPHY 0x4aa9c0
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

struct QuadPoints {
    HudPoint positions[2];
    HudPoint uvs[2];
    DWORD tint;
    float alpha;
    QuadPoints() {}
    void Init(DWORD c) { tint = c; alpha = 1.0f; }
    ~QuadPoints() {}
};


// FUNCTION: RALLYTROPHY 0x4aa690
// The lw temp is assigned inside the else branch (not in the condition); keep decl order float line, word, int
// start, out, i.
// History: analysis/history/unk_4acd60.md
void WrappedGlyphFont::PrintWrapped(RenderDevice* device, float x, float y,
                                   const unsigned short* text, int flags, float sx, float sy)
{
    int n = (int)FUN_004c2414(text);
    if (n) {
        device->vf35(&sprite);
        QuadPoints quad; quad.Init(color);
        float line = DAT_004e134c;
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
                advance = g->b + g->w + spacing + g->a;
            }
            advance = (int)((float)advance * scaleX);
            if (separator || word + (float)advance >= wrapWidth) {
                float fa = (float)advance;
                float lw;
                if (word + fa >= wrapWidth) {
                    word = 0.0f;
                    for (int k = start; k < i; k++) DAT_00577bcc[out++] = text[k];
                    DAT_00577bcc[out++] = 10;
                    start = i;
                    --i;
                    line = DAT_004e134c;
                } else if (line + word >= wrapWidth) {
                    DAT_00577bcc[out++] = 10;
                    line = DAT_004e134c;
                } else {
                    lw = line + word; word = 0.0f;
                    for (int k = start; k < i; k++) DAT_00577bcc[out++] = text[k];
                    line = lw + fa;
                    DAT_00577bcc[out++] = text[i];
                    start = i + 1;
                }
            } else word += (float)advance;
        }
        if (word + line >= wrapWidth) DAT_00577bcc[out++] = 10;
        for (int k = start; k < i; k++) DAT_00577bcc[out++] = text[k];
        DAT_00577bcc[out] = 0;
        wrapping = 0;
        PrintWide(device, x, y, DAT_00577bcc, flags, sx, sy);
        wrapping = 1;
    }
}

// Transform each coordinate separately into a float before subtracting the two
// world-space points. These stores are significant on the x87.
static __forceinline void BoxWorldPoint(Vec3* o, const float* p, const float* m, const float* t)
{
    __asm {
        mov ecx, p
        mov edx, m
        mov eax, o
        mov ebx, t
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [ebx]
        fxch st(1)
        fadd dword ptr [ebx+4]
        fxch st(2)
        fadd dword ptr [ebx+8]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}
