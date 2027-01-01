# Cameras

[view_manager.cpp](../../src/view_manager.cpp) (`ViewManager`, the race camera), [view_object.cpp](../../src/view_object.cpp) (`Camera`), [race_session.cpp](../../src/race_session.cpp) (keys and choice),
[car_mirror.cpp](../../src/car_mirror.cpp), [stage_sounds.cpp](../../src/stage_sounds.cpp) (`FindCameraZone`). Left-handed, y up, z forward; row vectors, rows right, up, forward.

There is one camera and one picture. There is no look-back, and no camera shake apart from the head movement in the cockpit.

## The nine views

Values come from `data/settings/camera.txt` (keys: [config-keys.md](../formats/config-keys.md#datasettingscameratxt)). View n is preset `Camera<n+1>`. Shipped values, metres in car axes (x right, y up, z forward), field of view in degrees:

| View | Name | LookAt | Position | Stiffness | Fov | Near |
|---|---|---|---|---|---|---|
| 0 | chase, near | 0, 1, 0 | 0, 1.8, -4.3 | 0.01 | 85 | 0.3 |
| 1 | chase | 0, 0.4, 10 | 0, 2, -5.1 | 0.01 | 85 | 0.3 |
| 2 | chase, far | 0, 1, 0 | 0, 2.2, -5.7 | 0.01 | 85 | 0.3 |
| 3 | front, looks back at the car | 0, 1.5, 0 | -1, 1, 3.5 | 0.01 | 82 | 0.3 |
| 4 | behind, right | -0.25, 1, 3.5 | 1.5, 1.5, -4.3 | 0.01 | 65 | 0.3 |
| 5 | beside | 0.7, 0, -5 | 1.2, 0.4, 0 | 0.0001 | 65 | 0.3 |
| 6 | hood | 0, -0.1, 3, from the hood point | `HoodLoc` of the car | 0.000001 | 90 | 0.1 |
| 7 | bumper | not used | `BumperLoc` | not used | 90 | 0.3 |
| 8 | cockpit | not used | `InteriorLoc` | not used | 85 | 0.15 |

The names are descriptions by the authors of this page. The near values are in the code. `HoodLoc`, `BumperLoc` and `InteriorLoc` are keys of the car's `car.ini` and replace the positions of the file when the camera gets
a car (`RaceSession::FollowPlayer`).

`ViewManager::look` is the point looked at, `eye` is the position of the camera. This page says *target* and *camera position*.

| | Value | From |
|---|---|---|
| far plane | the draw distance: 300 m in the code, 100 to 500 in the graphics menu | `RenderOptions::drawDistance`; [graphics_menu.cpp](../../src/graphics_menu.cpp) |
| far plane for the sky | 3000 | `Stage::RenderSky`, [stage.cpp](../../src/stage.cpp) |
| aspect argument | 1.0 | `SetPerspective(fov, 1, near, far, 1)`; what the angle means: [render-device.md](render-device.md) |

## Choosing a view

`GameOptions::selectedCamera` 0 to 5 means cockpit, hood, bumper, chase near, chase, chase far (`g_cameraViews = {8, 6, 7, 0, 1, 2}`). It is kept in the options.

| Input | Effect |
|---|---|
| camera button | next of these six, after the last the first; not in a replay |
| 1 to 6 | the same six directly, also stored as the option; in a replay 1 gives the bumper if the car is not the human's |
| 7, 8, 9 | views 3, 4, 5; only in a replay or after the race |
| 0 | automatic; only in a replay or after the race |
| gear up, gear down | next, previous car that exists; after the race, in replays of network and arcade races, and in the demo |

- Keys do nothing in race state 11 (choice of a replay slot).
- A race starts with the chosen view, a **replay with the automatic one**.
- After the race, if results are still missing, the camera changes to the driving computer or network player with the fewest splits passed (`FollowLastPlayer`) and to automatic.
- The cockpit exists only for the human's car; for others view 8 becomes 7.
- Changing the view or the car places the camera at once, without smoothing. The change also clears `hasPrevious`, so that rain and particles are not stretched along the jump.

## Following views (0 to 6)

**Target and camera position** (`GetPresetPosition`):

    f = forward of the car, y = 0, normalised             r = (f.z, 0, -f.x)
    P(v) = car.position + r * v.x + f * v.z,   y = car.position.y + v.y

So the camera does not roll or pitch with the car. If `f.x² + f.z² <= 0.001` (car vertical), `f` is the car's up axis, negated when the nose points up. View 6 uses the full matrix of the car instead.

**Smoothing** (`UpdateFollowCamera`), in every 4 ms step at the end of `Car::Update`, `dt` in seconds, for both points separately:

    k       = 1 - stiffness ^ dt
    offset += (P - car.position - offset) * k
    point   = car.position + offset

Only the offset is smoothed; the movement of the car is followed exactly. A stiffness of 0.01 means that 1 % of a difference is left after one second. It is an exponential approach, no spring.

**Pose** (`UpdatePose`), once per frame after the last step.

Views 0 to 5 first avoid the stage:

    p0 = centre of the car's box, in the world            d = camera position - p0
    t  = sweep of a sphere of radius 0.1 from p0 along d against the collision triangles
    if t < 0.999:
        h = p0 + d * t, with the height of the camera position
        camera position = h                    if the sweep from p0 to h is free (t >= 0.999)
                        = p0 + d * t           otherwise

This result is not fed back into the smoothing. Then:

    forward = normalise(target - camera position)
    right   = normalise((0,1,0) x forward)
    up      = forward x right

**Hood** (6): the position is rigid, `HoodLoc` through the car's matrix; only the target is smoothed. `right = normalise(car up x forward)` if `|forward . car up| < 0.9`. Otherwise `right = car forward x forward`
(negative product) or `-car forward x forward`, and this is not normalised: a small error of the original.

## Fixed views

**Bumper** (7): `BumperLoc` through the car's matrix, axes of the car.

**Cockpit** (8): the head moves with the acceleration.

    a = driver acceleration, car axes, 0 to 1 (below)
    position = InteriorLoc - (0.024 a.x, 0.027 a.y, 0.024 a.z)          through the car's matrix
    n        = normalise(-0.1 a.x, 1, 0.02 - 0.05 a.z)
    T.right = n x (0,0,1),   T.up = n,   T.forward = T.right x n        (T.right is not normalised)
    axes     = car axes * T

`a` is computed in car axes, but `T` is multiplied on the world side: with row vectors the product turns the finished axes about the **world's** axes. So braking tips the view forward only when the car drives along world z; in other
directions it rolls. Even with `a = 0` the fixed 0.02 tilts the view by 1.1° about the world's x axis: down when driving toward +z, up toward -z. This looks like an error of the original (inferred). `T * car axes` would be right.

`a` (`Car::cockpitCameraSway`, [car_animation.cpp](../../src/car_animation.cpp)):

1. `UpdatePointAccelerations`, every step: change of velocity of the driver's head point per second plus that of the car's centre, times a factor that grows from 0 at 0.1 m/s to 1 at 0.5 m/s. Smoothed: `s = 0.65 s + 0.35 new`.
2. `UpdateVisuals`, every frame: `|s| < 2`: 0; `|s| > 14`: unit vector; between: `unit * (|s| - 2) / 12`. Into car axes.
3. `a = a * keep + new * (1 - keep)`, `keep = 0.00002 ^ dt`.

It runs after `UpdatePose`, so the camera uses the value of the frame before.

In the cockpit view the car shows its detailed interior, steering wheel and arms, and hides its own spray, smoke, dust, debris and exhaust (`Car::SetCockpitView`).

## Automatic view

Used in replays and after the race. The stage has cameras in its model file ([bmf.md](../formats/bmf.md)): position, direction, `far`, field of view, `turning`.

`UpdateZone`, once per frame in `Car::BeginFrame`:

- Search the best camera (below). A camera other than the present one is taken when it was found again in 6 further frames, so the delay depends on the frame rate.
- None found: `rand() & 0xff > 0x80`: view 8, else `rand() % 9`; 8 becomes 7 if the car is not the human's.

`FindCameraZone`: the nearest camera whose distance to the car is below its `far`. A turning camera needs nothing else. A fixed one needs, with the offset of the car in the camera's axes:

    z >= 0,   |x| - 3 < z,   |y| - 3 < z

that is a cone of 45° with 3 m to spare, not its real field of view.

**Pose of a stage camera**

    target = car point (box centre x,  0.8 max.y + 0.2 min.y,  0.75 max.z + 0.25 min.z)
    fov    = that of the camera

- Turning: position of the camera, axes as for the following views, no obstacle test.
- Fixed: position and axes of the camera.
- If its name starts with "z" or "Z" the camera zooms: `fov = clamp(3 * radius / distance * pi / 2, 0.28274336, fov of the camera)`, `radius` = sphere of the car; at 1 m or less 0.28274336. No camera of the shipped stages has such a name.
- Near 0.3, far plane as above. The `far` of the camera is only used for the choice.

The 42 shipped stages (`stage<N>.bmf`) have 1101 cameras, 966 of them turning; `far` 20 to 218 m, field of view 0.16 to 1.75 rad. The 14 files `stage<N>c.bmf` hold cameras too, but the game does not use them.

## Mirror

`Car::DrawMirror`, after the scene, before the gauges. Only if the option is on, not in a replay, not after the race. It appears in every view.

| | |
|---|---|
| position | car point (box centre x, 0.85 max.y + 0.15 min.y, **max.z**), so at the front end of the car |
| axes | right and up of the car, forward negated: the picture is mirrored |
| field of view, near, far | pi / 2, 1, 100 |
| place on the screen | x 352, y 8, 320 x 80, times the screen scale (1 at 1024 x 768 (inferred)) |

The depth buffer is cleared inside the rectangle, `RS_MIRRORED` is 1 and the culling is turned round.
Drawn: stage, sky, rain and snow, the other cars with their lights and shadows, name tags; not the own car. All constants are in the code.

## Other things the camera does

- It is the listener for the sounds, updated about every 64 ms.
- The pose of the frame before (`previous`, `previousPosition`, `frameTime`) is kept for drawing rain and particles.
- The ghost car is drawn with `alpha = (distance to the camera - 10) * 0.02` (whole metres), so it fades out near the camera ([race_mode.cpp](../../src/race_mode.cpp)).
- `SpringFollower` ([spring_follower.cpp](../../src/spring_follower.cpp)) is not a camera: it moves a loose hood and trunk lid.

## Per-car positions

`InteriorLoc`, `BumperLoc` and `HoodLoc` in `car.ini` ([config-keys.md](../formats/config-keys.md)). Shipped: interior for example (-0.25, 0.93, 0); bumper x 0, y 0.55 to 0.85, z 1.165 to 1.656; hood (0, 1, 0.65) for most, (0, 1, 0.55) for cars 1 and 2,
(0, 1.2, 0.35) for 5 and 6, (0, 1, 0.525) for 19 and 20.
