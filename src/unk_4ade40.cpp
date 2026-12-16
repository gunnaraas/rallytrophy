// CarModelCache (G9). Only the ctor is attempted exactly; the rest need VC6 std::list/vector EH instantiations.
// 2026-12-15 (iteration 239): the class is ModelCacheState (include/model_cache.h); the member constructors (List, the two vectors) are
// the inline ones, so the stores are the compiler's. The old view (include/unk_4ade40.h) and body follow, disabled.
#if 0
#include "unk_4ade40.h"

/* FUNCTION (retired 2026-12-15, iteration 239: now ModelCacheState::ModelCacheState below): RALLYTROPHY 0x4ade40 */
CarModelCache::CarModelCache()
{
    char u2, u; // original stores uninitialized bytes into the two flags
    listHead = 0;
    *(volatile char*)&b1c = u;
    listTail = 0;
    freeList = 0;
    freeCnt = 0;
    v20 = 0;
    v24 = 0;
    v28 = 0;
    b2c = u2;
    v30 = 0;
    usedCnt = 0;
    v34 = 0;
    v38 = 0;
    device = 0;
    f0 = 0;
}
#endif
#include "model_cache.h"

// FUNCTION: RALLYTROPHY 0x4ade40
ModelCacheState::ModelCacheState()
{
    device = 0;
    grouped = 0;
}
