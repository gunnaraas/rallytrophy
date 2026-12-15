# Attempt history: src/winmain.cpp

Moved verbatim from the source comments of functions that are now exact.

## 0x4a7d30 `unsigned short __stdcall FUN_004a7d30(void)`

```
// NONMATCHING: RALLYTROPHY 0x4a7d30
// 83/87 bytes: the original keeps the control word in an 8-byte frame (dword load, 16-bit ops reloaded from memory);
// ours folds them into registers. fstcw/fldcw are the only inline asm (no C equivalent, as in model_triangle_cache.cpp).
// 2026-12-04 (loop rung 3): ~27 compiles all 83/87 (55 differ): control as ushort/uint/union/array/struct, forced via fstcw/pointer/
// volatile/goto/reordered tests, short return type (needs header change, symbol mismatch). Pointer escapes only grew it to 89.
// 2026-12-04 follow-up: tried return type unsigned short (header + SYMBOL ?FUN_004a7d30@@YGGXZ; callers still exact) plus ~17 more variants
// (saved as ushort/int/uint, early flag read, byte low-test, reordered if): saved stays in eax with a dword store of forced; the original keeps
// saved in ecx and does the word ops from memory. No gain, reverted to unsigned int.
// 2026-12-05 (rung 10): the original computes forced in ONE inline-asm block: `__asm { mov ax, control; and ax, 0xfcff;
// or ax, 0x3f; and ax, 0xf3ff; mov forced, ax; fldcw forced }` with C tests on `control` itself (no saved copy) and an
// unsigned short return (header + SYMBOL ?FUN_004a7d30@@YGGXZ) is byte-exact (87). Not applied: a multi-instruction asm
// block breaks the AGENTS.md rule; C forms of forced (compound/one expression/pointer re-read/inline fldcw helper) stay 78-83.
// 2026-12-08 (n4): 3 more compiles (uint saved via fstcw WORD PTR, one-expression forced, ushort+uint copy) all 83/87, 55 differ; unchanged.
// 2026-12-08 (u4): 2 more compiles (saved=control with control reads in stores/return: 86/87, 65 differ; no saved copy: 83/87, 55); no gain, only the asm block is exact.
// 2026-12-13 (iteration 140, rung 3b, ~11 compiles): forced as uint, volatile control/forced/saved-pointer (84-108 bytes), uchar low-byte test,
// flag read into a local, store-order swap (53 differ, not kept), asm block for forced (92 bytes, 7 insdiff lines: only asm closes it); all 83/87 or worse, 31 insdiff lines; unchanged.
// 2026-12-14 (iteration 156, rung 3b, 1 compile): one asm block for forced + unsigned short return (header FUN_004a7d30 now returns unsigned short, SYMBOL ?FUN_004a7d30@@YGGXZ) is byte-exact (87).
// 2026-12-14 merge review: adopted under the asm-kept rule (user decision 2026-12-14: the original's own hand-written asm stays asm). Header return type unsigned short approved: the original returns the 16-bit word (mov ax,cx); both callers ignore the result and stay exact.
```
