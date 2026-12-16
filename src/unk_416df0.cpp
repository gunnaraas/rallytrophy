// StageBase (0x416df0..0x416e30), split off unk_416240.cpp.
// 2026-12-14 (iteration 173): own segment 0x416de1..0x416e60 (pair 0x416e60).
#include <vector>
#include "rallytrophy.h"
#include "unk_414750.h"
#include "unk_416240.h"

// FUNCTION: RALLYTROPHY 0x416df0
// Stores the argument in the first word of the base.
// 2026-12-15 (iteration 240): the word is the node (was `StageBase::StageBase(int a) { pad[0] = a; }`).
StageBase::StageBase(SceneNode* node)
{
    this->node = node;
}

// FUNCTION: RALLYTROPHY 0x416e10
// SYMBOL: ??_GStageBase@@UAEPAXI@Z
typedef void Generated_416e10();

// FUNCTION: RALLYTROPHY 0x416e30
StageBase::~StageBase()
{
}
