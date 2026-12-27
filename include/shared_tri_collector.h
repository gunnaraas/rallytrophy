#ifndef SHARED_TRI_COLLECTOR_H
#define SHARED_TRI_COLLECTOR_H
// Types for 0x40a850 (a "tumbling body" prop that collides with a list of cars). Layouts from pseudocode.
#include <vector>
#include "race.h"
#include "scene_object.h"
#include "shared_tri_collector_query.h"

// The shared query object at 0x508298: a static data member (guarded destructor), defined in src/stage_sign.cpp. The original's
// $E19 0x40a640 calls its constructor out of line (0x40b0f0: the vector's three zero words, limit = 0x11, i.e. TriCollector's
// inline constructor, which VC6 does not expand in a dynamic initialiser) and the atexit destructor 0x40a660 jumps to the shared
// out-of-line ~vector 0x401bb0.
struct SharedTriCollector { static TriCollector Shared; };
#endif
