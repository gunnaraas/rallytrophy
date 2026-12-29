# Effects of a car: particles, rain, lamp glow, dirt

What a car draws besides its model: exhaust smoke, dust, tyre smoke, spray, sparks, rain on the body and the windows, the glow of the lamps, and the dirt on the paint. Skid marks and the
shadow are not described here. How to read the marks in brackets: [behaviour/README.md](../behaviour/README.md).

Each `Car` contains five particle emitters:

| Member | Class | Source | Made by |
|---|---|---|---|
| `exhaust` | `ExhaustSmoke` | [exhaust_smoke.cpp](../../src/exhaust_smoke.cpp) | engine |
| `dust` | `CarParticles` | [car_particles.cpp](../../src/car_particles.cpp) | wheels, stage key `<S>Effect1` |
| `tyreSmoke` | `TyreSmoke` | [car_tyre_smoke.cpp](../../src/car_tyre_smoke.cpp) | wheels, stage key `<S>Effect2` |
| `spray` | `WheelSpray` | [wheel_spray.cpp](../../src/wheel_spray.cpp) | wheels, stage key `<S>Effect2` |
| `sparks` | `CarSparks` | [car_debris.cpp](../../src/car_debris.cpp) | body scraping on a surface with `Sparks` |

`<S>` is the name of a surface ([config-keys.md](../formats/config-keys.md)).

## Particles in general

- A `Particle` ([car_particles.h](../../include/car_particles.h)) has position, velocity, rotation (0 to 1023 for a full turn), spin, size, age, lifetime, colour, `alphaScale`, a picture number
  (`frame`), and `gravity`. For the exhaust, tyre smoke and spray, `gravity` is not gravity but the growth of the size per second.
- All particles come from one shared free list, `g_particlePool` ([particle_pool.cpp](../../src/particle_pool.cpp)). It grows by 4096 particles at a time. Blocks are freed only at the end of the program.
- `Car::PlaceAt` removes all particles of the car.
- The pictures are cells of the track's `textures/particles.tga`. Smoke, dust and spray are blended by alpha, sparks are added to the picture. All use the stage's `ParticleColor` as emissive
  colour; dust particles also have it as vertex colour, the others are white.
- Except for sparks, a particle is a square that faces the camera; `size` is **half** its side. It is drawn only if its depth is between the near and the far plane.

## When particles are made

`Car::Update` calls [Car::EmitEffects](../../src/car_render.cpp) once per 0.02 s of simulated time, if `effectDetail` is not 0. A new particle is moved along its velocity to where it belongs at
the start of the frame, and gets the rest of the frame as its age, so the distance between particles does not depend on the frame rate. The particles themselves are moved once per frame, in
[Car::EndFrame](../../src/car_physics.cpp).

`effectDetail` is an option of the graphics menu, 0 to 2. For opponents it is limited by their own detail level to 0, 1, 1, 1, 1 (`g_opponentEffectLimit`), and for a ghost it is 0 (`Player::CreateCar` in [player.cpp](../../src/player.cpp)). The overall detail 0 to 4 sets it to 0, 0, 1, 2, 2 (`g_effectDetailByLevel` in [winmain.cpp](../../src/winmain.cpp)).

| `effectDetail` | Effects |
|---|---|
| 0 | none; the wipers and rain drops are not loaded either |
| 1 | exhaust, dust, tyre smoke |
| 2 | also sparks and spray |

Nothing is made or moved while `effectsSuspended` is set ([car_checkpoints.cpp](../../src/car_checkpoints.cpp)). In the cockpit view the five emitters are hidden.

All random numbers come from `rand()`, the same sequence as the rest of the game ([determinism.md](../behaviour/determinism.md)).

## Exhaust

Only if the model has an exhaust part. `level = GetRpmFraction() * throttle`. A particle is made if `rand() / 32767 > 0.5 - 0.25 * level`: half of the tries without throttle, three quarters at full load.

| | |
|---|---|
| lifetime | 1.0, but age advances at **twice** the time: 0.5 s |
| start size | 0.05 to 0.10 m |
| growth | 0.6 to 0.85 m/s |
| `alphaScale` | 0.1 + 0.15 * `level` |
| fading | in until 0.2 of the life, then linearly out |
| damping of the velocity | factor 0.1 per second |

Start velocity: 0.9 times the velocity of the car at the pipe, minus `forward * (0.5 * r + 1.8 * level + 3)`, plus random parts. `r` is random, 0 to 1.

## Dust

`Effect1` = n selects type n - 1 in `CarParticles::Spawn`. Types 4 and 5 make nothing.

Three quantities are compared with a low and a high limit: the slip velocity along the wheel, the speed of the car, and the slip velocity across the wheel, all without sign, in m/s. Below the
low limit a quantity adds nothing; reaching a high limit gives the largest chance. The chance is then multiplied by the rate.

| Type | Slip along | Speed | Slip across | Rate | Lifetime (s) | Size (m) | Gravity (m/s²) |
|---|---|---|---|---|---|---|---|
| 0, 1, 2 | 1 to 4 | 10 to 60 | 4 to 15 | 0.3 | 1.0 | 0.0175 | -9 |
| 3 | 1 to 4 | 10 to 60 | 4 to 15 | 0.8 | 1.0 | 0.0125 | -9 |
| 6, 7, 8 | 1 to 3 | 10 to 80 | 5 to 15 | 1 | 0.6 | 0.02 or 0.05 | -9 or -4 |
| 9 | 1 to 4 | 5 to 30 | 1 to 4 | 0.5 | 3 | 0.25 | -13 |
| 10 | 1 to 5 | 5 to 30 | 2 to 8 | 0.9 | 1 | 0.2 | -15 |
| 11 | 1 to 4 | 2 to 25 | 1 to 4 | 0.5 | 3 | 0.2 | -10 |

- Types 6 to 8 pick one of 16 pictures. The last four are small and heavy (0.02 m, -9), the others large and light (0.05 m, -4).
- Types 9 to 11 throw sideways only away from the car: wheels 1 and 2 to one side, the others to the other.
- Dust does not fade and is not slowed down by the air. It disappears at the end of its lifetime.

## Tyre smoke

`Effect2` = n selects kind n - 1, 0 to 4. The same three quantities each give 0 to 256 between their limits, and the sum is limited to 256 (`total`). A particle is made if
`(rand() & 0xff) < total / 2`, so at most every second try succeeds.

| Kind | Slip along | Speed | Slip across | Lifetime | Start size | Growth (m/s) | Damping per s | Fade-in |
|---|---|---|---|---|---|---|---|---|
| 0 | 1 to 4 | 5 to 40 | 4 to 35 | 3.5 | 0.2 | 0.5 to 0.6 | 0.5 | 0.1 |
| 1 | 1 to 4 | 5 to 40 | 4 to 35 | 3.5 | 0.2 | 0.3 to 0.4 | 0.5 | 0.1 |
| 2 | 1 to 4 | 5 to 30 | 1 to 5 | 2.0 | 0.5 | 1.0 to 1.7 | 0.35 | 0.1 |
| 3 | 1 to 5 | 5 to 30 | 2 to 8 | 1.0 | 0.3 | 0.6 to 0.9 | 0.5 | 0.1 |
| 4 | 1 to 4 | 2 to 30 | 1 to 4 | 2.0 | 0.5 | 1.1 to 1.9 | 0.3 | 0.25 |

Age advances at twice the time here too, so the real life is half the value. Fade-in is a part of the life. Kind 3 starts at the bottom of the tyre, the others at the centre of the wheel. The start
velocity is 0.85 times the velocity of the car at the wheel, minus `forward * slip along * 0.15`, plus small random parts. The vertical part is first multiplied by 0.5, 0.1, 0.05 and 0.1 for kinds 0, 2, 3 and 4;
for kind 1 0.1 m/s is added.

## Spray

Only kind 0 (`Effect2` = 1), and only above 12 m/s. The speed (12 to 40 m/s) and the two slip velocities (10 to 40 m/s each) give parts of 0 to 1; `t` is their sum, at most 1.
The chance per try is `t / 2`.

Lifetime 2 + 3 `t` seconds (age advances at the normal rate), start size 0.2 m, growth 0.9 + 0.7 `t` + up to 0.4 m/s, `alphaScale` 0.8 + 0.2 `t`, damping factor 0.35 per second, fade-in 0.4 of the life.

## Sparks

[car_body.cpp](../../src/car_body.cpp) keeps the contact of the body with the greatest friction work. Only contacts count that slide faster than 3 m/s on a surface whose `Sparks` is not 0. `Car::EmitEffects` then calls
`CarSparks::Emit`, which makes two sparks and sets a budget of 0.1. In the following calls without a new contact two sparks are made per call, and each call uses 0.02 of the budget.

- Lifetime 1.0 s, size 0.015 m, gravity -6.81 m/s² (a constant in the code, not the gravity of the physics).
- Direction: a cone of up to 45 degrees around the given normal, plus 1 m/s upwards.
- A spark is a streak from its place on the screen towards the place it has for the camera of the previous frame. The length is scaled by 0.03 / frame time, the tail has half the alpha. Alpha falls linearly with age.

## Rain on the car

`rainy` is set in `Car::AttachStage` if the stage's `WeatherEffect` is 1. The drops need `rain_drop.bmf` and the wipers `wipers.bmf` of the car; every shipped car has both.
They are loaded only if `effectDetail` is not 0 and the car's detail level has `hasInterior` (see the end of this page).

**Body** ([car_rain.cpp](../../src/car_rain.cpp)): 32 drops on the meshes `rain_body`, `rain_hood` and `rain_trunk`. Each lasts 0.25 s, becomes higher and fades. Its size is 0.015 to 0.07 m.

**Windows** ([window_rain.cpp](../../src/window_rain.cpp)): 128 drops on the vertices of `rain_window`, only in the cockpit view. A drop lasts 2 s, grows from a half size of 0.002 m to 0.012 m and
fades. It jumps to another random vertex when its time is over, or, keeping its age, when a wiper blade passes over it. For this the code compares the drop's distance and angle, seen from the pivot of the wiper,
with the inner and outer radius of the blade and the angle the blade has moved.

When it rains the moving wipers are drawn, otherwise the fixed part `wipers` of the model.

## Glow of the lamps

[CarLight](../../src/car_light.cpp): 12 lamps per car, made from parts of the model: three on each side in front, two rear, two brake, two reverse lamps. The pictures of the right-hand lamps are mirrored.

    alpha = clamp(cos ^ exponent * scale + bias)        cos: between the lamp's axis and the direction to the camera

Size, bias and exponent are the `Flare` keys of the car ([config-keys.md](../formats/config-keys.md)), `scale` is the stage's `FlareAlphaScale`. Nothing is drawn if `cos` is negative or alpha is at most
0.001, or if the lamp is not between the near and the far plane. The glow is a square in the plane of the lamp, not one that faces the camera; alpha is used for all four colour bytes.

[car_update_lights.cpp](../../src/car_update_lights.cpp) switches the brake lamps while braking and the reverse lamps in gear -1. Damaged lamps: [car-physics.md](../behaviour/car-physics.md).

## Dirt

`Car::UpdateDirt` ([car_render.cpp](../../src/car_render.cpp)) keeps four amounts, one for each dirt colour:

    w = clamp(speed / 60 + sqrt(|slip speed along| + |slip speed across|) / 6, 0, 1) * SplashRate * dt

This is done for every wheel on the ground whose surface has a `Splash` colour. `w` is added to that colour and subtracted from the other three. No amount goes below 0; if the sum is greater than 1 all are scaled so that it is 1.

## What is drawn from inside and outside

`Car::SetCockpitView` ([car_model_parts.cpp](../../src/car_model_parts.cpp)) exchanges the simple and the detailed interior and steering wheel and hides the five emitters. In the cockpit view the
driver and co-driver bodies and heads are not drawn, but arms, gauges and interior are. From outside, driver and interior are drawn only if the car's detail level has `hasInterior`
(`g_carDetailLevels` in [car.cpp](../../src/car.cpp)). A transparent car (ghost) has no lamps, glow, shadow, driver or interior.
