// Mesh-set loader (0x401cf0): fills a MeshSet from a loaded model's "frameNN" parts.
// Formerly include/unk_401cf0.h.
#ifndef MESH_SET_LOADER_H
#define MESH_SET_LOADER_H
#include <vector>
#include "recorder_includes.h"

// 2026-12-17 (iteration 254): MSPart was a view of ModelObject (copy ctor 0x4a6910, position 0x14, name 0x118, meshes 0x124); MeshSet::Load
// uses the real class since iteration 253 and nothing else used the view.
// 2026-12-15 (iteration 228): MSModelFile was a second view of ModelFile (include/unk_4af950.h; parts at 0x28); Load takes the real class.
class ModelFile;                                   // include/model_file.h (only the definition of Load needs it complete)

// 2026-12-17 (iteration 254): MV is Vec3 (same empty ctor / dtor; MeshSet::Load allocates `new Vec3[frames]`).
// 2026-12-15 (iteration 228): MeshSetLoader was a phantom class: 0x401cf0 is MeshSet::Load (the object the loader fills is the MeshSet made by the
// constructor 0x401c10; a derived class would have its own constructor), declared in include/unk_4018f0.h.
#endif
