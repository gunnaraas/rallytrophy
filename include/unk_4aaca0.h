#pragma once
// VidImage-like raw pixel buffer (0x20 bytes); layout per range-4a9b60.md.
class VidImage {
public:
    int width;      // 0
    int height;     // 4
    int pitch;      // 8
    int bits;       // 0xc
    int bpp;        // 0x10 (bytes per pixel)
    int format;     // 0x14
    unsigned char* data;     // 0x18
    unsigned char* palette;  // 0x1c (0x300 bytes)

    VidImage();                                   // 0x4aaca0
    VidImage(const char* fileName);               // 0x4aacd0
    VidImage(int w, int h, int fmt);              // 0x4aad10
    VidImage(const VidImage* source, char convert); // 0x4aae80
    ~VidImage();                                  // 0x4aafa0
    void Convert(int format);                     // 0x4ab010
    int Save(const char* name);                   // 0x4ac730: writes a .tga, nonzero on success (2026-12-15, iteration 245: was SaveImageTga / SessionObject::Save)

    // 2026-12-18 (iteration 268): Sub4abf30 is the Targa loader 0x4abf30, a thiscall member: Init1 calls it with the image in ecx and
    // the file name pushed, edx untouched (a fastcall callee would take its second argument in edx). Old line:
#if 0
    void Sub4abf30(int a);
#endif
    int LoadTga(const char* name);                // 0x4abf30: reads a .tga, 0 for an unsupported image type
    void Base();                                  // 0x48e660 (empty, folded)
    VidImage* Init0();                            // 0x4aaca0
    // 2026-12-18 (iteration 268): Init1's argument is the file name (VidImage(const char* fileName)). Old line:
#if 0
    VidImage* Init1(int a);                          // 0x4aacd0
#endif
    VidImage* Init1(const char* fileName);        // 0x4aacd0
    VidImage* Create(int w, int h, int fmt);      // 0x4aad10
    VidImage* Copy(VidImage* src, char convert);  // 0x4aae80
    void Free();                                  // 0x4aafa0
    void Clear();                                 // 0x4aafc0
};
