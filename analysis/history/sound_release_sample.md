# History: src/sound_release_sample.cpp

Attempt notes moved here verbatim when a function became exact.

## 0x499340 `Sample* T_56b0b0::ReleaseSample(Sample*)`

// Original keeps the sample in ebp for the first voice loop (offset spilled) and caches m_samples.m_head in
// ebp for Remove's head test; ours keeps neither in a register (385 vs 402 bytes, same logic).
// 2026-12-04 loop rung 3, ~40 compiles, no gain (best stays 385 bytes): local copy of sample for the first
// part (copy-propagated), forceinline helpers for the 2D loop/ref drop (same 385 or 378), loop forms (pointer,
// reference, int, while, reversed compare) x find forms (385-388), address-taken sample, head cached in a local
// with Remove expanded (383, tail closer but 368 differing). Original seems to hold a separate register copy of
// sample (ebp) only until the first voice loop and read the argument slot afterwards.
// 2026-12-05 (rung 10, ~70 compiles, no gain, kept 385): Play's loop form (begin() re-read per iteration) changes
// nothing (our loops already re-read _First). The original's `cmp edi,ebp` after the delete calls means a LOCAL
// head (`Node* head = m_samples.m_head;` feeding the find loop and the `node == head` unlink test); with that and the
// unlink written out the tail matches instruction for instruction (383 bytes), but sample still never reaches ebp:
// 64 loop-form x counter-type x local-copy variants and forceinline ClearSample(vector&, Sample*) helpers (369/376) fail.
// 2026-12-09 rung 2 (~90 compiles, no gain, insdiff --norm stays 58, 385 bytes): 49 loop-form pairs (idx/ref/ptr/!=/
// reversed/++i/declared-outside), plain/inline/forceinline ClearVoices helpers (160-175 lines, worse), DropRef inline
// for the first part, refs as local, data as local, `Sample* s = sample` result-variable forms; none put sample in ebp.
// 2026-12-09 iteration 118 (rung 3b, ~55 compiles): the single-exit form `Sample* result = sample; if (--result->refs <= 0)
// { ... result = 0; } return result;` (result holds the sample in ebp like the original's `mov eax,ebp` before the jg)
// moves 385 -> 404 bytes, 357 -> 199 differing, insdiff --norm 58 -> 21 (kept, natural). With additionally a local
// `head = m_samples.m_head`, a `for (node = head; ...)` find and Remove expanded in place (compare with the local head
// in ebp): 402 bytes (original size), 56 differing, 16 insdiff lines, only left: the dec temp (`mov edi,[ebp+14]; dec edi`,
// push edi at entry; ours edx) and its store before `mov eax,ebp`, and pop order from that. Not kept (expanded
// Remove is steering, function not exact). Tried for the edi temp, no change: int refs locals (--/-1/-=), i/j declared at
// function scope or shared with refs, result before the null test, `result && --result->refs`, loop-1 helper
// DropRef forceinline (378), Sample* const/ref/register copies, milesMemory branch order, local `data`.
// 2026-12-09 iteration 120 (rung 3b): EXACT (402 bytes) with `int refs = --sample->refs; Sample* result = sample;` before the
// test (the extra source reference moves the temp into edi) on top of the local head + expanded Remove. Why it matches: the
// original decrements through the argument into edi, then tests and stores the copy.

## 0x499340, 2027-01-02: nothing replaced

Six forms. A pointer `samples` is exact like the reference, in both builds; m_samples itself gives 150 differing bytes, a loop in place of Find 144.
