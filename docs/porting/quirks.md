# Quirks and bugs of the original

**Keep** = changes how the game drives or plays. **Fix** = safe to correct. **Choose** = the original has no defined behaviour.

## Physics

| What | Where | Advice |
|---|---|---|
| Gravity is 1.5 g while no wheel touches the ground | [car_physics.cpp](../../src/car_physics.cpp) `Car::PhysicsStep` | keep |
| Handbrake force ignores brake damage | same file, `SetupBrakes` | keep |
| Collision puts the car back and scales contacts instead of solving them | [car_body.cpp](../../src/car_body.cpp) `CarBody::Respond` | keep |
| No friction between cars | same file, `ResolveContacts` | keep |
| "No hit" is tested as `< 1.0` in one place and `!= 1.0` in another | same file, `Collide` | keep |
| `-0.0` counts as negative in many tests | whole physics | keep if bits matter |
| `exp` is written out and less exact than the library | `Car::PhysicsStep` | keep if bits matter |
| Aligning torque limit of the wheel has no effect: the value compared with it is never written | [car_animation.cpp](../../src/car_animation.cpp) `UpdateVisuals` | fix by removing |
| `WheelDisplacement` of the first car drawn is used for all cars | [car_animation.cpp](../../src/car_animation.cpp) | fix; only visible |

## Computer drivers

| What | Where | Advice |
|---|---|---|
| Vector times matrix uses the address of the matrix instead of its contents, so the turned direction is meaningless | [scene_transform.cpp](../../src/scene_transform.cpp) `operator*(Vec3, SceneTransform)`, used by [ai_obstacles.cpp](../../src/ai_obstacles.cpp) | choose |
| `idx` is never set if no corner is better than the start value | [ai_obstacles.cpp](../../src/ai_obstacles.cpp) `ObstacleSideDistance` | choose |
| Four angles can stay unset | same file, `AvoidObstacles` | choose |
| Never reset for driving on an illegal surface: the test is `stuckState == 4000`, the state is 4 | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdateStuck`; the player's version in [car_checkpoints.cpp](../../src/car_checkpoints.cpp) is right | keep; a fix changes races |
| Wander gets a new target only on exact equality | [ai_driver.cpp](../../src/ai_driver.cpp) `UpdateWander` | keep |
| `ProportionalSteer` ignores its argument | same file | fix |
| `brakingAllowed` holds rubbish values in some stages; the test is "not 0" | [ai_path.cpp](../../src/ai_path.cpp), [stage-data.md](../formats/stage-data.md) | keep the test |

## Time and replays

| What | Where | Advice |
|---|---|---|
| Busy loop, no limit for `dt` | [race_session.cpp](../../src/race_session.cpp) `RaceLoop` | fix |
| Timer of whole milliseconds, wraps after 49.7 days | [timer.cpp](../../src/timer.cpp) | fix |
| Between samples the handbrake is taken from the brake value | [rec_pool.cpp](../../src/rec_pool.cpp) | keep for old replays: they were seen that way. The stored handbrake is right |
| The recorder can skip a sample at its start | [rec_pool.cpp](../../src/rec_pool.cpp), [recorder.md](../formats/recorder.md) | keep when reading |

## Drawing and models

| What | Where | Advice |
|---|---|---|
| Second texture coordinates of the file are ignored; the first are copied | [bmf.md](../formats/bmf.md#quirks) | keep, or the picture changes |
| The box of a mesh is computed with `else if`, so a value that sets the minimum is not tested for the maximum | [mesh_model.cpp](../../src/mesh_model.cpp) `ComputeBoundsAndSphere` | keep if collisions must be equal (not checked how far it matters) |
| Walking through objects goes back one level only | [scene_object.cpp](../../src/scene_object.cpp) | check with deep models (not checked) |
| Sorting compares addresses | [draw_queue.cpp](../../src/draw_queue.cpp) | fix |
| Clamping of the second texture takes the bits of the first | 1.00 DLL | choose |
| Copying a mesh leaks the old lists; list nodes are freed with the wrong `delete`; two flag bytes are not set | [mesh_model.cpp](../../src/mesh_model.cpp), [mesh_list.cpp](../../src/mesh_list.cpp), [model_cache.cpp](../../src/model_cache.cpp) | fix; no effect |
| An image with more than 40 bits per pixel writes past the buffer | [vid_image.cpp](../../src/vid_image.cpp) | fix |

## Sound and input

| What | Where | Advice |
|---|---|---|
| A new 3D voice starts at full volume until its volume changes | [sound.cpp](../../src/sound.cpp) | fix |
| The device list keeps a pointer to a local variable | [controller_input.cpp](../../src/controller_input.cpp) `EnumerateDevices` | fix; seems unused |
| å ä ö on fixed keys | [input.cpp](../../src/input.cpp) | fix |

## Files, settings, start

| What | Where | Advice |
|---|---|---|
| Missing save folders give an error at the end of a race | [platform.md](platform.md#settings-files-window) | fix: create them |
| Reading past the end of an archive entry does not fail | [file.cpp](../../src/file.cpp), [bzf.md](../formats/bzf.md#quirks) | fix |
| Archive wins when reading, loose file wins when testing for existence | [file.cpp](../../src/file.cpp) | keep |
| The slot list does not check the mark of the file; a failed load leaves the file open; sizes are trusted | [save_game.cpp](../../src/save_game.cpp), [savegame.md](../formats/savegame.md) | fix |
| A missing text gives a null pointer | [language.cpp](../../src/language.cpp), [language.md](../formats/language.md) | fix |
| No setting has a default; keys that nothing uses must exist | [config.cpp](../../src/config.cpp), [config-keys.md](../formats/config-keys.md) | fix |
| Buffer of the parser is not freed on errors | [config.cpp](../../src/config.cpp) | fix |
| Russia stage 6 always has the length 4.8; the last digit of the time of day is `time & 1` | [config-keys.md](../formats/config-keys.md#quirks-of-the-original) | choose |
| Changing the renderer unloads the wrong DLL | [render_plugin_loader.cpp](../../src/render_plugin_loader.cpp) `SelectDevice` | does not apply |

## Network

| What | Where | Advice |
|---|---|---|
| Lengths, player numbers and indexes in messages are not checked | [net_session.cpp](../../src/net_session.cpp) | fix |
| Clock correction gives steps shorter than 4 ms | [net_race.cpp](../../src/net_race.cpp) | choose |

## Misleading names

| Name | What it really is |
|---|---|
| `Force 64-bit precision` in [fpu_control.cpp](../../src/fpu_control.cpp) and [fpu_control.h](../../include/fpu_control.h) | sets 24-bit precision |
| `Player::roundState` | the kind of player: 0 human, 1 computer driver on the track, 2 ghost, 3 computer driver who exists only in the results (from the constructors in [player.cpp](../../src/player.cpp)) |
| `airborne` in `Car` | the body touches the stage |
| `Wheel::touching` | the wheel is driven |
| `CarInput::StepFollowedPlayer` | gear up or down: the value goes to `Drivetrain::ShiftBy` |
| `reactionTorque` in `Drivetrain` | the inertia of the engine and gears seen by the wheels |
| `compress` of a spring | distance from the top; large = extended |
| `lamp0` to `lamp3` in `Car` | front, rear, left and right window; the texture changes when they break |
