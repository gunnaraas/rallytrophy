#ifndef LOAD_SCREEN_H
#define LOAD_SCREEN_H
#include <string>
class Sprite;
class LoadingScreen;
class WrappedGlyphFont;

// The loading screen (0x34 bytes): constructor 0x403270, destructor 0x403380, Init 0x4033f0, Draw 0x403890.
class LoadScreen {
public:
    Sprite* quad;       // +0x00: loadpattern.tga
    LoadingScreen* back;  // +0x04: LoadingT<level>.tga
    LoadingScreen* front; // +0x08: LoadingT<level>C.tga
    int lastDraw;       // +0x0c
    int lastSendTime;   // +0x10
    std::string text;   // +0x14
    WrappedGlyphFont* font; // +0x24: the text font (include/glyph_font.h)
    float alphaOffset;  // +0x28
    float alphaScale;   // +0x2c
    int mode;           // +0x30
    LoadScreen();
    ~LoadScreen();
    void Cleanup();
    void Init(int level);
    void SetText(const char* s);
    void Draw(float t);
    // Inferred accessors of RaceSession::Run and RunAttract (include/game_state.h); the names are ours.
    void SetFont(WrappedGlyphFont* f) { font = f; }
    void SetMode(int m) { mode = m; }
    void SetAlphaOffset(float o) { alphaOffset = o; }
    void SetAlphaScale(float s) { alphaScale = s; }
};

#endif
