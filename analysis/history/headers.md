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
