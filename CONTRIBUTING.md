# Contributing

This project reconstructs functions from the official Rally Trophy 1.01
executable and checks compiled x86 code against a locally supplied copy.
Please read the project [README](README.md),
[architecture overview](docs/architecture/overview.md), and
[matching notes](analysis/NOTES.md) before making changes.

## Matching changes

1. Check `analysis/PROGRESS.md` for current priorities and existing
   work. Open an issue or draft PR early for a larger range so work does
   not overlap. (`analysis/COORDINATION.md` is a local, untracked board for
   agents sharing one checkout.)
2. Use the original function address as its stable identifier. Put REA Evidence
   IDs in analysis notes for non-trivial binary claims; label plain observations
   and inferences clearly.
3. Make one small source change at a time. A `FUNCTION` marker means that
   function passed the byte matcher; use `NONMATCHING` while it still differs.
   Neither marker by itself certifies runtime behavior. A `FUNCTION` marker also
   requires the source quality rules in [`AGENTS.md`](AGENTS.md): C++ rather than
   inline assembly, typed members instead of fixed offsets, each type declared once.
4. Run a focused matcher check while iterating. Before recording a completed
   change, run the full matcher and refresh the generated progress report:

   ```sh
   python3 -I tools/match.py --quiet src/your_file.cpp
   python3 -I tools/match.py --quiet
   python3 -I tools/progress.py
   ```

5. Keep commits limited to the files you changed and verified. The worktree is
   shared during active analysis; preserve other contributors' edits and claims.

## Automatic checks

`python3 -I tools/ci.py` runs the same checks as GitHub Actions, in a few seconds and without
the compiler or the game: no game files or personal paths, one marker per function, tagged
inline assembly, consistent tables, working links, a current progress report, and the tests
of the tools. GitHub also lets clang parse every source file (`ci.py compile`; skipped locally without
clang and Windows headers). A green result does not mean that the code matches: CI has neither Visual C++ 6
nor the executable, so say in the pull request that you ran the full matcher. The checks are
described in [`tools/README.md`](tools/README.md).

## Reference material

Do not add game executables, DLLs, disc images, extracted assets, or unreviewed
binary-analysis dumps to a change. The matcher requires a locally supplied
official executable, which is ignored by Git. See the root README for setup and
the license. Contributions are accepted under the GNU GPL v3 (`LICENSE`).
