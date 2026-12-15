# Does Vec3 have a user-declared destructor? (iteration 229, 2026-12-15)

Status: settled, yes. Nothing landed (lead file and NOTES section only). Question from the iteration-228 merge review: w3 saw the
real `Vec3::operator-` (0x414330) in Car::Update 0x45b900 (W4_Vec3 stand-in) and `Vec3::operator*(float)` (0x40b0c0) in
MeshModel::Refresh 0x4b95b0 (RfDir stand-in) add an EH frame the original lacks; is the original's `~Vec3() {}` (include/vec3.h)
really there, or is the destructor trivial while the out-of-line operators stay?

## Method

- Switch: include/vec3.h with `~Vec3() {}` replaced by an unused inline member of the same shape (`void DtorKeep229() {}`), as
  iteration 227 did for operator=. Measured, never kept (header restored from the main repo after the run, diff -r clean).
  Not fully count-neutral by construction: without a user destructor VC6 also drops its own generated symbols (the `??1Vec3`
  COMDAT, unwind funclets, the `_$E` atexit thunks of Vec3 globals), so the same-length rows below can include count effects.
- Scope: every TU whose include closure (without `#if 0` blocks) reaches vec3.h: 148 of 175 src files (227's 146 + unk_403230.cpp,
  unk_403c90.cpp). Each compiled once with the switch (scripted, scratch object dir), per-function objcmp against the original;
  baseline = the main repo's iteration-228 objects (1790 marked functions in the 148 TUs, 1733 exact).
- Stand-in probes (single TU each): Car::Update and MeshModel::Refresh with the stand-ins replaced by Vec3 expressions,
  with today's header and with the switch.
- EH tables: every function of the baseline build with an unwind state whose cleanup funclet calls `??1Vec3@@QAE@XZ`, paired by
  state with the original's FuncInfo (tools/ehcheck.py's readers); the original callers of the out-of-line operators
  (iteration 227's opcallers list, rerun).

## Per-TU result (only TUs with any change; differing bytes with the destructor -> without it)

88 TUs identical. No exact function needs the destructor absent, no NONMATCHING function gets better without it.

| TU | exact, need the dtor (structural: EH frame / state / return flag / atexit) | exact, need it (tie-size: same length, <= 22 bytes) | NONMATCHING worse without |
|---|---|---|---|
| mesh_triangle_cache.cpp | MeshTriangleCache::MeshTriangleCache 0x4bc390 (0 -> 222) | - | - |
| model_triangle_cache.cpp | ModelObject::CheckTriangles 0x4a7920 (0 -> 525); ModelObject::Draw 0x4a73d0 (0 -> 363); ModelObject::SetBaked 0x4a75a0 (0 -> 756) | - | - |
| scene_object.cpp | SceneNode::Slot3 0x4b2d50 (0 -> 538) | SceneNode::SceneNode 0x4b2830 (0 -> 6) | - |
| scene_sphere.cpp | SceneSphere::BuildFromPoints 0x4b4870 (0 -> 562) | - | - |
| unk_40a640.cpp | - | U40A7B0Owner::~U40A7B0Owner 0x40a7b0 (0 -> 1) | U40A850Prop::Fn 0x40a850 (1657 -> 1698) |
| unk_40b0c0.cpp | ??DVec3@@QBE?AV0@M@Z 0x40b0c0 (0 -> 44); U40B480::~U40B480 0x40b480 (0 -> 69) | - | - |
| unk_40c790.cpp | Stage::~Stage 0x40ebc0 (0 -> 725); _$E55 0x410480 (thunk gone); _$E58 0x4104b0 (thunk gone); _$E60 0x4104c0 (0 -> 8); _$E63 0x4104f0 (0 -> 1); _$E65 0x410500 (0 -> 8); _$E70 0x410540 (thunk gone); _$E73 0x410570 (thunk gone); _$E75 0x410580 (0 -> 8); _$E78 0x4105b0 (0 -> 1); _$E80 0x4105c0 (0 -> 8); _$E85 0x410600 (thunk gone); _$E88 0x410630 (thunk gone); _$E90 0x410640 (thunk gone); _$E93 0x410670 (thunk gone); _$E95 0x410680 (thunk gone); _$E98 0x4106b0 (thunk gone); _$E100 0x4106c0 (thunk gone); _$E103 0x4106f0 (thunk gone); _$E105 0x410700 (thunk gone) | - | Stage::Stage 0x40c9b0 (4904 -> 4928); StageGrid::Build 0x40fcc0 (12 -> 1343) |
| unk_411170.cpp | - | StageConfigLoader::LoadConfig 0x411600 (0 -> 6) | - |
| unk_414330.cpp | ??GVec3@@QBE?AV0@ABV0@@Z 0x414330 (0 -> 39) | - | - |
| unk_416f30.cpp | Stage::Load 0x416f30 (0 -> 678); ?insert@?$vector@UStageProp@@V?$allocato 0x417ee0 (0 -> 802); ??4StageProp@@QAEAAU0@ABU0@@Z 0x418270 (thunk gone) | - | - |
| unk_4182e0.cpp | BoundsNode::~BoundsNode 0x418300 (0 -> 81); BoundsNode::Split 0x418430 (0 -> 268) | - | - |
| unk_418760.cpp | TriCollector::Closest 0x4193a0 (0 -> 913); TriCollector::Contact 0x419770 (0 -> 1015); TriCollector::ContactList 0x419be0 (0 -> 657) | - | SweepQuery::Cast 0x418b90 (1626 -> 1839) |
| unk_419f00.cpp | ??HVec3@@QBE?AV0@ABV0@@Z 0x419f00 (0 -> 39); ??0ColModel@@QAE@PAXHH@Z 0x41a890 (0 -> 294) | - | - |
| unk_41b9e0.cpp | CarBody::CarBody 0x41bab0 (0 -> 503); CarBody::Damp 0x41c220 (0 -> 328); CarBody::UpdateDerived 0x41c390 (0 -> 393); CarBody::FUN_0041c540 0x41c540 (0 -> 843); ??GVec3@@QBE?AV0@XZ 0x4203b0 (0 -> 39); CrossProduct 0x4203e0 (0 -> 69); ??D@YA?AVVec3@@MABV0@@Z 0x420430 (0 -> 30) | CarBody::~CarBody 0x41bd70 (0 -> 1) | ColBody::Collide 0x41ca70 (2393 -> 2926); CarBody::FUN_0041d7d0 0x41d7d0 (3697 -> 5243); RespBody::Respond 0x41ef60 (2692 -> 3041); CarBody::FUN_0041fc60 0x41fc60 (1539 -> 1662) |
| unk_420490.cpp | BodyAxis::PointVel 0x4204f0 (0 -> 112) | - | - |
| unk_452b20.cpp | Car::UpdatePointVelocities 0x452b20 (0 -> 841); Car::UpdateSpringPoints 0x452eb0 (0 -> 2338) | - | - |
| unk_4563e0.cpp | ??0ViewManager@@QAE@XZ 0x456490 (0 -> 211); ViewManager::UpdateFollowCamera 0x456820 (0 -> 380); ViewManager::UpdateZone 0x4569e0 (0 -> 253) | - | ViewManager::FUN_00456b10 0x456b10 (2074 -> 2371) |
| unk_4581f0.cpp | Car::CollideWithCar 0x458590 (0 -> 226) | - | Car::CollectNearbyGeometry 0x4581f0 (83 -> 802) |
| unk_459230.cpp | Car::Draw459270 0x459270 (0 -> 964) | - | - |
| unk_459890.cpp | - | - | Car::ProcessContacts 0x459910 (344 -> 2392) |
| unk_45ad10.cpp | Car::PhysicsStep 0x45bc20 (0 -> 1723); Car::ApplySuspensionForces 0x45c400 (0 -> 706) | - | Car::UpdateWheelContact 0x45c700 (235 -> 968); Car::PlaceAt 0x45cc30 (749 -> 3199) |
| unk_45dac0.cpp | Car::SunFactor 0x45dac0 (0 -> 831) | - | - |
| unk_45de90.cpp | Car::UpdateLights 0x45de90 (0 -> 1290) | - | - |
| unk_45e480.cpp | ??1Car@@QAE@XZ 0x461a40 (0 -> 538); Car::LoadCarIni 0x462350 (0 -> 2639) | - | ??0Car@@QAE@PAVCarTextureCache@@HHHHHI@Z 0x45e480 (8622 -> 10236) |
| unk_464ab0.cpp | Car::SetupMirrorCamera 0x464c10 (0 -> 358); Car::DrawMirror 0x464ef0 (0 -> 563) | - | - |
| unk_4654f0.cpp | Car::SetState 0x4658a0 (0 -> 783) | - | - |
| unk_4666a0.cpp | Car::UpdateSounds 0x467440 (0 -> 3176); Car::UpdateSurfaceSound 0x468550 (0 -> 362) | - | - |
| unk_469630.cpp | Car::EmitEffects 0x469a20 (0 -> 770); Car::UpdateTyreTracks 0x46a000 (0 -> 436) | - | - |
| unk_46a8a0.cpp | Drivetrain::Drivetrain 0x46a8a0 (0 -> 75); Drivetrain::~Drivetrain 0x46a900 (0 -> 15); Drivetrain::SelectGear 0x46b020 (0 -> 338) | - | - |
| unk_46c2c0.cpp | Wheel::Wheel 0x46c2c0 (0 -> 210); Wheel::UpdateSpinMatrix 0x46c550 (0 -> 198) | Wheel::~Wheel 0x46c420 (0 -> 1) | Wheel::UpdateForces 0x46c790 (2870 -> 2980) |
| unk_46d830.cpp | CarRain::~CarRain 0x46dc70 (0 -> 108); CarRain::Init 0x46dd80 (0 -> 912); CarRain::Render 0x46e430 (0 -> 576) | - | CarRain::CarRain 0x46d830 (431 -> 443) |
| unk_46e880.cpp | CarLight::Render 0x46ea20 (0 -> 717) | - | - |
| unk_46eec0.cpp | CityLight::CityLight 0x46eec0 (0 -> 870); CityLight::~CityLight 0x46f300 (0 -> 78) | - | CityLight::Render 0x46f360 (1208 -> 1454) |
| unk_46fdf0.cpp | - | - | ParallelShadow::Prepare 0x470940 (404 -> 1787); ParallelShadow::ProjectMeshes 0x471ab0 (1059 -> 1189); ParallelShadow::RasteriseObject 0x4721b0 (38 -> 738) |
| unk_472c90.cpp | - | RainEffect::RainEffect 0x472d00 (0 -> 22); RainEffect::~RainEffect 0x4732f0 (0 -> 1) | RainEffect::Update 0x473470 (2835 -> 2849) |
| unk_4741a0.cpp | ??0SkidSeg@@QAE@XZ 0x474480 (0 -> 57); ??1SkidSeg@@QAE@XZ 0x4744d0 (0 -> 53); SkidMarks::AddSegment 0x4746b0 (0 -> 850) | - | - |
| unk_474c50.cpp | SnowFall::SnowFall 0x474c50 (0 -> 609); SnowFall::Update 0x4751b0 (0 -> 1410) | SnowFall::~SnowFall 0x474fb0 (0 -> 1) | - |
| unk_4758b0.cpp | Sky::Render 0x475c00 (0 -> 433) | - | Sky::Update 0x475eb0 (786 -> 1044) |
| unk_4766d0.cpp | WindowRain::~WindowRain 0x476a90 (0 -> 60) | WindowRain::Render 0x4770a0 (0 -> 2) | WindowRain::WindowRain 0x4766d0 (338 -> 679) |
| unk_477370.cpp | WheelSpray::Render 0x477690 (0 -> 614); WheelSpray::SpawnCore 0x477b90 (0 -> 644) | - | - |
| unk_478020.cpp | ExhaustSmoke::Render 0x478220 (0 -> 616) | ExhaustSmoke::Update 0x4780f0 (0 -> 4) | - |
| unk_479170.cpp | CarEmitterB::Render 0x479530 (0 -> 636); CarEmitterB::SpawnCore1 0x4799f0 (0 -> 871); CarEmitterB::SpawnCore2 0x479f60 (0 -> 872); CarEmitterB::SpawnCore3 0x47a4c0 (0 -> 837); CarEmitterB::SpawnCore4 0x47aa00 (0 -> 853); CarEmitterB::SpawnCore5 0x47af50 (0 -> 836) | CarEmitterB::Update 0x479250 (0 -> 4) | - |
| unk_47b4c0.cpp | CarEmitterC::CarEmitterC 0x47b4c0 (0 -> 50); CarEmitterC::Render 0x47b730 (0 -> 1568); CarEmitterC::Emit 0x47bf80 (0 -> 485) | CarEmitterC::SpawnOne 0x47c1a0 (0 -> 2) | - |
| unk_47c460.cpp | CarParticles::Render 0x47c8a0 (0 -> 656); CarParticles::SpawnCoreA 0x47cd60 (0 -> 732); CarParticles::SpawnCoreB 0x47d500 (0 -> 699); CarParticles::SpawnCoreC 0x47dc10 (0 -> 843); CarParticles::SpawnCoreD 0x47e240 (0 -> 904); CarParticles::SpawnCoreE 0x47e8f0 (0 -> 848) | - | - |
| unk_4807d0.cpp | - | SingleRace::Slot6 0x480ce0 (0 -> 12) | - |
| unk_4856e0.cpp | RaceMode::DrawSetup 0x488aa0 (0 -> 372); RaceMode::DrawSetupExcept 0x488c70 (0 -> 377); RaceMode::DrawPosition 0x4880f0 (0 -> 417) | - | - |
| unk_491fb0.cpp | - | - | RaceSession::FUN_00493650 0x493650 (3496 -> 3564) |
| unk_49b8e0.cpp | AIDriver::FUN_0049d060 0x49d060 (0 -> 789); AIDriver::FindNearestSegment 0x49d560 (0 -> 394); AIDriver::FUN_0049d720 0x49d720 (0 -> 485) | - | AIDriver::UpdatePathTarget 0x49c130 (3153 -> 3365); AIDriver::FUN_0049d970 0x49d970 (1319 -> 2154); AIDriver::FUN_0049e3d0 0x49e3d0 (1526 -> 3089) |
| unk_49fee0.cpp | AIDriver::CheckObstacles 0x49fee0 (0 -> 162); AIDriver::FUN_004a0420 0x4a0420 (0 -> 2207); AIDriver::FUN_004a0e60 0x4a0e60 (0 -> 331); AIDriver::FUN_004a1050 0x4a1050 (0 -> 296) | - | AIDriver::ScanObstacles 0x49ffa0 (520 -> 1033) |
| unk_4aa430.cpp | WrappedGlyphFont::DrawNameTagWide 0x4a9b40 (0 -> 1775) | - | - |
| unk_4acd60.cpp | - | - | FUN_004ad1d0 0x4ad1d0 (21 -> 2902) |
| unk_4af230.cpp | ModelFile::ReadMeshChunk 0x4b13c0 (0 -> 363) | - | - |
| unk_4b3470.cpp | ?TriClosest4b@@YAMPAM0000@Z 0x4b3800 (0 -> 1239); FUN_004b3dd0 0x4b3dd0 (0 -> 238) | - | FUN_004b3470 0x4b3470 (16 -> 814); ?SweepSphereEdge@@YADPAM0M0000@Z 0x4b4090 (77 -> 886) |
| unk_4b5360.cpp | ??DVec3@@QBE?AV0@ABUSceneTransform@@@Z 0x4b5850 (0 -> 139) | - | - |
| unk_4b5920.cpp | Tri3::Overlap 0x4b59b0 (0 -> 1305); TriangleProjection::Coplanar 0x4b5fc0 (0 -> 276); Tri3::EdgeDist 0x4b6800 (0 -> 376) | - | - |
| unk_4b7a40.cpp | - | DrawContext::DrawContext 0x4b7a40 (0 -> 1) | - |
| unk_4b8b10.cpp | MeshModel::ComputeBoundsAndSphere 0x4b8c30 (0 -> 491); MeshModel::SetDeformSource 0x4b91c0 (0 -> 419) | - | - |
| unk_4baf40.cpp | DynamicMesh::Copy 0x4bafe0 (0 -> 266); DynamicMesh::~DynamicMesh 0x4baf90 (0 -> 47) | - | - |
| unk_4bb170.cpp | - | - | TraceNodeSweep 0x4bb3a0 (917 -> 1311) |
| winmain_preinit.cpp | _$E25 0x4a17c0 (thunk gone); _$E24 0x4a17d0 (0 -> 1); _$E31 0x4a17e0 (thunk gone); _$E28 0x4a17f0 (0 -> 4); _$E30 0x4a1800 (thunk gone) | _$E26 0x4a17a0 (0 -> 1); _$E29 0x4a1810 (0 -> 1) | - |

Totals: 146 exact functions in 60 TUs need the destructor: 130 structurally (EH frame, unwind states, the return-value flag,
static-init / atexit thunks), 16 at the same length (EH state numbers in destructors of classes with Vec3 members, x87 operand
order of a `+=` on an operator result, and the known count reactors LoadConfig 0x411600 / SceneNode::SceneNode). 32 NONMATCHING
functions get worse, none better (Sky::Update 786 -> 1044, SweepQuery::Cast 1626 -> 1839: unlike operator=, the destructor is
not their 66 / 466 basin).

## Evidence in the original (independent of the build)

- The out-of-line operators carry the return-value flag: 0x419f00 (+) starts `push ecx; ...; mov dword [esp], 0` (45 bytes).
  VC6 emits that flag for a by-value return only when the class has a destructor; under the switch 0x419f00 / 0x414330 / 0x40b0c0 /
  0x4203b0 / 0x420430 / 0x4203e0 (CrossProduct) build 10 bytes shorter without it, and 0x4b5850 7 bytes.
- Unwind tables: the baseline build has 349 Vec3-destructor states in 96 exact functions (and 295 in 32 NONMATCHING ones). In the
  original every one of the 96 has a cleanup at the same state: 343 are `lea ecx,[ebp-X]; jmp 0x402c90` (the folded empty `ret`) and
  6 are member arrays destroyed by `eh vector destructor iterator` with element size 12 and destructor 0x402c90 (Car::~Car states 26-28,
  Drivetrain::Drivetrain, CityLight::CityLight, WindowRain::~WindowRain). A class without a destructor has no such entries. The only
  disagreements are the two known definite ehcheck findings (TriCollector::Closest state 4, ColModel 0x41a890 state 8): same
  destructor, other frame slot.
- Static init: the 3-float globals with empty ctor / dtor (winmain_preinit.cpp 0x4a17a0 .. 0x4a1810, unk_40c790.cpp 0x410480 ..
  0x410700) are registered with atexit in the original (`push 0x4a17d0; call atexit`); without the destructor these thunks vanish
  (10 `_$E` symbols not found, the rest renumbered). Supporting only: the type of those globals is the decomp's inference.

## The contradiction (iteration 228): locals vs temporaries, and inlined helpers

Measured with today's header (destructor present):

| site | form | result |
|---|---|---|
| Car::Update 0x45b900 | `ctrl2 = body->vel - ctrl2;` written in the function body (in place of `W4_SubBits(this)`) | exact (795, no EH frame) |
| Car::Update | the same statement inside the `__forceinline` helper W4_SubBits (w3's probe) | 800 bytes, 639 differing: EH frame |
| Car::Update | `{ Vec3 t = body->vel - ctrl2; ctrl2 = t; }` | exact |
| Car::Update | also `ctrl2 = ctrl2 * invDt` for W4_Scale | 804 / 420 (W4_Scale stays, it is inline in the original) |
| MeshModel::Refresh 0x4b95b0 | `d->vertex->position = d->posA * iw; d->vertex->position += d->posB * w; d->vertex->normal = d->nrmA * iw; d->vertex->normal += d->nrmB * w;` (RfDir / RfPod / the volatile n[0] snapshot gone) | 479 = 479 bytes, 8 differing, no EH frame |
| MeshModel::Refresh | the same with `Vec3 s = d->posB * w; position += s;` (named local) | 529 bytes: EH frame |
| MeshModel::Refresh | `position.operator+=(...)` / const-ref temp | 8 / 258 differing |
| both, with the switch (no destructor) | the direct forms above | Car::Update exact (also the helper form), Refresh 16 differing; PhysicsStep, ApplySuspensionForces, ComputeBoundsAndSphere, SetDeformSource break |

So VC6 drops the unwind state of a temporary that is consumed in its own full expression with no call in its range (the 24
original operator callers without an EH frame are all of this kind; 23 are exact today, all but Car::Update and Refresh with the
destructor-bearing class), but keeps a frame for (a) a named local with a destructor that lives across a call, and (b) a temporary created inside an inlined helper
(the inlinee's states are merged into the caller's FuncInfo and not eliminated). w3's 800 / 557 came from (b) / (a), not from the
destructor. Refresh's remaining 8 bytes are one commuted `fadd` in the first `+=` (original `fld [ecx]; fadd [eax]`, built
`fld [eax]; fadd [ecx]`); the normal `+=` already matches. ExhaustSmoke::Update shows the same flip under the switch (with the
destructor it matches), so it is an x87 operand-order tie, not a class question.

## Recommendation

- Keep `~Vec3() {}` (and the user operator=, iteration 227): no header change.
- The 3-float POD stand-ins rest on a wrong premise ("Vec3 has no destructor / the result is ctor-free"). Retire them per site
  by writing the real Vec3 operator as a temporary in the function body itself, never inside a `__forceinline` helper and never as
  a named local unless the original has its state:
  - W4_Vec3::operator- (src/unk_45ad10.cpp): `ctrl2 = body->vel - ctrl2;` in Car::Update, W4_SubBits deleted: measured exact.
    W4_Vec3 itself stays for its other uses (W4_Shadow::pos, line ~1286 `W4_Vec3 t`) until they are checked.
  - RfDir / RfPod (src/unk_4b8b10.cpp): the four-line Vec3 form above also removes the `volatile` n[0] fakematch, but is 8 bytes
    off (first `+=` operand order); land only with that order found, else keep the stand-in.
  - Untested here (each needs its own probe, same rule): UV3/UPod (unk_40a640), AnimDir/AVec (unk_416f30), V3Diff (unk_4182e0,
    unk_418760), V3D / P3 (unk_419f00), PVm/PV (unk_41b9e0), H_Vec/H_V3 (unk_452b20), SubThis/SubPod and MulThis/MulPod
    (unk_49fee0: its note says the EH map is exact *because* Sub returns a plain struct; check whether a call sits inside the
    temporary's range there; if so that site is the one real contradiction to explain), V3Sub (unk_4b9d30), S414Vec3::Sub
    (unk_414330.h), TrkVec (unk_414870), FrVec (unk_4ba5f0), PV (unk_49b8e0), PS (unk_4b3470).
- Phantom rows this would retire: the 18 rows of analysis/phantom-findings.txt that name a Vec3 operator (14 definite:
  S414Vec3::Sub, TrkVec, AnimDir::Scale, V3Diff::Sub x2, V3D::Sub, PVm::operator*, H_Vec::operator-, W4_Vec3::operator-,
  MulThis::Mul, SubThis::Sub, RfDir::Scale, V3Sub::Sub, FrVec; 4 suspect: UV3::Mul, P3, PV::operator-, PS::operator*).
  W4_Vec3::operator- is retirable now (1 row); RfDir::Scale with the order fix (1 row).

Cost: 148 scripted TU compiles (the switch pass) + 15 single-TU probes; no full match run; no source change.
