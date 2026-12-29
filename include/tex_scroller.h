/* TexScroller (0x4764c0-0x4766cf): scrolls the texture coordinates of a Stage
 * mesh (material animation kinds 1, 3 and 5 of the Stage loader). Map: analysis/range-4741a0.md
 * section 2.4. Include after rallytrophy.h, race.h and car_particles.h. */
#ifndef TEX_SCROLLER_H
#define TEX_SCROLLER_H

#include "mesh_chunk.h"

// Base of the Stage animators (ctor 0x4bb130, vtable 0x4e1fb4: slot 0 dtor 0x46fe90, slot 1 pure virtual).
#include "stage_animator.h"

class TexScroller : public StageAnimator {
public:
    TexScroller(MeshChunk* mesh, float scale1, float scale2, float speed1, float speed2); // 0x4764c0 (scalar deleting dtor 0x476590)
    ~TexScroller();                    // 0x4765b0
    virtual void Update();             // 0x4765d0

    float* base;                       // 0x08: the mesh's original v values
    MeshChunk* mesh;                 // 0x0c
    // 1 is the first and 2 the second texture coordinate set. Both scroll along v: v = scale1 * base - scroll1 + offset1.
    float speed1;                      // 0x10
    float speed2;                      // 0x14
    float offset1;                     // 0x18
    float offset2;                     // 0x1c
    float scroll1;                     // 0x20
    float scroll2;                     // 0x24
    float scale1;                      // 0x28
    float scale2;                      // 0x2c
};

#endif
