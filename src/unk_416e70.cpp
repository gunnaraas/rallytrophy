// Stage save block / mode setters (0x416e70..0x416ef0), split off unk_416240.cpp.
// 2026-12-14 (iteration 173): segment 0x416e61..0x4182d0 (same TU as unk_416f30.cpp, pair 0x4182d0 area); kept apart.
#include <vector>
#include "rallytrophy.h"
#include "unk_414750.h"
#include "unk_416240.h"

// FUNCTION: RALLYTROPHY 0x416e70
// Writes the save block: version 0x204, the word at +0x13f0 and the 0x200 bytes at +0x13f8.
void S10Stage::Save(File* f)
{
    int version = 0x204;
    f->Write(&version, 4);
    f->Write(&saveHead, 4);
    f->Write(saveBlock, 0x200);
}

// FUNCTION: RALLYTROPHY 0x416ec0
// Loads the save block (word + 0x80 words) written by S10Stage::Save.
void Stage::LoadSaveBlock(void* data)
{
    int* s = (int*)data;
    int* b = (int*)this;
    b[0x13f0 / 4] = s[0];
    for (int i = 0; i < 0x80; i++) b[0x13f8 / 4 + i] = s[1 + i];
}

// FUNCTION: RALLYTROPHY 0x416ef0
// Sets the stage mode (+0x13ec); mode 1 also clears +0x13f0, modes 1 and 2 clear +0x13f4.
void Stage::SetReplayMode(int mode)
{
    int* b = (int*)this;
    switch (mode) {
    case 1:
        b[0x13f4 / 4] = 0;
        b[0x13f0 / 4] = 0;
        break;
    case 2:
        b[0x13f4 / 4] = 0;
        break;
    }
    b[0x13ec / 4] = mode;
}
