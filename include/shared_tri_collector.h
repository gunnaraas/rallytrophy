#ifndef SHARED_TRI_COLLECTOR_H
#define SHARED_TRI_COLLECTOR_H
// Formerly include/unk_40a850.h.
// Types for 0x40a850 (a "tumbling body" prop that collides with a list of cars). Layouts from pseudocode.
#include <vector>
#include "race.h"
#include "scene_object.h"
#include "shared_tri_collector_query.h"

// 2026-12-19 (iteration 274): U40A850Box is the body's ColHolder (include/unk_419f00.h): lo / hi are its SceneBounds box.a / box.b.
// 2026-12-15 (iteration 218): U40A850Body is the CarBody (include/unk_41b9e0.h; the tumbling prop's body is built by the same ctor 0x41bab0 as a car's): pos = position
// (0x14), mat = local (0x20), mass / invMass / inertia / vel / ang = angVel / force / force2 / torque2 / dt / centre as named, box = attach (ColHolder, 0x234: lo / hi at
// 0x04 / 0x10), contacts = elems (0x238), contactCount = d23c, maxImpact = d240 (0x240), hitPos / hitImpulse / hitNormal = d244 / g250 / g25c.
// 2026-12-19 (iteration 273): U40A850Prop is StageSign (include/unk_40a7b0.h; Fn = StageSign::Step) and its list / item / car views are the
// real RaceMode (0x58: SetRace's race; Accept = vtable slot 14 RaceMode::Slot14(Player*), items = m_players, whose out-of-line size()
// is 0x414460 = PlayerVector::Size), Player (car 0x28, state 0x40 = roundState, flag48 = flagged) and Car (body 0x24, hits / applied =
// stageRef.unk14f4 / applied at 0x14f4 / 0x14f8).
// The shared query object at 0x508298: a static data member (guarded destructor), defined in src/bink_video.cpp.
// 2026-12-19 (iteration 274): the query is the real TriCollector (include/unk_418570.h): the original's $E19 0x40a640 calls its constructor
// out of line (0x40b0f0: the vector's three zero words, limit = 0x11, i.e. TriCollector's inline constructor, which VC6 does not expand in a
// dynamic initialiser) and the atexit destructor 0x40a660 jumps to the shared out-of-line ~vector 0x401bb0.
// 2026-12-24 (iteration 348): was U40A850Pool (holder of the static TriCollector that StageSign::Step and the car bodies share (shared_tri_collector.h)). Previous lines: commit 136fa465.
struct SharedTriCollector { static TriCollector Shared; };
// 2026-12-19 (iteration 273): still a view: 0x4114c0 is Stage::CollectNearPoint(TriCollector*, S414Sphere*); the shared query is the
// U40A850Query stand-in of TriCollector (same layout, its out-of-line ctor 0x40b0f0 sets limit = 0x11) and the sphere StageSign::Step's USph.
// 2026-12-19 (iteration 274): retired: StageSign::Step calls Stage::CollectNearPoint(TriCollector*, SceneSphere*) on its stage (the query is
// the TriCollector above, the sphere the SceneSphere: S414Sphere retired, include/unk_414330.h).
#endif
