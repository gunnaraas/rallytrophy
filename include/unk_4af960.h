#ifndef UNK_4AF960_H
#define UNK_4AF960_H
#include <string.h>
#include "unk_4af230.h"
#include "unk_4b83a0.h"
#include "scene_object.h"
#include "unk_481390.h"

struct BmfMeshes {
    void Insert(SceneEntry*, float); // 0x4a66e0
    int a, b;
};
class BmfObject : public SceneNode {
public:
    BmfObject(); // 0x4a6890
    BmfMeshes meshes;
};
// 2026-12-15 (iteration 228): BmfTextures is TextureCacheState (include/texture_cache.h; src/unk_4aed60.cpp defines 0x4aee00..0x4af030); old text:
#if 0
class BmfTextures {
public:
    Texture* Load(const char*, int); // 0x4aef30
    Texture* LoadSpecial(const char*, int); // 0x4af030
};
#endif
#include "texture_cache.h"
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class BmfPath : public std::string {
public:
    void Prefix(unsigned int pos, const std::string&, unsigned int start, unsigned int n); // 0x4b26f0
};
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct BmfString : public ModelRecordString {
    BmfString() {}
    BmfString(const char* s) { AssignText(s, strlen(s)); }
    BmfString(const std::string& s) { Assign(s, 0, std::string::npos); }
    void AssignText(const char*, unsigned int); // 0x404ba0
    void Append(unsigned int, char); // 0x408d10
    std::string& Str() { return *(std::string*)this; }
};
class BmfPointerVector : public std::vector<void*> {
public:
    void Insert(iterator, unsigned int, void* const&); // 0x4bc680
};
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
// 2026-12-14 (iteration 175): BmfReader and BmfMaterialMethods are gone; the loader class is ModelFile (unk_4af950.h).
#endif
