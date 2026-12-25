#ifndef LOADING_REPLAY_H
#define LOADING_REPLAY_H
// Declarations shared by the loading-screen TU (src/load_progress_screen.cpp, 0x403230..0x403ba0) and the replay TU
// (src/replay_files.cpp, 0x403c90..0x404ba0), taken from the former merged unk_404ba0.cpp (2026-12-14, iteration 172).
#include "nullstr.h"
#include <string>
#include <windows.h>
class RenderDevice;
class File;
// 2026-12-15 (iteration 244): NetRace has one definition, include/unk_481390.h (session is RaceMode::m_localPlayer, unk28 / unk2c are RaceMode's,
// FUN_00485f60 is RaceMode::AddPlayer, FUN_0048f600 is ReplayRace::Load); this copy was a C2011 redefinition there. src/unk_403230.cpp
// includes unk_481390.h; src/unk_403c90.cpp keeps these lines as its TU-local view until its CarBody (= Car), ReplayCar (= Player) and
// Stage views go. Old text:
// 2026-12-16 (iteration 247): src/unk_403c90.cpp's copy is retired too (that TU includes stage.h / unk_481390.h; ReplayCar is Player, CarBody is Car).
#if 0
class NetRace {                               // see include/race.h
public:
    BYTE pad[0x24];
    BYTE* session;                            // +0x24: progress percent at +0x17ec
    int unk28, unk2c;                         // replay header +0x24, +0x28
    void SendByte(BYTE value);                // 0x483040
    void FUN_00485f60(class ReplayCar* car);
#if 0   // 2026-12-15 (iteration 227): the replay file is File (rallytrophy.h)
    void FUN_0048f600(class ReplayFile* f);
#endif
    void FUN_0048f600(File* f);
};
extern NetRace* DAT_00501450;
#endif
// 2026-12-15 (iteration 238): the loading screen's font is the game's WrappedGlyphFont (include/glyph_font.h, Print 0x4a97a0), now
// that Sprite and Color / ColorArg have headers of their own. Old text:
#if 0
class TextRenderer {                          // see include/race.h
public:
    BYTE unk0[0x1c];
    float scaleX, scaleY;                     // 0x1c, 0x20
    BYTE unk24[0xfc];
    int color;                                // 0x120
    void Print(RenderDevice* device, float x, float y, const char* text, int flags, float sx, float sy); // 0x4a97a0
};
#endif
#include "color.h"
#include "sprite.h"
#include "glyph_font.h"

// 2026-12-24 (iteration 340): LoadScreen::Init uses std::string and Sprite::SetColor (the stand-in PathText: commit 14e29c31).
#endif
