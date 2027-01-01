# Attempt history: src/menu_manager.cpp (formerly src/unk_43c590.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x43cc50 `int MenuManager::Frame()`

Matched 2026-11-11. Three things: (1) the item scale is an empty-ctor object assigned (1, 1) in BOTH arms of
the selected test; VC6 merges the arms but the object then has four references, which puts its slot below the
GetScale copy (slots are ordered by reference count, see NOTES) and its stores between the c_str null test and
its jne. (2) the title colour goes through an inline setter taking a Color temporary (SetColorObj); a plain
store or a volatile read misplaces the colour load or hands ebp to -1. (3) `!= 0` in the second Contains loop.
original: FUN_0043cc50 (thiscall; MenuManager::Frame)

## Notes moved from the source (2027-01-01)

### MenuManager::Setup (0x43c770)

The label loop spends VC6's inline budget through SetX (an inline call), which leaves exactly the first four string
assigns' _Eos calls out of line; SetY or plain stores for both move the cut.

### MenuManager::Frame (0x43cc50)

Item scale is an empty-ctor object assigned (1, 1) in BOTH arms of the selected test (refcount slot rule, NOTES).
Title colour goes through the inline SetColorObj setter; keep `!= 0` in the second Contains loop.
