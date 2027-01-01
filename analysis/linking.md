# Linking the whole program

This page describes how to link the reconstructed program, how close the result is to the original file, and what the
link proves that the function comparison can't. The measurements and failed attempts behind it are in
[history/linking.md](history/linking.md).

**Don't share the linked file.** It contains game data taken from your own copy of the executable.

## Link and compare

Run the matcher first, because the link uses its object files:

```sh
python3 -I tools/match.py --quiet
python3 -I tools/link.py
```

`link.py` links the program twice and compares both images with the original:

- **units**: a normal link, with the objects in the original's order. Writes `build/link/RallyTrophy.exe`.
- **ordered**: the same objects, with every function forced into the original's order by `/ORDER`. Shows whether the
  sizes agree when the order does.

To print what is behind a number, pass `--list PART` or `--list all`. `link.py` exits with 1 if the game code or
`.data` no longer has the original's size.

## Results

Measured on 2027-01-01:

| | Original | units | ordered |
|---|---:|---:|---:|
| Game code (bytes) | 770,048 | 770,048 | 770,044 |
| Runtime library and import thunks (bytes) | 75,696 | 75,680 | 75,668 |
| zlib (bytes) | 17,920 | 17,920 | 17,920 |
| Exception funclets (bytes) | 49,756 | 49,756 | 49,756 |
| `.rdata` (bytes) | 65,854 | 65,791 | 65,791 |
| `.data`, initialized (bytes) | 86,191 | 86,191 | 86,191 |
| Address fields filled in by the linker | 26,312 | 26,312 | 26,312 |
| Functions in the original's order | 2,111 | 2,068 | 2,109 |
| Functions at the original's address | 2,111 | 2 | 1,779 |
| Static initializers, in order | 265 | 265 | |

- 98.46% of the readable bytes are correct wherever the linker put them. An address counts as correct if it leads to
  the same function or variable.
- 10.50% of all bytes are correct *and* at the original's address. With `/ORDER` it's 67.48%.
- The C runtime calls the same start-up and shut-down functions in the same order
  ([initorder.py](../tools/initorder.py)).

The share at the original's address is a poor measure of progress. One function in another place moves everything
behind it, and the choice described in the next section changes with almost any edit.

## What still differs

| Difference | Size | Cause |
|---|---|---|
| Which of several equal functions the linker keeps | 41 functions out of order, 16 bytes of the runtime library | Depends on functions that the original's linker dropped. They left no trace. |
| Unwind table of `Game::CreateTextRenderers` | 48 bytes of `.rdata` | Dead code in the original ([NOTES.md](NOTES.md#42-unwind-table-of-gamecreatetextrenderers-0x430cf0)) |
| Other `.rdata` | 15 bytes | Not traced |
| Order of names in the import tables | 6 of 11 DLLs | The order comes from the linker's unstable sort |
| Import thunk 0x4a4b06 | 16 bytes, ordered link only | `/ORDER` moves it to the end |
| `.bss` | 260 bytes at 0x564614 and 72 at 0x508c18, plus alignment | Nothing refers to them, so their meaning is unknown |
| Bytes 0x4c0000 to 0x4c4fff | 20,181 bytes | Encrypted by the copy protection; can't be compared |
| Time stamp and the sections `.cms_t`, `.cms_d`, `.idata` | | Added when the file was made and protected |

### Which equal function stays

`/OPT:ICF` merges equal functions. The linker sorts all functions by size and number of relocations, with an unstable
sort, and keeps the first one of each equal group that is still referenced. The sorted list includes functions that
`/OPT:REF` drops afterwards, so the choice depends on code that is no longer in the file. With the original's choices
forced in an instrumented linker, 79% of the bytes stood at the original's address (measured on 2026-12-25).

The start address of `.rdata` and `.data` also depends on this: the runtime library is 16 bytes short at the moment,
which puts both sections one page too low.

## How the original was linked

| Setting | Value | Evidence |
|---|---|---|
| Linker | 6.0, build 8447 | PE and Rich headers |
| Image | base 0x400000, Windows GUI, OS and subsystem 4.0 | PE header |
| Alignment | 0x1000 in memory and in the file | PE header |
| Stack and heap | 1 MB reserved, 4 KB committed, each | PE header |
| Relocations | kept (`/FIXED:NO`) | `.reloc` |
| Optimization | `/OPT:REF,ICF`, no incremental link | equal functions share an address |
| Runtime | static, multithreaded: LIBCPMT, LIBCIMT, LIBCMT | code of the library functions |

All 11 header fields that `link.py` compares are equal.

**Order of the inputs.** Units up to 0x4a4b00; then binkw32, mss32 and dinput8; then a static library with the units
from 0x4a4c20 on; then winmm, kernel32, user32, gdi32, advapi32, shell32, ole32, LIBCPMT, LIBCIMT, LIBCMT, wsock32 and
zlib. The static library explains why import thunks stand between two game units. Its name, `engine.lib`, is ours.

**Precompiled header.** The original used `/Yc` and `/Yu`. Only then does the compiler lay out variables without an
initializer from last to first, as in the original. It also drops unread static tables of a header, unless the header
comes after `#pragma hdrstop`.

**Import libraries.** mss32.lib and binkw32.lib were in the old long format. [mkimplib.py](../tools/mkimplib.py) makes
them that way.

**Sorting.** `link.exe` imports `qsort` from the C runtime of the machine. [mklinker.py](../tools/mklinker.py) gives it
the one from the toolchain, so the result doesn't depend on Wine.

**zlib.** Version 1.1.3, compiled with `/Od`, is byte-exact ([third_party/zlib-1.1.3](../third_party/zlib-1.1.3)).

## What the link proves

The function comparison masks addresses, so it accepts a reference to the wrong thing. The link finds:

- **Wrong references.** Every address in the code is followed through both images.
- **Split or merged variables.** Two variables of ours for one in the original, or the reverse.
- **Missing data and code.** An object can carry tables or a static initializer that no function uses. Some `#include`
  lines look unused but bring these in: see [unk_4a1700.cpp](../src/unk_4a1700.cpp).
- **How a function was defined.** The linker merges equal functions in three separate groups: inline and template,
  public, and static. So two functions at one address in the original belong to the same group.

The rules for the order of functions and data inside an object are in
[NOTES.md](NOTES.md#210-order-in-an-object-and-in-the-program).

### What decides the order behind the last function

The compiler merges two streams of late functions by position: those of the precompiled header, and those of the file
itself (template instances and the `ctype` guard). An inline member from the precompiled header comes behind the guard
only if enough inline code stands in front of it in that header. The original's header had much inline code in front
of `<stdexcept>`; which code isn't known.

### Open leads

Two functions stand where inline members would, but writing them inline changes other functions:

- `MouseInput::GetPosition` 0x4243c0: changes `LobbyScreen::Draw` and four functions of `race_mode.cpp`.
- `Vec3::operator*(float)` 0x40b0c0: changes `StageSign::Step`, `CarBody::Respond` and `Car::PhysicsStep`.

## Running the linked program

[playtest.py](../tools/playtest.py) starts an executable under Wine on a display of its own, without sound and with a
time limit. It sends input, takes screenshots, lists the opened files, and compares them with another run.

Prepare once:

1. Copy the Wine prefix. Never use the compiler's prefix.
2. Make two copies of the installed game with patch 1.01 unpacked over them. The archive spells one folder `DEVICE/`;
   put its `bbdx8.dll` into the existing `Device/`.
3. Put DXVK's 32-bit `d3d8.dll` and `d3d9.dll` beside each executable.
4. Create the folders that the installer makes and the game doesn't: `Data/Replay`, `Data/HighScores`, `SaveGame` and
   `ScreenShots`. Without them, the first finished stage ends in a file error.
5. Put `build/link/RallyTrophy.exe` into one copy and make it writable.

Then compare the two:

```sh
tools/playtest.py ref/RallyTrophy.exe  --prefix P --out out/ref  --do wait:8,shot:a -- setup
tools/playtest.py ours/RallyTrophy.exe --prefix P --out out/ours --do wait:8,shot:a --compare out/ref/files.txt -- setup
```

On 2026-12-24 the normal start (up to the product key dialog) and the setup dialog gave the same files and identical
screenshots for both executables. Everything behind the product key needs the key's owner to type it: no test may type,
make up or bypass it.
