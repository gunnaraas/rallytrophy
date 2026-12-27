#ifndef MODEL_FILE_INCLUDES_H
#define MODEL_FILE_INCLUDES_H
// Formerly include/unk_4af960.h.
#include <string.h>
#include "scene_object.h"
#include "race.h"

// 2026-12-24 (iteration 336): BmfObject was the ModelObject, BmfMeshes its MeshList. Previous lines: commit f36ec135.
#include "model_object.h"
// 2026-12-15 (iteration 228): BmfTextures is TextureCacheState (include/texture_cache.h; src/unk_4aed60.cpp defines 0x4aee00..0x4af030).
#include "texture_cache.h"
// 2026-12-24 (iteration 340): BmfPath and BmfString are std::string (commit 14e29c31).
// 2026-12-24 (iteration 336): BmfPointerVector was the std::vector<void*>. Previous lines: commit f36ec135.
// 2026-12-17 (iteration 262): BmfTag retired: ModelFile::ModelFile and ModelFile::ReadMesh copy the chunk as a real ModelNamedValue
// (include/unk_4af230.h) and test tag.name (were BmfTag compared through a cast to std::string); bytes unchanged.
// 2026-12-14 (iteration 175): BmfReader and BmfMaterialMethods are gone; the loader class is ModelFile (unk_4af950.h).
#endif
