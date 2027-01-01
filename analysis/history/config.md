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

## 0x408fd0 (exact 2026-12-22, iteration 304)

```
// Built 328 vs original 347 bytes: epilogues are not cloned any more. This instance matched only while Validate was a
// naked body (a function after a naked one clones epilogues, see analysis/NOTES.md); with Validate in C++ it does not.
// 2026-12-03 (cf, ~50 compiles, no gain): trivial/naked-asm function before the use site, use site moved to file top/end or
// between every function, explicit instantiation, address-of operator+ (g_plus) at three spots, optimize/inline pragmas
// (file-level and around the use): still 328; the late instance ignores pragmas and ordering. 0x409130/0x409260 clone fine.
// 2026-12-06 (rung 10, ~60 compiles): cause found, not fixed. VC6 clones these epilogues only when the function compiled
// IMMEDIATELY before it has a catch handler (std::string::_Copy's try/catch, or any try/catch function; a naked one too):
// minis `h calls s._Copy(); f returns c + s` give 347 bytes, with any other predecessor 328. 1.00 has 328 as well, so
// 1.01 changed the late order. The original's late block is ...append(str,pos,n) [_Copy etc., folded], op+ x3, then
// file_error ctor, compare, _G/~file_error, ConfigEntry ctor; ours (/YX) puts the non-template header inlines (logger,
// file_error ctor/_G/~, ~ConfigEntry, _G ConfigEntry) between _Copy and op+, and function templates always last
// (direct/non-inlined use, g_plus, top-of-file use, a try/catch template before op+ in source: all still last). With
// code before the includes (no PCH) op+1 follows _Copy and is EXACT, but every inline-dependent function breaks. Needs
// the original's emission order (non-template header inlines after the function templates), not a body change.
// 2026-12-08 (n3, ~12 compiles, NOT MERGED): exact only with an invented class. Header inlines are emitted in header declaration order (file_error ctor,
// ~ConfigEntry, ConfigEntry::_G...) before the function templates; a header-inline virtual function with try/catch
// declared after ConfigEntry (TH in statement_reader.h, referenced by MakeTH at the end of this file) becomes the predecessor of op+
// and the epilogues are cloned (347 bytes). A real original counterpart is unknown. Rejected at review: TH/MakeTH add code
// with no counterpart in the game; the lead is a REAL header inline with a catch declared after ConfigEntry.
// 2026-12-09 (rung 7, 0 compiles): types already right. The VC6 <string> template is `basic_string(_L) += _R` for operator+(const _E*, const basic_string&)
// (the overload used by `c + s`; (const string&, const char*) is 0x409130, which matches). calls.py shows the same call set as the original
// (_Grow x2, _Eos, _Xlen, assign(str,pos,n) out of line); the only delta is the 19-byte cloned epilogue (operator_delete at +0x13e vs +0x12b), so no type or overload change can help.
// 2026-12-13 (iteration 135, rung 3b, ~4 compiles): inline keyword on the use site, result via a local, address-of only (no call), explicit template instantiation: all still 328 / 48 differing bytes; cause stays the late emission order (predecessor without a catch handler).
// 2026-12-14 (iteration 157, rung 3b, ~28 compiles): EXACT. Late-block order follows definition position: a function template defined
// between <string> and rallytrophy.h (own header, address taken at file scope) is emitted right before op+ (after the
// header-inline group); one defined before <string>, after statement_reader.h, in the .cpp, or with a catch-less body
// lands elsewhere or does not help. A body with a real catch handler (operator new in try, catch(...) { delete; throw; })
// as predecessor gives the 347-byte clone. Natural fix still unknown (string::_Copy emitted last would do the same).
// 2026-12-14 merge review: NOT kept: config_guard.h adds a template instance with no counterpart in the game (same reason TH/MakeTH was rejected); the code stays NONMATCHING 328/347. Variant saved as scratchpad leads/config_opplus_guard/.
// 2026-12-14 (iteration 164, rung 3b, ~1 compile): re-read all 7 passes; the body is already the stock VC6 template (operator+ = basic_string(_L) += _R), so no library-style rewrite (Grow(len+n)/Eos) can change the 19-byte cloned epilogue; the gap is purely the emission order (predecessor needs a catch handler). No new natural lead; stopped early.
// 2026-12-14 (iteration 174, rung 3b, ~15 compiles): emission-order probes, all still 328/347 and 37 other functions exact: removing g_tidy and g_append (both unnecessary for the matches, only g_erase is needed) or UseStringMembers; ConfigEntry ctor moved to file top. The late block is insensitive to them: always [direct group ending _Copy][logger, file_error ctor/_G/~, ~ConfigEntry/_G][op+ x3]; the original has no ~ConfigEntry in 0x408a60..0x409670 (its predecessor of op+ is _Copy via append(str,pos,n)), so ~ConfigEntry/_GConfigEntry (vtable-driven, emitted from our ConfigEntry ctor) sit between _Copy and op+. Lead: make the ConfigEntry vtable functions come after op+ (or from another TU) without a new class.
// 2026-12-14 (iteration 174, +2 compiles): moving the ConfigEntry ctor 0x409670 into unk_409690.cpp (config.cpp then only references it) does not help: op+ stays 328, Config::Define breaks (768 vs 760, 455 bytes; the ctor is no longer inlined there) and 0x409670 goes DIFF in unk_409690.cpp. Reverted.
// 2026-12-22 (iteration 303, traced): not an inline-budget case (same expansions). The state left by the function before is c2's global 0x107ac388:
// 1 after a function whose locals are esp-relative, 0 after one with an ebp frame (a catch handler forces one). In a two-function test, setting only
// that global to 0 at the start of operator+ gives the 347-byte form. Moving file_error to its own header, to config.cpp or up to <string>, or an
// inline user of operator+ in the header, does not change the order (6 variants).
```

## Notes moved from the source (2027-01-01)

### file 0x4053e0

```text
Key/value configuration files (.ini style), e.g. data/language/language.ini.
Config TU, 0x4053e0..0x409590 and the ConfigEntry constructor COMDAT 0x409670 (after its pair 0x409640); language.cpp
(0x404c80..0x4053a0) is the TU before it. The reader state 0x507e7c/80 is only referenced from here (file-statics).
<string> ahead of rallytrophy.h (so ahead of <windows.h>): the std::string members whose bodies are compiled last then end
with string::_Copy (try / catch, ebp frame) right before operator+ 0x408fd0, which makes operator+ exact (see there).
<math.h> in front of the standard library: only with its inline functions there does the compiler emit this file's inline and template
functions in the original's order (analysis/linking.md, "What decides the order behind the last function").
```

### ReadWord 0x4054f0

```text
Keep `i` read from the global before the test (edi pushed before the jl); assigning i = pos first merges i and pos.
Copies the next word of the current statement into `word`; returns its length.
History: analysis/history/language.md
```

### Config::ParseString 0x405670

```text
Parses one quoted string: the text between the first two '"' characters of the statement. Throws file_error when a quote is missing.
Both throws expand file_error inline like the original (1109 vs 1069 bytes); the original runs out of inline
budget just before the second throw's filename string and calls assign() there.
History: analysis/history/config.md
```

### Config::Define 0x4076c0

```text
Replaces the key definitions with count entries of the requested storage types.
The inline SetType helper preserves the original constructor inlining budget.
```

### Config::Validate 0x4079c0

```text
Throws a filename-bearing missing-variable error for the first entry that was never assigned.
The filename is the implicit const char* -> string temporary. The dead `new` below keeps _Tidy out of line and gives the
original's state 11 and spends the same inline budget.
History: analysis/history/config.md
```

### Config::GetInt 0x407d50

```text
Direct vector indexing preserves VC6's original string-comparison inlining.
Returns an integer value; throws if no entry has both this name and type.
```

### operator+ 0x408fd0

```text
Exact only with <string> as the first include of this file. c2 copies the end of a function into a jump to it when the copied
instructions are at most 20 bytes (c2 0x1073663c); it measures them before it knows this function's own frame kind, with the flag the
previous function left (0x107ac388: esp-relative operands count one byte more). After string::_Copy (ebp frame) the epilogue still fits.
The include is not proven to be the original's.
History: analysis/history/config.md
operator+(const char*, const string&)
```

### file_error::file_error 0x409390

```text
Header-inline constructor, out-of-line copy. It matches only when two callees already have compiled bodies
in this object by the time it is compiled, because VC6 then treats them as non-throwing and drops the EH
state stores in front of the calls: the empty logger (an inline function in rallytrophy.h, emitted just
before this constructor) and std::string::_Tidy. The
inlined copies in ParseLoad are compiled earlier and keep the stores, as in the original. Needs /YX,
which moves this copy to the end of the object. Measurements: analysis/NOTES-log.md, "Emission order".
file_error::file_error(filename, message)
```
