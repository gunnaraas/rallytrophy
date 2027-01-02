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

## Notes moved from the source (2027-01-01)

### File: reader helpers (0x4af230..0x4b2360)

```
// The model-file reader, 0x4af230..0x4b2360. Evidence: the non-COMDAT reader helpers 0x4af230..0x4af890 are called only from
// inside this range, which is one pair segment.
```

### ModelFile::ModelFile 0x4af950

```
// The three zeroed vectors go through a local copy of Vec3::Clear: with the member the function is 1256 bytes long instead of 1227, with Set(0, 0, 0) 6 bytes differ.
```

### ModelFile::ReadMesh

```
// The second copy of the position is field-wise; the translation row is cleared through a Vec3& after a plain memcpy.
```

### ModelFile::ReadMeshChunk 0x4b13c0

```
// min is copied field by field: with a third Vec3 operator= the inline budget no longer expands the name comparisons of the loop as in
// the original.
```

### ModelFile::ReadLight

```
// sizeof(Light) is 0x178 (its members with empty destructors sit at 0x128/0x138/0x148 as in the unwind table).
// Plain memcpy into o->local; the translation clear goes through a Vec3&.
```

## 2027-01-01: ReadBlock 0x4b0a30

505 forms: exact only with the second name for `blocks` and the three-argument insert. `blocks.insert(blocks.end(), 1, object)` has 659 bytes, push_back 660.

## 2027-01-02 (ReadBlock 0x4b0a30, nothing replaced)

86 forms. The address of `blocks` must be taken before `end()` is read: a reference, a pointer, or an inline function that takes the vector and a `ModelObject*&` and calls
insert(end(), 1, object) is exact. No other function needs such an inline function, so it would only move the second name.

## ModelFile::ReadLight 0x4b1640, 2027-01-02

`o->color.Set(v.x, v.y, v.z, 0)` replaces three float locals and four stores in the order x, y, alpha, z.

## ModelFile::ReadMaterial 0x4b0180, 2027-01-02

Exact with ColorF::Set, `materials->Head()`, `Next()`, `Data()` and `materials->AddTail(result)`. The list append was written out before.

## 2027-01-02 (ReadBlock 0x4b0a30, the size that push_back needs)

With `blocks.push_back(object)` the function has 157 nodes and the inliner leaves two more size() calls in push_back than the original; its decisions are the original's for 571 to 612 nodes, which means 142 to 224 nodes less
spent on `ownBounds = ...` in front of it. SceneBounds::operator= implicit, returning void, forced, through Vec3::Set or by component: none exact (4 lines at best, by component).

## ModelFile::ReadBlock 0x4b0a30, 2027-01-02: tag gone

`blocks.push_back(object)` is exact since the vectors of SceneBounds are Point3 (history/headers.md). Was: a reference `list` to blocks and `list.insert(list.end(), 1, object)`.
