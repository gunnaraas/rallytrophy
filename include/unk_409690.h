// Types for src/unk_409690.cpp.
#ifndef UNK_409690_H
#define UNK_409690_H
#include <string>
#include <windows.h>

// Base with a string (0x14 bytes; dtor 0x409690, deleting dtor 0x409700). vtable 0x4e1384.
class NamedBase {
public:
    virtual ~NamedBase() {}
    std::string m_name; // 0x04
};

// Derived (0x2c bytes; dtor 0x409720, deleting dtor 0x4096e0).
class NamedHolder {
public:
    virtual ~NamedHolder();   // 0x409690
    std::string m_name;
};
class NamedDerived : public NamedBase {
public:
    int m_unk14[2];     // 0x14
    std::string m_str2; // 0x1c
    int m_unk2c;
};

// The head of a Bink video handle (binkw32): size and playback position.
struct BinkHandle {
    int width;       // 0x00
    int height;      // 0x04
    int frames;      // 0x08
    int frameNum;    // 0x0c
};

// Typed view of the BinkVideo data (0xac bytes); BinkVideo itself stays opaque in rallytrophy.h.
class VidSurface;
class VidHolder;
class VidTex;
class Sprite;
// One of the four quad slots: the dtor sees a holder, FillVideoTextures a texture, Render a sprite.
union VidSlot {
    VidHolder* holder;
    VidTex** tex;
    Sprite* sprite;
};
struct BinkVideoLayout {
    int format;               // 0x00: texture/surface format picked by PickFormat
    int width;                // 0x04: video width (0x140 or 0x200)
    int height;               // 0x08
    int slotCount;            // 0x0c: number of live slots
    VidSlot slots[4];         // 0x10
    int srcWidth;             // 0x20: Bink summary width
    int srcHeight;            // 0x24: Bink summary height
    char pad2[0x9c - 0x28];
    BinkHandle* bink;         // 0x9c
    VidSurface* surface;      // 0xa0: system-memory surface the frame is decoded into
    int copyFlags;            // 0xa4: BinkCopyToBuffer flags
    void* buffer;             // 0xa8
};

// Polymorphic part owned by a video quad holder; the holder's dtor 0x4a86d0 is called out of line.
class VidPoly {
public:
    virtual ~VidPoly();
};
class VidHolder {
public:
    void BaseDtor();   // 0x4a86d0
    VidPoly* a;
};
// Texture slice target (CopyFrom 0x4a8490, dirty flag at 0x50).
class VidTex {
public:
    void CopyFrom(void* source, int x, int y); // 0x4a8490
    BYTE unk0[0x50];
    int dirty;         // 0x50
};
class VidSurface {
public:
    struct Lock_t { int size, width, pitch; BYTE unkc[0x18 - 0xc]; BYTE* bits; };
    Lock_t* Lock();    // 0x4a84c0
    void Unlock();     // 0x4a8500
};
class VidEmpty {
public:
    void Empty();      // 0x48e660 (empty, folded)
};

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
