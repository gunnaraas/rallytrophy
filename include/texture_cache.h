// Texture cache (0x20 bytes): ctor 0x4aee00, dtor 0x4aee20, SetDetail 0x4aeec0, Find 0x4aeef0, Load 0x4aef30, LoadSpecial 0x4af030 (src/texture_cache.cpp).
// 2026-12-15 (iteration 228): moved here from include/unk_4aed60.h, one class. Stage's StTexCache (include/unk_40c9b0.h: Stage + 0xd4, ctor / dtor / SetDetail)
// and the loader's BmfTextures (include/unk_4af960.h: Load, LoadSpecial; the ModelFile constructor's cache) were views of it; CarTextureCache
// (include/unk_45e480.h) is a third view, still separate.
#ifndef TEXTURE_CACHE_H
#define TEXTURE_CACHE_H
#include "rallytrophy.h"
class Texture;
class TextureCacheState {
public:
    TextureCacheState();
    ~TextureCacheState();
    void SetDetail(int level);
    void SetEnableAlpha(int on) { enableAlpha = on; }
    List<Texture*>::Node* Find(const char* name);
    Texture* Load(const char* name, int flags);
    Texture* LoadSpecial(const char* name, int flags);
    void Clear();
    void Upload(class RenderDevice* device);
    int Count();
    int Step(class RenderDevice* device);
    List<Texture*> textures;
    // 2026-12-15 (iteration 228): Stage::Stage (src/unk_40c790.cpp, not renamed this round) sets it as `texCache.unk14 = 1`.
    int enableAlpha;                   // 2026-12-25 (iteration 355): the second name unk14 is gone. Previous line: commit de751bd2.
    int flags;
    int detail;
};
#endif
