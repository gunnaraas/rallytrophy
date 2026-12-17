// Mesh-set loader (0x401cf0): fills a MeshSet from a loaded model's "frameNN" parts.
#ifndef UNK_401CF0_H
#define UNK_401CF0_H
#include <vector>
#include "unk_4018f0.h"

struct MSVert { float v[11]; };                    // 0x2c-byte model vertex: pos, normal at floats 3..5 (see loader)
struct MSSub { BYTE a[4]; MSVert* verts; BYTE b[4]; unsigned short n; };   // verts 0x04, count 0x0c
struct MSSubList { BYTE a[0x30]; std::vector<MSSub*> subs; };                  // vector at 0x30
struct MSMeshes { BYTE a[8]; MSSubList* At(int i); };         // 0x4a6800
// 2026-12-17 (iteration 254): MSPart was a view of ModelObject (copy ctor 0x4a6910, position 0x14, name 0x118, meshes 0x124); MeshSet::Load
// uses the real class since iteration 253 and nothing else used the view. Old text:
#if 0
struct MSPart {                                    // model part object (0x12c, ctor 0x4a6910)
    MSPart(void* src);                             // 0x4a6910
    BYTE a[0x14];
    float pivot[3];                                // 0x14
    BYTE b[0x118 - 0x20];
    const char* name;                              // 0x118
    BYTE c[0x124 - 0x11c];
    MSMeshes meshes;                               // 0x124 (container)
};
#endif
// 2026-12-15 (iteration 228): MSModelFile was a second view of ModelFile (include/unk_4af950.h; parts at 0x28); Load takes the real class.
#if 0
struct MSModelFile { BYTE a[0x28]; std::vector<void*> parts; };   // parts at 0x28
#endif
class ModelFile;                                   // include/unk_4af950.h (only the definition of Load needs it complete)

// 2026-12-17 (iteration 254): MV is Vec3 (same empty ctor / dtor; MeshSet::Load allocates `new Vec3[frames]`). Old line:
#if 0
struct MV { float f[3]; MV() {} ~MV() {} };
#endif
// 2026-12-15 (iteration 228): MeshSetLoader was a phantom class: 0x401cf0 is MeshSet::Load (the object the loader fills is the MeshSet made by the
// constructor 0x401c10; a derived class would have its own constructor), declared in include/unk_4018f0.h. Old text:
#if 0
struct MeshSetLoader : MeshSet {
#if 0
    void Load(MSModelFile* file);                  // 0x401cf0
#endif
    void Load(ModelFile* file);                    // 0x401cf0
};
#endif
#endif
