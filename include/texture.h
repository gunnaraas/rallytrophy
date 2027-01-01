// Texture, and the device object it talks to.
#ifndef TEXTURE_H
#define TEXTURE_H

#include "vid_image.h"

class RenderDevice;
class Texture;

#include "cstr.h"

// Texture factory found at RenderDevice+0x20 (only the slots used so far are named).
class VidDevice {
public:
    virtual void s0();
    virtual void PickImageFormat();
    virtual int PickFormat(int a, int b);                                        // 0x08
    virtual void FitSize(int* width, int* height, int powerOfTwo);               // 0x0c: round up to a size the device
                                                                                 // supports
    virtual Texture* MakeTextureFromImage(Texture* t, VidImage* img, int fmt, int z); // 0x10
    virtual int MakeCubeMap(Texture* t, int size, int usage);                    // 0x14 (LoadTextures: a render target
                                                                                 // of 6 faces)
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

// A texture loaded from a file and uploaded to the device on first use.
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
    // flags: 1 = one level only, 2 = 32-bit, 2 or 4 = not compressed, 0x10 = all three (Upload), 0x100 = a quarter
    // of the size, 0x200 = half, 0x400 = keep the size.
    int flags;                         // 0x08
    int uploaded;                      // 0x0c: bit 0 = uploaded to the device
    int mipMode;                       // 0x10: 1 = MakeTextureFromImage, other values MakeTextureFromImageDirect
    unsigned id;                       // 0x14: the draw queue sorts by it (0x4bcd50); cleared by Init and set by
                                       // nothing
    // Written by bbdx8.dll; ParallelShadow::RenderToTexture draws only when both are not 0.
    int width, height;                 // 0x18, 0x1c
    // The DLL's own record of the texture. Set to 0 by Init, not read by the program.
    int deviceRecord;                  // 0x20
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
};

#endif
