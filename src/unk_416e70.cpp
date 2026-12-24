// Stage save block / mode setters (0x416e70..0x416ef0), split off unk_416240.cpp.
// 2026-12-14 (iteration 173): segment 0x416e61..0x4182d0 (same TU as unk_416f30.cpp, pair 0x4182d0 area); kept apart.
#include "stage.h"
#include <vector>
#include "rallytrophy.h"
#include "unk_414750.h"
#include "unk_416240.h"

// FUNCTION: RALLYTROPHY 0x416e70
// Writes the save block: version 0x204, the word at +0x13f0 and the 0x200 bytes at +0x13f8.
// 2026-12-15 (iteration 221): was S10Stage::Save; the object is the Stage (saveHead / saveBlock are Stage members now).
void Stage::Save(File* f)
{
    int version = 0x204;
    f->Write(&version, 4);
    f->Write(&animalLogCount, 4);
    f->Write(animalLog, 0x200);
}

// FUNCTION: RALLYTROPHY 0x416ec0
// Loads the save block (word + 0x80 words) written by S10Stage::Save.
void Stage::LoadSaveBlock(void* data)
{
    // 2026-12-15 (iteration 221): typed members (saveHead / saveBlock); old lines:
    //     int* s = (int*)data;
    //     int* b = (int*)this;
    //     b[0x13f0 / 4] = s[0];
    //     for (int i = 0; i < 0x80; i++) b[0x13f8 / 4 + i] = s[1 + i];
    int* s = (int*)data;
    animalLogCount = s[0];
    for (int i = 0; i < 0x80; i++) animalLog[i] = s[1 + i];
}

// FUNCTION: RALLYTROPHY 0x416ef0
// Sets the stage mode (+0x13ec); mode 1 also clears +0x13f0, modes 1 and 2 clear +0x13f4.
void Stage::SetReplayMode(int mode)
{
    // 2026-12-15 (iteration 221): typed members (replayMode / saveHead / saveHead2); old lines:
    //     int* b = (int*)this;
    //     b[0x13f4 / 4] = 0; b[0x13f0 / 4] = 0; (mode 1) / b[0x13f4 / 4] = 0; (mode 2) / b[0x13ec / 4] = mode;
    switch (mode) {
    case 1:
        animalLogCursor = 0;
        animalLogCount = 0;
        break;
    case 2:
        animalLogCursor = 0;
        break;
    }
    replayMode = mode;
}
