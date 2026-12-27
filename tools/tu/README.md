# Translation-unit merge helpers (2026-12-14, TU audit)

Our src/ files were first split by address range; several original source files were split across several of ours.
Evidence that files are one TU: their functions interleave in the original's address order, and/or a mutable
.data/.bss object is referenced only from their combined range (see analysis/NOTES-log.md, iterations 160-167).

- `merge.py OUT FILE...` merges src files into one, top-level items ordered by function marker address.
- `renum.py SRC.cpp [--dry]` rebinds `// SYMBOL: _$E<n>` anchors to the compiler's new static-initialiser numbering
  (matched by exact bytes against build/obj/<name>.obj); merging changes the `_$E` counter.
- `interleave_scan.py` lists A..B..A runs of src files in address order (the interleave evidence).
- `verify.py NEW OLD...` compares the multiset of `//` lines: a merge must not lose comment or history lines.

After a merge: every exact function stays exact, no NONMATCHING one gets worse, reloccheck 0 definite in MATCH.

TU-count check (iteration 170): the compiler emits exactly one `ctype<wchar_t>::id` guard/atexit initialiser pair (a
25-byte function followed by a 12-byte one) per TU that includes <locale>/<string> streams. Two pairs in a candidate
range mean two TUs, whatever adjacency or shared literals suggest (unk_441370 + unk_445e80: pairs at 0x445e50/0x445e70
and 0x44b900/0x44b920, so two TUs). A wrong merge shows up as a missing `_$E` function in match.py.

- `boundary_map.py [--all]`: finds every ctype<wchar_t>::id guard/atexit pair in orig/RallyTrophy.exe (157 in .text), cuts the
  marker addresses of src/ into TU segments (a segment ends with its pair), and lists (a) files spanning 2+ segments (split
  candidates), (b) segments holding 2+ files (weak merge candidates), and the merged files with several segments.

(iteration 172) Before merging files, check that no pair lies inside the combined range; iteration 172 split the earlier merges of unk_404ba0, config/language, unk_409690 and unk_40c280 at their pairs.

2026-12-14 (iteration 183): `#define private public` placed before `<string>` suppresses the ctype<wchar_t>::id
guard/atexit pair in our object. A source file using that hack therefore shows no pair even when the original TU had
one, so boundary_map.py sees it as pairless. Before reading a segment as "several pairless TUs", check its files for the
hack (and whether they use std::string). Example: unk_411170.cpp (LoadConfig) is part of the Stage body TU
(unk_40c790.cpp) by this argument; NOTES iteration 183.
