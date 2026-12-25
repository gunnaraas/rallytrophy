# Attempt history: src/texture_cache.cpp

Moved from the source on 2026-12-25 (iteration 361); AppendTexture removed, Load and LoadSpecial call List::AddTail (same bytes)

```cpp
static inline void AppendTexture(TextureList* list, Texture* texture)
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
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    AppendTexture(&textures, texture);
// ----
    AppendTexture(&textures, texture);
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void AppendTexture(TextureList* list, Texture* texture)
```
