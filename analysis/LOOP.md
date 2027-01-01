# Working on what is left

For people and agents who continue the decompilation. Until December 2026 this file ran an automatic loop over hundreds of open
functions; that text is in git (c0ccb1db). The rules for the source are in [AGENTS.md](../AGENTS.md), the compiler's behaviour and
what to try in [NOTES.md](NOTES.md).

## What is left

1. The open item in [NOTES.md, section 4](NOTES.md#4-the-open-item). Only with new evidence.
2. The lines tagged `// fakematch:`. Each marks a spelling chosen for its bytes. Take one function at a time and all its tricks
   together: one alone often looks necessary only because of the others. Suspect our own locals, helpers and views first.
3. Unnamed members (`unk..`) and vague names, when there is evidence for a better one.

## One change

1. Start from a clean `main`, one branch and one pull request per topic. Several agents: one workspace each (`tools/mkws.sh`), never
   two on the same file or header. Merge a workspace with the commit it was made from.
2. Edit, then `python3 -I tools/match.py --quiet src/<file>.cpp`; after a header, every file that includes it.
3. A trick may stay only if the function is exact with it. It gets `// fakematch: <date>: <what differs without it>`. An accessor or
   helper of ours that has one user and exists for the bytes is a trick too.
4. Never change behaviour for bytes. Never add a declaration for a symbol count.

## Before a merge

All of these, on the merged tree. The numbers are those of 2026-12-27; none may get worse.

| Check | Result |
|---|---|
| `match.py --quiet` | 2110 MATCH, 1 NONMATCHING, DIFF 0, COMPILE FAILED 0 |
| `reloccheck.py --quiet` | 0 findings |
| `relocset.py --quiet` | 0 differ |
| `ehcheck.py --quiet` | 553 of 554 identical (Game::CreateTextRenderers) |
| `x87check.py --exact` (`--part i/8` for eight parts) | 0 findings, 0 skipped |
| `phantoms.py --quiet` | 0 definite |
| `linkcheck.py --with-data` | 0 left, 0 data definitions and 0 vtable slots differ |
| `link.py` | both links finish, "size check" passes, 265 of 265 static initializers |
| `ci.py` | all ok |

Then `progress.py`, and `triage.py` if an open function changed. Merge the pull request only when every GitHub check says "pass": a
cancelled check is not a pass, although `gh pr checks` then ends with exit code 0.

## Comments and notes

- Comments describe the code as it is: no dates, iterations, commits or old names, and no old code (`#if 0`); git has it. Dated lines
  stay for `// fakematch:`, `// asm-kept:`, open leads, and the attempts on a function that is not exact yet.
- When a function becomes exact, its attempts move to `analysis/history/<file>.md`; the source keeps one or two lines on what makes it
  match, and `// History: analysis/history/<file>.md`.
- A new rule about the compiler goes into [NOTES.md](NOTES.md), the measurements behind it into [NOTES-log.md](NOTES-log.md).
