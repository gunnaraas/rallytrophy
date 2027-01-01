# Rally Trophy decompilation

This repository contains C++ source code for Rally Trophy 1.01 (Bugbear, 2001), reconstructed from the Windows
executable. Compiled with the original compiler, Visual C++ 6.0 SP5, **all 2,111 game functions produce the same machine
code as the shipped game**.

Use it to study how the game works: its physics, computer drivers, file formats and renderer interface. It isn't a port
or a release of the game, and it contains no game files.

![Decompilation progress](analysis/progress.svg)

## Where to start

| You want to | Read |
|---|---|
| Understand the program | [Architecture overview](docs/architecture/overview.md) |
| Know what the game computes | [How the game behaves](docs/behaviour/README.md) |
| Read or write the game's files | [File formats](docs/formats/README.md) |
| Learn how the code was matched | [Compiler guide](analysis/NOTES.md) |
| Change something | [Contributing](CONTRIBUTING.md) |

## What is certain

- **The code.** A tool compares every function with the original, byte by byte. The numbers are in the
  [progress report](analysis/PROGRESS-REPORT.md).
- **Not the names.** The executable has no debug information. Names of files, classes, functions and variables are ours,
  except those that appear in strings, in the renderer interface or in libraries.
- **Not every spelling.** Different source code can compile to the same bytes. Places where we picked a spelling only for
  its bytes are marked `// fakematch:`.

Two details outside the function code still differ from the original file: the exception table of one function, and the
order in which the linker placed some functions. See [Linking the whole program](analysis/linking.md).

## Build and compare

You need your own copy of the game, Visual C++ 6.0 SP5 and, on Linux, Wine. None of them is included.

1. Extract the disc image into the repository folder:

   ```sh
   7z x "Rally Trophy.iso" -oextracted
   ```

2. The disc has version 1.00. Apply the official patch 1.01, then copy the patched executable to `orig/RallyTrophy.exe`.
   The [compiler guide](analysis/NOTES.md#executable) has its checksum.

3. Set up the compiler in `toolchain/` as described in the [compiler guide](analysis/NOTES.md#toolchain).

4. Compile and compare all functions:

   ```sh
   python3 -I tools/match.py --quiet
   ```

   To check a single file, add its path, for example `src/sky.cpp`.

## Repository layout

| Folder | Contents |
|---|---|
| `src/`, `include/` | The reconstructed source code |
| `docs/` | What the game does and how it is built |
| `analysis/` | Compiler guide, function tables and the history of the work |
| `tools/` | Matcher, checks and analysis tools ([list](tools/README.md)) |
| `third_party/` | zlib 1.1.3, which the game contains |
| `orig/`, `extracted/`, `toolchain/` | Your own copies of the game and the compiler; ignored by Git |

## Use of AI

AI coding agents wrote most of this code, directed by a person. The byte comparison checks the code; it can't check
names, comments or documents, so treat those as careful interpretation.

## License

The reconstructed source code and the tools are licensed under the [GNU GPL v3](LICENSE). The license doesn't cover the
original game, its code or its assets, which belong to their respective owners. Don't commit game files.
