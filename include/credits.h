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

void __fastcall RunCredits(class Game* game); // 0x425e50: the credits screen

#endif
