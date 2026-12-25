#pragma once
// Formerly include/unk_4ab910.h.
#include "vid_image_convert.h"
#include "rallytrophy.h"

// Method views of existing layouts; neither adds storage.
// 2026-12-18 (iteration 268): ImageOps retired: its only users were the two Convert calls of ResizeBilinear, now VidImage::Resize calling
// VidImage::Convert like Save (the ones in the disabled SaveImageTga text stay as they were). Old text:
#if 0
class ImageOps : public ImgW5 {
public:
    void Convert(unsigned int); // 0x4ab010
};
#endif
// 2026-12-18 (iteration 268): ImageFileOps retired: LoadTga calls the real File::Error / File::Skip and FileReadByte 0x4a5ec0
// (src/unk_4aaca0.cpp, iteration 267); no user is left. Old text:
#if 0
class ImageFileOps : public File {
public:
    int Error(); // 0x4a5fa0
    void Skip(int); // 0x4a5f40
    int ReadByte(); // 0x4a5ec0
};
unsigned int* __fastcall FUN_004ab910(ImgW5*, int);
#endif
// 2026-12-18 (iteration 268): FUN_004ab910 is DecodeArgb32 (src/unk_4aaca0.cpp: a new 32-bit ARGB copy of the pixels).
// 2026-12-18 (iteration 269): on the real image type, one parameter: VidImage::Copy, BitmapOps::Downsample / Resize call it with the
// image in ecx and edx untouched, and the body never reads edx (the src/unk_4aaca0.cpp alias fun_004ab910(VidImage*) is folded into it). Old line:
#if 0
unsigned int* __fastcall DecodeArgb32(ImgW5*, int); // 0x4ab910
#endif
class VidImage;
unsigned int* __fastcall DecodeArgb32(VidImage* img); // 0x4ab910
// 2026-12-18 (iteration 268): FUN_004abf30 is VidImage::LoadTga (include/unk_4aaca0.h). Old line:
#if 0
int __fastcall FUN_004abf30(ImgW5*, int, const char*);
#endif
#if 0 // 2026-12-15 (iteration 245): VidImage::Save (include/unk_4aaca0.h)
int __fastcall SaveImageTga(ImgW5*, int, const char*);
#endif
// 2026-12-18 (iteration 268): FUN_004ac920 is BitmapOps::Resize (include/unk_4acd60.h). Old line:
#if 0
void __fastcall FUN_004ac920(ImgW5*, int, unsigned int, unsigned int, unsigned int);
#endif
