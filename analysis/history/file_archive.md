# Attempt history: src/file_archive.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4a4c90 `void Generated_4a4c90();`

Generated vector destructor thunk. Was 37 bytes (dead stack slot for the empty _Destroy) while the vector had
external linkage; a file-static vector gives the original's 32 bytes. 2026-12-04: matched by making it static.
SYMBOL: _$E35

## 0x4a5430 `int File::OpenArchiveEntry(const char* name, int mode, int probe)`

Body is instruction-for-instruction the same except register save placement: the original pushes ebx in
the prologue (one shared 4-pop epilogue); ours saves it after the early exits and pops it before the leaf dtor.
2026-12-04: ~30 variants, none better. Single exit (`if (mode & 1) {..}`) fixes the prologue/je but VC6 then clones the
slash<=0 epilogue and still defers push ebx (+13 bytes); leaf/index/slash hoisted to function scope, `>= 1` loop,
early `return` for slash<=0, `(mode & 1) == 0`: no change or worse. Early-return form kept (fewest differing insns).
2026-12-06 (rung 10, 1268 -> 1262 bytes, 928 -> 156 differing): single exit `if (mode & 1) {..}` plus `return result != 0;`.
The bare `return result` made VC6 clone the loop-exit epilogue (`mov eax,edx`, 15 bytes extra); a non-bare return
block (also `*(volatile int*)&result`, not kept) stops the clone and the shared epilogue returns. Remaining diff is only
push ebx (original pushes it in the prologue; ours sinks it to the slash>0 region and pops before the leaf dtor) and the
setne form of the return. Tried without effect: goto done, do{}while(0) (1254 bytes but 897 differing), for/cond/dowhile
slash loops, volatile result, address-taken result, array/struct result, else-arm stores, dead locals, ctor/assign leaf.
2026-12-06 merge review: NOT adopted. `return result != 0;` is a steer (the original returns result itself, mov eax,[result]; ours then emits setne); without it the single-exit form builds 1281 bytes, 926 differing, no gain. Lead: what keeps the 4-pop epilogue shared and ebx pushed at entry in the original.
2026-12-09 (rung 2, ~110 compiles incl. 6 permute rounds; insdiff --norm stays 19): matched sibling FUN_004a5920 sinks push ebx to the slash>0 block too, so the original's entry-level push ebx needs something live/shared outside that block; register keyword, hoisted index/leaf, length-used-later, bool result, two-return and goto forms, loop rewrites: none move it (best 10 lines only with the `!= 0` steer).
2026-12-09 (iteration 118, rung 3b, ~60 compiles + 15 permute rounds): the whole remaining gap is the ebx save. Single-exit + `!= 0` (156 differing, insdiff 10 lines) pushes ebx lazily at the slash>0 block (it is only an inline-assign length temp/index there); the original saves it at entry, i.e. ebx is a function-wide register. Deleting the leaf assign makes VC6 take ebx as the global zero and push it at entry (so the push moves with ebx's first role, not with scope). No effect on the push: function-scope index/cache/stream/i/c/length/total/bytes, local `compressed` (bool/char/int), parameter/this/path/mode copies, index compare forms, __forceinline FindCache/FindEntry helpers, do-while/goto/while single exits (do-while builds 1254 bytes but 22 insdiff lines), per-statement deletion sweep (42 statements: only the leaf assign flips it). Lead: find what makes ebx a global-allocated variable here without changing code (a named variable live across the whole function, not a temp).
2026-12-14 (iteration 144, rung 3b, ~40 compiles): EXACT. Single-exit `if (mode & 1)` plus `return result;` closing the probe branch. The extra exit inside the region where ebx is live makes VC6 save ebx once in the prologue (one shared 4-pop epilogue) instead of sinking the push to the slash>0 block; this also removes the epilogue clone and the `!= 0` setne steer. Behaviour unchanged (the probe branch is the end of its if/else chain).
