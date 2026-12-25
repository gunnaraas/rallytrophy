#ifndef MODEL_CACHE_INCLUDES_H
#define MODEL_CACHE_INCLUDES_H
// Formerly include/unk_4ade80.h.
#include "car.h"
#include "mesh_set_loader.h"
// 2026-12-24 (iteration 336): CacheMeshList / CacheModelView were the ModelObject and its MeshList. Previous lines: commit f36ec135.
#include "model_object.h"
#include "model_triangle_cache.h"
// 2026-12-24 (iteration 343): CacheMaterial / CacheMesh were the Sprite and the MeshChunk (include/mesh_chunk.h). Previous lines: commit 8124cf5a.
#include "mesh_chunk.h"
// 2026-12-15 (iteration 239): ModelCacheState moved to include/model_cache.h (with its comment line).
#include "model_cache.h"
// 2026-12-24 (iteration 343): CacheBatch was std::vector<MeshChunk*>. Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 343): CachePendingList was the List (include/list.h). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 341): CacheBufferDevice was the RenderDevice (include/rallytrophy.h). Previous lines: commit 14e29c31.
#endif
