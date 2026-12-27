#ifndef RACE_SCENE_H
#define RACE_SCENE_H
// Formerly include/unk_411170.h.
// Race scene (original class unknown) methods at 0x411170-0x411520. Layouts from pseudocode.
#include <vector>
#include "stage_sign.h"
#include "trail_queue.h"
#include "tri_collector.h" // 2026-12-15 (iteration 233): TriCollector / TriMesh (RaceScene::CollectNearPoint / CollectInSphere)

// 2026-12-15 (iteration 234): RaceScene is the Stage (include/stage.h; its methods are Stage members in src/unk_40c790.cpp). Its member
// views are retired with it: S6Sky = Sky (unk_4758b0.h), S6Device = RaceDeviceSlots, S6Object = SceneNode (Stage::obj18), S6Hook =
// WeatherEffect (Stage::obj6b0), S6View = ViewManager, S6Handle = MeshSet (Stage::owned13a4, `owner` at +0xc), S6Ctx = DrawContext,
// S6Pos / S6Sphere = S414Sphere (unk_414330.h), S6Elem = U40A850Prop (unk_40a850.h). S6Item / S6Inner / S6Cell stay (views of the cell's
// collision item, TimedLists and StageLoader; see NOTES iteration 234).

// 2026-12-15 (iteration 233): the first word is the item's collision mesh (passed to TriCollector::Gather 0x418a70).
// 2026-12-24 (iteration 344): S6Item was ColHolder, S6Inner the TimedLists of the cell (lists.c). Previous lines: commit dcdc8784.
// 2026-12-15 (iteration 233): S6Collector is TriCollector (include/unk_418570.h); its Add is TriCollector::Gather.

#endif
