#pragma once
// Formerly include/unk_4bb260.h.
// Sky ray tracing (cdecl), range 0x4bb260-0x4bbdef. Map: analysis/range-4b7a40.md.
class DrawContext;
// 2026-12-22 (iteration 288): no Vec3Slot user here (the weights of src/unk_4bb170.cpp are Vec3). Previous line (commit 616d4ef): `class Vec3Slot;`.
// 2026-12-20 (iteration 280): SkyShadeMap is VidImage (include/unk_4aaca0.h: width / height / pitch, data 0x18) and SkyTexOwner the
// mesh chunk's MeshMaterial (texture 0x00 -> Texture::alphaImage 0x58, flags 0x9c); TraceNodeSweep calls the two samplers with
// the chunk's material and vertices (they were declared a second time there as TriTestA / TriTestB). Old text:
#if 0
struct SkyShadeMap {                   // object at (*obj + 0x58): 1-bit-per-texel map
    int width, height, pitch;          // 0x00, 0x04, 0x08
    int unkc[3];
    unsigned char* bits;               // 0x18
};
struct SkyTexOwner {                   // param_1 of the sample functions
    struct { char unk0[0x58]; SkyShadeMap* map; }* obj; // 0x00 (map at +0x58 of the pointee)
    int unk4[0x26];
    unsigned flags;                    // 0x9c (param_1[0x27]): 4 = clamp u, 8 = clamp v
};
float TraceRay(DrawContext* world, const float* from, const float* to);                          // 0x4bb260
int SkySampleBit(SkyTexOwner* t, const unsigned short* tri, int verts, float* point);        // 0x4bba10
float SkySampleBilinear(SkyTexOwner* t, const unsigned short* tri, int verts, float* point);  // 0x4bbb30
#endif
class Vec3;
// 2026-12-24 (iteration 340): the points are Vec3 (Sky::Update passes Vec3s); its declaration with a SkyWorld is gone. Previous lines: commit a8c87605.
float TraceRay(DrawContext* world, const Vec3* from, const Vec3* to);                            // 0x4bb260
class Sprite;
struct SceneVertex;
int SkySampleBit(Sprite* t, const unsigned short* tri, SceneVertex* verts, const Vec3* point);        // 0x4bba10
float SkySampleBilinear(Sprite* t, const unsigned short* tri, SceneVertex* verts, const Vec3* point);  // 0x4bbb30
