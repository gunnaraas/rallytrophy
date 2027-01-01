#ifndef SHARED_TRI_COLLECTOR_H
#define SHARED_TRI_COLLECTOR_H
// The triangle collector shared by the "tumbling body" prop (0x40a850), which collides with a list of cars.
#include <vector>
#include "race.h"
#include "scene_object.h"
#include "shared_tri_collector_query.h"

// The shared query object at 0x508298, defined in src/stage_sign.cpp. It must stay a static data member for the match.
// History: analysis/history/headers.md
struct SharedTriCollector { static TriCollector Shared; };
#endif
