# Attempt history: declarations in shared headers

Moved from the headers on 2026-12-25 (iteration 358). Each tag said that a declaration was chosen for the number of symbols it adds. The declarations
that stand there now are the real ones (every device slot with its parameters, typed members, no stand-in), so nothing tuned is left at these places.

## include/rallytrophy.h

```
 fakematch: the set is the one
    // that keeps the six header reactors exact after this iteration's MouseInput / HudPoint / RenderDevice steps (measured; with 0x7c
    // SetRenderTarget(texture, face, a, b) as well LoadConfig 0x411600 is off by 3 bytes, so 0x7c stays vf31). Old lines in #if 0.
#if 0 // 2026-12-20 (iteration 280): fakematch: the reactor settlement of the Particle-view retirement (NOTES iteration 280); real parameters: 0x50 is SetPaused(int) (src/unk_495640.cpp's RenderDeviceSlots view: InputConfig pauses / resumes the device). Old line:
    virtual void vf20();
#endif
#if 0 // 2026-12-20 (iteration 280): fakematch: the reactor settlement of the Particle-view retirement (NOTES iteration 280); real parameters: 0xd0 is SetupFrustum(ViewFrustum*) (include/unk_4ba440.h's FrustumDevice view). Old line:
    virtual void vf52();
#endif
#if 0 // 2026-12-20 (iteration 280): fakematch: the reactor settlement of the Particle-view retirement (NOTES iteration 280); real parameters: 0x118 is DrawImage(ConfigImage*) (src/unk_495640.cpp's RenderDeviceSlots view: the DirectInput configure image). Old line:
    virtual void vf70();
#endif
 fakematch: this set (+5 symbols) is the one that keeps the
    // header reactors (LoadConfig 0x411600, FUN_004a2440, SnowFall) exact after SetProjection moved below; old lines in #if 0.
    // fakematch: the parameter set declared this iteration (slots 0x90 / 0x9c / 0xf4 / 0xf8) is the one that keeps the header reactors
    // exact after RaceDeviceSlots (include/race.h) was retired (typedef probes; NOTES iteration 278). Old line:
(three times)
      // fakematch: declared with its parameter for the header reactors (with SetRenderTarget 0x7c and the BodyElem record the six are
      // exact at +1 symbol only: typedef probes 0..8). Old line:
```

## include/race.h

```
// A sound channel of the game object (0x150 bytes each).
// 2026-12-15 (iteration 199): 0x70 bytes (Game's four SoundSource members at 0x139224 are 0x70 apart): it is SoundSource
// (include/sound.h, Play 0x49b730). It stays a view here: embedding SoundSource in GameView flips SaveGame::LoadSlot 0x44d6a0.
// 2026-12-19 (iteration 274): retired, unused: its only users are the GameView view above and MenuGame's Play in include/unk_450ee0.h,
// both in `#if 0` blocks (the Game's sounds are SoundSource members; 0x49b730 is SoundSource::Play). fakematch: retired here to settle the
// symbol-count tie of SnowFall 0x474c50 moved by SceneSphere::Contains / SetTriple (include/scene_object.h; NOTES iteration 274). Old text:
#if 0
class GameSound {
public:
    void FUN_0049b730();
    BYTE unk0[0x70];
};
#endif
```

## include/stage_sign.h

```
// 2026-12-19 (iteration 274): retired, unused: U40Mat4 / U40Vec3 appear only in the `#if 0` blocks below (the owner's pos / mat are
// ScenePoint / SceneTransform since iteration 219). fakematch: retired here to settle the symbol-count tie of LoadConfig 0x411600 moved by
// this round's header steps (S414Sphere retired, SceneSphere::Contains; NOTES iteration 274). Old text:
#if 0
struct U40Mat4 { float m[16]; };
struct U40Vec3 {
    float x, y, z;
    U40Vec3& operator=(const U40Vec3& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
#endif
// 2026-12-15 (iteration 240): U40A7B0Target is the CarBody (include/unk_41b9e0.h): pos / mat are SceneNode::position / local and Refresh
// 0x41be00 is CarBody::Reset; the Stage constructor news the CarBody of each sign and checkpoint into U40A7B0Owner::m_target. Old text:
#if 0
struct U40A7B0Target {
    virtual ~U40A7B0Target() {}
    // fakematch: 2026-12-15 (iteration 219): the 0x10 unknown bytes as typed words (the symbol count before LoadConfig 0x411600 decides its tie, NOTES 199):
    // 2026-12-15 (iteration 232): the word split is withdrawn (no reader; it was chosen for the count): the residue it held is now settled by
    // the PlainMat4 retirement and the RawMatrix / SceneTransform merge (NOTES iteration 232). Old lines:
#if 0
    int unk04, unk08, unk0c;
    short unk10, unk12;
#endif
    char pad[0x10];                    // 0x04: unknown
    // 2026-12-15 (iteration 219): ScenePoint / SceneTransform like the owner's members (the owner's pos/mat copy into these):
#if 0
    U40Vec3 pos;                // 0x14
    U40Mat4 mat;                 // 0x20
#endif
    ScenePoint pos;             // 0x14
    SceneTransform mat;          // 0x20
    void Refresh(); // original: FUN_0041be00
};
#endif
    // fakematch: 2026-12-15 (iteration 219): the two words at 0x4c as typed members (symbol count, NOTES 199); old line:
    // char pad1[0x50 - 0x4c];
    // 2026-12-15 (iteration 232): the two words are withdrawn (no reader; chosen for the count, see U40A7B0Target above). Old line:
    // short unk4c, unk4e;
```

## include/sprite.h

```
 fakematch: 2026-12-18 (iteration 264): residue choice (symbol count, NOTES
    // iteration 199): with SetColor added and SetRect retired, StageConfigLoader::LoadConfig 0x411600 needs +1 symbol (typedef probe:
    // exact at +1, +4, +6; the other five reactors exact at +1 and +4); this real declaration is that +1. Old text:
```

## include/stage.h

```
    // fakematch: 2026-12-19 (iteration 277): the rest of the per-surface block typed (Splash / Skidmark / Effect1 / Effect2, StageConfigLoader
    // include/unk_411600.h) for the LoadConfig 0x411600 symbol-count tie (NOTES iteration 277); was `BYTE pad51c[0x65c - 0x51c];`.
```

## include/stage_scene.h

```
 fakematch: typed with the surface tables below for the LoadConfig 0x411600 symbol-count
      // tie (NOTES iteration 277). Old line:
```

## include/model_triangle_cache.h

```
// 2026-12-15 (iteration 224): fakematch: an identity since ScenePoint is a typedef of Vec3, and unused (CheckTriangles
// names the positions directly). Kept as residue: removing it moves the symbol count of every TU that includes this
// header by ~4 (via unk_45e480.h: winmain.cpp, unk_44d260.cpp, unk_45dac0.cpp); measured in iteration 224's intermediate
// state it flipped FUN_004a2440. Holds FUN_004a2440 and SaveGame::LoadSlot 0x44d6a0 with the vec3.h choice.
```

## include/glyph_font.h

```
    // 2026-12-15 (iteration 235): fakematch: the explicit padding `char unknown131[3];` of the former declaration is left out (the float
    // at 0x134 aligns by itself, layout unchanged); chosen for its count: LoadConfig 0x411600 (symbol count mod 64) is exact with it
    // gone and off with it (k-probes in analysis/NOTES.md, iteration 235). All six reactors exact.
```

## include/vec3.h

```
// 2026-12-15 (iteration 224): fakematch: residue choice (symbol count mod 64, NOTES iteration 199). The real declarations
// placed in this header set the count before every TU's tie functions: with PtRot retired (unk_41b9e0.h) and k * v
// declared only here, FUN_004a2440 (winmain.cpp), StageConfigLoader::LoadConfig 0x411600, SaveGame::LoadSlot 0x44d6a0
// and SnowFall 0x474c50 are exact. Not here for that reason: CrossProduct (cross_product.h; +3 in the TUs without that
// header: LoadConfig flips) and FUN_004b3dd0 (unk_4b3050.h / unk_49b8e0.cpp; +5 everywhere: the reactors flip).
```

scene_object.h, 2026-12-25 (iteration 363): MatrixRow::Scale and MatrixRow::Normalize were __forceinline; as plain members every function has the same bytes (commit d639a041).

## 2026-12-28 (fakematch tags replaced)

vec3.h: Vec3::Clear (users TriCollector::ContactList, SceneNode::SceneNode, Stage::Reset). vec2.h: Vec2::operator*= and the free CopyVector. drivetrain.h: Drivetrain::SetClutch. x87_cross.h: CrossInto,
with vec3.h included. sky.h: SkyParams is part of SkyLayer (params, SetParam).

## 2026-12-28 (iteration 369): Vec2's copy constructor

vec2.h: `Vec2(const Vec2&)` is __forceinline. As plain inline it has 45 nodes and is charged to the caller's inline budget; every menu loader and
BuildRects function then lacked nodes, which the source made up with an extra local (LAYOUT_POINT in hit_rects.h, `name` in Game::LoadMainMenuLayout),
a reference to m_items with `insert(end(), ..)` for push_back, a GameWarpPoint struct, and MenuScreen::DisableItem. With the free copy all of them go.
`{ *this = o; }` (28 nodes, plain inline, also free) stores y before x: 57 functions differ. A form of 40 nodes or fewer with the right order was not
found, so whether the original forced it or had a smaller body is open. The standalone copy 0x424300 is called as before (one argument per rectangle).
hit_rects.h: LAYOUT_POINT is gone, ADD_HIT_RECT is `new UIRect` and push_back.
menu_screen.h: DisableItem removed (one user, GameSettingsMenu::LoadLayout, exact with `m_items[n]->Disable()`).
Stage::LoadConfig 0x411600 is a tie on the symbol count: with these changes, TrackSelectMenu::StartSlide and HighScoreMenu::LimitRallyStage it has 9 differing bytes
(registers) and is exact with 2 or 6 symbols more. SetupDlgProc is exact. The residues built into loadconfig_tie.py (31, 36) do not hold with this Vec2.
CopyVector as `__forceinline operator=` tried again: LoadConfig 6 bytes, SlotMenu::Frame 1 byte.

## 2026-12-29: the symbol count of Stage::LoadConfig after the Vec2 change

With the forced copy constructor of Vec2 and without MenuScreen::DisableItem, Stage::LoadConfig (0x411600) had 9 differing bytes. The exact positions repeat every 64 symbols.
Measured weights: a setter with one float parameter 4, with two parameters 5, a member without parameters 3. Settled by cleanup:

- `Car::SetShiftProgress` replaces the free helper SetControl of rec_pool.cpp.
- `CarSpring::SetDamping` replaces Set2f of car.cpp, which wrote two members through a pointer to the first.
- `DisplayMode::GetAntialias` is gone: one use (SetupDlgProc), exact with the member itself.

The free SetBrakeDamage / SetSteerDamage of car_damage.cpp repeated the members of Wheel and are gone too (no effect on the count).
Also exact with the member itself, and kept: Player's four one-use accessors of net_race.cpp (GetAverageClockOffset, GetReportedClockOffset, GetAuthFlags, GetKeyResponse).
Wheel::SetDriven and Wheel::SetInertia as members are exact each alone, not together (Car::Car 13702 of 13705 bytes).

## Notes moved from the source (2027-01-01)

### SetProjection [rallytrophy.h]

```text
Programs the projection (field of view, aspect 1, near, far) through SetPerspective. The original stores the three float
parameters to homes and pushes them from registers, which a direct SetPerspective call does not do (RainEffect::Update 0x473470,
the mirror 0x464ab0..).
```

### MouseInput [rallytrophy.h]

```text
GetPosition 0x4243c0 / SetPosition 0x4b6d00 are called with `mov ecx, [0x56b0c0]`; the mouse hook writes the static
cursor (0x57ba00).
```

### DebugLogStub [rallytrophy.h]

```text
Exceptions the game throws (RTTI exists only for these).
Empty in release; identical bodies fold to 0x402c90. Inline with a body: every object gets its own copy at the
end, so only header inline functions emitted after it (file_error's constructor) see it as non-throwing.
```

### RenderOptions [rallytrophy.h]

```text
Option blocks (initialised data in .data; the original has them as objects: values of 0 lie between the others, where
VC6 puts a plain int without a value into .bss, and each block starts at a multiple of 8). The names are ours.
```

### ConfigVector4 [rallytrophy.h]

```text
Vector2/3/4 storage: Config::ParseVector2 0x405f50, ParseVector3 0x406390, ParseVector4 0x4067e0.
The empty constructor: Stage::Stage 0x40c9b0 builds Stage::splashColor with the array constructor helper.
```

### ConfigStringEntry [rallytrophy.h]

```text
Ordinary classes, not a template ConfigValue<T, Type>: the original has their destructors (0x4096e0, 0x409720) behind the guard of config.cpp, where
the members of classes of the precompiled header stand; template members stand in front of it.
```

### Voice [sound.h]

```text
0x4, 0x8: written on the Miles thread too (OnSampleEnd clears active; PlayNextSpeech(1) from it sets active to 1 and unk4 to 0).
volatile: each store stays in source order (PlayNextSpeech's active/unk4 before the start push, Play3D's active before the
handle load, AllocateVoices' template init) and Stop/Stop3D test a fresh load.
unk4 is only cleared, never read.
```

### SoundSource::GetSample [sound.h]

```text
fakematch: 2026-12-25 (iteration 361): GetSample is an accessor of ours with one user, ~Stage (0x40ebc0): the member itself is 4 bytes off there, because the
original loads the sample before g_soundSystem. Game::Release and CarSounds are exact with and without it.
```

### SoundSource::flags [sound.h]

```text
0x5c: SOUND_CHANGED_* bits. volatile: every access in the original is its own load/op/store, even the
back-to-back group clears in Play3D/Update3D (one merged `and` otherwise) and every setter's |= (a memory-
operand `or` otherwise). One |= of two bits (SetVolume's 0x24) and a full-word copy and clear (Update3D, Reset)
rule out a bitfield struct.
```

### SoundSource::playing [sound.h]

```text
0x60: cleared by the Miles end-of-sample callbacks (OnSampleEnd/On3DSampleEnd, Miles thread). volatile: the
original keeps every store in place (Play's and Update3D's playing = 1 are not moved past later loads).
```

### SoundSystem::m_speechPriority [sound.h]

```text
0x258: guarded by m_lock, which PlayNextSpeech takes on the Miles thread. volatile: StopSpeech's clear stays
after the queue flush, before the unlock's push (a plain store is scheduled below it).
```

### SoundSystem::m_speechQueue [sound.h]

```text
A std::queue: 0x4985b0 stands directly behind the constructor, the place of the implicit ~queue (a ~deque is a template
member and comes behind the last function), and pop_front 0x49b000 and _Buyback 0x49b380 stand where queue::pop asks for them.
```

### Stage [stage.h]

```text
Full layout of Stage (0x2534 bytes; ctor 0x40c9b0, dtor 0x40ebc0). The destructible members and their order come
from the unwind maps of both functions (states 0-41 = members in declaration order); the member types are chosen so
that VC6 generates the same destruction code as the original: see ~Stage. Include this header first in
the Stage TUs; it hides the partial declaration in race.h.
```

### TrackList [stage.h]

```text
The game's intrusive list (0x14 bytes). A node with a user destructor is deleted through its scalar deleting
destructor (0x49ada0, list at 0x98); plain nodes go to operator delete (lists at 0xac, 0xc0).
```

### Stage::Roughness [stage.h]

```text
Name ours: Car::SetState, Car::PlaceAt and Car::UpdateWheelContact all copy the value through the FPU, as an accessor's value is.
```

## Notes moved from the source (2027-01-01)

### include/car.h, Car (0x45e480), file header

```
/* Car (0x45e480-0x464aaf): the complete layout of the object (0x1f30c bytes) as the
 * constructor 0x45e480 / destructor 0x461a40 see it. Map: analysis/range-45e480.md.
 *
 * Car declares EVERY member that the constructor's EH unwind table (handler 0x4db2a0, 78 member
 * states 0..0x4d) lists, as its real type, in construction order at its exact offset, so that
 *   - the member construction sequence and the unwind state numbers of the constructor, and
 *   - the member destruction sequence and the unwind table of the destructor (handler 0x4db7c1)
 * come out of the compiler as in the original.
 *
 * Rules for writers of other functions of this unit (the constructor, the three loaders):
 *   - Include order: "race.h" "net_session.h" "rallytrophy.h" "car.h" (this header includes
 *     them itself, and the headers of every member type, so it is self-contained).
 *   - Do not add data members with destructors: every embedded object below is one EH state, and
 *     the state numbers are checked against the original table (see the list in the .cpp).
 *   - Plain data between the EH members is `unkXXXX` BYTE padding or a named scalar; rename/split
 *     padding freely (keep the offsets: the typedef checks at the end of this file enforce them).
 *   - Types whose constructor/destructor is "empty" in the original (all of them fold to the shared
 *     0x490ad0 / 0x402c90 in the exe) are declared with empty user ctor/dtor
 *     (SceneTransform, Vec3, Quat): this produces the EH vector constructor iterator calls the original has.
 *   - Classes whose ctor/dtor are out of line in the original (cache objects, recorder, mesh list,
 *     the emitters, Wheel, SkidMarks, Drivetrain...) are only declared here, never defined inline.
 * Verified against the original: construction order = member order, 78 states (0x4e members
 * 0..0x4d), see the table above Car::~Car in src/car.cpp. */
```

### include/car.h, CarSpring::MinLength

```
    // The minimum length as an inline accessor: Car::PlaceAt's spring clamp reads it twice
    // (the original reloads suspMin for the clamped value: `fld top; fld ly; fsub st,st(1)` twice, which a plain re-read CSEs).
```

### include/car.h, Car::slotSound0 (Car::Car, 0x45e480)

```
    // 2026-12-24 (iteration 343): SoundSlots (a SoundSource and a SampleHolder* each), read as SoundSlots through Slot(). fakematch: with
    // SoundSlot members the implicit constructors are inline sites of Car::Car: 13621 bytes instead of 13705, and no choice of its other spellings meets the inline budget.
```

## Notes moved from the source (2027-01-01)

### include/sprite.h, SpriteColor and SpriteFlag

```
// The original's Sprite has an EH-destroyed member at 0x84 (unwind state between ambient and factorColor),
// not a base at 0 (ehcheck.py): the dword at 0x84 is this word-sized class with an (empty) destructor.
```

### include/vec2.h, CopyVector

```
// Member by member copy; the class has no operator= of its own (the implicit one copies both floats at once).
// LEAD (2026-12-28): as `__forceinline Vec2& operator=(const Vec2& o)` it serves every caller of CopyVector and LobbyScreen::Draw stays exact; SlotMenu::Frame
// then has 1 byte left (`[edi+eax]` of a string's end) and Stage::LoadConfig 6. As a plain inline member it is not expanded in Stage::LoadConfig.
inline void CopyVector(Vec2& d, const Vec2& s) { d.x = s.x; d.y = s.y; }
```

### include/scene_object.h, MatrixRow

```
// The vector part of one row of the 4x4 matrix. Not a Vec3: VC6 accepts Vec3 rows beside m[], but Vec3's own
// operator= then turns every matrix copy into a copy member by member, where the original copies 64 bytes as a block (measured: 21 functions
// differ, among them SceneNode::CopyFrom 0x4b2a10 and CarBody::UpdateInertia 0x41bed0).
// Empty constructor and destructor, as Vec3 has; the copy stays implicit, so a matrix copy is still one block copy. They leave no
// instructions, but VC6 numbers their temporaries, and ReflectionUpdater::Update 0x4b9d30 needs those numbers for the order of its sums.
```

### include/scene_object.h, SceneBounds::SetOriginSphere (CarLight::CarLight 0x46e8e0)

```
    // CarLight's culling sphere (0x46e8e0): both radii r around the origin, bit 1 cleared. An inline member keeps the
    // flags byte and z stores ahead of the vptr store; the ctor sets bit 0 with a plain `ownBounds.flags |= 1`
    // (exact; an Enable() member is not needed).
```

### include/scene_object.h, SceneSphere::Contains 0x414370

```
    // 0x414370: every caller of Stage::CollectNearSphere / CollectInSphere passes the SceneSphere it also stores as the
    // query's TriCollector::sphere (Car 0x4581f0, ViewManager 0x456b10, StageSign::Step 0x40a850), and 0x414370 reads it
    // as centre (+0 / +4 / +8) and radius (+0xc).
```

## Unwind states of the members of Car (2027-01-01)

The constructor's unwind table (handler 0x4db2a0) numbers the members in this order. It is the evidence for their order and types.
States that are not in the table belong to members whose comment did not name one.

| State | Offset | Member |
| --- | --- | --- |
| 0x00 | 0x28 | `Wheel wheel[4]` |
| 0x01 | 0xce8 | `CarSpring spring[4]` |
| 0x02 | 0xdb8 | `Drivetrain drivetrain` |
| 0x03 | 0xfac | `List<Sprite*> materials` |
| 0x04 | 0xfc0 | `List<Sprite*> materials2` |
| 0x05 | 0xfd4 | `List<Sprite*> savedMaterials` |
| 0x06 | 0xfe8 | `Vec3 steeringShake` |
| 0x07..0x12 | 0x1384 | twelve separate `Vec3` members, from `frameAcceleration` on |
| 0x13 | 0x1430 | `TriCollector placementQuery` |
| 0x14 | 0x1464 | `TriCollector nearbyQuery` |
| 0x15 | 0x1498 | `Quat savedOrientation` |
| 0x16 | 0x14a8 | `RawMatrix savedMatrix` |
| 0x17 | 0x14e8 | `Vec3 savedPosition` |
| 0x18 | 0x1500 | `RawMatrix tireSets[6]` |
| 0x19 | 0x1680 | `RawMatrix tyreSurface[30]` |
| 0x1a | 0x1e04 | `Vec3 hitNormal[4]` |
| 0x1b | 0x1e54 | `Vec3 contactNormal[4]` |
| 0x1c | 0x1e84 | `Vec3 contactPoint[4]` |
| 0x1d | 0x1ed0 | `Vec2 dashPos` |
| 0x1e | 0x1f30 | `SpringFollower trunkSpring` |
| 0x1f | 0x1f4c | `SpringFollower hoodSpring` |
| 0x20 | 0x1f70 | `RawMatrix hoodMatrix` |
| 0x21 | 0x1fb0 | `RawMatrix trunkMatrix` |
| 0x22 | 0x2030 | `Vec3 coDriverBodyPosition` |
| 0x23 | 0x203c | `Vec3 coDriverHeadPosition` |
| 0x24 | 0x205c | `Vec3 speedIndicatorAxis` |
| 0x25 | 0x2068 | `Vec3 rpmIndicatorAxis` |
| 0x2b | 0x20f0 | `ChunkList meshes` |
| 0x2c | 0x2100 | `WheelSpray spray` |
| 0x2d | 0x222c | `TyreSmoke tyreSmoke` |
| 0x2e | 0x2358 | `CarParticles dust` |
| 0x2f | 0x2488 | `CarSparks sparks` |
| 0x30 | 0x25e8 | `ExhaustSmoke exhaust` |
| 0x31 | 0x2748 | `SkidMarks skid[4]` |
| 0x32 | 0x1bcbc | `Vec2 unk1bcbc` |
| 0x33 | 0x1bcc4 | `std::vector<Sprite*> dirtMaterials` |
| 0x34 | 0x1bcd4 | `std::vector<Sprite*> reflectiveMaterials` |
| 0x35 | 0x1bd40 | `LightRec lightFrontLeft[3]` |
| 0x36 | 0x1bd94 | `LightRec lightFrontRight[3]` |
| 0x37 | 0x1bde8 | `LightRec lightRear[2]` |
| 0x38 | 0x1be20 | `LightRec lightBrake[2]` |
| 0x39 | 0x1be58 | `LightRec lightReverse[2]` |
| 0x3a | 0x1bed0 | `RecPool recorder` |
| 0x43 | 0x1c2b4 | `SoundLayer engineLayer[4]` |
| 0x44 | 0x1c4e4 | `SoundLayer exhaustLayer[4]` |
| 0x45 | 0x1c718 | `Vec3 engineLoc` |
| 0x46 | 0x1c724 | `Vec3 exhaustLoc` |
| 0x47 | 0x1c75c | `CarSnapshot snapshot[3]` |
| 0x48 | 0x1c914 | `DamageContact contacts[0x100]` |
| 0x49 | 0x1f160 | `PaceNoteQueue queue` |

## Header of include/game.h before 2027-01-01

Game (0x4303e0-0x437e9f): the 0x139894-byte front-end/game singleton g_game (0x56b0c8) that embeds every menu
screen. Map: analysis/range-4303e0.md. Nonpolymorphic. Members are declared in construction order: the ctor's
unwind states (0x4e7840) number them 0x00..0x18 (HudPoint scale and the rects vector have no ctor call but an
unwind entry).
Include after race.h, net_session.h, rallytrophy.h, menu_screen.h, service_menu.h, race_options_menu.h, network_options_menu.h,
menu_manager.h, lobby_screen.h, player_name_menu.h, slot_menu.h, replay_menu.h, track_select_menu.h and car.h. */

### BoundsNode

BoundsNode has no tag base: the original's unwind state 0 destroys the object at this+0 and state 1 the one at this+0xc,
i.e. the box corners min / max (empty destructor).

### TriCollector::hits

hits is a plain std::vector<Tri*>: the original's calls to the shared erase 0x484380 and fill insert come out of clear() in Reset()
and push_back() in Gather by the inline budget.

### TriCollector, the corners mn and mx

Vec3: PlaceAt and CollectNearbyGeometry are exact with it.

### TriCollector, the setters

The setters of a query, used by every function that fills one (UpdatePose, PlaceAt,
CollectNearbyGeometry, UpdateAnimal, StageSign::Step): the stores go through `this`, which gives the alias edges that place the `limit = 0x11` store as in the original.
Room for n triangles (the Car constructor); one inline level down, reserve stays a call (0x4bcf30) as in the original.

### TriCollector::Reserve, 0x4bcf30

Room for n triangles (the Car constructor); one inline level down, reserve stays a call (0x4bcf30) as in the original.

### TriCollector::Reset

Empties the query for the usual surface limit. The setter is a second inline site, which leaves clear() half of the
caller's share: too little for erase, which the original calls (0x484380) in Car::PlaceAt and ViewManager::UpdatePose.

### TriCollector::SetBox

Number by number (whole vectors make RainEffect::Update 3330 of 3324 bytes).

### UIRect, the corners

Two corners and inline getters: the inline budget they take in the menus' Frame functions is the original's.

### MenuLabel::SetText

Name ours; inferred from HighScoreMenu::Setup, whose five label rows need one inline call each.

### NetSession accessors

Inferred from LobbyScreen::Draw, which reads the settings through accessors (names ours).

### StageScene

StageScene is the object at Stage + 0x1a0 (0x19c bytes). Its inlined destructor ends Stage::~Stage (states 42-52):
the unwind map destroys empty-destructor members at 0x08, 0x0c, 0x18, 0x24, 0x30, 0x3c, 0x48, 0x50, 0x58, 0x68
and the std::string at 0x7c.

### Particle

Particle() {}                      // empty ctor/dtor: arrays go through the EH vector iterators (0x490ad0/0x402c90)

### Effect::SetTexture

fakematch: 2026-12-25 (iteration 363): the setter is ours and serves Car::AttachStage only; with `dust.texture = ...` and so on 26 bytes of it differ.

### CarParticles::color

Color color;                       // 0x12c: particle ARGB (empty dtor: gives the ctor a second EH state)

### Camera::NearPlane and Camera::FarPlane

The projection getters (Stage::RenderSky passes them to the device: fld / fstp argument copies, where a plain member read is an
integer move).

### Camera::Fov

The local keeps the returned value a float copy (the original's fld / fstp in ViewManager::UpdatePose, where it is assigned to a
variable). In Stage::RenderSky's arguments both forms give the same bytes, so the other two getters show nothing either way.

### CarSelectMenu::SelectedCar and SelectedAutomaticGears

The chosen car and its two-valued option, read by Game after Run. Inline accessors as in the original: with the members
themselves Game::StartRace 0x433220 is 860 instruction lines off and 0x433bc0 281.

### HighScoreMenu (include/high_score_menu.h)

HighScoreMenu (0x42c2b0-0x42e92f): a MenuScreen subclass embedded in the Game object at +0x1e9c (0x16c bytes,
vtable 0x4e1630 {0x42c360, Setup 0x42c400, Release 0x42c860, Slot3 0x4414c0}). It shows the high-score box
(data/menu/highscorebox.tga) and country flags. Map: analysis/range-4266c0.md module 4. Include after
race.h, rallytrophy.h and menu_screen.h (MenuScreen, MenuLabel, Game, Sprite). Members recovered from the
ctor (unwind 0x4e7420: base, items), the dtor (0x4e7450: base, items, toggle) and Setup.

### SpriteCell (include/player_name_menu.h)

One 64x32 pixel cell of the flag sheet (0x1c bytes): texture and UV corners. Implicit constructor 0x43db40 (vector
constructor of the two Vec2, empty ctor 0x490ad0 / dtor 0x402c90) and destructor 0x43db60.

### WrappedGlyphFont::SetColor (0x4243b0)

The plain-dword overload, folded with the one above (identical code): TrackSelectMenu::DrawDetails / DrawDescription push the
colour word to 0x4243b0 while the other callers build the ColorArg in the argument slot. It takes a Color and is an inline
member too: the linker folds inline functions only with each other, and the original has one copy.

### WrappedGlyphFont::color (include/glyph_font.h)

    Color color;                // 0x120 (empty dtor: an EH unwind state of the ctor 0x4a9520)

### ColModel element types (include/col_model.h)

The element types are TVert and Tri (include/tri_collector.h): their implicit constructor and destructor are the ones the array
new / delete of the original call (0x490ad0, 0x402c90).

### ColModel::centers

The centres are Vec3: both constructors allocate them with the eh vector constructor iterator (element size 0xc, ctor 0x490ad0 /
dtor 0x402c90, the folded empty Vec3() / ~Vec3()), ~ColModel 0x41b190 / FreeVerts 0x41b530 free them the same way, the box
constructor 0x41a890 copies a centre with Vec3's user operator= (x and y loaded ahead) and Transform 0x41b270 reads each as a
3-float point.

### ColHolder

Owns a collision model. 0x04 is a member with an empty destructor (EH state 0 of the constructors and of the destructor 0x41b990):
the constructors copy the collision mesh's bounds (MeshModel::bounds, the first 0x30 bytes of the mesh node) into it.
StageSign::Step 0x40a850 and Car::CollectNearbyGeometry / CollideWithCar read its corners min / max as the body's local box.

### X87Xform and the other asm blocks (include/x87_xform.h)

asm-kept: the original's hand-written x87 block: nine products, then fxch st(2); faddp st(5); faddp st(3); faddp st(1), the same instructions at 224 places
of the binary. VC6 compiles the plain C++ sums one at a time (faddp st(1) only; control compile 2026-12-24, iteration 344).

### The hit test of SlotMenu (include/slot_menu.h)

The hit test takes its point by value; the copy (0x424300) is out of line and the class has no destructor.

### StageSign::pos and StageSign::mat

The owner's pos/mat are Vec3 / SceneTransform: the original's unwind states 0/1 destroy the members at this+0 and
this+0xc with empty destructors (folded to 0x402c90).

### RainSpot (include/window_rain.h)

A vertex of the window mesh as Init records it (0x2c bytes, new[] with the empty ctor/dtor
folded to 0x490ad0/0x402c90).

### GraphicsMenu (include/graphics_menu.h)

GraphicsMenu (0x4295c0-0x42c2af): the graphics/detail options screen embedded in the menu manager at +0x2a8,
size 0x4a8, vtable 0x4e15b4 {0x429740, Setup 0x4298c0, Release 0x43ff80, Slot3 0x4414c0}. Map:
analysis/range-4266c0.md module 3. Include after race.h, rallytrophy.h and menu_screen.h (MenuScreen,
MenuLabel, Game). Member layout from the constructor/destructor and their unwind tables (FuncInfo 0x4e7090,
0x4e70f8: state 1 = title, states 2-9 = the eight label arrays).

### CarDrop (include/car_rain.h)

One drop (0x18 bytes, new[] with the empty ctor/dtor folded to 0x490ad0/0x402c90).

### CarRain, the nine matrix and vector members

Nine members with empty ctors/dtors: the nine unwind states of the ctor and dtor (separate
members, not arrays, which would use the vector iterators).

### List::~List

fakematch: 2026-12-24 (iteration 343): the same loop with Remove written out and the next node in a local; ~Car 0x461a40 is exact only with it
(else 2285 of 2276 bytes, 373 differ), the other destructors with a list only without: they read m_head again after each node, ~Car does not.

### FrustumPlane

One clip plane (normal and distance, 0x10 bytes). The ViewFrustum constructor / destructor (0x4653f0 / 0x465460,
src/car_mirror.cpp) run the EH vector iterators over the two 6-plane arrays with the shared empty constructor /
destructor 0x490ad0 / 0x402c90, so the plane is a class with an empty constructor and destructor.

### ViewFrustum constructor and destructor

Both written out: they stand behind the ctype guard of src/car_mirror.cpp, where VC6 puts explicit inline members.

### SoundLayer constructor and destructor

Written out: both stand behind the ctype guard of src/car.cpp, where VC6 puts explicit inline members.

### StageCell

The centre is a base: as a member `Vec3 origin` Stage::Stage has too large an inline budget (8683 of 8656 bytes).

### SampleHolder

Holder of one sound sample, released through g_soundSystem (0x40c6f0 ctor, 0x40c700 dtor).
8 bytes each (the original destroys members at +4, +0xc, +0x14, +0x1c, +0x24).

### RainSplash

One rain splash on the ground (0x34 bytes; ctor 0x490ad0 is empty).
struct RainSplash {
    RainSplash() {}                    // empty ctor/dtor: the array goes through the EH vector iterators

### CameraPreset

One of the nine camera presets (0x20 bytes) filled from data/settings/camera.txt by 0x457b10. The empty
constructor and destructor give the array its EH vector constructor/destructor iterators (folded 0x490ad0/0x402c90).

### CameraTable

The preset table (0x508ca8, 9 x 0x20 bytes). A static data member: its guarded destructor registration (guard bit 0
of the byte at 0x508ca4) differs from a file-scope array's.

### g_hoodCameraLookAt (0x508c98)

The Vec3 {0, -0.1, 10} the ViewManager constructor stores into three globals on every construction; the loader
0x457b10 overwrites them with the Camera7 vector.
Its empty constructor and destructor are the static initialiser 0x456450 behind the preset table's.

### DebugOverlay

Zeroed 0x1f8-byte table (global at 0x56aeb0, ctor 0x403190, empty out-of-line dtor 0x48e660).
The debug overlay of RaceSession::RaceLoop 0x493650: the race loop calls 0x48e660, 0x4031e0 (with the race's text renderer)
and 0x48e660 again with `mov ecx, 0x56aeb0`, so both are thiscall members of this object, empty in this build; 0x4031e0
follows the constructor in its TU (src/debug_overlay.cpp).

### GameSettingsMenu (include/game_settings_menu.h)

Map: analysis/range-4266c0.md module 2. Members from the ctor 0x427630 and its unwind table: three MenuLabel arrays
(eh vector ctor 0x4c11f4 with MenuLabel ctor/dtor 0x430700/0x430720). Include after race.h, net_session.h,

### LoadGameMenu (include/load_game_menu.h)

Members from the ctor (labels: the only unwind state of FuncInfo 0x4e7670) and the record reads of 0x42ec70 /
0x42f5c0 (kind at +0x1a8, remaining at +0x1cc). Include after race.h, rallytrophy.h, menu_screen.h (MenuScreen,

### SpriteQuad constructor and destructor

Written out: 0x4a94c0 stands behind the ctype guard of src/loading_screen.cpp, where VC6 puts explicit inline members.

### MeshSet

Interpolated mesh set (0x20 bytes): ctor 0x401c10, dtor 0x401c30, loader 0x401cf0, Interp 0x4021b0.
Its key points are Vec3 (12 bytes, empty destructor 0x402c90): MeshSet::Load allocates them with `new Vec3[frames]` and copies
vertex positions / normals with Vec3::operator=.

### include/effect_tables.h: EffectTables

Shared sprite tables of the particle effects (0x478be0-0x478e7f). Only
src/effect.cpp and the emitters that read the tables include this: the
six static data members consume _$E/_$S numbers in the including
translation unit, so car_particles.h must not declare them. Include after
race.h and car_particles.h. They are static members (not plain globals)
because their destructor thunks carry guard bits, which only static data
members of a class produce. The owning class is unknown; Effect::InitTables
(0x478f50) fills them.

### include/stage_base.h: TrackMatrix

The matrix of a TrackPoint, a point of the recorded track (Stage::trackPoints, written by AddPoint).
The matrix is the SceneTransform with an element-wise copy constructor and a block assignment:
std::vector<TrackPoint>::insert (0x416a40) differs with a plain SceneTransform.

### include/car_render.h: ReflectionUpdater

The ReflectionUpdater of the reflection coordinates works on the chunk list Car::meshes at Car+0x20f0 (both are a vector of pointers).
The camera is the view that RaceMode::UpdateCarLighting and UpdateCarLightingExcept pass down through Car::UpdateLighting.

### include/draw_context.h: DrawContext, members 0x174 to 0x188

Destructible members (EH states 5-7 in the constructor): the original destroys those at 0x174, 0x178 and 0x188.

### include/light.h: Light

Light hierarchy (SceneNode + 0x54 bytes, vtables 0x4e2a28 / 0x4e2a4c / 0x4e2a70): from 0x124 on the kind and the fields of a D3DLIGHT8.
Three members with empty destructors (unwind states 1-3 of the ctor: this+0x128, +0x138, +0x148).

### include/light.h: Light::~Light (0x4ba5f0)

Inline: 0x4ba5f0 stands behind the guard of light.cpp, and the three vtables share one deleting destructor (0x4ba600).

### include/animal_path.h: PathPoint::PathPoint

2026-12-15 (iteration 228): fakematch: __forceinline default ctor. With the full Stage (include/stage.h, vector<AnimalPath> member) in the TU, VC6 calls
PathPoint::PathPoint() out of line for AnimalPath::b in Stage::LoadAnimal (1287 bytes, 674 differing); the plain `PathPoint() {}` was inlined before.

### include/x87_cross.h: CrossInto

asm-kept: the original's hand-written x87 block: six products, then fxch st(2); fsubp st(5); fsubp st(3); fsubp st(1), the same instructions at 57 places
of the binary, and no fsubp st(5) anywhere else in it. VC6 compiles the plain C++ differences one at a time (fsubp st(1) only; control compile 2026-12-24, iteration 344).

### include/editor_note_icons.h: pace-note editor tables

(static variables with an initialiser stay in the object file, used or not). The names are ours.

### include/editor_note_icons.h: PaceNoteIcon

LEAD (2026-12-25, iteration 355): the layout is that of the Vec2, but the table is constant data: a class with constructors cannot be initialised with braces.

### include/color.h: Color

An ARGB colour with an (empty) destructor; its unwind entry calls the
folded empty function at 0x402c90.

### include/color.h: Color::operator=

User-written copy assignment: RaceSession::RaceLoop copies the fog colour through a reference (schedule).

### include/dot_product.h: dot product functions

The dot product as a function of two vectors. The three differ only in the order of their sums, which the original's code shows (the x87
sums are not re-ordered across the functions); Vec3::Dot is the fourth form, with its result converted to float.

### include/dot_product.h: DotZYX

fakematch: 2026-12-25 (iteration 361): __forceinline: as plain inline 1009 bytes of ParallelShadow::Prepare and 707 of RasteriseObject differ. Forced
inline, VC6 regroups the sum to (x + z) + y in Prepare and keeps (z + y) + x in RasteriseObject, as the original in both.

### include/draw_queue.h: DrawQueue

The queue g_drawQueue (0x57bda0).
opaque is sorted by DrawCompare before it is drawn; drawLast is drawn by FlushDrawLast (ModelObject::Draw pushes the chunks without a copy).

### include/draw_queue.h: DrawQueue::~DrawQueue (0x4b85c0)

Written out: it stands behind the ctype guard of src/draw_context.cpp, where VC6 puts explicit inline members.

### include/shared_tri_collector.h: SharedTriCollector

The shared query object at 0x508298: a static data member (guarded destructor), defined in src/stage_sign.cpp. The original's
$E19 0x40a640 calls its constructor out of line (0x40b0f0: the vector's three zero words, limit = 0x11, i.e. TriCollector's
inline constructor, which VC6 does not expand in a dynamic initialiser) and the atexit destructor 0x40a660 jumps to the shared
out-of-line ~vector 0x401bb0.

### include/game_state.h: game state accessors

The mode of the running game as the race screens read it. Include after rallytrophy.h.
The accessors are inferred, as those of include/input_state.h. Each one is an inline call site in VC6's inline budget: with them RaceMode::StageEndMenu
(0x48cf80), RaceSession::Run (0x4921d0) and RunAttract (0x492e40) call the std::string members the original calls, without them the members are expanded.
The names are ours.

### include/input_state.h: input state accessors

The mouse, keyboard and quit state as the screen loops read and clear it. Include after rallytrophy.h and menu_screen.h.
Inferred. Each accessor is an inline call site in VC6's inline budget: with them SlotMenu::Frame (0x44ed90)
is exact with plain std::string, without them the budget reaches further into the string operations than in the original. The state
is static data of the input classes (MouseInput's cursor has the guarded destructor of a static member, src/input_mouse.cpp), so the
accessors were probably theirs; they are free functions here because rallytrophy.h carries symbol-count ties. The names are ours.

### include/stage_animator.h: StageAnimator

Stage animator base. The constructor 0x4bb130 stores the vtable 0x4e1fb4 (slot 0 the scalar deleting destructor
0x46fe90, whose body 0x46fe80 sits out of line; slot 1 _purecall) and -1 at +4; TexScroller (0x4764c0) and
WaterAnimator (0x46fa80) derive from it, and nothing else uses the vtable.

### include/mouse_cursor.h: MouseState

The mouse cursor in window pixels, 0x57ba00: written by the mouse hook and by MouseInput::SetPosition (src/input_mouse.cpp), read by the menus.
In the original it is a static member of MouseInput (rallytrophy.h). It has a holder and a header of its own because every declaration of a static member
advances VC6's `_$E` / `_$S` counter: only the files that use the cursor include this.

### include/config_type.h: ConfigType

The names are ours. A header of its own: in rallytrophy.h the enumerators would move the symbol-count ties of many files.

### include/hit_rects.h: ADD_HIT_RECT

Two statements without braces: the nine functions that use it are exact only without a block around them (its nodes count in the inline budget).

### include/editor_stage_icons.h: pace-note editor tables

(static variables with an initialiser stay in the object file, used or not). The names are ours.

### include/font_pen.h: FontPen

Where the last printed line of a WrappedGlyphFont ended (unscaled x, base y). Defined in src/glyph_font.cpp, read by
GetDefaultPoint (0x439080). A header of its own: a static member renumbers the _$E symbols of every includer.
Vec2 must be complete where this is included (race.h or vec2.h). The class name is ours.

### include/menu_point.h: MenuPoint

A 2D point with an empty inline constructor and no destructor: the two in TrackSelectMenu and in CarSelectMenu take an inline site each in its constructor
(the budget then leaves the first string's _Tidy a call) but have no unwind state in the original. Its real name is not known.

### include/load_progress.h: LoadSpan

Progress-bar spans of the stage loader (static initialisers at 0x40c780-0x40c960): the loading bar value of a
phase is `fraction * span + start`.

### include/quad_vertex.h: SetQuadVertex

The normal is set through Vec3::Set, which gives the loops over the vertices one induction pointer per field.

### include/bitmap_ops.h: BitmapOps::Resize (0x4ac920)

parameters unsigned (the div / jb code).

### include/model_file_records.h: ModelPartRecord

The record holds a std::string, Vec3s and a SceneTransform: their constructors are the inline sites that
make its own constructor call _Tidy.

### include/pace_note_queue.h: PaceNoteQueue::~PaceNoteQueue (0x4649f0)

Written out: it stands behind the ctype guard of src/car.cpp, where VC6 puts explicit inline members.

### include/text_colors.h: TextColors

The colours of the menu and standings texts (src/menu_screen.cpp). Static members of one class: their guard bits share
two bytes (0x508be4), and every unit that includes this header counts ten more generated `_$E` / `_$S` names.

### include/debug_log.h: DEBUG_LOG

The game's printf-style debug logger (0x470cf0 in the 1.00 build). The 1.01 release build compiles every call out,
but the dead statements still count in VC6's inlining decisions, so they are kept where 1.00 shows them
(tools/v100log.py lists the sites and format strings). The macro spelling is a guess: `if (1) {} else` matched
LoadSample where `1 ? (void)0 :` and `if (0)` did not.
extern "C": VC6 takes such a function as one that does not throw. Stage::AddSplit shows that the release build's statement has that property: the
calls give the function an exception frame in 1.00, and 1.01 has none (as a C++ function 641 bytes differ).

### include/car_mirror.h: rear-view mirror

Rear-view mirror (0x464ab0-0x4653ef, stub 0x4653c0; ViewFrustum ctor/dtor 0x4653f0/0x465460).

### include/game_mode_menu.h: GameModeMenu

GameModeMenu (0x4266c0-0x4275ff): the 0x20-byte menu screen embedded at Game+0x2dd4 (vtable 0x4e1548). It adds no

### include/sprite.h, color.h, color_f.h: one model of the color types? (2027-01-01)

Question: does one set of color types and setters make the inline-budget tags of LoadConfig, BuildFrontEnd, InitEnvironment, RunConfirmDialog and the
car functions exact in plain form? No. Two things contradict each other:

- Game::BuildFrontEnd and Game::CreateUiResources have the same text per sprite, but the first needs a setter without cost and the second a charged one.
- Stage::LoadConfig needs its two color stores expanded without cost. Sprite::SetColor or any plain inline setter gives 8540 bytes there instead of 8628.

Window of the caller's node count (difference to the present source) in which every inline decision is right, with one setter call per color:

| function | setter without cost | Sprite::SetColor (49 nodes) |
|---|---|---|
| BinkVideo constructor | -119..115 | -119..115 |
| Car::Car | none | -10..13 |
| Car::LoadTextures | -319..-142 | -1..40 |
| CarSelectMenu::LoadCars | -1..45 | -1..45 |
| Game::BuildFrontEnd | -6..27 | 337..370 |
| Game::CreateUiResources | -396..-50 | -200..146 |
| HighScoreMenu::Setup | -16..6 | -16..6 |
| LoadScreen::Init | -400..87 | -400..87 |
| ReadMaterial | -158..-61 | -60..37 |
| Stage::LoadConfig | -6..121 | 43..170 |
| Stage::InitEnvironment | -89..-72 | -6..26 |
| TrackSelectMenu::Setup | -1..29 | -1..29 |

No limit: SetTransparent, LoadOverlays, ParallelShadow::Create, LoadingScreen, SnowFall, WindowRain, LoadEffect, InitDefaults.
The table is a simulation from c2's inline trace (RaceMode's constructor: -400..16 without cost). Sizes that were compiled are named as bytes.

- A second inline site per color (a conversion to `float*`, or a constructor and an operator=) does not fit: HighScoreMenu::Setup would need 99 to 121
  nodes more, LoadCars 221 to 268, and TrackSelectMenu::Setup has no solution. So a sprite's color is set by one call with five arguments.
- A member Set of 53 or 61 nodes would need more nodes in LoadTextures (25 for 53) and InitEnvironment (2 for 53). Sprite::SetColor as it stands fits all but BuildFrontEnd.

What followed from it:

- Sprite has one layout. SpriteColor has no conversion operators, its users write `.v`, and textureFactor is a Color instead of SpriteFlag or int
  (the car code writes its alpha byte, `m->textureFactor.a`). SPRITE_EH_LAYOUT is gone. The old declarations:

```cpp
#ifdef SPRITE_EH_LAYOUT
// Four floats (color or rectangle), indexable and copied as a 16-byte struct.
struct SpriteColor {
    SpriteColor() {}                   // the empty constructor and destructor must stay for the match
    ~SpriteColor() {}
    operator float*() { return v; }
    operator const float*() const { return v; }
    operator volatile float*() volatile { return v; }
    float v[4];
};
// The original's Sprite has a member with a destructor at 0x84; this class stands for it.
struct SpriteFlag { SpriteFlag() {} ~SpriteFlag() {} int v; };
#endif
// all other files: float diffuse[4], specular[4], emissive[4], ambient[4], factorColor[4]; int textureFactor;
```

- LoadingScreen has one layout too (include/loading_screen.h, included by race.h). rallytrophy.h had an opaque one of 0x48 bytes for the files without
  LOADING_SCREEN_FULL_LAYOUT and keeps a forward declaration.
- Groups of four stores to one color became Sprite::SetColor in NetRace, RaceSession, PlayerNameMenu, RainEffect and Sky. NetRace::NetRace needs it:
  with `.v[i]` stores it is 500 bytes instead of 491.
- color.h spells its types `unsigned long` and `unsigned char`, because sprite.h is also included before windows.h.

LEAD (2027-01-01): ColorF with forced members for particleColor and interiorWindowColor, see unk_411170.md, 0x411600. light.h's SceneColor is then a subset of ColorF.

## ColorF, 2027-01-02

One class for SpriteColor (sprite.h), SceneColor (light.h), RawVec4 (car_render.h), ConfigVector4 (rallytrophy.h) and the ColorF of SetClearColor. The casts `(RawVec4&)factorColor` are gone.
Its constructor without arguments is __forceinline: as plain inline Stage::Stage is 8686 bytes long instead of 8656. `reset` moved from Stage to StageScene (see unk_411170.md).
light.h, 2027-01-02: two functions show Light::SetIntensity, but it keeps its tag, because a local or a chained assignment gives fld/fstp too: with a plain store Car::AttachStage differs in
20 bytes and Car::Car is 13821 bytes long instead of 13705. Both load the value with fld/fstp.

## Sprite::SetColor and ColorF::Set (include/sprite.h, include/color_f.h), 2027-01-02

The static `Sprite::SetColor(float* c, r, g, b, a)` is gone; its 128 calls are `color.Set(r, g, b, a)`. ColorF::Set is inline without cost for the budget, SetColor cost 49 nodes at each call.
With Set everywhere four functions differed, each because its text had too many inline nodes: Car::LoadTextures (car.md), Game::CreateUiResources (game.md), ModelFile::ReadMaterial
(model_file.md), Stage::InitEnvironment (stage.md). With Set as an inline function that counts, Stage::LoadConfig, InitEnvironment, LoadTextures and Game::BuildFrontEnd differ.
An array member indexed with a constant costs 2 nodes more at each use than a member with its own name.
`Sprite::SetTexture` is gone as well. Each of the two removals changes the symbol count: Stage::LoadConfig has 6 differing bytes at the same size (3 with either alone).
With 11, 22 or 27 more declarations in front of it, it is exact.
## 2027-01-02: one matrix class and one row class

Merged, all functions exact except the symbol-count tie of Stage::LoadConfig:

- MatrixRow (three floats and a loose `w0` to `w3`) and Vec4 of sky.h are one class Vec4 (include/scene_object.h). SceneTransform is a union of `float m[16]` and
  four Vec4 rows. The older finding that rows with the fourth float change Car::Car and SnowFall no longer holds. Evidence for rows with a constructor: the
  static matrices of parallel_shadow.cpp and sky.cpp call an out-of-line empty constructor (0x490ad0) from their initializers, static Vec3 objects do not. With a
  bare `float m[16]` those initializers are empty. ReadModelMatrix (0x4af500) calls the same constructor; the class ModelReadMatrix is gone.
- SceneTransform has a copy constructor that copies number by number. It replaces PreviousCameraMatrix (car_debris.cpp) and the copy constructor of TrackMatrix.
  An assignment stays a block copy. TrackPoint has its own operator= in place of TrackMatrix; without it vector<TrackPoint>::insert 0x416a40 is 714 bytes, not 756.
- Vec3Slot is Vec3 (Spline 0x4a7f30 is a member of Vec3).
- BasisMatrix stays for its static member only: a static member in SceneTransform moves the `_$E` numbers of every file. Its constructor is plain.

Not merged: RawVec3 (unwind states of ~Car), PathPoint (vector<AnimalPath>::insert 766 bytes instead of 818 with Vec3), TrackMatrix's user-written operator= returning a
reference in SceneTransform (13 functions differ).

Lead: `void operator=(const SceneTransform& o) { memcpy(m, o.m, sizeof(m)); }`. SceneNode::CopyFrom is exact with it, also with `ownBounds = source.ownBounds;`. CarRain::Render is
exact with no reference and no local for the three parts (`liveBody = bodyObject->world;`, `if (hoodObject != 0)`, `if (trunkObject != 0)`). TrackPoint needs no operator=. But Car::Car is 13534 bytes (110 lines
off with stricmp in place of IsNamed, of 1,024 combinations of its setters), ProcessContacts 24 bytes off (104 without the references `local`), PhysicsStep 6, CarSparks::Render 4 and
CityLight::CityLight 2, all but Car::Car and ProcessContacts in the operand order of one sum. Not adopted.

rallytrophy.h, 2027-01-02: the renderer plugin loader and the command line moved to headers of their own (render_plugin_loader.h, command_line.h), g_registryKey to
registry.h. Each has two to four users. With that Stage::LoadConfig (0x411600) and SetupDlgProc (0x4a2440) have the original's symbol numbers again after
the merge of the color and matrix classes. SaveGame::LoadSlot (0x44d6a0) is exact without the second include of <string>, and the nine menu headers that had
to stand behind it are at the top of save_game.cpp now.
## Vec3::operator= as `__forceinline`, 2027-01-02 (not adopted)

With the forced assignment five functions are exact in plainer text: ReadBlock 0x4b0a30 with `blocks.push_back(object)`, vector<AnimalPath>::insert 0x417ee0 with two plain Vec3 (no PathPoint), UpdateAnimal
0x417540 with TriCollector::Reset, SetSphere and SetBox, ReadMeshChunk 0x4b13c0 with a whole-vector box setter, CollectNearbyGeometry 0x4581f0 with the box setter and ExtendAxis as a macro.

Against it: Car::Car 0x45e480, Stage::Stage 0x40c9b0 and UploadVertices 0x4ae4b0 are exact with the plain inline operator and differ with the forced one (8761, 1176 and 774 bytes).

- UploadVertices, replayed from its trace: its decisions need the four copies charged, 41 to 60 nodes each (the operator has 57), or two copies of 57 to 114. With forced copies no caller size from 500 to 1099
  gives them. About 1,400 spellings of the function with the forced operator: 774 bytes at best.
- Stage::Stage and Car::Car: no caller size near theirs gives the original's decisions either.
- Other bodies of the plain operator: returning void (54 nodes) Stage::Stage 162 bytes and Car::Car 8769; through Set (47 or 50 nodes) 22 functions in six files differ.

So the operator is plain inline with 57 nodes, and the functions in the first paragraph need another explanation.
CityLight::CityLight 2, all but Car::Car and ProcessContacts in the operand order of one sum. Not adopted (adopted later, see "SceneTransform::operator=" below).

## 2027-01-02: SceneTransform::operator=

`void operator=(const SceneTransform& o) { memcpy(m, o.m, sizeof(m)); }` in include/scene_object.h replaces the implicit block copy. The copied matrix is a reference parameter,
a value with a number of its own; that is what the one-use references in the callers had given.
- `memcpy(m, o.m, 64)`, `memcpy(this, &o, 64)` and the like are one code. With `return *this` SceneNode::CopyFrom differs in 39 bytes, CarRain::Render in 34, CityLight::CityLight in 6;
  returning `o` breaks the last two; a parameter by value is far off.
- TrackPoint (include/stage_base.h) has no operator= of its own any more: vector<TrackPoint>::insert 0x416a40 is exact with the implicit one.
- ParallelShadow::Prepare 0x470940 keeps its masked operands (tools/reloccheck.py) only with the caster material set through ColorF::Set and the four products of `emissive` together;
  with the stores spread, as before, the component order of the rows of g_shadowView is another one (18 findings), although match.py says MATCH.
- Changed for it: CarRain::Render, ProcessContacts, CarSparks::Render, CityLight::CityLight, Car::Car, PhysicsStep (see their files).

## 2027-01-02: members of Car in place of arrays

`setup[5]`, `flare[4]`, `windowEffect[2]`, `glow[8]`, `crashSample[7]` and the pairs `slotSound0`, `slotSurface0` to 4 are now `tyreSetup` to `steeringSetup`, `frontFlare` to `reverseFlare`,
`windowEffect` and `windowEffectOutside`, `glowBrakeLeft`, `glowBrakeRight`, `glowFrontLeft[3]`, `glowFrontRight[3]`, `windowSmashSample[2]`, `lightSmashSample`, `hardCrashSample[2]`,
`softCrashSample[2]` and five SoundSlot members `slot0` to `slot4`. The layout is the same. An array member with a constant index costs two more inline nodes than a named member, and
Car::Car needs the smaller count of each (see car.md). Sprite::SetEffect, CarLight::SetMirror and CarLight::SetTexture had no user left and are gone.

rallytrophy.h, 2027-01-02: the keyboard, the mouse, the opaque view of the controllers and the key states moved to input.h (28 files use them), the product key to
product_key.h (three files), GetDefaultPoint from race.h to hud_pair.h (defined in ui_rect.cpp, used by menu_screen.cpp). With that Stage::LoadConfig (0x411600) and
SetupDlgProc (0x4a2440) are exact after the named members of Car and the operator= of SceneTransform. In font_pen.h GetDefaultPoint changes the numbers of the
static initializers of menu_screen.cpp. Names that LoadConfig sees less: input 34, controllers 15, product key 3, network session 2, GetDefaultPoint 1.

### WrappedGlyphFont::SetWrap (include/glyph_font.h), 2027-01-02

New, for ShowCountryVideo 0x4526e0. TrackSelectMenu::DrawDescription 0x4450e0 uses it too and is exact with and without it. ServiceMenu::DrawTune 0x449860 is
353 bytes off with it, and exact with the members or with two single setters. Two single setters fit all three callers, but then Stage::LoadConfig 0x411600
differs in 3 bytes. That is a tie in the number of symbols: two bare declarations in their place give 6 differing bytes, no member or one member with both arguments 0.

~List, 2027-01-02: five plain loops for ~Car 0x461a40 give 377 differing bytes, RemoveHead 351, a local for the next node with Remove 416. The tag stays.

## Point3 (include/vec3.h), 2027-01-02

SceneBounds min, max and center and AnimalPath a and b are Point3: a Vec3 whose constructor and assignment are `__forceinline`. It replaces PathPoint (include/animal_path.h), which only AnimalPath used.
The plainest text of these functions is exact with it, and is not with Vec3 (assignment plain inline, 57 nodes charged):
ModelFile::ReadBlock 0x4b0a30, ModelObject::UpdateBounds 0x4a6e50, ModelFile::ReadMeshChunk 0x4b13c0, vector<AnimalPath>::insert 0x417ee0. CityLight::CityLight 0x46eec0 follows with SetOriginSphere.
Without the assignment from Vec3 the files do not compile; without the one from Point3, ReadBlock, both UpdateBounds (0x4a6e50, 0x4b2d50) and insert differ. That the original had such a class is not proved.
The assignment stays plain in Vec3: with it forced there, Car::Car, Stage::Stage, UploadVertices, ReadBatch and others differ. TriCollector's mn and mx as Point3 break TriCollector::Walk 0x418760 (251 bytes).
SceneBounds: its operator= and destructor were the implicit ones spelled out and are gone. New members: SetBox (ReadMeshChunk) and Enable (UpdateBounds 0x4a6e50, CityLight and ReadMeshChunk; with
`flags |=` the first differs in 118 bytes and the second in 30).

## Three ties after the header changes of 2027-01-02

Point3 and the other new members moved the symbol numbers, and Stage::LoadConfig 0x411600 (9 bytes), SaveGame::LoadSlot 0x44d6a0 and SnowFall::SnowFall 0x474c50 (4 bytes) differed in turn.
Nothing was added to settle them. Declarations left the large headers for small ones of their own:

- time_format.h: FormatTime and FormatTimeDelta (were in race.h).
- standings.h: g_sortedPlayers and g_sortedPlayerCount (race.h).
- race_loop_time.h: g_raceLoopTime (race.h).
- cpu_gaps.h: the three g_cpuGaps values (race.h).
- application_guid.h: g_applicationGuid (net_session.h; src/controller_input.cpp declared it a second time).
- g_rallyInfoKeys is no longer declared in service_menu.h; only src/service_menu.cpp uses it.

Which groups moved was chosen with the ties in view: LoadConfig is exact with 9 names fewer, and LoadSlot fails in a band of 7 positions. This is no evidence of how the original divided its headers.
SetBox has one user and a tag of its own.
