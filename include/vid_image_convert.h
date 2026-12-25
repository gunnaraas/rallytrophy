#pragma once
// Formerly include/unk_4ab010.h.
// Pixel-format conversion on a VidImage-like object (0x4ab010).
// 2026-12-18 (iteration 269): ImgW5 retired: it was a view of VidImage (include/unk_4aaca0.h; stride / bpp / bytesPerPixel / pixels are
// pitch / bits / bpp / data); ConvertImageFormat and DecodeArgb32 take the VidImage now and nothing else used it. Old text:
#if 0
struct ImgW5 {
    int width, height, stride, bpp, bytesPerPixel, format;
    unsigned char* pixels;
    unsigned char* palette;
};
#endif
