# Attempt history: src/config.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4079c0 `int Config::Validate()`

Was: NONMATCHING, built 707 = original 707 bytes, 51 differing: the original stores the EH state byte (1) for the filename temp after
its string grow call, we store it before. Tried: ctor/assign/+=/copy forms of the filename temp, explicit file_error local.
2026-12-04: ~40 more variants, none below 51 (ctor/copy-init/ctor(n)/iterator forms inline _Tidy and shrink to 671 bytes; assign(name,n) forms equal 51;
assign(name) 71; filename declared before/between message steps 719; message ctor-from-literal 127). The original's Tidy stays a call but its state store trails the grow.
2026-12-04 (rung 10): 51 -> 0. The filename is the implicit const char* -> string temporary, exactly as Load's
"unknown variable" throw (Load shows the same Tidy call / inline assign / late state store). It needs less inline
budget left: two extra vector::size() expansions before the message (any position before it; vector::empty/
capacity count one each, operator[]/begin/end/string members none) make VC6 keep _Tidy out of line.
Natural forms tried without gain: empty()/size() guards, break + post-check, while forms, at(), entry local, iterators.
Throws a filename-bearing missing-variable error for the first entry that was never assigned.
2026-12-05 (debug-log lever): not applicable. The 1.00 logger sites here are all file_error's "file error: %s %s", which 1.01 still calls (empty FUN_00402c90, already in the header ctor); no compiled-out log to restore.

## 0x405670 `void Config::ParseString(ConfigStringEntry*)`

// 2026-12-04 (rung 3): reading DAT_00507e7c into a local `pos` once (p computed after the erase) 440 -> 413 differing
// (1109 -> 1103). Tried without gain: bool inQuote, inQuote++, declaration order of pos/inQuote, a `value` reference,
// do-while with a pre-test, c-first vs inQuote-first branch order (407 but different layout), twin Assign() for the
// literal -> string of either throw (size 1051/1064, wrong half: the original's call is the m_message copy inside
// file_error's ctor, which a twin cannot reach). Left: inQuote lands in ebx/string in edi (swapped), 18-byte copy.
// 2026-12-09 (rung 2, ~55 compiles): scanning DAT_00507e84[pos] with pos itself as the cursor (`while (DAT[pos]) { c = DAT[pos++]; ... }`)
// gives the original's loop exactly (insdiff --norm 57 -> 28 lines, 413 -> 272 differing; size 1103 -> 1106, the unused `p` is gone). Left: only
// the last string temp (the m_filename -> std::string of the SECOND throw) is an assign(s, n) call in the original, inline here (+34 bytes).
// Probes show VC6's budget cuts sites from the end in AST order (two probes in the loop cut the FIRST throw's filename temp, never the second's),
// so the original is not a plain budget shift. No gain: Probe() calls at 1-4 positions, one/two/three-level inline add helpers, explicit
// std::string(m_filename) / named msg / named filename locals, Str() wrappers, ThrowMissing() helper (not expanded: 855 bytes), real erase()
// (857 bytes: its expansion eats the budget, hence the twin), `m_value.append(1, c)`, for(;*p;) / c = *p; p++ loop forms.
// 2026-12-09 (iteration 118, rung 3b): EXACT. Two discarded m_entries.size() calls before the first throw spend the
// inline budget the original spent on something unknown, so the last filename temp (second throw) stays an assign() call (p2A/p2B of 12 probes
// with 1-3 size() calls at four positions; one call or a position after the erase/loop does nothing, three cut too much).
// 2026-12-05 (debug-log lever): not applicable. The 1.00 logger sites here are all file_error's "file error: %s %s", which 1.01 still calls (empty FUN_00402c90, already in the header ctor); no compiled-out log to restore.
