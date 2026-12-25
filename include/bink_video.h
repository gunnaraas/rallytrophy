// Types for src/bink_video.cpp.
// Formerly include/unk_409690.h.
#ifndef BINK_VIDEO_H
#define BINK_VIDEO_H
#include <string>
#include <windows.h>

// 2026-12-24 (iteration 343): NamedBase, NamedHolder and NamedDerived were ConfigEntry and ConfigValue<std::string> (src/config.cpp). Previous lines: commit 34835ac4.

// The head of a Bink video handle (binkw32): size and playback position.
struct BinkHandle {
    int width;       // 0x00
    int height;      // 0x04
    int frames;      // 0x08
    int frameNum;    // 0x0c
};

// What BinkGetSummary fills in (0x7c bytes). Only the size of the video is read.
struct BinkSummary {
    int width;       // 0x00
    int height;      // 0x04
    int unk08[29];   // 0x08: counters and timings
};

class RenderDevice;
class Texture;
class Sprite;

// Bink video player (0xac bytes).
// 2026-12-25 (iteration 350): one class with its members: was opaque in rallytrophy.h (char m_data[0xac]) beside the view BinkVideoLayout here. Previous lines: see git history.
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

// Polymorphic part owned by a video quad holder; the holder's dtor 0x4a86d0 is called out of line.
// 2026-12-24 (iteration 341): VidPoly retired (no user left). Previous lines: commit 14e29c31.
// Texture slice target (CopyFrom 0x4a8490, dirty flag at 0x50).
// 2026-12-24 (iteration 336): VidTex, VidSurface and VidHolder were the Texture and the Sprite (include/texture.h, include/sprite.h). Previous lines: commit f36ec135.
// 2026-12-24 (iteration 342): VidEmpty::Empty was a member of BinkVideo (BinkVideo::EmptyStub). Previous lines: commit 1c250117.

// 2026-12-15 (iteration 240): SceneXform is U40A7B0Owner (include/unk_40a7b0.h: its constructor 0x40a680; pos / m / unk4c / unk50 are
// pos / mat / unk4c / m_target, ScenePoint / SceneTransform with the same empty destructors). Old text:
#if 0
// 0x54-byte scene transform block (ctor 0x40a680): a position, an identity 4x4 matrix and two spare fields.
// Both unwind through the shared empty dtor 0x402c90.
struct XformVec { float v[3]; XformVec() {} ~XformVec() {} };
struct XformMat { float m[4][4]; XformMat() {} ~XformMat() {} };
class SceneXform {
public:
    SceneXform();           // 0x40a680
    XformVec pos;           // 0x00
    XformMat m;             // 0x0c
    int unk4c;              // 0x4c
    int unk50;              // 0x50
};
#endif
#endif
