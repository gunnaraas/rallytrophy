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

## FUN_004a2270 0x4a2270 (exact since 2026-12-23, iteration 334)

Moved unchanged from the comment above the function.

```
// Now 461/461 bytes, 1 differing (a jle target): see the 2026-12-09 iteration 118 line below. Older note:
// 452/461 bytes: the original keeps separate epilogues for "!found" (shared with an empty adapter list) and for
// "no adapter matched"; ours merges them into one. Also eax/ecx for the sound pointer and mov ebp,edx order.
// Tried: nested if(found), else-branch, guard (!found || count <= 0), guarded do/while, return found.
// 2026-12-06 (rung 10, Sonnet): 452/461, 330 -> 265 differing. `i` declared before the iterator (xor edi before mov ebp),
// DAT_0056b984 = j stored before `refresh` is read, and the device list read through a local `snd = DAT_0056b0b0`
// (gives eax for the size() `this`): only the cloned early-exit epilogue (10 bytes) is left. No lever found for it in ~35
// compiles: first/last return forms (FALSE, found, (int)found, found=false; return found), separate ok flag, int found,
// continue form, while form, duplicated trailing returns, extra guard exits, a compiled predecessor, and moving the
// function into winmain.cpp after 0x4a1fe0 all still merge the two return-0 epilogues.
// 2026-12-08 (rung 3, Sonnet, ~20 compiles): still 451/461; v100log has no logs. goto fail label, switch(found), ternary
// 2026-12-08 (merge review): moved into winmain.cpp between 0x4a1fe0 and 0x4a2440 (its original TU position): no change (451 bytes, 265 differing); reverted.
// found ? helper : 0, forceinline helpers for the device scan / mode scan, bool return type, extra count<=0 exit, j-based and
// count-based tail values: the early return-0 epilogue still merges with the adapter-miss one every time.
// 2026-12-09 (rung 2, Sonnet, ~75 compiles, insdiff --norm stays 9 +/- lines, 451/461, 265 differing): the original's early return-0
// epilogue is inline after `jne` and the adapter-count `jle` jumps back to it; the loop-miss epilogue is a fall-through clone (same layout as
// a miss path that returns different bytes: miss `return 1` or no return gives the original layout, so the miss and early return blocks are
// distinct in the original but both fold to xor eax,eax). Tried: goto fail with the label inside the early if, while/else/break-out loop forms,
// constant-folding spellings of 0 on the early and the miss return ((int)false, i-i, found&0, found, !found ...), dead stores before either
// return, forceinline Fail() helpers on either/both returns; all merge again (or change the miss return value: found^1, j<0 give 4 lines but wrong size).
// 2026-12-09 (iteration 118, rung 3b, ~50 compiles): 461/461, 265 -> 1 differing byte (insdiff 9 -> 1 line). The adapter loop as
// `for (;;) { if (j >= count) return 0; ... j++; }` (test at the top, third return site) keeps the early inline epilogue and the miss clone
// apart, giving the original size; only the rel8 of the count<=0 jle differs (original jumps back to the early epilogue, ours to the miss clone).
// Same 1 byte with break+return 0 after, do/while(true), goto, bool/braced returns, !(j<count); folding the count test into the early
// check, an explicit count<=0 exit, do/while or if-guarded do/while, `count <= j`, j declared first all give other sizes or diffs.
// 2026-12-09 (iteration 120, rung 3b, ~42 compiles): still 461/461, 1 differing byte (the count<=0 jle goes to the miss clone, original to the early epilogue).
// Tried on top of the iteration-118 shape: combined `!found || j >= count` inside the loop (451), `!found || count <= 0` early (455, or 494 with do/while),
// while/for-with-return-after (451), `int j` before or after the early check (j first moves xor ebp: 16 bytes), goto fail with one shared label at the end
// (K/Q: 461, same 1 byte; with the label also used by the loop test: 451), `return found`/`return false` spellings (same 1 byte or 468), result-variable
// break + `return found != 0` after the loop (same 1 byte), `{ return 0; }` braces, for(int j=0;;j++), count <= j (3 bytes). No fakematch kept.
// original: FUN_004a2270
// 2026-12-09 (merge check): `return (0);` (redundant parentheses, the iteration-95 lever) on the early return, the miss return or both: no change (451/265, 9 lines).
// 2026-12-13 (iteration 129, rung 3b, ~90 compiles): still 461/461, 1 differing byte (insdiff 1 line, --norm 0). The guard jle copies the loop-top
// test's target, so it can only reach the early epilogue if the loop exit and the !found return are one block, and every such form (goto fail at the
// early return or into the loop top, label before the loop, while(found && j<count), for(;found;), nested/else forms) moves that block after the loop
// with no clone (451). Also no change: compiled/catch/naked predecessor and placing it in winmain.cpp after 0x4a1fe0 on the current shape, explicit guard
// (count<=0 gets its own epilogue, 475; `!found || count<=0` 455), do/while with a non-branch first statement (first iteration peeled, 494), search loop
// with break then the match block after the loop (same 1 byte), forceinline adapter-scan helper (same 1 byte / 451), miss spellings j&0, j*0, !found,
// found (same 1 byte), j<0 (466), found-1 (469). Variant generator: scratch/gen.py.
// 2026-12-13 (iteration 142, rung 3b, ~80 compiles): still 461/461, 1 differing byte (insdiff --norm 0). The original guard jle jumps BACK to the early epilogue
// while the loop-bottom exit falls into a clone; new tries all 451 or unchanged: `if (found) for(;;)` / break+return 0, `!found ||` in the loop top, if/else around the scan,
// goto fail with the label inside a `!found` block (goto from the loop top, goto after a for-loop, return 0 after), and permute.py (12 rounds, no gain).
// 2026-12-16 (iteration 249, ~45 compiles): still 461/461, 1 byte. Corpus (matched functions): the original's layout (inline early epilogue E, the
// rotated loop guard jumping BACK into E, the loop bottom falling into a clone of E) is what VC6 emits for HashMap::Find 0x402e40 (src/unk_402c90.cpp:
// shared `hits--; return 0` tail after an outer loop, inner loop in an `if ... break`) and T_56b0b4::SetForceGain 0x497a90 (if/else, loop in the else arm,
// join after the then arm). Probe (changes behaviour, not kept): `if (!found) { DAT_0056b984 = 0; } else { for (j...) {... return found != 0;} } return 0;`
// gives exactly the original layout plus the 10-byte store (471: guard jle back into the join epilogue after the then code, bottom clone). So the original
// looks like an if/else whose then arm holds something that survives to block layout but emits no bytes. Then arms VC6 drops before layout (all 451):
// `{}`, `;`, `(void)0`, `found = false`, `i = 0`, `it = begin()`, `DAT_0056b988 = DAT_0056b988`; `return 0` there merges with the join (451). Result variable:
// `if (!found) result = 0; else { result = 0; for {match: result = found != 0; break;} } return result;` 468 (E inline from the then-arm `xor`, bottom
// clone, but the else zero is hoisted into eax so the guard goes to the final join); `int result = 0` before the if 460, at the top 451 (constant-propagated);
// loop-top `{ result = 0; break; }` = the current 1-byte layout; break then `if (j < count)` 459; goto into the then arm, goto past an after-loop
// `result = 0`, `for(;;){... break;}` / `while (found) {... break;}` wrappers, `return found && <forceinline helper>()`, `if (found) { found = false; for ... }
// return found != 0;` (441, one exit), objbase `*GetGuid() == DAT_0056b8c8.adapter` (same 1 byte plus `mov edi,0` after the call): no gain.
// 2026-12-17 (iteration 251, 2 compiles, no change): read HashMap::Find 0x402e40 and T_56b0b4::SetForceGain 0x497a90. Find's layout comes
// from an outer loop whose natural exit IS the shared tail E (fall-through), an `if (match) { inner loop; break; }` whose inner guard jumps back
// into E and whose inner bottom falls into a clone; here E is the fall-through of the `found` test, so the source needs a construct whose
// fall-through exit (not a then arm) is the return-0 block. `if (!found) return found;` and the miss as `return found = false;` (same 1 byte).
// 2026-12-22 (iteration 304, traced; ~22 variants, no gain): how c2 gets the two layouts. Ours: the two `return 0` blocks match for 7 bytes, below the 21 a merge of two
// jumps needs, so each stays and gets its own copy of the 8-byte epilogue; the guard goes to the second. Original: one return-0 block with three predecessors.
// c2 orders such a block after the loop; it comes back up only if the `!found` arm still holds an instruction when 0x1073663c runs (the arm's jump is then
// replaced by moving the block, and the loop's exit jump by a copy). In the original that instruction emits no bytes; an empty arm folds to one `je` (451 bytes).
// The one remover read after that point is 0x10736b27 (a register load whose value is already there). No natural source for such a load found.
// 2026-12-23 (iteration 332, traced; 27 single variants and one grid of 232 forms: early test x loop form x end of the match block; no gain): the jump cleanup 0x10735067 gives the
// original's layout in one more way: the miss block is a whole block (a jump or return stands right before it) that does not fall into the exit. Then 0x1073d211 merges it into the early
// return at any length, the guard jumps to the early return and the loop bottom gets the copy. In our forms it follows the loop's `jl` (1 byte), or is the last block
// before the exit, where 0x1073d701 merges the early return into it (451 bytes). The other way (iteration 304) needs an instruction without code in the `!found` arm: a constructor-only
// local, a dead local with a destructor and __assume leave none there; `while (found) { ...; found = false; }` is rotated and its exit still follows the loop.
```

## ShutdownSubsystems 0x4a3a00 (2026-12-28, tag kept)

Ten more plain forms of the plug-in loader's delete (in, outside and without the test, local before or inside it, store first, the
renderer's store outside its test): all hold the pointer in esi. 1.00 has none of this block.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4a1b40: "load icon", "munge", "ok", "init translator", "load settings", "load options", "config", "set default options", "game exit ok!\n"
- 0x4a3390: "Creating connection"
- 0x4a3a00: "input closed", "audio closed", "net closed"
- 0x4a3e40: "update dt: %i"
- 0x4a4440: "lang: %i"

WinMain 0x4a1b40: 1.00 inlines the setup dialog and the settings file. "init translator", "config", "set default options" and "load icon" stand in front of the call they
announce; the order is 1.00's. LoadSettingsFile 0x4a4440: "lang: %i" after the test of the magic number (1.00 0x49b093). PlayJoWooDLogo 0x4a3e40: the two GetCycles
calls are the measured drawing time of the log. ShutdownSubsystems 0x4a3a00 with its logs: `delete g_renderPluginLoader` still gives 3 bytes, the tag stays.

## Notes moved from the source (2027-01-01)

winmain.cpp file header

The WinMain module (0x4a19f0..0x4a49b0, ctype pair 0x4a4a80). The static initialisers at 0x4a1760..0x4a19b0 are in
winmain_preinit.cpp, the unit at 0x4a4ae0 in winmain_init.c.
The symbol count before the setup dialog SetupDlgProc has mattered for its bytes (NOTES-log.md "declared in rallytrophy.h"):
the globals stay `extern` in rallytrophy.h.

SelectSavedDevice 0x4a2270

Returns whether the saved device, adapter and display mode (including refresh
rate and anti-aliasing) are still available, selecting them if so.
Three scans one after the other, each with its own flag, as in SetupDlgProc below: the adapter scan stores
g_selectedAdapter, sets its flag and leaves the loop; the mode scan reads it back. The device scan is the dialog's
(`devices[i]`, no iterator).

SetupDlgProc 0x4a2440

Keep declaration order, but initialize found after binding devices: VC6
assigns stack slots by declaration and schedules stores by assignment.
Setup dialog: adapter, display mode, sound device and quality options.

ShutdownSubsystems 0x4a3a00

Shuts down the game's subsystems and frees loaded files.
The tested pointer stays in ecx as the destructor's `this`; operator delete gets a local copy taken inside the if.

ShutdownSubsystems 0x4a3a00 (loader)

fakematch: destroyed through the global and freed through a copy taken inside the if; a plain
`delete g_renderPluginLoader` keeps the pointer in esi and copies it to ecx (3 bytes off).

SetupDlgProc 0x4a2440 (2027-01-01)

After names left rallytrophy.h for language.h and string_convert.h the function was off by a symbol-count tie (exact with 2 to 13 names fewer). The
forward declarations of PlayBugbearLogo and ValidateProductKey were not needed, as both are defined before their first use. Without them it is exact.

After Vec3::operator/= came in, the same function needed fewer names again. The seven DirectPlay GUIDs that net_session.h declared for every file that
includes it moved to dplay8.h, beside the interfaces; only net_session.cpp and dxguid.cpp use them. With that it is exact.
