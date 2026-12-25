// Texture (0x68 bytes, vtable 0x4e2970, code 0x4a7fd0-0x4a8560) and the device object it talks to.
#ifndef TEXTURE_H
#define TEXTURE_H

#include "vid_image.h"

class RenderDevice;
class Texture;

// Heap string holder (a single char* ; same layout as CStr of draw_queue_includes.h, which cannot be included here).
// 2026-12-24 (iteration 336): TextureName was the CStr (include/cstr.h). Previous lines: commit f36ec135.
#include "cstr.h"

// Texture factory found at RenderDevice+0x20 (only the slots used so far are named).
class VidDevice {
public:
    virtual void s0();
    virtual void PickImageFormat();
    virtual int PickFormat(int a, int b);                                        // 0x08
    virtual void FitSize(int* width, int* height, int powerOfTwo);               // 0x0c: round up to a size the device supports
    virtual Texture* MakeTextureFromImage(Texture* t, VidImage* img, int fmt, int z); // 0x10
    virtual int MakeCubeMap(Texture* t, int size, int usage);                    // 0x14 (LoadTextures: a render target of 6 faces)
    virtual int MakeRenderTarget(Texture* t, int w, int h, int usage);           // 0x18
    virtual Texture* MakeTexture(Texture* t, int fmt, int w, int h, int usage);  // 0x1c
    virtual Texture* MakeSurface(Texture* t, int fmt, int w, int h, int usage);     // 0x20
    virtual void CopyFrom(Texture* t, Texture* source, int x, int y);           // 0x24
    virtual void MakeTextureFromImageDirect(Texture* t, VidImage* img, int flags); // 0x28
    virtual void Release(Texture* t);                                            // 0x2c
    virtual void ReleaseAll();
    virtual void s13();
    virtual void PreloadAll();
    virtual void Preload();
    virtual void* GetSurface(Texture* t);                                        // 0x40: the Direct3D surface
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
    void CopyFrom(Texture* source, int x, int y); // 0x4a8490: copies this texture's part of the source, from (x, y)
    VidImage* Lock();                  // 0x4a84c0: surface of the uploaded texture, or 0
    void Unlock();                     // 0x4a8500
    CStr name;                         // 0x04
    int flags;                         // 0x08: 0x10 = mip chain, 2 = cube map, 0x100/0x200 = shrink, 0x400 = keep size
    int uploaded;                      // 0x0c: bit 0 = uploaded to the device
    int mipMode;                       // 0x10: 1 = created from an image with a mip chain
    unsigned id;                       // 0x14: the draw queue sorts by it (0x4bcd50)
    // 2026-12-25 (iteration 355): not written by the program (bbdx8.dll makes the texture); ParallelShadow::RenderToTexture draws only when both are not 0.
    int unk18, unk1c;                  // 0x18, 0x1c
    // 2026-12-25 (iteration 355): set to 0 by Init, not read by the program.
    int unk20;                         // 0x20
    RenderDevice* device;              // 0x24
    VidImage* image;                   // 0x28: decoded file, freed after the upload
    VidImage surface;                  // 0x2c: locked surface (data/palette at 0x44/0x48)
    int locked;                        // 0x4c
    int contentsValid;                 // 0x50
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
