#ifndef MODEL_FILE_INCLUDES_H
#define MODEL_FILE_INCLUDES_H
// Formerly include/unk_4af960.h.
#include <string.h>
#include "model_file_records.h"
#include "int_vec.h"
#include "scene_object.h"
#include "race.h"

// 2026-12-24 (iteration 336): BmfObject was the ModelObject, BmfMeshes its MeshList. Previous lines: commit f36ec135.
#include "model_object.h"
// 2026-12-15 (iteration 228): BmfTextures is TextureCacheState (include/texture_cache.h; src/unk_4aed60.cpp defines 0x4aee00..0x4af030); old text:
#if 0
class BmfTextures {
public:
    Texture* Load(const char*, int); // 0x4aef30
    Texture* LoadSpecial(const char*, int); // 0x4af030
};
#endif
#include "texture_cache.h"
// 2026-12-24 (iteration 340): BmfPath and BmfString are std::string (commit 14e29c31).
// 2026-12-24 (iteration 336): BmfPointerVector was the std::vector<void*>. Previous lines: commit f36ec135.
// 2026-12-17 (iteration 262): BmfTag retired: ModelFile::ModelFile and ModelFile::ReadMesh copy the chunk as a real ModelNamedValue
// (include/unk_4af230.h) and test tag.name (were BmfTag compared through a cast to std::string); bytes unchanged. Old text:
#if 0
// 2026-12-17 (iteration 261): not converted to the shared XStringRep (include/xstring_rep.h): with `~BmfTag() { TidyIn(true); }`
// ModelFile::ModelFile 0x4af950 (src/model_file.cpp) goes 0 -> 87 differing (1227 B): the original calls _Tidy(true) 0x402700
// for the tag and expands the BmfString's, ours the reverse (slots swap); as `struct BmfTag : ModelRecordString` (ctor through
// the base, the casts gone, implicit destructor) ModelFile::ModelFile 1235 B / 535 and ModelFile::ReadMesh 1334 B / 423.
// The real type is a copy of ModelNamedValue (std::string name + value); the cast destructor keeps the original's call here.
struct BmfTag {
    BmfTag(const ModelNamedValue& s) : alloc(*(const std::allocator<char>*)&s) {
        ((ModelRecordString*)this)->Tidy(false);
        ((ModelRecordString*)this)->Assign(s.name, 0, std::string::npos);
        value = s.value;
    }
    ~BmfTag() { ((std::string*)this)->~basic_string(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int size, capacity;
    unsigned int value;
};
#endif
// 2026-12-14 (iteration 175): BmfReader and BmfMaterialMethods are gone; the loader class is ModelFile (unk_4af950.h).
#endif
