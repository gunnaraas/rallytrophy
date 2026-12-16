// Stage checkpoint / zone helpers 0x414750-0x414fb0.
// 2026-12-14 (iteration 173): split off unk_414750.cpp: StageDerived 0x4147f0..0x414830 (segment 0x4147e1..0x414860, pair 0x414860).
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "rallytrophy.h"
#include "unk_414750.h"

// FUNCTION: RALLYTROPHY 0x4147f0
// 2026-12-15 (iteration 240): takes the node (was `StageDerived::StageDerived(int a) : StageBase(a)`).
StageDerived::StageDerived(SceneNode* node) : StageBase(node)
{
}

// FUNCTION: RALLYTROPHY 0x414810
// SYMBOL: ??_GStageDerived@@UAEPAXI@Z
typedef void Generated_414810();

// FUNCTION: RALLYTROPHY 0x414830
StageDerived::~StageDerived()
{
}
