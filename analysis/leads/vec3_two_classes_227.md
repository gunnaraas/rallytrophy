# One or two vector classes? (iteration 227, 2026-12-15)

Status: settled, one class. Nothing landed (lead file and NOTES section only). Question from the iteration-226 merge review: was
the original's 3-float vector one class (today's `Vec3`, include/vec3.h, `typedef Vec3 ScenePoint`) or two (an engine point
class with the hand-written operator= and a game Vec3 without it)?

## Method

- Switch: include/vec3.h with the user-written `operator=` replaced by an unused inline member of the same shape
  (`Vec3& CountKeep(const Vec3&)`, same body), so the symbol count (NOTES iteration 199) stays the same and every change is the
  operator= itself. Measured, never kept (header restored and compared after every run).
- Scope: every TU that includes vec3.h (146 of 174 src files, include closure without `#if 0` blocks), each compiled once with the
  switch (scripted, scratch object dir), per-function objcmp against the original; baseline = the main repo's iteration-226 objects
  (all 1773 marked functions of the 146 TUs: every FUNCTION exact).
- Checked first on the three key TUs: the count-neutral switch gives the same results as plain removal (Sky::Update 66, Cast 466,
  UpdateBoundsFromMesh / ctor / SetBaked broken), so the iteration-226 effect is the operator= and not the count.

## Per-TU result (only TUs with any change; differing bytes with the operator= -> without it)

| TU | functions | exact, need user operator= | tie only | NONMATCHING worse without | NONMATCHING better without |
|---|---|---|---|---|---|
| model_triangle_cache.cpp | 12 | ModelObject::UpdateBoundsFromMesh 0x4a6dc0 (0 -> 110); 0ModelObject 0x4a6ac0 (0 -> 298); ModelObject::SetBaked 0x4a75a0 (0 -> 533) | ModelObject::CheckTriangles 0x4a7920 (0 -> 4) | - | - |
| scene_object.cpp | 14 | SceneNode::CopyFrom 0x4b2a10 (0 -> 192); SceneNode::Slot3 0x4b2d50 (0 -> 533); UpdateSceneWorldTransforms 0x4b2c30 (0 -> 207) | - | - | - |
| scene_sphere.cpp | 15 | SceneSphere::SetPoint 0x4b4c40 (0 -> 26) | - | - | - |
| unk_40a640.cpp | 7 | U40A7B0Owner::Sync 0x40a7f0 (0 -> 53) | - | - | - |
| unk_40c790.cpp | 47 | - | - | - | Stage::Stage 0x40c9b0 (4904 -> 4868) |
| unk_416f30.cpp | 7 | PropStage::NearSphere 0x417e60 (0 -> 106) | - | - | - |
| unk_4182e0.cpp | 9 | BoundsNode::Split 0x418430 (0 -> 244) | - | - | - |
| unk_418760.cpp | 6 | TriCollector::Closest 0x4193a0 (0 -> 874); TriCollector::Contact 0x419770 (0 -> 955); TriCollector::ContactList 0x419be0 (0 -> 626) | - | - | SweepQuery::Cast 0x418b90 (1626 -> 466) |
| unk_419f00.cpp | 9 | 0ColModel 0x41a890 (0 -> 1409) | - | - | - |
| unk_41b9e0.cpp | 22 | CarBody::CarBody 0x41bab0 (0 -> 352); CarBody::Integrate 0x41c010 (0 -> 453); CarBody::Damp 0x41c220 (0 -> 199); CarBody::UpdateDerived 0x41c390 (0 -> 203); CarBody::FUN_0041c540 0x41c540 (0 -> 749) | - | ColBody::Collide 0x41ca70 (2393 -> 2407); RespBody::Respond 0x41ef60 (2692 -> 2695); CarBody::FUN_0041fc60 0x41fc60 (1539 -> 1605) | - |
| unk_4563e0.cpp | 22 | - | - | - | ViewManager::FUN_00456b10 0x456b10 (2074 -> 1252) |
| unk_45ad10.cpp | 14 | - | - | Car::UpdateWheelContact 0x45c700 (235 -> 277); Car::PlaceAt 0x45cc30 (749 -> 819) | - |
| unk_46c2c0.cpp | 11 | - | - | - | Wheel::UpdateForces 0x46c790 (2870 -> 2821) |
| unk_46e880.cpp | 11 | CarLight::CarLight 0x46e8e0 (0 -> 113) | - | - | - |
| unk_46eec0.cpp | 6 | CityLight::CityLight 0x46eec0 (0 -> 555) | - | - | - |
| unk_46fdf0.cpp | 69 | - | - | ParallelShadow::Prepare 0x470940 (404 -> 1171) | - |
| unk_4758b0.cpp | 14 | - | - | - | Sky::Update 0x475eb0 (786 -> 66) |
| unk_49b8e0.cpp | 28 | AIDriver::FUN_0049d720 0x49d720 (0 -> 109) | - | AIDriver::FUN_0049d970 0x49d970 (1319 -> 1823); AIDriver::FUN_0049e3d0 0x49e3d0 (1526 -> 2277) | - |
| unk_49fee0.cpp | 8 | - | - | AIDriver::ScanObstacles 0x49ffa0 (520 -> 742) | - |
| unk_4af230.cpp | 27 | ModelFile::ReadMesh 0x4b0e90 (0 -> 943); ModelFile::ReadMeshChunk 0x4b13c0 (0 -> 469); ModelFile::ReadLight 0x4b1640 (0 -> 177); ModelFile::ReadCamera 0x4b18b0 (0 -> 90); ModelFile::ReadCamera2 0x4b19b0 (0 -> 223) | - | - | - |
| unk_4b3050.cpp | 1 | SpecialsMask 0x4b3050 (0 -> 792) | - | - | - |
| unk_4b3470.cpp | 5 | FUN_004b3dd0 0x4b3dd0 (0 -> 113) | - | FUN_004b3470 0x4b3470 (16 -> 746); SweepSphereEdge 0x4b4090 (77 -> 655) | - |
| unk_4b8b10.cpp | 14 | MeshModel::ComputeBounds 0x4b8b10 (0 -> 274); MeshModel::ComputeBoundsAndSphere 0x4b8c30 (0 -> 156); MeshModel::SetDeformSource 0x4b91c0 (0 -> 585); MeshModel::Repair 0x4b9530 (0 -> 160) | - | - | - |

Indifferent TUs (every function identical with and without the user operator=): 123 of 146.

Totals: 33 exact functions in 16 TUs need the user operator= (15 below 0x4a0000: 0x40a7f0 .. 0x49d720, i.e. props, collision,
CarBody physics, lights, AI; 18 at 0x4a6ac0 .. 0x4b9530: ModelObject, ModelFile, SceneNode, SceneSphere, MeshModel), 1 more is a
4-byte tie (CheckTriangles). No exact function anywhere needs its absence. Of the NONMATCHING functions 11 get worse without it
and 5 get better (Stage::Stage 0x40c9b0, SweepQuery::Cast 0x418b90, ViewManager::FUN_00456b10 0x456b10, Wheel::UpdateForces
0x46c790, Sky::Update 0x475eb0). Placement does not matter: the operator= defined out of the class (inline, after it) or first
among the members gives Sky 786 / Cast 1626 as now.

## Is there a boundary?

No.
- Address range: the "better without" five lie at 0x40c9b0 .. 0x475eb0, inside the range where 15 exact functions need the
  operator=. They are all NONMATCHING drafts; the exact side is the only one with byte-exact evidence.
- TU: unk_418760.cpp holds both sides: SweepQuery::Cast (better without) and TriCollector::Closest / Contact / ContactList (exact,
  need it), and both sides copy the `c` of the same kind of sphere record (Cast's `SphY sph; sph.c = sm`, TriCollector's
  `Sph419 P; P.c = *pos`; two decomp stand-ins for one {c, d} record).
- Site evidence at the one whole-vector copy in Cast (`sph.c = sm`, original 0x418ca2 .. 0x418cde): the original keeps x on the
  x87 stack (`fst [esp+0x54]` ... `fstp [esp+0xa0]`) and stores y / z through eax / edx. A two-function VC6 probe
  (S::h: `t = p * k; t += q; p = t;`) shows that pattern is the user operator=; the implicit one stores the result and copies all
  three through integer registers. The 466 build (below) copies sph.c.x through eax, so the 466 basin is locally wrong: the
  original's Cast used the class with the user operator= there. Sky::Update has no discriminating site (its only assignment,
  `r = q + sc * d`, compiles the same under both).
- Second-class probe (scratch copies, not kept): a file-local `Vec3N` (Vec3 without operator=, same out-of-line operator
  declarations) for Sky::Update's locals point / q / r / d only gives Sky::Update 66 with Vec3 unchanged; for Cast's locals plus
  SphY::c it gives Cast 466 (2054 bytes), the rest of both TUs exact. So a two-class layout could hold every function at 66 / 466,
  but the type of those locals would be chosen for a register basin (steering), and Cast's own copy contradicts it.
- EH: 110 original functions call the out-of-line vector operators (0x419f00, 0x414330, 0x40b0c0, 0x420430, 0x4203b0, 0x4203e0,
  0x4b5850). 89 have an EH frame and their vector funclets all jump to the folded empty-destructor `ret` (DebugLogStub), across
  0x40a850 .. 0x4bc390; 21 have none (small functions with no throwing call in a temporary's range; all but 0x49f1f0 are exact
  with today's destructor-bearing class). EH cannot tell folded identical classes apart, and it shows no second destructor.
- Strings / RTTI: none (the class is not polymorphic; "missing Vector3 value" is the config parser's message, LoadConfig).
- What a user operator= changes in VC6 (inferred from the probes): with the implicit one, the copy of a member at a nonzero
  offset goes through a base pointer (`add ecx, 0x10; mov [ecx], ...` or `lea esi, [...]`) and results are stored before they are
  copied; with the user one, the copy addresses the member directly and keeps the last computed component on the x87 stack. The
  three exact functions inspected (CarBody::Integrate, BoundsNode::Split, PropStage::NearSphere) show the direct form in the
  original and the base-pointer / stored-temp form in the switch build; member-wise spelling (`a.x = b.x; ...`) gives the same bytes at plain sites
  (iteration 226), but not SetBaked's re-read through a reference.

## Recommendation

Keep the one class with the user-written operator= (iteration 223/224 layout). Treat Sky::Update 786 and SweepQuery::Cast 1626 as
the honest baselines: 66 / 466 were basins of the class without operator=, and Cast's basin is locally wrong at its one vector
copy. Work them structurally (Cast: callee-saved rotation this=esi, the `xor ebp, ebp` init position, the sm sum schedule; Sky:
Length sum order, point / d and tx / ty slots), not by a second vector type. The same holds for ViewManager::FUN_00456b10
(1252 before iteration 224), Wheel::UpdateForces and Stage::Stage. Not examined here: the ~30 file-local 3-float POD stand-ins
(PV, RfPod, MulPod, SubPod, V3p, ...): they model results with no unwind state or plain float records, a separate phantom question.

Cost: 146 scripted TU compiles (the switch pass, in place of a full run) + 13 single-file compiles; no full match run.
