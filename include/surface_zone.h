/* The pace-note record of a stage (data/stage<N>.npf, 0x2c bytes): the speech ids of one place on the road.
 * Include after scene_object.h or vec3.h. */
#ifndef SURFACE_ZONE_H
#define SURFACE_ZONE_H
#include "vec3.h"

struct PaceNote {
    signed char sound[4];              // 0x00: speech ids, -1 = none
    int done[4];                       // 0x04: 0 when the id is queued, 1 when its sample starts; then Car::UpdateSurfaceSound shows the picture and clears it
    Vec3 position;                     // 0x14
    Vec3 direction;                    // 0x20
    PaceNote() {}
    ~PaceNote();                    // 0x40b480
};
#ifdef RT_LAYOUT_CHECKS
typedef char PaceNote_size_check[sizeof(PaceNote) == 0x2c ? 1 : -1];
#endif
#endif
