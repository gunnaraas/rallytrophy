# Attempt history: src/model_file.cpp

## 0x4b1af0 and 0x4b1ec0 (ReadBatch, ReadBatchSmall): retired fakematch tags (the named colour)

Moved from the source on 2026-12-25 (iteration 358).

```
        // fakematch: 2026-12-17 (iteration 261): the named colour keeps the or-result out of the scratch rotation (the u load gets
        // eax like the original's; without it 86 bytes differ), as in ReadBatchSmall; `v[i].color = rec.color | 0xff000000;` is the natural form.
        DWORD c = rec.color | 0xff000000;
        v[i].color = c;
#if 0 // 2026-12-17 (iteration 261): replaced line
        v[i].color = rec.color | 0xff000000;
#endif

        // fakematch: 2026-12-15 (iteration 242): the named colour keeps the or-result out of the scratch rotation (the u load gets
        // eax like the original's; without it 86 bytes differ); the plain `v[i].color = rec.color | 0xff000000;` is the natural form.
        DWORD c = rec.color | 0xff000000;
        v[i].color = c;
```

Moved from the source on 2026-12-25 (iteration 361); ClearRow removed, ReadCamera calls Zero3 as ReadLight does (same bytes)

```cpp
// Clears a matrix row (the translation) through its address.
static inline void ClearRow(Vec3& row)
{
    row.x = row.y = row.z = 0;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    ClearRow(view->local.Row(3)); // the site keeps the string assignment below its budget share (2026-12-24, iteration 343)
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void Zero3(Vec3& v) { v.x = v.y = v.z = 0; }
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    std::vector<void*>& refs = materialRefs;
    refs.reserve
// ----
        refs.push_back(material)
```
