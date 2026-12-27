// StageBase (0x416df0..0x416e30); own segment 0x416de1..0x416e60 (ctype<wchar_t>::id initialiser pair 0x416e60).
#include <vector>
#include "rallytrophy.h"
#include "stage_base.h"
#include "stage_zone_lookup.h"

// FUNCTION: RALLYTROPHY 0x416df0
// Stores the argument in the first word of the base.
StageBase::StageBase(SceneNode* node)
{
    this->node = node;
}

// FUNCTION: RALLYTROPHY 0x416e10
// SYMBOL: ??_GStageBase@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x416e30
StageBase::~StageBase()
{
}
