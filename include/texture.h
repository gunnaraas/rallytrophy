// Texture (0x68 bytes, vtable 0x4e2970, code 0x4a7fd0-0x4a8560) and the device object it talks to.
#ifndef TEXTURE_H
#define TEXTURE_H

#include "unk_4aaca0.h"

class RenderDevice;
class Texture;

// Heap string holder (a single char* ; same layout as CStr of unk_4bc680.h, which cannot be included here).
class TextureName {
public:
    TextureName();                     // 0x40c6f0 (shared with other one-pointer constructors)
    ~TextureName();                    // 0x4bc8b0
    void Set(const char* text);        // 0x4bc8c0
    const char* Get();                 // 0x4bc930
    char* text;
};

// Texture factory found at RenderDevice+0x20 (only the slots used so far are named).
class VidDevice {
public:
    virtual void s0();
    virtual void s1();
    virtual int PickFormat(int a, int b);                                        // 0x08
    virtual void FitSize(int* width, int* height, int powerOfTwo);               // 0x0c: round up to a size the device supports
    virtual Texture* MakeTextureFromImage(Texture* t, VidImage* img, int fmt, int z); // 0x10
    virtual void s5();
    virtual void s6();
    virtual Texture* MakeTexture(Texture* t, int fmt, int w, int h, int usage);  // 0x1c
    virtual void* MakeSurface(Texture* t, int fmt, int w, int h, int usage);     // 0x20
    virtual void SetState(Texture* t, int a, int b, int c);                      // 0x24
    virtual void MakeTextureFromImageDirect(Texture* t, VidImage* img, int flags); // 0x28
    virtual void Release(Texture* t);                                            // 0x2c
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void Lock(Texture* t, VidImage* surface);                            // 0x44
    virtual void Unlock(Texture* t);                                             // 0x48
};

// A texture loaded from a file and uploaded to the device on first use. The typed layout needs
// TEXTURE_FULL_LAYOUT (defined by the module that implements the class).
class Texture {
public:
    Texture(const char* file, int flags, int deferLoad); // 0x4a8030: loads the file now unless deferLoad
    Texture(const char* name);         // 0x4a7fd0: empty texture with a name (ParallelShadow)
    virtual ~Texture();                // 0x4a80c0 (scalar deleting dtor 0x4a8560)
    void Init(const char* name);       // 0x4a8160
    void AddRef();                     // 0x4a81b0
    void Load(const char* fileName);   // 0x4a81c0: read the image file (and the optional alpha copy)
    void EnableAlpha();                // 0x4a82b0
    void CreateAlpha();                // 0x4a82d0
    void Upload(RenderDevice* device); // 0x4a8350
    void SetState(int a, int b, int c); // 0x4a8490
    VidImage* Lock();                  // 0x4a84c0: surface of the uploaded texture, or 0
    void Unlock();                     // 0x4a8500
    TextureName name;                  // 0x04
    int flags;                         // 0x08: 0x10 = mip chain, 2 = cube map, 0x100/0x200 = shrink, 0x400 = keep size
    int uploaded;                      // 0x0c: bit 0 = uploaded to the device
    int mipMode;                       // 0x10: 1 = created from an image with a mip chain
    int unk14;                         // 0x14
    int unk18, unk1c;                  // 0x18, 0x1c
    int unk20;                         // 0x20
    RenderDevice* device;              // 0x24
    VidImage* image;                   // 0x28: decoded file, freed after the upload
    VidImage surface;                  // 0x2c: locked surface (data/palette at 0x44/0x48)
    int locked;                        // 0x4c
    int unk50;                         // 0x50
    int unk54;                         // 0x54
    VidImage* alphaImage;              // 0x58
    int wantAlpha;                     // 0x5c
    int alphaBoost;                    // 0x60: added to every alpha byte on load
    int refCount;                      // 0x64
    // Other translation units see the same-sized opaque storage: the typed members (a VidImage and a string
    // holder with destructors) would change unrelated callers' code.
    // 2026-12-14 (iteration 180): the TEXTURE_FULL_LAYOUT switch is gone; every translation unit now sees the layout above
    // (the two lines above describe the former opaque `unsigned char data[0x68 - 4];` view).
};

#endif
