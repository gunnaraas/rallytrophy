# Effects

Particles, tyre marks, dirt, rain and snow, lamps, shadows, reflections, sun. How the results reach the screen is in [render-device.md](render-device.md), the order within a frame in
[main-loop.md](main-loop.md#one-pass-of-racesessionraceloop), the keys of the stage file in [config-keys.md](../formats/config-keys.md). Marks as in [README.md](README.md#how-to-read-the-statements).
Lengths are metres, times seconds, colours 0 to 1 unless a line says otherwise.

## Detail settings

The graphics options are in `DetailOptions` ([rallytrophy.h](../../include/rallytrophy.h)). A car gets its own numbers when it is made, in `Player::CreateCar` ([player.cpp](../../src/player.cpp)):

| Car | Detail row | Effects | Reflections |
|---|---|---|---|
| local player | `g_detail.player` | `g_detail.effects` | `g_detail.reflections` |
| other cars | `g_detail.opponents` = n | at most {0, 1, 1, 1, 1}[n] | at most {0, 0, 1, 1, 2}[n] |
| ghost car | `g_detail.opponents` | 0 | 0 |

So only the local car can have effects level 2: sparks, spray and dirt belong to it alone, apart from the exception under [Dirt](#dirt-on-the-car).

The effects option is 0, 1 or 2. Level 0 has no particles, 1 has exhaust, dust and tyre smoke, 2 has sparks and spray too. Without valid saved options the program chooses it from the graphics card ([main-loop.md](main-loop.md#start)).

The detail row is one of the five of `g_carDetailLevels` ([car.cpp](../../src/car.cpp)):

| Row | Texture detail | Simple body | Simple tyres | Interior | Simple body for the shadow | Shadow picture (pixels) |
|---|---|---|---|---|---|---|
| 0 | 0 | yes | yes | no | yes | 64 |
| 1 | 1 | yes | yes | no | yes | 128 |
| 2 | 1 | no | yes | no | yes | 128 |
| 3 | 1 | no | no | yes | yes | 256 |
| 4 | 2 | no | no | yes | no | 256 |

A car that is not the local one never gets a texture detail above 1. The detailed interior is loaded for the local car in every row.

## Particles

Five emitters belong to each car: `dust`, `tyreSmoke`, `spray`, `exhaust`, `sparks`. All take their particles from one free list, `g_particlePool` ([particle_pool.cpp](../../src/particle_pool.cpp)). An empty pool grows by
4096 particles, so **there is no upper limit**; the memory is freed only at the end of the program.

A `Particle` ([car_particles.h](../../include/car_particles.h)) has position, velocity, rotation (1024 = a full turn), spin, size, age, lifetime, colour, `alphaScale`, a picture number `frame`, and `gravity`.
In exhaust, tyre smoke and spray `gravity` is not gravity but the growth of the size per second. All random numbers come from `rand()`, the sequence of the whole game ([determinism.md](determinism.md)).

### When

- Every 0.02 s of simulated time `Car::Update` ([car_physics.cpp](../../src/car_physics.cpp)) calls `Car::EmitEffects` ([car_render.cpp](../../src/car_render.cpp)), if the effects level of the car is not 0 and
  its effects are not suspended. Exhaust and sparks come first, then dust, smoke and spray for each wheel on the ground.
- The surface under the wheel decides: `Effect1` of the stage file, 1 to 12, is dust kind 0 to 11. `Effect2`, 1 to 5, is smoke kind 0 to 4; the value 1 makes spray as well. 0 is nothing.
- Once per frame `Car::EndFrame` moves everything by the time of the frame: spray, smoke, dust, sparks, exhaust. A new particle therefore starts with the position moved **back** by the time from
  the start of the frame to its step, and with the rest of the frame as its age. So the distance between particles does not depend on the frame rate.
- `effectsSuspended` stops both, and with them dirt, tyre marks and the damage by contacts. It is set while a network car is brought up to date from a received sample (`Player::ApplyReceivedSamples`).
- `Car::PlaceAt` removes all particles of the car.
- The cockpit view hides those of the own car ([cameras.md](cameras.md)).

### How they are drawn

Each particle is a square that faces the camera and turns about the line of sight. `size` is half its edge. It is drawn with `DrawQuad` if its depth is between the near and the far plane.
Sparks are streaks instead. All pictures are in one texture, `textures/particles.tga` of the track. Sparks are added to the picture (blending 5/2), the others are mixed with it (5/6);
the materials are made in `Stage::InitEnvironment` ([stage.cpp](../../src/stage.cpp)). Both have `ParticleColor` as emissive colour. Dust has it as vertex colour too, the others are white.

In the formulas `v` is the velocity of the car, `p` what the turning of the body adds to it at the start point (`CarBody::SpinVelocityAt`), `lon` and `lat` are `lonSlipVelocity` and `latSlipVelocity` of the wheel
(m/s), `r` a random number from 0 to 1, `F` and `R` the forward and right axes of the car. "Ramp lo-hi" is 0 up to lo, 1 from hi, linear between.

### Dust and stones

`CarParticles` ([car_particles.cpp](../../src/car_particles.cpp)). Colour `ParticleColor`, never transparent. Per frame: `position += velocity * dt`, then `velocity.y += gravity * dt`. No air drag.

The chance of one particle per wheel and step is `(ramp(|lon|) + ramp(speed) + ramp(|lat|)) * rate`; if one of the three is at its upper end the sum counts as 1. Otherwise the sum is not limited, so three values just
below their upper ends give a higher chance than one that has reached it.

| Group | `lon` | speed | `lat` |
|---|---|---|---|
| A | 1-4 | 10-60 | 4-15 |
| B | 1-3 | 10-80 | 5-15 |
| C | 1-4 | 5-30 | 1-4 |
| D | 1-5 | 5-30 | 2-8 |
| E | 1-4 | 2-25 | 1-4 |

| Kind | Group | Rate | Life | Size | Gravity | Spin (1/1024 turn per s) |
|---|---|---|---|---|---|---|
| 0, 1, 2 | A | 0.3 | 1 | 0.0175 | -9 | |
| 3 | A | 0.8 | 1 | 0.0125 | -9 | |
| 4, 5 | none: these kinds do nothing | | | | | |
| 6, 7, 8 | B | 1 | 0.6 | 0.02 for pictures 12 to 15, else 0.05 | -9 for pictures 12 to 15, else -4 | up to 512 either way |
| 9 | C | 0.5 | 3 | 0.25 | -13 | |
| 10 | D | 0.9 | 1 | 0.2 | -15 | up to 512 either way |
| 11 | E | 0.5 | 3 | 0.2 | -10 | up to 128 either way |

They start at the bottom of the tyre with `v * (0.7 + 0.25 r) + p`, in group B with `0.9 * (v + p)`; in group D the vertical part of this is multiplied by 0.2. To that comes, with `q = min(speed / 35, 1)` and a new `r` in each place (m/s):

| Group | Along `-F` | Along `R` | Upwards | Random, each axis |
|---|---|---|---|---|
| A | `0.2 * lon * r` | `0.3 * lat * r` | 2.5 | up to 0.75 either way |
| B | `0.1 * lon` | `0.1 * lat` | 1 | x 0.75, z 0.5 either way; y 0 to 1.5 |
| C | `0.15 * lon * r` | `0.15 * lat * r`, outward only | `3 + (0.2 * abs(lat) + 4 q) * r` | up to 0.25 either way |
| D | `0.1 * lon + 0.15 * lon * r` | `0.15 * lat * r`, outward only | `2 + (0.05 * abs(lat) + 1.5 q) * r` | up to 0.4 either way |
| E | `0.15 * lon * r` | `0.2 * lat * r`, outward only, and `q` outward | `3 + (0.2 * abs(lat) + 4 q) * r` | up to 0.25 either way |

"Outward only": wheels 1 and 2 take `lat` only if it is positive, wheels 0 and 3 only if it is negative.
Dust disappears at the end of its life without fading.

### Tyre smoke and dust clouds

`TyreSmoke` ([car_tyre_smoke.cpp](../../src/car_tyre_smoke.cpp)).

| Kind | `lon` | speed | `lat` | Life | Size at start | Growth per s | Velocity kept per s | Full at |
|---|---|---|---|---|---|---|---|---|
| 0 | 1-4 | 5-40 | 4-35 | 3.5 | 0.2 | 0.5 to 0.6 | 0.5 | 0.1 |
| 1 | 1-4 | 5-40 | 4-35 | 3.5 | 0.2 | 0.3 to 0.4 | 0.5 | 0.1 |
| 2 | 1-4 | 5-30 | 1-5 | 2 | 0.5 | 1 to 1.7 | 0.35 | 0.1 |
| 3 | 1-5 | 5-30 | 2-8 | 1 | 0.3 | 0.6 to 0.9 | 0.5 | 0.1 |
| 4 | 1-4 | 2-30 | 1-4 | 2 | 0.5 | 1.1 to 1.9 | 0.3 | 0.25 |

- `total` = sum of the three ramps, at most 1. The chance per wheel and step is `total / 2`.
- Kind 3 starts at the bottom of the tyre, the others at the centre of the wheel.
- Velocity: `0.85 * (v + p) - 0.15 * lon * F` plus a small random part. Before that is added, the vertical part is multiplied by 0.5, 0.1, 0.05, 0.1 in kinds 0, 2, 3, 4; kind 1 adds 0.1 m/s to it instead.
- Alpha rises linearly up to the share "Full at" of the life, then falls linearly to 0. Its peak is `0.5 * (0.45 * lonRamp + 0.53 * rest)` for kind 0, the same without the 0.5 for kind 1, and
  `0.345 * lonRamp + 0.65 * rest` for the others; `rest` = the other two ramps, at most 1.
- **The age advances by `2 * dt`**, so the smoke really lives half the time in the table.

### Spray

`WheelSpray` ([wheel_spray.cpp](../../src/wheel_spray.cpp)), only on surfaces with `Effect2` = 1, only at effects level 2, only above 12 m/s.
`t = min(1, ramp(speed, 12-40) + ramp(|lat|, 10-40) + ramp(|lon|, 10-40))`. Chance `t / 2`; life `2 + 3 t`; size 0.2, growing by `0.9 + 0.7 t` to 0.4 more per second; peak alpha `0.8 + 0.2 t`, reached at 0.4 of the life;
0.35 of the velocity is left after a second. It starts with 0.75 of the car's velocity, 0.15 m/s upwards and a random part to the sides. Its age runs at the normal rate.

### Exhaust

`ExhaustSmoke` ([exhaust_smoke.cpp](../../src/exhaust_smoke.cpp)), if the model has the point `ext_pipe01`. `level = rpm fraction * throttle`; one puff per step if `r > 0.5 - 0.25 * level`, so the engine smokes in
idle too. Velocity `0.9 * (v + p) - F * (3 + 1.8 * level + 0.5 r)` and a random part. Start size 0.05 to 0.10, growth 0.6 to 0.85 per second, 0.1 of the velocity is left after a second.
Peak alpha `0.1 + 0.15 * level`, reached at 0.2 of the life, then linearly to 0. Its age also runs twice as fast: a life of 1 lasts 0.5 s.

### Sparks

`CarSparks` ([car_debris.cpp](../../src/car_debris.cpp)), only at effects level 2. The collision notes the contact with the most friction work since the last 0.02 s step, among those on a surface with `Sparks` that slide faster than 3 m/s
([car-physics.md](car-physics.md#collision-with-the-stage)).

- A new contact makes two sparks and sets `budget` to 0.1. Each following step without one takes 0.02 from the budget and makes up to two more, until it is used up; the last step may make only one.
- Velocity: `cos(t) * 2.5 r` m/s along the contact normal and `1.8 * sin(t)` m/s across it in a random direction, `t` random from 0 to 45°; then 1 m/s upwards. As `r` can be near 0, the angle to the normal can be larger than 45°.
- Life 1, size 0.015, gravity -6.81 (a constant of its own, not that of the physics), alpha `1 - age / life`.
- A spark is drawn as a streak: the way it moves on the screen in 0.03 s, seen from the moving camera. The end it comes from has half the alpha.

## Tyre marks

`Car::UpdateTyreTracks` ([car_render.cpp](../../src/car_render.cpp)) every 0.02 s and at least once per frame, not for transparent cars; `SkidMarks` ([skid_marks.cpp](../../src/skid_marks.cpp)), one object per wheel.

- A mark needs a wheel on the ground, a surface whose `Skidmark` is not 0, and `combinedSlip >= 2.5` (from `Wheel::UpdateForces`).
- `alpha = min(1, (combinedSlip - 2.5) * 0.1)`. The mark is as wide as the tyre. It lies `tireRadius - 0.015` below the centre of the wheel along the contact normal.
- The current piece grows with the wheel. When it is longer than 0.5 m, or the kind changes, a new one begins that continues it. When a mark ends, its last piece is dropped if it is at most 0.05 m long; the pieces before it stay.
- **Limit**: a ring of 128 pieces per wheel at effects level 2, 64 at level 1; the oldest is overwritten. Marks do not fade with time. At level 0 the ring still runs, with 32 pieces, but nothing is drawn.
- Picture: `SkidMark1.tga` of the track, coloured with `SkidMarkColor`. `Skidmark` 1 to 4 chooses the column of the texture; along the mark it repeats every 0.5 m.
- `Car::ResetState` clears them.

## Dirt on the car

`Car::UpdateDirt` ([car_render.cpp](../../src/car_render.cpp)), every simulation step. Four amounts, one for each `Splash` value 1 to 4. For each wheel on a surface with `Splash` k:

```
w = clamp(speed / 60 + sqrt(|lonSlipSpeed| + |latSlipSpeed|) / 6, 0, 1) * SplashRate[k] * dt
amount[k] += w;  the three others -= w      (never below 0; if the sum is above 1 all are divided by it)
```

`Car::UpdateVisuals` ([car_animation.cpp](../../src/car_animation.cpp)) mixes the four `SplashColor` by these amounts into the factor colour of the paint, which carries `dirt.tga` as a further texture (effect files `Dirt*`).
This needs effects level 2, or, for any car that is not the local one, detail row 4 with the effects option at 2. `Car::ResetState` and `Car::ClearDirt` (start of a race and of a replay) clean the car.

## Rain and snow

`WeatherEffect` of the stage file: 1 makes `RainEffect` with 1024 drops and 512 splashes, 2 makes `SnowFall` with 4096 flakes. Both are drawn once per frame and do nothing if the effects option is 0.
The mirror shows them too: `Car::DrawMirror` calls `Stage::UpdateWeather` again with a time step of 0, so nothing falls twice.

**Rain** ([rain_effect.cpp](../../src/rain_effect.cpp)). The drops fill a cube of 40 m around the camera; one that leaves it on one side comes back on the other. They fall at 30 m/s.
Each is a strip 0.03 m wide and as long as its way relative to the camera in 0.05 s, so the rain slants when the camera moves. Only drops more than 1 m in front of the camera are drawn.

A splash counts down 255 ms. Then it moves to a random place on a random collision triangle, 0.02 m above it. The triangles are those of the surfaces 0 to 14 that reach into the box of 40 m around the camera; on a large one the place can be farther away than that. Half its edge grows from 0.025 to 0.085 while its alpha falls from 1 to 0.
The triangle is chosen without regard to its area, so small triangles get more splashes for their size.

**Snow** ([snow_fall.cpp](../../src/snow_fall.cpp)). With the effects option at 2 the box is 30 x 25 x 30 m; else 15 x 12.5 x 15 m with 512 flakes. Each flake falls at 0.7 to 2.2 m/s and
circles with a radius of 0.2 m, at up to a quarter turn per second. It is a square of 0.05 m with one of four pictures. The option is read when the stage is loaded.

**On the car.** `Car::LoadWipers` and `Car::LoadRainDrops` ([car_animation.cpp](../../src/car_animation.cpp)) load the parts if the effects level of the car is not 0, its detail row has an interior, and the car has `wipers.bmf` and `rain_drop.bmf`.
They are shown if `WeatherEffect` is 1. Then the moving wipers replace the fixed ones of the model.

- [car_rain.cpp](../../src/car_rain.cpp): 32 splashes on random vertices of the meshes `rain_body`, `rain_hood` and `rain_trunk`, each 0.25 s long. The final size is 0.015 to 0.07 m; a splash grows from 0.2 of it to the whole and fades to 0.
- [window_rain.cpp](../../src/window_rain.cpp): 128 drops on random vertices of `rain_window`, only in the cockpit view, each 2 s long. Half the edge grows from 0.002 to 0.012 m, the alpha falls from 1 to 0.
  When a wiper passes over its vertex, a drop jumps to another one and keeps its age. The wiped area is a ring sector around the pivot of the wiper, between two radii.

## Lamps

`Car::UpdateLights` ([car_update_lights.cpp](../../src/car_update_lights.cpp)) switches them, `CarLight::Render` ([car_light.cpp](../../src/car_light.cpp)) draws the glow. Twelve lamps: three front left, three front right,
two rear, two brake (while braking), two reverse (in gear -1). The pictures of the right-hand lamps are mirrored. Broken lamps stay dark ([car-physics.md](car-physics.md#damage)). Transparent cars show none.

```
f = cosine between the axis of the lamp and the line to the camera      (behind the lamp: nothing)
a = f ^ exponent * scale + bias        limited to 1; nothing at 0.001 or less
```

`scale` is `FlareAlphaScale` of the stage; exponent, bias and size come from the car's file. The glow is a square of half edge `size` in the plane of the lamp, added to the picture with the grey value `a`. It does not turn to the camera,
and objects in front of it are the only thing that hides it. The lit glass is a copy of the lamp's mesh pushed out by 0.008 m; it exists only for the materials `#E1 rearlight_left`, `#E1 rearlight_right`, `#E1 headlight_left` and `#E1 headlight_right`.

One spot light per car lights the scene: colour (1, 1, 0.85), range 150 m, cone angles `theta` 0.0873 and `phi` 1.0472 (5° and 60°; Direct3D counts the whole cone, so 30° to each side (API)), strength `DriveLightIntensity`. `DriveLightColor` of the car's file is set and at once overwritten.
Cars in detail row 0 other than the local one have none.

The light is on only in the stages that a fixed table in the program marks (`g_stageDriveLights`, `RaceMode::HasDriveLights`), in every mode; no option changes this. In those it goes off if all front lamps are broken, but only at expert level outside network, arcade and time trial.

## What is hidden from inside, outside and on transparent cars

`Car::SetCockpitView` and `Car::BuildVisibleParts` ([car_model_parts.cpp](../../src/car_model_parts.cpp)):

| View | Shown | Hidden |
|---|---|---|
| Cockpit | detailed interior and steering wheel, arms, needles, hood, drops on the window | the five emitters, wheels, trunk lid, bodies and heads of driver and co-driver |
| Outside | simple interior and steering wheel, driver, co-driver and arms, if the detail row has an interior; hood and trunk lid | needles, drops on the window |
| Transparent car | body with wheels, hood and trunk lid | lamps, glow, shadow, driver, co-driver, arms, interior, steering wheel, needles; the drive light of a player of kind 2 |

## Shadow of the car

`ParallelShadow` ([parallel_shadow.cpp](../../src/parallel_shadow.cpp)); the general idea is in [render-device.md](render-device.md#shadow-and-reflection). A car has it if its effects level is not 0 (so a ghost car has none)
and the effect file `Shadow` works.

- The picture is made in `Car::DrawCar`, before the scene; it is put on the road in `Car::RenderShadow`, after the stage and the cars (`DrawContext::DrawViews`) and before the name tags.
- Light: the first one of the frame's list, normally the sun. Casters: the body, or its simple version by the detail row, and four simple tyres.
- Receivers: the triangles of opaque stage meshes that face the light and lie within the reach of the shadow. Other cars receive none.
- What is on the screen is multiplied by the shadow (blending 1/3). For each colour, with `c` the vertex colour of the road and `a` = `AmbientColor`: the shadow picture holds `0.9 a` in the shadow and 1 outside, and the vertices of the
  receiver carry `0.9 a / (c + a) - 0.9 a`, or 0 where `c > 1 - a`. The two are **added** (`colorOp` 7). So the factor in the full shadow is `0.9 a / (c + a)`, or `0.9 a` on bright ground: ground that is already dark is darkened less.
- The mesh for the road has room for 1024 vertices and 3072 indices. **The program does not check this.**

**Brightness of the car.** The stage does not shade the car, the ground does: `Car::SunFactor` ([car_sun_factor.cpp](../../src/car_sun_factor.cpp)) takes the green vertex colour of the nearest triangle below the middle of the car, 1 if there is none.
`Car::UpdateLighting` maps it from `ShadowRange` to `ShadowScale`, limited to 0..1, and sets it as the diffuse colour of all materials of the car. Only for cars in view.

## Reflections

| Level | What |
|---|---|
| 0 | none |
| 1 | a fixed picture, `CarBodyEnv<N>.tga` of the stage. [reflection_updater.cpp](../../src/reflection_updater.cpp) works out its texture coordinates from the camera and the normals. Despite its name it has nothing to do with the shadow |
| 2 | a cube map of what is around the car, [car_environment_map.cpp](../../src/car_environment_map.cpp) |

How the cube map is made is in [render-device.md](render-device.md#shadow-and-reflection). It has no fog. Only cars in view, or in the mirror of the player, renew theirs.

## Sky and sun

`Stage::RenderSky` ([stage.cpp](../../src/stage.cpp)) draws the sky model first in the frame, centred on the camera, with a far plane of 3000 and without writing depth. Then the sun: `Sky::Render` ([sky.cpp](../../src/sky.cpp)) puts the
`GlowMap` picture in the direction of the object `sun` of the sky model. Only stages with `LensFlare` have it.

At the end of the frame `Sky::Update` draws the lens flare. There is room for 16 rings (not checked by the program):

- Visibility is 1 minus what covers a ray of 150 m toward the sun. Leaves count by the alpha of their texture (`TraceRay`, [trace_ray.cpp](../../src/trace_ray.cpp)). The flare appears at once and fades out over at least 1/8 s.
- Only the first two rings are drawn unless effects **and** reflections are both on.
- Ring k: `alpha = a ^ sharpness * visibility`, where `a` is 1 with the sun in the middle of the picture; nothing at 2/255 or less. Its place is the place of the sun, measured from the middle, times its own factor.

The class is called `Sky`, but it draws neither sky nor clouds.
