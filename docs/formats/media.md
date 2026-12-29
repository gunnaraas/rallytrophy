# Sounds, music, films, shaders

These formats are not the game's own. The program hands the files to libraries; our readers only walk the containers.

| Files | Reader of the game | Real format | Checked by |
|---|---|---|---|
| `*.wav` (382) | `LoadSample` 0x498ec0, Miles 6 (mss32.dll) | RIFF PCM, 16 bit, 22050 Hz (374) or 44100 Hz (8); one is stereo | `audio.py`, all chunks |
| `data/music/*.mp3` (19) | Miles stream | MPEG 1 layer III, 128 kbit/s, 44100 Hz | `audio.py`, all frames |
| `data/video/*.bik` (22) | `BinkVideo`, binkw32.dll | Bink "BIKi", 512 x 384 | `audio.py`, header and size only |
| `data/shaders/*.sha` (24) | `LoadShaderFile` 0x4a3930 | text of a Direct3D 8 effect | `shader.py`, text and "technique" only |
| `*.sfk` (2, car 4) | nobody | peak cache of a sound editor | `audio.py`, magic only |

- `LoadSample` accepts what Miles calls type 1 (PCM wave), 2 (ADPCM wave) and 13 (MPEG layer 3); anything else throws "unknown audio format". A missing file throws "sample file not found: " and the name.
- Extra RIFF chunks (LIST, acid, bext, elmo, minf, ovwf, regn, umid) are tags of the sound editor. No code reads them.
- Shaders go unread into the renderer DLL (device/bbdx8.dll, `LoadFileData`). 24 files belong to 64 slots (`g_shaderFiles`); the list of names is in
  winmain.cpp, around the calls of `LoadShaderFile`. The grammar is Direct3D's.
- Who plays which film: `bugbear`, `JoWooD`, `intro` at the start ([winmain.cpp](../../src/winmain.cpp)); one of `menu1` to `menu11` at random behind the menus ([game.cpp](../../src/game.cpp));
  `country1` to `country5` before a rally and `victory` after the last one ([front_end_videos.cpp](../../src/front_end_videos.cpp), [career.md](../behaviour/career.md)); `credits` ([credits.cpp](../../src/credits.cpp)).
  `menu.bik` is not opened by name anywhere in the source.
- The picture data in `.bik` and the meaning of the shader text are **not described here**: they are outside our source.

## Speech files

`data/speech/<name>_<ini>.wav`. The names are in `g_speechFiles[68]` (0x500328), all with the ending `_eng.wav`. `LoadSpeech` writes the three letters of
`LanguageInitials<NN>` over `eng`. If the language has no file, the sample is missing as above. The index is the number used by the pace notes ([stage-data.md](stage-data.md)).
