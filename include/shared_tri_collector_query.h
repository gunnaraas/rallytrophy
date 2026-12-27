// Query object shared by the prop collision code (ctor 0x40b0f0, defined in src/unk_40a7b0.cpp).
// Formerly include/unk_40a850_query.h.
#ifndef SHARED_TRI_COLLECTOR_QUERY_H
#define SHARED_TRI_COLLECTOR_QUERY_H
#include <vector>
#include "race.h"

// 2026-12-19 (iteration 274): retired: the shared query U40A850Pool::Shared is the real TriCollector (include/unk_418570.h; 0x40b0f0 is its
// inline constructor emitted out of line for the dynamic initialiser, the atexit destructor jumps to the shared ~vector 0x401bb0 as
// QueryPtrVec's did; $E19 / 0x40b0f0 and Step's query stores identical).
#endif
