# Models: *.bmf

Cars, drivers, wipers, tracks, skies, objects and collision shapes. Written by the exporter of 3ds Max; the game only reads them.
Reader: `tools/formats/bmf.py`, 236 files, 702 MB: no unknown chunk and no byte left over. The files of 1.00 and 1.01 are the same.
Little-endian, floats of 32 bits, no alignment. A string is a row of characters up to and with a NUL (code page 1252).

`ModelFile` lives in 0x4af950 .. 0x4b2330: MAIN 0x4af950, material 0x4b0180, part record 0x4af730, name flags 0x4af890, hierarchy 0x4b0cd0,
track 0x4b0920, mesh 0x4b0e90, light 0x4b1640, model 0x4b13c0, batches 0x4b1af0 and 0x4b1ec0, vertex and polygon lists 0x4b2290 and 0x4b2330.

## Chunks

A chunk is `u32 size`, a tag (string), and the payload. The size counts itself, the tag and its NUL. The whole file is one MAIN chunk.

    MAIN
      INFO           u32 1, "BMF", exporter name            skipped by the game
      MATERIALLIST   i32 count, count x MATERIAL
      HIERARCHY      i32 count, count x (SCENE | MESH | LIGHT | CAMERA | CAMERA2)
      TRACK          vec3 min, max, cell; i32 count; count x MODEL
    MODEL            header, then VERTEXLIST, POLYLIST, BATCH, BATCH2 in any number

INFO, MATERIALLIST, TRACK and HIERARCHY stand in MAIN in this order; TRACK is only in the 84 stage and collision files. MATERIALLIST must come before the others, because
they refer to its materials by index (0-based, in the order of the file).

The game uses the size only of MAIN, of MODEL and of the chunks that it skips (unknown tags in MAIN, HIERARCHY, TRACK and MODEL, which includes INFO and SCENE). All other chunks
are read field by field; their size is right in the files. There must be a MATERIAL where one is due and a MODEL in every MESH; otherwise the game throws
("BMF Material list chunk read failed", "BMF mesh chunk read failed", "BMF main chunk loading failed" for the first tag).

## MATERIAL

Read in this order:

| Type | Name | Meaning |
|---|---|---|
| i32 | unk10 | 2, in four materials 1; the renderer (`SetMaterial` of bbdx8.dll) does not read it |
| i32 | unk14 | 0 for solid, 2 for transparent materials; not read by the renderer |
| i32 | srcBlend | Direct3D blend number: 2 = one, 5 = source alpha |
| i32 | destBlend | 1 = zero, 6 = one minus source alpha. The files have (2, 1) solid and (5, 6) transparent |
| i32 | unk0c | always 0; copied, not read by the renderer |
| vec3 x 4 | ambient, diffuse, emissive, specular | RGB, 0..1 |
| float | power | sharpness of the highlight; the game multiplies by 100 and takes 0 for a result below 0.99 |
| i32 | surfaceId | **surface number** -1..19 (R0..R4, T0..T9, S0..S4), see [config-keys.md](config-keys.md); -1 = none. Used by the collision |
| i32 | effectKind | 0 none, 1 reflecting car paint, 2 and 3 waterfall, 4 and 5 river, 6 lake |
| float | alpha | alpha of the diffuse colour; always 1 |
| i32 | flags | render flags, below |
| i32 | unkb4 | 0, in two materials 1; copied, not read by the renderer |
| string x 4 | name, texture, texture2, texture3 | file names in the texture folder that the caller names; empty = none. 2 and 3 are empty in all files; the third is loaded only with load flag 1 |

- When `destBlend` is not 1, the alpha of the texture is multiplied with the alpha of the vertex; otherwise the texture's alpha is not used.
- Two materials with the same name (with case) in one material list are one object: the first wins; the second is read and forgotten, but keeps its index, which then stands for the first. The list is shared by all model files of a car
  or of a stage, so this holds across files.
- Known bits of `flags`: 0x100, 0x180 shadow and texture treatment, 0x2000 and 0x4000 exclude a transparent material from the sorted drawing. They go to the renderer
  unchanged; the meaning of the others is in bbdx8.dll and **not described here**. Bits in the files: 1, 2, 4, 8, 0x2000, 0x4000.
- Material names beginning with `#E` belong to parts that can break or shine: `#E1 rearlight_left`, `#E1 headlight_right`, `#E1 window front` and so on, matched in the car
  constructor 0x45e480; also `windows`.

## Part record (first part of every child of HIERARCHY)

| Type | Name in the reader | Meaning |
|---|---|---|
| string | name | see below |
| i32 | parent | parent: 0 = none; N = the N-th child of HIERARCHY that is **not a SCENE**, counted from 1. The parent stands before its child |
| float[16] | transform | matrix, row by row: right xyz 0, up xyz 0, forward xyz 0, 0 0 0 1. Row vectors are multiplied from the left: `p' = p.x * row0 + p.y * row1 + p.z * row2 + position` |
| vec3 | position | position, relative to the parent, m |
| vec3 | meshOffset | offset added to all vertices of the mesh; 0 in all files (one light has a rest of 1e-6) |
| i32 | flags | value 1: the sphere below is valid, value 2: the box is valid, so 3 = both. 3 for meshes; not used for lights and cameras |
| vec3, float | center, radius | centre and radius of the sphere around the part |
| vec3, vec3 | min, max | smallest and largest corner of the box |

- The game ignores the first three numbers of the fourth row of `transform` (0 in all files) and takes `position` for it.
- A mesh may be scaled: the length of each row is the scale. The game divides the rows by it and multiplies the vertices with it.
- If neither value is in `flags` the game computes box and sphere from the vertices.
- Every file has one SCENE, the first child. The game skips it. It has `parent` 0 too; its `flags` and its last 12 bytes can be rubbish of the exporter.

Behind the part record, by the tag of the chunk:

| Tag | Fields |
|---|---|
| MESH | i32 (a number of the exporter, ignored), then one MODEL chunk |
| LIGHT | i32 type (0 point, 1 direction, 2 or other spot); vec3 colour (0..1); float intensity; i32, float, float (ignored); i32 rangeUsed; float (ignored); float range (m); float theta, float phi (radians) |
| CAMERA | float near, far (m), fov (radians). Not in the files |
| CAMERA2 | float near, far, fov; i32 turning |
| SCENE | 12 bytes, not known |

- Light: when `rangeUsed` is 0, which is so in all files, the range is 10000. `theta` 2.25 and `phi` 0.187 of the spot lights do not follow the Direct3D rule
  that theta is the smaller cone.
- CAMERA2: the axes are exchanged after reading: new row 1 = old row 2, new row 2 = minus old row 1. CAMERA takes the rows as they are.
  `turning`: not 0 = the camera follows the car; 0 = it keeps its direction and is chosen only when the car is in a cone of 45° (with 3 m to spare) before it. Its `far` is the greatest distance to the car.

The first characters of the name are flags (0x4af890): a leading `_` alone sets 0x20. Otherwise three leading digits are one **decimal** number (`012` = 12 = 8 + 4):

| Bit of the number | Flag in memory | Meaning (Stage constructor 0x40c9b0, `Stage::Build`) |
|---|---|---|
| 1 | 0x20 | the object is not attached to the track block below it |
| 2 | 0x10 | the object always turns to the camera (trees) |
| 4 | 0x40 | fine detail: left out unless the track detail setting is 3 |
| 8 | 0x80 | the diffuse colour of its materials becomes 0.25 grey |

## MODEL

Header: i32 flags (as in the part record, always 3), vec3 centre, float radius, vec3 min, vec3 max. Then chunks up to the end of the MODEL:

| Chunk | Layout |
|---|---|
| VERTEXLIST | i32 count, count x vec3: the corners of the triangles below |
| POLYLIST | i32 count, count x {u32 material, u32 v[3]}: one triangle each; `v` are 0-based numbers of corners in VERTEXLIST |
| BATCH | i32 material, vertices, triangles; vertices of 44 bytes; triangles of 8 bytes (u16 v[3], u16 ignored) |
| BATCH2 | the same with vertices of 36 bytes and triangles of 6 bytes (u16 v[3]) |

Vertex: vec3 position (m), vec3 normal, u32 colour (blue in the lowest byte, then green, red, alpha; the game sets alpha to 255), float u, v (v = 0 at the top row of the picture);
BATCH has another float u2, v2. Triangle corners are 0-based numbers of vertices in the same batch.

- VERTEXLIST and POLYLIST come together or not at all. The collision (`ColModel` 0x419f30) is made of them; the batches are for drawing. It takes the `surfaceId` from
  the material of each triangle, leaves out triangles with a surface of 17 or more (S2, S3, S4: one can drive through them) and with two equal corners. The normal is
  `(v1 - v0) x (v2 - v0)`. An object without the two lists cannot collide ("missing collision model" is thrown if the game asks for it).
- "illegal vertex index" is thrown for a corner that is not smaller than the vertex count, and "illegal material index" for a wrong material in a POLYLIST. A wrong material
  in a batch, a wrong parent and a corner in a POLYLIST are not checked.

## Files and part names

- `cars/car_<N>/model.bmf`: body, body_lod, hood, trunk, body_crash or crash, hood_crash, trunk_crash, interior_lo, interior_hi, wipers,
  steering_wheel_lo, steering_wheel_hi, indicator_rpm, indicator_speed, tire_fl/fr/rl/rr, the same with `_lod`, shadow_tire_fl/fr/rl/rr,
  light_front_left01..03, light_front_right01..03, light_rear_left/right, light_brake_left/right, light_reverse01/02, ext_pipe01/02, and `rain_window` in the files; the program also looks for rain_body, rain_hood and rain_trunk.
- `cars/car_<N>/collision.bmf`: the part `collision`. The other part names in cars are compared without case.
- `stage<N>.bmf`: track blocks (TRACK) and objects: `split<NN>` split gates, `start` and `start_<N>` start places, `sign_*`, `checkpoint*`,
  replay cameras (a name beginning with `z` would zoom; none does). `stage<N>c.bmf`: collision. `stage<N>sky.bmf`: sky and sun. Read by the Stage constructor 0x40c9b0.
- `animal_run.bmf`: one part per picture, `frame<NN>`, blended by `MeshSet::Interp`.

## TRACK

vec3 min, vec3 max: box of the whole track, m. vec3 cell: size of a grid cell, 50, 0, 50. i32 count, then the blocks: MODEL chunks without a part record, placed at the origin.

## What the game derives

- TRACK blocks go into a grid with cells of the size `cell`.
- Vertex colours of the track and of the stage objects are multiplied by SunColorStatic of the stage file at load.
- The crash parts give the target shape for the dents of the body.

## Quirks

- The second texture coordinate of BATCH is thrown away: the game writes u2 = u and v2 = v.
