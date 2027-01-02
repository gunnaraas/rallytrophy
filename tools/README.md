# Decomp tools

The tools here compile C/C++ source with the project's local VC6 toolchain,
compare object code with the reference executable, and generate progress views.
They expect locally supplied game files and toolchain components; see
[`analysis/NOTES-log.md`](../analysis/NOTES-log.md) and the root [README](../README.md).

## Matching

- [`match.py`](match.py): compile source files and compare every marked
  function with the locally supplied PE. Pass source paths for a focused check;
  use `--quiet` for concise output.
  With `RT_EXTRA_FLAGS=/DRT_LAYOUT_CHECKS` it also compiles the size and offset checks of the classes: only `COMPILE FAILED 0` counts in that run.
- [`objcmp.py`](objcmp.py): compare one compiled COFF function against a PE
  range; normally called by `match.py`.
- [`reloccheck.py`](reloccheck.py): relocation-target audit, the check `objcmp.py` leaves out (it masks
  linker-filled fields, so a MATCH can still store two globals in swapped order). Run `match.py` first;
  `reloccheck.py [--quiet] [FILE...]` reads `build/obj` and pairs each relocated field with the original's
  value at the same place (absolute operand, or `call`/`jmp` destination). The built target is resolved from
  the address in the name (`DAT_`/`PTR_`/`FUN_`/`s_`...), the `__imp_` API (SecuROM sites via
  `analysis/api_callsites.csv`), the function markers, labels inside the function (switch tables), the bytes
  of string literals and `__real@` floats, or else by consistency (majority address per symbol over all
  functions). One line per finding: `file func 0xADDR +off: built SYM(+addend) -> 0xBUILT expected 0xORIG
  [kind]`; `[consistency]` and `[alias]` (several data symbols on one original address, often harmless
  shared constants or folded vtables) are suspects, the rest definite. Exit 1 if a MATCH function has a
  definite finding. NONMATCHING functions pair fields through runs of equal bytes; the rest are skipped.
  Commutative swaps (`fld a; fmul b` vs `fld b; fmul a`) show up too: same result, other operand order.
- [`phantoms.py`](phantoms.py): phantom-declaration audit (a member declared on a class the original defines it on another class). Text evidence from address comments in include/ and src/, object evidence from reloccheck's resolution of undefined `?Name@Class@@` call targets; writes `analysis/phantom-findings.txt`, exit 1 on definite findings. `phantoms.py [--quiet] [--no-objs] [--no-write]`; run `match.py` first for the object evidence.
- [`ehcheck.py`](ehcheck.py): compares the exception data of exact functions (unwind table, cleanup code, try blocks) with the original's; match.py does not see it. `ehcheck.py [--quiet] [--nonmatching]`.
- [`localslots.py`](localslots.py): computes the stack slots of unused local objects from the names of the locals.
- [`issues_refresh.py`](issues_refresh.py): updates the GitHub module issues from the markers in `src/`; a dry run unless `--apply` is given.
- [`linkcheck.py`](linkcheck.py): whole-program link audit over all objects in build/obj (run `match.py` first; about 10 s): undefined symbols by group with original addresses, duplicates, inline copies that differ, data contents, vtable slots, original code no list covers, and the C++ initializer table against our objects. `--list GROUP[,GROUP]|all` prints members; `--with-data` counts what is left with the output of `mkdata.py` and `mkimplib.py`; `--link DIR` does that and runs LINK.EXE with /FORCE and a map file (the resulting `*.image` holds the game's data: never run it, delete it afterwards).
- [`link.py`](link.py): links the whole program with the VC6 linker into `build/link/RallyTrophy.exe` (all objects, `mkdata.py`'s data, the import libraries, the resources from your own exe; never run it or commit it)
  and compares it with the original: header settings, imports, section sizes, functions at their address, function and initializer order, variables with two storages. `build/link/stubs.txt` lists every
  stand-in for a name without a definition (`alias`, `folded`, `break` = int 3). A second image with the functions in the original's order shows what would still differ if the order were right.
  At the end it counts the bytes of the linked image that equal the original's, per section: at the same address, moved, encrypted, and what the rest is (`--list bytes` prints the places).
  Run `match.py` first; about 50 s; `--list PART|all` prints the members. Results and the to-do list: [`analysis/linking.md`](../analysis/linking.md).
- [`initorder.py`](initorder.py): compares the start-up and shut-down tables of both linked images (C++ and C initializers, pre-terminators, terminators) with the original's, entry by entry: same functions, same order, extra, missing.
  A function of ours must have the original's bytes and name the same variables and functions, its `$E` callees and `atexit` destructors included. Run `match.py` first; about 1 min (`--no-link` reuses `build/link/`); `--list` prints every entry. Exit 1 on a difference.
- [`mkdata.py`](mkdata.py): writes `build/gamedata.obj`, a COFF object with every global our objects use and no source defines: the original's bytes (from your own `orig/RallyTrophy.exe`; never commit it), pointers as relocations to our symbols. Reports variables that exist twice in our objects (`split`) and pointers without a symbol. `--list` prints every item with address, size and users.
- [`mkimplib.py`](mkimplib.py): writes `build/implib/*.def` and `*.lib` for the DLLs the toolchain has no import library for (mss32, binkw32, dinput8), from the import names in the original. mss32 and binkw32 become libraries of the old form (VC5, `LIB /LINK50COMPAT`), as the Rich header of the original shows: each call thunk is a COMDAT that takes part in `/OPT:ICF`.
- [`mklinker.py`](mklinker.py): writes `build/linker/link.exe`, a copy of LINK 6 that uses the `qsort` of the toolchain's `LIBC.LIB` instead of the one of the MSVCRT.dll at hand (Wine's orders equal elements differently). `link.py` calls it when the file is missing; keep it untracked.
- [`relocset.py`](relocset.py): the order-insensitive companion for NONMATCHING code, where `reloccheck.py`
  skips unpaired fields. Compares the multiset of resolved relocation targets of a function with the
  original's (strings and floats by content, calls and globals by address, imports by API) and prints what
  only the build or only the original references. `relocset.py [--quiet] [--all] [FILE...]`; a wrong string,
  constant, global or callee shows as one ours-only plus one original-only line.
- [`scratch_asm.py`](scratch_asm.py): extract and inspect target instruction
  bytes while analyzing a function.
- [`try_variants.py`](try_variants.py): compile alternative source forms for
  one function and report which variants match, by positional bytes and by
  aligned instructions (`insns differ`). `RT_TRY_DIR` moves its
  scratch directory so parallel runs do not collide.
- [`search.py`](search.py): searches ordinary spellings of one function for an exact one, starting from a plain form. It compiles 40
  forms in one run of cl, 10 to 40 forms a second per job, rewrites operand and statement order, declarations, loops and constants,
  and takes further spellings from a file (`-a`); these decide success more often than the number of forms. Exact forms are reduced
  to the edits they need. It never writes redundant parentheses, casts, `volatile` or new locals.
- [`permute.py`](permute.py): random hill-climbing permuter over
  `try_variants.py` (statement swaps, commuted operands, if/else flips,
  inlined temporaries, counted-loop rewrites, int-typed copies, split declarations,
  expanded compound assignments, ternaries); never edits the source, writes the best body to
  `build/permute/<addr>/best.cpp`, ranking by aligned instructions first.
  Apply it only on MATCH: mutations can
  reorder dependent statements.
- [`reorder.py`](reorder.py): safe statement-order hill climber. Takes runs of consecutive simple statements
  (expression statements, declarations with initialisers, same indent, no control flow), builds a conservative
  dependency graph (identifier reads/writes; `->`/`.`/`[]` memory accesses commute only on the same base with
  different constant fields/literal indices, or on distinct named objects; calls, `__asm`, `volatile` pairs and
  unparsable lvalues never move; `--pure NAME,..` declares side-effect-free helpers) and hill-climbs over the
  dependency-respecting orders with `try_variants.py`. Every order it tries preserves behaviour, so unlike
  `permute.py` any improvement can be kept. `--lines A-B` (file line numbers) restricts the search;
  `--selftest` checks the dependency analysis. Writes `build/reorder/<addr>/best.cpp` and `best.diff`.
  Limits: operator overloads and macros that look like lvalues are not modelled (macros count as calls), faulting
  order (null deref, division) is ignored, and distinct named objects are assumed not to alias.
- [`declorder.py`](declorder.py): permute groups of local declarations that sit directly above an inline-asm
  transform macro (their stack slots follow declaration order) and keep the best order per group.
- [`flag_sweep.py`](flag_sweep.py): score every NONMATCHING function in the
  given files under alternative compiler flags.
- [`asm_helpers.py`](asm_helpers.py): list NONMATCHING functions whose
  original contains inlined x87 `__asm` helpers the build lacks.
- [`numdiff.py`](numdiff.py): list instruction pairs of NONMATCHING functions that differ only in one number;
  finds wrong field offsets, struct sizes and constants in the source (many hits are only a different pointer anchor).
- [`formats/check.py`](formats/check.py): readers for every file format, checked against all real game files; see
  [`docs/formats`](../docs/formats/README.md).
- [`formats/keys_doc.py`](formats/keys_doc.py): compares the key tables of `docs/formats/config-keys.md` with the `ConfigKey` arrays in `src/`.
- [`playtest.py`](playtest.py): starts a game executable on an invisible display with a time limit, takes screenshots and
  compares the files it opens with those of the original. Never types a product key.
- [`zlibcheck.py`](zlibcheck.py): compiles `third_party/zlib-1.1.3` (`/Od`) into `build/zlib/zlib.lib` and compares its
  code, jump tables and data with the original (2 s; all 28 functions exact). `link.py` runs it.
- [`x87check.py`](x87check.py): `--exact [--part I/N]` checks every byte-exact function
  for wrong or swapped float globals and literals, which `match.py` masks (x87 operands
  resolved, plus the symbolic comparison); ends with a SUMMARY line of functions checked,
  skipped (with the reason) and with findings; 8 parts, 4 at a time, take about 2 minutes.
  Without it, for NONMATCHING work: list x87 arithmetic chunks that differ between
  the original and the build (real operands), to spot wrong sum order, dropped
  terms or wrong fields; `--all --quiet` summarises every NONMATCHING function.
  `--sym` evaluates the x87 stack symbolically and prints only float stores,
  call arguments and compares whose expression trees differ (commutative order
  normalised, association not), which also catches `(a+b)+c` vs `a+(b+c)`.
  Events carry their address (original VA / object offset); float constants
  are compared by value (exe `.rdata`, `__real@` literals, read-only object
  data, `DAT_xxxxxxxx` externs). `--sym --list` prints one line per differing
  event: `orig_addr | built_off | orig tree | built tree` (`-` = unpaired).
  `--sym --resolve` (2026-12-20) names writable globals by their original
  address (`@509630`) instead of `G`, resolving the object's relocations like
  `reloccheck.py` (`insdiff.fill`), and also compares float stores into a local
  Vec3 whose address is passed on (`&slot`), so a re-associated sum of globals
  or of a by-pointer argument shows up. Locals are still renamed per event
  (`L0`..): a sum of three plain locals stays invisible; compare its fsqrt /
  faddp chain in `insdiff.py --resolve` instead.
  `--sym --locals` (2026-12-20, iteration 280) closes that gap: stack locals
  and call results keep one name for the whole function (a temporary spilled
  across a call stays its expression tree, since a call then forgets only the
  12 bytes after a lea'd slot; a local struct read back is `V<n>+<offset>`, n
  = rank of its base's first lea in the code, so the name does not depend on
  the load order of a sum; other locals `S<n>`, call results `R<n>`). It
  also prints, per function, every sum / product of three or more terms that
  both sides compute but group differently (`regrouped`, terms flattened,
  anywhere in the function) and every `a - b` / `a / b` taken the other way
  round (`swapped`; `(a-b)^2` vs `(b-a)^2` has the same value); `--quiet`
  gives the counts. `--all --sym --resolve --locals --quiet` is the
  re-association sweep. Default output is unchanged.
- [`insdiff.py`](insdiff.py): aligned instruction diff of one NONMATCHING
  function against the original (after `match.py` on its source).
  `--resolve` (2026-12-20) shows every relocated operand as its target
  (`@<original address>`, `imp:<API>`, `lit:<value>`, `?<symbol>`) instead of
  0, so two listings differ where the referenced global differs (VC6
  re-associates `a + b + c` of globals; the masked listing hides it).
  `--resolve --hidden` prints only the pairs that align equal masked but
  differ resolved; in shifted code check each against the full listing.
  The resolver is shared with `relocset.py` (`reloccheck.resolver`).
- [`calls.py`](calls.py): side-by-side call sequence of one NONMATCHING
  function (original vs build); the first `!` row is usually the structural
  difference (missing/extra inline expansion, wrong operand type, moved block).
- [`ehmap.py`](ehmap.py): the original's C++ EH FuncInfo for a function:
  unwind map (state, parent state, cleanup funclet with its destructor and
  `[ebp-X]` slot) and try blocks, i.e. every destructible local/temporary.
- [`dossier.py`](dossier.py): rank every NONMATCHING function by structural
  lead strength (EH map vs stored states, misaligned calls, frame deltas, prior
  log mentions) into `analysis/dossier.md`; pick agent targets from the top.
- [`mkws.sh`](mkws.sh): make a scratch workspace (tracked files from HEAD plus
  links to `orig/`, `toolchain/`, `extracted/` and a private `build/`) so
  parallel agents never share `build/obj`.
- [`sizegap.py`](sizegap.py): where a NONMATCHING function's size difference comes from. Aligns both
  instruction streams by shape, ranks the differing hunks by byte delta and labels each with our
  source lines (from a `/FAs` listing); `-v` shows the instructions. Start here for "size" functions.
- [`slotmap.py`](slotmap.py): stack-slot map of one function. Labels each of the original's
  `[esp+X]` slots with the source local that lands there in our build (from a `/FAs` listing),
  with reference counts on both sides, and flags locals in a different slot. Use it on
  "frame/slot order differs" near misses together with the reference-count rule in NOTES-log.md.
- [`twins.py`](twins.py): whole-function twins. Ranks, for every NONMATCHING function, the most similar functions of
  the original exe by instruction shape (registers and numbers masked): a matched twin (`M`) is a worked example of
  the source form to port, a NONMATCHING twin (`N`) is a sibling the same fix should carry. `--diff A B` prints the
  shape diff of two originals. Run it after every wave: new matches become new references.
- [`idiom.py`](idiom.py): ask the byte-exact corpus which source form produces an instruction idiom.
  `--build` indexes every matched function from `/FAcs` listings (original instruction -> source
  line); `idiom.py ADDRESS` looks up each differing hunk of a NONMATCHING function and prints the
  source forms that produced the same instructions elsewhere; `-e 'REGEX'` greps the corpus
  (`a;b` consecutive instructions, `-w N` one regex over N joined instructions with groups tying
  registers). Read the hit in context and copy its form, not its names.
- [`v100.py`](v100.py): second witness. Maps every 1.01 function onto the 1.00 build from the disc (same source,
  four months earlier) and classifies it as same / numbers / changed / none; `v100.py 0xADDR` prints the
  instruction diff 1.00 -> 1.01. A function that changed between the builds shows the same source compiled in
  two contexts (0x41b270: matrix as a member in 1.00, a local in 1.01).
- [`v100log.py`](v100log.py): 1.00 debug-log sites (calls to the 1.00 logger 0x470cf0) per 1.01 function, with
  status, file and format strings. 1.01 compiles the calls out, but the dead statements still change VC6's inlining;
  restore them with `DEBUG_LOG(...)` from include/debug_log.h (analysis/NOTES-log.md, iteration 38).
- [`triage.py`](triage.py): classify every NONMATCHING function by its first differences (size, order,
  registers, EH state) after a full `match.py` run; a full run rewrites `analysis/nonmatching-triage.md`.
  `original_size()` gives the original function size exactly as the matcher compares it.
- [`structural.py`](structural.py): cluster NONMATCHING functions by stack
  frame, EH-state and call-count differences from the original (`--rows` for
  per-function detail).
- [`vc6.sh`](vc6.sh): run a VC6 tool through the local Wine/Distrobox setup.

## Checks

- [`ci.py`](ci.py): `python3 -I tools/ci.py [CHECK...]` runs what GitHub Actions runs on every pull request and on `main`
  (about 3 s, standard library only, no compiler and no game). It cannot prove a match; that stays with `match.py`.

  | Check | Finds |
  |---|---|
  | `hygiene` | game files, build products and other binaries, product keys, tokens, personal paths, conflict markers (never prints the text it found) |
  | `markers` | a marker with an unknown address, a second marker, one in `#if 0`, in a header or without a definition behind it; a function without a marker |
  | `asm` | inline assembly of more than two instructions that no comment calls the original's own (`// asm-kept: <evidence>`) |
  | `includes` | `#include "..."` of a missing file, unbalanced `#if` / `#endif` |
  | `compile` | C++ that clang refuses (syntax, types, unknown names) and size or offset checks of the classes (`RT_LAYOUT_CHECKS`) that fail |
  | `tables` | `analysis/*.csv`: wrong number of fields, bad or duplicate addresses, wrong order, a name in `globals.csv` that the source no longer has |
  | `links` | relative links in Markdown files that lead nowhere |
  | `progress` | `PROGRESS-REPORT.md` or `progress.svg` older than the markers: run `progress.py` |
  | `tools` | syntax errors in the Python and shell tools, and the tests in [`tests/`](tests/) |

  Old findings that are accepted for now stand in [`ci_baseline.txt`](ci_baseline.txt); take a line out when it is fixed, add none.
  `compile` needs clang and Windows headers; without them the default run leaves it out. GitHub takes mingw's
  (`apt install clang mingw-w64-i686-dev`); with a VC6 toolchain at hand:
  `RT_WINDOWS_HEADERS=toolchain/vc98/include python3 -I tools/ci.py compile` (about 15 s). The C++ library is our own in
  [`clang/include/`](clang/include/): declarations with the members and sizes of VC6's, only what the game code uses. If the check
  does not know a header or member that VC6 has, add it there. It proves neither a match nor that VC6 accepts the code.
  A new check needs a test in [`tests/test_ci.py`](tests/test_ci.py) that breaks a small repository and expects the finding.
  [`tests/test_tools.py`](tests/test_tools.py) tests the format readers, the object comparison and other pure Python parts on made-up data.

## Inventory and reports

- [`progress.py`](progress.py): regenerate the progress summary, progress SVG,
  and function-size/complexity map after a successful full matcher pass.
- [`patch_exe.py`](patch_exe.py): place exact matched bodies into a local PE
  image for experiments; it does not produce a verified full rebuild.
- [`securom_api_map.py`](securom_api_map.py): support analysis of the protected
  executable's import-call dispatcher.
- [`ghidra/`](ghidra/): scripts for exporting function inventories and
  decompilation ranges from a local Ghidra project.
- [`c2trace/`](c2trace/): traces the VC6 back end while it compiles a file (instruction lists per phase, operand sort
  keys, write watches) and documents the c2.dll functions read so far.
