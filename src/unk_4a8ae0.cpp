// LoadingScreen (0x4a8ae0..0x4a92c0; the SpriteQuad destructor 0x4a94c0 is a COMDAT of this TU placed after the pair 0x4a9490).
// 2026-12-14 (iteration 173): split from model_triangle_cache.cpp: one TU per ctype<wchar_t>::id pair segment of 0x4a65b1..0x4aac40;
// this TU ends with the pair at 0x4a9490 (tools/tu/boundary_map.py). History: analysis/history/model_triangle_cache.md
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

// 2026-12-18 (iteration 264): the colour setter is the shared Sprite::SetColor (include/sprite.h). Old text:
#if 0
// Same helper as in unk_4a8560.cpp (each TU's own copy).
static __forceinline void SetColor(float* c, float r, float g, float b, float a)
{
    c[0] = r;
    c[1] = g;
    c[2] = b;
    c[3] = a;
}
#endif

// FUNCTION: RALLYTROPHY 0x4a8bb0
LoadingScreen::~LoadingScreen()
{
    if (count > 0) {
        Sprite* tile = tiles;
        for (int n = count; n > 0; n--) {
            delete tile->texture;
            tile++;
        }
    }
    delete[] tiles;
    delete[] tileStart;
    delete[] tileEnd;
    delete[] tileUvEnd;
}

// FUNCTION: RALLYTROPHY 0x4a8ae0
// 2026-12-18 (iteration 264): the file's SetColor is the shared Sprite::SetColor (include/sprite.h).
// Tint goes through the file's SetColor setter first, zero stores before the argument stores,
// screen size read into float locals at the top, both corners written last.
// History: analysis/history/model_triangle_cache.md
LoadingScreen::LoadingScreen(RenderDevice* screen, const char* image, int alphaTextures, int shrinkToDevice)
{
    Sprite::SetColor(tint, 1.0f, 1.0f, 1.0f, 1.0f);
    device = screen;
    float w = (float)screen->m_width;
    float h = (float)screen->m_height;
    count = 0;
    tiles = 0;
    tileStart = 0;
    tileEnd = 0;
    tileUvEnd = 0;
    this->shrinkToDevice = shrinkToDevice;
    alpha = 1.0f;
    this->alphaTextures = alphaTextures;
    scale = 1.0f;
    corner[0].x = -0.5f;
    corner[0].y = -0.5f;
    corner[1].x = w - 0.5f;
    corner[1].y = h - 0.5f;
    if (image)
        Load(image);
}

// FUNCTION: RALLYTROPHY 0x4a8cc0
// Splits the image into a grid of device-sized textures: one tile Sprite plus start/end/uv fractions per tile.
// No imageWidth/imageHeight locals; cursors advance by the clamped sizes; sprite fields written as
// tiles[index].field.
// History: analysis/history/model_triangle_cache.md
void LoadingScreen::Load(const char* imageName)
{
    VidImage* image = new VidImage(imageName);
    if (shrinkToDevice) {
        int maxWidth = device->m_width;
        int width = image->width;
        int maxHeight = device->m_height;
        int height = image->height;
        if (width > maxWidth)
            width = maxWidth;
        if (height > maxHeight)
            height = maxHeight;
        ((BitmapOps*)image)->Resize(width, height, -1);
    }
    VidDevice* textures = device->textures;
    int tileWidth = image->width;
    int tileHeight = image->height;
    textures->FitSize(&tileWidth, &tileHeight, 1);
    int columns = image->width / tileWidth + (image->width % tileWidth != 0);
    int rows = image->height / tileHeight + (image->height % tileHeight != 0);
    int total = columns * rows;
    tiles = new Sprite[total];
    tileStart = new Vec2[total];
    tileEnd = new Vec2[total];
    tileUvEnd = new Vec2[total];
    int textureFlags = 0x41;
    if (alphaTextures)
        textureFlags = 0x841;
    int index = 0;
    for (int y = 0; y < image->height;) {
        int x = 0;
        int rowHeight = image->height - y;
        if (rowHeight > tileHeight)
            rowHeight = tileHeight;
        for (; x < image->width; index++) {
            int columnWidth = image->width - x;
            if (columnWidth > tileWidth)
                columnWidth = tileWidth;
            int textureWidth = columnWidth;
            int textureHeight = rowHeight;
            textures->FitSize(&textureWidth, &textureHeight, 0);
            VidImage* tile = new VidImage(textureWidth, textureHeight, image->format);
            tile->Clear();
            ((BitmapOps*)tile)->Blit(image, 0, 0, x, y, columnWidth, rowHeight);
            Texture* texture = new Texture(imageName);
            tiles[index].texture = textures->MakeTextureFromImage(texture, tile, textureFlags, 0);
            tiles[index].flags = 14;
            tiles[index].materialSources = 13;
            Sprite::SetColor(tiles[index].emissive, 1.0f, 1.0f, 1.0f, 1.0f);
            Sprite::SetColor(tiles[index].diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
            Sprite::SetColor(tiles[index].ambient, 0.0f, 0.0f, 0.0f, 0.0f);
            tiles[index].alphaOp = 4;
            tileUvEnd[index].x = (float)(columnWidth - 1) / (float)(tile->width - 1);
            tileUvEnd[index].y = (float)(rowHeight - 1) / (float)(tile->height - 1);
            tileStart[index].x = (float)x / (float)image->width;
            tileStart[index].y = (float)y / (float)image->height;
            tileEnd[index].x = (float)(x + columnWidth) / (float)image->width;
            tileEnd[index].y = (float)(y + rowHeight) / (float)image->height;
            delete tile;
            x += columnWidth;
        }
        y += rowHeight;
    }
    count = total;
    delete image;
}

// FUNCTION: RALLYTROPHY 0x4a9280
void LoadingScreen::SetBlend(int source, int dest)
{
    for (int i = 0; i < count; i++) {
        tiles[i].srcBlend = source;
        tiles[i].destBlend = dest;
        if (dest != 1)
            tiles[i].alphaOp = 4;
    }
}
// FUNCTION: RALLYTROPHY 0x4a92c0
void LoadingScreen::Draw(RenderDevice* screen, int unused)
{
    SpriteQuad quad;
    quad.color = 0xffffffff;
    quad.uv[0].x = 0;
    quad.uv[0].y = 0;
    quad.uv[1].x = 1.0f;
    quad.uv[1].y = 1.0f;
    quad.scale = scale;
    int a = FloatToInt(alpha * 255.5f);
    if (a < 0)
        a = 0;
    else if (a > 255)
        a = 255;
    ((unsigned char*)&quad.color)[3] = (unsigned char)a;
    float width = corner[1].x - corner[0].x;
    float height = corner[1].y - corner[0].y;
    for (int i = 0; i < count; i++) {
        screen->SetMaterial(&tiles[i]);
        quad.position[0].x = width * tileStart[i].x + corner[0].x;
        quad.position[0].y = height * tileStart[i].y + corner[0].y;
        quad.position[1].x = width * tileEnd[i].x + corner[0].x;
        quad.position[1].y = height * tileEnd[i].y + corner[0].y;
        quad.uv[1].x = tileUvEnd[i].x;
        quad.uv[1].y = tileUvEnd[i].y;
        screen->DrawSpriteQuad(&quad);
    }
}

// FUNCTION: RALLYTROPHY 0x4a94c0
// SYMBOL: ??1SpriteQuad@@QAE@XZ
// Compiler-generated SpriteQuad destructor (vector destructors of both vertex arrays), called by Draw's EH unwind.
typedef void Generated_4a94c0();

