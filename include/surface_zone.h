/* The pace-note record of a stage (data/stage<N>.npf, 0x2c bytes): the speech ids of one place on the road.
 * 2026-12-24 (iteration 336): one declaration for NpfRec (include/stage.h), U40B480 (include/unk_40a7b0.h), S10Zone
 * (include/unk_416240.h) and SurfaceZone (include/unk_4666a0.h). Previous lines: commit f36ec135. Include after scene_object.h or vec3.h. */
#ifndef SURFACE_ZONE_H
#define SURFACE_ZONE_H
#include "vec3.h"

// 2026-12-24 (iteration 342): was SurfaceZone; the record has nothing to do with surfaces.
struct PaceNote {
    signed char sound[4];              // 0x00: speech ids, -1 = none
    int done[4];                       // 0x04: the id has been queued (0 = still to flush)
    Vec3 position;                     // 0x14
    Vec3 direction;                    // 0x20
    PaceNote() {}
    ~PaceNote();                    // 0x40b480
};
#ifdef RT_LAYOUT_CHECKS
typedef char PaceNote_size_check[sizeof(PaceNote) == 0x2c ? 1 : -1];
#endif
#endif
