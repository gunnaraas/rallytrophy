#pragma once
// Sky ray tracing (cdecl), range 0x4bb260-0x4bbdef. Map: analysis/range-4b7a40.md.
class DrawContext;
class Vec3;
float TraceRay(DrawContext* world, const Vec3* from, const Vec3* to);                            // 0x4bb260
class Sprite;
struct SceneVertex;
int SampleAlphaBit(Sprite* t, const unsigned short* tri, SceneVertex* verts, const Vec3* point);      // 0x4bba10
float SampleAlphaBilinear(Sprite* t, const unsigned short* tri, SceneVertex* verts, const Vec3* point); // 0x4bbb30
