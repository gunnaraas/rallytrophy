#ifndef CREDITS_H
#define CREDITS_H
// Formerly include/unk_425d80.h.
#include <vector>

// One parsed credits line (8 bytes, allocated with new in 0x4263f0).
struct CreditLine {
    unsigned char color; // 0: index into the color table at 0x508930
    unsigned char pad;
    char* text;          // 4: heap copy of the line text
};

// 2026-12-24 (iteration 348): RunCredits is Game::RunCredits (include/game.h). Previous form: commit 2a3bc3cb.

#endif
