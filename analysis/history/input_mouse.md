# Attempt history: src/input_mouse.cpp

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    MouseState::cursor.x = position->x;
    MouseState::cursor.y = position->y;
```

## Notes moved from the source (2027-01-01)

### input_mouse.cpp, the unit

The mouse half of the input code: its range 0x4b6ac0..0x4b6d60 ends with the ctype<wchar_t>::id initialiser pair at 0x4b6d90; the keyboard code
(0x4b6dc0..0x4b7490, pair at 0x4b7460) is the next TU (input.cpp). The _$E stubs sit after this TU's pair, not between its functions.

### MouseInput::MouseInput, 0x4b6ac0

The ThrowInfo behind every throw here names .?AVruntime_error@std@@.

### MouseState::cursor, 0x57ba00

The cursor position: a static data member of the mouse input (hence the guarded destructor), at 0x57ba00.
The cursor is a Vec2 (the initialiser 0x4b6d40 is Vec2(0, 0)).
2026-12-19 (iteration 275): fakematch: in the original the cursor is MouseInput's own `static Vec2 cursor;` (the guarded
atexit destructor 0x4b6d70 is that of a static data member). It is declared on this TU-local holder instead of in
rallytrophy.h's MouseInput because VC6 advances its `_$E` / `_$S` counter once per static data member declaration (measured
with `static int` / `static float[2]` / `static Vec2` probes: winmain.cpp's _$E18.. become _$E19..), so the shared header
would renumber the static-initialiser symbols of every TU (487 `// SYMBOL: _$E` anchors in 98 files) and it flips the
LoadConfig 0x411600 / SaveGame::LoadSlot 0x44d6a0 reactors. MouseInput::GetPosition 0x4243c0 returns the same 0x57ba00.
The holder is in include/mouse_cursor.h and is the only storage.
