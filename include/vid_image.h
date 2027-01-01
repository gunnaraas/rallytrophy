#pragma once
// VidImage, a raw pixel buffer (0x20 bytes).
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
    VidImage(VidImage* source, char convert);  // 0x4aae80
    ~VidImage();                                  // 0x4aafa0
    void Convert(int format);                     // 0x4ab010
    unsigned int* DecodeArgb32();                 // 0x4ab910: the pixels as new 32-bit ARGB
    int Save(const char* name);                   // 0x4ac730: writes a .tga and converts the image; always returns 1

    int LoadTga(const char* name);                // 0x4abf30: 0 for an unsupported type, throws if not opened
    void Base();                                  // 0x48e660 (empty, folded)
    void Clear();                                 // 0x4aafc0
};
