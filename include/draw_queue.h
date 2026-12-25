// The draw queue of the frame's mesh chunks (moved from include/draw_globals.h, 2026-12-24, iteration 339).
#ifndef DRAW_QUEUE_H
#define DRAW_QUEUE_H
#include <vector>
class RenderDevice;
struct MeshChunk;
// The transparent-pass queue (global 0x57bda0).
// 2026-12-14 (iteration 175): the one definition (was DrawQueueX in unk_4bc680.h, defined as the 0x57bda0 global in
// view_static_init.cpp; here only Flush/Begin were visible). The vectors a/b/c are the opaque, transparent and overlay lists.
// 2026-12-24 (iteration 339): their elements are the MeshChunks (were void*; ModelObject::Draw pushes them without a copy).
class DrawQueue {
public:
    DrawQueue();                                        // 0x4bc970
    // 2026-12-24 (iteration 344): written out: it stands behind the ctype guard of src/unk_4b7a40.cpp, where VC6 puts explicit inline members.
    ~DrawQueue() {}                                     // 0x4b85c0
    void Flush(RenderDevice* device, int flag);           // 0x4bcb50
    void FlushDrawLast(RenderDevice* device);             // 0x4bce80
    void Clear() { opaque.resize(0); transparent.resize(0); drawLast.resize(0); }  // inlined in DrawContext::DrawViews
    void Add(MeshChunk* const& chunk);                 // inline in src/model_triangle_cache.cpp (its one user)
    int one;                                            // 0x0
    int unk4[2];
    int count;                                          // 0xc
    int noBlending;                                     // 0x10
    char body[0x6014 - 0x14];
    std::vector<MeshChunk*> opaque;                          // 0x6014
    std::vector<MeshChunk*> transparent;                     // 0x6024
    std::vector<MeshChunk*> drawLast;                        // 0x6034
};
#endif
