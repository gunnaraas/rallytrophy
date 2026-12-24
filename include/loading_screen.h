// Full-screen image drawn as a grid of textured tiles (the loading screen), code 0x4a8ae0-0x4a9520.
// Define LOADING_SCREEN_FULL_LAYOUT before including rallytrophy.h to get this layout.
#ifndef LOADING_SCREEN_H
#define LOADING_SCREEN_H

#include "rallytrophy.h"
#include "unk_481390.h"
#include "unk_4acd60.h"

// Argument of RenderDevice::vf68 (0x28 bytes): a textured rectangle. Its implicit destructor (0x4a94c0)
// is the EH cleanup of the two vertex arrays.
class SpriteQuad {
public:
    // 2026-12-24 (iteration 344): written out: 0x4a94c0 stands behind the ctype guard of src/unk_4a8ae0.cpp, where VC6 puts explicit inline members.
    SpriteQuad() {}
    ~SpriteQuad() {}                   // 0x4a94c0
    Vec2 position[2];                  // 0x00: top-left, bottom-right
    Vec2 uv[2];                        // 0x10
    unsigned int color;                // 0x20
    float scale;                       // 0x24
};

class LoadingScreen {
public:
    LoadingScreen(RenderDevice* device, const char* image, int alphaTextures, int shrinkToDevice); // 0x4a8ae0
    ~LoadingScreen();                                    // 0x4a8bb0
    void Load(const char* imageName);                    // 0x4a8cc0: split the image into textures
    void SetBlend(int source, int dest);                 // 0x4a9280
    void Draw(RenderDevice* device, int unused);         // 0x4a92c0
    float scale;                       // 0x00
    Vec2 corner[2];                    // 0x04: top-left (-0.5, -0.5) and bottom-right of the screen
    RenderDevice* device;              // 0x14
    int count;                         // 0x18: number of tiles
    Sprite* tiles;                     // 0x1c
    Vec2* tileStart;                   // 0x20: top-left of each tile, as a fraction of the screen
    Vec2* tileEnd;                     // 0x24: bottom-right
    Vec2* tileUvEnd;                   // 0x28: used part of each tile texture
    SpriteColor tint;                  // 0x2c (empty ctor/dtor: the second EH unwind state)
    float alpha;                       // 0x3c
    int shrinkToDevice;                // 0x40
    int alphaTextures;                 // 0x44
};

#endif
