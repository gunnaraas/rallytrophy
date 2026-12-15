// 2026-12-14 (iteration 173): TextureInsertList::InsertAfter 0x4aed60 is a List<Texture*> template member (COMDAT) placed before pair 0x4aedd0 with the linker-placed instances of unk_4bbdf0.cpp; the TextureCacheState code 0x4aee00.. is the TU; not split.
// 2026-12-04: typed Texture members (name/uploaded/mipMode) replace char*/int* casts.
#define TEXTURE_FULL_LAYOUT
#include "unk_4aed60.h"
#include <string.h>

typedef List<Texture*> TextureList;

// Allocates (or recycles) a node and links it after `previous` (never null).
// FUNCTION: RALLYTROPHY 0x4aed60
void TextureInsertList::InsertAfter(Node* previous, Texture* texture)
{
    Node* node = m_free;
    if (!node) {
        node = (Node*)operator new(sizeof(Node));
        if (node) {
            node->prev = 0;
            node->next = 0;
            node->data = 0;
        } else node = 0;
    } else {
        m_free = node->next;
        m_freeCount--;
    }
    node->data = texture;
    node->prev = previous;
    node->next = previous->next;
    previous->next = node;
    if (node->next) {
        node->next->prev = node;
    } else {
        m_tail = node;
    }
    m_count++;
}

// FUNCTION: RALLYTROPHY 0x4aee00
TextureCacheState::TextureCacheState()
{
    deferred = 0;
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
        if (_stricmp(name, TextureName(&node->data->name)) == 0) break;
        node = node->next;
    }
    return node;
}

static __forceinline void AppendTexture(TextureList* list, Texture* texture)
{
    TextureList::Node* node = list->m_free;
    if (!node) {
        node = (TextureList::Node*)operator new(sizeof(TextureList::Node));
        if (node) {
            node->prev = 0;
            node->next = 0;
            node->data = 0;
        } else node = 0;
    } else {
        list->m_free = node->next;
        list->m_freeCount--;
    }
    TextureList::Node* tail = list->m_tail;
    node->data = texture;
    node->prev = tail;
    node->next = 0;
    if (tail) tail->next = node;
    else list->m_head = node;
    list->m_tail = node;
    list->m_count++;
}

// FUNCTION: RALLYTROPHY 0x4aef30
Texture* TextureCacheState::Load(const char* name, int loadFlags)
{
    TextureList::Node* node = Find(name);
    if (node) {
        Texture* texture = node->data;
        TextureAddRef(texture);
        return texture;
    }
    Texture* texture = new Texture(name, flags | loadFlags, 1);
    if (deferred) TextureDefer(texture);
    AppendTexture(&textures, texture);
    return texture;
}

// FUNCTION: RALLYTROPHY 0x4af030
Texture* TextureCacheState::LoadSpecial(const char* name, int loadFlags)
{
    TextureList::Node* node = Find(name);
    if (node) return node->data;
    Texture* texture = new Texture(name, loadFlags, 1);
    AppendTexture(&textures, texture);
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
