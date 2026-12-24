# Models: *.bmf

Purpose: cars, drivers, wipers, tracks, skies, objects and collision shapes. Written by the exporter of 3ds Max; the game only reads them.
This page adds the fields and their meaning to [data-formats.md](../analysis/data-formats.md) section 3.2. Reader: `tools/formats/bmf.py`.
Proven on 236 files, 702 MB: no unknown chunk and no byte left over.

`ModelFile` lives in 0x4af950 .. 0x4b2330: MAIN 0x4af950, material 0x4b0180, part record 0x4af730, name flags 0x4af890, hierarchy 0x4b0cd0,
track 0x4b0920, mesh 0x4b0e90, light 0x4b1640, model 0x4b13c0, batches 0x4b1af0 and 0x4b1ec0, vertex and polygon lists 0x4b2290 and 0x4b2330.

## Chunks

A chunk is `u32 size`, a tag with NUL, and the payload. The size counts itself and the tag. The whole file is one MAIN chunk.

    MAIN
      INFO           u32 1, "BMF", exporter name            skipped by the game
      MATERIALLIST   i32 count, count x MATERIAL
      HIERARCHY      i32 count, count x (SCENE | MESH | LIGHT | CAMERA | CAMERA2)
      TRACK          vec3 min, max, cell; i32 count; count x MODEL
    MODEL            header, then VERTEXLIST, POLYLIST, BATCH, BATCH2 in any number

## MATERIAL

| Type | Name | Meaning |
|---|---|---|
| i32 | unk10 | 1 or 2 in the files; the renderer (`SetMaterial` of bbdx8.dll) does not read it |
| i32 | unk14 | 0 or 2; not read by the renderer |
| i32 | srcBlend, destBlend | Direct3D blend numbers: (2, 1) solid or (5, 6) transparent |
| i32 | unk0c | copied, not read by the renderer |
| vec3 x 4 | ambient, diffuse, emissive, specular | 0..1 |
| float | power | multiplied by 100 |
| i32 | surfaceId | **surface number** -1..19 (R0..R4, T0..T9, S0..S4), see [config-keys.md](config-keys.md); -1 = none |
| i32 | effectKind | **effect kind**: 0 none, 1 reflecting car paint, 2 and 3 waterfall, 4 and 5 river, 6 lake |
| float | alpha | always 1 |
| i32 | flags | render flags |
| i32 | unkb4 | copied, not read by the renderer |
| string x 4 | name, texture, texture2, texture3 | the third only with load flag 1; 2 and 3 are empty in all files |

Two materials with the same name in one list are one object. Material names beginning with `#E` belong to parts that can break or shine:
`#E1 rearlight_left`, `#E1 headlight_right`, `#E1 window front` and so on, matched in the car constructor 0x45e480; also `windows`.

## Part record (all children of HIERARCHY)

| Type | Name in the reader | Meaning |
|---|---|---|
| string | name | see below |
| i32 | value | index of the parent, -1 none |
| float[16] | transform | local matrix, rows; row vectors are multiplied from the left |
| vec3 | first | position |
| vec3 | second | offset of the mesh |
| i32 | flags | 3 for meshes, 0 for lights and cameras |
| vec3, float | third, scalar | centre and radius |
| vec3, vec3 | fourth, fifth | smallest and largest corner |

What follows: MESH an i32 (its index, ignored) and one MODEL. LIGHT: i32 type (0 point, 1 direction, 2 spot), vec3 colour, float intensity, i32 and two
floats (ignored), i32 flag, float (ignored), float range, theta, phi. CAMERA: float near, far, fov. CAMERA2: the same and an i32; its axes are
exchanged (new row 1 = old row 2, new row 2 = -old row 1). SCENE: 12 more bytes, skipped; some files have rubbish of the exporter there.

Names carry flags (0x4af890): a leading `_` sets 0x20; three leading digits are bits: 1 = 0x20, 2 = 0x10, 4 = 0x40, 8 = 0x80.

## MODEL

Header: i32 flags, vec3 centre, float radius, vec3 min, vec3 max.

| Chunk | Layout |
|---|---|
| VERTEXLIST | i32 count, count x vec3 |
| POLYLIST | i32 count, count x {u32 material, u16 v[3], u16 0, u32 aux}. The game copies the list and never uses it (`MeshModel::polys`) |
| BATCH | i32 material, vertices, triangles; vertex 44 bytes; triangle 8 bytes (u16 v[3], u16 ignored) |
| BATCH2 | the same with vertices of 36 bytes and triangles of 6 bytes |

Vertex: vec3 position, vec3 normal, u32 colour (ARGB, alpha is forced to 255), float u, v; BATCH has another float u2, v2.
Indices are checked ("illegal vertex index").

## Files and part names

- `cars/car_<N>/model.bmf`: body, body_lod, hood, trunk, body_crash or crash, hood_crash, trunk_crash, interior_lo, interior_hi, wipers,
  steering_wheel_lo, steering_wheel_hi, indicator_rpm, indicator_speed, tire_fl/fr/rl/rr, the same with `_lod`, shadow_tire_fl/fr/rl/rr,
  light_front_left01..03, light_front_right01..03, light_rear_left/right, light_brake_left/right, light_reverse01/02, ext_pipe01.
- `cars/car_<N>/collision.bmf`: the part `collision`. The other part names in cars are compared without case.
- `stage<N>.bmf`: track blocks (TRACK) and objects: `split<NN>` split gates, `start` and `start_<N>` start places, `sign_*`, `checkpoint*`,
  `z*` replay cameras. `stage<N>c.bmf`: collision. `stage<N>sky.bmf`: sky and sun. Read by the Stage constructor 0x40c9b0.
- `animal_run.bmf`: one part per picture, `frame<NN>`, blended by `MeshSet::Interp`.

## What the game derives

- TRACK blocks go into a grid with cells of 50 x 50 m (`cell` = 50, 0, 50).
- Vertex colours of the track are multiplied by SunColorStatic of the stage file at load.
- The crash parts give the target shape for the dents of the body.

## Quirks

- The second texture coordinate of BATCH is thrown away: the game writes u2 = u and v2 = v.
- The range of a light counts only when its flag is set; otherwise it is 10000.
