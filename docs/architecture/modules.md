# The program by subsystem

Which files of [`src/`](../../src) belong together, what each is for, and who calls whom. The objects these files define, and how long they live, are in [objects.md](objects.md). Code that is not the
game's own is in [libraries.md](libraries.md). What the parts do is in [docs/behaviour](../behaviour/README.md).

## How to read the tables

One file of `src/` is one object file of the original program, a **unit**. "Unit" is its number in the order of the original's code
([units.csv](../../analysis/units.csv) has the addresses).

- **The borders between C++ units are known.** Every C++ unit ends with a small initializer that the header `<string>` brings into it (`ctype<wchar_t>::id`). Two such guards enclose one unit. How this was found
  is in [linking.md](../../analysis/linking.md).
- **`~` after the number**: the unit is certain, but [units.csv](../../analysis/units.csv) calls the assignment of our file to it *likely* and not *sure*.
- **`?` after the number**: a guess. The unit has nothing but its guard, or its place in the program is concluded from its neighbours.
- **`C`**: a C source. C units have no guard, so their borders are only likely.
- **`-`**: not a unit of the game.
- **Names are ours.** The original's file names are not known. [file_names.csv](../../analysis/file_names.csv) says for each name whether it comes from our name of the class or from what the code does.
  A file named `unk_` and an address has no code that would tell its purpose.

The groups are ours too, and so inferred. The order of the units supports them: the stage (12 to 22), the menus (28 to 49), the car (52 to 76), the effects (77 to 94), the race modes (95 to 103) and the computer drivers
(107 to 111) stand together in the original, with few strangers between them.

"Calls" below are the direct calls between the units in the machine code. Calls through a table of virtual functions are named where they matter. Small functions that several units share
(vectors, lists, strings) are left out.

## The whole at a glance

```text
WinMain
 |-- setup dialog, settings files, window, renderer DLL, sound, input, network session
 `-- Game
      |-- front end: the menu screens
      |-- saved data: save games, replays, high scores
      `-- RaceSession: loads a stage, runs the frame loop
           `-- RaceMode: SingleRace, NetRace, ReplayRace, GhostRace
                |-- Stage: scene, grid, collision models, signs, animals, weather, sky
                `-- Player
                     |-- Car: body, wheels, drivetrain, damage, effects, sounds
                     `-- AIDriver: follows the AiPath of the stage

engine library: files, geometry, scene tree, models, textures, fonts, windows input, clock
renderer DLL, Miles, Bink, DirectInput, DirectPlay
```

The arrows go down, with these exceptions: the menus, the race and the car read the global `g_game` for texts, fonts, sounds and caches; the race modes draw the pause, results and options pages themselves;
and the save-game code builds the players of a race it loads.

## Program start and the game object

`WinMain` opens the window and makes the subsystems, then `RunGameFlow` makes the `Game`. `Game::Run` is the main menu loop. Each way into a race is one function of `Game`: `StartRace` (rally), `RunArcade`,
`RunNetworkGame`, `RunReplays`. The start in steps is in [main-loop.md](../behaviour/main-loop.md).

Calls: all menus, `RaceSession::Run`, the race modes and `Player`, `RecordTable`, `SaveGame`, `SoundSystem` and `SoundSource` (music, clicks), `RenderPluginLoader`, `PumpMessages`.
Called by: `GetText` and `Config` are used by many groups, `LoadScreen` by the stage and `RaceSession`; `Game` itself by the menus and the race modes for its drawing functions.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 116 | [winmain_preinit.cpp](../../src/winmain_preinit.cpp) |  | The static objects of the program and the option blocks with their default values; the frame-rate limit (`LimitFrameRate`) |
| 117 | [winmain.cpp](../../src/winmain.cpp) |  | `WinMain`, the setup dialog, the settings and options files, window and subsystems, the logo and intro films |
| 36~ | [game.cpp](../../src/game.cpp) | `Game`, `MenuLabel` | The program between start and end: front-end graphics, music, main menu, and one function for each way into a race |
| 50 | [bonus_cars.cpp](../../src/bonus_cars.cpp) | `Game` | Which cars a result unlocks |
| 51 | [front_end_videos.cpp](../../src/front_end_videos.cpp) | `Game` | The victory film and the films of the countries |
| 30 | [credits.cpp](../../src/credits.cpp) |  | The credits: text parser and screen |
| 11~ | [bink_video.cpp](../../src/bink_video.cpp) | `BinkVideo` | Plays a Bink film into a texture |
| 9 | [language.cpp](../../src/language.cpp) |  | The list of languages and the text table behind `GetText` |
| 10~ | [config.cpp](../../src/config.cpp) | `Config`, `ConfigEntry` | Reader of the `key = value` text files |
| 6 | [debug_overlay.cpp](../../src/debug_overlay.cpp) | `DebugOverlay` | A table of zeros and an empty text function that the race loop still calls |
| 7 | [load_progress_screen.cpp](../../src/load_progress_screen.cpp) | `LoadScreen` | The picture with the progress bar while a stage loads |
| 1 | [format_decimal.cpp](../../src/format_decimal.cpp) |  | `FormatOneDecimal`: a number as text with one decimal |

## Front end

Each screen is a class with `Setup`, `Release` and `Draw`, and most have a `Run` with a loop of their own. The options menu `MenuManager` holds its five pages as members. The screens and their options are in [menus.md](../behaviour/menus.md).

Calls: `Game` (frames, cursor, background film), `GetText`, `Config` (layouts), the fonts and `LoadingScreen`, `PumpMessages`, `SoundSource::Play`. The service menu calls the repair and setup functions of
`Car`. The lobby calls `NetRace` and `NetSession`. The lists call `SaveGame`, `ReplayFiles` and `RecordTable`.
Called by: `Game`; `RaceMode` borrows a few helpers, such as `SlotMenu::DrawCaret`.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 37 | [menu_screen.cpp](../../src/menu_screen.cpp) | `MenuScreen` | Base class of all screens; the menu colours |
| 38 | [ui_rect.cpp](../../src/ui_rect.cpp) | `UIRect` | A rectangle that the mouse can hit |
| 31 | [game_mode_menu.cpp](../../src/game_mode_menu.cpp) | `GameModeMenu` | Choice of the game mode |
| 32 | [game_settings_menu.cpp](../../src/game_settings_menu.cpp) | `GameSettingsMenu` | Players, difficulty and laps |
| 44 | [track_select_menu.cpp](../../src/track_select_menu.cpp) | `TrackSelectMenu` | Choice of rally and stage; the data of all rallies |
| 28 | [car_select_menu.cpp](../../src/car_select_menu.cpp) | `CarSelectMenu` | Choice of the car |
| 45 | [service_menu.cpp](../../src/service_menu.cpp) | `ServiceMenu` | The service area between the stages of a rally: repairs and settings |
| 48 | [slot_menu.cpp](../../src/slot_menu.cpp) | `SlotMenu` | The eight save slots |
| 35 | [load_game_menu.cpp](../../src/load_game_menu.cpp) | `LoadGameMenu` | The list of saved games to load |
| 34 | [high_score_menu.cpp](../../src/high_score_menu.cpp) | `HighScoreMenu` | The high-score tables |
| 46 | [replay_menu.cpp](../../src/replay_menu.cpp) | `ReplayMenu` | The list of saved replays |
| 42 | [player_name_menu.cpp](../../src/player_name_menu.cpp) | `PlayerNameMenu` | The input of a player's name |
| 40 | [lobby_screen.cpp](../../src/lobby_screen.cpp) | `LobbyScreen` | The lobby of a network game |
| 41 | [menu_manager.cpp](../../src/menu_manager.cpp) | `MenuManager` | The options menu; it contains the five screens below |
| 43 | [race_options_menu.cpp](../../src/race_options_menu.cpp) | `RaceOptionsMenu` | Units, ghost car, wildlife, pace notes |
| 33 | [graphics_menu.cpp](../../src/graphics_menu.cpp) | `GraphicsMenu` | Graphics options |
| 49 | [sound_menu.cpp](../../src/sound_menu.cpp) | `SoundMenu` | Volumes |
| 29~ | [control_menu.cpp](../../src/control_menu.cpp) | `ControlMenu` | Controls and force feedback |
| 39 | [network_options_menu.cpp](../../src/network_options_menu.cpp) | `NetworkOptionsMenu` | Damage, ghost mode, cars and kick-out time of a network game |

## Race

`RaceSession` is the frame loop. It knows only the base class `RaceMode` and calls its virtual functions: `Update` for the steps, `DrawSetup`, `DrawCars` and `Draw` for the picture. The rules of the four
modes are in [race-rules.md](../behaviour/race-rules.md), the network in [network.md](../behaviour/network.md).

Calls: `Stage`, `Car`, `ViewManager`, `CarInput`, `AIDriver`, `DrawContext`, `SoundSystem` (listener, speech), `RecordTable`, `ReplayFiles`, the fonts. `NetRace` and `NetSession` call the CD-key library.
Called by: `Game`, the lobby, the save-game and replay code.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 103 | [race_session.cpp](../../src/race_session.cpp) | `RaceSession` | Loads a stage, runs the frame loop of the race and then that of its replay |
| 98~ | [race_mode.cpp](../../src/race_mode.cpp) | `RaceMode` | Base class of the race modes: players, stage, head-up display, results, pause menu, replay bar |
| 95 | [single_race.cpp](../../src/single_race.cpp) | `SingleRace` | All cars on the road at once, with computer drivers |
| 96 | [net_race.cpp](../../src/net_race.cpp) | `NetRace` | The same over the network: player states, clock, grid |
| 99 | [replay_race.cpp](../../src/replay_race.cpp) | `ReplayRace` | Plays a saved replay |
| 100 | [ghost_race.cpp](../../src/ghost_race.cpp) | `GhostRace` | One player at a time against the clock, with a ghost car if there is one |
| 102~ | [player.cpp](../../src/player.cpp) | `Player` | A participant: identity, times, points, setup, and its car |
| 97 | [net_session.cpp](../../src/net_session.cpp) | `NetSession` | The DirectPlay session: host, join, lobby start, session description |

## Saved data

Formats: [savegame.md](../formats/savegame.md), [highscores.md](../formats/highscores.md), [replay.md](../formats/replay.md), [recorder.md](../formats/recorder.md).

Calls: `File`, `Cipher`, `Player` and `RaceMode` (to fill a loaded race), `Car` (state and snapshots).
Called by: `Game`, the lists of the menus, the race modes; `RecPool` by the car, which contains one.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 2 | [file_cipher.cpp](../../src/file_cipher.cpp) | `Cipher` | The cipher of save games and high scores |
| 3 | [rec_pool.cpp](../../src/rec_pool.cpp) | `RecPool` | The recorded states of one car, in memory and in a file |
| 8 | [replay_files.cpp](../../src/replay_files.cpp) | `ReplayFiles` | The replay files and their list |
| 47 | [save_game.cpp](../../src/save_game.cpp) | `SaveGame` | The save-game files, the relay file and the statistics |
| 101 | [record_table.cpp](../../src/record_table.cpp) | `RecordTable` | The high scores and their file |

## Car

`Car` is one class in fifteen units. `Car::Update` is the entry of the simulation, `Car::DrawCar` that of the picture. The formulas are in [car-physics.md](../behaviour/car-physics.md), the views in [cameras.md](../behaviour/cameras.md).

Calls: the collision group, `Stage` (geometry near the car, surfaces, reset points), all car effects, `SoundSource`, `RecPool`, `ModelFile`, the texture and model caches, `SceneNode`.
Called by: `Player` (makes it), the race modes (`Update`, drawing), `RaceSession`, `AIDriver` and `CarInput` (pedals, gears), the service menu.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 61~ | [car.cpp](../../src/car.cpp) | `Car` | Construction and destruction, the car's ini files, textures, lamps |
| 58 | [car_physics.cpp](../../src/car_physics.cpp) | `Car` | `Car::Update` and the physics step: steering, suspension, contact of the wheels, brakes; `Car::PlaceAt` |
| 54 | [car_collision.cpp](../../src/car_collision.cpp) | `Car` | Collects the triangles near the car; car against car |
| 57 | [car_damage.cpp](../../src/car_damage.cpp) | `Car` | Contacts, damage and repairs |
| 67 | [car_checkpoints.cpp](../../src/car_checkpoints.cpp) | `Car` | Splits, stuck detection, return to the road |
| 64 | [car_state.cpp](../../src/car_state.cpp) | `Car` | The state of a car as a packet, for recordings and the network |
| 71 | [car_snapshot.cpp](../../src/car_snapshot.cpp) | `CarSnapshot` | A saved state of a car |
| 65 | [car_setup.cpp](../../src/car_setup.cpp) | `Car` | Tyre data and the choices of gearing, suspension, balance and steering |
| 52 | [car_animation.cpp](../../src/car_animation.cpp) | `Car` | Springs, wipers, driver and other moving parts, and the loaders of their models |
| 68 | [car_model_parts.cpp](../../src/car_model_parts.cpp) | `Car` | Which parts are visible, cockpit view, transparent car |
| 69 | [car_render.cpp](../../src/car_render.cpp) | `Car` | Drawing, lighting, shadow, dirt, effects, gauges, messages |
| 62~ | [car_mirror.cpp](../../src/car_mirror.cpp) | `Car` | The rear-view mirror |
| 56 | [car_environment_map.cpp](../../src/car_environment_map.cpp) | `Car` | Draws the surroundings into the car's cube map |
| 59 | [car_sun_factor.cpp](../../src/car_sun_factor.cpp) | `Car` | `Car::SunFactor`: is the car in the sun |
| 60 | [car_update_lights.cpp](../../src/car_update_lights.cpp) | `Car` | State and damage of the lamps |
| 76 | [car_light.cpp](../../src/car_light.cpp) | `CarLight` | The glow of a lamp |
| 74 | [car_rain.cpp](../../src/car_rain.cpp) | `CarRain` | Rain drops on the body |
| 66 | [car_sounds.cpp](../../src/car_sounds.cpp) | `Car` | Sounds of engine, surface and crash |
| 70 | [drivetrain.cpp](../../src/drivetrain.cpp) | `Drivetrain` | Engine, clutch, gearbox, differential |
| 72 | [wheel.cpp](../../src/wheel.cpp) | `Wheel` | A wheel with its tyre forces and its model |
| 73 | [spring_follower.cpp](../../src/spring_follower.cpp) | `SpringFollower` | A damped spring between two limits |
| 4 | [mesh_set.cpp](../../src/mesh_set.cpp) | `MeshSet` | Key frames of a mesh and the shape between them; also used for the animals |
| 53 | [view_manager.cpp](../../src/view_manager.cpp) | `ViewManager` | The cameras that follow a car |

## Collision

Calls: the engine's geometry; `CarBody` reports contacts to `Car::AddContact`.
Called by: the car, the stage (its collision models, signs and animals), the cameras.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 23 | [bounds_tree.cpp](../../src/bounds_tree.cpp) | `BoundsNode`, `BoundsTree` | A tree of boxes over the triangles of a mesh |
| 24 | [tri_collector.cpp](../../src/tri_collector.cpp) | `TriCollector` | Collects the triangles near a sphere and finds the contacts with them |
| 25 | [col_model.cpp](../../src/col_model.cpp) | `ColModel` | The collision form of a mesh: points, triangles, tree |
| 26 | [col_holder.cpp](../../src/col_holder.cpp) | `ColHolder` | A collision model with its bounds in the world |
| 27 | [car_body.cpp](../../src/car_body.cpp) | `CarBody` | The rigid body: motion, collision, response to contacts. Used by cars and signs |
| 5 | [hash_map.cpp](../../src/hash_map.cpp) | `HashMap` | A map with 256 lists; the collision of bodies remembers in one which pairs of triangle and edge it has done |

## Stage

The stage gives the others its queries: `Stage::CollectVisible`, `Stage::CollectNearPoint`, `Stage::CollectInSphere`, `Stage::NearestResetPoint`, `Stage::FindCameraZone`. Its files are in [stage-data.md](../formats/stage-data.md).

Calls: `ModelFile`, the caches, `Config`, `Sky`, `RainEffect`, `SnowFall`, `CityLight`, the texture animators, `AiPath`, `CarBody` (signs), `MeshSet` (animals), the sound group.
Called by: the race modes, the car, the cameras, `RainEffect`.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 18~ | [stage.cpp](../../src/stage.cpp) | `Stage` | Loads and owns a stage: models, configuration, grid; queries by position; drawing of sky and weather |
| 16 | [stage_cell.cpp](../../src/stage_cell.cpp) | `StageCell` | A cell of the grid |
| 14 | [timed_lists.cpp](../../src/timed_lists.cpp) | `NearbyLists` | What lies near a cell, in lists: objects, blocks, collision models, reset points, pace notes |
| 21 | [stage_base.cpp](../../src/stage_base.cpp) | `StageBase` | A reference from the grid to a scene node |
| 19 | [stage_derived.cpp](../../src/stage_derived.cpp) | `StageDerived` | The same for the large blocks of the stage |
| 12~ | [stage_sign.cpp](../../src/stage_sign.cpp) | `StageSign` | A sign beside the road that a car can knock over |
| 20 | [stage_sounds.cpp](../../src/stage_sounds.cpp) | `Stage`, `AmbientSound` | Sounds of the place and of the surfaces; also start, split and reset points, camera zones, pace-note lookup |
| 22 | [stage_animals.cpp](../../src/stage_animals.cpp) | `Stage` | The animals on their paths; also the stage's part of a save game |
| 13~ | [trail_queue.cpp](../../src/trail_queue.cpp) | `TrailQueue` | A queue of sprites that fade; the cells of the pace notes |
| 17 | [sample_holder.cpp](../../src/sample_holder.cpp) | `SampleHolder` | Owns one sound sample and releases it |

## Effects, sky and weather

The particle effects are scene nodes: the scene tree draws them through the virtual `Draw`. All take their particles from `ParticlePool`. See [car-effects.md](../analysis/car-effects.md).

Calls: `Sprite`, `Texture`, `MeshChunk`, `SceneNode`, `ViewFrustum`; `Sky` calls `TraceRay`; `RainEffect` calls `Stage::CollectInSphere`.
Called by: the car (particles, skid marks, shadow, drops on the windows), the stage (sky, weather, street lamps, water, scrolling textures).

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 90 | [effect.cpp](../../src/effect.cpp) | `Effect`, `EffectTables` | Base class of the particle effects, and their common tables |
| 89 | [particle_pool.cpp](../../src/particle_pool.cpp) | `ParticlePool` | The free list of all particles |
| 94 | [car_particles.cpp](../../src/car_particles.cpp) | `CarParticles` | Dust and gravel of the wheels |
| 87 | [wheel_spray.cpp](../../src/wheel_spray.cpp) | `WheelSpray` | Water behind the wheels |
| 88 | [exhaust_smoke.cpp](../../src/exhaust_smoke.cpp) | `ExhaustSmoke` | Smoke of the exhaust |
| 91 | [car_tyre_smoke.cpp](../../src/car_tyre_smoke.cpp) | `TyreSmoke` | Smoke and dust of sliding tyres |
| 92 | [car_debris.cpp](../../src/car_debris.cpp) | `CarSparks` | Sparks: particles that fly on ballistic paths |
| 81 | [skid_marks.cpp](../../src/skid_marks.cpp) | `SkidMarks` | Tyre marks on the road |
| 79~ | [parallel_shadow.cpp](../../src/parallel_shadow.cpp) | `ParallelShadow`, `ShadowInterfaceImpl` | The shadow of a car, in a texture or by software |
| 86 | [window_rain.cpp](../../src/window_rain.cpp) | `WindowRain` | Rain drops on the windows |
| 80~ | [rain_effect.cpp](../../src/rain_effect.cpp) | `RainEffect` | Rain |
| 82 | [snow_fall.cpp](../../src/snow_fall.cpp) | `SnowFall` | Snow |
| 83 | [sky.cpp](../../src/sky.cpp) | `Sky`, `SkyLayer` | The layers of the sky; how much of the sun is visible |
| 77 | [city_light.cpp](../../src/city_light.cpp) | `CityLight` | The glow of street lamps |
| 84 | [tex_scroller.cpp](../../src/tex_scroller.cpp) | `TexScroller` | Moves the texture of a mesh: waterfalls and rivers |
| 78 | [water_animator.cpp](../../src/water_animator.cpp) | `WaterAnimator` | The water of lakes: moves and changes the textures of a mesh |

## Computer drivers

See [ai.md](../behaviour/ai.md).

Calls: `AIDriver` sets the pedals and the steering of its `Car` and asks its `Player` for the `AiPath` of the stage.
Called by: `Player` makes and updates the driver, `Stage` loads the path.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 107 | [ai_driver.cpp](../../src/ai_driver.cpp) | `AIDriver` | Steering and pedals of a computer driver |
| 109 | [ai_obstacles.cpp](../../src/ai_obstacles.cpp) | `AIDriver` | Finds the cars in the way |
| 108 | [ai_path.cpp](../../src/ai_path.cpp) | `AiPath` | The driving line of a stage, from its `.ai` file |
| 111 | [ai_segment.cpp](../../src/ai_segment.cpp) | `AiSegment` | A segment of the line |
| 110 | [ai_node.cpp](../../src/ai_node.cpp) | `AiNode` | A node of the line |

## Sound and controls

See [sound.md](../behaviour/sound.md) and [platform.md](../behaviour/platform.md).

Calls: Miles and DirectInput 8 (see [libraries.md](libraries.md)), `File`, `Config`. `ControllerInput::Poll` writes into the `CarInput` it is given, and `CarInput::Update` sets the controls and gears of the `Car`.
Called by: `SoundSource` by the car, the stage, the menus and the race; `CarInput` by `RaceSession`; `ControllerInput` by `CarInput`, `Game` and the controls menu.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 105~ | [sound.cpp](../../src/sound.cpp) | `SoundSystem` | Miles: output, voices, samples, stream, queue of the co-driver's speech |
| 106~ | [sound_source.cpp](../../src/sound_source.cpp) | `SoundSource` | One sound that can play, with volume, rate and place |
| 104 | [controller_input.cpp](../../src/controller_input.cpp) | `ControllerInput`, `ForceEffect` | DirectInput 8: devices, action mapping, force effects |
| 55 | [car_input.cpp](../../src/car_input.cpp) | `CarInput` | The controls of the driven car, from keys and controllers; gear changes; force feedback |

## Units without code

These units were linked but have no function of their own. Their code was dropped by the linker as unused, or it was inline (inferred). Three of them have data that nothing reads.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 15? | [unk_40c4f0.cpp](../../src/unk_40c4f0.cpp) |  | Only the guard |
| 63~ | [unk_4654c0.cpp](../../src/unk_4654c0.cpp) |  | Only the guard |
| 75 | [unk_46e850.cpp](../../src/unk_46e850.cpp) |  | Only the guard |
| 85 | [unk_4766a0.cpp](../../src/unk_4766a0.cpp) |  | Only the guard |
| 93 | [unk_47c3d0.cpp](../../src/unk_47c3d0.cpp) |  | Two constants worked out at the start that nothing reads; it stands among the particle effects |
| 112 | [unk_4a16a0.cpp](../../src/unk_4a16a0.cpp) |  | Only the guard |
| 113 | [unk_4a16d0.cpp](../../src/unk_4a16d0.cpp) |  | Only the guard |
| 114 | [unk_4a1700.cpp](../../src/unk_4a1700.cpp) |  | The guard and icon tables of an editor that nothing reads; that they belong to this unit is a guess |
| 115 | [unk_4a1730.cpp](../../src/unk_4a1730.cpp) |  | The guard and tables that nothing reads, those of a pace-note editor; that they belong to this unit is a guess |
| 118? | [unk_4a4ab0.cpp](../../src/unk_4a4ab0.cpp) |  | Only the guard |

## The engine library

Units 119 to 157, from address 0x4a4c20 on, were not compiled into the program like the others: they were a **static library** that was linked to it. This is inferred from their place. The linker puts everything from libraries behind the
last object of the program, and the jump stubs for `mss32.dll` and `dinput8.dll` and the DirectX identifiers stand directly in front of these units
([linking.md](../../analysis/linking.md)). A second sign: no unit of this library names a global of the game or calls a function of the game, apart from small inline functions that the linker merged with equal ones.

So the line between "engine" and "game" is the original's, while the subgroups below are ours. The library is used by all groups above. Its own name is not known.

It reaches the renderer only through the class `RenderDevice`, see [render-device.md](../behaviour/render-device.md).

### Files, text, window and time

Called by: everything. `PumpMessages` is in every loop that shows something.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 119~ | [file.cpp](../../src/file.cpp) | `File` | Files on the disk and in `.bzf` archives, with zlib |
| 156 | [cstr.cpp](../../src/cstr.cpp) | `CStr` | A string on the heap |
| 143 | [string_convert.cpp](../../src/string_convert.cpp) |  | Text between ANSI and wide characters; writes a registry string |
| 154 | [commandline.cpp](../../src/commandline.cpp) | `CommandLine` | The command line in words |
| 139 | [message_pump.cpp](../../src/message_pump.cpp) |  | `PumpMessages`: the Windows message loop |
| 141~ | [input.cpp](../../src/input.cpp) | `KeyboardInput` | A keyboard hook and the queue of pressed keys |
| 140 | [input_mouse.cpp](../../src/input_mouse.cpp) | `MouseInput` | A mouse hook, position and buttons |
| 142~ | [timer.cpp](../../src/timer.cpp) | `Timer` | A clock in milliseconds from `timeGetTime` |
| 122 | [fpu_control.cpp](../../src/fpu_control.cpp) | `FastMathTables` | The control word of the x87 unit; tables for fast roots |

### Geometry

Called by: the collision group, the car, the effects, the scene.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 136 | [quat.cpp](../../src/quat.cpp) | `Quat` | Quaternion |
| 137 | [scene_transform.cpp](../../src/scene_transform.cpp) | `SceneTransform`, `BasisMatrix` | Matrices |
| 135 | [scene_sphere.cpp](../../src/scene_sphere.cpp) | `SceneSphere` | Smallest sphere around points |
| 129 | [boxes_overlap.cpp](../../src/boxes_overlap.cpp) |  | `BoxesOverlap`: do two turned boxes overlap |
| 134 | [triangle_math.cpp](../../src/triangle_math.cpp) |  | Points, segments and triangles: nearest point, weights, moving sphere |
| 138 | [triangle_projection.cpp](../../src/triangle_projection.cpp) | `TriangleProjection`, `Tri3` | Do two triangles overlap |
| 152 | [trace_ray.cpp](../../src/trace_ray.cpp) | `SegmentInfo` | `TraceRay`: is something between two points; the sky uses it for the sun |
| 123 | [spline.cpp](../../src/spline.cpp) | `Vec3Slot` | A spline through four values |

### Scene and drawing

`DrawContext` collects the visible nodes, their virtual `Draw` puts mesh chunks into the `DrawQueue`, and the queue hands them to the `RenderDevice`. See [scene-object.md](../analysis/scene-object.md) and [view-object.md](../analysis/view-object.md).

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 133 | [scene_object.cpp](../../src/scene_object.cpp) | `SceneNode` | Base class of everything in the scene tree |
| 144 | [view_object.cpp](../../src/view_object.cpp) | `Camera` | The camera node |
| 148 | [light.cpp](../../src/light.cpp) | `Light`, `DirectionalLight`, `SpotLight` | The light nodes |
| 145~ | [draw_context.cpp](../../src/draw_context.cpp) | `DrawContext` | What is drawn in a frame: roots, culling, lights, order |
| 149 | [view_frustum.cpp](../../src/view_frustum.cpp) | `ViewFrustum` | Tests against the field of view |
| 157 | [draw_queue.cpp](../../src/draw_queue.cpp) | `DrawQueue` | The mesh chunks of a frame, opaque ones sorted, transparent ones and those drawn last |
| 153~ | [render_plugin_loader.cpp](../../src/render_plugin_loader.cpp) | `RenderPluginLoader` | Loads the renderer DLL and lists its devices |

### Models

`ModelFile` turns a `.bmf` file ([bmf.md](../formats/bmf.md)) into a tree of `ModelObject`, `Light` and `Camera` nodes. Used by the car and the stage.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 132 | [model_file.cpp](../../src/model_file.cpp) | `ModelFile` | Reader of `.bmf` models |
| 121 | [model_triangle_cache.cpp](../../src/model_triangle_cache.cpp) | `ModelObject` | A scene node with meshes |
| 120 | [mesh_list.cpp](../../src/mesh_list.cpp) | `MeshList` | The meshes of a model by distance |
| 146~ | [mesh_model.cpp](../../src/mesh_model.cpp) | `MeshModel` | A mesh: points, triangles, chunks, deformation by damage |
| 150 | [mesh_chunk.cpp](../../src/mesh_chunk.cpp) | `MeshChunk` | The part of a mesh with one material |
| 155 | [mesh_triangle_cache.cpp](../../src/mesh_triangle_cache.cpp) | `MeshTriangleCache` | Plane and circumscribed circle of every triangle of a mesh, for rays and shadows |
| 147 | [shadow_updater.cpp](../../src/shadow_updater.cpp) | `ChunkList`, `ShadowUpdater` | Shadow coordinates for the chunks of a body |
| 151 | [stage_animator.cpp](../../src/stage_animator.cpp) | `StageAnimator` | Base class of what changes a chunk once per frame |
| 130~ | [model_cache.cpp](../../src/model_cache.cpp) | `ModelCacheState` | Puts many chunks into common vertex and index buffers |

### Textures, sprites and fonts

Used by the menus, the race, the car, the stage and the effects.

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| 124~ | [texture.cpp](../../src/texture.cpp) | `Texture` | A texture and its upload |
| 131~ | [texture_cache.cpp](../../src/texture_cache.cpp) | `TextureCacheState` | Textures by name |
| 128 | [vid_image.cpp](../../src/vid_image.cpp) | `VidImage` | Pictures in memory: load, save, convert, resize |
| 125~ | [sprite.cpp](../../src/sprite.cpp) | `Sprite` | A material: textures, colours, blending |
| 127~ | [glyph_font.cpp](../../src/glyph_font.cpp) | `WrappedGlyphFont` | The bitmap fonts |
| 126~ | [loading_screen.cpp](../../src/loading_screen.cpp) | `LoadingScreen` | A picture for the full screen, in tiles |

## Library code and linker output

Details are in [libraries.md](libraries.md).

| Unit | File | Classes | What it holds |
|---:|---|---|---|
| C~ | [gcdkeyc.c](../../src/gcdkeyc.c) |  | GameSpy CD-key library, client side |
| C~ | [gcdkeys.c](../../src/gcdkeys.c) |  | GameSpy CD-key library, server side |
| C~ | [md5c.c](../../src/md5c.c) |  | MD5 |
| C~ | [nonport.c](../../src/nonport.c) |  | Small system functions of the GameSpy code: sockets, time |
| C? | [winmain_init.c](../../src/winmain_init.c) |  | Registers `AIL_shutdown` for the end of the program: a member of `mss32.lib` |
| - | [dxguid.cpp](../../src/dxguid.cpp) |  | The 22 DirectX identifiers in the program, probably from `dxguid.lib` (a guess) |
| - | [import_thunks.cpp](../../src/import_thunks.cpp) |  | The linker's jump to `DirectInput8Create` |

## Files that are not in the table

The library sources in [`third_party/`](../../third_party) are linked too, but they are not part of `src/`. The class declarations are in [`include/`](../../include); a header has the name of its unit where the class has one.
