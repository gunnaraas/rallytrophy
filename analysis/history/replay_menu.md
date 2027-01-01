# Attempt history: src/replay_menu.cpp (formerly src/unk_44b930.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x44ba30 `void ReplayMenu::Setup(MenuGame* game)`

2026-12-04 rung 0: fixed relocation targets (2 sites: const * scale order)
original: FUN_0044ba30 (slot 1). y is declared after m_state = 1 and reused for label 1, which swaps the
shared y temporary and the inline-assign pointer stack slots into the original order.

## 0x44c580 `void ReplayMenu::DrawField(int k)`

Was: NONMATCHING (13 bytes: rally index in esi instead of edx, Game load hoisted above the multiply).
2026-12-03: 5 more spellings of the v -= table[rally] subtract (offset-first, (rally*63)*24, int* index, byte* deref, split locals): all 13 bytes.
2026-11-16 round 11: inline helpers for rally (taking rec), the Game table read after the multiply, and later rec uses in the subtract statement were all folded or forced a reload; still 4 insns.
Identical size and instruction mix; only the register for the rally index in the "v -= table[rally]" step differs
(original edx with the Game load after the multiply, mine esi with the Game load hoisted; 13 bytes).
Named offsets, factored multiplication, an inline rally accessor, and a volatile Game* all emit worse or unchanged code.
Tried 2026-10-30 night: rally in a local, offset local, reordered sum, int* base, records[k].rally, permute.py -r 20; all stay at 4 insns (esi reused for rally, Game load hoisted above the multiply; original keeps rec in esi and uses edx).
Tried 2026-10-31 re-pass: local Game* before the sum, subtract-assign vs v=v-x, pre-multiplied offset, volatile rally/flag/value reads at earlier sites, permute.py -r 40; all 4 insns (volatile on rally or Game* breaks the function to 51 insns); esi still reused for rally.
2026-11-15 tie-break study: 29 more variants (rally/Game locals, g early, offset forms, ternary, split value read); all 13 bytes. Cause is scheduling: the Game load is hoisted above the multiply so edx is busy and rally takes the free esi; no source lever found.
2026-11-16: 18 more (operand order of the sum, int-cast base, 1512-byte struct-array index, off/g/x2 locals, 63*24 split) and reorder.py over the whole body (best = baseline): all 4 insns / 13 bytes.
2026-11-16 pass 2 (workspace F5): 20 more (self->m_game, 63*24 split, offset-first, p[378] base, int-cast, rally assigned inside the 0xb4 call, rec alias, top-declared rec, g local, ternary/split value, int flag, temp t, re-read flagE); all 13 bytes / 4 insns or far worse.
2026-11-16 pass 3 (F8, register-weight angle): ~48 more (rally local early/late/split in two, unsigned/long/const/ptr types, flag as rec->flagE, 10 operand/offset orders, records[k] re-reads, moving the v block earlier); all 4 insns / 13 bytes or far worse. rec is not in esi after the sub in the original either (reloaded later); the split is only rally dest = edx (orig) vs esi (dying rec reg, ours) because our Game load is scheduled before the multiply.
2026-11-18: F5/F8/F9 pass (rally cached at 4 positions, int* alias, records[k] re-reads of flagE/value/flagD/when/rally, rec2 alias, late game local, operand order): still 13 bytes. Later rec uses are all stack reloads (rec spilled to [esp+0x1c]; esi=rec only reloaded at 0x44c5a?..sub), so no later register use of rec exists to keep esi live; records[k] re-reads grow the size 20+ bytes.
2026-11-18: real std::string members on a derived local (FA3_Std, Grow/Eos via alternatename): AssignB/AppendA/AppendD/AppendC/AssignC -> real assign/append individually keep 2554B/13 bytes at N=0..8 trailing Bal(1) (no effect); AssignA -> real grows to 2594B; all converted 2561B; rally AssignB real at N>=6 shrinks to 2513B (worse). No gain, reverted.
2026-12-04 rung 7: the +0x1390bc read became typed MenuGame::rankText (header include/unk_450ee0.h); the typed stages[] table in MenuGame made LoadSlot (unk_44d260) DIFF, so +0x3680 stays raw; ~30 more variants (stages index forms, g/rally locals, flag types, rec decl order, unsigned rally): still 13 bytes, same hunk.
2026-12-04 rung 10: ~110 variants, still 13 bytes. Two findings. (1) The two rec->rally reads (0xb4 text id, table index) must stay CSE partners: reading the second through a copy (r2 = rec) or rec = &records[k] moves the FIRST read from ebx to edx and rotates every later scratch register (2553B, 51 insns). (2) The hunk is exact as soon as rec is read once more after the subtract (diagnostic itoa(v, buf, rec->rally): the hunk matches and only the extra load/push remain), so the original keeps rec live past the if. No code-free use found: dead reads, comma reads, unused inline-helper arguments, value re-reads in either arm, whole-computation inline helpers (pointer, reference, with/without itoa), reference/const rec, rec defined after the empty check (2577B), 2D/8-byte table views and explicit shl-sub on both partner states all fold back to 13 bytes or grow.
2026-12-05 rung 10: EXACT. The flagE label was appended in each arm (`if (flag) AppendA(FUN(0x2a)); else AppendA(FUN(0x1b));`,
tail-merged by VC6 to the same push/jmp/call) instead of `s = flag ? .. : ..; AppendA(s)`: the duplicate arm shifts
register ranking so rally takes edx. 908 as static const FA3_RIGHT (const loaded first; reloccheck clean).
original: FUN_0044c580

## 0x44cfb0 `void ReplayMenu::Slot3(int skipPresent)`

2026-12-04 rung 0: fixed relocation targets (2 sites: const * scale order (FA1_LEFT/FA1_TITLEY))
Matches (2026-11-15): two Print calls (if/else on the record name, not a ternary argument), y loaded before x,
`int sel = (i == m_selected)` computed before `Color col` is constructed.
original: FUN_0044cfb0 (vtable slot 3, Draw)

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

include/replay_menu.h, MenuScreen::HitTest (in `#if 0` since):

```
// fakematch: 2026-12-15 (iteration 227): phantom (MenuScreen::HitTest 0x438f90) kept (to be replaced by a real residue): removing it flips FUN_004a2440 (declaration-count effect, winmain.cpp includes this header); SlotMenu\'s is gone.
```

## Notes moved from the source (2027-01-01)

### ReplayMenu::DrawReplayDetails, 0x44c580

The two rec->GetRally() reads must stay CSE partners; append the arcade label in each arm (not `s = flag ? .. : ..`) so
rally takes edx. 908 is the static const kRecordRight (const loaded first).

### ReplayMenu::Draw, 0x44cfb0

Two Print calls (if/else on the record name, not a ternary argument), y loaded before x. `int sel = (i ==
m_selected)` is computed before `Color col` is constructed; constants scaled const * scale.
History: analysis/history/replay_menu.md
