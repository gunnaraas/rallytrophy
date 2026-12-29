# The big objects and how long they live

Who makes, owns and deletes the main objects, their class hierarchies, the global variables, and the shared pools and caches. Which file belongs to which part is in [modules.md](modules.md). The order of the calls in a frame is in
[main-loop.md](../behaviour/main-loop.md).

"Owns" means: its destructor (or the function named) deletes the object. Most owning pointers are plain pointers; there is no reference counting except for sound samples and textures (see [Pools and caches](#pools-and-caches)).

## Lifetimes at a glance

```text
program      CommandLine, RenderPluginLoader, RenderDevice, SoundSystem, KeyboardInput, MouseInput,
             ControllerInput, NetSession, texts, ParticlePool
 `- game     Game with its screens, RecordTable, RaceSession, fonts, menu sounds, caches
     |- menu shown      background film, menu sprites, contents of most screens
     `- championship    the race mode, its Players and their Cars
         |- service     contents of the service screen
         `- stage       Stage, ViewManager, DrawContext, CarInput, speech samples
```

A championship, a single stage, a network session and a replay all use the same nesting. The front end is **not** alive during a stage: it is freed before and built again after each one.

## Program: `WinMain`

[`WinMain`](../../src/winmain.cpp) makes the subsystems. They are global pointers, and `ShutdownSubsystems` deletes them.

| Object | Made in | Deleted in |
|---|---|---|
| `CommandLine` | `WinMain` | end of `WinMain` |
| `RenderPluginLoader`, `SoundSystem` | `RunSetup`, before the setup dialog, which lists their devices | `ShutdownSubsystems` |
| `RenderDevice` | the renderer DLL; `OpenWindowAndCreateSubsystems` takes the chosen one | `ShutdownSubsystems` calls `Release`; the object belongs to the DLL |
| data of the 24 shader files | `LoadShaderFile` | `ShutdownSubsystems` |
| `KeyboardInput`, `MouseInput`, `ControllerInput`, `NetSession` | `OpenWindowAndCreateSubsystems` | `ShutdownSubsystems` |
| `Game` | `RunGameFlow` | `RunGameFlow` |

`ShutdownSubsystems` works in this order: shader data, keyboard, mouse, controller, sound, renderer, renderer DLL, network session, texts, directories of the archives. It also runs when an exception leaves the game: `WinMain` catches it, shuts down and
throws it again to an outer handler that shows the message.

`KeyboardInput` and `MouseInput` have no state in the object: they install a hook, and the state is in global variables. A counter lets several objects share one hook.

## `Game`

[`Game`](../../src/game.cpp) is one object of 0x139894 bytes ([game.h](../../include/game.h)). Its constructor stores it in `g_game`. Most of its parts are members, not pointers, so they live as long as it does:

- the screens `service`, `gameSettings`, `lobby`, `playerName`, `highScores`, `slots`, `loadGame`, `replays`, `gameModes`, `menu`, `trackSelect`, `carSelect`;
- `records` (`RecordTable`) and `session` (`RaceSession`);
- four `SoundSource` objects for the clicks of the menus;
- the caches `textures1`, `textures2` and `models`.

It owns through pointers: `save` (`SaveGame`) and `replayStore` (`ReplayFiles`), both from the constructor, and `remoteRecords`, a second `RecordTable` that exists only with the command-line switch `/s`.

A screen object is always there; its **contents** (sprites, rectangles) come with `Setup` and go with `Release`:

| Contents | Made | Freed |
|---|---|---|
| five fonts (`WrappedGlyphFont`) | `Game::CreateTextRenderers`, once | `Game::DeleteTextRenderers`, at the end |
| sprites used in menus and races, track and car screens | `Game::CreateUiResources`, once | `Game::ReleaseMenus`, at the end |
| background, cursor, film, the other screens | `Game::BuildFrontEnd`, at the start and after every stage | `Game::ReleaseFrontEnd`, before every stage |
| service screen | before each visit | after it |

In a network game `BuildFrontEnd` leaves out the screens that only an offline game uses. More about the screens: [menu-setup-lifetimes.md](../analysis/menu-setup-lifetimes.md).

## Race modes and players

A race mode is a **local variable** of the function of `Game` that starts the race:

| Function | Mode | Used for |
|---|---|---|
| `Game::StartRace` | `GhostRace` | rally: championship, single rally, single stage, time trial |
| `Game::RunArcade` | `SingleRace` | arcade race against computer drivers |
| `Game::RunNetworkGame` | `NetRace` | network game |
| `Game::RunReplays` | `ReplayRace` | replays |

It lives over all stages until the function returns. Then the caller, `Game::Run`, empties the caches. `Game::RunNetworkGame` is not called from there and empties them itself at its end. Every constructor puts the mode into `g_race.netRace`. In spite of its name and type that pointer holds any of the four modes; other code uses it for members of the base class.

[`RaceMode`](../../src/race_mode.cpp) owns its players, the stage, the ghost player, and the sprites of the race screen. `~RaceMode` deletes them all. A `NetRace` deletes its players itself, under its lock. A player who leaves is
put into a list by `NetRace::RemovePlayer` and deleted later.

`Game::RunDemo` breaks the rule: it adds a `Player` on the stack to a race that will `delete` its players. The function cannot be reached (see [menus.md](../behaviour/menus.md)), so this has no effect.

A [`Player`](../../src/player.cpp) is one of four kinds (`kind`):

| `kind` | Who | Has a car | Extra |
|---:|---|---|---|
| 0 | human, on this computer or another | yes | |
| 1 | computer driver on the track (arcade) | yes | |
| 2 | ghost | yes, transparent | |
| 3 | computer opponent of a rally | no | `aiTable`: 50 numbers from which its times are computed, see [career.md](../behaviour/career.md) |

`Player::CreateCar` makes the `Car`, once; the player owns it. In an arcade race that is not a network game it also makes an `AIDriver` for **every** player with a car, the human too. Players and cars stay from stage to stage;
`Car::AttachStage` connects the car to the new stage.

## `RaceSession`: one stage

[`RaceSession::Run`](../../src/race_session.cpp) makes everything that lives for one stage, and deletes it at its end:

1. `LoadScreen` with the progress bar, deleted as soon as the loading is done;
2. `ViewManager` (the camera) and `DrawContext` (the list of what is drawn);
3. `RaceMode::CreateStage`: `new Stage`, then the cars that do not exist yet, then `Car::AttachStage` for all;
4. upload of the textures and buffers of the stage and of the shared caches; the speech samples 0x20 to 0x43;
5. `CarInput`;
6. `RaceSession::RaceLoop` once for the race and once for its replay, for each local player in turn;
7. at the end it releases or deletes, in this order: speech samples, `CarInput`, `RaceMode::DeleteStage`, `ViewManager`, `DrawContext`.

`RaceSession::RunAttract` does the same for a saved replay, with one replay loop. The sprite of the countdown stays until `RaceSession::Shutdown`.

## `Stage`

[`Stage`](../../src/stage.cpp) is made for one stage and holds everything in it.

| What | Members | Owned |
|---|---|---|
| scene nodes | `sceneObjs`, `blockObjs`, `skyObject` | yes |
| grid | `gridCells`; `gridEntries`, `objectEntries` point from the grid to scene nodes | the cells and the entries; the nodes belong to the lists above |
| collision | `colModels` (`ColHolder`) | yes. The models of the collision file are deleted once their `ColHolder` is made |
| things that move | `signs` (`StageSign`, each with a `CarBody`), `animalMesh` (`MeshSet`) | yes |
| sky and weather | `sky`; `weatherEffect` is a `RainEffect`, a `SnowFall` or null | yes |
| driving line | `aiPath` | yes. It is always made, but the file is loaded only in arcade mode |
| sounds | `ambientTrack`, `ambient`, `positionalSounds`, the surface samples in `SampleHolder` members | yes; the samples are released |
| materials | `stageMaterials`, `colMaterials`, `skyMaterials` | yes |
| caches | `texCache`, `modelCache` | members |

Objects that change a mesh chunk every frame (`StageAnimator`) belong to their `MeshChunk`.

## `Car`

[`Car`](../../src/car.cpp) is 0x1f30c bytes ([car.h](../../include/car.h)). These parts are members: four `Wheel` and four `SpringFollower` objects, the `Drivetrain`, four `SkidMarks`, the particle effects (`WheelSpray`, `TyreSmoke`, `CarParticles`, `CarSparks`,
`ExhaustSmoke`), the `RecPool` named `recorder`, three `CarSnapshot` objects, and the sound sources.

It owns through pointers: the `CarBody`, the lamps and their glows, the drive light, the models of cockpit, driver, wipers and arms, the drops (`WindowRain`, `CarRain`), the `ParallelShadow`, the texture of the cube map, and its material lists.

It does **not** own the `Player` it points back to, the stage, or, in most cases, its caches: cars of local players load their textures into `Game::textures1`, other cars into `Game::textures2`, and all their meshes go into `Game::models`. A ghost's car has two caches of its own
and deletes them (`ownsCaches`).

The wheels, lamps, effects and models are children of the body in the scene tree. The tree does not own anything: `SceneNode::~SceneNode` neither deletes nor detaches children, so each node is deleted by the class that made it.

## Sound and input

[`SoundSystem`](../../src/sound.cpp) owns the Miles driver, the voices, all `Sample` objects and the one music stream. A `SoundSource` belongs to whoever plays it (car, stage, game). `SoundSystem::AddSource` puts a pointer to it into a list of the sound system,
and its destructor takes it out again.

[`ControllerInput`](../../src/controller_input.cpp) owns the DirectInput devices and the `ForceEffect` objects. [`CarInput`](../../src/car_input.cpp) lives for one stage. It asks for its effects from `ControllerInput`, and stops but does not delete them.

## Class hierarchies

Only classes with virtual functions. An indented class is derived from the one above it.

```text
SceneNode                 a node of the scene tree
  ModelObject             node with meshes
    CarBody               rigid body
  Camera
    ViewManager           the camera of a race
  Light                   point light
    DirectionalLight
    SpotLight
  DrawContext             the roots and lists of a frame
  Wheel
  SkidMarks
  ParallelShadow
  CarLight                glow of a lamp of a car
  CityLight               glow of a street lamp
  CarRain
  WindowRain
  Effect                  particle effect
    CarParticles
    WheelSpray
    ExhaustSmoke
    TyreSmoke
    CarSparks

RaceMode
  SingleRace
  NetRace
  ReplayRace
  GhostRace

MenuScreen
  GameModeMenu  GameSettingsMenu  TrackSelectMenu  CarSelectMenu  ServiceMenu
  SlotMenu  LoadGameMenu  HighScoreMenu  ReplayMenu  PlayerNameMenu  LobbyScreen
  MenuManager             contains the next five as members
  RaceOptionsMenu  GraphicsMenu  SoundMenu  ControlMenu  NetworkOptionsMenu

StageAnimator             changes a mesh chunk once per frame
  TexScroller
  WaterAnimator
  ShadowInterfaceImpl

WeatherEffect
  RainEffect
  SnowFall

ConfigEntry               a value of a text file
  ConfigStringEntry  ConfigIntEntry  ConfigFloatEntry
  ConfigVector2Entry  ConfigVector3Entry  ConfigVector4Entry

StageBase                 reference from the grid to a scene node
  StageDerived            the same for the large blocks

Texture                   no derived class in the program
RenderDevice, VidDevice, ModelUploadBuffer
                          interfaces; the renderer DLL has the classes behind them
```

The virtual functions, in the order of the table:

| Class | Functions |
|---|---|
| `SceneNode` | destructor, `UpdateWorldTransforms`, `UpdateBoundsFromMesh`, `UpdateBounds`, `AppendToSphere`, `Render`, `Draw`, `SetBaked`, `CheckTriangles`; `Effect` adds `Clear` |
| `RaceMode` | 30. `Update`, `PlaceAtStart` and `Reset` have no body in the base class. The others include `FinishRace`, `HasAllResults`, `SimulateStageTimes`, `SaveSnapshots`, `RestoreSnapshots`, `RespawnPlayer`, `Draw`, `DrawOverlay`, `DrawSetup`, `DrawCars`, `DrawCarShadows`, and some that only `NetRace` fills (`SendGrid`, `SendStartTimes`, `SendState`) |
| `MenuScreen` | destructor, `Setup`, `Release`, `Draw`; the last three have no body in the base class |
| `StageAnimator` | destructor, `Update` |
| `WeatherEffect` | destructor, `Update` |

The field `type` of a `SceneNode` lets the drawing code tell the nodes apart without a virtual call: 1 model, 2 light, 3 camera, 4 draw context, 5 city light, 0 other.

Without virtual functions, but derived: `SkyLayer` from `Sprite`, `AmbientSound` from `SoundSource`, `BoundsTree` from `BoundsNode`, `MeshNode` from `MeshModel`, `StageCell` from `Vec3`.

## Important globals

The addresses are those of version 1.01.

| Global | Type | Address | Defined in | What it is |
|---|---|---|---|---|
| `g_renderDevice` | `RenderDevice*` | 0x56b0ac | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | the renderer |
| `g_gameWindow` | `HWND` | 0x56b0cc | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | the window |
| `g_soundSystem` | `SoundSystem*` | 0x56b0b0 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | sound |
| `g_controllerInput` | `ControllerInput*` | 0x56b0b4 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | game controllers |
| `g_keyboardInput` | `KeyboardInput*` | 0x56b0bc | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | keyboard hook |
| `g_mouseInput` | `MouseInput*` | 0x56b0c0 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | mouse hook |
| `g_netSession` | `NetSession*` | 0x56b0b8 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | DirectPlay session |
| `g_commandLine` | `CommandLine*` | 0x56b0c4 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | words of the command line |
| `g_renderPluginLoader` | `RenderPluginLoader*` | 0x56b980 | [winmain.cpp](../../src/winmain.cpp) | the renderer DLL |
| `g_game` | `Game*` | 0x56b0c8 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | the `Game` |
| `g_race` | `RaceSetup` | 0x501450 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | what kind of race runs: the race mode, network, arcade, game mode, laps, replay speed |
| `g_options` | `GameOptions` | 0x501300 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | names of the players, difficulty and other choices of the player |
| `g_renderOptions` | `RenderOptions` | 0x5012e0 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | drawing distance and abilities of the device |
| `g_detail` | `DetailOptions` | 0x501418 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | levels of detail |
| `g_forceOptions` | `ForceOptions` | 0x501408 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | force feedback |
| `g_volumes` | `SoundVolumes` | 0x501438 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | volumes |
| `g_assists` | `AssistOptions` | 0x501478 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | pace notes, speech |
| `g_inputExponents` | `InputExponents` | 0x501488 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | response curves of the axes |
| `g_unlocks` | `UnlockState` | 0x501498 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | rallies, stages and cars that are open |
| `g_settings` | `Settings` | 0x56b8c8 | [winmain.cpp](../../src/winmain.cpp) | the setup dialog's choices |
| `g_texts` | `char*[0x1a3]` | 0x5074e0 | [language.cpp](../../src/language.cpp) | texts of the chosen language, read through `GetText` |
| `g_quitRequested` | `char` | 0x57b9f4 | [message_pump.cpp](../../src/message_pump.cpp) | set when the message loop gets `WM_QUIT` |
| `g_keyPressed` | `unsigned char[0x100]` | 0x57ba28 | [input.cpp](../../src/input.cpp) | keys pressed since the last `KeyboardInput::ClearKeys` |
| `g_leftButtonPressed` | `int` | 0x57ba20 | [input_mouse.cpp](../../src/input_mouse.cpp) | left mouse button, the same way |
| `g_screenScale` | `Vec2` | 0x56aea8 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | width / 1024 and height / 768 of the picture, for everything in 2D |
| `g_raceLoopTime` | `int` | 0x56b0d0 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | clock of the race loop in ms |
| `g_drawContext` | `DrawContext*` | 0x581de4 | [draw_context.cpp](../../src/draw_context.cpp) | the `DrawContext` of the frame that is being drawn |
| `g_drawQueue` | `DrawQueue` | 0x57bda0 | [draw_context.cpp](../../src/draw_context.cpp) | the mesh chunks of the frame |
| `g_drawStamp` | `int` | 0x502470 | [draw_context.cpp](../../src/draw_context.cpp) | number of the drawing pass; marks the nodes that are visible in it |
| `g_particlePool` | `ParticlePool` | 0x56ae90 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) | all particles |
| `g_carsCreated` | `int` | 0x508f60 | [car.cpp](../../src/car.cpp) | cars made since the race was set up; selects the light mask of a car |
| `g_fastMathTables` | `FastMathTables` | 0x56bbbc | [fpu_control.cpp](../../src/fpu_control.cpp) | tables for fast reciprocals and roots |

Among the static objects that the runtime library builds before `WinMain` are `g_debugOverlay`, `g_particlePool`, `g_drawQueue`, `g_fastMathTables` and `g_edgePairs`.

## Pools and caches

| What | Class | Where | Holds | Freed |
|---|---|---|---|---|
| Particles | [`ParticlePool`](../../src/particle_pool.cpp) | `g_particlePool` | one free list for all effects, in blocks of 4096; grows, never shrinks | at the end of the program |
| Textures | [`TextureCacheState`](../../src/texture_cache.cpp) | `Game::textures1`, `Game::textures2`, `Stage::texCache`, ghost cars | textures by name, without regard to case. A second `Load` returns the same object. It counts the references, but `Clear` deletes without looking at the count | `Clear` |
| Buffers | [`ModelCacheState`](../../src/model_cache.cpp) | `Game::models`, `Stage::modelCache`, ghost cars | mesh chunks and the vertex and index buffers they share on the device | `Clear` destroys the buffers, not the chunks |
| Samples | [`SoundSystem`](../../src/sound.cpp) | `g_soundSystem` | samples by name, with a reference count | when the count is 0 |
| Archive directories | [`File`](../../src/file.cpp) | `g_archiveCaches` | the directory of each `.bzf` archive that was opened, see [bzf.md](../formats/bzf.md) | `FreeArchiveCaches`, at the end |
| Car states | [`RecPool`](../../src/rec_pool.cpp) | `Car::recorder` | the recording of one car | with the car |
| Edge pairs | [`HashMap`](../../src/hash_map.cpp) | `g_edgePairs` | pairs of a triangle and an edge that a collision test has done | at the end of the program |
| List nodes | `List` in [list.h](../../include/list.h) | every list | removed nodes, used again by the same list | with the list |

`ModelCacheState::Release` has a misleading name: it **adds** the meshes of an object to the cache.
