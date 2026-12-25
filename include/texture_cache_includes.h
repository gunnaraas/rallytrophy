#ifndef TEXTURE_CACHE_INCLUDES_H
#define TEXTURE_CACHE_INCLUDES_H
// Formerly include/unk_4aed60.h.
#include "car.h"

// 2026-12-15 (iteration 228): TextureCacheState moved to include/texture_cache.h (Stage and the model loader use it too); old text:
#if 0
// Typed view of the opaque CarTextureCache storage (0x20 bytes).
class TextureCacheState {
public:
    TextureCacheState();
    ~TextureCacheState();
    void SetDetail(int level);
    List<Texture*>::Node* Find(const char* name);
    Texture* Load(const char* name, int flags);
    Texture* LoadSpecial(const char* name, int flags);
    void Clear();
    void Upload(RenderDevice* device);
    int Count();
    int Step(RenderDevice* device);
    List<Texture*> textures;
    int deferred;
    int flags;
    int detail;
};

#endif
#include "texture_cache.h"

// 2026-12-24 (iteration 343): TextureInsertList was the List (include/list.h). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 340): TextureDefer was Texture::EnableAlpha, TextureName was CStr::Get. Previous lines: commit a8c87605.
#endif
