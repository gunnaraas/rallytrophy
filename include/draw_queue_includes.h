#ifndef DRAW_QUEUE_INCLUDES_H
#define DRAW_QUEUE_INCLUDES_H
// Formerly include/unk_4bc680.h.
// End of game code (0x4bc680-0x4bcf70): shared vector<void*> instantiations, a tiny char* holder and the
// transparent/opaque draw queue (global 0x57bda0; its vectors sit at 0x581db4/0x581dc4/0x581dd4).
#include <vector>
#include "draw_globals.h"
// 2026-12-14 (iteration 175): QDevice is DrawDevice and DrawQueueX is DrawQueue (unk_4b7a40.h).

// 2026-12-24 (iteration 341): the queue's views are retired: QItem was the MeshChunk (include/unk_4b8b10.h), QMaterial the Sprite, QStage the Texture, QTexture the
// StageAnimator, QMatrixOwner the SceneNode. Previous lines: commit 14e29c31.
#include "mesh_model.h"
#include "sprite.h"

// 2026-12-24 (iteration 336): CStr moved to include/cstr.h. Previous lines: commit f36ec135.
#include "cstr.h"

#endif
