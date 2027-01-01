# Attempt history: src/winmain_preinit.cpp

## Notes moved from the source (2027-01-01)

### the definitions of the globals

The definitions without initialiser are in the original's order: with a precompiled header the compiler
lays them out from the last to the first.

### g_screenScale, 0x56aea8

The screen scale is one Vec2: in .bss it lies between the pool and the overlay, whose initialisers stand on both sides of
this one.

### the globals of the game

The game's globals. That they belong to this unit: the last item, g_performanceFrequency, is used only here, and the texts of the pointers
at 0x5014f0 (below) follow it; in .bss the block 0x56ae78..0x56b0f7 begins and ends with variables only this unit uses.
