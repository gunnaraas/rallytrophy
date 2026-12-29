# Renderer interface

All drawing goes through a C++ object from `Device/bbdx8.dll`. The class is `RenderDevice` in [rallytrophy.h](../../include/rallytrophy.h); numbers below are byte offsets in its table of
virtual functions as the **game** uses them. In the 1.00 DLL everything from 0x20 on sits 8 bytes lower (DLL).

Slots not listed are never called by the game.

## Calls

| Offset | Name | Meaning |
|---|---|---|
| 0x04, 0x08, 0x0c | GetName, GetGuid, GetModes | adapter and screen modes for the setup dialog |
| 0x10 | GetStatistics | block of statistics for the debug display |
| 0x14 | GetCaps | abilities. Word 0: bits 1 and 2 raise the detail level, bit 2 means drawing into textures; word 1: bit 3 is tested when the window is opened |
| 0x20, 0x24 | ReadChar, FlushChars | typed characters |
| 0x2c, 0x30 | OpenWindow, Release | instance, title, icon, cursor, mode, refresh rate, antialiasing, flags (bit 0 triple buffer) |
| 0x34 | Present | show the picture |
| 0x38, 0x3c | SetViewport, GetViewport | x, y, width, height |
| 0x44 | GetAspect | used for the sun |
| 0x48, 0x4c | GrabFrame, ReleaseFrame | screenshot |
| 0x50 | SetPaused | around the DirectInput dialog |
| 0x58, 0x5c, 0x60 | SetClearColor, SetClearDepth, Clear | Clear flags: 1 colour, 2 depth; always the whole target |
| 0x6c, 0x70 | BeginScene, EndScene | draw only if BeginScene is not 0 |
| 0x74, 0x78, 0x7c | PushRenderTarget, PopRenderTarget, SetRenderTarget | texture and cube face; for the shadow and the reflection |
| 0x80 | Flush | draws the waiting transparent objects; the argument is ignored (DLL) |
| 0x84, 0x88 | SetRenderState, GetRenderState | table below |
| 0x8c | SetMaterial | takes a `Sprite`, see below |
| 0x90 | SetFog | mode, colour, start, end, density |
| 0x94, 0x98, 0x9c, 0xa0 | DisableLights, EnableLights, SetLight, SetAmbient | bit mask of 32 lights; light and number; ambient colour |
| 0xa4 | SetAlphaTest | function 5 (greater), references 0.04 and 0.49 |
| 0xa8 | SetDepthFunc | 4 less or equal, 8 always |
| 0xb0, 0xb8 | ResetWorldMatrix, SetWorldMatrix | |
| 0xc0 | SetCameraMatrix | **camera to world**; the device inverts it |
| 0xc8, 0xcc | SetOrtho, SetPerspective | perspective: field of view in radians (it acts on the width, see below), aspect, near, far, flag |
| 0xd0 | SetupFrustum | |
| 0xe4, 0xe8 | GetViewMatrix, GetCameraToWorldMatrix | world to camera; camera to world |
| 0xf4, 0xf8 | ProjectPoint, ClipToScreen | name tags, sun |
| 0x100 | DrawBufferedMesh | a `MeshChunk`, at once |
| 0x104 | DrawMesh | a transparent `MeshChunk`, waits for Flush |
| 0x108, 0x10c, 0x110, 0x118 | DrawTexturedQuad, DrawRect, DrawSpriteQuad, DrawImage | 2D in pixels |
| 0x114 | DrawQuad | four `SceneVertex` in the world, material, depth; waits for Flush; all particles |
| 0x11c to 0x128 | Create and Destroy, VertexBuffer and IndexBuffer | |
| 0x12c, 0x130 | LoadFileData, HasEffect | effect file into a slot; is the slot usable on this card |

Members read directly: width, height, texture memory in MB, `m_active` (window in front), the texture factory `textures`.

## Conventions

- Left-handed, row vectors, y up, z forward. Projection (DLL): `x = 1 / tan(fov / 2)`, `y` the same times the screen ratio, `z = far / (far - near)`, `w = z`. Depth 0 to 1.
  So the field of view acts on the **width** of the picture, although the API name speaks of the height.
- Pixel centres of 2D are those of Direct3D 8, half a pixel off from newer systems (API).
- Menus are laid out for 1024 x 768 and scaled by `g_screenScale` (x and y).

## Render states (0x84)

| Number | State | Values |
|---|---|---|
| 1 | cull | 0 none, 1 clockwise, 2 counter-clockwise (normal) |
| 5 | write depth | 0, 1 |
| 6 | texture quality | from the settings: 0 = 16 bit, 1 = 32 bit formats, 2 = compressed formats allowed (DLL) |
| 7 | filter | 0 point, 1 linear, 2 anisotropic |
| 8 | mip filter | 0 none, 1 point, 2 linear |
| 9 | mip levels | 12, or 0 without mip filter; the DLL keeps the number and never reads it (DLL) |
| 11 | no blending | 1 while drawing the reflection |
| 13 | fog | 0, 1 |
| 14 | mirrored | 1 for the rear mirror, together with cull 1 |

2, 3, 4 and 10 do nothing (DLL).

What each part of the program expects:

| Part | State |
|---|---|
| race | cull 2, depth write on, less or equal, alpha test (5, 0.04, 0.49), fog as set by the stage |
| menus and 2D | depth write off, always, no lights |
| sky | depth write off, always, far plane 3000 m; restored after ([stage.cpp](../../src/stage.cpp)) |
| mirror | own viewport, mirrored; both restored ([car_mirror.cpp](../../src/car_mirror.cpp)) |
| reflection | cube map, no blending, no fog, aspect 1, depth cleared for each face; viewport restored ([car_environment_map.cpp](../../src/car_environment_map.cpp)) |

## Materials

`Sprite` ([sprite.cpp](../../src/sprite.cpp)) is the material of everything, 3D and 2D. What `SetMaterial` does with it (DLL):

**Without effect** (`effect` = 0): one texture stage.

- `colorOp`, `alphaOp`: 1 off, 2 first argument, 4 multiply. Arguments: 0 current, 1 vertex or light colour, 2 specular, 3 texture. Default: texture times light colour, alpha off.
- `materialSources`: for ambient (bit 0), diffuse (1), emissive (2), specular (3); set = colour of the material, clear = colour of the vertex. The default 11 takes **emissive from the vertex**: the baked light of the stage.
- `textureFactor` and `factorColor`: constant colour.

**With effect**: the effect file of that slot, up to three textures, and the parameters diffuse, ambient, emissive, specular, power and factor colour. All passes are drawn.

**Blending**

| Material | Result |
|---|---|
| `srcBlend` 2, `destBlend` 1 | opaque |
| other values | blending with these factors and alpha test at 0.04 |
| flag 0x4000, or flag 0x2000 while state 11 is on | no blending, alpha test at 0.49 (fences, leaves) |

Factors are those of Direct3D: 1 zero, 2 one, 5 source alpha, 6 one minus source alpha. Used pairs: 5/6 for glass, text and smoke, 2/2 for lamps and glow.

| Flag | Meaning |
|---|---|
| 1 | two-sided |
| 2 | do not write depth |
| 4, 8 | clamp U, V of the first texture |
| 0x10, 0x20 | clamp U, V of the second; the 1.00 DLL takes the bits 4 and 8 by mistake |
| 0x180 | second texture coordinates (chooses the vertex buffer, [model_cache.cpp](../../src/model_cache.cpp)) |
| 0x200 to 0x1000 | cylindrical wrap of U, V for the two textures |
| 0x2000, 0x4000 | see blending |

`zBias` is the depth bias of Direct3D 8, 0 to 16. `fogColorMode`: 0 the scene's fog, 1 black (for additive materials), 2 white.

## Vertices

| Use | Layout | Bytes |
|---|---|---|
| 3D, `SceneVertex` in [scene_object.h](../../include/scene_object.h) | position 3 f, normal 3 f, colour ARGB, u, v | 0x24 |
| 3D with two textures, [model_upload.h](../../include/model_upload.h) | the same and u2, v2 | 0x2c |
| 2D, inside the device (DLL) | x, y, z, colour, u, v, drawn with fixed matrices; the device converts from pixels (inferred) | 0x18 |

Indices are 16-bit, always triangle lists. Meshes share buffers of up to 65 000 vertices, grouped by format. Quads are the triangles 0 1 2 and 0 2 3.

## Order of drawing

[draw_queue.cpp](../../src/draw_queue.cpp), [draw_context.cpp](../../src/draw_context.cpp):

1. Opaque chunks, sorted by their three textures, vertex buffer, index buffer, material, transform and depth, in this order. Buffer, material and transform are compared by memory address, so the order can differ from run to run;
   the picture should not.
2. Transparent chunks go to `DrawMesh`, particles to `DrawQuad`. Both wait in the device and are drawn by `Flush` in order of depth (DLL).
3. Materials with `drawLast` come after rain and snow.

## Lights

[light.h](../../include/light.h): kind 0 point, 1 directional, 2 spot. Colours are multiplied by an intensity before they are passed on. The stage chooses the lights for each object, up to 32.

## Textures

`VidDevice` in [texture.h](../../include/texture.h) makes textures, cube maps, render targets and system-memory surfaces. [texture.cpp](../../src/texture.cpp) loads the pictures. Image files: [tga.md](../formats/tga.md).

| Load flag | Meaning |
|---|---|
| 1 | one level only; clear = all mip levels (DLL) |
| 2 | 32-bit formats allowed; `Texture::Upload` sets 4 with it (DLL) |
| 2 or 4 | no compressed format (DLL) |
| 0x10 | `Texture::Upload` turns it into 1, 2 and 4: one level, true colour, not compressed |
| 0x100 | a quarter of the size; half if a side is below 64; sides up to 16 stay; at most 256 |
| 0x200 | half of the size; sides up to 16 stay |
| 0x400 | the size stays |

Cube maps are not made by a flag but by `VidDevice::MakeCubeMap`.

## Shadow and reflection

- The car's shadow ([parallel_shadow.cpp](../../src/parallel_shadow.cpp)) is a picture of the car seen from the light, drawn with `SetOrtho` into a texture; without render targets the **processor** draws it into an
  image. The triangles of the road below are then drawn once more, 0.005 m above the ground, with that texture.
- The reflection is a cube map of 128 pixels, near plane 0.5 m, far plane 50 m. For the first picture, and when its contents were lost, all six faces are drawn; after that three per picture, the odd ones and the even ones in turn
  (`car_environment_map.cpp`).
  Each face is a view of 90 degrees from the middle of the car's box, along the axes of the camera. It shows the sky and the stage, not the other cars.

## Effect files

24 files `data/shaders/*.sha`, texts of Direct3D 8 effects. The game passes them on unread. The slot is the number that `effect` holds.

| Slot | File | Slot | File |
|---|---|---|---|
| 1 | BodyAlphaCube | 13 | WindowLodAlphaStandard |
| 2 | BodyConstCube | 14 | WindowLodConstStandard |
| 3 | WindowAlphaCube | 15 | WaterFall |
| 4 | WindowConstCube | 16 | CarShader |
| 5 | OpacityConstCube | 17 | DamagedWindow |
| 6 | BodyAlphaStandard | 18 | Shadow |
| 7 | BodyConstStandard | 19 | dirt |
| 8 | WindowAlphaStandard | 20 | DirtAlphaCube |
| 9 | WindowConstStandard | 21 | DirtAlphaStandard |
| 10 | OpacityConstStandard | 22 | DirtConstCube |
| 11 | WindowLodAlphaCube | 23 | DirtConstStandard |
| 12 | WindowLodConstCube | 24 | Lake |

"Cube" uses the reflection above, "Standard" a fixed picture. The choice is made with `HasEffect` in [winmain.cpp](../../src/winmain.cpp) and [car.cpp](../../src/car.cpp). The contents were not analysed here.
