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
