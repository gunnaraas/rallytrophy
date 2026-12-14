# Translation-unit merge helpers (2026-12-14, TU audit)

Our src/ files were first split by address range; several original source files were split across several of ours.
Evidence that files are one TU: their functions interleave in the original's address order, and/or a mutable
.data/.bss object is referenced only from their combined range (see analysis/NOTES.md, iterations 160-167).

- `merge.py OUT FILE...` merges src files into one, top-level items ordered by function marker address.
- `renum.py SRC.cpp [--dry]` rebinds `// SYMBOL: _$E<n>` anchors to the compiler's new static-initialiser numbering
  (matched by exact bytes against build/obj/<name>.obj); merging changes the `_$E` counter.
- `interleave_scan.py` lists A..B..A runs of src files in address order (the interleave evidence).
- `verify.py NEW OLD...` compares the multiset of `//` lines: a merge must not lose comment or history lines.

After a merge: every exact function stays exact, no NONMATCHING one gets worse, reloccheck 0 definite in MATCH.
