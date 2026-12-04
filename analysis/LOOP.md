# Overnight decomp loop

The autonomous loop runs from this file. Read it again at the start of every iteration.
Repo: this checkout, branch `loop-overnight` (from main). PR: one open PR from `loop-overnight` to main.
Scratch: `$S` = the session scratchpad; workspaces live under `$S/ws/`, the attempt ledger is `$S/tried.txt`.
Rules: AGENTS.md "Source quality rules". Typed C++ only. Asm bodies are not matches. No raw offsets. A `volatile` or
steering alias is allowed only with `// fakematch:` and only when it makes the function exact.

## Run without interruption
- Never ask the user anything and never stop to wait for them. When something is ambiguous, take the conservative
  choice (keep NONMATCHING, drop the doubtful edit) and write it into the iteration's log line.
- Never launch the game.
- A failure in one iteration does not end the loop: revert that iteration's files (`git checkout -- <paths>`),
  log the failure, go on to the next iteration.
- Hard stop: the first iteration that ends after 07:30 local time, or when the build cannot be brought back to
  `DIFF 0 / COMPILE FAILED 0` after a revert to the last commit. The loop never stops because matches dry up; it
  moves to the next tier instead.

## Target tiers (rotate; never pick a function already in `$S/tried.txt` twice tonight)
1. Near misses: NONMATCHING at the original size, fewest differing bytes first (`analysis/nonmatching-triage.md`,
   Built == Orig).
2. Size gaps: smallest |Built - Orig| first. Agent brief also gets the "Size gaps" section below.
3. Least-tried: NONMATCHING whose `// NONMATCHING:` note has the fewest dated attempt lines.
4. Readability: in matched files, replace remaining unnamed fields, `field_xx`/`unk` members and casts through
   `char*` with typed members. Every function must stay exact. Counts as progress for the log, not as a match.
Use tier 1 until an iteration from it yields nothing, then tier 2, and so on; after tier 4, go back to tier 1.
Skip third-party code (Miles, Bink, GameSpy) and anything marked "deferred" in analysis/PROGRESS.md.

## One iteration
1. `git status` must be clean. Pick 4-6 targets from the current tier, one per source file (two agents never share
   a file or a header they would edit). Append them to `$S/tried.txt`.
2. Per target: `tools/mkws.sh $S/ws/<name>`; spawn one Sonnet agent in the background with: the workspace path,
   the file, the function addresses, "read analysis/LOOP.md section Agent brief", and "never touch the main repo,
   never run git". Launch all of an iteration's agents in one message, then end the turn and wait for their
   notifications (no polling).
3. Merge each workspace: `diff -ruN src $S/ws/<name>/src` and the same for `include`. Reject new raw offsets,
   new asm, volatiles or aliases without `// fakematch:` or kept for a partial gain, deleted history notes, and
   behaviour changes. Copy accepted files in; run `python3 -I tools/match.py --quiet <file>` for each one.
4. Full `python3 -I tools/match.py --quiet` in the background (about 8 minutes); it must end
   `DIFF 0 / COMPILE FAILED 0` with MATCH not lower than before. If not, drop the file that caused it and rerun.
   Then `python3 -I tools/progress.py`. Every third iteration also run `python3 -I tools/triage.py`.
5. Append one log line to analysis/PROGRESS.md (tier, targets, results). `git add` only the paths you changed;
   commit with no co-author line; `git push`. Then `rm -rf $S/ws/*`.
6. Schedule the next iteration about one minute out.

At the hard stop: write the summary line to analysis/PROGRESS.md, push, and update the PR description with the
night's totals. Merge the PR only if its checks pass and the last full match run was clean.

## Agent brief
You work ONLY inside your workspace directory. Never touch the main repo, never run git.
Project: byte-matching C++ reconstruction of Rally Trophy 1.01, MSVC 6.0 SP5 (`/O2 /Oa /G6 /GX`).
Read `AGENTS.md` ("Source quality rules"), then the lever sections of `analysis/NOTES.md` (conventions near the
top, "Rounds 13-16 levers", "Levers from 2026-11-17", "Levers from 2026-12-03", the inline-helper sweep, "First
temps"). Each target already has a `// NONMATCHING:` note on what differs and what was tried: read it, don't repeat it.

Tools (from the workspace):
- `python3 -I tools/match.py --quiet src/<file>.cpp`: built/original size and differing bytes per function.
- `python3 -I tools/insdiff.py --norm src/<file>.cpp 0xADDR`: aligned instruction diff. Start here.
- `tools/sizegap.py`, `tools/slotmap.py`, `tools/calls.py`, `tools/ehmap.py`, `tools/try_variants.py`
  (set `RT_TRY_DIR` inside the workspace), `tools/idiom.py`: see tools/README.md.

Method: find the first differing hunk, form a hypothesis from the levers, test it, keep what lowers the differing
bytes at the original size. At least 25 compile cycles per function unless it goes exact.

Rules: typed C++ only; no new raw offsets or `__asm`; behaviour unchanged; keep every history note and append one
dated line with what you tried. Steering-only code (`volatile`, dummy copies, aliases) needs `// fakematch:` and is
allowed only if the function becomes exact. If exact, change the marker to `// FUNCTION: RALLYTROPHY 0x...`.
The file must end `DIFF 0 / COMPILE FAILED 0`; if you edit a header, rerun every src file that includes it.
For tier 4 (readability), every function in the file must stay exact.

Report (at most 30 lines): per function EXACT or NONMATCHING (differing bytes before -> after, sizes), the lever
that worked or what is left.

### Size gaps
Compare instruction streams first and find the structural difference: an extra or missing instruction (a reload,
a dead store, a short/near jump, movzx/movsx width, an inlined helper vs a call, loop vs straight-line, compare
direction). Fix that before scheduling. Known causes: a never-read `mov [esp],0` is a by-value return of a class
with a destructor; `char`/`short` vs `int` members; `bool` vs int returns; a pointer alias in a loop test; an
empty-destructor member that adds EH states; chained `a = b = v` vs separate stores; separate `return false` exits;
`double` temps for shared products; forceinline `Set`/`AddTo` helpers; parameter order of inline helpers picks
stack slots; reversed declaration order swaps registers.
