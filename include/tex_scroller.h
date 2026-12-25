/* TexScroller (0x4764c0-0x4766cf): scrolls the texture coordinates of a Stage
 * mesh (material animation kinds 1, 3 and 5 of the Stage loader), and the
 * dynamic mesh class it shares with WindowRain. Map: analysis/range-4741a0.md
 * section 2.4. Include after rallytrophy.h, race.h and car_particles.h. */
// Formerly include/unk_476490.h.
#ifndef TEX_SCROLLER_H
#define TEX_SCROLLER_H

// DynamicMesh (ctor 0x4baf40, dtor 0x4baf90): include/dynamic_mesh.h (2026-12-14, iteration 175).
#include "mesh_chunk.h"

// Base of the Stage animators (ctor 0x4bb130, vtable 0x4e1fb4: slot 0 dtor 0x46fe90, slot 1 pure virtual).
// 2026-12-14 (iteration 189): the definition moved to stage_animator.h (one class; ShadowInterface and StageAnimatorBase were its other names).
#include "stage_animator.h"

// 2026-12-24 (iteration 341): StageClock was the RenderDevice (frame at +0x24). Previous lines: commit 14e29c31.

class TexScroller : public StageAnimator {
public:
    TexScroller(MeshChunk* mesh, float scaleU, float scaleV, float speedU, float speedV); // 0x4764c0 (scalar deleting dtor 0x476590)
    ~TexScroller();                    // 0x4765b0
    virtual void Update();             // 0x4765d0

    float* base;                       // 0x08: the mesh's original v values
    MeshChunk* mesh;                 // 0x0c
    float speedU;                      // 0x10
    float speedV;                      // 0x14
    float offsetU;                     // 0x18
    float offsetV;                     // 0x1c
    float scrollU;                     // 0x20
    float scrollV;                     // 0x24
    float scaleU;                      // 0x28
    float scaleV;                      // 0x2c
};

#endif
