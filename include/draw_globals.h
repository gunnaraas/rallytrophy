#ifndef DRAW_GLOBALS_H
#define DRAW_GLOBALS_H
// Formerly include/unk_4b7a40.h.
// DrawContext (0x194 bytes, vtable 0x4e29ec): per-frame scene draw lists. See analysis/range-4b7a40.md.
#include <string>
#include <vector>
#include <string.h>
#include <stddef.h>
#include "rallytrophy.h"
#include "scene_object.h"

// 2026-12-24 (iteration 340): the constructor assigns its name as std::string (the stand-in DrawNameString: commit 14e29c31).

// 2026-12-24 (iteration 341): DrawContext moved to include/draw_context.h; DrawArray was the Array of rallytrophy.h.
#include "draw_context.h"

// 2026-12-24 (iteration 341): DrawDevice was the RenderDevice (include/rallytrophy.h). Previous lines: commit 14e29c31.

// 2026-12-20 (iteration 283): the frustum at 0x57bc88 is a ViewFrustum (include/view_frustum.h), defined in src/unk_4b7a40.cpp with
// its compiler-generated initialiser; DrawFrustum was its view (Construct = the implicit constructor 0x4653f0). Old lines (6fad110):
#if 0
// The view-frustum helper (global 0x57bc88) and the transparent-pass queue (global 0x57bda0).
class DrawFrustum {
public:
    void Construct();                                   // 0x4653f0
    void Init(DrawDevice* device);                      // 0x4ba620
    int TestSphere(SceneBounds* bounds, SceneTransform* world); // 0x4ba830
    int TestBoundsA(SceneBounds* bounds);               // 0x4ba9d0
    int TestBoundsB(SceneBounds* bounds);               // 0x4bab80
    int TestSized(SceneBounds* bounds, SceneTransform* world, float size); // 0x4bad30
};
#endif
// 2026-12-24 (iteration 339): DrawQueue moved to include/draw_queue.h (ModelObject::Draw 0x4a7170 fills it and cannot include this file).
#include "draw_queue.h"
#if 0 // 2026-12-20 (iteration 283): file-scope in src/unk_4b7a40.cpp (s_cullFrustum). Old line (6fad110):
extern DrawFrustum DAT_0057bc88;
#endif
extern DrawQueue g_drawQueue;  // 0x57bda0
extern int g_drawStamp;  // 0x502470

// A float with an empty destructor (gives the constructor one unwind state).
// 2026-12-15 (iteration 219): retired by the corrected layout below (DrawWord / DrawParams); no user left.
#if 0
struct DrawScalar {
    ~DrawScalar() {}
    float value;
};
#endif

#endif
