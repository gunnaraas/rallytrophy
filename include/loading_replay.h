#ifndef LOADING_REPLAY_H
#define LOADING_REPLAY_H
// Declarations shared by the loading-screen TU (src/load_progress_screen.cpp, 0x403230..0x403ba0) and the replay TU
// (src/replay_files.cpp, 0x403c90..0x404ba0), taken from the former merged unk_404ba0.cpp (2026-12-14, iteration 172).
#include <string>
#include <windows.h>
class RenderDevice;
class File;
// 2026-12-15 (iteration 244): NetRace has one definition, include/unk_481390.h (session is RaceMode::m_localPlayer, unk28 / unk2c are RaceMode's,
// FUN_00485f60 is RaceMode::AddPlayer, FUN_0048f600 is ReplayRace::Load); this copy was a C2011 redefinition there. src/unk_403230.cpp
// includes unk_481390.h; src/unk_403c90.cpp keeps these lines as its TU-local view until its CarBody (= Car), ReplayCar (= Player) and
// Stage views go. Old text:
// 2026-12-16 (iteration 247): src/unk_403c90.cpp's copy is retired too (that TU includes stage.h / unk_481390.h; ReplayCar is Player, CarBody is Car).
// 2026-12-15 (iteration 238): the loading screen's font is the game's WrappedGlyphFont (include/glyph_font.h, Print 0x4a97a0), now
// that Sprite and Color / ColorArg have headers of their own.
#include "color.h"
#include "sprite.h"
#include "glyph_font.h"

// 2026-12-24 (iteration 340): LoadScreen::Init uses std::string and Sprite::SetColor (the stand-in PathText: commit 14e29c31).
#endif
