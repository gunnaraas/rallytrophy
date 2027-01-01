// The draw queue of the frame's mesh chunks.
#ifndef DRAW_QUEUE_H
#define DRAW_QUEUE_H
#include <vector>
class RenderDevice;
struct MeshChunk;
// The queue g_drawQueue (0x57bda0). opaque is sorted by DrawCompare before it is drawn; drawLast is drawn by
// FlushDrawLast.
class DrawQueue {
public:
    DrawQueue();                                        // 0x4bc970
    // Must stay written out for the match.
    ~DrawQueue() {}                                     // 0x4b85c0
    void Flush(RenderDevice* device, int flag);           // 0x4bcb50
    void FlushDrawLast(RenderDevice* device);             // 0x4bce80
    void Clear() { opaque.resize(0); transparent.resize(0); drawLast.resize(0); }  // inlined in DrawContext::DrawViews
    void Add(MeshChunk* const& chunk);                 // inline in src/model_triangle_cache.cpp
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
