# Autonomous decomp loop

The loop runs from this file. Read it again at the start of every iteration.
Goal: 100% byte-exact, readable C++ for every function. The loop does not stop before that.
Repo: this checkout, working branch `loop-<YYYYMMDD>` (from main), one open PR from it to main.
Scratch: `$S` = the session scratchpad; workspaces live under `$S/ws/`.
Ledger: `analysis/loop-tried.txt`, one line per attempt: `<rung> <address>` (committed, survives restarts).
Rules: AGENTS.md "Source quality rules". Typed C++ only. Asm bodies are not matches. No raw offsets. A `volatile` or
steering alias is allowed only with `// fakematch:` and only when it makes the function exact. These rules hold at
every rung; creativity goes into how the C++ is written and built, never into dropping them.

## Never stop
- There is no stop condition except 100%. Running out of ideas is not one: climb to the next rung of the ladder.
- Never ask the user anything and never wait for them. When something is ambiguous, take the conservative choice
  (keep NONMATCHING, drop the doubtful edit) and write it into the iteration's log line.
- Never launch the game.
- Usage limit (HTTP 429 "hit your 5-hour limit"): agents keep their work. Schedule the wakeup for just after the
  reset time it names, then resume each agent with SendMessage (its id) instead of starting a new one.
- A failed iteration (bad merge, broken build, crashed agent) is reverted (`git checkout -- <paths>`, or
  `git reset --hard` to the last pushed commit if needed), logged, and the loop goes on.
- Daily checkpoint: the first iteration that ends after 07:30 local time writes a summary line to
  analysis/PROGRESS.md, updates the PR description with totals, and merges the PR if its checks pass and the last
  full match run was clean. Then it branches `loop-<YYYYMMDD>` from the new main, opens a new draft PR, and goes on.

## History notes
Since 2026-12-27 (user's decision) old code is not kept in the source: no `#if 0` blocks, git has it. A replaced form is
named by its commit in the commit message or NOTES, not in the source. Comments describe the code as it is: no dates, iterations or
old names. Dated lines stay for `// fakematch:`, `// asm-kept:`, open leads, and the attempts on a function that is not exact yet.

Notes on NONMATCHING functions stay in the source (agents read them to avoid repeats). When a function becomes exact,
its attempt history moves verbatim to `analysis/history/<file>.md` under its address at merge time, and the source keeps
only the why-it-matches notes (levers whose removal breaks the match, SYMBOL/original/fakematch lines, a behaviour line)
plus `// History: analysis/history/<file>.md`. Done for all 216 exact functions with history on 2026-12-06 (1,584 lines).

## The ladder
Pick targets from the lowest rung that still has an untried function (no ledger line at that rung). When a rung
has gone a full iteration with no exact match and no byte gain, or two iterations in a row with no exact
match, move up. After the top rung, start again at rung 1
(ledger lines from earlier passes no longer block a function; each pass uses the new knowledge in NOTES.md).
0. Wrong targets (always first, before any other rung): MATCH functions with a definite finding from
   `python3 -I tools/reloccheck.py --quiet` (list: analysis/reloc-findings.txt; kinds name/content/import/local).
   The bytes match but a global, string, float constant, import or switch label is not the original's. Fix the
   source so the target is right AND the function stays exact (commutative swaps: swap the operands; constants:
   use the original's value/global). Sonnet agents, one file each. A function that cannot keep both goes back
   to NONMATCHING with a note. `[consistency]`/`[alias]` lines are suspects: review, don't chase.
   0b (2026-12-15): EH findings — `python3 -I tools/ehcheck.py --quiet` (list: analysis/eh-findings.txt): MATCH
   functions whose C++ EH data (unwind map, cleanup funclets, try blocks) differs from the original's — wrong member
   layout, destruction order or a stand-in base. Fix the types so the EH data AND the bytes match; same rules as rung 0.
   0c (2026-12-15): phantom declarations — `python3 -I tools/phantoms.py --quiet` (list: analysis/phantom-findings.txt):
   methods declared on a class they are not defined on (per-file views of a real class). Per file: call through the
   real class, retire the view's declarations; bytes, EH data and reactors unchanged; the definite count never rises.
   2026-12-15 (iteration 238): rows whose real address is a shared stub of 6 bytes or less (or carries several classes' markers)
   are `folded`, their own section and count: a linker-folded body says nothing about the owning class; count definite only.
1. Near misses: NONMATCHING at the original size, fewest differing bytes first (`analysis/nonmatching-triage.md`,
   Built == Orig).
2. Size gaps: smallest |Built - Orig| first. The agent brief adds the "Size gaps" section.
3. Least-tried: NONMATCHING whose `// NONMATCHING:` note has the fewest dated attempt lines.
4. Readability: in matched files, replace unnamed fields, `field_xx`/`unk` members and casts through `char*` with
   typed members. Every function must stay exact.
5. Brute force: after the agent has made the structure right, run `tools/permute.py`, `tools/try_variants.py`,
   `tools/declorder.py` and `tools/reorder.py` for hours, not minutes, in the background. Write new generators
   when the existing ones don't cover a hunk (expression reassociation, temp introduction/elimination,
   statement order, `if`/`?:`/`switch` forms, loop shapes, signed/unsigned, `int`/`short`/`char`/`bool`, enum vs int).
6. Context: the code around a function changes its bytes. Move it between translation units, change its
   neighbours, its position in the file, header and include order, inline definition order, which helpers are
   inline members vs free functions vs macros, template vs plain code (naked-predecessor effect, twins.py).
7. Types and layout: re-derive the class from all its uses (ehmap.py for destructor/EH states, calls.py for
   call shapes): bases, empty members, unions, bitfields, member order, by-value vs by-reference returns, operator
   overloads, std::string/vector from the VC6 headers vs hand-written.
8. Build side: check per object whether the original used other switches (`/Og`, `/Ob1`, `/Oy-`, `/GX-`, `/Gy`,
   `/Op`), per-function `#pragma optimize`, `#pragma pack`, `#pragma inline_depth`, or another VC6 service pack
   (`tools/flag_sweep.py`, `tools/vc6.sh`). A change is kept only if it is per file or per function, documented in
   NOTES.md with the evidence, and matches more without breaking anything.
9. Evidence from outside: the 1.00 build (`tools/v100.py`), the same function in other builds or the same
   middleware in other games, Ghidra (`tools/ghidra/`) and REA decompiles, strings and asserts near the function.
10. Fresh eyes: a stronger agent (Opus) per function with a 100+ compile budget, told what every earlier rung found,
    asked for a new hypothesis before any edit. Includes third-party code (Miles, Bink, GameSpy) and functions
    marked "deferred".
Each new lever that works goes into analysis/NOTES.md under a dated heading, and the next iterations use it.

## One iteration
1. `git status` must be clean. Pick 4-6 targets from the current rung, one per source file (two agents never share
   a file or a header they would edit). Append `<rung> <address>` lines to the ledger.
2. Per target: `tools/mkws.sh $S/ws/<name>`; spawn one agent in the background (up to 6 agents per iteration, Sonnet by
   default, up to 2 Opus on the hardest targets (rungs 8-10, large size gaps), ~100 compiles each, no Fable: chosen by the
   user on 2026-12-08 after their weekly tokens reset. Was: Sonnet only, at most 4 (2026-12-06, tokens); before that
   Sonnet for rungs 1-7, Opus for 8-10, up to 3 Fable for rung 10) with: the workspace path, the file, the function addresses, the rung, "read analysis/LOOP.md sections
   Agent brief and rung <n>", and "never touch the main repo, never run git". Launch all of an iteration's agents
   in one message, then end the turn and wait for their notifications (no polling).
3. Merge each workspace: `diff -ruN src $S/ws/<name>/src` and the same for `include`. Reject new raw offsets,
   new asm, volatiles or aliases without `// fakematch:` or kept for a partial gain, deleted history notes, and
   behaviour changes. Copy accepted files in; run `python3 -I tools/match.py --quiet <file>` for each one.
4. Full `python3 -I tools/match.py --quiet` in the background (about 8 minutes); it must end
   `DIFF 0 / COMPILE FAILED 0` with MATCH not lower than before. If not, drop the file that caused it and rerun.
   Then `python3 -I tools/reloccheck.py --quiet`: the number of definite findings in MATCH functions must not
   rise (a merge that adds one is dropped). Then `python3 -I tools/relocset.py --quiet` (order-insensitive targets of
   NONMATCHING functions; 2026-12-15 baseline 7 of 61 differ, all explained in NOTES iteration 190): it must not rise
   without an explanation. Then `python3 -I tools/progress.py`. Every third iteration also run `python3 -I tools/triage.py`.
5. Append one log line to analysis/PROGRESS.md (rung, targets, results). `git add` only the paths you changed plus
   the ledger; commit with no co-author line; `git push`. Then `rm -rf $S/ws/*`.
6. Schedule the next iteration about one minute out.

## Agent brief
You work ONLY inside your workspace directory. Never touch the main repo, never run git.
Project: byte-matching C++ reconstruction of Rally Trophy 1.01, MSVC 6.0 SP5 (`/O2 /Oa /G6 /GX`).
Read `AGENTS.md` ("Source quality rules"), then the lever sections of `analysis/NOTES.md` (conventions near the
top, "Rounds 13-16 levers", "Levers from 2026-11-17", "Levers from 2026-12-03", the inline-helper sweep, "First
temps"). Each target already has a `// NONMATCHING:` note on what differs and what was tried: read it, don't repeat it.

Tools (from the workspace):
- `python3 -I tools/match.py --quiet src/<file>.cpp`: built/original size and differing bytes per function.
  (2026-12-22) A `WARNING <file>:<line>` on stderr names a marker whose definition is not within 15 lines after its comment block (or comes after the next marker): that function is not checked.
- `python3 -I tools/insdiff.py --norm src/<file>.cpp 0xADDR`: aligned instruction diff. Start here.
- `tools/sizegap.py`, `tools/slotmap.py`, `tools/calls.py`, `tools/ehmap.py`, `tools/try_variants.py`
  (set `RT_TRY_DIR` to a new empty subfolder of the workspace: the tool wipes that directory), `tools/idiom.py`: see tools/README.md.
- `tools/x87check.py --exact` (2026-12-24): after a full `match.py`, run
  `for i in 0 1 2 3 4 5 6 7; do echo $i; done | xargs -P4 -I{} sh -c 'python3 -I tools/x87check.py --exact --part {}/8 > build/x87-{}.log'; cat build/x87-?.log`
  (about 2 minutes). Every part must end in a SUMMARY with skipped 0 and findings 0: a finding is a wrong or swapped
  float global / literal in an exact function, which `match.py` cannot see.
- `python3 -I tools/x87check.py --sym --resolve src/<file>.cpp:0xADDR` (2026-12-20): differing float expression trees with
  globals named by address; any `(a + (b + c))` vs `(b + (a + c))` pair is a behaviour difference to fix (explicit
  parentheses), and must stay fixed after every edit of the function (VC6 re-associates sums of one function together).

Method: find the first differing hunk, form a hypothesis from the levers, test it, keep what lowers the differing
bytes at the original size. At least 25 NEW compile cycles per function unless it goes exact; earlier
attempts in the notes do not count, and "every variant gave the same diff" is a reason to change the structure
(helpers, types, context, permuter), not to report early.

Rules: typed C++ only; no new raw offsets or `__asm`; behaviour unchanged; on a function that is not exact yet, keep its history notes and
append one dated line with what you tried. Steering-only code (`volatile`, dummy copies, aliases) needs `// fakematch:` and is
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
