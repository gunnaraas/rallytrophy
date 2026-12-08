# Attempt history: src/sound.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x499a10 `void T_56b0b0::Update3D(SoundSource* source)`

The original clears the three flag groups with separate load/and/store steps; VC6 merges them into one
mask unless the flags are written through a volatile reference (2026-12-03: exact that way).
original: FUN_00499a10
Pushes changed parameters of a playing 3D source to its voice.
