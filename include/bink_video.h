// Types for src/bink_video.cpp.
#ifndef BINK_VIDEO_H
#define BINK_VIDEO_H
#include <string>
#include <windows.h>

// The head of a Bink video handle (binkw32): size and playback position.
struct BinkHandle {
    int width;       // 0x00
    int height;      // 0x04
    int frames;      // 0x08
    int frameNum;    // 0x0c
};

// What BinkGetSummary fills in (0x7c bytes). Only the size of the video is used; three counters go to the log.
struct BinkSummary {
    int width;       // 0x00
    int height;      // 0x04
    int unk08[29];   // 0x08: counters and timings; [10] sound skips, [25] total I/O memory, [26] highest I/O memory used
};

class RenderDevice;
class Texture;
class Sprite;

// Bink video player (0xac bytes).
class BinkVideo {
public:
    BinkVideo(const char* name, RenderDevice* device, int flags); // 0x4097a0
    ~BinkVideo();                                                 // 0x40a060
    void Render(RenderDevice* device);                            // 0x40a0f0
    int Update();                                                 // 0x40a4a0: -1 done, 1 new frame
    void EmptyStub();                                             // 0x48e660 (empty, folded): called after creation and per frame
    void FillVideoTextures();                                     // 0x40a560: copies the decoded 512x384 frame into the four textures

private:
    int format;               // 0x00: texture/surface format picked by PickFormat
    int width;                // 0x04: video width (0x140 or 0x200)
    int height;               // 0x08
    int slotCount;            // 0x0c: number of live slots
    Sprite* slots[4];         // 0x10
    BinkSummary summary;      // 0x20
    BinkHandle* bink;         // 0x9c
    Texture* surface;         // 0xa0: system-memory surface the frame is decoded into
    int copyFlags;            // 0xa4: BinkCopyToBuffer flags
    void* buffer;             // 0xa8
};

#endif
