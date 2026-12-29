# Quirks and bugs of the original

What the program does that its authors hardly meant, or that a reader does not expect. Each entry names the place in the source; the machine code does the same. Whether something was meant is a judgement.

## Physics

| What | Where |
|---|---|
| Gravity is 1.5 g while no wheel touches the ground | [car_physics.cpp](../../src/car_physics.cpp) `Car::PhysicsStep` |
| The moments of inertia belong to the axes of the world, not of the car: the matrix product is in the wrong order and the rotation cancels out. How easily a car rolls and pitches depends on the direction it points | [car_body.cpp](../../src/car_body.cpp) `CarBody::UpdateInertia`; [car-physics.md](car-physics.md#rigid-body) |
| Handbrake force ignores brake damage | same file, `SetupBrakes` |
| Collision puts the car back and scales contacts instead of solving them | [car_body.cpp](../../src/car_body.cpp) `CarBody::Respond` |
| No friction between cars | same file, `ResolveContacts` |
| "No hit" is tested as `< 1.0` in one place and `!= 1.0` in another | same file, `Collide` |
| `-0.0` counts as negative in many tests | whole physics |
| `exp` is written out and less exact than the library | `Car::PhysicsStep` |
| Aligning torque limit of the wheel has no effect: the value compared with it is never written | [car_animation.cpp](../../src/car_animation.cpp) `UpdateVisuals` |
| `WheelDisplacement` of the first car drawn is used for all cars | [car_animation.cpp](../../src/car_animation.cpp) |
| Friction of the body acts against the whole velocity, not only the part along the surface: `v - v * (v . n)` where `v - n * (v . n)` was meant | [car_body.cpp](../../src/car_body.cpp) `CarBody::Respond`: `vel -= ct->v * DotXYZ(ct->v, ct->n)`; [car-physics.md](car-physics.md#collision-with-the-stage) |
| `RearCamberAngle` tilts the wheels outward on independent suspension and inward on a solid axle, for the same sign | [car_physics.cpp](../../src/car_physics.cpp) `UpdateSteering`: `sinf(-tb)` for wheel 2 against `sinf(ang - rearCamberAngle)` |
| The clutch pulls the engine speed toward the wheels by a share per step, without `dt` | [drivetrain.cpp](../../src/drivetrain.cpp) `IntegrateEngineSpeed` |
| `SteeringLimit` and `SteeringReduction` are read and never used | [car.cpp](../../src/car.cpp) `LoadConfig`; no other use in the source |
| The list of contacts has 256 places; the number is not checked while it is filled | [car_body.cpp](../../src/car_body.cpp) `Collide`, `CollideWith` |

## Damage

| What | Where |
|---|---|
| When the brake of a wheel is fully damaged, its steering is not damaged any more: both are inside `if (brakeDamage < 1)` | [car_damage.cpp](../../src/car_damage.cpp) `ProcessContacts` |
| Bending the body compares the bits of a squared distance, as a whole number, with a `float`. The test "outside the inner radius" is so nearly always true, and the falloff formula runs inside it too, with `t` up to 1.07. The dent is at most 1.4 % weaker | [mesh_model.cpp](../../src/mesh_model.cpp) `MeshModel::Push`: `*(int*)&dist2 > innerSq` |
| The right window counts as newly broken, with sound, at every hard contact on that side; the other three compare with the texture in use first | [car_damage.cpp](../../src/car_damage.cpp) `ProcessContacts`, `windowRight` |

## Computer drivers

| What | Where |
|---|---|
| Vector times matrix uses the address of the matrix instead of its contents, so the turned direction is meaningless | [scene_transform.cpp](../../src/scene_transform.cpp) `operator*(Vec3, SceneTransform)`, used by [ai_obstacles.cpp](../../src/ai_obstacles.cpp) |
| `idx` is never set if no corner is better than the start value | [ai_obstacles.cpp](../../src/ai_obstacles.cpp) `ObstacleSideDeviation` |
| Four angles can stay unset | same file, `AvoidObstacles` |
| Never reset for driving on an illegal surface: the test is `stuckState == 4000`, the state is 4 | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdateStuckState`; the player's version in [car_checkpoints.cpp](../../src/car_checkpoints.cpp) is right |
| Wander gets a new target only on exact equality | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdateWander` |
| `ProportionalSteer` ignores its argument | same file |
| `brakingAllowed` holds rubbish values in some stages; the test is "not 0" | [ai_path.cpp](../../src/ai_path.cpp), [stage-data.md](../formats/stage-data.md) |
| The look-ahead point uses the control points of the spline piece after the right one | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdateLookAheadTarget` |
| The look-ahead distance counts from the start of the piece, not from the car: the spline parameter is cast to `int` | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdatePathTarget` |
| An extra factor 1.25 when the direction point passes the end of a piece | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdatePathTarget`, `UpdatePredictedTarget` |
| The predicted point has height 0, but the distance to the segments is measured in 3D | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdatePredictedTarget` |
| Hard overshoot does not brake at all: the brake formula ends at `brakingEnd` | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdatePedals` |
| `wheelLock` keeps its old value while no driven wheel touches the ground, and is 0 for a slip below -1 | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdateTractionLimits` |
| The time a car is stuck is not cleared by a reset | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdateStuckState` |
| `avoidSteer` has no limit when the obstacle is the human and overtaking is allowed | [ai_obstacles.cpp](../../src/ai_obstacles.cpp) `AvoidObstacles` |

## Time and replays

| What | Where |
|---|---|
| Busy loop, no limit for `dt` | [race_session.cpp](../../src/race_session.cpp) `RaceLoop` |
| Timer of whole milliseconds, wraps after 49.7 days | [timer.cpp](../../src/timer.cpp) |
| Between samples the handbrake is taken from the brake value | [rec_pool.cpp](../../src/rec_pool.cpp) |
| The recorder can skip a sample at its start | [rec_pool.cpp](../../src/rec_pool.cpp), [recorder.md](../formats/recorder.md) |

## Race and career

| What | Where |
|---|---|
| `stuckTime` is not cleared when the reason for being stuck changes, so the shorter limit can apply at once | [car_checkpoints.cpp](../../src/car_checkpoints.cpp) `DetectStuck` |
| The estimated time of an arcade opponent is divided by the distance driven; for a car still at the start line this can be 0 (inferred) | [single_race.cpp](../../src/single_race.cpp) `FinishRace` |
| "Wrong way" and the damage messages pulse every 1024 ms instead of fading: the alpha is a byte of `255 - (time >> 2)` | [race_mode.cpp](../../src/race_mode.cpp) |
| Sorting by total time adds up as many stages as the left player has, for both players | [race_mode.cpp](../../src/race_mode.cpp) `CompareByTotal` |
| Lap times on the screen assume 10 splits per lap | [race_mode.cpp](../../src/race_mode.cpp) |
| Saving in the service menu stores the car as it was before this visit; repairs and setup of the visit are not in the file | [game.cpp](../../src/game.cpp) `StartRace`, [save_game.cpp](../../src/save_game.cpp) |
| The click area of "quit" in the service menu and of "back" in the network options reaches below the bottom of the screen: its lower edge is `42 * 607`, probably meant as a sum (inferred) | [service_menu.cpp](../../src/service_menu.cpp), [network_options_menu.cpp](../../src/network_options_menu.cpp) `BuildRects` |

## Drawing and models

| What | Where |
|---|---|
| Second texture coordinates of the file are ignored; the first are copied | [bmf.md](../formats/bmf.md#quirks) |
| The box of a mesh is computed with `else if`, so a value that sets the minimum is not tested for the maximum | [mesh_model.cpp](../../src/mesh_model.cpp) `ComputeBoundsAndSphere` |
| Walking through objects goes back one level only | [scene_object.cpp](../../src/scene_object.cpp) |
| Sorting compares addresses | [draw_queue.cpp](../../src/draw_queue.cpp) |
| Clamping of the second texture takes the bits of the first | 1.00 DLL |
| Copying a mesh leaks the old lists; list nodes are freed with the wrong `delete`; two flag bytes are not set | [mesh_model.cpp](../../src/mesh_model.cpp), [mesh_list.cpp](../../src/mesh_list.cpp), [model_cache.cpp](../../src/model_cache.cpp) |
| An image with more than 40 bits per pixel writes past the buffer | [vid_image.cpp](../../src/vid_image.cpp) |
| Cockpit view: the tilt is worked out in car axes but applied about the axes of the world, so its effect depends on the direction of travel (inferred) | [view_manager.cpp](../../src/view_manager.cpp), [cameras.md](cameras.md#fixed-views) |
| Hood view: the right axis is not normalised when the view is nearly along the up axis of the car | [view_manager.cpp](../../src/view_manager.cpp) |
| The smoke of the exhaust and the tyres ages twice as fast as time, so it lives half of its `lifetime` | [effects.md](effects.md#particles) |
| Cars without a separate trunk: the trunk's matrix for the rain drops is written into that of the hood | [car_rain.cpp](../../src/car_rain.cpp) `Render` |
| Water jumps every 65.536 s unless its speed is a whole number | [stage.md](stage.md#water) |
| The row of pace note signs shifts while one fades out, then jumps | [hud.md](hud.md#pace-notes) |
| The mean light for the shadow of a car counts green twice and leaves out blue: `(2 g + r) / 3`. It only reaches the alpha of the colour of the caster, which the blending does not use, so nothing is seen of it (inferred) | [parallel_shadow.cpp](../../src/parallel_shadow.cpp) `BuildColourLuts` |
| A video of 320 x 240 is decoded but never shown | [bink_video.cpp](../../src/bink_video.cpp) `Update` |

## Sound and input

| What | Where |
|---|---|
| A new 3D voice gets the volume 127 instead of the master volume, until the master volume or the sample changes | [sound.cpp](../../src/sound.cpp) `Play3D` |
| The lower end of the volume range is subtracted in the pitch formula, where that of the pitch range seems meant (inferred) | [car_sounds.cpp](../../src/car_sounds.cpp) `SoundPitchCurve`: `volRange.x` |
| Arcade races, and a car after its finish, have no impact sounds and no impact in the force feedback: the function returns before both when damage is off | [car_damage.cpp](../../src/car_damage.cpp) `ProcessContacts`: `damageEnabled` |
| The device list keeps a pointer to a local variable | [controller_input.cpp](../../src/controller_input.cpp) `EnumerateDevices` |
| A queue for typed text, with å ä ö on fixed keys, that nothing switches on or reads | [input.cpp](../../src/input.cpp); [platform.md](platform.md#keyboard-and-mouse) |

## Menus

The screens: [menus.md](menus.md).

| What | Where |
|---|---|
| Saving: a click on another slot while a name is typed saves to the clicked slot, but the question and the new name belong to the selected one, and `SetName` is not called | [slot_menu.cpp](../../src/slot_menu.cpp) `SlotMenu::Frame` |
| Names of players: typing that starts with a click does not keep the old name, so Esc brings back an older one | [player_name_menu.cpp](../../src/player_name_menu.cpp) `PlayerNameMenu::Run`: `scratch` |
| In the arcade the time trial entry is hidden, but its area still takes a click and starts the selected entry | [game_mode_menu.cpp](../../src/game_mode_menu.cpp) `GameModeMenu::Frame` |
| The demo cannot be reached: `g_startDemo` is only ever set to 0 | [game.cpp](../../src/game.cpp) `Game::RunDemo`, `RunMainMenu` |

## Files, settings, start

| What | Where |
|---|---|
| Missing save folders give an error at the end of a race | [platform.md](platform.md#settings-files-window) |
| Reading past the end of a file never returns: the loop waits for bytes that do not come, and the game hangs. Archives and loose files alike | [file.cpp](../../src/file.cpp) `File::Read`, [bzf.md](../formats/bzf.md#invalid-data-and-quirks) |
| Archive wins when reading, loose file wins when testing for existence | [file.cpp](../../src/file.cpp) |
| The slot list does not check the mark of the file; a failed load leaves the file open; sizes are trusted | [save_game.cpp](../../src/save_game.cpp), [savegame.md](../formats/savegame.md) |
| A missing text gives a null pointer | [language.cpp](../../src/language.cpp), [language.md](../formats/language.md) |
| No setting has a default; keys that nothing uses must exist | [config.cpp](../../src/config.cpp), [config-keys.md](../formats/config-keys.md) |
| Buffer of the parser is not freed on errors | [config.cpp](../../src/config.cpp) |
| Russia stage 6 always has the length 4.8; the last digit of the time of day is `time & 1` | [config-keys.md](../formats/config-keys.md#quirks-of-the-original) |
| Changing the renderer unloads the wrong DLL | [render_plugin_loader.cpp](../../src/render_plugin_loader.cpp) `SelectDevice` |

## Network

| What | Where |
|---|---|
| Lengths, player numbers and indexes in messages are not checked | [net_session.cpp](../../src/net_session.cpp) |
| Clock correction gives steps shorter than 4 ms | [net_race.cpp](../../src/net_race.cpp) |
| A negative clock correction smaller than `dt` is first applied with the wrong sign: `dt` grows and the remainder doubles each frame until it reaches `dt`, then it is taken off at once | [net_race.cpp](../../src/net_race.cpp) `NetRace::Update` |
