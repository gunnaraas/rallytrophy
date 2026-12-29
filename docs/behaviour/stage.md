# Stage

How a stage is loaded, how it is cut into cells, what is drawn of it, what moves in it, and how the game asks for the ground. The class is `Stage` ([stage.h](../../include/stage.h)); most of the code is in
[stage.cpp](../../src/stage.cpp). File layouts: [bmf.md](../formats/bmf.md) (models), [stage-data.md](../formats/stage-data.md) (binary data), [config-keys.md](../formats/config-keys.md) (text files).
Rules that use the stage (gates, reset, signs): [race-rules.md](race-rules.md). Marks as in [README.md](README.md#how-to-read-the-statements).

## Loading

`Stage::Stage`, in this order. `<N>` is the stage number, all paths start at `data/tracks/track<1-5>/`.

| Step | What |
|---|---|
| 1 | Texture size from the track detail: 0 reduces to a quarter, 1 to a half, 2 and 3 keep the size ([render-device.md](render-device.md#textures)) |
| 2 | `LoadConfig`: `data/stage<N>.txt`, `data/stagetimes<N>.ini` |
| 3 | Default start places; the text of the loading screen |
| 4 | `models/stage<N>.bmf` and `models/stage<N>sky.bmf` |
| 5 | Sky model: the object `sky` is kept; the position of `sun` becomes `sunPosition`, else it is (0, 1000, 0) |
| 6 | Objects, track blocks and named parts are sorted out, see below |
| 7 | Grid; `models/stage<N>c.bmf`, the collision |
| 8 | `LoadReset`, `LoadSoundFiles` (pace notes, sound points) |
| 9 | `Build`, `FillCells`: everything into the grid |
| 10 | `ScanEffects`: water; `LoadSounds`: background, random and surface sounds |
| 11 | Vertex buffers (`modelCache`); `InitEnvironment`: sun, weather, materials of tyre marks, particles and city lights |
| 12 | The racing line `data/stage<N>.ai`, only if the caller asks for it; `Load`: animals; `Reset` |

A collision object without vertices or triangles throws an exception ("collision mesh ... has no vertices", "... has no triangles").

### The colours of the stage

- The vertex colours of all stage models are multiplied by `SunColorStatic` once, at load, and cut off at 255 (`ModelObject::TintVertices`). Materials with a red emissive part above 0.5 are left out.
  The stage gets its light from these colours: the sun does not light it, because its light mask is 126 and that of the stage objects is 1. The head lamps of the cars do.
- The directional light of the model is the sun for cars and animals. It gets the colour `SunColorDynamic`, and its horizontal direction is turned so that it comes from `sunPosition`. Its slope stays that of the model.

### Named parts

Parts without a parent are looked at by type and name, without regard to case:

| Part | Becomes |
|---|---|
| camera | replay camera zone; a name with `z` at the start switches the automatic zoom on ([cameras.md](cameras.md)) |
| directional light | light in every cell |
| spot light | city light, below |
| `split<c><NN>` | gate NN (two digits from the seventh letter on), `Stage::AddSplit`; the number of gates per lap is the highest NN + 1 |
| `start`, `start<c><N>` | start place 0 or N, `Stage::AddStart` |
| `sign_*` | loose sign, 150 kg, collision box |
| `checkpoint*` | loose post, 25 kg, collision shape with a ridge on top |
| others | plain object; with the flag 0x40 (fine detail) only if the track detail is 3 |

For the sizes of a gate see `AddSplit` ([stage_sounds.cpp](../../src/stage_sounds.cpp)): the line runs along the x axis of the part, at the height of its origin; the radius is 1.1 times the distance of its `max.x` from the origin.

## The grid

The track file gives the box of the stage and the size of a cell (50 x 50 m). Each `StageCell` ([stage_cell.h](../../include/stage_cell.h)) first gets the things whose centre lies in it. A position outside the grid
counts to the nearest cell at the edge (`CellCoords`).

`Stage::Build` prepares the plain objects:

- Objects are turned into world coordinates ("baked"), except lights, city lights and objects that always face the camera.
- An object whose sphere touches the sphere of the **first** track block of its cell is attached to this block, and from then on is culled with it. The flag 0x20 prevents it, and directional lights are never attached.

`Stage::FillCells` then writes, for each cell, lists of all things **near** it ([timed_lists.cpp](../../src/timed_lists.cpp)). During the race only the list of one cell is read:

| List | A thing is in it if its distance from the centre of the cell is below half the diagonal of a cell plus |
|---|---|
| track blocks, objects | 1.42 * draw distance + its radius |
| collision models | 15 m + its radius |
| reset points | 100 m |
| pace notes | 25 m |

Directional lights are in all cells. Blocks and objects are sorted by distance minus radius, the nearest first; the other lists are not sorted. Distances are horizontal. The draw distance is read when the stage is loaded, so these lists keep the old one until the next load.

## What is drawn

Nodes, their tree, bounds and flags: [scene-object.md](../analysis/scene-object.md). Once per camera:

1. `Stage::CollectVisible` takes the lists of the cell the **camera** is in, all signs and posts, and the animal if there is one. The race adds the cars.
2. `DrawContext::UpdateWorldTransforms` works out the places. Objects with the flag 0x10 (trees) take the axes `Camera::basis`: they turn about the vertical only.
3. `DrawContext::CullViews` ([draw_context.cpp](../../src/draw_context.cpp)) walks through each object and what is attached to it, at most 128 levels deep, and tests against the view ([view_frustum.cpp](../../src/view_frustum.cpp)).
4. `DrawContext::DrawViews` sets the ambient light, the fog and the lights, then draws baked objects, then the others. Both only fill the queue; the order on the screen is in
   [render-device.md](render-device.md#order-of-drawing).

| Object | Test |
|---|---|
| baked | first the box around it and its children. Outside: the children are skipped too. Then its own sphere, or its box if it has none |
| others | its own sphere; hidden ones (flag 1) are left out, but their children are tested; flag 2 skips the children too |
| lights | sphere + 25 m |

The sphere test: inside if the camera is in the sphere; else distance, near and far plane, and the four sides. There is no test for things hidden behind others.

Each object chooses its lights itself (`SceneNode::LightMask`, [scene_object.cpp](../../src/scene_object.cpp)): the mask must fit; a directional light always counts; a spot light if the object is in its range and in a cone of 30° to each side of its axis
(`u² + v² <= w² / 3`; the radius of the object is first taken off `u` and `v` and added to `w`).

Fog: `FogMode`, `FogColor`, `FogRange` and `FogDensity` of the stage, if the fog option is on. The sky has none.

## City lights

Spot lights in the model light nothing. Each becomes a `CityLight` ([city_light.cpp](../../src/city_light.cpp)), two pictures that are added to the scene:

- `cityglow.tga`: a square of 3 x 3 m that faces the camera, 1 m nearer to it than the lamp. Always drawn if it is before the near plane.
- `cityflare.tga`: a rectangle of 3 x 1.5 m in the plane of the lamp, seen only from its front. Brightness = cosine between the axis of the lamp and the line to the camera. It is drawn twice, with the picture
  turned by the same angle in opposite directions; the angle depends on where the lamp is seen, so the rays move as the car passes.

The materials do not depend on `FlareAlphaScale`.

## Water

`Stage::LoadEffect` looks at each material of the track blocks and objects. The kind is `effectKind` of the material; the names `waterfall_1`, `waterfall_2` and `water` set 2, 3 and 6.

| Kind | Textures in `data/global/effects/` | Numbers from | Effect file |
|---|---|---|---|
| 2, 3 waterfall | `waterfall_1.tga` and `waterfall_2.tga`, both for either kind | `waterfall.ini`, keys `Fx1*` or `Fx2*` | WaterFall |
| 4 river | `river1_1.tga`, `river1_2.tga` | `river1.ini` | WaterFall |
| 5 river | `river2_1.tga`, `river2_2.tga` | `river2.ini` | WaterFall |
| 6 lake | its own, and 32 pictures `water_loop1000.tga` to `water_loop1031.tga` | `lake.ini` | Lake |

The texture coordinates are worked out on the processor, once per frame and only when the mesh is drawn. `T` is `g_raceLoopTime & 0xffff` in ms, `u, v` are the coordinates in the file.

**Waterfall and river**, [tex_scroller.cpp](../../src/tex_scroller.cpp), with scale and speed {x, y}:

```
layer 1:  (u * scale.x,  v * scale.x - speed.x * T / 65536)
layer 2:  (u * scale.y,  v * scale.y - speed.y * T / 65536 + 0.5)
```

**Lake**, [water_animator.cpp](../../src/water_animator.cpp):

```
layer 1:  (u, v) * scale.x - speed1 * T / 65536
layer 2:  (u, v) * scale.y - speed2 * T / 65536 + 0.5        picture  round(T * FxAnimSpeed / 2048) & 31
```

So a speed counts repeats per 65.536 s, and at the end of this time the water jumps unless the speed is a whole number. x and y of the scale belong to the two layers, not to the two directions.

## Animals

[stage_animals.cpp](../../src/stage_animals.cpp). Only in rallies, time trials and their replays, not in arcade or network games, only if the wildlife option is on and the stage has an `.apf` file. One animal at a time.

**Appearing** (`Stage::UpdateAnimal`, once per frame after the start). Among the paths not used yet, it takes the one whose start is nearest to the player's car and between `AnimalActivateDistance - AnimalScareDistance` and
`AnimalActivateDistance` away (horizontal). This path is then used up for the race, whether an animal comes or not: it comes if `rand() & 0x3ff` is at most `AnimalPropability * 1023`.

**Walking.** In a straight line from the start to the end of the path, then it disappears. `d` is the distance to the player's car, `S` = `AnimalScareDistance`:

| `d` | Speed |
|---|---|
| up to S | `AnimalSpeed.y` |
| S to 2 S | linear between |
| from 2 S | `AnimalSpeed.x` |

The phase of the animation grows by `AnimalAnimationSpeed * speed / AnimalSpeed.x` per second. The ground is probed under its front and its back end, from 10 m above to 10 m below; it gets the slope and the middle height of the two points.
If one probe finds nothing it stays at the height of the path.

Cars do not collide with it: no code of the collision asks for it. The co-driver may shout when it is within 80 m (`Car::UpdateSounds`, [car_sounds.cpp](../../src/car_sounds.cpp)).

A recording notes the path and the time of each animal; a replay uses this list instead of the search and of `rand()`.

## Signs and posts

Motion: [race-rules.md](race-rules.md#loose-signs-and-posts). They are not in the grid: each picture and each step handles all of them.

## Sounds of the stage

`Stage::LoadSounds`, `UpdateAmbient` ([stage_sounds.cpp](../../src/stage_sounds.cpp)). `data/stage<N>.snd` names one looping background sound and up to eight random ones. A random sound waits a time between its two `Delay` values (s), then plays
with a volume between its two `Volume` values. Its first wait is a random part of the longer delay. The sound points of `.spf` play all the time in a loop.

## Collision mesh and asking for the ground

**Building.** Each block and object of the collision file becomes a `ColModel` ([col_model.cpp](../../src/col_model.cpp)). Triangles of the surfaces 17 to 19 (S2 to S4) and with two equal corners are left out. A triangle whose corners lie on
a line gets the surface 19 and the normal (0, 1, 0). Models with 16 or more triangles get a tree of boxes ([bounds_tree.cpp](../../src/bounds_tree.cpp)): each box is cut in the middle of its longest side,
a triangle goes by its largest coordinate on that axis. If a side would get fewer than two triangles the next axis is tried. Boxes with fewer than 5 triangles are not cut.

**Asking** takes two steps. A `TriCollector` ([tri_collector.cpp](../../src/tri_collector.cpp)) holds a box, a sphere and a limit for the surface number.

1. Collect: the collision models in the list of the cell of the **sphere's centre** that the sphere touches, and from them all triangles that overlap the box and have a surface below the limit.
   `CollectNearPoint` compares the spheres in space, `CollectInSphere` only horizontally.

   | Asked by | Function | Limit |
   |---|---|---|
   | car: body, wheels, placing | `CollectNearPoint` | 17 |
   | loose signs and posts | `CollectNearPoint` | 17 |
   | camera, against walls | `CollectInSphere` | 17 |
   | animal | `CollectInSphere` | 15 |
   | rain splashes | `CollectInSphere` | 15 |

   So animals and splashes know only roads and terrain (R, T).
2. Test:

| Function | Answer |
|---|---|
| `Cast(r, start, way)` | moves a sphere of radius r along the way: the part of the way, 0 to 1, at the first touch, 1 if none; also point and normal. Only triangles that face against the way. A way of length 0 becomes `Closest` |
| `Closest(r, point)` | 0 if any triangle is within r, else 1. It stops at the **first** one found, which need not be the nearest |
| `Contact(r, point)` | number of triangles within r whose front side the point is on; the direction is the sum of the ways from them to the point; point, normal and **surface are those of the first one** |
| `ContactList` | the same for the triangles that the last `Cast` kept |

As the lists of the cells reach only 15 m beyond the cell, a query with a larger sphere can miss models (inferred); the rain asks with 20 m.

`TraceRay` ([trace_ray.cpp](../../src/trace_ray.cpp)) is another query: a ray against the **drawn** triangles of the objects of the frame. Only the sun uses it ([effects.md](effects.md#sky-and-sun)).
