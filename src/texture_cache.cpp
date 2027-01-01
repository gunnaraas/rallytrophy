// The texture cache, TextureCacheState.
#include "texture_cache_includes.h"
#include <string.h>

typedef List<Texture*> TextureList;

// The list code at 0x4aed60 is marked in src/model_cache.cpp.

// FUNCTION: RALLYTROPHY 0x4aee00
TextureCacheState::TextureCacheState()
{
    enableAlpha = 0;
    flags = 0;
    detail = 2;
}

// FUNCTION: RALLYTROPHY 0x4aee20
TextureCacheState::~TextureCacheState()
{
    Clear();
}

// FUNCTION: RALLYTROPHY 0x4aeec0
void TextureCacheState::SetDetail(int level)
{
    detail = level;
    flags = 0;
    if (level == 0) { flags = 0x100; return; }
    if (level == 1) flags = 0x200;
}

// FUNCTION: RALLYTROPHY 0x4aeef0
TextureList::Node* TextureCacheState::Find(const char* name)
{
    TextureList::Node* node = textures.m_head;
    for (;;) {
        if (!node) return 0;
        if (stricmp(name, node->data->name.Get()) == 0) break;
        node = node->next;
    }
    return node;
}

// FUNCTION: RALLYTROPHY 0x4aef30
Texture* TextureCacheState::Load(const char* name, int loadFlags)
{
    TextureList::Node* node = Find(name);
    if (node) {
        Texture* texture = node->data;
        texture->AddRef();
        return texture;
    }
    Texture* texture = new Texture(name, flags | loadFlags, 1);
    if (enableAlpha) texture->EnableAlpha();
    textures.AddTail(texture);
    return texture;
}

// Like Load, but sets mipMode 2, ignores the detail level and alpha settings, and adds no reference to a cached
// texture.
// FUNCTION: RALLYTROPHY 0x4af030
Texture* TextureCacheState::LoadSpecial(const char* name, int loadFlags)
{
    TextureList::Node* node = Find(name);
    if (node) return node->data;
    Texture* texture = new Texture(name, loadFlags, 1);
    textures.AddTail(texture);
    texture->mipMode = 2;
    return texture;
}

// FUNCTION: RALLYTROPHY 0x4af120
void TextureCacheState::Clear()
{
    TextureList::Node* node = textures.m_head;
    while (node) {
        delete node->data;
        textures.m_head = node->next;
        if (node == textures.m_tail) textures.m_tail = node->prev;
        else textures.m_head->prev = node->prev;
        node->next = textures.m_free;
        node->prev = 0;
        textures.m_free = node;
        textures.m_freeCount++;
        textures.m_count--;
        node = textures.m_head;
    }
}

// FUNCTION: RALLYTROPHY 0x4af180
void TextureCacheState::Upload(RenderDevice* device)
{
    for (TextureList::Node* node = textures.m_head; node; node = node->next) {
        if ((node->data->uploaded & 1) == 0)
            node->data->Upload(device);
    }
}

// FUNCTION: RALLYTROPHY 0x4af1b0
int TextureCacheState::Count()
{
    return textures.m_count;
}

// Uploads the next texture that is not on the device yet. Returns how many textures it looked at (for the loading bar).
// FUNCTION: RALLYTROPHY 0x4af1c0
int TextureCacheState::Step(RenderDevice* device)
{
    TextureList::Node* node = textures.m_head;
    int count = 0;
    Texture* texture;
    while (node) {
        texture = node->data;
        ++count;
        if ((texture->uploaded & 1) == 0) {
            texture->Upload(device);
            break;
        }
        node = node->next;
    }
    return count;
}
