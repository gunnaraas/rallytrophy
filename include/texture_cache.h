// Texture cache (0x20 bytes): constructor 0x4aee00, destructor 0x4aee20, SetDetail 0x4aeec0, Find 0x4aeef0, Load
// 0x4aef30, LoadSpecial 0x4af030.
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
    // Stage::Stage sets it to 1.
    int enableAlpha;
    int flags;
    int detail;
};
#endif
