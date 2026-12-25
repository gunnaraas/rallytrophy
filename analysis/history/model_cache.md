# Attempt history: src/model_cache.cpp (formerly src/unk_4ae4b0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4ae4b0 `void ModelCacheUpload::UploadVertices(int count, unsigned char flags, std::vector<Mesh*>* meshList)`

Matched 2026-11-16: `for (; n; n--)` in both vertex loops gives mov ebx,ecx; it spends inline budget, so the first Bal group is 5 (not 6) to keep the first logic_error copy inline.
