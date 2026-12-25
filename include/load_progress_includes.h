#ifndef LOAD_PROGRESS_INCLUDES_H
#define LOAD_PROGRESS_INCLUDES_H
// Formerly include/unk_403270.h.
#include <string>

// Resource owned by a SpriteA (virtual destructor, deleted through the base pointer).
// Small quad objects used by the loading screen.
// 2026-12-24 (iteration 336): Res403, SpriteA and SpriteB are retired: they were views of Texture (include/texture.h), Sprite
// (include/sprite.h) and LoadingScreen (include/rallytrophy.h). Previous lines: commit f36ec135.
#include "sprite.h"

// 2026-12-15 (iteration 238): LoadScreen is in include/load_screen.h (included here, where it was; include/unk_481390.h includes it too).
#include "load_screen.h"

// 2026-12-15 (iteration 206): ReplayHeader is gone; its Load(int) 0x403ca0 is ReplayFiles::Load (include/unk_404100.h). Old text:
// Header of a savegame/replayN.dat (0x70 bytes).
// struct ReplayHeader {
//     unsigned char raw[0x70];
//     bool Load(int index);                             // 0x403ca0: reads savegame/replay<index>.dat
// };
#endif
