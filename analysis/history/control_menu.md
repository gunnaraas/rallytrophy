# Attempt history: src/control_menu.cpp (formerly src/unk_4243b0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x424960 `int MenuScreen8DC::Frame()`

2026-12-04 rung 0: fixed 3 relocation targets (K * DAT_0056aea8/c scale used extern DAT_004e15xx constants, so the constant loads first)
Matched 2026-11-11: title colour through the inline SetColorObj(Color(...)) setter; where the item loop has a
(1, 1) scale object it is assigned in both arms of the selected test (reference-count slot rule, see NOTES).
original: FUN_00424960 (fastcall, SEH).

## 0x425220 `void MenuScreen8DC::LoadLayout()`

Matched 2026-11-15 with the C_Vec twin for sites 1-4 plus one Bal(1) before the last site (see study/FINDINGS.md).
original: FUN_00425220 (SEH). Loads the 14 hit-test rectangles from data/menu/controlmenu.ini.
Tried 2026-10-31: three UIRect* locals (site 1 / 2-13 / 14) give the original's rect slots and frame size; one discarded Bal(1) before site 14 makes exactly the last two push_backs inline insert (401->77 insns differ; Bal at other sites, 2+ calls, 5 locals, per-site block scopes were worse); still differs: push_back temp slots (original [esp+0x18]/[esp+0x1c] at sites 8/9, ours 0x1c at site 2 and 0x18 at site 14) and the first inlined insert calls size() out of line for max(size(),1).
Tried 2026-11-01 re-pass: per-site rect slots fixed (one shared local for all sites except two own locals at sites 7/8 = ForceFeedbackStateArrow1/2; 77->68 insns differ, slots all match); 30+ variants of Bal(1) position/count and Bal inside the macro (between new and push_back) all worse; still differs: the first inlined insert (site 13) calls size() out of line for max(size(),1) where the original inlines it, plus a swapped add ecx,eax at site 14 that follows from it.
Tried 2026-11-01 night: site 13 as a hand-written VC6 vector insert (forceinline, LLVec view: SizeCall() + inline max, out-of-line Ucopy/Ufill/Destroy, SizeCall in last=) fixes site 13's size()/max shape exactly (the original's out-of-line call is the FIRST size() term), but the freed inline budget then inlines site 14's middle-arm Ufill (68->65 insns, built 2857->2861 bytes, away from 2852); 2+ Bal before site 14 overshoots (96), and a hand-written site 14 (inline Ucopy loops via a by-value helper, Ufill/deallocate variants) gives 85-86 with s kept in ebp where the original spills it to [esp+0x20] and an 8-byte shift of every C_Point temp slot; blocker is the per-function inline budget being all-or-nothing around site 14.
Tried 2026-11-15 round 17 (no gain, 68 insns kept): insert(end,1,x)/insert(end,x) spelled at site 13/14 (78-380), other rect locals at sites 13/14 (71-75), Bal dropped/moved to site 12-14 or doubled (84-258); Bal argument forms are dead-code eliminated so only the call count matters.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x424590: "Loading Controlmenu resources"

## Notes moved from the source (2027-01-01)

### ControlMenu::Frame (0x424960)

Title colour through the inline SetColorObj(Color(...)) setter; the (1, 1) scale object is assigned in both arms of
the selected test. Scale constants are named statics so the constant loads first (reloc order).

### ControlMenu::Frame (0x424960), the locals col and sc

col before sc: the original's unwind map has the 4-byte object in the lower slot (state 16), then the 8-byte one.
