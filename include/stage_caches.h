// Helper types for Stage::Stage (0x40c9b0). Layouts inferred from pseudocode/asm.
// Formerly include/unk_40c9b0.h.
#ifndef STAGE_CACHES_H
#define STAGE_CACHES_H
#include <windows.h>
#include <vector>
#include <string>

class Sprite;
// 2026-12-15 (iteration 228): StTexCache is BmfTextures (include/texture_cache.h).
#include "texture_cache.h"
// 2026-12-15 (iteration 239): StModelCache is ModelCacheState (include/model_cache.h: ctor 0x4ade40, dtor 0x4ade80, Preload 0x4ae070 takes a
// vector<ModelObject*> by value, Release 0x4ae0e0 the ModelObject, Reload 0x4ae1f0).
#include "model_cache.h"
// 2026-12-15 (iteration 229): StModelFile is ModelFile (unk_4af950.h) except for the materials list: Stage's list98 / listac / listc0 are StList stand-ins (see NOTES iteration 229), so the view stays.
// 2026-12-24 (iteration 336): StModelFile (no user left) was the ModelFile (include/unk_4af950.h). Previous lines: commit f36ec135.
// 2026-12-24 (iteration 336): StCityLight (unused) was the CityLight. Previous lines: commit f36ec135.
// 2026-12-15 (iteration 239): StColModel is ColHolder (include/unk_419f00.h: ctor 0x41b7f0, Update 0x41b9e0) and StColTree its ColModel
// (BuildTree 0x41b730); the Stage constructor includes unk_419f00.h.
// 2026-12-15 (iteration 218): StBody is the CarBody (include/unk_41b9e0.h: ctor 0x41bab0, SetCollision2 / 3 0x41c990 / 0x41ca00, pos = SceneNode::position 0x14,
// size 0x284).
// 2026-12-15 (iteration 240): StSign is U40A7B0Owner (include/unk_40a7b0.h: ctor 0x40a680, Sync 0x40a7f0; f4c = unk4c, body = m_target).
// 2026-12-15 (iteration 240): StGridEntry is StageDerived (include/unk_414750.h: ctor 0x4147f0, d[1] = StageBase::node).
// 2026-12-24 (iteration 339): StVirt, which nothing uses any more, is retired. Previous line: commit aa0cbe30.
// 2026-12-24 (iteration 336): StStageRaw (LoadConfig, Build, Fill) was the StageConfigLoader and the StageGrid. Previous lines: commit f36ec135.
    // 2026-12-15 (iteration 220): Cell and ScanEffects are Stage members now (include/stage.h); old lines:
// StAiPath (ctor 0x49f910, Load 0x49faf0) was the stand-in for AiPath (race.h); unused since iteration 193.
#endif
