// The loading-screen object LoadScreen (moved from include/load_progress_includes.h, 2026-12-15, iteration 238, so that include/unk_481390.h
// can declare it without the loading-screen TU's SpriteA / SpriteB / Res403 views; unk_403270.h includes this file where the class was).
#ifndef LOAD_SCREEN_H
#define LOAD_SCREEN_H
#include <string>
class Sprite;                          // 2026-12-24 (iteration 336): were the views SpriteA / SpriteB (commit f36ec135)
class LoadingScreen;
class WrappedGlyphFont;

// The loading-screen object (size 0x34): ctor 0x403270, dtor 0x403380, init 0x4033f0, draw 0x403890.
class LoadScreen {
public:
    Sprite* quad;       // +0x00: loadpattern.tga
    LoadingScreen* back;  // +0x04: LoadingT<level>.tga
    LoadingScreen* front; // +0x08: LoadingT<level>C.tga
    int lastDraw;       // +0x0c
    int lastSendTime;   // +0x10
    std::string text;   // +0x14
    // 2026-12-15 (iteration 238): the font is WrappedGlyphFont*; old text:
#if 0
    void* font;         // +0x24 text renderer
#endif
    WrappedGlyphFont* font; // +0x24: the text font (include/glyph_font.h)
    float offset;       // +0x28
    float scale;        // +0x2c
    int mode;           // +0x30
    LoadScreen();
    ~LoadScreen();
    void Cleanup();
    void Init(int level);
    void SetText(const char* s);
    void* Self();
    void Draw(float t);
    // 2026-12-24 (iteration 343): inferred inline call sites of RaceSession::Run / RunAttract (include/game_state.h); the names are ours.
    void SetFont(WrappedGlyphFont* f) { font = f; }
    void SetMode(int m) { mode = m; }
    void SetOffset(float o) { offset = o; }
    void SetScale(float s) { scale = s; }
};

#endif
